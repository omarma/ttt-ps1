"""Machine code written back as assembler source: every word as a number, except the ones that hold an address, which
name what they point to so that the linker computes them again."""

HEADER = "\t.set noreorder\n\t.set noat\n\t.set nomacro\n"
# Opcodes whose 16-bit immediate may be the low half of an address
_LOADS_AND_STORES = {
    0x20: "lb", 0x21: "lh", 0x22: "lwl", 0x23: "lw", 0x24: "lbu", 0x25: "lhu", 0x26: "lwr",
    0x28: "sb", 0x29: "sh", 0x2A: "swl", 0x2B: "sw", 0x2E: "swr", 0x32: "lwc2", 0x3A: "swc2"}
_ADDIU, _LUI, _J, _JAL = 0x09, 0x0F, 0x02, 0x03


def raw(word):
    return f"\t.word 0x{word:08X}\n"


def relocated(word, target):
    """The instruction `word`, whose address field stands for `target` (a symbol, with or without an offset)."""
    opcode, base, register = word >> 26, word >> 21 & 31, word >> 16 & 31
    if opcode in (_J, _JAL):
        return f"\t{'j' if opcode == _J else 'jal'} {target}\n"
    if opcode == _LUI:
        return f"\tlui ${register}, %hi({target})\n"
    if opcode == _ADDIU:
        return f"\taddiu ${register}, ${base}, %lo({target})\n"
    return f"\t{_LOADS_AND_STORES[opcode]} ${register}, %lo({target})(${base})\n"


def is_jump(word):
    return word >> 26 in (_J, _JAL)


def branch_target(word, address):
    """Address that a conditional branch at `address` goes to; None for any other instruction."""
    opcode = word >> 26
    if opcode in (4, 5, 6, 7) or opcode == 1 and word >> 16 & 31 in (0, 1, 16, 17):
        return address + 4 + ((word & 0xFFFF ^ 0x8000) - 0x8000) * 4
    return None
