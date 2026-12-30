"""Overlays: code that is not always in memory, like that of the menus during the fights.

config/overlays.tsv gives the overlay of a function; "-" is for a function of the arcade that the PS1 version never
reaches, which is not linked. Everything else is resident. All the overlays are linked at the same address,
`ovl_slot_START`, and ovl_load (src/port/ovl.c) reads one when it is needed:
  - in the assembler source of the compiler, `Plan.arrange` moves the functions of the overlay X to the section .ovl.X
    and renames them NAME__ovl. Inside the overlay, calls go straight to that name;
  - everybody else calls NAME, a resident stub (`Plan.stubs`) that loads the overlay if it is not there, then jumps.
The files of src/port do the same by hand, with a section attribute and the __ovl names.

"@X" is the piece X of the code of the modes: code of the fights that only some modes need (ONE, TEAM), or the computer
(AI). It goes to the section .rules.X, linked at `rules_slot_START`, and its functions keep their names: match_load()
reads the pieces of the mode before the fight (src/port/rules.c). Only the head of a piece leads there from other code;
`Plan.check` refuses the rest.
"""
import os
import re

FUNCTION = re.compile(r"^\t\.align\t2\n(?:\t\.globl\t\w+\n)?\t\.ent\t(\w+)\n.*?^\t\.end\t\1\n", re.M | re.S)
KEPT_ROUTINE = re.compile(r'^\t\.text\n(?:\t\.[^\n]*\n)*\.include "[^"]*/(\w+)\.s"\n(?:\t\.set[^\n]*\n)*', re.M)
JUMP_TABLE = re.compile(r"^\t\.rdata\n(?:\t\.align\t2\n)+(\$L\d+):\n((?:\t\.word\t\$L\d+\n)+)", re.M)
CLONE = re.compile(r"\b([A-Za-z_]\w*)\.(constprop|part|isra|cold|localalias)(?:\.(\d+))?\b")
WORD = re.compile(r"(?<!\.table\.)\b[A-Za-z_]\w*")     # but not in the name of a section
NOT_LINKED = "-"
SECTOR = 2048
COMPUTER_ENTRIES = {"ai_init_players_relay_maybe", "ai_pad_update_relay_maybe"}     # called when port_rules.ai is set
# Data after the pieces of the modes, read one row at a time: name -> file of config/, one row of hexadecimal digits a line
ROWS = {"STYLES": "unknown_styles.txt"}


def clean(text):
    """The compiler's output without what the linker or the assembler cannot take: options that the command line gives
    already, sizes (`.size` breaks when a function changes section), and dots in the names of cloned functions."""
    text = re.sub(r"^\s*(?:\.module|\.size|\.set\s+nomi).*\n", "", text, flags=re.M)
    return CLONE.sub(lambda m: "__".join([m[1], m[2]]) + (f"_{m[3]}" if m[3] else ""), text)


def name_jump_tables(text):
    """One section per jump table, .rodata.table.FUNCTION.N, in the order in which the function uses them: the linker
    script places each of them."""
    def function(m):
        body, name = m[0], m[1]
        labels = sorted((t[1] for t in JUMP_TABLE.finditer(body)), key=lambda label: body.index(f"%hi({label})"))
        section = {label: f'\t.section\t.rodata.table.{name}.{k},"a",@progbits\n' for k, label in enumerate(labels)}
        body = JUMP_TABLE.sub(lambda t: f"{section[t[1]]}\t.align\t2\n{t[1]}:\n{t[2]}", body)
        return "".join(section.values()) + "\t.text\n" * bool(section) + body
    return FUNCTION.sub(function, text)


def without_copies(text):
    """The source of a unit of src/port without the static functions that nothing calls: with -fno-toplevel-reorder,
    GCC also writes those that it copied into every caller."""
    while True:
        for m in FUNCTION.finditer(text):
            rest = text[:m.start()] + text[m.end():]
            if f"\t.globl\t{m[1]}\n" not in m[0] and not re.search(rf"(?<![\w$.]){re.escape(m[1])}(?![\w$])", rest):
                text = rest
                break
        else:
            return text


