/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/* MP3 stream -> 16 kHz mono PCM. No ESP-IDF in it, so it is tested on a computer. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct muse_mp3s muse_mp3s_t;
/* Copies up to n bytes of MP3 to dst; how many it had (0: none now). */
typedef size_t (*muse_mp3s_pull_t)(uint8_t *dst, size_t n);
muse_mp3s_t *muse_mp3s_open(void);   /* about 13.4 KB of heap, NULL without it; free() it */
/* Decodes up to n samples at 16 kHz; fewer when the data runs out, and it goes on from there next time. */
size_t muse_mp3s_read(muse_mp3s_t *s, muse_mp3s_pull_t pull, int16_t *out, size_t n);
/* Frames, frames it couldn't decode, the sample rate, and the loudest sample (0: silence). */
void muse_mp3s_stats(const muse_mp3s_t *s, uint32_t *frames, uint32_t *bad, int *hz, int *peak);
#ifdef __cplusplus
}
#endif
