"""What the card shows while Muse is asleep: main/noise_control.cpp's word on each connection, muse_chat_link.c's status
and muse_ui.c's label for it, all as patched, with reply_voice/muse_tidy.c between them, over a made-up clock."""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

E32 = Path(os.environ["MUSE_SDK"]).resolve() / "esp32"
STUB = Path(__file__).resolve().parent / "stub"
MAIN = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "esp_timer.h"
#include "muse_chat.h"
#include "noise_upgrade.h"
#include "reply_voice/muse_tidy.h"
char s_log[8000];
size_t heap_free = 62408, heap_block = 38912;
void test_free(void *p) { (void)p; }
static int64_t clock_us;
int64_t esp_timer_get_time(void) { return clock_us; }
static bool linked = true, wifi = true, ready;
static bool muse_link_vm_linked(void) { return linked; }
static bool muse_wifi_connected(void) { return wifi; }
static bool muse_link_req_ready(void) { return ready; }
#define strlcpy(d, s, n) snprintf(d, n, "%s", s)
STATUS
enum { MUSE_WIFI_CONNECTED, MUSE_WIFI_CONNECTING };
static const char *label(void)
{
    struct { int state; } w = { wifi ? MUSE_WIFI_CONNECTED : MUSE_WIFI_CONNECTING };
    const char *s_idle_name = wifi ? "Ready" : "Reconnecting";
    muse_chat_status_t h;
    muse_chat_status(&h);
LABEL
    return s_idle_name;
}
static void answer(const char *head)
{
    noise_upgrade_result_t upgrade = noise_upgrade_classify(head, strlen(head), false);
NOTE
}
#define SAYS(s) assert(!strcmp(label(), s))
#define ASLEEP answer("HTTP/1.1 502 Bad Gateway\r\n\r\n")
#define AWAKE answer("HTTP/1.1 101 Switching Protocols\r\n\r\n")
static void refused(int secs)           /* a try every 15 s */
{
    for (int i = 0; i < secs; i++, clock_us += 1000000) if (i % 15 == 0) ASLEEP;
}
int main(void)
{
    muse_chat_status_t st;
    SAYS("Ready");                      /* on the way up */
    AWAKE; ready = true; SAYS("Ready");
    clock_us = 3600000000; ready = false;
    for (int i = 0; i < 2; i++, clock_us += 1000) { AWAKE; ASLEEP; assert(!muse_asleep()); }
    AWAKE;
    refused(12); SAYS("Ready");         /* a restart */
    AWAKE; ready = true; SAYS("Ready");
    clock_us += 3600000000; ready = false;
    refused(29); SAYS("Ready");
    refused(2); SAYS("Open Muse app");
    muse_chat_status(&st);
    assert(st.state == MUSE_CHAT_UNREACHABLE && !strcmp(st.detail, "Open the Muse app"));
    for (int i = 0; i < 9 * 60; i++) { refused(60); SAYS("Open Muse app"); }
    wifi = false; SAYS("Reconnecting"); /* says that first */
    wifi = true; SAYS("Open Muse app");
    AWAKE; SAYS("Open Muse app");       /* until Link takes requests */
    ready = true; SAYS("Ready");
    ready = false; SAYS("Ready");       /* each time counts from its own start */
    refused(20); SAYS("Ready");
    linked = false; refused(60); muse_chat_status(&st); assert(st.state == MUSE_CHAT_NOT_SET);
    linked = true;
    answer("HTTP/1.1 401 Unauthorized\r\n\r\n"); muse_chat_status(&st); assert(st.state == MUSE_CHAT_TESTING);
    answer("HTTP/1.1 500 Oops\r\n\r\n"); clock_us += 60000000; muse_chat_status(&st); assert(st.state == MUSE_CHAT_TESTING);
    /* The clock's low 32 bits at 0 */
    clock_us = 4294967296000; ASLEEP; assert(!muse_asleep()); clock_us += 31000000; assert(muse_asleep());
    clock_us = 2 * 4294967296000 - 5000000; AWAKE; ASLEEP; clock_us += 20000000; assert(!muse_asleep()); clock_us += 11000000; assert(muse_asleep());
    return 0;
}
'''


def cut(source, start, end):
    text = source[source.index(start):]
    return text[:text.index(end) + len(end)]


class Asleep(unittest.TestCase):
    def test_what_it_shows(self):
        noise = (E32 / "main/noise_control.cpp").read_text()
        status = cut((E32 / "components/muse/muse_chat_link.c").read_text(), "void muse_chat_status(muse_chat_status_t *out)", "\n}\n")
        label = cut((E32 / "components/muse/muse_ui.c").read_text(), "    static bool s_vm_unreachable;", "    } else {\n        s_vm_unreachable = false;\n    }\n")
        note = re.search(r"noise_upgrade_result_t upgrade = ws_upgrade\(tls\);\n#if CONFIG_MUSE_LINK_REPLY_VOICE\n(.*?)#endif", noise, re.S)[1]
        self.assertIn("muse_asleep_note", note)
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / "t.c").write_text(MAIN.replace("STATUS\n", status).replace("LABEL\n", label).replace("NOTE\n", note))
            r = subprocess.run(["gcc", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=undefined", "-Wall", "-Wextra", "-Werror",
                                "-DCONFIG_MUSE_LINK_REPLY_VOICE=1", "-I", str(STUB), "-I", str(E32 / "components/muse"), "-I", str(E32 / "main"),
                                f"{tmp}/t.c", str(E32 / "components/muse/reply_voice/muse_tidy.c"), "-o", f"{tmp}/t"], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            r = subprocess.run([f"{tmp}/t"], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)


if __name__ == "__main__":
    unittest.main()
