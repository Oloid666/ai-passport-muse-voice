/* The ring in blocks (the real muse_reply_voice.c) against the one in one piece it was before: the same random bytes in,
 * the same out, whatever the sizes; across blocks, full, empty, round the end and past 2^32. */
#include "muse_reply_voice.c"
#undef free
#undef muse_mp3s_open
#include <stdarg.h>

refused_cb s_refused_cb;
pthread_mutex_t s_ints = PTHREAD_MUTEX_INITIALIZER;

size_t heap_free, heap_block = 77000;
bool speaker_on = true;
int volume = 50;
char s_log[8000];
static int64_t s_now = 1000;
static int s_out, s_rtc;
int64_t esp_timer_get_time(void) { return s_now; }
static int s_waits;                    /* what's said while Link waits for room: all of it, after 0.8 s */
static void said_all(void);
void vTaskDelay(int ms) { s_now += ms * 1000; if (++s_waits % 40 == 0) said_all(); }
bool muse_link_req_ready(void) { return true; }
void muse_link_req_cancel(int64_t id) { (void)id; }
int64_t muse_link_req_open(const char *v, const char *p, const char *const *h, bool e, muse_link_req_cb cb, void *ctx)
{
    (void)v; (void)p; (void)h; (void)e; (void)cb; (void)ctx;
    return 1;
}
muse_mp3s_t *test_mp3s_open(void) { s_out++; return malloc(1); }
size_t muse_mp3s_read(muse_mp3s_t *s, muse_mp3s_pull_t pull_, int16_t *pcm, size_t n) { (void)s; (void)pull_; (void)pcm; (void)n; return 0; }
void muse_mp3s_stats(const muse_mp3s_t *s, uint32_t *f, uint32_t *b, int *hz, int *peak) { (void)s; *f = *b = 0; *hz = *peak = 0; }
bool esp_ptr_in_rtc_dram_fast(const void *p) { (void)p; return false; }
void *heap_caps_malloc_prefer(size_t n, size_t num, ...) { (void)num; if (s_rtc) s_rtc--; s_out++; return malloc(n); }
void *heap_caps_malloc(size_t n, int caps) { (void)caps; s_out++; return malloc(n); }
void test_free(void *p) { if (p) s_out--; free(p); }

static uint32_t s_seed = 1;
static uint32_t rnd(uint32_t n) { s_seed ^= s_seed << 13; s_seed ^= s_seed >> 17; s_seed ^= s_seed << 5; return s_seed % n; }

/* As it was, in one piece. */
static uint8_t old_ring[RING];
static uint32_t old_head, old_tail;
static void old_put(const uint8_t *data, uint32_t k, uint32_t size)
{
    uint32_t off = old_head & (size - 1), first = size - off < k ? size - off : k;
    memcpy(old_ring + off, data, first);
    memcpy(old_ring, data + first, k - first);
    old_head += k;
}
static size_t old_pull(uint8_t *dst, size_t n, uint32_t size)
{
    uint32_t have = old_head - old_tail;
    if (n > have) n = have;
    uint32_t off = old_tail & (size - 1);
    size_t first = size - off < n ? size - off : n;
    memcpy(dst, old_ring + off, first);
    memcpy(dst + first, old_ring, n - first);
    old_tail += n;
    return n;
}

static void said_all(void)
{
    int16_t pcm[320];
    muse_reply_voice_read(pcm, 320);
    s_v.tail = s_v.head;
}

