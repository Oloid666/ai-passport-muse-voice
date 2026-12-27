"""The spoken turn: the SDK's own muse_chat_link.c, as patched, on its test's stand-in Link, with a stand-in for the
speech itself (test_reply_voice.c tests that). Also runs the SDK's tests of it with the option off.
MUSE_SDK=<patched SDK> python3 test_chat_link.py"""
import os
import subprocess
import sys
import unittest
from pathlib import Path

E32 = Path(os.environ["MUSE_SDK"]).resolve() / "esp32"
sys.path.insert(0, str(E32 / "tests"))
import test_muse_chat_link_errors as official  # noqa: E402

VOICE = r'''
static bool wanted = true, can = true, talking, sounding = true; static char said[16][80], words[16][1100]; static unsigned nsaid, stops;
static size_t voice_at, voice_len; static bool voice_done;
bool muse_reply_voice_wanted(void) { return wanted; }
bool muse_reply_voice_start(const char *m, const char *t, size_t n) {
    assert(!talking); snprintf(said[nsaid], 80, "%s", m); snprintf(words[nsaid++], 1100, "%.*s", (int)n, t);
    voice_at = 0; voice_done = false; voice_len = n; return talking = can;
}
size_t muse_reply_voice_read(int16_t *pcm, size_t n) { if (!talking) return 0; pcm[0] = 7; return n; }
bool muse_reply_voice_busy(void) { return talking; }
size_t muse_reply_voice_at(void) { return voice_done ? voice_len : voice_at; }
bool muse_reply_voice_started(void) { return talking && sounding; }
void muse_reply_voice_stop(void) { if (talking) stops++; talking = false; }
static bool asleep; bool muse_asleep(void) { return asleep; }
static unsigned logged; static void (*on_log)(void);
void noise_ctrl_log_sending(void) { logged++; if (on_log) on_log(); }
static void spoken(void) { talking = false; voice_done = true; }
'''

