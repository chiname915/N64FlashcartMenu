/**
 * @file mp2_audio.c
 * @brief 从 MPEG-PS(.mpg) 中解复用并播放内嵌 MPEG-1 Layer II (MP2) 音轨
 *
 * 复用 libdragon 内置 pl_mpeg 的 demuxer/audio decoder 符号（已链接在
 * libdragon.a 中），但使用较小的流缓冲，避免 4MB 主机内存紧张。
 *
 * 解码后的 PCM 会放入预解码环。混音回调正常只做内存拷贝；实际读盘
 * 和解码由主循环空闲时间（视频等待显示缓冲时）按时间预算推进，避免
 * 在 mixer_try_play 的必经路径上同步读 SD 卡/解码 MP2 导致画面卡顿。
 */

#include <libdragon.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "mp2_audio.h"
#include "fonts.h"

/* ---- libdragon 内置 pl_mpeg 的低层 API 声明（仅声明，实现位于 libdragon.a） ---- */
typedef struct plm_buffer_t plm_buffer_t;
typedef struct plm_demux_t plm_demux_t;
typedef struct plm_audio_t plm_audio_t;
typedef void (*plm_buffer_load_callback)(plm_buffer_t *self, void *user);

typedef struct {
    int type;
    double pts;
    size_t length;
    uint8_t *data;
} plm_packet_t;

#define PLM_AUDIO_SAMPLES_PER_FRAME 1152

typedef struct {
    double time;
    unsigned int count;
    float interleaved[PLM_AUDIO_SAMPLES_PER_FRAME * 2];
} plm_samples_t;

plm_buffer_t *plm_buffer_create_with_capacity(size_t capacity);
void plm_buffer_destroy(plm_buffer_t *self);
size_t plm_buffer_write(plm_buffer_t *self, uint8_t *bytes, size_t length);
void plm_buffer_signal_end(plm_buffer_t *self);
void plm_buffer_set_load_callback(plm_buffer_t *self,
    plm_buffer_load_callback fp, void *user);
void plm_buffer_rewind(plm_buffer_t *self);

plm_demux_t *plm_demux_create(plm_buffer_t *buffer, int destroy_when_done);
void plm_demux_destroy(plm_demux_t *self);
int plm_demux_has_headers(plm_demux_t *self);
int plm_demux_get_num_audio_streams(plm_demux_t *self);
int plm_demux_has_ended(plm_demux_t *self);
void plm_demux_rewind(plm_demux_t *self);
plm_packet_t *plm_demux_decode(plm_demux_t *self);

plm_audio_t *plm_audio_create_with_buffer(plm_buffer_t *buffer, int destroy_when_done);
void plm_audio_destroy(plm_audio_t *self);
int plm_audio_get_samplerate(plm_audio_t *self);
plm_samples_t *plm_audio_decode(plm_audio_t *self);
void plm_audio_rewind(plm_audio_t *self);

/* 8KB 分块读取 SD：单次阻塞时间短，配合 PCM 环不会造成明显掉帧 */
#define MP2_IO_CHUNK_SIZE            (8 * 1024)
/* 文件缓冲需能容纳一个最大 PES 包（65535 字节）+ 一个读取分块 */
#define MP2_FILE_BUFFER_SIZE_SMALL   (80 * 1024)
#define MP2_FILE_BUFFER_SIZE_LARGE   (136 * 1024)
#define MP2_AUDIO_BUFFER_SIZE_SMALL  (16 * 1024)
#define MP2_AUDIO_BUFFER_SIZE_LARGE  (32 * 1024)
#define MP2_AUDIO_PACKET_TYPE   0xC0 /* PES audio stream 0 */

/* PCM 预解码环：4MB 主机约 186ms，8MB 主机约 372ms 的 44.1kHz 立体声 */
#define MP2_RING_FRAMES_SMALL        (8192)
#define MP2_RING_FRAMES_LARGE        (16384)

struct mp2_audio_s {
    FILE *file;
    bool file_eof;
    bool audio_eof;
    uint8_t *io_buf;
    size_t io_chunk_size;

    plm_demux_t *demux;
    plm_audio_t *audio_dec;

    waveform_t wave;
    int mixer_channel;
    bool started;

    int16_t pcm[PLM_AUDIO_SAMPLES_PER_FRAME * 2];
    int16_t *ring;
    uint32_t ring_cap;
    uint32_t ring_mask;
    uint32_t ring_r;
    uint32_t ring_w;
    uint32_t ring_pos;          /* ring_r 对应的绝对采样位置（单声道帧数） */
    uint32_t samplerate;
};

static mp2_audio_t *mp2_active_audio = NULL;

