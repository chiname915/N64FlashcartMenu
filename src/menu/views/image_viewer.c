#include <stdlib.h>
#include <math.h>
#include <libdragon.h>
#include "../sound.h"

#include "../jpeg_decoder.h"
#include "../png_decoder.h"
#include "utils/fs.h"
#include "views.h"

static const char *jpeg_extensions[] = { "jpg", "jpeg", NULL };

static bool show_message;
static bool image_loading;
static bool image_set_as_background;
static bool is_jpeg;
static surface_t *image;


static char *convert_error_message (int err, bool jpeg) {
    if (jpeg) {
        switch ((jpeg_err_t) err) {
            case JPEG_ERR_INT: return "JPEG 解码器内部错误";
            case JPEG_ERR_BUSY: return "JPEG 解码器正在忙碌";
            case JPEG_ERR_OUT_OF_MEM: return "可用内存不足，图片过大";
            case JPEG_ERR_NO_FILE: return "JPEG 解码器无法打开文件";
            case JPEG_ERR_BAD_FILE: return "无效的 JPEG 文件";
            default: return "未知的 JPEG 解码错误";
        }
    }

    switch ((png_err_t) err) {
        case PNG_ERR_INT: return "PNG 解码器内部错误";
        case PNG_ERR_BUSY: return "PNG 解码器正在忙碌";
        case PNG_ERR_OUT_OF_MEM: return "PNG 解码失败：内存不足";
        case PNG_ERR_NO_FILE: return "PNG 解码器无法打开文件";
        case PNG_ERR_BAD_FILE: return "无效的 PNG 文件";
        default: return "未知的 PNG 解码错误";
    }
}

static void png_callback (png_err_t err, surface_t *decoded_image, void *callback_data) {
    menu_t *menu = (menu_t *) (callback_data);

    image_loading = false;
    image = decoded_image;

    if (err != PNG_OK) {
        // 切换到错误视图前恢复背景，因为 deinit 可能不会运行。
        ui_components_background_reload();
        menu_show_error(menu, convert_error_message(err, false));
    }
}

static void jpeg_callback (jpeg_err_t err, surface_t *decoded_image, void *callback_data) {
    menu_t *menu = (menu_t *) (callback_data);

    image_loading = false;
    image = decoded_image;

    if (err != JPEG_OK) {
        ui_components_background_reload();
        menu_show_error(menu, convert_error_message(err, true));
    }
}


static void process (menu_t *menu) {
    if (menu->actions.back) {
        if (show_message) {
            show_message = false;
        } else {
            menu->next_mode = MENU_MODE_BROWSER;
        }
        sound_play_effect(SFX_EXIT);
    } else if (menu->actions.enter && image) {
        if (show_message) {
            show_message = false;
            image_set_as_background = true;
            menu->next_mode = MENU_MODE_BROWSER;
        } else {
            show_message = true;
        }
        sound_play_effect(SFX_ENTER);
    }
}

static void draw (menu_t *menu, surface_t *d) {
    if (!image) {
        rdpq_attach(d, NULL);

        ui_components_background_draw();

        float progress = is_jpeg ? jpeg_decoder_get_progress() : png_decoder_get_progress();
        ui_components_loader_draw(progress, "正在加载图片...");
    } else {
        rdpq_attach_clear(d, NULL);

        /* 等比缩放图片以适应屏幕 */
        float scale_x = (float)d->width / image->width;
        float scale_y = (float)d->height / image->height;
        float scale = (scale_x < scale_y) ? scale_x : scale_y;
        int disp_w = (int)(image->width * scale);
        int disp_h = (int)(image->height * scale);
        int x = (d->width - disp_w) / 2;
        int y = (d->height - disp_h) / 2;

        rdpq_set_mode_standard();
        rdpq_mode_filter(FILTER_BILINEAR);
        rdpq_mode_combiner(RDPQ_COMBINER_TEX);
        rdpq_tex_blit(image, x, y, &(rdpq_blitparms_t) {
            .scale_x = scale,
            .scale_y = scale,
            .filtering = true,
        });

        if (show_message) {
            ui_components_messagebox_draw(
                "是否将 %s 设为背景图片？\n\n"
                "A：是    B：返回",
                menu->browser.entry->name
            );
        } else if (image_set_as_background) {
            ui_components_messagebox_draw("正在准备背景图片…");
        }
    }

    rdpq_detach_show();
}

static void deinit (menu_t *menu) {
    if (image_loading) {
        if (is_jpeg) {
            jpeg_decoder_abort();
        } else {
            png_decoder_abort();
        }
    }

    rspq_wait();

    if (image) {
        if (image_set_as_background) {
            ui_components_background_replace_image(image);
        } else {
            surface_free(image);
            free(image);
            // 从缓存恢复先前背景到预留的解码缓冲区。
            ui_components_background_reload();
        }
    } else {
        // 解码失败或已中止，仍需恢复背景。
        ui_components_background_reload();
    }
    image = NULL;
}


void view_image_viewer_init (menu_t *menu) {
    show_message = false;
    image_loading = true;
    image_set_as_background = false;
    is_jpeg = file_has_extensions(menu->browser.entry->name, jpeg_extensions);
    image = NULL;
    // 暂时释放背景图像，让解码器复用预留的背景缓冲区。
    ui_components_background_image_free_only();
    surface_t *decode_buffer = ui_components_background_get_decode_buffer();
    int max_w = display_get_width();
    int max_h = display_get_height();
    if (decode_buffer) {
        max_w = decode_buffer->width;
        max_h = decode_buffer->height;
    }

    path_t *path = path_clone_push(menu->browser.directory, menu->browser.entry->name);

    int err;
    if (is_jpeg) {
        err = decode_buffer
            ? jpeg_decoder_start_into(path_get(path), max_w, max_h, decode_buffer,
                                      jpeg_callback, menu)
            : jpeg_decoder_start(path_get(path), max_w, max_h, jpeg_callback, menu);
    } else {
        err = decode_buffer
            ? png_decoder_start_into(path_get(path), max_w, max_h, decode_buffer,
                                     png_callback, menu)
            : png_decoder_start(path_get(path), max_w, max_h, png_callback, menu);
    }
    if (err != (is_jpeg ? JPEG_OK : PNG_OK)) {
        image_loading = false;
        ui_components_background_reload();
        menu_show_error(menu, convert_error_message(err, is_jpeg));
    }

    path_free(path);
}

void view_image_viewer_display (menu_t *menu, surface_t *display) {
    process(menu);

    draw(menu, display);

    if (menu->next_mode != MENU_MODE_IMAGE_VIEWER) {
        deinit(menu);
    }
}
