/* muse_reply_voice.c and the real decoder against a stand-in Link: another thread hands over a real MP3 a chunk at a
 * time, as Link's session task does. Time runs 10 times as fast. */
#define _GNU_SOURCE
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "esp_heap_caps.h"
#undef free
#undef muse_mp3s_open
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "muse_link.h"
#include "muse_mp3s.h"
#include "muse_reply_voice.h"

#define SPEED 10
size_t heap_free = 92000, heap_block = 77000;
bool speaker_on = true;
int volume = 50;
int64_t esp_timer_get_time(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (t.tv_sec * 1000000LL + t.tv_nsec / 1000) * SPEED;
}
void vTaskDelay(int ms) { if (sched_off) exit(8); usleep((useconds_t)ms * 1000 / SPEED); }

/* Room for so many of Link's records beside the decoder and the ring; how many are tried, and held by Link for now. */
static int s_rooms = 2, s_records;
static volatile int s_held;
/* The component's memory: how much of it is out, RTC memory for so many blocks, and which take is refused (0: none). */
static int s_out, s_rtc = 7, s_rtc_out, s_takes_mem, s_refuse_mem;
static void *s_rtc_at[64];
refused_cb s_refused_cb;
pthread_mutex_t s_ints = PTHREAD_MUTEX_INITIALIZER;
static void *taken(void *p) { if (p) s_out++; return p; }
/* As ESP-IDF's: a refusal is told once, with the last caps, not for each that was tried. */
static void *refused(size_t n, uint32_t caps) { s_refused_cb(n, caps, "test"); return NULL; }
muse_mp3s_t *test_mp3s_open(void)
{
    if (!sched_off || s_out) exit(9);   /* Link, let run, could ask for the last room; and nothing is left of the last try */
    s_takes_mem = 1;
    return s_refuse_mem == 1 ? refused(13448, 2) : taken(muse_mp3s_open());
}
void *heap_caps_malloc(size_t n, int caps)
{
    if (n != 8365 || caps != (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) || !sched_off) exit(10);
    if (s_records >= s_rooms - s_held) return refused(n, 0x804);
    s_records++;
    return taken(malloc(n));
}
void *heap_caps_malloc_prefer(size_t n, size_t num, ...)
{
    va_list v;
    va_start(v, num);
    uint32_t a = va_arg(v, uint32_t), b = va_arg(v, uint32_t);
    va_end(v);
    if (num != 2 || a != MALLOC_CAP_RTCRAM || b != (MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT)) exit(7);
    if (s_rtc_out < s_rtc) return s_rtc_at[s_rtc_out++] = taken(malloc(n));
    return ++s_takes_mem == s_refuse_mem ? refused(n, b) : taken(malloc(n));
}
bool esp_ptr_in_rtc_dram_fast(const void *p)
{
    for (int i = 0; i < s_rtc_out; i++) if (s_rtc_at[i] == p) return true;
    return false;
}
void test_free(void *p)
{
    if (!p) return;
    s_out--;
    if (sched_off && s_records) s_records--;   /* they go first */
    for (int i = 0; i < s_rtc_out; i++) if (s_rtc_at[i] == p) { s_rtc_at[i] = s_rtc_at[--s_rtc_out]; break; }
    free(p);
}

static uint8_t *s_mp3;
static size_t s_len;
/* The server: ids it takes, refusals before it has the speech, and how it sends it. */
char s_log[8000];
static const char *s_takes = "m1";
static int s_refuse, s_refuse_with = 404, s_opens, s_cancels, s_cut_at, s_pause_at, s_pause_ms = 20000, s_late_end;
static bool s_link = true, s_silent;
static volatile int s_live;
typedef struct { muse_link_req_cb cb; void *ctx; int status; } ask_t;

bool muse_link_req_ready(void) { return s_link; }
void muse_link_req_cancel(int64_t id) { (void)id; s_cancels++; }

static void *serve(void *arg)
{
    ask_t a = *(ask_t *)arg;
    free(arg);
    vTaskDelay(300);
    if (s_silent) {
        vTaskDelay(20000);
    } else if (a.status < 0) {
        a.cb(a.ctx, a.status, NULL, 0, true);
    } else if (a.status != 200) {
        a.cb(a.ctx, a.status, (const uint8_t *)"{\"ok\":false}", 12, true);
    } else {
        a.cb(a.ctx, 200, NULL, 0, false);
        size_t o = 0;
        for (; o < s_len; o += 8192) {
            if (s_cut_at && o >= (size_t)s_cut_at) break;
            if (s_pause_at && o >= (size_t)s_pause_at) {
                vTaskDelay(s_pause_ms);
                if (s_pause_ms < 3000) s_pause_at = 0;   /* a gap, not the end */
            }
            a.cb(a.ctx, 0, s_mp3 + o, s_len - o < 8192 ? s_len - o : 8192, false);
            vTaskDelay(100);
        }
        if (s_late_end) vTaskDelay(s_late_end);
        a.cb(a.ctx, o < s_len ? -1 : 0, NULL, 0, true);
    }
    __atomic_sub_fetch(&s_live, 1, __ATOMIC_SEQ_CST);
    return NULL;
}

