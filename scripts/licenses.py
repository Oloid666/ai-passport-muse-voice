#!/usr/bin/env python3
# AI Passport Muse voice (unofficial). Licensed under the Apache License, Version 2.0; see LICENSE.
"""Writes the licenses of all that is in the firmware, as built: scripts/licenses.py <ESP-IDF's build folder> <the SDK> <out>

What is in it comes from the linker's own maps (the app's and the bootloader's), not from a list here. For each object
that takes room in the image it finds the source file, and with it: the license files from its folder up to the top of
its component, a license written out in the file itself, and its copyright lines. Something without a license, or that
it doesn't know, is an error and nothing is written."""
import json
import os
import re
import sys
from collections import defaultdict
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
LICENSE = re.compile(r"(licen[cs]e|copying|notice)([-_. ].*)?$", re.I)
NOT_TEXT = {".py", ".c", ".h", ".yml", ".yaml", ".json", ".cmake"}
WRITTEN_OUT = re.compile(r"Redistribution and use|Permission is hereby granted|Permission to use, copy", re.I)
ENDS = re.compile(r"SUCH\s+DAMAGES?\.?|IN\s+THE\s+SOFTWARE\.|THIS\s+SOFTWARE\.?\s*$", re.I)
COPYRIGHT = re.compile(r"(?:SPDX-FileCopyrightText:\s*|\bcopyright\b|©|\(c\)\s+(?=\d)).*", re.I)
MENTIONED = re.compile(r"((?:[\w.-]+/)*licenses/[\w.-]+\.txt|LICENSE-[\w-]+\.txt)")
# LVGL's fonts name the files they are made from; their licenses are beside those.
LV_FONTS = {"Montserrat-Medium.ttf": "Montserrat", "FontAwesome5-Solid+Brands+Regular.woff": "FontAwesome5",
            "DejaVuSans.ttf": "DejaVuSans", "SourceHanSansSC-Normal.otf": "SourceHanSansSC",
            "unscii-8.ttf": None}   # in the public domain
GCC = ("GCC's own libraries: GNU General Public License, version 3, with the GCC Runtime Library Exception, version 3.1,\n"
       "which lets a program built with GCC be passed on under terms of its own.\n")


class Problem(Exception):
    pass


def linked(map_file):
    """(archive or None, object) of everything with an address and a size in the image."""
    text = Path(map_file).read_text(errors="replace")
    start = text.find("Linker script and memory map")
    if start < 0:
        raise Problem(f"{Path(map_file).name}: not a linker's map")
    found = set()
    for line in text[start:].splitlines():
        m = re.search(r"\s0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$", line)
        if not m or int(m[1], 16) < 0x3C000000 or not int(m[2], 16):   # debugging information has no address of its own
            continue
        inside = re.fullmatch(r"(.*\.a)\((.+)\)", m[3])
        if inside:
            found.add((inside[1], inside[2]))
        elif re.search(r"\.(o|obj)$", m[3]):
            found.add((None, m[3]))
    if not found:
        raise Problem(f"{Path(map_file).name}: nothing in it")
    return found


def read(path):
    return path.read_text(encoding="utf-8", errors="replace").replace("\r\n", "\n")


def comments(path):
    """The comments a source file starts with, without their stars."""
    text, blocks = read(path)[:60000].lstrip("\ufeff"), []
    while True:
        text = text.lstrip()
        if text.startswith("/*"):
            end = text.find("*/")
            block, text = text[2:end], text[end + 2:]
            blocks.append("\n".join(re.sub(r"^\s*\*+ ?|^\s?", "", line).rstrip() for line in block.split("\n")).strip("*- \n"))
        elif text.startswith("//"):
            block = []
            while text.startswith("//"):
                line, _, text = text.partition("\n")
                block.append(line[2:].strip())
                text = text.lstrip(" \t")
            blocks.append("\n".join(block))
        else:
            return blocks


def squeeze(text):
    return re.sub(r"\W+", " ", text).strip().lower()


