"""What a caption shows: the characters the two fonts have between them, the signs and the simplified hanzi changed to
those, and that the added font's license is found. How they look needs the SDK's simulator."""
import ctypes
import os
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
SDK = Path(os.environ["MUSE_SDK"]).resolve()
MUSE = SDK / "esp32/components/muse"
MORE = MUSE / "reply_voice/muse_font_tc_more_16.c"
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE / "scripts"))
import licenses  # noqa: E402


def glyphs(path):
    return {int(x, 16) for x in re.findall(r"^    /\* U\+([0-9A-F]+) ", path.read_text(encoding="utf-8"), re.M)}


FIRST, ADDED = glyphs(MUSE / "fonts/muse_font_cjk_noto_tc_16.c"), glyphs(MORE)
HAN = [(int(a, 16), int(b, 16)) for a, b in
       re.findall(r"\{(0x\w+),(0x\w+)\}", (MUSE / "reply_voice/muse_text_han.h").read_text())]


class Captions(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.tc = cls.build("tc", "-DCONFIG_MUSE_CJK_FONT_NOTO_TC=1", "-DCONFIG_MUSE_LINK_REPLY_VOICE=1")
        cls.sc = cls.build("sc", "-DCONFIG_MUSE_CJK_FONT_NOTO=1", "-DCONFIG_MUSE_LINK_REPLY_VOICE=1")

    @classmethod
    def build(cls, name, *flags):
        so = f"{cls.tmp.name}/{name}.so"
        subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-Wall", "-Wextra", "-Werror", "-D_GNU_SOURCE", *flags, "-include",
                        str(SDK / "esp32/tests/host_compat.h"), f"-I{MUSE}", str(MUSE / "muse_text.c"), "-o", so], check=True)
        return ctypes.CDLL(so)

    @staticmethod
    def show(lib, text, fn="muse_text_to_caption"):
        text = text if isinstance(text, bytes) else text.encode()
        b = ctypes.create_string_buffer(text, 600)
        getattr(lib, fn)(b, ctypes.c_size_t(600))
        return b.value

    def test_the_added_font(self):
        self.assertEqual(len(ADDED), 506)                       # 500, five tone marks, the geta mark
        self.assertEqual(ADDED & FIRST, {0x3013})
        for c in "\u83c7\u6230\u6390\u753a\u02c7":
            self.assertIn(ord(c), FIRST | ADDED)
        self.assertIn("reply_voice/muse_font_tc_more_16.c", (MUSE / "CMakeLists.txt").read_text())
        self.assertIn("fallback = &more_cjk;", (MUSE / "muse_ui.c").read_text())

    def test_its_license(self):
        one = licenses.Licenses(SDK)
        one.source("muse", MORE)
        self.assertTrue([t for t in one.texts if "sil open font license" in t])

    def test_simplified(self):
        self.assertEqual(HAN, sorted(HAN))
        self.assertGreater(len(HAN), 1700)
        han, has = dict(HAN), FIRST | ADDED
        self.assertEqual(len(han), len(HAN))
        self.assertEqual({a for a in han if a in has}, {0x4E48})   # what the fonts have is left alone, but for this one
        self.assertFalse({b for b in han.values() if b not in has})
        for cp in [*range(0x3400, 0xA000), *range(0x20000, 0x20100)]:
            want = chr(han.get(cp, cp)).encode()
            self.assertEqual(self.show(self.tc, chr(cp)), want, hex(cp))
            self.assertEqual(self.show(self.tc, want), want, hex(cp))
            self.assertEqual(self.show(self.sc, chr(cp)), chr(cp).encode(), hex(cp))
            self.assertEqual(self.show(self.tc, chr(cp), "muse_text_to_label"), chr(cp).encode(), hex(cp))
        line = "a\u8fd9b\u4e3a\u4ec0\u4e48"
        self.assertEqual(self.show(self.tc, line).decode(), "a\u9019b\u70ba\u4ec0\u9ebc")
        for cut in (1, 2):                                      # a character cut off at the end
            half = b"ab" + "\u8bf4".encode()[:cut]
            self.assertEqual(self.show(self.tc, half), self.show(self.sc, half))

    def test_signs(self):
        for sign, want in (("\u2460", "(1)"), ("\u2469", "10."), ("\u2473", "20."), ("\u25cf", "*"), ("\u203b", "*"),
                           ("\u25b6", ">"), ("25\u2103", "25oC"), ("\u33a1", "m2"), ("\u2162", "III"), ("n\u01d0", "ni"),
                           ("\u23f07:30", "7:30"), ("\u202ax\u2066", "x"), ("\ufffd", "?"), ("\u2500", "-"), ("\u221e", "oo"),
                           ("x\u00b2\u2075", "x25"), ("\ufe5a", ")"), ("\u02ca", "\u02ca"), ("\u3105", "\u3105")):
            self.assertEqual(self.show(self.tc, sign).decode(), want, sign)


if __name__ == "__main__":
    unittest.main()
