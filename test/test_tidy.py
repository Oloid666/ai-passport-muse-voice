"""reply_voice/muse_tidy.c with the piece of main/noise_control.cpp's session loop that asks it, over a made-up clock and
heap."""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

E32 = Path(os.environ["MUSE_SDK"]).resolve() / "esp32"
STUB = Path(__file__).resolve().parent / "stub"
MAIN = r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstddef>
#include <cstring>
extern "C" {
#include "esp_heap_caps.h"
}
#undef free
#include "esp_log.h"
#include "reply_voice/muse_tidy.h"
char s_log[8000];
size_t heap_free = 62408, heap_block = 38912;
static int64_t clock_us;
static int held;                        /* the test build's pins */
extern "C" void *heap_caps_malloc(size_t n, int) {
    held++;
    if (heap_block > 38000) heap_block = n > 30000 ? 0 : 23000;   /* all of the big one, or a piece of it */
    else if (heap_block > 8192) heap_block = 7936;
    return malloc(n);
}
extern "C" int64_t esp_timer_get_time(void) { return clock_us; }
extern "C" void test_free(void *p) {
    if (p) held--;
    if (p && !heap_block) heap_block = 38912;
    free(p);
}

struct req_stream { int64_t id; };
#define REQ_MAX_STREAMS 3
static req_stream s_req_streams[REQ_MAX_STREAMS];
static bool vm_wake_pending() { return false; }
static bool s_register_acked, s_running = true;
static struct { char *json; } control_tx;
static int result_q, req_q, *s_result_q = &result_q, *s_req_q = &req_q;
static int uxQueueMessagesWaiting(int *q) { return *q; }

/* What a failed turn logs of the sending. */
static const char *TAG = "t";
#define NOISE_TX_DMA_RESERVE_BYTES 16384
#define REQ_QUEUE_LEN 6
static bool s_connected = true;
static int s_req_queued_bytes = 4096;
static bool noise_tx_has_dma_headroom(size_t *n) { *n = 9000; return false; }
LOG

/* The loop for this long, with a ping a minute; how long until it ended the session, or -1. */
static int session(int secs)
{
    const char *end_reason = "stopped";
    int64_t from = clock_us;
    bool error = false;
    int turns = 0;
START
    while (!error && s_running) {
        bool did = false;
        if (++turns % 600 == 0) did = true;
        clock_us += 100000;
        if (clock_us - from > secs * 1000000LL) return -1;
HOOK
        (void)did;
    }
    assert(end_reason[0] == 'f' && !error);
    return (int)((clock_us - from) / 1000000);
}

int main()
{
    req_q = 6;
    noise_ctrl_log_sending();
    assert(strstr(s_log, "sending: free 62408, for DMA 9000 (needs 16384), largest 38912; 6 of 6 requests queued, 4096 bytes; session up"));
    s_req_q = nullptr;                  /* no memory for the queue */
    noise_ctrl_log_sending();
    assert(strstr(s_log, "; 0 of 6 requests"));
    s_req_q = &req_q;
    req_q = 0;
    s_register_acked = true;
#if CONFIG_MUSE_LINK_SPLIT_HEAP == 1
    int t = session(600);               /* split by itself, then mended */
    assert(t >= 60 && t <= 75 && !held);
    heap_block = 38912;
    assert(session(600) == -1 && !held && heap_block == 38912);
#elif CONFIG_MUSE_LINK_SPLIT_HEAP == 2
    for (int i = 0; i < 2; i++) {       /* in every session, and left so */
        heap_block = 38912;
        assert(session(4000) == -1 && held && heap_block < 38912);
    }
#else
    assert(session(4000) == -1);        /* as most connects leave it */
    heap_block = 32768;
    assert(session(4000) == -1);

    heap_block = 15360;                 /* a bad one: once, and good again */
    int t = session(600);
    assert(t >= 60 && t <= 70);
    heap_block = 38912;
    assert(session(4000) == -1);

    heap_block = 27648;                 /* never good: three times, and no more however long and often it connects */
    for (int i = 0; i < 3; i++) assert(session(600) > 0);
    for (int i = 0; i < 20; i++) assert(session(4000) == -1);
    heap_block = 38912;                 /* seen good: it tries again */
    assert(session(30) == -1);
    heap_block = 12288;
    assert(session(600) > 0);
    heap_block = 38912;
    assert(session(30) == -1);

    heap_block = 15360;                 /* anything going on: not then */
    heap_free = 49151;
    assert(session(600) == -1);         /* in use, not in pieces */
    heap_free = 62408;
    s_register_acked = false;
    assert(session(600) == -1);
    s_register_acked = true;
    for (auto &s : s_req_streams) {
        s.id = 7;
        assert(session(600) == -1);
        s.id = 0;
    }
    for (int *q : { s_result_q, s_req_q }) {
        *q = 1;
        assert(session(600) == -1);
        *q = 0;
    }
    char json;
    control_tx.json = &json;
    assert(session(600) == -1);
    control_tx.json = nullptr;

    muse_tidy_session(false);           /* a reply in between: the minute starts over */
    int64_t from = clock_us;
    for (; clock_us - from < 50000000; clock_us += 100000) assert(!muse_tidy_due(false));
    assert(!muse_tidy_due(true));
    from = clock_us;
    while (!muse_tidy_due(false)) clock_us += 100000;
    assert(clock_us - from >= 60000000 && clock_us - from <= 70000000);
    assert(!held);
#endif
    return 0;
}
'''


class Tidy(unittest.TestCase):
    def test_all(self):
        source = (E32 / "main/noise_control.cpp").read_text()
        hooks = re.findall(r"#if CONFIG_MUSE_LINK_REPLY_VOICE\n(.*?)#endif\n", source, re.S)
        self.assertEqual(len(hooks), 6)
        self.assertIn("muse_asleep_note", hooks[2])
        self.assertIn("muse_tidy.h", hooks[0])
        self.assertIn("noise_ctrl_log_sending", hooks[1])
        self.assertIn("muse_tidy_session", hooks[3])
        self.assertIn("muse_tidy_due", hooks[4])
        program = MAIN.replace("LOG\n", hooks[1]).replace("START\n", hooks[3]).replace("HOOK\n", hooks[4])
        san = ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-Wall", "-Wextra", "-Werror"]
        for split in (0, 1, 2):
            with self.subTest(split=split), tempfile.TemporaryDirectory() as tmp:
                out = Path(tmp)
                (out / "main.cpp").write_text(program)
                flags = san + [f"-DCONFIG_MUSE_LINK_SPLIT_HEAP={split}", "-I", str(STUB), "-I", str(E32 / "components/muse")]
                subprocess.run(["gcc", *flags, "-c", str(E32 / "components/muse/reply_voice/muse_tidy.c"), "-o", str(out / "t.o")], check=True)
                subprocess.run(["g++", "-std=c++17", *flags, str(out / "main.cpp"), str(out / "t.o"), "-o", str(out / "t")], check=True)
                subprocess.run([str(out / "t")], check=True, stdout=subprocess.DEVNULL)


if __name__ == "__main__":
    unittest.main()
