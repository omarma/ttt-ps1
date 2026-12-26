"""The library modules of the program: each ELF object of the PsyQ 4.4 libraries is written again as assembler
source, with the sections that config/ttt.ld links and without the functions that config/psyq_changes.tsv leaves out.

In the converted objects a library variable without a value (a "common" of the original format) is a weak symbol placed
at the end of the .bss of every module that declares it. Here it becomes an outside name again: config/ttt.ld reserves
its room once.
"""
import struct
from dataclasses import dataclass, field

import mips
from elf32 import Elf, R_MIPS_26, R_MIPS_32, R_MIPS_HI16, R_MIPS_LO16, STB_GLOBAL, STB_WEAK

FLAGS = {".text": '"ax",@progbits', ".rdata": '"a",@progbits', ".data": '"wa",@progbits', ".bss": '"wa",@nobits'}


@dataclass
class Changes:
    removed: list = field(default_factory=list)         # (start, end) of .text
    immediates: list = field(default_factory=list)      # (offset, old operand, new operand)
    names: list = field(default_factory=list)           # (offset, name)


def read_changes(path):
    """{module: Changes} from config/psyq_changes.tsv."""
    modules = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            fields = line.split("#")[0].split()
            if not fields:
                continue
            module, action, *values = fields
            changes = modules.setdefault(module, Changes())
            if action == "remove":
                changes.removed.append((int(values[0], 16), int(values[1], 16)))
            elif action == "immediate":
                old, new, *offsets = (int(v, 16) for v in values)
                changes.immediates += [(offset, old, new) for offset in offsets]
            elif action == "name":
                changes.names.append((int(values[0], 16), values[1]))
            else:
                raise SystemExit(f"{path}: unknown action {action}")
    return modules


def source(path, sections, changes):
    """Assembler source of the module at `path`, limited to `sections`."""
    elf = Elf(path)
    bss = elf.section(".bss")
    commons = [s for s in elf.symbols if s.binding == STB_WEAK and bss and s.section == bss.index]
    own_bss = min([s.value for s in commons] + [bss.size]) if bss else 0

    def is_removed(section, offset):
        return section == ".text" and any(a <= offset < b for a, b in changes.removed)

    def place(symbol, addend):
        """(section, offset) in this module, or the text of an outside name."""
        if symbol.section == 0 or symbol in commons:
            return f"{symbol.name} + {addend}" if addend else symbol.name
        name, offset = elf.sections[symbol.section].name, symbol.value + addend
        if name == ".bss" and offset >= own_bss:
            common = max((s for s in commons if s.value <= offset), key=lambda s: s.value)
            return f"{common.name} + {offset - common.value}"
        return name, offset

    labels = {}             # word (section, offset) -> its labels
    for offset, name in changes.names:
        labels[".text", offset] = [name]
    for s in elf.symbols:
        if s.binding == STB_GLOBAL and s.section and elf.sections[s.section].name in sections:
            where = elf.sections[s.section].name, s.value
            if not is_removed(*where):
                labels.setdefault(where, []).append(s.name)
    targets = {}            # word (section, offset) -> text of the address it holds
    for name in sections:
        for offset, target in _addresses(elf.section(name), place):
            if is_removed(name, offset):
                continue
            if not isinstance(target, str):
                assert target[0] in sections and not is_removed(*target), f"{path}: {name}+{offset:#x} needs {target}"
                word = target[0], target[1] & ~3
                label = f".L{word[0][1:]}_{word[1]:X}"
                if label not in labels.setdefault(word, []):
                    labels[word].append(label)
                target = f"{label} + {target[1] & 3}" if target[1] & 3 else label
            targets[name, offset] = target

    out = [mips.HEADER]
    for name in sections:
        section = elf.section(name)
        size = own_bss if name == ".bss" else section.size
        words = [0] * (size // 4) if name == ".bss" else list(struct.unpack(f"<{size // 4}I", section.data))
        for offset, old, new in changes.immediates if name == ".text" else ():
            assert words[offset // 4] & 0xFFFF == old, f"{path}: .text+{offset:#x} is not the expected instruction"
            words[offset // 4] += new - old
        out.append(f"\t.section {name},{FLAGS[name]}\n")
        for k, word in enumerate(words):
            offset = k * 4
            if is_removed(name, offset):
                continue
            for label in labels.pop((name, offset), ()):
                out.append(f"{label}:\n" if label.startswith(".L") else f"\t.globl {label}\n{label}:\n")
            target = targets.get((name, offset))
            if name == ".bss":
                out.append("\t.space 4\n")
            elif target is None:
                branch = mips.branch_target(word, offset) if name == ".text" else None
                if branch is not None and 0 <= branch < size:
                    low, high = min(offset, branch), max(offset, branch)
                    whole = not any(low < b and a <= high for a, b in changes.removed)
                    assert whole, f"{path}: the branch at {offset:#x} goes over something removed"
                out.append(mips.raw(word))
            else:
                out.append(mips.relocated(word, target) if name == ".text" else f"\t.word {target}\n")
    assert not labels, f"{path}: labels without a word {labels}"
    return "".join(out)


def _addresses(section, place):
    """(offset, target) of the words of a section that hold an address. The addend is in the word itself; for an address
    in two halves, the high half goes with the low halves of the same symbol that follow it."""
    def word(offset):
        return struct.unpack_from("<I", section.data, offset)[0]

    def low(offset):
        return (word(offset) & 0xFFFF ^ 0x8000) - 0x8000

    highs = {}
    for k, r in enumerate(section.relocations):
        if r.type == R_MIPS_32:
            addend = word(r.offset)
        elif r.type == R_MIPS_26:
            addend = (word(r.offset) & 0x3FFFFFF) << 2
        elif r.type == R_MIPS_HI16:
            pair = next(q for q in section.relocations[k + 1:] if q.type == R_MIPS_LO16 and q.symbol is r.symbol)
            highs[id(r.symbol)] = (word(r.offset) & 0xFFFF) << 16
            addend = highs[id(r.symbol)] + low(pair.offset)
        elif r.type == R_MIPS_LO16:
            addend = highs[id(r.symbol)] + low(r.offset)
        else:
            raise SystemExit(f"{section.name}+{r.offset:#x}: relocation type {r.type} not supported")
        yield r.offset, place(r.symbol, addend)