int64_t muse_link_req_open(const char *verb, const char *path, const char *const *h, bool end, muse_link_req_cb cb,
                           void *ctx)
{
    static const char want[] = "/api/voice/tts-stream?message_id=";
    if (strcmp(verb, "GET") || !end || strcmp(h[0], "Accept") || strcmp(h[1], "audio/mpeg") || h[2]) exit(9);
    if (strncmp(path, want, sizeof(want) - 1)) exit(8);
    s_opens++;
    ask_t *a = malloc(sizeof(*a));
    *a = (ask_t){ cb, ctx, strcmp(path + sizeof(want) - 1, s_takes) ? 404 : s_refuse-- > 0 ? s_refuse_with : 200 };
    __atomic_add_fetch(&s_live, 1, __ATOMIC_SEQ_CST);
    pthread_t t;
    pthread_create(&t, NULL, serve, a);
    pthread_detach(t);
    return s_opens;
}

static const char TEXT[] = "1. 台灣夜市晚上很熱鬧。2. 有很多好吃的小吃。3. 雞排和珍珠奶茶很有名！\n";
static bool s_back;
static size_t s_at;
static int s_ms, s_leaks;
/* The voice task: 20 ms at a time, in real time; ended after stop_ms (0: never). The samples said. */
static size_t play(const char *id, int stop_ms)
{
    int16_t b[320];
    size_t n = 0;
    s_opens = s_cancels = 0;
    s_back = false;
    s_log[0] = 0;
    s_at = 0;
    int64_t t0 = esp_timer_get_time(), next = t0;
    s_takes_mem = 0;
    if (!muse_reply_voice_start(id, TEXT, strlen(TEXT))) { if (s_out) s_leaks++; s_ms = (int)((esp_timer_get_time() - t0) / 1000); return 0; }
    while (muse_reply_voice_busy()) {
        size_t k = muse_reply_voice_read(b, 320);
        n += k;
        size_t at = muse_reply_voice_at();
        if (at < s_at) s_back = true;
        s_at = at;
        int64_t now = esp_timer_get_time();
        next = (next > now - 60000 ? next : now) + 20000;
        while (esp_timer_get_time() < next) usleep(200);
        if (stop_ms && esp_timer_get_time() - t0 > stop_ms * 1000LL) muse_reply_voice_stop();
    }
    if (s_out || s_rtc_out) s_leaks++;   /* all of its memory is back, however it ended */
    s_ms = (int)((esp_timer_get_time() - t0) / 1000);
    return n;
}

static void *refuse_1000(void *a)
{
    for (int i = 0; i < 1000; i++) s_refused_cb((size_t)(uintptr_t)a + (size_t)i % 7, (uint32_t)(uintptr_t)a & ~MALLOC_CAP_SPIRAM, "Wi-Fi");
    return a;
}
static void *refuse_later(void *a) { vTaskDelay(3000); s_refused_cb(8365, 0x1804, "TLS"); s_refused_cb(1600, 0x80c, "Wi-Fi"); return a; }
static void *let_go(void *a) { vTaskDelay(200); s_held = 0; return a; }
static void *room(void *a) { vTaskDelay(200); heap_free = 92000; return a; }

