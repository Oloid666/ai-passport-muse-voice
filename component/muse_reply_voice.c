/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
#include "muse_reply_voice.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_memory_utils.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "muse_link.h"
#include "muse_mp3s.h"
#include "muse_settings.h"

static const char *TAG = "muse_reply_voice";

#define RING 8192                       /* 0.5 s of 128 kbps MP3, a power of two; with 16 KB Link had 8 KB less to spare */
#define BLOCK 1024                      /* the ring's own blocks: they fit where a TLS record's 8 KB can't */
/* How much of it is in before it starts talking. The first of the MP3 is about 4 KB, sometimes just more, and the next
 * comes to 7.4 KB in all, a while later: starting on 4 KB left it silent in places over its first 2 s. Half the ring, then
 * 6 KB of it and 0.2 s (or a full ring), but never more than 0.7 s later than half the ring would. */
#define PREBUFFER 4096                  /* about 0.25 s */
#define ENOUGH 6144
#define MORE_US 200000
#define LATEST_US 700000
#define DECODER_BYTES 14336             /* the decoder's one block, about 13.4 KB */
/* Left for Link once both are taken: it borrowed 21 to 23 KB at most while speech came in, up to 8365 B of it in one
 * piece for each TLS record. */
#define KEEP_FREE 30000
/* A TLS record's buffer: in one piece, freed and taken again for each. The decoder takes a piece of 15 KB for itself, and
 * if no other is as big as a record, the connection is lost at the first full one (on the board, in pieces like that, 4
 * replies of 4). Packets get in the way of one, so there must be room for two once all is taken. Otherwise the reply is
 * text only, and Link stays up. */
#define RECORD 8365
#define ROOM_MS 400                     /* short of memory: Link's records and packets come and go, so look again */
#define TRIES 4                         /* the speech may not be ready as the text is: asked again after RETRY_US */
#define RETRY_US 500000
#define FIRST_AUDIO_US 15000000         /* nothing to play this long after the start: give up */
#define STALL_US 3000000                /* nothing more this long after the last of it played: give up */
#define HOLD_MS 5000                    /* the longest Link's task waits for room */
#define PATH "/api/voice/tts-stream?message_id="
#define ROW_PREFIX "assistant-msg-"     /* a message's id, with or without it (muse_chat_priv.h) */

/* The caption goes by sentence: so much a byte (a Chinese character is 3, about 0.2 s; English about 14 a second), and
 * a pause after each. Once all the MP3 is here the rest is spread over what's left to play. */
#define CAP_MS_PER_BYTE 70
#define CAP_PAUSE_MS 1100
#define CAP_SENTENCES 16

/* Link's callback, on its session task, fills the ring under s_lock; its ctx is the generation it was asked for in, so
 * one that has been stopped is let go at once and never writes to a later one's ring. */
static SemaphoreHandle_t s_lock;
static uint32_t s_gen;
static struct {
    bool on;                            /* the voice task has something to say */
    uint8_t *ring[RING / BLOCK];    /* its first is NULL when there's none */
    uint32_t head, tail;                /* bytes in and out; head is Link's, tail the voice task's */
    muse_mp3s_t *mp3;
    int64_t req;
    int status;
    bool inflight, stuck;
    char err[64];                       /* the start of a refusal's body */
    char msg[80];
    unsigned asked;
    int64_t t0, t_ask, ask_at, t_moved, t_half, t_enough;
    bool started, all_in, gap;
    uint32_t samples, gaps;
    /* For the log, in ms after t0: the answer, the first MP3 and the last (Link's task writes them), and the gap it's in.
     * Then the ms of all gaps, the biggest piece of MP3 and the least memory free while it's said. */
    uint32_t ms_answer, ms_first, ms_last, gap_at, gap_ms, piece, least;
    /* How it came in, for the log (Link's task, but ms_start): when it started talking and what had come by then, what came
     * in each of the 3 s after, and the longest Link waited for more since the first MP3, with room for it, and when. */
    uint32_t ms_start, all, by_start, came[3], ms_fed, wait, wait_at;
} s_v;
static struct {
    uint16_t end[CAP_SENTENCES];
    int n;
    size_t len;
    uint32_t seen, ms, total;
    bool said;                          /* to the end */
} s_cap;
static enum { EITHER, BARE, PREFIXED } s_form;   /* the form of id the server takes, once it has taken one */