class Plan:
    def __init__(self, path):
        with open(path, encoding="utf-8") as f:
            rows = [line.split() for line in f if line.strip() and not line.startswith("#")]
        self.piece = {name: place[1:] for name, place in rows if place.startswith("@")}
        self.overlay = {name: place for name, place in rows if name not in self.piece}
        self.overlays = sorted(set(self.overlay.values()) - {NOT_LINKED})
        self.pieces = sorted(set(self.piece.values()))
        self.rows = {}
        for name, file in ROWS.items():
            with open(os.path.join(os.path.dirname(path), file), encoding="utf-8") as f:
                self.rows[name] = b"".join(bytes.fromhex(line) for line in f if not line.startswith("#"))
        self.removed = set()        # functions of the sources that are not linked
        self.uses = {}              # function -> names that its code contains

    def arrange(self, text):
        """The assembler source of a unit, its functions in the sections of their overlays."""
        text = KEPT_ROUTINE.sub(self._kept_routine, text)
        return FUNCTION.sub(self._function, text)

    def _kept_routine(self, m):
        if self.overlay.get(m[1]) != NOT_LINKED:
            return m[0]
        self.removed.add(m[1])
        return ""

    def _function(self, m):
        body, name = m[0], m[1]
        overlay = self.overlay.get(name)
        self.uses[name] = set(WORD.findall(body)) - {name}
        if name in self.piece:
            section = f'\t.section\t.rules.{self.piece[name]},"ax",@progbits\n'
            return section + body.replace("\t.text\n", section) + "\t.text\n"
        if overlay is None:
            return body
        if overlay == NOT_LINKED:
            self.removed.add(name)
            section = ".not_linked"
            body = re.sub(rf"\b{name}\b", f"{name}__removed", body)
            body = body.replace("\t.section\t.rodata.table.", "\t.section\t.not_linked.table.")
        else:
            section = f".ovl.{overlay}"
            body = WORD.sub(lambda w: w[0] + "__ovl" if self.overlay.get(w[0]) == overlay else w[0], body)
        section = f'\t.section\t{section},"ax",@progbits\n'
        return section + body.replace("\t.text\n", section) + "\t.text\n"

    def check(self):
        """No code of an overlay may lead to a function of another one, even through resident functions: the second
        would replace the first, which is still running. No code calls into a piece of the modes that is not its own."""
        for name, used in self.uses.items():
            for other in sorted(used & self.piece.keys() - COMPUTER_ENTRIES):
                if self.overlay.get(name) != NOT_LINKED and self.piece.get(name) != self.piece[other]:
                    raise SystemExit(f"{name} calls {other}, which is in the piece {self.piece[other]} of the modes")
        for start, home in self.overlay.items():
            path = {start: None} if home != NOT_LINKED else {}
            pending = list(path)
            while pending:
                name = pending.pop()
                for used in sorted(self.uses.get(name, ())):
                    overlay = self.overlay.get(used)
                    if used in path or used not in self.uses or overlay == NOT_LINKED:
                        continue
                    path[used] = name
                    if overlay not in (None, home):
                        chain = [used]
                        while path[chain[-1]]:
                            chain.append(path[chain[-1]])
                        raise SystemExit(f"overlay {home} needs overlay {overlay}: {' < '.join(chain)}")
                    if overlay is None:
                        pending.append(used)

    def stubs(self, objects):
        """Assembler source of the resident stubs, and of the tables of src/port/ovl.c. objects: every linked Elf."""
        used = set().union(*(o.undefined() for o in objects))
        defined = {s.name for o in objects for s in o.symbols if s.section}
        called = [(overlay, name) for overlay in self.overlays for name, o in sorted(self.overlay.items())
                  if o == overlay and name in used and f"{name}__ovl" in defined]
        out = ["\t.set noreorder", "\t.text"]
        for index, (_, name) in enumerate(called):
            out += [f"\t.globl {name}", f"{name}:", "\tj ovl_enter", f"\taddiu $24, $0, {index}"]
        out += ["\t.data", "\t.globl ovl_n_ent", f"ovl_n_ent: .word {len(called)}", "\t.globl ovl_ent", "ovl_ent:"]
        out += [f"\t.word {self.overlays.index(overlay)}, {name}__ovl" for overlay, name in called]
        out += ["\t.globl ovl_n", f"ovl_n: .word {len(self.overlays)}", "\t.globl ovl_tab", "ovl_tab:"]
        for overlay in self.overlays:
            out += [f"\t.globl ovl_tab_{overlay}", f"ovl_tab_{overlay}: .word ovl_{overlay}_offset, ovl_{overlay}_size"]
        for piece in self.pieces:
            out += [f"\t.globl rules_{piece}", f"rules_{piece}: .word rules_{piece}_offset, rules_{piece}_size"]
        for name, data in self.rows.items():
            out += [f"\t.globl rules_{name}", f"rules_{name}: .word rules_{name}_offset, {len(data)}"]
        # the name that src/port/cdrom.c looks for in the disc's list; only its start counts. The space after it keeps the
        # addresses of the released program
        out += ["\t.globl ovl_file", 'ovl_file: .asciz "ttt-ovl.bin"', "\t.space 33"]
        return "\n".join(out) + "\n"
