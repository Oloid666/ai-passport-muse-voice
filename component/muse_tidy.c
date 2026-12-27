/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
#include "muse_tidy.h"

#include <limits.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#if CONFIG_MUSE_LINK_SPLIT_HEAP
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#endif

static const char *TAG = "muse_tidy";

#define VOICE_BUILD 8                   /* of this firmware, for the log: one more for each that goes on a board. The SDK's own version stays */

#define LOW_BLOCK 32768                 /* the biggest piece is 38 KB after most connects; 27, 15 KB after the bad ones */
#define FREE_ENOUGH 49152               /* less than this free: something else uses it, and connecting won't help */
#define LOOK_US 5000000                 /* looking walks the heap */
#define QUIET_US 60000000               /* low and nothing going on for this long; over Link's 30 s for a stable session */
#define TRIES 3                         /* in a row, until it has been seen good again: another board may never be */

static int64_t s_look, s_since;         /* the next look; since when it's low and quiet (0: it isn't) */
static int s_tries;

#define WAKE_MS 8000                    /* the wake's requests may take 15 s each: then connect beside them */
#define FREED_MS 100                    /* after it, for the idle task to free the wake's stack */
static int s_waited, s_last;            /* before this connection, in ms; when the wake was last seen going on */
static bool s_waking, s_told;           /* it was as the session started; that is logged */

bool muse_tidy_wait(bool waking, int ms)
{
    if (!ms) s_last = -1;
    s_waited = ms;
    if (waking) {
        s_last = ms;
        if (ms < WAKE_MS) return true;
        ESP_LOGW(TAG, "the VM's wake is still going on after %d ms: connecting beside it", ms);
        return false;
    }
    if (ms < s_last + FREED_MS) return true;
    if (s_last >= 0) ESP_LOGI(TAG, "waited %d ms for the VM's wake to end", ms);
    return false;
}

#if CONFIG_MUSE_LINK_SPLIT_HEAP
/* Only in a test build: what a bad reconnect leaves. One piece of 15 KB, the others under a TLS record's 8365 B. */
#define PINS 16
#define PIN 256                         /* a smaller one would go in a gap this leaves alone */
#define GAPS 64
static void *s_pin[PINS];
static bool s_split;

static size_t largest(void) { return heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL); }
static void *take(size_t n) { return heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); }

static void pins_free(void)
{
    for (int i = 0; i < PINS; i++) {
        free(s_pin[i]);
        s_pin[i] = NULL;
    }
}

static void split(void)
{
    static void *gap[GAPS];
    void *piece[PINS] = { 0 };
    int gaps = 0;
    vTaskSuspendAll();                  /* nobody else asks for memory meanwhile */
    void *big = take(largest());
    while (gaps < GAPS && largest() >= PIN && (gap[gaps] = take(largest()))) gaps++;   /* so the pins go in the big one */
    free(big);
    for (int i = 0; i < PINS && largest() > (i ? 8192 : 15360); i++) {
        piece[i] = take(i ? 7936 : 15360);
        s_pin[i] = take(PIN);
    }
    for (int i = 0; i < PINS; i++) free(piece[i]);
    while (gaps) free(gap[--gaps]);
    xTaskResumeAll();
    ESP_LOGW(TAG, "TEST BUILD: memory split: free %u, largest %u",
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)largest());
}
#endif

void muse_tidy_session(bool waking)
{
    s_look = s_since = 0;
    s_waking = waking;
    s_told = false;
#if CONFIG_MUSE_LINK_SPLIT_HEAP
    pins_free();
    if (CONFIG_MUSE_LINK_SPLIT_HEAP == 2) s_split = false;   /* 1: only the first session */
#endif
}

bool muse_tidy_due(bool busy)
{
    int64_t now = esp_timer_get_time();
    if (busy) {
        s_since = 0;
        return false;
    }
    if (now < s_look) return false;
    s_look = now + LOOK_US;
    if (!s_told) {
        s_told = true;
        ESP_LOGI(TAG, "connected: free %u, largest %u; %d ms after the backoff, the VM's wake %s; voice build %d",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), s_waited,
                 s_waking ? "still going on" : "over or none", VOICE_BUILD);
        s_waited = 0;
    }
#if CONFIG_MUSE_LINK_SPLIT_HEAP
    if (!s_split) {
        s_split = true;
        split();
    }
    if (CONFIG_MUSE_LINK_SPLIT_HEAP == 2) return false;      /* to say replies in it */
#endif
    size_t block = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    if (block >= LOW_BLOCK) {
        if (s_tries) ESP_LOGI(TAG, "mended: largest %u, after %d reconnects", (unsigned)block, s_tries);
        s_tries = 0;
        s_since = 0;
        return false;
    }
    size_t free_now = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (free_now < FREE_ENOUGH || s_tries >= TRIES) {
        s_since = 0;
        return false;
    }
    if (!s_since) s_since = now;
    if (now - s_since < QUIET_US) return false;
    s_tries++;
    ESP_LOGW(TAG, "free memory is in pieces: free %u, largest %u; connecting again (%d of %d)", (unsigned)free_now,
             (unsigned)block, s_tries, TRIES);
#if CONFIG_MUSE_LINK_SPLIT_HEAP
    pins_free();
#endif
    return true;
}

#define ASLEEP_MS 30000                 /* a VM that only restarts was back in 5 to 11 s */
static atomic_uint s_refused;           /* since when, in ms (0: it isn't) */

static unsigned ms_now(void) { return (unsigned)(esp_timer_get_time() / 1000); }

void muse_asleep_note(bool refused)
{
    unsigned now = ms_now();
    if (!refused) atomic_store(&s_refused, 0);
    else if (!atomic_load(&s_refused)) atomic_store(&s_refused, now ? now : UINT_MAX);   /* a ms early, for 0 */
}

bool muse_asleep(void)
{
    unsigned since = atomic_load(&s_refused);
    return since && ms_now() - since >= ASLEEP_MS;
}
