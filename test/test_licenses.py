"""scripts/licenses.py, on a small made-up ESP-IDF, SDK and linker's maps."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[1] / "scripts/licenses.py"
BSD = "Redistribution and use in source and binary forms are permitted.\n%s SUCH DAMAGE."
FONT = "/*\n * Opts: --font Montserrat-Medium.ttf -r 0x20 --font %s -r 61441 --format lvgl -o x.c\n */\n"


def mapped(archive, obj, address=0x42000020, size=0x10):
    return f" .text.a_long_name\n                0x{address:016x} {size:#10x} {archive}({obj})\n"


class Licenses(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="lic ")
        self.addCleanup(tmp.cleanup)
        self.top = Path(tmp.name).resolve()
        self.idf, self.sdk, self.out = self.top / "idf", self.top / "sdk", self.top / "out.txt"
        self.build = self.sdk / "esp32/build-voice"
        self.info, self.app, self.boot = {}, "", ""
        self.put(self.idf / "LICENSE", "Apache License, ESP-IDF")
        self.put(self.sdk / "LICENSE", "Apache License, the SDK")
        self.put(self.idf / "components/esp_libc/COPYING.NEWLIB", "newlib's")
        self.put(self.idf / "components/esp_libc/COPYING.picolibc", "picolibc's")
        self.component("log", self.idf / "components/log", {"log.c": "/* SPDX-License-Identifier: Apache-2.0 */\n"})
        self.boot, self.app = self.app, ""
        self.component("main", self.sdk / "esp32/main", {"app.c": "// Copyright (c) Meta Platforms, Inc. and affiliates.\nint x;\n"})

    def put(self, path, text=""):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def component(self, name, folder, sources, linked=None):
        for s, text in sources.items():
            self.put(folder / s, text)
        self.info[name] = {"dir": str(folder), "file": str(self.build / f"esp-idf/{name}/lib{name}.a"),
                           "sources": [str(folder / s) for s in sources]}
        for s in sources if linked is None else linked:
            self.app += mapped(f"esp-idf/{name}/lib{name}.a", Path(s).name + ".obj")

    def run_it(self):
        about = json.dumps({"idf_path": str(self.idf), "build_component_info": self.info})
        for folder, name, text in ((self.build, "muse-gadget.map", self.app), (self.build / "bootloader", "bootloader.map", self.boot)):
            self.put(folder / name, "Archive member included\n x.a(never.c.obj)\n\nLinker script and memory map\n\n" + text)
            self.put(folder / "project_description.json", about)
        r = subprocess.run([sys.executable, str(SCRIPT), str(self.build), str(self.sdk), str(self.out)], capture_output=True, text=True)
        self.assertEqual(self.out.exists(), r.returncode == 0)
        return r

    def good(self):
        r = self.run_it()
        self.assertEqual(r.returncode, 0, r.stderr)
        text = self.out.read_text()
        self.assertNotIn(str(self.top), text)       # no path of the computer
        return text

    def bad(self, *words):
        r = self.run_it()
        self.assertEqual(r.returncode, 1)
        for w in words:
            self.assertIn(w, r.stderr)
        self.assertNotIn("Traceback", r.stderr)

    def test_only_what_is_linked(self):
        lwip = self.idf / "components/lwip"
        self.put(lwip / "lwip/COPYING", "lwIP's license")
        self.component("lwip", lwip, {
            "lwip/src/tcp.c": "/** @file */\n/*\n * Copyright (c) 2001 Someone,\n *   Somewhere\n * " + BSD % "tcp" + "\n */\n#include <x.h>\n",
            "lwip/src/udp.c": "/*\n * Copyright (c) 2002 Another.\n * " + BSD % "tcp" + "\n */\n",
            "lwip/src/ppp.c": "/* Copyright (c) 1999 Unused\n * " + BSD % "ppp" + " */\n"}, ["tcp.c", "udp.c"])
        self.app += mapped("esp-idf/lwip/liblwip.a", "ppp.c.obj", 0x1234)       # debugging information
        self.app += mapped("esp-idf/lwip/liblwip.a", "ppp.c.obj", size=0)
        text = self.good()
        for once in ("lwIP's license", BSD % "tcp", "Copyright (c) 2001 Someone, Somewhere", "Copyright (c) 2002 Another.",
                     "Apache License, ESP-IDF", "Apache License, the SDK"):
            self.assertEqual(text.count(once), 1, once)
        self.assertNotIn("Unused", text)
        self.assertNotIn("\nnewlib's", text)
        self.assertRegex(text, r"\n  lwip: \d+, \d+\n")

    def test_libraries(self):
        self.put(self.idf / "components/esp_wifi/lib/LICENSE", "The Wi-Fi library's")
        self.info["esp_wifi"] = {"dir": str(self.idf / "components/esp_wifi"), "file": "", "sources": []}
        self.app += mapped(self.idf / "components/esp_wifi/lib/esp32c3/libnet80211.a", "ieee80211.o")
        self.app += mapped("/opt/riscv32-esp-elf/lib/libc.a", "memcpy.o") + mapped("/opt/riscv32-esp-elf/lib/libgcc.a", "div.o")
        self.app += " .text 0x42000020 0x10 CMakeFiles/muse-gadget.elf.dir/project_elf_src_esp32c3.c.obj\n"
        text = self.good()
        for w in ("The Wi-Fi library's", "Sam Leffler", "newlib's", "picolibc's", "GCC Runtime Library Exception"):
            self.assertIn(w, text)
        self.app += mapped("/opt/riscv32-esp-elf/lib/libother.a", "x.o") + " .text 0x42000020 0x10 stray.o\n"
        self.bad("libother.a", "stray.o")

    def test_one_text_of_many(self):
        for f in (self.idf / "LICENSE", self.sdk / "LICENSE", self.idf / "components/bt/controller/lib/LICENSE"):
            self.put(f, "Apache License\n  Version 2.0, January 2004\n")
        self.component("bt", self.idf / "components/bt", {"controller/lib/a.c": "", "b.c": ""})
        text = self.good()
        self.assertIn("\n1. Apache License, Version 2.0: one text for the 3 parts below (ESP-IDF/LICENSE)\nFor: bt, log, main\n", text)
        self.assertEqual(text.count("January 2004"), 1)
        for name in ("one", "two"):
            self.component(name, self.idf / "components" / name, {name + ".c": f"/* Copyright (c) 2001 {name}\n * Permission is hereby granted, free of charge. OTHER DEALINGS IN THE SOFTWARE. */\n"})
        self.assertIn("MIT License, for the 2 parts below (written in ESP-IDF/components/one/one.c, among others)\nFor: one, two\n", self.good())

    def test_library_in_a_component(self):
        tls = self.idf / "components/mbedtls"
        self.component("mbedtls", tls, {"port.c": ""})
        self.put(tls / "mbedtls/LICENSE", "Mbed TLS's")
        self.put(tls / "mbedtls/library/aes.c", "int x;")
        self.app += mapped("esp-idf/mbedtls/mbedtls/library/libmbedtls.a", "aes.c.obj")
        self.assertIn("Mbed TLS's", self.good())

    def test_a_managed_component_needs_its_own(self):
        cjson = self.sdk / "esp32/managed_components/espressif__cjson"
        self.component("espressif__cjson", cjson, {"cJSON/cJSON.c": "/* Copyright (c) 2009 Dave */"})
        self.bad("espressif__cjson", "no license")
        self.put(cjson / "cJSON/LICENSE", "")
        self.bad("is empty")
        self.put(cjson / "cJSON/LICENSE", "cJSON's")
        self.assertIn("cJSON's", self.good())

    def test_fonts(self):
        lvgl = self.sdk / "esp32/managed_components/lvgl__lvgl"
        self.put(lvgl / "LICENCE.txt", "LVGL's")
        licenses = lvgl / "scripts/generators/built_in_font/font_license"
        self.put(licenses / "Montserrat/OFL.txt", "Montserrat's")
        self.component("lvgl__lvgl", lvgl, {"src/m.c": FONT % "FontAwesome5-Solid+Brands+Regular.woff"})
        self.bad("no license for FontAwesome5")
        self.put(licenses / "FontAwesome5/LICENSE.txt", "Font Awesome's")
        fonts = self.sdk / "esp32/components/muse/fonts"
        for x in ("noto-cjk", "twemoji"):
            self.put(fonts / f"LICENSE-{x}.txt", f"The license of {x}")
        self.component("muse", fonts.parent, {"fonts/tc.c": "/* Noto Sans TC; see LICENSE-noto-cjk.txt. */\n", "ui.c": ""})
        text = self.good()
        for w in ("LVGL's", "Montserrat's", "Font Awesome's", "The license of noto-cjk"):
            self.assertIn(w, text)
        self.assertNotIn("twemoji", text)
        self.put(lvgl / "src/m.c", FONT % "New.ttf")
        self.bad("New.ttf")

    def test_named_but_not_there(self):
        self.component("muse", self.sdk / "esp32/components/muse", {"b.c": "/* From x: devices/licenses/x.txt */\n"})
        self.bad("devices/licenses/x.txt isn't there")
        self.put(self.sdk / "esp32/devices/licenses/x.txt", "The license of x")
        self.assertIn("The license of x", self.good())

    def test_only_a_tag(self):
        heap = self.idf / "components/heap"
        self.component("heap", heap, {"tlsf.c": "/*\n * SPDX-FileCopyrightText: 2006-2016 Matthew Conte\n *\n * SPDX-License-Identifier: BSD-3-Clause\n */\n"})
        text = self.good()
        self.assertIn("Neither the name of the copyright holder", text)
        self.assertIn("Copyright 2006-2016 Matthew Conte", text)
        self.put(heap / "tlsf.c", "// SPDX-License-Identifier: Odd-1.0\n")
        self.bad("Odd-1.0")

    def test_build_not_whole(self):
        self.run_it()
        for name in ("bootloader/bootloader.map", "bootloader/project_description.json", "muse-gadget.map"):
            f = self.build / name
            text = f.read_text()
            f.unlink()
            r = subprocess.run([sys.executable, str(SCRIPT), str(self.build), str(self.sdk), str(self.out)], capture_output=True, text=True)
            self.assertEqual((r.returncode, self.out.exists()), (1, False), name)
            f.write_text(text)
        self.app = ""
        self.bad("nothing in it")


if __name__ == "__main__":
    unittest.main()
