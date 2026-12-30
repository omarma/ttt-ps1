"""The program of the disc: TTT-PS1.EXE and OVL.BIN, from installer/data/program.patch and the player's own ROM.

The patch holds the code compiled from src/ and says where everything else is in the arcade program (game.bin): its
data, and the functions of the console's library, which the arcade program holds too. Addresses inside those copies are
corrected, because things are not at the same place. tools/make_patch.py writes it.

program.patch: "TTTPATCH", then, compressed (xz): u32 length of a JSON text, that text, and the blocks it names one after
the other (their sizes are in "blocks"):
    copies   u32 { place in the file made, place in game.bin, length } of each copy, in bytes
    fixes    u32 { place in the file made, kind }: 4 bytes to correct after the copies
    values   for each fix its new address: kind 0, the 4 bytes; 1, the low 16 bits; 2, the low 26 bits of a jump
    code     everything that no copy covers, end to end
"""
import hashlib
import json
import lzma

import numpy as np

from .paths import DATA, work

MAGIC = b"TTTPATCH"
MASKS = np.array([0xFFFFFFFF, 0xFFFF, 0x3FFFFFF], np.uint32)


def read_patch(path=DATA / "program.patch"):
    data = path.read_bytes()
    assert data[:8] == MAGIC
    data = lzma.decompress(data[8:])
    size = int.from_bytes(data[:4], "little")
    head, blocks, place = json.loads(data[4:4 + size]), {}, 4 + size
    for name, length in head["blocks"].items():
        blocks[name] = data[place:place + length]
        place += length
    return head, blocks


def apply(game, head, blocks):
    """The bytes of the program: the executable then the overlays."""
    out, free = bytearray(head["size"]), np.ones(head["size"], bool)
    for to, source, length in np.frombuffer(blocks["copies"], "<u4").reshape(-1, 3).tolist():
        out[to:to + length] = game[source:source + length]
        free[to:to + length] = False
    out = np.frombuffer(out, np.uint8).copy()
    out[free] = np.frombuffer(blocks["code"], np.uint8)
    words = out.view("<u4")
    place, kind = np.frombuffer(blocks["fixes"], "<u4").reshape(-1, 2).T
    mask = MASKS[kind]
    words[place // 4] = words[place // 4] & ~mask | np.frombuffer(blocks["values"], "<u4") & mask
    return out.tobytes()


def main():
    game = work("game.bin").read_bytes()
    head, blocks = read_patch()
    assert hashlib.sha1(game).hexdigest() == head["source"], "game.bin is not the expected program"
    made = apply(game, head, blocks)
    assert hashlib.sha1(made).hexdigest() == head["result"], "the program was not rebuilt as expected"
    work("PROGRAM.EXE").write_bytes(made[:head["executable"]])
    work("OVL.BIN").write_bytes(made[head["executable"]:])
    work("overlays.json").write_text(json.dumps(head["overlays"]), encoding="utf-8")
    print(f"program: {head['executable'] // 1024} KB, {len(head['overlays'])} overlays and pieces")


if __name__ == "__main__":
    main()
