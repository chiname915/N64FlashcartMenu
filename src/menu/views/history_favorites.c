#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libdragon.h>
#include "../bookkeeping.h"
#include "../fonts.h"
#include "../labels_db.h"
#include "../png_decoder.h"
#include "../ui_components/constants.h"
#include "../sound.h"
#include "utils/fs.h"
#include "views.h"


typedef enum {
    BOOKKEEPING_TAB_CONTEXT_HISTORY,
    BOOKKEEPING_TAB_CONTEXT_FAVORITE,
    BOOKKEEPING_TAB_CONTEXT_NONE
} bookkeeping_tab_context_t;

// SC64SS：与文件列表一样，每行一个游戏并带滚动条；收藏项可以
// 被拿起并带到另一个位置（Z），按 R 会先询问再将游戏从任一列表移除
typedef enum {
    LIST_MODE_BROWSE,   // 在列表中移动
    LIST_MODE_MOVE,     // 已拿起一个收藏项：上下键携带它
    LIST_MODE_REMOVE,   // 已按下 R：A 从列表中移除该游戏，B 保留它
} list_mode_t;

#define LIST_FAST_STEP  (10)    // C 上键和 C 下键，与文件列表中相同


static bookkeeping_tab_context_t tab_context = BOOKKEEPING_TAB_CONTEXT_NONE;
static list_mode_t mode = LIST_MODE_BROWSE;
static int selected_item = -1;
static int move_from = -1;          // 被拿起的收藏项原来所在的位置
static bookkeeping_item_t *item_list;
static uint16_t item_max = 0;
static int item_count = 0;
static char row_text[LIST_ENTRIES][192];

/* --- 历史/收藏列表的预览图（与 browser 的预览来源保持一致） --- */
#define HF_PREVIEW_CACHE_MAX    (4)
static int hf_preview_cache_limit (void) {
    return is_memory_expanded() ? HF_PREVIEW_CACHE_MAX : 1;
}
#define HF_PREVIEW_DELAY    (3)     // 光标停留几帧后再开始解码，避免滚动时触发

typedef struct {
    char *key;
    surface_t *img;
    bool is_screenshot;
    bool is_label;
} hf_preview_cache_entry_t;

static surface_t *hf_preview_image = NULL;
static bool hf_preview_image_is_screenshot = false;
static bool hf_preview_image_is_label = false;
static char *hf_preview_shown_key = NULL;
static char *hf_preview_loading_key = NULL;
static bool hf_preview_loading = false;
static int hf_preview_loading_rank = -1;
static bool hf_preview_loading_screenshot = false;
static char *hf_preview_rest_key = NULL;
static int hf_preview_rest = 0;
static char *hf_preview_failed_key = NULL;
static hf_preview_cache_entry_t hf_preview_cache[HF_PREVIEW_CACHE_MAX];
static int hf_preview_cache_next = 0;

static bool hf_key_equal (const char *a, const char *b) {
    return (a != NULL) && (b != NULL) && (strcmp(a, b) == 0);
}

static void hf_key_assign (char **dst, const char *src) {
    if (hf_key_equal(*dst, src)) return;
    free(*dst);
    *dst = (src != NULL) ? strdup(src) : NULL;
}

static const char *hf_basename (const char *path) {
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
    return slash ? (slash + 1) : path;
}

static bool hf_boxart_path (const char *rom_path, char *out, size_t out_size) {
    const char *base = hf_basename(rom_path);
    if (!base || (base == rom_path)) return false;
    const char *dot = strrchr(base, '.');
    size_t base_len = dot ? (size_t)(dot - base) : strlen(base);
    if (base_len == 0) return false;
    size_t dir_len = (size_t)(base - rom_path);
    int n = snprintf(out, out_size, "%.*sboxart/%.*s.png",
                     (int) dir_len, rom_path, (int) base_len, base);
    return (n > 0) && ((size_t) n < out_size);
}

