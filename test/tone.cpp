/* The resampler: a stand-in decoder gives sine waves, and the 16 kHz output keeps what it should and drops what would alias. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "muse_mp3s.h"
#include "muse_pvmp3.h"
static double s_hz;
static long s_n;
static int s_rate;
size_t muse_pvmp3_size(void) { return 64; }
void muse_pvmp3_init(void *) {}
bool muse_mp3_head(const uint8_t *, muse_mp3_head_t *h) { h->bytes = 384; h->hz = s_rate; h->channels = 1; return true; }
static int s_steps;
bool muse_pvmp3_frame(void *, const uint8_t *, const muse_mp3_head_t *) { s_steps = 18; return true; }
int muse_pvmp3_pcm(void *, int16_t *pcm, int steps)
{
    steps = steps < s_steps ? steps : s_steps;
    s_steps -= steps;
    for (int i = 0; i < steps * MUSE_PVMP3_STEP; i++) pcm[i] = (int16_t)lrint(20000 * sin(2 * M_PI * s_hz * s_n++ / s_rate));
    return steps * MUSE_PVMP3_STEP;
}
static size_t pull(uint8_t *d, size_t n) { n = n > 100 ? 100 : n; memset(d, 0, n); return n; }
static double gain_db(int rate, double hz)
{
    s_hz = hz; s_n = 0; s_steps = 0; s_rate = rate;
    muse_mp3s_t *s = muse_mp3s_open();
    static int16_t out[16000];
    size_t got = 0;
    while (got < 16000) got += muse_mp3s_read(s, pull, out + got, 16000 - got < 320 ? 16000 - got : 320);
    double e = 0;
    for (int i = 1000; i < 16000; i++) e += (double)out[i] * out[i];
    long want = 16000L * rate / 16000;
    bool pace = labs(s_n - want) <= 1200;   /* a second out uses a second in */
    free(s);
    return pace ? 10 * log10(e / 15000 / (20000.0 * 20000 / 2) + 1e-12) : 99;
}
int main(void)
{
    double a = gain_db(24000, 1000), b = gain_db(24000, 5000), c = gain_db(24000, 10000), d = gain_db(16000, 1000), e = gain_db(48000, 1000);
    printf("tone: 24k 1kHz %.2f dB, 5kHz %.2f dB, 10kHz %.1f dB; 16k %.2f dB; 48k %.2f dB\n", a, b, c, d, e);
    return !(fabs(a) < .2 && fabs(b) < .3 && c < -45 && fabs(d) < .2 && fabs(e) < .3);
}