/* plm_buffer_signal_end() 在空缓冲上不能标记 EOF，追加一个填充字节确保结束标志生效 */
static void mp2_signal_end(plm_buffer_t *buf) {
    uint8_t marker = 0;
    plm_buffer_write(buf, &marker, 1);
    plm_buffer_signal_end(buf);
}

static void mp2_file_load_cb(plm_buffer_t *buf, void *user) {
    mp2_audio_t *audio = (mp2_audio_t *)user;
    if (audio->file_eof) {
        return;
    }

    size_t n = fread(audio->io_buf, 1, audio->io_chunk_size, audio->file);
    if (n > 0) {
        plm_buffer_write(buf, audio->io_buf, n);
    } else {
        audio->file_eof = true;
        mp2_signal_end(buf);
    }
}

static void mp2_audio_load_cb(plm_buffer_t *buf, void *user) {
    mp2_audio_t *audio = (mp2_audio_t *)user;

    if (audio->audio_eof) {
        return;
    }

    plm_packet_t *packet;
    while ((packet = plm_demux_decode(audio->demux)) != NULL) {
        if (packet->type == MP2_AUDIO_PACKET_TYPE && packet->length > 0) {
            plm_buffer_write(buf, packet->data, packet->length);
            return;
        }
    }

    if (plm_demux_has_ended(audio->demux)) {
        mp2_signal_end(buf);
        audio->audio_eof = true;
    }
}

static void mp2_ring_reset(mp2_audio_t *audio) {
    audio->ring_r = 0;
    audio->ring_w = 0;
    audio->ring_pos = 0;
}

static void mp2_rewind(mp2_audio_t *audio) {
    if (audio->file) {
        fseek(audio->file, 0, SEEK_SET);
    }
    audio->file_eof = false;
    audio->audio_eof = false;
    if (audio->demux) {
        plm_demux_rewind(audio->demux);
    }
    if (audio->audio_dec) {
        plm_audio_rewind(audio->audio_dec);
    }
    mp2_ring_reset(audio);
}

/** 解码一帧 MP2 到 audio->pcm，返回帧数（0 表示结束/失败）。 */
static int mp2_decode_pcm_frame(mp2_audio_t *audio) {
    if (!audio->audio_dec || audio->audio_eof) return 0;

    for (int tries = 0; tries < 32; tries++) {
        plm_samples_t *samples = plm_audio_decode(audio->audio_dec);
        if (samples) {
            unsigned int count = samples->count;
            if (count > PLM_AUDIO_SAMPLES_PER_FRAME) {
                count = PLM_AUDIO_SAMPLES_PER_FRAME;
            }
            if (count == 0) continue;

            for (unsigned int i = 0; i < count * 2; i++) {
                float f = samples->interleaved[i];
                if (f > 1.0f) f = 1.0f;
                else if (f < -1.0f) f = -1.0f;
                audio->pcm[i] = (int16_t)(f * 32767.0f);
            }
            return (int)count;
        }
        if (!audio->demux || audio->audio_eof) {
            return 0;
        }
    }
    return 0;
}

static void mp2_ring_push(mp2_audio_t *audio, const int16_t *src, int count) {
    uint32_t w = audio->ring_w & audio->ring_mask;
    uint32_t first = audio->ring_cap - w;
    if (first > (uint32_t)count) first = (uint32_t)count;
    memcpy(&audio->ring[(size_t)w * 2], src,
        (size_t)first * 2 * sizeof(int16_t));
    if ((uint32_t)count > first) {
        memcpy(audio->ring, src + (size_t)first * 2,
            (size_t)((uint32_t)count - first) * 2 * sizeof(int16_t));
    }
    audio->ring_w += (uint32_t)count;
}

static void mp2_ring_pop(mp2_audio_t *audio, int16_t *dst, int count) {
    uint32_t r = audio->ring_r & audio->ring_mask;
    uint32_t first = audio->ring_cap - r;
    if (first > (uint32_t)count) first = (uint32_t)count;
    memcpy(dst, &audio->ring[(size_t)r * 2],
        (size_t)first * 2 * sizeof(int16_t));
    if ((uint32_t)count > first) {
        memcpy(dst + (size_t)first * 2, audio->ring,
            (size_t)((uint32_t)count - first) * 2 * sizeof(int16_t));
    }
    audio->ring_r += (uint32_t)count;
    audio->ring_pos += (uint32_t)count;
}