static path_t *hf_latest_screenshot (menu_t *menu, const char *rom_path) {
    if (!menu || !menu->storage_prefix || !rom_path) return NULL;

    const char *rom_name = hf_basename(rom_path);
    const char *dot = strrchr(rom_name, '.');
    size_t owner_len = dot ? (size_t)(dot - rom_name) : strlen(rom_name);
    char owner[80];
    if (owner_len >= sizeof(owner)) owner_len = sizeof(owner) - 1u;
    memcpy(owner, rom_name, owner_len);
    owner[owner_len] = '\0';
    for (char *p = owner; *p; p++) {
        if (strchr("\\/:*?\"<>|\r\n", *p)) *p = '_';
    }
    if (!owner[0]) return NULL;

    path_t *dir = path_init(menu->storage_prefix, "/screenshots");
    if (!dir) return NULL;
    path_push(dir, owner);
    if (!directory_exists(path_get(dir))) {
        path_free(dir);
        return NULL;
    }

    char newest[256] = {0};
    dir_t item;
    int result = dir_findfirst(path_get(dir), &item);
    while (result == 0) {
        const char *ext = file_get_extension(item.d_name);
        if ((item.d_type == DT_REG) && ext && (strcmp(ext, "png") == 0) &&
            (strlen(item.d_name) > owner_len) &&
            (strncmp(item.d_name, owner, owner_len) == 0) && (item.d_name[owner_len] == ' ') &&
            (!newest[0] || (strcmp(item.d_name, newest) > 0))) {
            snprintf(newest, sizeof(newest), "%s", item.d_name);
        }
        result = dir_findnext(path_get(dir), &item);
    }

    if (!newest[0]) {
        path_free(dir);
        return NULL;
    }
    path_push(dir, newest);
    return dir;
}

static surface_t *hf_label_image (const char *rom_path) {
    if (!labels_db_available()) return NULL;
    uint32_t id;
    if (!labels_db_rom_id(rom_path, &id)) return NULL;
    surface_t *image = calloc(1, sizeof(*image));
    if (!image) return NULL;
    if (!labels_db_load(id, image)) {
        free(image);
        return NULL;
    }
    return image;
}

static surface_t *hf_cache_find (const char *key, bool *is_screenshot, bool *is_label) {
    for (int i = 0; i < HF_PREVIEW_CACHE_MAX; i++) {
        if (hf_preview_cache[i].img && hf_key_equal(hf_preview_cache[i].key, key)) {
            if (is_screenshot) *is_screenshot = hf_preview_cache[i].is_screenshot;
            if (is_label) *is_label = hf_preview_cache[i].is_label;
            return hf_preview_cache[i].img;
        }
    }
    return NULL;
}

static void hf_cache_clear (void) {
    for (int i = 0; i < HF_PREVIEW_CACHE_MAX; i++) {
        if (hf_preview_cache[i].img) {
            if (hf_preview_cache[i].img == hf_preview_image) {
                hf_preview_image = NULL;
                hf_preview_image_is_screenshot = false;
                hf_preview_image_is_label = false;
            }
            surface_free(hf_preview_cache[i].img);
            free(hf_preview_cache[i].img);
            hf_preview_cache[i].img = NULL;
        }
        free(hf_preview_cache[i].key);
        hf_preview_cache[i].key = NULL;
    }
    hf_preview_cache_next = 0;
}

