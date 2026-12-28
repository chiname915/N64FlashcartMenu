#ifndef MP2_AUDIO_H__
#define MP2_AUDIO_H__

#include <stdbool.h>

typedef struct mp2_audio_s mp2_audio_t;

/** 打开 MPEG-PS(.mpg) 内嵌 MP2 音轨，失败返回 NULL。 */
mp2_audio_t *mp2_audio_open(const char *path);

/** 停止并释放音轨资源。 */
void mp2_audio_close(mp2_audio_t *audio);

/** 在指定混音通道开始播放内嵌 MP2。 */
void mp2_audio_start(mp2_audio_t *audio, int channel);

/** 停止播放（保留对象，可再次 start）。 */
void mp2_audio_stop(mp2_audio_t *audio);

/** 返回当前音频时钟（秒）；音轨未播放时返回负值。 */
double mp2_audio_get_time(mp2_audio_t *audio);

/** 将正在播放的音轨定位到指定时间（秒）。 */
void mp2_audio_seek_time(mp2_audio_t *audio, double time_sec);

/** 在视频等待显示缓冲的空闲时间推进 PCM 预解码环（无音轨时立即返回）。 */
void mp2_audio_pump_active(void);

#endif /* MP2_AUDIO_H__ */