/* The takes of memory that were refused, anyone's in the firmware: while a reply is said [1], and otherwise [0]. */
typedef struct { uint32_t n, most, caps; } refused_t;
static refused_t s_refused[2];
static bool s_saying;

/* From any task or an interrupt, inside the allocator: it only counts, with interrupts off for a few instructions, as
 * the C3 has one core and no atomic add. PSRAM isn't on this board: the SDK asks for it first and does without. */
static void IRAM_ATTR on_refused(size_t size, uint32_t caps, const char *by)
{
    (void)by;
    if (caps & MALLOC_CAP_SPIRAM) return;
    UBaseType_t was = portSET_INTERRUPT_MASK_FROM_ISR();
    refused_t *r = &s_refused[s_saying];
    r->n++;
    if (size > r->most) {
        r->most = size;
        r->caps = caps;
    }
    portCLEAR_INTERRUPT_MASK_FROM_ISR(was);
}

/* Before app_main, for all of it. There's room for one such callback, and the SDK has none. */
static void __attribute__((constructor)) count_refused(void) { heap_caps_register_failed_alloc_callback(on_refused); }

/* What was counted in one of the two, which starts again; from here on it counts in `saying`'s. */
static refused_t refused_take(bool which, bool saying)
{
    UBaseType_t was = portSET_INTERRUPT_MASK_FROM_ISR();
    refused_t r = s_refused[which];
    s_refused[which] = (refused_t){ 0 };
    s_saying = saying;
    portCLEAR_INTERRUPT_MASK_FROM_ISR(was);
    return r;
}

static uint32_t head_now(void) { return __atomic_load_n(&s_v.head, __ATOMIC_ACQUIRE); }
static uint32_t ms_now(void) { return (uint32_t)((esp_timer_get_time() - s_v.t0) / 1000); }
static void note_free(void)
{
    uint32_t n = (uint32_t)heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (n < s_v.least) s_v.least = n;
}
static uint32_t used(void) { return head_now() - s_v.tail; }

static void ring_free(void)
{
    for (size_t i = 0; i < RING / BLOCK; i++) {
        free(s_v.ring[i]);
        s_v.ring[i] = NULL;
    }
}

/* All of it or none. First the RTC memory: 8 KB, too small for a TLS record's buffer and no good for DMA, so next to
 * nothing else goes there. */
static bool ring_take(void)
{
    for (size_t i = 0; i < RING / BLOCK; i++) {
        s_v.ring[i] = heap_caps_malloc_prefer(BLOCK, 2, (uint32_t)MALLOC_CAP_RTCRAM,
                                              (uint32_t)(MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT));
        if (!s_v.ring[i]) {
            ring_free();
            return false;
        }
    }
    return true;
}