static void hf_cache_store (const char *key, surface_t *image, bool is_screenshot, bool is_label) {
    if (!image || !key) {
        if (image) {
            surface_free(image);
            free(image);
        }
        return;
    }

    int limit = hf_preview_cache_limit();
    int slot = hf_preview_cache_next % limit;
    hf_preview_cache_next = (slot + 1) % limit;
    if (hf_preview_cache[slot].img) {
        if (hf_preview_cache[slot].img == hf_preview_image) {
            hf_preview_image = NULL;
            hf_preview_image_is_screenshot = false;
            hf_preview_image_is_label = false;
        }
        surface_free(hf_preview_cache[slot].img);
        free(hf_preview_cache[slot].img);
        hf_preview_cache[slot].img = NULL;
    }
    free(hf_preview_cache[slot].key);
    hf_preview_cache[slot].key = strdup(key);
    hf_preview_cache[slot].img = image;
    hf_preview_cache[slot].is_screenshot = is_screenshot;
    hf_preview_cache[slot].is_label = is_label;
    hf_preview_image = image;
    hf_preview_image_is_screenshot = is_screenshot;
    hf_preview_image_is_label = is_label;
    hf_key_assign(&hf_preview_shown_key, key);
}

static void hf_preview_abort_loading (void) {
    if (hf_preview_loading) {
        png_decoder_abort();
    }
    hf_preview_loading = false;
    hf_preview_loading_rank = -1;
    hf_preview_loading_screenshot = false;
    hf_key_assign(&hf_preview_loading_key, NULL);
}

static void hf_preview_mark_failed (const char *key) {
    hf_preview_image = NULL;
    hf_preview_image_is_screenshot = false;
    hf_preview_image_is_label = false;
    hf_key_assign(&hf_preview_shown_key, NULL);
    hf_key_assign(&hf_preview_failed_key, key);
}

static void hf_preview_callback (png_err_t err, surface_t *decoded_image, void *callback_data);

static bool hf_start_png (menu_t *menu, const char *key, char *path, int rank, bool is_screenshot) {
    hf_preview_abort_loading();
    hf_key_assign(&hf_preview_loading_key, key);
    if (!hf_preview_loading_key) return false;
    hf_preview_loading = true;
    hf_preview_loading_rank = rank;
    hf_preview_loading_screenshot = is_screenshot;
    png_err_t err = png_decoder_start(
        path, BOXART_WIDTH_MAX, BOXART_HEIGHT_MAX, hf_preview_callback, menu);
    if (err == PNG_OK) return true;

    hf_preview_loading = false;
    hf_preview_loading_rank = -1;
    hf_preview_loading_screenshot = false;
    hf_key_assign(&hf_preview_loading_key, NULL);
    return false;
}

static void hf_start_sources (menu_t *menu, const char *key, int start_rank) {
    for (int rank = start_rank; rank < PREVIEW_SOURCE_COUNT; rank++) {
        preview_source_t source = menu->settings.preview_priority[rank];
        if (source == PREVIEW_SOURCE_BOXART) {
            char boxart_path[1024];
            if (hf_boxart_path(key, boxart_path, sizeof(boxart_path)) && file_exists(boxart_path)) {
                if (hf_start_png(menu, key, boxart_path, rank, false)) return;
            }
        } else if (source == PREVIEW_SOURCE_SCREENSHOT) {
            path_t *shot_path = hf_latest_screenshot(menu, key);
            if (shot_path) {
                bool started = hf_start_png(menu, key, path_get(shot_path), rank, true);
                path_free(shot_path);
                if (started) return;
            }
        } else if (source == PREVIEW_SOURCE_LABEL) {
            surface_t *label = hf_label_image(key);
            if (label) {
                hf_cache_store(key, label, false, true);
                return;
            }
        }
    }
    hf_preview_mark_failed(key);
}

