/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/* A thin wrapper around the pvmp3 core (muse_pvmp3.h). */
#include <string.h>

#include "muse_pvmp3.h"
#include "pvmp3_framedecoder.h"
#include "pvmp3decoder_api.h"

static_assert(CHAN == 1, "pvmp3 without the mono change: scripts/fetch_decoder.sh");

size_t muse_pvmp3_size(void)
{
    return (size_t)pvmp3_decoderMemRequirements();
}

void muse_pvmp3_init(void *mem)
{
    tPVMP3DecoderExternal e;
    memset(&e, 0, sizeof(e));
    e.equalizerType = flat;
    pvmp3_InitDecoder(&e, mem);
}

bool muse_mp3_head(const uint8_t *p, muse_mp3_head_t *h)
{
    static const uint16_t V1[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
    static const uint16_t V2[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
    static const uint16_t HZ[4] = {44100, 48000, 32000, 0};
    if (p[0] != 0xff || (p[1] & 0xe0) != 0xe0) return false;
    int ver = (p[1] >> 3) & 3, layer = (p[1] >> 1) & 3;   /* ver: 3 MPEG-1, 2 MPEG-2, 0 MPEG-2.5 */
    int hz = HZ[(p[2] >> 2) & 3], kbps = (ver == 3 ? V1 : V2)[p[2] >> 4];
    if (ver == 1 || layer != 1 || !hz || !kbps) return false;
    if (ver == 2) hz /= 2;
    if (ver == 0) hz /= 4;
    h->hz = hz;
    h->channels = (p[3] >> 6) == 3 ? 1 : 2;
    h->bytes = (ver == 3 ? 144000 : 72000) * kbps / hz + ((p[2] >> 1) & 1);
    return true;
}

bool muse_pvmp3_frame(void *mem, const uint8_t *frame, const muse_mp3_head_t *h)
{
    if (h->channels != 1) return false;   /* one channel of buffers: stereo would write past them */
    tPVMP3DecoderExternal e;
    memset(&e, 0, sizeof(e));
    e.pInputBuffer = const_cast<uint8_t *>(frame);
    e.inputBufferCurrentLength = h->bytes;
    e.outputFrameSize = 1152;   /* never written to here */
    e.equalizerType = flat;
    e.crcEnabled = 1;
    return pvmp3_framedecoder(&e, mem) == NO_DECODING_ERROR;
}

int muse_pvmp3_pcm(void *mem, int16_t *pcm, int steps)
{
    return pvmp3_synthesize(mem, pcm, steps) * MUSE_PVMP3_STEP;
}