/** 解码一帧并放入环。返回 1=成功，0=结束/失败，-1=环空间不足。 */
static int mp2_ring_fill_one(mp2_audio_t *audio) {
    if (!audio->ring) return 0;
    uint32_t used = audio->ring_w - audio->ring_r;
    if ((audio->ring_cap - used) < PLM_AUDIO_SAMPLES_PER_FRAME) {
        return -1;
    }
    int count = mp2_decode_pcm_frame(audio);
    if (count <= 0) {
        audio->audio_eof = true;
        return 0;
    }
    mp2_ring_push(audio, audio->pcm, count);
    return 1;
}

static void mp2_audio_pump_internal(mp2_audio_t *audio, int max_frames) {
    if (!audio || !audio->started || !audio->ring || audio->audio_eof) return;

    uint32_t high_water = audio->ring_cap - (PLM_AUDIO_SAMPLES_PER_FRAME * 2);
    while (max_frames-- > 0) {
        uint32_t used = audio->ring_w - audio->ring_r;
        if (used >= high_water) break;
        /* 每次最多解一帧，单片约 26ms 音频，把阻塞分散到多帧空闲时间里 */
        if (mp2_ring_fill_one(audio) <= 0) break;
    }
}

void mp2_audio_pump_active(void) {
    /* 视频 wait-loop 每轮只补一帧，避免单次 poll 长时间占用 */
    mp2_audio_pump_internal(mp2_active_audio, 1);
}

static void mp2_wave_zero(samplebuffer_t *sbuf, int wlen) {
    if (wlen <= 0) return;
    int16_t *out = (int16_t *)samplebuffer_append(sbuf, wlen);
    memset(out, 0, (size_t)wlen * 2 * sizeof(int16_t));
}

/** 从曲目起点解码并丢弃 target 之前的帧，环起始位置定位到 target。 */
static bool mp2_seek_to(mp2_audio_t *audio, uint32_t target) {
    mp2_rewind(audio);
    uint32_t remaining = target;
    while (remaining > 0) {
        int count = mp2_decode_pcm_frame(audio);
        if (count <= 0) {
            audio->audio_eof = true;
            return false;
        }
        if (remaining >= (uint32_t)count) {
            remaining -= (uint32_t)count;
        } else {
            mp2_ring_push(audio, audio->pcm + (size_t)remaining * 2,
                count - (int)remaining);
            remaining = 0;
        }
    }
    audio->ring_pos = target;
    return true;
}

static void mp2_wave_read(void *ctx, samplebuffer_t *sbuf,
    int wpos, int wlen, bool seeking) {
    mp2_audio_t *audio = (mp2_audio_t *)ctx;

    if (seeking && (uint32_t)wpos != audio->ring_pos) {
        uint32_t target = (wpos > 0) ? (uint32_t)wpos : 0;
        if (!mp2_seek_to(audio, target)) {
            mp2_wave_zero(sbuf, wlen);
            return;
        }
    }

    while (wlen > 0) {
        uint32_t used = audio->ring_w - audio->ring_r;
        if (used == 0) {
            if (audio->audio_eof || (mp2_ring_fill_one(audio) <= 0)) {
                audio->audio_eof = true;
                mp2_wave_zero(sbuf, wlen);
                return;
            }
            used = audio->ring_w - audio->ring_r;
        }

        int take = ((uint32_t)wlen < used) ? wlen : (int)used;
        int16_t *out = (int16_t *)samplebuffer_append(sbuf, take);
        mp2_ring_pop(audio, out, take);
        wlen -= take;
    }
}