static void hf_preview_callback (png_err_t err, surface_t *decoded_image, void *callback_data) {
    menu_t *menu = (menu_t *) callback_data;
    if (!hf_preview_loading) {
        if (decoded_image) {
            surface_free(decoded_image);
            free(decoded_image);
        }
        return;
    }

    char *key = hf_preview_loading_key;
    hf_preview_loading_key = NULL;
    int rank = hf_preview_loading_rank;
    bool is_screenshot = hf_preview_loading_screenshot;
    hf_preview_loading = false;
    hf_preview_loading_rank = -1;
    hf_preview_loading_screenshot = false;

    if ((err == PNG_OK) && decoded_image) {
        hf_cache_store(key, decoded_image, is_screenshot, false);
        free(key);
        return;
    }
    if (decoded_image) {
        surface_free(decoded_image);
        free(decoded_image);
    }
    if (err != PNG_ERR_ABORTED) {
        // 当前来源失败：按优先级继续尝试下一个来源
        hf_preview_image = NULL;
        hf_preview_image_is_screenshot = false;
        hf_preview_image_is_label = false;
        hf_key_assign(&hf_preview_shown_key, NULL);
        hf_start_sources(menu, key, rank + 1);
    }
    free(key);
}

static void hf_preview_reset_all (void) {
    hf_preview_abort_loading();
    hf_cache_clear();
    hf_preview_image = NULL;
    hf_preview_image_is_screenshot = false;
    hf_preview_image_is_label = false;
    hf_key_assign(&hf_preview_shown_key, NULL);
    hf_key_assign(&hf_preview_rest_key, NULL);
    hf_preview_rest = 0;
    hf_key_assign(&hf_preview_failed_key, NULL);
}

static void hf_preview_begin_tab (void) {
    hf_preview_abort_loading();
    hf_preview_image = NULL;
    hf_preview_image_is_screenshot = false;
    hf_preview_image_is_label = false;
    hf_key_assign(&hf_preview_shown_key, NULL);
    hf_key_assign(&hf_preview_rest_key, NULL);
    hf_preview_rest = 0;
    hf_key_assign(&hf_preview_failed_key, NULL);
}

static void hf_preview_follow (menu_t *menu) {
    bool want = menu->settings.preview_enabled && (mode == LIST_MODE_BROWSE) &&
        (selected_item >= 0) && (selected_item < item_count) && item_list;
    const char *key = NULL;
    if (want) {
        bookkeeping_item_t *item = &item_list[selected_item];
        if ((item->bookkeeping_type == BOOKKEEPING_TYPE_ROM) && path_has_value(item->primary_path)) {
            key = path_get(item->primary_path);
        } else if ((item->bookkeeping_type == BOOKKEEPING_TYPE_PATCH) && path_has_value(item->secondary_path)) {
            // 补丁项的主路径是补丁文件，次路径才是基础 ROM；按基础 ROM 取预览
            key = path_get(item->secondary_path);
        }
    }

    if (!key || !*key) {
        hf_preview_abort_loading();
        hf_preview_image = NULL;
        hf_preview_image_is_screenshot = false;
        hf_preview_image_is_label = false;
        hf_key_assign(&hf_preview_shown_key, NULL);
        hf_key_assign(&hf_preview_rest_key, NULL);
        hf_preview_rest = 0;
        hf_key_assign(&hf_preview_failed_key, NULL);
        return;
    }

    if (hf_preview_loading && !hf_key_equal(hf_preview_loading_key, key)) {
        hf_preview_abort_loading();
    }

    if (hf_key_equal(hf_preview_shown_key, key)) {
        return;
    }

    bool cached_shot = false;
    bool cached_label = false;
    surface_t *cached = hf_cache_find(key, &cached_shot, &cached_label);
    if (cached) {
        hf_preview_abort_loading();
        hf_preview_image = cached;
        hf_preview_image_is_screenshot = cached_shot;
        hf_preview_image_is_label = cached_label;
        hf_key_assign(&hf_preview_shown_key, key);
        return;
    }

    if (hf_preview_loading && hf_key_equal(hf_preview_loading_key, key)) {
        return;
    }

    if (hf_key_equal(hf_preview_failed_key, key)) {
        hf_preview_image = NULL;
        hf_preview_image_is_screenshot = false;
        hf_preview_image_is_label = false;
        hf_key_assign(&hf_preview_shown_key, NULL);
        return;
    }

    if (!hf_key_equal(hf_preview_rest_key, key)) {
        hf_key_assign(&hf_preview_rest_key, key);
        hf_preview_rest = 0;
    }
    if (++hf_preview_rest < HF_PREVIEW_DELAY) {
        return;
    }

    hf_preview_rest = 0;
    hf_preview_image = NULL;
    hf_preview_image_is_screenshot = false;
    hf_preview_image_is_label = false;
    hf_key_assign(&hf_preview_shown_key, NULL);
    hf_start_sources(menu, key, 0);
}