class Licenses:
    def __init__(self, sdk):
        self.sdk = Path(sdk).resolve()
        self.idf = None
        self.texts = {}                     # squeezed text -> [title, text, users, copyright lines]
        self.parts = defaultdict(set)       # component -> their squeezed texts
        self.files = {}

    def build(self, folder, map_name):
        folder = Path(folder).resolve()
        about = folder / "project_description.json"
        for f in (about, folder / map_name):
            if not f.is_file():
                raise Problem(f"{f.name} isn't in the build folder")
        about = json.loads(about.read_text())
        self.idf = Path(about["idf_path"]).resolve()
        info, by_file = about["build_component_info"], {}
        for name, c in info.items():
            c["name"], c["dir"] = name, Path(c["dir"]).resolve()
            if c.get("file"):
                by_file[(folder / c["file"]).resolve()] = c
        problems = set()
        for archive, obj in sorted(linked(folder / map_name), key=str):
            try:
                self.object(folder, info, by_file, archive, obj)
            except Problem as e:
                problems.add(str(e))
        if problems:
            raise Problem("\n".join(sorted(problems)))

    def object(self, folder, info, by_file, archive, obj):
        name = Path(archive or obj).name
        if archive is None:
            if "project_elf_src" in name or re.fullmatch(r"crt\w*\.o", name):
                return                      # an empty file of ESP-IDF's; GCC's own start and end
            raise Problem(f"{name}: an object that isn't of any component")
        at = (folder / archive).resolve()
        c = by_file.get(at)
        if not c:                           # a library a component builds inside its own
            m = re.match(r"esp-idf/([^/]+)/", at.relative_to(folder).as_posix()) if at.is_relative_to(folder) else None
            c = info.get(m[1]) if m else None
        if c:
            sources = self.sources(c, re.sub(r"\.(obj|o)$", "", obj))
            for s in sources:
                self.source(c["name"], s)
            if not sources:                 # made at build time, as embedded files are
                self.folder(c["name"], c["dir"], None)
        elif at.is_relative_to(self.idf) or at.is_relative_to(self.sdk):   # built already
            parent = next((x for x in info.values() if at.is_relative_to(x["dir"])), None)
            self.folder(parent["name"] if parent else name, at.parent, None)
            if name == "libnet80211.a":
                self.add(parent["name"] if parent else name, "FreeBSD's net80211", HERE / "licenses/FreeBSD-net80211.txt")
        elif name in ("libgcc.a", "libstdc++.a", "libsupc++.a"):
            self.text("GCC", "GCC Runtime Library Exception", GCC)
        elif name in ("libc.a", "libm.a", "libg.a", "libnosys.a") or "picolibc" in archive:
            for f in ("COPYING.NEWLIB", "COPYING.picolibc"):
                self.add("C library", None, self.idf / "components/esp_libc" / f)
        else:
            raise Problem(f"{name}: a library this doesn't know")

    def sources(self, c, name):
        given = {(c["dir"] / s).resolve() for s in c.get("sources") or [] if Path(s).name == name}
        given = {s for s in given if s.is_file()}
        if given:
            return sorted(given)
        if c["dir"] not in self.files:
            index = self.files[c["dir"]] = defaultdict(list)
            for base, _, names in os.walk(c["dir"]):
                for n in names:
                    index[n].append(Path(base) / n)
        return sorted(self.files[c["dir"]].get(name, []))

    def top(self, path):
        """The highest folder whose license covers this file."""
        managed = self.sdk / "esp32/managed_components"
        if path.is_relative_to(managed):
            return managed / path.relative_to(managed).parts[0]
        for root in (self.sdk, self.idf):
            if path.is_relative_to(root):
                return root
        raise Problem(f"{path.name}: neither in the SDK nor in ESP-IDF")

    def title(self, path):
        managed = self.sdk / "esp32/managed_components"
        for root, name in ((managed, ""), (self.sdk, "muse-gadget-sdk/"), (self.idf, "ESP-IDF/"), (HERE, "")):
            if path.is_relative_to(root):
                return name + path.relative_to(root).as_posix()
        return path.name

    def folder(self, user, at, source, lines=()):
        """The license files nearest above. True if they are more than the SDK's or ESP-IDF's own."""
        top = self.top(at)
        about = (source.name + "\n" + "\n".join(comments(source))).lower() if source else ""
        for d in (at, *at.parents):
            found = []
            for f in sorted(d.iterdir()) if d.is_dir() else ():
                m = LICENSE.fullmatch(f.name)
                if not m or not f.is_file() or f.suffix in NOT_TEXT:
                    continue
                # LICENSE-x is for the files that are about x.
                only = re.match(r"[-_]([A-Za-z0-9]+)", m[2] or "")
                if not only or only[1].lower() in about:
                    found.append(f)
            if any(not f.name.lower().startswith("notice") for f in found):
                for f in found:
                    self.add(user, None, f, lines)
                return d != top or top.parent.name == "managed_components"
            if d == top:
                raise Problem(f"{user}: no license file in {self.title(at)}" + (f" ({source.name})" if source else ""))

    def source(self, user, path):
        blocks = comments(path) if path.suffix.lower() in (".c", ".cpp", ".cc", ".h", ".s") else []
        head = "\n".join(blocks)
        lines = []
        for block in blocks:
            block = re.sub(r"(?im)^(.*(?:copyright|\(c\)).*,)\n\s*(?=\S)", r"\1 ", block)   # names that go on in the next line
            for line in block.split("\n"):
                m = COPYRIGHT.search(line)
                if m and re.search(r"\d{4}|\bby\b", m[0]) and not re.search(r"Espressif|Meta Platforms", m[0]):
                    lines.append(re.sub(r"^SPDX-FileCopyrightText:", "Copyright", m[0]).strip())
        about = path if blocks else None
        own = self.folder(user, path.parent, about)
        written = [b for b in blocks if WRITTEN_OUT.search(b)]
        for b in written:
            # Its words only: the names are kept beside them, and most of a component's files have the same words.
            start = WRITTEN_OUT.search(b).start()
            ends = [m.end() for m in ENDS.finditer(b, start)]
            self.text(user, f"written in {self.title(path)}", b[start:ends[-1]] if ends else b, lines)
        for m in MENTIONED.finditer(head):
            f = next((d / m[1] for d in path.parents if (d / m[1]).is_file()), None)
            if not f:
                raise Problem(f"{path.name}: {m[1]} isn't there")
            self.add(user, None, f)
        others = False
        for m in re.finditer(r"SPDX-License-Identifier:\s*([^\n*]+)", head):
            for one in re.split(r"\s+AND\s+", m[1].strip()):
                one = one.strip("() ").replace("BSD-2-Clause-FreeBSD", "BSD-2-Clause")
                if "Apache-2.0" in one or one == "CC0-1.0" or own or written:
                    continue
                self.add(user, one, HERE / "licenses" / f"{one}.txt", lines)
                others = True
        if lines and not written and not others:
            self.folder(user, path.parent, about, lines)
        if "--format lvgl" in head and path.is_relative_to(self.sdk / "esp32/managed_components"):
            for font in re.findall(r"--font (\S+)", head):
                if font not in LV_FONTS:
                    raise Problem(f"{path.name}: a font this doesn't know, {font}")
                if LV_FONTS[font]:
                    folder = self.top(path) / "scripts/generators/built_in_font/font_license" / LV_FONTS[font]
                    files = [f for f in folder.glob("*") if f.is_file()]
                    if not files:
                        raise Problem(f"{path.name}: no license for {font}")
                    for f in files:
                        self.add(f"{user}'s fonts", None, f)

    def add(self, user, title, path, lines=()):
        if not path.is_file():
            raise Problem(f"{user}: {self.title(path)} isn't there")
        self.text(user, title or self.title(path), read(path), lines)

    def text(self, user, title, text, lines=()):
        key = squeeze(text)
        if not key:
            raise Problem(f"{user}: {title} is empty")
        one = self.texts.setdefault(key, [title, text.strip("\n"), set(), set()])
        if title.count("/") < one[0].count("/"):    # named after the highest of the files that say it
            one[0] = title
        one[2].add(user)
        one[3].update(lines)
        self.parts[user].add(key)

    def write(self, out):
        for key, (title, _, users, lines) in list(self.texts.items()):   # in a license file of all its users too: once
            whole = next((k for k in self.texts if k != key and key in k and users <= self.texts[k][2]), None)
            if title.startswith("written in") and whole:
                self.texts[whole][3].update(lines)
                del self.texts[key]
                for user in users:
                    self.parts[user].discard(key)
        rule = "=" * 100
        # What nearly everything is under comes first.
        keys = sorted(self.texts, key=lambda k: (-len(self.texts[k][2]), self.texts[k][0], k))
        texts, number = [self.texts[k] for k in keys], {k: i for i, k in enumerate(keys, 1)}
        page = ["THIRD-PARTY LICENSES", "",
                "What this firmware is made of, from the linker's own list of what is in it, and the licenses of it all.",
                "NOTICE says more of what was changed.", ""]
        for user in sorted(self.parts, key=str.lower):
            page.append(f"  {user}: " + ", ".join(str(n) for n in sorted(number[t] for t in self.parts[user])))
        for i, (title, text, users, lines) in enumerate(texts, 1):
            if squeeze(text).startswith("apache license version 2 0") and len(users) > 1:
                title = f"Apache License, Version 2.0: one text for the {len(users)} parts below ({title})"
            elif title.startswith("written in") and len(users) > 1:
                name = "MIT License" if squeeze(text).startswith("permission is hereby granted free of charge") else "One text"
                title = f"{name}, for the {len(users)} parts below ({title}, among others)"
            page += ["", rule, f"{i}. {title}", "For: " + ", ".join(sorted(users, key=str.lower)), rule, ""]
            missing = sorted(x for x in lines if squeeze(x) not in squeeze(text))
            if missing:
                page += ["In the sources:", *("  " + x for x in missing), ""]
            page.append(text)
        Path(out).write_text("\n".join(page) + "\n", encoding="utf-8")
        return len(self.parts), len(texts)


def main(build, sdk, out):
    Path(out).unlink(missing_ok=True)
    names = [f.name for f in Path(build).glob("*.map")]
    if len(names) != 1:
        raise Problem("the build folder should have one .map")
    all_of_it = Licenses(sdk)
    all_of_it.build(build, names[0])
    all_of_it.build(Path(build) / "bootloader", "bootloader.map")
    print("licenses: %d parts, %d texts" % all_of_it.write(out))


if __name__ == "__main__":
    try:
        main(*sys.argv[1:])
    except Problem as e:
        sys.exit(f"licenses: {e}")