mp2_audio_t *mp2_audio_open(const char *path) {
    if (!path) return NULL;

    mp2_audio_t *audio = calloc(1, sizeof(*audio));
    if (!audio) return NULL;

    audio->file = fopen(path, "rb");
    if (!audio->file) {
        free(audio);
        return NULL;
    }

    const bool expanded = fonts_expanded_budget();
    audio->io_chunk_size = MP2_IO_CHUNK_SIZE;
    audio->io_buf = malloc(audio->io_chunk_size);
    if (!audio->io_buf) goto fail;

    uint32_t ring_frames = expanded
        ? MP2_RING_FRAMES_LARGE : MP2_RING_FRAMES_SMALL;
    audio->ring = malloc((size_t)ring_frames * 2 * sizeof(int16_t));
    if (!audio->ring) goto fail;
    audio->ring_cap = ring_frames;
    audio->ring_mask = ring_frames - 1;
    mp2_ring_reset(audio);

    size_t file_buffer_size = expanded
        ? MP2_FILE_BUFFER_SIZE_LARGE : MP2_FILE_BUFFER_SIZE_SMALL;
    size_t audio_buffer_size = expanded
        ? MP2_AUDIO_BUFFER_SIZE_LARGE : MP2_AUDIO_BUFFER_SIZE_SMALL;

    plm_buffer_t *file_buf = plm_buffer_create_with_capacity(file_buffer_size);
    if (!file_buf) goto fail;
    plm_buffer_set_load_callback(file_buf, mp2_file_load_cb, audio);
    audio->demux = plm_demux_create(file_buf, 1);
    if (!audio->demux) {
        plm_buffer_destroy(file_buf);
        goto fail;
    }

    if (!plm_demux_has_headers(audio->demux) ||
        plm_demux_get_num_audio_streams(audio->demux) <= 0) {
        goto fail;
    }

    plm_buffer_t *audio_buf = plm_buffer_create_with_capacity(audio_buffer_size);
    if (!audio_buf) goto fail;
    plm_buffer_set_load_callback(audio_buf, mp2_audio_load_cb, audio);
    audio->audio_dec = plm_audio_create_with_buffer(audio_buf, 1);
    if (!audio->audio_dec) {
        plm_buffer_destroy(audio_buf);
        goto fail;
    }

    int samplerate = plm_audio_get_samplerate(audio->audio_dec);
    if (samplerate <= 0) goto fail;
    audio->samplerate = (uint32_t)samplerate;

    audio->wave = (waveform_t){
        .name = "mp2",
        .bits = 16,
        .channels = 2,
        .frequency = (float)audio->samplerate,
        .len = WAVEFORM_UNKNOWN_LEN,
        .loop_len = 0,
        .append_units = PLM_AUDIO_SAMPLES_PER_FRAME,
        .read = mp2_wave_read,
        .ctx = audio,
    };

    return audio;

fail:
    if (audio->audio_dec) {
        plm_audio_destroy(audio->audio_dec);
    }
    if (audio->demux) {
        plm_demux_destroy(audio->demux);
    }
    if (audio->file) {
        fclose(audio->file);
    }
    free(audio->io_buf);
    free(audio->ring);
    free(audio);
    return NULL;
}

void mp2_audio_start(mp2_audio_t *audio, int channel) {
    if (!audio || audio->started) return;
    audio->mixer_channel = channel;
    audio->started = true;
    mp2_active_audio = audio;

    /* 播放开始前先预解几帧，避免首轮 mixer_try_play 同步读盘/解码 */
    for (int i = 0; i < 3; i++) {
        if (mp2_ring_fill_one(audio) <= 0) break;
    }

    mixer_ch_play(channel, &audio->wave);
    mixer_ch_set_vol(channel, 1.0f, 1.0f);
}

void mp2_audio_stop(mp2_audio_t *audio) {
    if (!audio || !audio->started) return;
    if (mp2_active_audio == audio) {
        mp2_active_audio = NULL;
    }
    audio->started = false;
    mixer_ch_stop(audio->mixer_channel);
}

double mp2_audio_get_time(mp2_audio_t *audio) {
    if (!audio || !audio->started || audio->samplerate == 0 ||
        !mixer_ch_playing(audio->mixer_channel)) {
        return -1.0;
    }
    {
        uint32_t used = audio->ring_w - audio->ring_r;
        mp2_audio_pump_internal(audio,
            (used < (uint32_t)(PLM_AUDIO_SAMPLES_PER_FRAME * 2)) ? 2 : 1);
    }
    /* mixer_ch_get_pos() tracks mixed samples written ahead to the audio
       queue, not samples that have already left the DAC. Subtract the
       queued AI buffers so video sync does not treat audio as far ahead
       and constantly skip/seek frames. */
    double mixed_time = mixer_ch_get_pos(audio->mixer_channel) / (double)audio->samplerate;
    int output_rate = audio_get_frequency();
    double queued_time = 0.0;
    if (output_rate > 0) {
        queued_time = (double)audio_get_queued_buffers() *
            (double)audio_get_buffer_length() / (double)output_rate;
    }
    double time = mixed_time - queued_time;
    return time > 0.0 ? time : 0.0;
}

void mp2_audio_seek_time(mp2_audio_t *audio, double time_sec) {
    if (!audio || !audio->started || !audio->samplerate || !isfinite(time_sec)) {
        return;
    }
    if (time_sec < 0.0) time_sec = 0.0;
    mixer_ch_set_pos(audio->mixer_channel, time_sec * (double)audio->samplerate);
}

void mp2_audio_close(mp2_audio_t *audio) {
    if (!audio) return;
    mp2_audio_stop(audio);
    if (audio->audio_dec) {
        plm_audio_destroy(audio->audio_dec);
    }
    if (audio->demux) {
        plm_demux_destroy(audio->demux);
    }
    if (audio->file) {
        fclose(audio->file);
    }
    free(audio->io_buf);
    free(audio->ring);
    free(audio);
}
