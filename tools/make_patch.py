#!/usr/bin/env python3
"""Writes installer/data/program.patch from a finished build, so that the installer can make the program without a compiler.

    python tools/make_patch.py BUILD GAME

BUILD: the folder tools/build.py wrote. GAME: game.bin, the arcade program (installer/convert/rom.py). The patch must not
hold anything of the arcade program: what is found there, addresses apart, is only named by its place. The report says how
much is copied, and lists what remains in clear inside the data and the library, which should be nothing but the few
values this port changes. Format: installer/convert/program.py."""
import argparse
import hashlib
import json
import lzma
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "installer"))
from convert import program  # noqa: E402

LOAD = 0x80010000
HEADER = 2048           # of the executable
SHORTEST = 5            # words of a new copy
LONGEST_GAP = 16        # words that may differ inside a copy


def shape(word):
    """A word without the part that holds an address, and how that part is corrected (None: nothing to correct)."""
    op = word >> 26
    if LOAD <= word < LOAD + 0x800000:
        return -1, 0
    if op in (2, 3):
        return op << 26, 2
    if op in (8, 9, 13, 15) or op >= 32:
        return word & 0xFFFF0000, 1
    return word, None


def short_executable(build):
    """The executable without its variables, which the start of the program clears itself."""
    data = bytearray((build / "TTT-PS1.EXE").read_bytes())
    text = (build / "ttt.map").read_text(errors="replace")
    end = int(re.search(r"^\s*0x([0-9a-f]{8,16})\s+bss_START = \.", text, re.M)[1], 16)
    size = (end - LOAD + 2047) & ~2047
    assert data[:8] == b"PS-X EXE" and not any(data[HEADER + size:]), "data after the start of the variables"
    struct.pack_into("<I", data, 0x1C, size)
    return bytes(data[:HEADER + size])


def overlays(build):
    """[name, place in OVL.BIN, size] of each overlay, by number."""
    rows = [line.split("\t") for line in (build / "overlays.tsv").read_text(encoding="utf-8").splitlines()[1:]]
    return [[name, int(place, 16), int(size, 16)] for name, place, size in rows]


def find_copies(target, game):
    """[(place, source, length)] in bytes."""
    new, old = (struct.unpack(f"<{len(d) // 4}I", d[:len(d) & ~3]) for d in (target, game))
    new_shape, old_shape = [shape(w)[0] for w in new], [shape(w)[0] for w in old]
    index = defaultdict(list)
    for i in range(len(old) - SHORTEST):
        key = tuple(old_shape[i:i + SHORTEST])
        if len(set(key)) > 1 and len(index[key]) < 16:
            index[key].append(i)

    def follow(i, j):
        """Words covered from (i, j) on, stepping over short differences when the copy goes on after them."""
        n = 0
        while True:
            while i + n < len(new) and j + n < len(old) and new_shape[i + n] == old_shape[j + n]:
                n += 1
            for k in range(n + 1, n + LONGEST_GAP + 1):
                if i + k + SHORTEST <= len(new) and new_shape[i + k:i + k + SHORTEST] == old_shape[j + k:j + k + SHORTEST]:
                    n = k
                    break
            else:
                return n

    copies, i = [], HEADER // 4
    while i < len(new):
        best = max(((follow(i, j), -j) for j in index.get(tuple(new_shape[i:i + SHORTEST]), ())), default=(0, 0))
        n, j = best[0], -best[1]
        if n >= SHORTEST and 2 * sum(new[i + k] == old[j + k] for k in range(n)) >= n:
            copies.append((4 * i, 4 * j, 4 * n))
            i += n
        else:
            i += 1
    return copies


def arcade_ranges(build, size):
    """[(start, end)] in the executable (`size` bytes) of the arcade's data and of the library, by the linker's map."""
    text = (build / "ttt.map").read_text(errors="replace")
    out = []
    for place, length, name in re.findall(r"^ \.\S+\s+0x([0-9a-f]{8})\s+0x([0-9a-f]+) (\S+\.o)$", text, re.M):
        if int(length, 16) and name.startswith(("psyq/", "rom/", "src/data/")):
            start = int(place, 16) - LOAD + HEADER
            if HEADER <= start < size:
                out.append((start, min(start + int(length, 16), size)))
    return out