int main(void)
{
    static uint8_t in[RING], a[RING + 9], b[RING + 9];
    unsigned full = 0, empty = 0, round = 0, across = 0, past = 0;
    for (int t = 0; t < 36; t++) {
        uint32_t size = RING;
        heap_free = KEEP_FREE + DECODER_BYTES + size;
        s_rtc = t % 9;
        if (!muse_reply_voice_start("m", "x", 1) || s_out != (int)(size / BLOCK) + 1) return 1;
        s_v.status = 200;
        s_v.head = s_v.tail = old_head = old_tail = t % 2 ? 0u - rnd(100000) : rnd(100000);
        for (int i = 0; i < 20000; i++) {
            uint32_t space = size - used(), most = i % 5 ? 700 : size;
            uint32_t k = i % 50 == 7 ? space : rnd(most + 1);   /* now and then to the brim */
            if (k > space) k = space;
            for (uint32_t j = 0; j < k; j++) in[j] = (uint8_t)rnd(256);
            if ((s_v.head & (size - 1)) + k > size) round++;
            if (s_v.head % BLOCK + k > BLOCK) across++;
            if (s_v.head + k < s_v.head) past++;
            on_mp3((void *)(uintptr_t)s_gen, 0, in, k, false);
            old_put(in, k, size);
            if (used() == size) full++;
            size_t n = i % 50 == 31 ? size + 9 : rnd(most + 1);   /* and to the last */
            memset(a, 0xa5, sizeof(a));
            memset(b, 0xa5, sizeof(b));
            size_t x = pull(a, n), y = old_pull(b, n, size);
            if (x != y || memcmp(a, b, sizeof(a)) || s_v.head != old_head || s_v.tail != old_tail || s_v.stuck) {
                printf("ring FAILED: %u B, step %d\n", (unsigned)size, i);
                return 1;
            }
            if (!used()) empty++;
        }
        muse_reply_voice_stop();
        if (s_out) return 1;
    }
    /* When it starts talking: {bytes at first, more bytes, ms after the first, the ms it starts at}. */
    static const struct { uint32_t first, more; int at, starts; const char *what; } S[] = {
        { 8192, 0, 0, 0, "a full ring" },            { 6144, 0, 0, 200, "6 KB" },          { 6143, 0, 0, 700, "just under 6 KB" },
        { 4096, 0, 0, 700, "half the ring" },        { 4096, 2048, 100, 300, "4 KB, then 6" }, { 4096, 4096, 100, 100, "4 KB, then full" },
        { 4096, 2048, 600, 700, "4 KB, 6 late" },    { 4095, 0, 0, -1, "under half" },     { 4095, 1, 100, 800, "half, later" },
    };
    int16_t pcm[320];
    memset(in, 0, sizeof(in));
    for (unsigned c = 0; c < sizeof(S) / sizeof(S[0]); c++) {
        if (!muse_reply_voice_start("m", "x", 1)) return 1;
        s_v.ask_at = 0;
        s_v.inflight = true;
        s_v.status = 200;
        on_mp3((void *)(uintptr_t)s_gen, 0, in, S[c].first, false);
        int at = -1;
        for (int ms = 0; ms <= 1500 && at < 0; ms += 20, s_now += 20000) {
            if (S[c].more && ms == S[c].at) on_mp3((void *)(uintptr_t)s_gen, 0, in, S[c].more, false);
            muse_reply_voice_read(pcm, 320);
            if (s_v.started) at = ms;
        }
        if (at != S[c].starts) {
            printf("ring FAILED: %s: starts talking at %d ms, not %d\n", S[c].what, at, S[c].starts);
            return 1;
        }
        muse_reply_voice_stop();
    }
    /* All of it in, however little: at once. */
    s_log[0] = 0;
    if (!muse_reply_voice_start("m", "x", 1)) return 1;
    s_v.ask_at = 0;
    s_v.status = 200;
    s_v.inflight = true;
    on_mp3((void *)(uintptr_t)s_gen, 0, in, 500, false);
    on_mp3((void *)(uintptr_t)s_gen, 0, NULL, 0, true);
    muse_reply_voice_read(pcm, 320);
    if (!strstr(s_log, "speaking")) { printf("ring FAILED: a short one waits\n"); return 1; }
    muse_reply_voice_stop();
    /* How it came in, told at the end: when it got here, though it has to wait for room; that isn't a wait for more, and
     * the one it's stopped in is. */
#define FEED(ms, n) (s_now += (ms) * 1000, on_mp3((void *)(uintptr_t)s_gen, 0, in, n, false))
#define SAID(n) (pull(b, n), s_v.t_moved = s_now, muse_reply_voice_read(pcm, 320))
    for (int late = 0; late < 2; late++) {
        if (!muse_reply_voice_start("m", "x", 1)) return 1;
        s_log[0] = 0;
        s_v.ask_at = 0;
        s_v.inflight = true;
        s_v.status = 200;
        FEED(500, 4000); FEED(400, 7000);            /* full: it speaks as the rest waits, 1.7 s after the text */
        SAID(RING); FEED(100, 7000); FEED(50, 7000); /* 0.1 and 0.15 s after that; the last of it is in at 0.95 */
        SAID(RING); FEED(299, 50); FEED(750, 60); FEED(1, 70);    /* 1.249, 1.999 and 2.0 */
        SAID(RING); FEED(999, 80); FEED(1, 90);      /* 2.999, and 3.0: not told */
        s_now += late ? 1000000 : 300000;
        muse_reply_voice_stop();
        if (!strstr(s_log, late ? "came in: 11000 B before it spoke, then 14000, 110, 150 B in its first 3 s; waited 1000 ms for "
                                  "more at most, from 4700 ms after the text"
                                : "came in: 11000 B before it spoke, then 14000, 110, 150 B in its first 3 s; waited 999 ms for "
                                  "more at most, from 3700 ms after the text")) {
            printf("ring FAILED: how it came in: %s", s_log);
            return 1;
        }
    }
    if (!full || !empty || !round || !across || !past) return 1;
    printf("ring ok: full %u times, empty %u, round the end %u, across blocks %u, past 2^32 %u\n", full, empty, round, across, past);
    return 0;
}