static void hf_preview_draw (void) {
    if (!hf_preview_image || (hf_preview_image->width == 0) || (hf_preview_image->height == 0)) {
        return;
    }

    int disp_w = hf_preview_image_is_label ? LABELS_PREVIEW_DISPLAY_WIDTH : BOXART_WIDTH_MAX;
    float scale = (float) disp_w / hf_preview_image->width;
    int disp_h = (int)(hf_preview_image->height * scale + 0.5f);
    int center_x = BOXART_X + BOXART_WIDTH / 2;
    int bottom_y = BOXART_Y + BOXART_HEIGHT;
    int x = center_x - disp_w / 2;
    int y = bottom_y - disp_h;

    ui_components_box_draw(
        x - 2, y - 2,
        x + disp_w + 2, y + disp_h + 2,
        RGBA32(0x00, 0x00, 0x00, 0xC0)
    );
    ui_components_border_draw(
        x - 2, y - 2,
        x + disp_w + 2, y + disp_h + 2
    );

    rdpq_set_mode_copy(false);
    rdpq_tex_blit(hf_preview_image, x, y, &(rdpq_blitparms_t) {
        .scale_x = scale,
        .scale_y = scale,
    });
}

static void set_menu_next_mode(menu_t *menu, void *arg) {
    menu_mode_t next_mode = (menu_mode_t) (arg);
    menu->next_mode = next_mode;
}

static void open_virtual_paks(menu_t *menu, void *arg) {
    (void) arg;
    menu->vpak_view.check_code = 0;
    menu->vpak_view.from_rom = false;
    menu->next_mode = MENU_MODE_VIRTUAL_PAK;
}

static component_context_menu_t settings_context_menu = {
    .list = {
        { .text = "记忆卡管理", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_CONTROLLER_PAKFS) },
        { .text = "虚拟手柄记忆卡", .action = open_virtual_paks },
        { .text = "菜单设置", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_SETTINGS_EDITOR) },
        { .text = "时间(RTC)设置", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_RTC) },
        { .text = "关于菜单", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_CREDITS) },
        { .text = "烧录卡信息", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_FLASHCART) },
        { .text = "N64 系统信息", .action = set_menu_next_mode, .arg = (void *) (MENU_MODE_SYSTEM_INFO) },
        COMPONENT_CONTEXT_MENU_LIST_END,
    }
};


static void item_reset_selected(menu_t *menu) {
    item_count = bookkeeping_count(item_list, item_max);
    if (item_count == 0) {
        selected_item = -1;
    } else if (selected_item < 0) {
        selected_item = 0;
    } else if (selected_item >= item_count) {
        selected_item = item_count - 1;
    }
}

static void item_select(int target) {
    if (target >= item_count) {
        target = item_count - 1;
    }
    if (target < 0) {
        target = 0;
    }
    if ((item_count > 0) && (target != selected_item)) {
        selected_item = target;
        sound_play_effect(SFX_CURSOR);
    }
}

// 将被拿起的收藏项移到另一位置，中间的项依次移动一位
static void item_carry(menu_t *menu, int target) {
    if (target >= item_count) {
        target = item_count - 1;
    }
    if (target < 0) {
        target = 0;
    }
    while (selected_item < target) {
        bookkeeping_favorite_swap(&menu->bookkeeping, selected_item, selected_item + 1);
        selected_item++;
    }
    while (selected_item > target) {
        bookkeeping_favorite_swap(&menu->bookkeeping, selected_item, selected_item - 1);
        selected_item--;
    }
}