def find_texts(target, game, covered, ranges):
    """Copies of what is not aligned in the same way in the arcade program: texts and small tables."""
    copies = []
    for start, end in ranges:
        i = start
        while i < end:
            source, n = -1, 0
            if not covered[i] and any(target[i:i + 8]):
                for longer in range(8, end - i + 1):
                    if covered[i + longer - 1]:
                        break
                    found = game.find(target[i:i + longer])
                    if found < 0:
                        break
                    source, n = found, longer
            if n:
                copies.append((i, source, n))
                covered[i:i + n] = b"\1" * n
            i += max(n, 1)
    return copies


def fill_gaps(target, game, copies):
    """Copies, to make after the others, of the words that differ inside a copy and are elsewhere in the arcade program."""
    draft = bytearray(target)
    for to, source, length in copies:
        draft[to:to + length] = game[source:source + length]
    more, i = [], 0
    while i < len(target):
        end = i
        while end < len(target) and draft[end:end + 4] != target[end:end + 4]:
            end += 4
        while end - i >= 8:
            size = next((n for n in range(end - i, 4, -4) if game.find(target[i:i + n]) >= 0), 0)
            if size:
                more.append((i, game.find(target[i:i + size]), size))
            i += size or 4
        i = end + 4
    return more


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("build", type=Path)
    ap.add_argument("game", type=Path)
    ap.add_argument("--output", type=Path, default=ROOT / "installer/data/program.patch")
    a = ap.parse_args()
    game, executable = a.game.read_bytes(), short_executable(a.build)
    target = executable + (a.build / "ttt-ovl.bin").read_bytes()
    assert len(target) % 4 == 0
    copies = find_copies(target, game)
    covered = bytearray(len(target))
    for to, _, length in copies:
        covered[to:to + length] = b"\1" * length
    ranges = arcade_ranges(a.build, len(executable))
    copies += find_texts(target, game, covered, ranges)
    copies += fill_gaps(target, game, copies)

    draft = bytearray(target)
    for to, source, length in copies:
        draft[to:to + length] = game[source:source + length]
    fixes, values, changed = [], [], []
    for i in range(0, len(target), 4):
        now, wanted = struct.unpack_from("<I", draft, i)[0], struct.unpack_from("<I", target, i)[0]
        if now != wanted:
            kind = next((k for k in (1, 2) if not (now ^ wanted) & ~int(program.MASKS[k])), 0)
            fixes.append((i, kind))
            values.append(wanted & int(program.MASKS[kind]))
            if kind == 0 and shape(wanted)[1] != 0:
                changed.append(i)
    code = bytes(b for b, c in zip(target, covered) if not c)
    blocks = {"copies": b"".join(struct.pack("<3I", *c) for c in copies),
              "fixes": b"".join(struct.pack("<2I", *f) for f in fixes),
              "values": b"".join(struct.pack("<I", v) for v in values), "code": code}
    head = {"source": hashlib.sha1(game).hexdigest(), "result": hashlib.sha1(target).hexdigest(), "size": len(target),
            "executable": len(executable), "overlays": overlays(a.build),
            "blocks": {name: len(block) for name, block in blocks.items()}}
    assert program.apply(game, head, blocks) == target
    text = json.dumps(head, separators=(",", ":")).encode()
    packed = lzma.compress(struct.pack("<I", len(text)) + text + b"".join(blocks.values()), preset=9)
    a.output.write_bytes(program.MAGIC + packed)

    print(f"{a.output.name}: {len(packed) + 8} bytes for {len(target)}; {len(target) - len(code)} copied from the ROM in "
          f"{len(copies)} pieces, {len(fixes)} words corrected, {len(code)} bytes of compiled code")
    clear = [(hex(i - HEADER + LOAD), target[i:i + 4].hex()) for start, end in ranges
             for i in range(start & ~3, end, 4) if i >= start and not covered[i] and any(target[i:i + 4])]
    print(f"in clear inside the arcade's data and the library: {4 * len(clear)} bytes {clear[:20]}")
    print(f"words changed inside copies: {len(changed)} {[hex(i - HEADER + LOAD) for i in changed[:20]]}")


if __name__ == "__main__":
    main()