MAIN = r'''
static bool logged_stage;
static void see_stage(void) { logged_stage = s_turn.stage != NULL; }   /* before the turn lets anything go */
static void ask(void) { muse_chat_turn_cancel(); nsaid = stops = 0; talking = false; can = true; begin(); release(); note_ack(); }
static void runs_out(void) { for (int i = 0; i < 3000 && s_turn.phase != T_IDLE; i++) { now += 20000; pump(); } assert(s_turn.phase == T_IDLE); }
int main(void) {
    int16_t b[320]; char page[128], text[72];
    muse_chat_start();
    /* One reply: said, the caption at the speech's pace, the turn over once it's said and quiet */
    ask(); final("a", "note", "Hello there friend"); pump();
    assert(nsaid == 1 && !strcmp(said[0], "a") && !strcmp(words[0], "Hello there friend") && talking);
    assert(muse_chat_turn_read(b, 320, 0) == 320 && b[0] == 7 && muse_chat_turn_caption(0, page, sizeof(page)));
    assert(muse_chat_turn_event(text, sizeof(text)) == MUSE_CHAT_EV_SENT && muse_chat_turn_event(text, sizeof(text)) == MUSE_CHAT_EV_REPLY);
    now += 30000000; pump(); assert(s_turn.phase == T_REPLY && read_at(now) == 0);
    voice_at = 6; assert(read_at(now) == 6); voice_at = 99; assert(read_at(now) == strlen(s_turn.text));
    spoken(); pump(); assert(s_turn.phase == T_IDLE && !muse_chat_turn_read(b, 320, 0) && nsaid == 1);
    muse_chat_ev_t last = MUSE_CHAT_EV_NONE, ev;
    while ((ev = muse_chat_turn_event(text, sizeof(text))) != MUSE_CHAT_EV_NONE) last = ev;
    assert(last == MUSE_CHAT_EV_DONE);
    /* The text waits for the first of the speech; without it 2 s, or until it's known there's none. It never goes again. */
#define TEXTS() ({ int k = 0; while ((ev = muse_chat_turn_event(text, sizeof(text))) != MUSE_CHAT_EV_NONE) k += ev == MUSE_CHAT_EV_REPLY; k; })
    sounding = false;
    ask(); final("a", "note", "Hello there"); pump(); now += 1900000; pump(); assert(!TEXTS()); sounding = true; pump(); assert(TEXTS() == 1);
    sounding = false; final("a", "note", "Hello again"); pump(); assert(TEXTS() == 1); sounding = true; spoken(); runs_out();
    sounding = false;
    ask(); final("a", "note", "Hello there"); pump(); now += 1500000; final("b", "note", "More"); pump(); assert(!TEXTS()); now += 600000; pump(); assert(TEXTS() == 1); spoken(); pump(); spoken(); runs_out();
    ask(); final("a", "note", "Hello there"); pump(); assert(!TEXTS()); now += 300000; talking = false; pump(); assert(TEXTS() == 1); runs_out();
    ask(); can = false; final("a", "note", "Hello there"); pump(); assert(TEXTS() == 1);
    can = true; final("b", "note", "More"); pump(); assert(talking && !s_turn.t_hold); spoken(); runs_out();
    ask(); final("a", "note", "Hello there"); pump(); final("a", "note", ""); pump(); assert(!talking); muse_chat_turn_cancel();
    ask(); final("a", "note", "Hello there"); pump(); muse_chat_turn_cancel(); assert(!talking); sounding = true;
    /* The canonical row after the live one, and the same row again: said once */
    ask(); final("a", "note", "One"); pump(); final("assistant-msg-a", "note", "One"); pump(); assert(nsaid == 1); spoken(); runs_out(); assert(nsaid == 1);
    /* Three messages: one after another, each its own words, the caption carrying on */
    ask(); final("a", "note", "One."); pump(); final("b", "note", "Two two."); pump(); final("c", "note", "Three"); pump();
    assert(nsaid == 1 && !strcmp(s_turn.text, "One. Two two. Three"));
    spoken(); pump(); assert(nsaid == 2 && !strcmp(said[1], "b") && !strcmp(words[1], "Two two.") && talking && read_at(now) == 5);
    voice_at = 4; assert(read_at(now) == 9);
    spoken(); pump(); assert(nsaid == 3 && !strcmp(words[2], "Three") && read_at(now) == 14); spoken(); runs_out(); assert(nsaid == 3);
    /* One that comes in the quiet after the first */
    ask(); final("a", "note", "One"); pump(); spoken(); pump(); assert(s_turn.phase == T_REPLY);
    now += 1000000; final("b", "note", "Two"); pump(); assert(nsaid == 2 && talking); spoken(); runs_out();
    /* No speech to be had (memory): read at reading pace, as without the option */
    ask(); can = false; final("a", "note", "Text only then"); pump(); assert(nsaid == 1 && !talking && !muse_chat_turn_read(b, 320, 0));
    assert(!read_at(now)); now += 500000; assert(read_at(now) == 7); runs_out(); assert(nsaid == 1);
    /* The server has none, seconds later: reading starts there, not past the text */
    ask(); final("a", "note", "Text after all, it turns out"); pump(); now += 5000000; talking = false; pump();
    assert(read_at(now) == 0 && s_turn.phase == T_REPLY); now += 1000000; pump(); assert(read_at(now) == 14 && s_turn.phase == T_REPLY); runs_out();
    /* It breaks off halfway: reading goes on from there */
    ask(); final("a", "note", "Text after all, it turns out"); pump(); voice_at = 15; now += 5000000; talking = false; pump(); assert(read_at(now) == 15); runs_out();
    /* A press, or a turn that fails, ends the speech; the next turn is as any */
    ask(); final("a", "note", "One"); pump(); assert(talking); muse_chat_turn_cancel(); assert(!talking && stops == 1);
    begin(); release(); note_ack(); nsaid = 0; final("n", "note", "New"); pump(); assert(nsaid == 1 && !strcmp(words[0], "New"));
    feed(RX_SUB, -1, NULL, 0, true); pump(); assert(s_turn.phase == T_IDLE && !talking);
    /* Taken back as it's said: it stops, and the next is said */
    ask(); final("a", "note", "First"); pump(); final("b", "note", "Second"); pump(); voice_at = 3;
    final("a", "note", ""); pump(); assert(stops == 1 && nsaid == 2 && !strcmp(words[1], "Second") && talking && !strcmp(s_turn.text, "Second"));
    assert(read_at(now) == 0); spoken(); runs_out();
    /* Taken back after it was said, or before: the one being said goes on in place, and nothing is said twice or left out */
    ask(); final("a", "note", "First"); pump(); final("b", "note", "Second"); pump(); spoken(); pump(); voice_at = 2; assert(read_at(now) == 8);
    final("a", "note", ""); pump(); assert(!stops && talking && nsaid == 2 && read_at(now) == 2); spoken(); runs_out(); assert(nsaid == 2);
    ask(); final("a", "note", "First"); pump(); final("b", "note", "Second"); pump(); final("c", "note", "Third"); pump();
    final("b", "note", ""); pump(); spoken(); pump(); assert(nsaid == 2 && !strcmp(said[1], "c") && !strcmp(words[1], "Third")); spoken(); runs_out(); assert(nsaid == 2);
    ask(); final("a", "note", "Only"); pump(); final("a", "note", ""); pump(); assert(!talking && !s_turn.text[0]); muse_chat_turn_cancel();
    /* Corrected as it's said: the speech goes on, the caption stays within its text */
    ask(); final("a", "note", "A long first text"); pump(); voice_at = 12; final("a", "note", "Short"); pump();
    assert(talking && nsaid == 1 && !strcmp(s_turn.text, "Short") && read_at(now) == 5);
    now += 30000000; pump(); assert(talking && s_turn.phase == T_REPLY); spoken(); runs_out();
    /* More than the text shown at once: the oldest go, the rest are said in order */
    ask(); for (int i = 0; i < 10; i++) { char id[4], t[8]; snprintf(id, 4, "m%d", i); snprintf(t, 8, "T%d", i); final(id, "note", t); pump(); }
    assert(s_turn.seen_count == LINK_IDS); for (int i = 0; i < 12; i++) { spoken(); pump(); }
    assert(!strcmp(said[nsaid - 1], "m9")); for (unsigned i = 1; i < nsaid; i++) assert(strcmp(said[i - 1], said[i]) < 0); runs_out();
    /* The speaker off: asked for as text, and nothing said */
    muse_chat_turn_cancel(); wanted = false; begin(); assert(!s_turn.voice); release(); note_ack(); nsaid = 0;
    final("a", "note", "Quiet"); pump(); assert(!nsaid && s_turn.replied); runs_out();
    /* Any turn that fails logs what sending waited for, once and first */
    unsigned was = logged; on_log = see_stage; begin(); s_turn.stage_len = STAGE_BYTES - 2; fail_send = 1;
    muse_chat_turn_audio((const int16_t[]){ 1 }, 1); assert(s_turn.phase == T_IDLE && !strcmp(s_turn.error, "CAN'T KEEP UP") && logged == was + 1 && logged_stage);
    fail_send = 1;    muse_chat_turn_begin(); assert(!strcmp(s_turn.error, "CAN'T REACH MUSE") && logged == was + 2 && logged_stage);
    begin(); muse_chat_turn_cancel(); assert(logged == was + 2);
    puts("chat link ok");
    return 0;
}
'''