static void process(menu_t *menu) {
    if (ui_components_context_menu_process(menu, &settings_context_menu)) {
        return;
    }

    int step = menu->actions.go_fast ? LIST_FAST_STEP : 1;

    if (mode == LIST_MODE_REMOVE) {
        if (menu->actions.enter) {
            if (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
                bookkeeping_favorite_remove(&menu->bookkeeping, selected_item);
            } else {
                bookkeeping_history_remove(&menu->bookkeeping, selected_item);
            }
            item_reset_selected(menu);
            mode = LIST_MODE_BROWSE;
            sound_play_effect(SFX_SETTING);
        } else if (menu->actions.back) {
            mode = LIST_MODE_BROWSE;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    if (mode == LIST_MODE_MOVE) {
        if (menu->actions.go_up || menu->actions.go_down) {
            int from = selected_item;
            item_carry(menu, selected_item + (menu->actions.go_up ? -step : step));
            if (selected_item != from) {
                sound_play_effect(SFX_CURSOR);
            }
        } else if (menu->actions.enter) {
            bookkeeping_save(&menu->bookkeeping);
            mode = LIST_MODE_BROWSE;
            sound_play_effect(SFX_SETTING);
        } else if (menu->actions.back) {
            item_carry(menu, move_from);      // 回到原位；文件从未更改
            mode = LIST_MODE_BROWSE;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    if (menu->actions.settings) {
        ui_components_context_menu_show(&settings_context_menu);
        sound_play_effect(SFX_SETTING);
    } else if(menu->actions.go_down) {
        item_select(selected_item + step);
    } else if(menu->actions.go_up) {
        item_select(selected_item - step);
    } else if(menu->actions.enter && selected_item != -1) {

        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->load.load_favorite_id = selected_item;
            menu->load.load_history_id = -1;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->load.load_history_id = selected_item;
            menu->load.load_favorite_id = -1;
        }

        if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_DISK) {
            menu->next_mode = MENU_MODE_LOAD_DISK;
            sound_play_effect(SFX_ENTER);
        } else if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_PATCH) {
            menu->next_mode = MENU_MODE_LOAD_ROM_PATCH;
            sound_play_effect(SFX_ENTER);
        } else if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_ROM) {
            if (menu->load.rom_patch_selecting_rom) {
                path_free(menu->load.rom_path);
                menu->load.rom_path = path_clone(item_list[selected_item].primary_path);
                menu->load.load_history_id = -1;
                menu->load.load_favorite_id = -1;
                menu->load.rom_patch_selecting_rom = false;
                menu->load.rom_patch_rom_selected = true;
                menu->next_mode = MENU_MODE_LOAD_ROM_PATCH;
            } else {
                menu->next_mode = MENU_MODE_LOAD_ROM;
            }
            sound_play_effect(SFX_ENTER);
        }
    } else if (menu->actions.go_left) {
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->next_mode = MENU_MODE_HISTORY;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->next_mode = MENU_MODE_BROWSER;
        }
        sound_play_effect(SFX_CURSOR);
    } else if (menu->actions.go_right) {
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->next_mode = MENU_MODE_BROWSER;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->next_mode = MENU_MODE_FAVORITE;
        }
        sound_play_effect(SFX_CURSOR);
    } else if (menu->actions.options && selected_item != -1) {
        mode = LIST_MODE_REMOVE;
        sound_play_effect(SFX_SETTING);
    } else if (menu->actions.lz_context && (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) && (item_count > 1)) {
        mode = LIST_MODE_MOVE;
        move_from = selected_item;
        sound_play_effect(SFX_SETTING);
    }
}

