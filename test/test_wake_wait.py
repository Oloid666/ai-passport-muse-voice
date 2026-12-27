"""Link's own reconnect loop from main/noise_control.cpp (noise_ctrl_task, its delay and its backoff), and
main/app.c's start of a wake, over a made-up clock and server: when it connects again beside a wake of the VM."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

E32 = Path(os.environ["MUSE_SDK"]).resolve() / "esp32"
STUB = Path(__file__).resolve().parent / "stub"
MAIN = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#if CONFIG_MUSE_LINK_REPLY_VOICE
#include "reply_voice/muse_tidy.h"
#endif
#define ESP_LOGI(tag, ...) ((void)(tag))
#define pdMS_TO_TICKS(ms) (ms)
char s_log[8000];
extern "C" { size_t heap_free = 62408, heap_block = 38912; void test_free(void *p) { free(p); } }
static int64_t now_us;
extern "C" int64_t esp_timer_get_time(void) { return now_us; }

typedef int stack_monitor_t;
#define STACK_MONITOR_INIT 0
static void stack_monitor_record(void *) {}
static const char *TAG = "t";
static void *s_task = &s_task;
static char s_vm_id[] = "vm";
static bool s_running;
#define MUSE_WDT_LINK_SESSION 0
static void muse_wdt_remove(int) {}
static void MUSE_TASK_END() {}
static uint32_t s_random;
static uint32_t esp_random() { return s_random = s_random * 1664525u + 1013904223u; }
enum session_result_t { SESSION_OK, SESSION_FAILED, SESSION_AUTH_FAILED };
enum noise_device_key_auth_result_t { NOISE_DEVICE_KEY_AUTH_OK };
static noise_device_key_auth_result_t device_auth_result_of(session_result_t) { return NOISE_DEVICE_KEY_AUTH_OK; }
static uint32_t noise_device_key_auth_retry_delay_ms(noise_device_key_auth_result_t, uint32_t) { return 0; }
static const char *noise_device_key_auth_ws_status(noise_device_key_auth_result_t) { return ""; }
static uint32_t s_device_auth_streak;
static int refreshes;
static void notify_status(const char *s) { refreshes += !strcmp(s, "ws_refresh_needed"); }

/* The wake: started as a session is refused, one in 30 s, over wake_ms later. */
static int64_t wake_end, wake_next;
static int wake_ms, wakes;
static bool pending() { return now_us < wake_end; }
extern "C" bool vm_wake_pending(void) { return pending(); }
static int64_t stop_at;
static void vTaskDelay(int ms) { now_us += ms * 1000LL; if (stop_at && now_us >= stop_at) s_running = false; }

struct attempt { int64_t at; bool beside; };
static std::vector<attempt> tries;
static int64_t up_at, end_at;           /* the server takes sessions from up_at; the test is over */
static int refuse_ms;
static session_result_t run_session(stack_monitor_t *) {
    tries.push_back({now_us, pending()});
    now_us += refuse_ms * 1000LL;
    if (now_us >= up_at) { s_running = false; return SESSION_OK; }
    if (now_us >= end_at) s_running = false;
    if (!pending() && now_us >= wake_next) {
        wake_end = now_us + wake_ms * 1000LL;
        wake_next = now_us + 30000000;
        wakes++;
    }
    return SESSION_FAILED;
}
SOURCE
struct result { int n, beside, worst; int64_t took; };
/* Refused until up_s; a wake takes wake milliseconds. */
static result run(int up_s, int wake, uint32_t seed, int64_t stop = 0, int refuse = 550) {
    tries.clear();
    s_log[0] = '\0';
    s_random = seed;
    now_us = 1000000;
    wake_end = wake_next = 0;
    wakes = refreshes = 0;
    wake_ms = wake;
    refuse_ms = refuse;
    up_at = now_us + up_s * 1000000LL;
    end_at = now_us + 3600000000LL;
    stop_at = stop ? now_us + stop * 1000 : 0;
    s_running = true;
    int64_t from = now_us;
    noise_ctrl_task(nullptr);
    result r = {(int)tries.size(), 0, 0, now_us - from};
    for (size_t i = 0; i < tries.size(); i++) {
        r.beside += tries[i].beside;
        if (i) { int gap = (int)((tries[i].at - tries[i - 1].at) / 1000) - refuse; if (gap > r.worst) r.worst = gap; }
    }
    s_task = &s_task;
    return r;
}

int main() {
    const bool on = CONFIG_MUSE_LINK_REPLY_VOICE;
    int beside = 0, late = 0, took[2] = {0, 0};
    for (uint32_t seed = 1; seed <= 300; seed++) {
        result r;
        /* As the night's: the wake over in 1.85 s, or in 2.75 s with a new token; up a little later. */
        for (int wake : {1850, 2750}) {
            r = run(3, wake, seed);
            beside += r.beside;
            took[wake > 2000] += r.took / 300000;
            if (on) assert(!r.beside && r.worst <= wake + 140 + 2500);
            assert(r.n >= 2 && r.n <= 4);
        }
        /* It fails at once, or none is started: 100 ms at most over the backoff's own. */
        r = run(3, 0, seed);
        assert(!r.beside && r.worst <= 5000 + 120);
        /* The API hangs, 15 s for each of three requests: no wait is longer than 8 s, and then it connects beside it. */
        r = run(3, 45000, seed);
        if (on) assert(r.beside && r.worst <= 8000 + 2500 + 120);
        /* Seven minutes and an hour of refusals: it goes on trying, a wake every 30 s, and refreshes its token as before. */
        for (int up : {420, 3500}) for (int wake : {920, 2750, 14000, 45000}) {
            r = run(up, wake, seed);
            assert(r.n >= up / 30 && r.worst <= 15000 * 5 / 4 + 8120 && wakes >= up / 60);
            assert(refreshes == r.n / 3);
            assert(r.took < (up + 30) * 1000000LL);     /* up again: it's soon noticed */
            if (on && wake < 8000) assert(!r.beside);
        }
        /* Told to stop in the middle of the wait (new Wi-Fi, a new pairing, off): over within a moment, no more tries. */
        r = run(3, 45000, seed, 4000 + seed * 10, 550);
        late += r.took > (4000 + seed * 10) * 1000 + 600000;
    }
    assert(!late);
    if (!on) assert(beside > 100);      /* the bug, as the SDK is */
    printf("%d beside a wake; up after %d and %d ms\n", beside, took[0], took[1]);
#if CONFIG_MUSE_LINK_REPLY_VOICE
    /* 100 ms more once it's over, and 100 ms with none, for its stack to be freed. */
    int ms;
    for (ms = 0; muse_tidy_wait(false, ms); ms += 20) {}
    assert(ms == 100);
    for (ms = 0; muse_tidy_wait(ms <= 1000, ms); ms += 20) {}
    assert(ms == 1100);
    /* What is logged. */
    run(3, 2750, 1);
    assert(strstr(s_log, "ms for the VM's wake to end"));
    run(3, 45000, 1);
    assert(strstr(s_log, "still going on after 8000 ms"));
    s_log[0] = '\0';
    muse_tidy_session(true);
    assert(!muse_tidy_due(true) && !s_log[0]);
    assert(!muse_tidy_due(false) && strstr(s_log, "connected: free 62408, largest 38912;") && strstr(s_log, "wake still going on"));
    s_log[0] = '\0';
    now_us += 6000000;
    assert(!muse_tidy_due(false) && !s_log[0]);         /* once a session */
    muse_tidy_session(false);
    assert(!muse_tidy_due(false) && strstr(s_log, "; 0 ms after the backoff, the VM's wake over or none"));
#endif
    return 0;
}
'''


def function(source, head):
    start = source.index(head)
    return source[start:source.index("\n}\n", start) + 3]


class WakeWait(unittest.TestCase):
    def build(self, on):
        source = (E32 / "main/noise_control.cpp").read_text()
        text = "".join(line + "\n" for line in source.splitlines()
                       if line.startswith(("#define RECONNECT_", "#define STABLE_SESSION_MS", "#define VM_REFRESH_FAILURES")))
        for head in ("static bool update_reconnect_policy(session_result_t result,\n                                    uint64_t up_ms,\n"
                     "                                    uint32_t *backoff_ms,\n                                    uint8_t *short_failures) {",
                     "static void reconnect_delay(", "static uint32_t jittered_ms(", "static void noise_ctrl_task("):
            text += function(source, head)
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            (out / "main.cpp").write_text(MAIN.replace("SOURCE\n", text))
            flags = ["-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-Wall", "-Wextra", "-Werror",
                     f"-DCONFIG_MUSE_LINK_REPLY_VOICE={on}", "-DCONFIG_MUSE_LINK_SPLIT_HEAP=0", "-I", str(STUB),
                     "-I", str(E32 / "components/muse")]
            objects = []
            if on:
                objects = [str(out / "t.o")]
                subprocess.run(["gcc", *flags, "-c", str(E32 / "components/muse/reply_voice/muse_tidy.c"), "-o", objects[0]], check=True)
            subprocess.run(["g++", "-std=c++17", *flags, str(out / "main.cpp"), *objects, "-o", str(out / "t")], check=True)
            return subprocess.run([str(out / "t")], check=True, stdout=subprocess.PIPE, text=True).stdout

    def show(self, name, out):
        print(name + ":", next(line for line in out.splitlines() if "beside a wake" in line))

    def test_waits(self):
        self.show("waiting", self.build(1))

    def test_as_the_sdk_is(self):
        self.show("the SDK's own", self.build(0))

    def test_only_the_wake_answers(self):
        """app.c says it's going on from before the wake's task starts until after its requests are freed."""
        control = (E32 / "main/noise_control.cpp").read_text()
        self.assertLess(control.index("bool vm_wake_pending(void);"), control.index("muse_tidy_session("))
        app = (E32 / "main/app.c").read_text()
        self.assertIn("bool vm_wake_pending(void) { return atomic_load(&s_vm_wake_pending); }", app)
        task = function(app, "static void vm_wake_task(void *arg) {")
        end = task.index("atomic_store(&s_vm_wake_pending, false);")
        self.assertLess(max(task.rindex("vm_api_wake_vm("), task.rindex("free(access)"), task.rindex("operation_gate_give()")), end)


if __name__ == "__main__":
    unittest.main()