class Spoken(unittest.TestCase):
    def test_spoken_turn(self):
        real = subprocess.run

        def build(cmd, **more):
            src = next(Path(c) for c in cmd if str(c).endswith("chat.c"))
            code = src.read_text()
            if "int main(int" in code:   # the second build, with the Watcher's parts, is of the same file
                head, main = code.index("#define malloc test_malloc"), code.index("int main(int")
                code = "#define CONFIG_MUSE_LINK_REPLY_VOICE 1\n" + code[:head] + VOICE + code[head:main] + MAIN
                # The head asks for a voice reply when one is wanted, and is still whole JSON.
                code = code.replace(r'assert(strstr(data,"\"output_modality\":\"text\""));',
                                    r'assert(strstr(data, wanted ? "\"output_modality\":\"voice\",\"device\":" : "\"output_modality\":\"text\",\"device\":") && ((const char *)data)[len - 1] == 34 && !memchr(data, 0, len));')
                assert "wanted ?" in code
                code = code.replace("static int64_t muse_link_req_open(", "static bool wanted;\nstatic int64_t muse_link_req_open(", 1)
                src.write_text(code)
            return real([c for c in cmd if c not in ("-Werror", "-Wextra", "-Wall")] + ["-w", "-fsanitize=address,undefined"], **more)
        subprocess.run = build
        try:
            official.ChatLinkErrors.setUpClass()
        finally:
            subprocess.run = real
        real([str(official.ChatLinkErrors.binary)], check=True)


class Official(official.ChatLinkErrors):
    """The SDK's own tests, with the option off."""


class SpeakerOff(official.ChatLinkErrors):
    """The same with it on and the speaker off: nothing may differ."""
    @classmethod
    def setUpClass(cls):
        real = subprocess.run

        def build(cmd, **more):
            src = next(Path(c) for c in cmd if str(c).endswith("chat.c"))
            code = src.read_text()
            if "static bool wanted" not in code:
                at = code.index("#define malloc test_malloc")
                src.write_text("#define CONFIG_MUSE_LINK_REPLY_VOICE 1\n" + code[:at] + VOICE.replace("wanted = true", "wanted = false") + code[at:])
            return real([c for c in cmd if c != "-Werror"] + ["-w"], **more)
        subprocess.run = build
        try:
            super().setUpClass()
        finally:
            subprocess.run = real


if __name__ == "__main__":
    unittest.main()