static void draw_list(menu_t *menu, surface_t *display) {
    if (item_count == 0) {
        ui_components_main_text_draw(
            STL_DEFAULT,
            ALIGN_LEFT, VALIGN_TOP,
            "\n"
            "^%02X%s",
            STL_GRAY,
            (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE)
                ? "** 还没有收藏 **\n\n在文件列表中对着 ROM 按 R，\n或在游戏页面选择添加到收藏夹，即可添加到这里。"
                : "** 还没有玩过任何游戏 **"
        );
        return;
    }

    int starting_position = 0;
    if (item_count > LIST_ENTRIES && selected_item >= (LIST_ENTRIES / 2)) {
        starting_position = selected_item - (LIST_ENTRIES / 2);
        if (starting_position >= item_count - LIST_ENTRIES) {
            starting_position = item_count - LIST_ENTRIES;
        }
    }
    int visible_entries = item_count - starting_position;
    if (visible_entries > LIST_ENTRIES) {
        visible_entries = LIST_ENTRIES;
    }

    ui_components_list_scrollbar_draw(selected_item, item_count, LIST_ENTRIES);

    rdpq_paragraph_builder_begin(
        &(rdpq_textparms_t) {
            .width = VISIBLE_AREA_WIDTH - LIST_SCROLLBAR_WIDTH - (TEXT_MARGIN_HORIZONTAL * 2),
            .height = LAYOUT_ACTIONS_SEPARATOR_Y - VISIBLE_AREA_Y0 - (TEXT_MARGIN_VERTICAL * 2),
            .wrap = WRAP_ELLIPSES,
            .line_spacing = TEXT_LINE_SPACING_ADJUST,
        },
        FNT_DEFAULT,
        NULL
    );

    for (int i = 0; i < visible_entries; i++) {
        int index = starting_position + i;
        bookkeeping_item_t *item = &item_list[index];
        bool carried = (mode == LIST_MODE_MOVE) && (index == selected_item);
        int length;

        if (path_has_value(item->secondary_path)) {
            length = snprintf(row_text[i], sizeof(row_text[i]), "%3d  %s%s  +  %s", index + 1, carried ? "▲▼ " : "",
                              path_last_get(item->primary_path), path_last_get(item->secondary_path));
        } else {
            length = snprintf(row_text[i], sizeof(row_text[i]), "%3d  %s%s", index + 1, carried ? "▲▼ " : "",
                              path_has_value(item->primary_path) ? path_last_get(item->primary_path) : "");
        }
        if (length >= (int) sizeof(row_text[i])) {
            length = sizeof(row_text[i]) - 1;
        }

        rdpq_paragraph_builder_style(carried ? STL_YELLOW : STL_DEFAULT);
        rdpq_paragraph_builder_span(row_text[i], length);

        if ((i + 1) >= visible_entries) {
            break;
        }

        rdpq_paragraph_builder_newline();
    }

    rdpq_paragraph_t *layout = rdpq_paragraph_builder_end();

    int highlight_height = (layout->nlines > 0) ? ((layout->bbox.y1 - layout->bbox.y0) / layout->nlines) : 0;
    int highlight_y = VISIBLE_AREA_Y0 + TAB_HEIGHT + TEXT_MARGIN_VERTICAL + TEXT_OFFSET_VERTICAL + ((selected_item - starting_position) * highlight_height);

    ui_components_box_draw(
        FILE_LIST_HIGHLIGHT_X,
        highlight_y,
        FILE_LIST_HIGHLIGHT_X + FILE_LIST_HIGHLIGHT_WIDTH,
        highlight_y + highlight_height,
        FILE_LIST_HIGHLIGHT_COLOR
    );

    rdpq_paragraph_render(
        layout,
        VISIBLE_AREA_X0 + TEXT_MARGIN_HORIZONTAL,
        VISIBLE_AREA_Y0 + TEXT_MARGIN_VERTICAL + TAB_HEIGHT + TEXT_OFFSET_VERTICAL
    );

    rdpq_paragraph_free(layout);
}

