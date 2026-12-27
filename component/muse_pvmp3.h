/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/*
 * Fixed-point mono MP3 decoding (OpenCORE pvmp3, see NOTICE), a frame at a time, its PCM in pieces.
 * Buffers for one channel only: 12,316 bytes of state (21,404 with two); stereo frames are refused.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MUSE_PVMP3_STEP 32     /* PCM comes in steps of this many samples */

typedef struct {
    int bytes;     /* of the whole frame */
    int hz, channels;
} muse_mp3_head_t;

size_t muse_pvmp3_size(void);
void muse_pvmp3_init(void *mem);
/* Reads a 4-byte header; false if it isn't a Layer III frame's. */
bool muse_mp3_head(const uint8_t *p, muse_mp3_head_t *h);
/* Decodes one frame, whose PCM muse_pvmp3_pcm() then gives; false for stereo or one it can't decode. */
bool muse_pvmp3_frame(void *mem, const uint8_t *frame, const muse_mp3_head_t *h);
/* Up to `steps` steps more of the frame's PCM; the samples, 0 when it's used up. All of it, before the next frame. */
int muse_pvmp3_pcm(void *mem, int16_t *pcm, int steps);

#ifdef __cplusplus
}
#endif
