/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/* MP3 stream -> 16 kHz mono PCM (muse_mp3s.h). */
#include <stdlib.h>
#include <string.h>

#include "muse_mp3s.h"
#include "muse_pvmp3.h"

#define FRAME_MAX 768    /* any at 24 kHz and under; MPEG-1 to 192 kbps. The server's are 384 */
#define STEPS 4          /* PCM decoded at a time: 128 samples, 5 ms at 24 kHz */
#define TAPS 24
#define HIST (TAPS - 1)

/* 24 -> 16 kHz: low-pass at 48 kHz (Kaiser, flat to 6 kHz, -41 dB from 9 kHz), then every third. 24 taps a phase, Q15. */
static const int16_t FIR[2][TAPS] = {
    {-29, 64, 47, -280, 214, 440, -985, 147, 1943, -2589, -1645, 13708, 19639, 5159, -4083, 264, 1601, -962, -246, 561, -170, -137, 113, -5},
    {-5, 113, -137, -170, 561, -246, -962, 1601, 264, -4083, 5159, 19639, 13708, -1645, -2589, 1943, 147, -985, 440, 214, -280, 47, 64, -29}};

struct muse_mp3s {
    uint8_t in[FRAME_MAX];
    size_t have;
    uint32_t skip;           /* bytes of an ID3 tag still to skip */
    int hz;
    uint32_t frames, bad;
    int peak;
    /* Resampling: pcm starts with the last HIST samples of the piece before. pos: where the next output is in this one, in
     * 1/16000 of an input sample. */
    uint32_t count, pos;
    int16_t pcm[HIST + STEPS * MUSE_PVMP3_STEP];
    uint64_t dec[1];         /* the decoder's state follows */
};

extern "C" muse_mp3s_t *muse_mp3s_open(void)
{
    size_t n = offsetof(muse_mp3s, dec) + muse_pvmp3_size();
    muse_mp3s_t *s = (muse_mp3s_t *)malloc(n);
    if (!s) return NULL;
    memset(s, 0, n);
    muse_pvmp3_init(s->dec);
    return s;
}

static void drop(muse_mp3s_t *s, size_t k)
{
    memmove(s->in, s->in + k, s->have - k);
    s->have -= k;
}

static bool fill(muse_mp3s_t *s, muse_mp3s_pull_t pull, size_t want)
{
    while (s->have < want) {
        size_t k = pull(s->in + s->have, want - s->have);
        if (!k) return false;
        s->have += k;
    }
    return true;
}

/* The next piece of the frame's PCM; false when it's used up. */
static bool next_piece(muse_mp3s_t *s)
{
    int n = muse_pvmp3_pcm(s->dec, s->pcm + HIST, STEPS);
    if (n <= 0) return false;
    s->count = (uint32_t)n;
    for (int i = 0; i < n; i++) {
        int v = s->pcm[HIST + i] < 0 ? -(int)s->pcm[HIST + i] : s->pcm[HIST + i];
        if (v > s->peak) s->peak = v;
    }
    return true;
}

/* Decodes the next frame; false when the data runs out (what came is kept). */
static bool next_frame(muse_mp3s_t *s, muse_mp3s_pull_t pull)
{
    for (;;) {
        while (s->skip) {
            size_t k = s->skip < sizeof(s->in) ? s->skip : sizeof(s->in);
            k = pull(s->in, k);
            if (!k) return false;
            s->skip -= k;
        }
        if (!fill(s, pull, 10)) return false;
        if (!memcmp(s->in, "ID3", 3)) {
            s->skip = ((s->in[6] & 127u) << 21) | ((s->in[7] & 127u) << 14) | ((s->in[8] & 127u) << 7) | (s->in[9] & 127u);
            s->have = 0;
            continue;
        }
        muse_mp3_head_t h;
        if (!muse_mp3_head(s->in, &h) || h.bytes < 24 || h.bytes > FRAME_MAX || (s->hz && h.hz != s->hz)) {
            drop(s, 1);
            continue;
        }
        if (!fill(s, pull, (size_t)h.bytes)) return false;
        s->frames++;
        if (!muse_pvmp3_frame(s->dec, s->in, &h)) {
            s->bad++;
            drop(s, 1);   /* maybe not a real header: look on from the next byte */
            continue;
        }
        drop(s, (size_t)h.bytes);
        s->hz = h.hz;
        return true;
    }
}

extern "C" size_t muse_mp3s_read(muse_mp3s_t *s, muse_mp3s_pull_t pull, int16_t *out, size_t n)
{
    size_t o = 0;
    while (o < n) {
        uint32_t end = s->count * 16000u;
        if (s->pos >= end) {
            /* used up: its tail becomes the next piece's history */
            memmove(s->pcm, s->pcm + s->count, HIST * sizeof(int16_t));
            s->pos -= end;
            s->count = 0;
            while (!next_piece(s)) {
                if (!next_frame(s, pull)) return o;
            }
            continue;
        }
        uint32_t i = s->pos / 16000u, frac = s->pos % 16000u;
        const int16_t *x = s->pcm + HIST + i;   /* the newest sample, read backwards */
        if (s->hz == 24000) {
            const int16_t *c = FIR[frac ? 1 : 0];
            int32_t acc = 1 << 14;   /* the taps' magnitudes sum to 55031: times 32768 still fits */
            for (int k = 0; k < TAPS; k++) acc += (int32_t)c[k] * x[-k];
            acc >>= 15;
            out[o++] = (int16_t)(acc > 32767 ? 32767 : acc < -32768 ? -32768 : acc);
        } else {
            out[o++] = (int16_t)(x[-1] + ((int32_t)(x[0] - x[-1]) * (int32_t)(frac >> 1)) / 8000);
        }
        s->pos += (uint32_t)s->hz;
    }
    return o;
}

extern "C" void muse_mp3s_stats(const muse_mp3s_t *s, uint32_t *frames, uint32_t *bad, int *hz, int *peak)
{
    *frames = s->frames;
    *bad = s->bad;
    *hz = s->hz;
    *peak = s->peak;
}