/* Is there room for two of Link's records at once? */
static bool room_for_two(void)
{
    void *a = heap_caps_malloc(RECORD, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    void *b = heap_caps_malloc(RECORD, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    bool both = a && b;
    free(a);
    free(b);
    return both;
}

/* The decoder and the ring, if Link can go on beside them, or nothing. No other task runs meanwhile: Link would lose the
 * connection if it asked for a record's buffer while this holds the last room for it. */
static muse_mp3s_t *take(void)
{
    refused_take(true, true);
    vTaskSuspendAll();
    muse_mp3s_t *mp3 = muse_mp3s_open();   /* before the ring: it's the one that needs a big block */
    if (mp3 && !(ring_take() && room_for_two())) {
        ring_free();
        free(mp3);
        mp3 = NULL;
    }
    xTaskResumeAll();
    if (!mp3) refused_take(true, false);
    return mp3;
}

/* Where byte `at` of the MP3 is in the ring; n is cut to what's in one piece there. */
static uint8_t *ring_at(uint32_t at, size_t *n)
{
    uint32_t off = at & (RING - 1), in = off % BLOCK;
    if (*n > BLOCK - in) *n = BLOCK - in;
    return s_v.ring[off / BLOCK] + in;
}

/* Link has waited for more of the speech until now, in ms after t0. */
static void waited(uint32_t now)
{
    if (now - s_v.ms_fed <= s_v.wait) return;
    s_v.wait = now - s_v.ms_fed;
    s_v.wait_at = s_v.ms_fed;
}

static void finish(const char *why)
{
    if (!s_v.on) return;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_gen++;
    bool inflight = s_v.inflight;
    s_v.inflight = false;
    if (inflight && s_v.ms_first) waited(ms_now());   /* it was still waiting */
    ring_free();
    xSemaphoreGive(s_lock);
    if (inflight) muse_link_req_cancel(s_v.req);
    uint32_t frames, bad;
    int hz, peak;
    muse_mp3s_stats(s_v.mp3, &frames, &bad, &hz, &peak);
    free(s_v.mp3);
    s_v.mp3 = NULL;
    s_v.on = false;
    refused_t in = refused_take(true, false), out = refused_take(false, false);
    ESP_LOGI(TAG, "%s: %.2f s said, %u gaps (%u ms), %u B of MP3 (pieces to %u), %u frames (%u bad) at %d Hz, peak %d, "
             "least free %u (since boot %u), %u allocations failed (to %u B, caps 0x%x), %u before it (to %u B, caps 0x%x)", why, s_v.samples / 16000.0, (unsigned)s_v.gaps, (unsigned)s_v.gap_ms,
             (unsigned)s_v.head, (unsigned)s_v.piece, (unsigned)frames, (unsigned)bad, hz, peak, (unsigned)s_v.least,
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), (unsigned)in.n, (unsigned)in.most,
             (unsigned)in.caps, (unsigned)out.n, (unsigned)out.most, (unsigned)out.caps);
    if (s_v.ms_start) {
        ESP_LOGI(TAG, "came in: %u B before it spoke, then %u, %u, %u B in its first 3 s; waited %u ms for more at most, "
                 "from %u ms after the text", (unsigned)s_v.by_start, (unsigned)s_v.came[0], (unsigned)s_v.came[1],
                 (unsigned)s_v.came[2], (unsigned)s_v.wait, (unsigned)s_v.wait_at);
    }
}

/* On Link's session task: some of the MP3. Without room it waits here, not holding the lock, and Link with it, so the
 * server sends no faster than it plays. */
static void on_mp3(void *ctx, int status, const uint8_t *data, size_t len, bool end)
{
    for (uint32_t held = 0;; held += 20) {
        bool wait = false;
        xSemaphoreTake(s_lock, portMAX_DELAY);
        if ((uint32_t)(uintptr_t)ctx == s_gen && s_v.ring[0]) {
            note_free();   /* a TLS record's buffer is still held here */
            if (status) s_v.status = status;
            if (!held && s_v.status == 200) {
                if (!s_v.ms_answer) s_v.ms_answer = ms_now();
                if (len) s_v.ms_last = ms_now();
                if (len && s_v.ms_first) waited(s_v.ms_last);
                if (len && !s_v.ms_first) s_v.ms_first = s_v.ms_last;
                s_v.all += (uint32_t)len;
                uint32_t sec = (ms_now() - s_v.ms_start) / 1000;
                if (s_v.ms_start && sec < 3) s_v.came[sec] += (uint32_t)len;
                if (len > s_v.piece) s_v.piece = (uint32_t)len;
            }
            if (len && s_v.status == 200) {
                uint32_t space = RING - (s_v.head - __atomic_load_n(&s_v.tail, __ATOMIC_ACQUIRE));
                uint32_t k = len < space ? (uint32_t)len : space;
                for (size_t done = 0, n; done < k; done += n) {
                    n = k - done;
                    uint8_t *to = ring_at(s_v.head + done, &n);
                    memcpy(to, data + done, n);
                }
                __atomic_store_n(&s_v.head, s_v.head + k, __ATOMIC_RELEASE);
                data += k;
                len -= k;
                wait = len > 0;
                if (wait && held >= HOLD_MS) {
                    s_v.stuck = true;
                    wait = false;
                }
            } else if (len) {
                size_t n = strlen(s_v.err);
                for (size_t i = 0; i < len && n + 1 < sizeof(s_v.err); i++) {
                    s_v.err[n++] = data[i] >= 32 && data[i] < 127 ? (char)data[i] : '.';
                }
                s_v.err[n] = '\0';
            }
            s_v.ms_fed = ms_now();   /* a full ring isn't a wait for more */
            if (!wait && (end || status < 0)) s_v.inflight = false;
        }
        xSemaphoreGive(s_lock);
        if (!wait) return;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

/* Asks for the speech. Until the server has taken one, the id's two forms take turns, first the one it took in December
 * 2026. */
static void ask(int64_t now)
{
    static const char hex[] = "0123456789ABCDEF";
    char path[sizeof(PATH) + sizeof(ROW_PREFIX) + 3 * sizeof(s_v.msg)];
    bool prefixed = s_form == EITHER ? !(s_v.asked & 1) : s_form == PREFIXED;
    size_t n = (size_t)snprintf(path, sizeof(path), "%s%s", PATH, prefixed ? ROW_PREFIX : "");
    for (const char *p = s_v.msg; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || strchr("-_.~", c)) {
            path[n++] = (char)c;
        } else {
            path[n++] = '%';
            path[n++] = hex[c >> 4];
            path[n++] = hex[c & 15];
        }
    }
    path[n] = '\0';
    s_v.asked++;
    s_v.ask_at = 0;
    s_v.t_ask = now;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_v.status = 0;
    s_v.err[0] = '\0';
    s_v.inflight = true;
    uint32_t gen = s_gen;
    xSemaphoreGive(s_lock);
    const char *const headers[] = { "Accept", "audio/mpeg", NULL };
    s_v.req = muse_link_req_open("GET", path, headers, true, on_mp3, (void *)(uintptr_t)gen);
    if (!s_v.req) {
        s_v.inflight = false;
        finish("Link is down");
    }
}

/* Moves the request along, on the voice task. */
static void pump(void)
{
    if (!s_v.on || s_v.all_in) return;
    int64_t now = esp_timer_get_time();
    xSemaphoreTake(s_lock, portMAX_DELAY);
    bool inflight = s_v.inflight, stuck = s_v.stuck;
    int status = s_v.status;
    uint32_t head = s_v.head;
    xSemaphoreGive(s_lock);
    if (stuck) {
        finish("playing too slowly");
    } else if (s_v.ask_at) {
        if (now >= s_v.ask_at) ask(now);
    } else if (!inflight && head) {
        s_v.all_in = true;   /* all of it, or cut off: what came is still said */
        if (s_form == EITHER) s_form = s_v.asked & 1 ? PREFIXED : BARE;
    } else if (!inflight) {
        ESP_LOGW(TAG, "HTTP %d after %d ms, ask %u: %s", status, (int)((now - s_v.t_ask) / 1000), s_v.asked, s_v.err);
        bool later = status == 200 || status == 404 || status == 409 || status == 425 || status >= 500;
        if (status < 0) {
            finish("Link's session ended");
        } else if (s_form == EITHER ? s_v.asked >= 2 * TRIES : !later || s_v.asked >= TRIES) {
            s_form = EITHER;
            finish("no speech for this reply");
        } else {
            s_v.ask_at = s_form == EITHER && (s_v.asked & 1) ? now : now + RETRY_US;   /* the other form at once */
        }
    } else if (!s_v.started && now - s_v.t0 > FIRST_AUDIO_US) {
        finish("no speech in time");
    } else if (s_v.started && head == s_v.tail && now - s_v.t_moved > STALL_US) {
        finish("the speech stopped coming");
    }
}

/* Where the sentences end. */
static void cap_start(const char *t, size_t len)
{
    memset(&s_cap, 0, sizeof(s_cap));
    s_cap.len = len;
    size_t from = 0;
    for (size_t i = 0; i < len && s_cap.n < CAP_SENTENCES - 1; i++) {
        size_t k = t[i] == '\n' || t[i] == '!' || t[i] == '?' ? 1 : 0;
        if (t[i] == '.' && (i + 1 == len || t[i + 1] == ' ' || t[i + 1] == '\n')) k = 1;
        if (i + 3 <= len && (!memcmp(t + i, "。", 3) || !memcmp(t + i, "！", 3) || !memcmp(t + i, "？", 3))) k = 3;
        if (!k) continue;
        i += k - 1;
        if (i + 1 - from < 6) continue;   /* punctuation in a row, an empty line, "1." */
        s_cap.end[s_cap.n++] = (uint16_t)(i + 1);
        from = i + 1;
    }
    if (from < len) s_cap.end[s_cap.n++] = (uint16_t)len;
    if (s_cap.n) s_cap.total = s_cap.end[s_cap.n - 1] * CAP_MS_PER_BYTE + (s_cap.n - 1) * CAP_PAUSE_MS;
}

bool muse_reply_voice_wanted(void)
{
    return muse_settings_speaker_on() && muse_settings_volume() > 0;
}

bool muse_reply_voice_start(const char *msg, const char *text, size_t len)
{
    muse_reply_voice_stop();
    s_v.samples = 0;
    cap_start(text, len);
    if (!s_lock) s_lock = xSemaphoreCreateMutex();
    if (!s_lock || !msg[0] || strlen(msg) >= sizeof(s_v.msg) || !muse_link_req_ready()) {
        ESP_LOGW(TAG, "text only: not asked for");
        return false;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_gen++;
    memset(&s_v, 0, sizeof(s_v));
    xSemaphoreGive(s_lock);
    size_t free_now, block;
    muse_mp3s_t *mp3 = NULL;
    for (int ms = 0;; ms += 20) {
        free_now = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        if (free_now >= KEEP_FREE + DECODER_BYTES + RING && block >= DECODER_BYTES) mp3 = take();
        if (mp3 || ms >= ROOM_MS) break;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
    if (!mp3) {
        ESP_LOGW(TAG, "text only: free %u, largest %u, no room to say it and keep Link up", (unsigned)free_now,
                 (unsigned)block);
        return false;
    }
    s_v.mp3 = mp3;
    strlcpy(s_v.msg, msg, sizeof(s_v.msg));
    s_v.t0 = s_v.ask_at = s_v.t_moved = esp_timer_get_time();
    s_v.least = UINT32_MAX;
    note_free();
    s_v.on = true;
    unsigned rtc = 0;
    for (size_t i = 0; i < RING / BLOCK; i++) rtc += esp_ptr_in_rtc_dram_fast(s_v.ring[i]);
    ESP_LOGI(TAG, "asking for the speech: ring %u B, free %u, largest %u, %u KB of the ring in RTC memory",
             (unsigned)RING, (unsigned)free_now, (unsigned)block, rtc * BLOCK / 1024);
    return true;
}

static size_t pull(uint8_t *dst, size_t n)
{
    uint32_t have = used();
    if (n > have) n = have;
    for (size_t done = 0, k; done < n; done += k) {
        k = n - done;
        const uint8_t *from = ring_at(s_v.tail + done, &k);
        memcpy(dst + done, from, k);
    }
    __atomic_store_n(&s_v.tail, s_v.tail + n, __ATOMIC_RELEASE);
    return n;
}

/* Enough of it is in to start talking (above). */
static bool enough_in(void)
{
    uint32_t have = used();
    int64_t now = esp_timer_get_time();
    if (have >= RING) return true;
    if (have < PREBUFFER) return false;
    if (!s_v.t_half) s_v.t_half = now;
    if (now - s_v.t_half >= LATEST_US) return true;
    if (have < ENOUGH) return false;
    if (!s_v.t_enough) s_v.t_enough = now;
    return now - s_v.t_enough >= MORE_US;
}

size_t muse_reply_voice_read(int16_t *pcm, size_t n)
{
    pump();
    if (!s_v.on) return 0;
    if (!s_v.started) {
        if (!s_v.all_in && !enough_in()) return 0;
        s_v.started = true;
        xSemaphoreTake(s_lock, portMAX_DELAY);
        s_v.ms_start = ms_now();
        s_v.by_start = s_v.all;
        xSemaphoreGive(s_lock);
        ESP_LOGI(TAG, "speaking %u ms after the text: asked %u (ask %u), answer %u, first MP3 %u, %u B by now",
                 (unsigned)ms_now(), (unsigned)((s_v.t_ask - s_v.t0) / 1000), s_v.asked, (unsigned)s_v.ms_answer,
                 (unsigned)s_v.ms_first, (unsigned)head_now());
    }
    bool all_in = s_v.all_in;   /* before it reads: what comes in meanwhile is for the next one */
    note_free();
    n = muse_mp3s_read(s_v.mp3, pull, pcm, n);
    if (n) {
        if (s_v.gap) {   /* over: a real one, more came */
            uint32_t ms = ms_now() - s_v.gap_at;
            s_v.gaps++;
            s_v.gap_ms += ms;
            ESP_LOGW(TAG, "gap %u: %u ms of nothing, after %u ms of speech", (unsigned)s_v.gaps, (unsigned)ms,
                     (unsigned)(s_v.samples / 16));
        }
        s_v.samples += n;
        s_v.t_moved = esp_timer_get_time();
        s_v.gap = false;
    } else if (all_in) {
        s_cap.said = s_v.samples > 0 && s_v.status == 200;
        if (s_v.gap) ESP_LOGI(TAG, "all said %u ms before the server's end", (unsigned)(ms_now() - s_v.gap_at));
        finish(s_cap.said ? "done" : s_v.samples ? "cut off" : "nothing in it to play");
    } else if (!s_v.gap) {
        s_v.gap = true;   /* the reply loop keeps the speaker fed with silence; the end of it, if nothing more comes */
        s_v.gap_at = ms_now();
    }
    return n;
}

bool muse_reply_voice_busy(void)
{
    pump();
    return s_v.on;
}

bool muse_reply_voice_started(void)
{
    return s_v.on && s_v.samples;
}

size_t muse_reply_voice_at(void)
{
    if (s_cap.said) return s_cap.len;
    uint32_t dt = (s_v.samples - s_cap.seen) / 16;   /* ms played since the last look */
    s_cap.seen += dt * 16;
    if (dt && s_v.on && s_v.all_in && s_cap.total > s_cap.ms) {
        /* The bytes left, in time at the rate of the ones played; the text left is spread over them. */
        uint32_t left = (uint32_t)((uint64_t)used() * (s_v.samples / 16) / (s_v.tail + 1)) + 1;
        dt = (uint32_t)((uint64_t)dt * (s_cap.total - s_cap.ms) / left);
    }
    s_cap.ms += dt;
    if (s_cap.ms > s_cap.total) s_cap.ms = s_cap.total;
    uint32_t ms = s_cap.ms, from = 0;
    for (int i = 0; i < s_cap.n; i++) {
        uint32_t len = s_cap.end[i] - from;
        if (ms < len * CAP_MS_PER_BYTE) return from + ms / CAP_MS_PER_BYTE;
        ms -= len * CAP_MS_PER_BYTE;
        if (ms < CAP_PAUSE_MS || i == s_cap.n - 1) return s_cap.end[i] - 1;   /* between sentences: at the last one's end */
        ms -= CAP_PAUSE_MS;
        from = s_cap.end[i];
    }
    return 0;
}

void muse_reply_voice_stop(void)
{
    finish("stopped");
}
