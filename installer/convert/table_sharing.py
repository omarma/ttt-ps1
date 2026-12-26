"""Shares the repeated parts of the guests' lists of cancels.

On the Tekken 3 disc a move calls groups of cancels shared by the fighters; guest_convert.py copies them into every move.
Equivalent groups, chosen by data/shared_cancels.txt, are made again here: an entry 0x800D of a list calls a group ended by
0x800E, as the lists of the arcade game call cancels_shared. The order of the cancels does not change. The last byte of a
call is the number of cancels of the group, read by the computer player; moves_set.c writes it, once the unused cancels are
removed."""
import struct

import numpy as np

from .paths import DATA

CALL, CALL_END = 0x800D, struct.pack("<H12x", 0x800E)
MARK = 0xFF                         # key_test of a call whose group number is not an address yet
# In the sequence searched, an entry is a number from 0. Never part of a group: ends of lists (small negative numbers, all
# different), calls written here (from CALLS down), calls of the arcade game (from FIXED up): a group cannot call another.
CALLS, FIXED = -(1 << 40), -(1 << 50)


def _copies(sequence, start, length, count):
    """Every copy of the part at `start` that does not overlap the previous one: [(start, end)]."""
    same = np.ones(len(sequence) - length + 1, bool)
    for k in range(length):
        same &= sequence[k:len(same) + k] == sequence[start + k]
    out, end = [], -1
    for place in np.flatnonzero(same).tolist():
        if place >= end:
            end = place + length
            out.append((place, end))
    assert len(out) == count and out[0][0] == start and (sequence[start:start + length] >= 0).all()
    return out


def _lengthen(sequence, copies):
    """Lengthens the copies while all are followed, or preceded, by the same entry."""
    for after in (True, False):
        while copies:
            edges = [end if after else start - 1 for start, end in copies]
            if min(edges) < 0 or max(edges) >= len(sequence):
                break
            entry = sequence[edges[0]]
            if entry < 0 or any(sequence[k] != entry for k in edges):
                break
            longer = [(start, end + 1) if after else (start - 1, end) for start, end in copies]
            if any(one[1] > two[0] for one, two in zip(longer, longer[1:])):
                break
            copies = longer
    return copies


def share(lists):
    """lists: tuples of 14-byte entries ended by an entry 0x8000 -> (the same lists with calls, groups)."""
    numbers, sequence = {}, []
    for entries in lists:
        # the entry before the end stays in the list: the computer player reads it there (ai_collect_candidates_maybe)
        for entry in entries[:-2]:
            number = numbers.setdefault(entry, len(numbers))
            sequence.append(number + (FIXED if struct.unpack_from("<H", entry)[0] == CALL else 0))
        sequence.append(-1 - len(sequence))
    entry_of, groups = list(numbers), []
    sequence = np.array(sequence, np.int64)
    for line in (DATA / "shared_cancels.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith("#"):
            continue
        copies = _lengthen(sequence, _copies(sequence, *map(int, line.split())))
        start, end = copies[0]
        part = sequence[start:end].copy()
        kept = np.ones(len(sequence), bool)
        for start, end in copies:
            assert (sequence[start:end] == part).all()
            sequence[start] = CALLS - len(groups)
            kept[start + 1:end] = False
        groups.append([entry_of[k] for k in part.tolist()])
        sequence = sequence[kept]

    shorter, entries = [], []
    for k in sequence.tolist():
        if k >= 0:
            entries.append(entry_of[k])
        elif k < FIXED // 2:
            entries.append(entry_of[k - FIXED])
        elif k <= CALLS:
            entries.append(struct.pack("<HBBHHHBBBB", CALL, MARK, 0, 0, CALLS - k, 0, 0, 0, 0, 0))
        else:
            shorter.append((*entries, *lists[len(shorter)][-2:]))
            entries = []
    assert len(shorter) == len(lists)
    for before, after in zip(lists, shorter):                   # with its groups back in place, each list is unchanged
        whole = []
        for entry in after:
            kind, mark, group = struct.unpack_from("<HB3xH", entry)
            whole += groups[group] if kind == CALL and mark == MARK else [entry]
        assert tuple(whole) == before
    return shorter, [(*group, CALL_END) for group in groups]