static int s_bad;
#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); s_bad = 1; } } while (0)
int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    FILE *f = fopen(argv[1], "rb");
    static uint8_t one[200000];
    size_t k = fread(one, 1, sizeof(one), f);
    fclose(f);
    s_mp3 = malloc(k * 4);
    for (int i = 0; i < 4; i++) memcpy(s_mp3 + i * k, one, k);
    s_len = k * 4;

    CHECK(muse_reply_voice_wanted() && !muse_reply_voice_started());
    speaker_on = false; CHECK(!muse_reply_voice_wanted());
    speaker_on = true; volume = 0; CHECK(!muse_reply_voice_wanted());
    volume = 50;

    /* All of it, the caption only forward and to the end. The id is taken in its other form: found at once, and the
     * only one from then on, until it's refused. */
    size_t full = play("m1", 0);
    CHECK(full > 153 * 384 * 4 * 95 / 100 && full <= 160 * 384 * 4);
    CHECK(s_opens == 2 && !s_back && s_at == strlen(TEXT));
    CHECK(play("m1", 0) == full && s_opens == 1);
    s_takes = "assistant-msg-m1"; CHECK(!play("m1", 0) && s_opens == 4 && s_ms < 4000 && !s_at);
    CHECK(play("m1", 0) == full && s_opens == 1);
    s_takes = "assistant-msg-a%26b%201"; CHECK(play("a&b 1", 0) == full && s_opens == 1);   /* nothing in an id leaves the query */
    s_takes = "assistant-msg-m1";

    /* Not ready yet: asked again. Refused: text at once. Neither form known: a refusal of one says nothing of the other. */
    s_refuse = 2; s_refuse_with = 404; CHECK(play("m1", 0) == full && s_opens == 3);
    s_refuse = 1; s_refuse_with = 503; CHECK(play("m1", 0) == full && s_opens == 2);
    s_refuse = 99; s_refuse_with = 400; CHECK(!play("m1", 0) && s_opens == 1 && s_ms < 1000);
    CHECK(!play("m1", 0) && s_opens == 8 && s_ms < 8000);
    s_refuse = 1; CHECK(play("m1", 0) == full && s_opens == 3);
    s_refuse = 99; s_refuse_with = -1; CHECK(!play("m1", 0) && s_opens == 1);   /* Link's session died */
    s_refuse = 0;

    /* Stopped as it's said: Link's task, waiting for room, is let go at once, and nothing of it is in the next. */
    size_t cut = play("m1", 4000);
    CHECK(cut > 0 && cut < full && s_cancels == 1);
    vTaskDelay(2500);
    CHECK(!s_live);
    CHECK(play("m1", 0) == full);
    play("m1", 500);
    CHECK(play("m1", 0) == full);
    CHECK(play("m1", 100) == 0 && play("m1", 0) == full);   /* before the server answered */

    /* The session dies halfway: what came is said. The server stops sending, or never answers: over in time. */
    s_cut_at = 60000; cut = play("m1", 0); CHECK(cut > 0 && cut < full && s_at < strlen(TEXT));
    s_cut_at = 0;
    s_pause_at = 60000; cut = play("m1", 0); CHECK(cut > 0 && cut < full && s_cancels == 1);
    s_pause_at = 0;
    s_silent = true; CHECK(!play("m1", 0) && s_ms > 14000 && s_ms < 17000 && s_cancels == 1);
    s_silent = false;
    vTaskDelay(25000);
    CHECK(!s_live);

    /* How it came in is told once for each, also when it's stopped; not when none of it was said. */
    s_pause_at = 60000; s_pause_ms = 2500; CHECK(play("m1", 0) == full && strstr(s_log, "came in: ") > strstr(s_log, "done: "));
    s_pause_at = 0; s_pause_ms = 20000;
    int came[6] = { 0 };
    const char *in_ = strstr(s_log, "came in: ");
    CHECK(in_ && sscanf(in_, "came in: %d B before it spoke, then %d, %d, %d B in its first 3 s; waited %d ms for more at most, "
                        "from %d ms after", came, came + 1, came + 2, came + 3, came + 4, came + 5) == 6);
    CHECK(came[0] >= 4096 && came[1] + came[2] + came[3] >= 24576 && came[4] > 1000 && came[4] < 3000 && came[5] > 1000);
    CHECK(play("m1", 0) == full && strstr(s_log, "came in: "));
    play("m1", 100); CHECK(!strstr(s_log, "came in: "));
    vTaskDelay(8000);
    CHECK(!s_live);

    /* A gap is one more came after, told with its length; the wait for the server's end isn't one. */
    heap_free = 57000; heap_block = 30000;
    s_pause_at = 60000; s_pause_ms = 2900; CHECK(play("m1", 0) == full);
    CHECK(strstr(s_log, "gap 1: ") && strstr(s_log, " 1 gaps (") && !strstr(s_log, "all said"));
    s_pause_at = 0; s_late_end = 2500; CHECK(play("m1", 0) == full);
    CHECK(strstr(s_log, " 0 gaps (0 ms)") && strstr(s_log, "all said ") && !strstr(s_log, "gap 1"));
    s_late_end = 0;
    heap_free = 92000; heap_block = 77000;

    /* Memory: short for a moment, then there. */
    heap_free = 51000; pthread_t t; pthread_create(&t, NULL, room, NULL);
    CHECK(play("m1", 0) == full); pthread_join(t, NULL);
    /* As idle, and in pieces; then text only. */
    static const size_t pieces[] = { 14336, 15360, 20480, 27648, 36864, 38912 };
    for (size_t i = 0; i < 6; i++) {
        heap_free = i ? 61408 : 52528; heap_block = pieces[i]; CHECK(play("m1", 0) == full && strstr(s_log, "ring 8192 B"));
    }
    CHECK(play("m1", 0) == full && strstr(s_log, ", 7 KB of the ring in RTC memory"));
    s_rtc = 0; CHECK(play("m1", 0) == full && strstr(s_log, ", 0 KB of the ring in RTC memory"));   /* none to be had */
    s_rtc = 7;
    heap_free = 52527; CHECK(!play("m1", 0) && !s_opens);
    /* Refused at either of its takes, the decoder's and the block's that RTC memory has no room for: text only, and all
     * that it had taken is back. */
    heap_free = 60720;
    for (s_refuse_mem = 1; s_refuse_mem <= 2; s_refuse_mem++) {
        CHECK(!play("m1", 0) && !s_opens && !s_out && !s_rtc_out && strstr(s_log, "text only: ") && s_ms >= 400 && s_ms < 1500);
    }
    CHECK(play("m1", 0) == full && s_takes_mem == 2);   /* the 3rd, which there isn't */
    s_refuse_mem = 0;
    /* No room for two of Link's records once all is taken: text only, as in the test build that lost all 4. With room,
     * what it tried is back, and not told as refused; nor if Link held one for a moment. */
    heap_block = 15360;
    for (s_rooms = 0; s_rooms < 2; s_rooms++) {
        CHECK(!play("m1", 0) && !s_opens && !s_out && !s_rtc_out && !s_records && strstr(s_log, "keep Link up"));
    }
    s_held = 1; pthread_create(&t, NULL, let_go, NULL);
    CHECK(play("m1", 0) == full && !s_records); pthread_join(t, NULL);
    CHECK(strstr(s_log, "0 allocations failed (to 0 B, caps 0x0), 0 before it (to 0 B, caps 0x0)"));
    heap_free = 92000; heap_block = 14000; CHECK(!play("m1", 0) && !s_opens);
    heap_block = 77000; s_link = false; CHECK(!play("m1", 0) && !s_opens);
    s_link = true; CHECK(play("m1", 0) == full);
    /* One reply right after another, the first cut short by the second. */
    CHECK(muse_reply_voice_start("m1", TEXT, strlen(TEXT)) && s_out == 9 && s_rtc_out == 7);
    CHECK(muse_reply_voice_start("m1", TEXT, strlen(TEXT)) && s_out == 9 && s_rtc_out == 7);
    muse_reply_voice_stop();
    muse_reply_voice_stop();
    CHECK(!s_out && !s_rtc_out && !s_leaks);
    /* Memory refused to anyone: while it's said, apart from before it; RTC memory that was only tried isn't, nor PSRAM,
     * which this board hasn't. */
    s_rtc = 0; CHECK(play("m1", 0) == full);
    CHECK(strstr(s_log, "0 allocations failed (to 0 B, caps 0x0), 0 before it (to 0 B, caps 0x0)"));
    s_rtc = 7;
    s_refused_cb(700, 0x1804, "x"); s_refused_cb(4608, 0x1800, "x"); s_refused_cb(99999, MALLOC_CAP_SPIRAM | 4, "x");
    pthread_create(&t, NULL, refuse_later, NULL);
    CHECK(play("m1", 0) == full); pthread_join(t, NULL);
    CHECK(strstr(s_log, " 2 allocations failed (to 8365 B, caps 0x1804), 2 before it (to 4608 B, caps 0x1800)"));
    CHECK(play("m1", 0) == full && strstr(s_log, " 0 allocations failed (to 0 B, caps 0x0), 0 before it (to 0 B"));
    /* Stopped: its own are still told. A reply that's text only leaves the ones before it for the next. */
    pthread_create(&t, NULL, refuse_later, NULL);
    play("m1", 4000); pthread_join(t, NULL); CHECK(strstr(s_log, "stopped: ") && strstr(s_log, " 2 allocations failed"));
    s_refused_cb(700, 4, "x"); heap_block = 14000; CHECK(!play("m1", 0)); heap_block = 77000;
    CHECK(play("m1", 0) == full && strstr(s_log, " 0 allocations failed") && strstr(s_log, " 1 before it (to 700 B, caps 0x4)"));
    /* So is one after a reply that had no memory to be said. */
    s_refuse_mem = 1; CHECK(!play("m1", 0)); s_refuse_mem = 0;
    s_refused_cb(900, 4, "x");
    CHECK(play("m1", 0) == full && strstr(s_log, " 1 before it (to 900 B, caps 0x4)"));
    /* From four tasks at once: none is lost, and the largest keeps its own caps. */
    pthread_t four[4];
    for (int i = 0; i < 4; i++) pthread_create(&four[i], NULL, refuse_1000, (void *)(uintptr_t)(1000 * (i + 1)));
    for (int i = 0; i < 4; i++) pthread_join(four[i], NULL);
    CHECK(play("m1", 0) == full && strstr(s_log, " 4000 before it (to 4006 B, caps 0xba0)"));
    puts(s_bad ? "reply voice FAILED" : "reply voice ok");
    return s_bad;
}