static void draw(menu_t *menu, surface_t *display) {
    rdpq_attach(display, NULL);

    ui_components_background_draw();

    if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
        ui_components_tabs_common_draw(2);
    } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
        ui_components_tabs_common_draw(1);
    }

    ui_components_layout_draw_tabbed();

    draw_list(menu, display);

    if (mode == LIST_MODE_BROWSE) {
        hf_preview_draw();
    }

    if (mode == LIST_MODE_MOVE) {
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_LEFT, VALIGN_TOP,
            "A：放这里\nB：放回原处"
        );
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_RIGHT, VALIGN_TOP,
            "▲▼：移动\nC-▼▲：一次移动十项"
        );
    } else if (mode == LIST_MODE_REMOVE) {
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_LEFT, VALIGN_TOP,
            "A：移除\nB：保留"
        );
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_CENTER, VALIGN_TOP,
            "%s\n"
            "\n",
            (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE)
                ? "从收藏夹移除？"
                : "从历史记录移除？"
        );
    } else {
        if(selected_item != -1) {
            ui_components_actions_bar_text_draw(
                STL_DEFAULT,
                ALIGN_LEFT, VALIGN_TOP,
                "A：加载游戏\n%s",
                ((tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) && (item_count > 1))
                    ? "Z：移动" : ""
            );
            ui_components_actions_bar_text_draw(
                STL_DEFAULT,
                ALIGN_RIGHT, VALIGN_TOP,
                "R：移除\n\n"
            );
        }

        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_CENTER, VALIGN_TOP,
            "C-▼▲ 快速滚动 | ◀ 标签页 ▶\n\n"
        );
    }

    ui_components_context_menu_draw(&settings_context_menu);

    rdpq_detach_show();
}

void view_favorite_init (menu_t *menu) {
    tab_context = BOOKKEEPING_TAB_CONTEXT_FAVORITE;
    item_list = menu->bookkeeping.favorite_items;
    item_max = FAVORITES_COUNT;
    mode = LIST_MODE_BROWSE;
    selected_item = (menu->load.load_favorite_id >= 0 && menu->load.load_favorite_id < FAVORITES_COUNT)
        ? menu->load.load_favorite_id : 0;
    menu->load.load_favorite_id = -1;
    menu->load.load_history_id = -1;
    ui_components_context_menu_init(&settings_context_menu);

    item_reset_selected(menu);
    hf_preview_begin_tab();
}

void view_favorite_display (menu_t *menu, surface_t *display) {
    process(menu);
    if (menu->next_mode == MENU_MODE_FAVORITE) {
        hf_preview_follow(menu);
    }
    draw(menu, display);
    if ((menu->next_mode != MENU_MODE_FAVORITE) && (menu->next_mode != MENU_MODE_HISTORY)) {
        hf_preview_reset_all();
    }
}

void view_history_init (menu_t *menu) {
    tab_context = BOOKKEEPING_TAB_CONTEXT_HISTORY;
    item_list = menu->bookkeeping.history_items;
    item_max = HISTORY_COUNT;
    mode = LIST_MODE_BROWSE;
    selected_item = (menu->load.load_history_id >= 0 && menu->load.load_history_id < HISTORY_COUNT)
        ? menu->load.load_history_id : 0;
    menu->load.load_favorite_id = -1;
    menu->load.load_history_id = -1;
    ui_components_context_menu_init(&settings_context_menu);

    item_reset_selected(menu);
    hf_preview_begin_tab();
}

void view_history_display (menu_t *menu, surface_t *display) {
    process(menu);
    if (menu->next_mode == MENU_MODE_HISTORY) {
        hf_preview_follow(menu);
    }
    draw(menu, display);
    if ((menu->next_mode != MENU_MODE_FAVORITE) && (menu->next_mode != MENU_MODE_HISTORY)) {
        hf_preview_reset_all();
    }
}
