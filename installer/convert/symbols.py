"""Addresses of the functions and tables of the arcade program, by name."""
import re
from functools import lru_cache

from .paths import DATA


@lru_cache(None)
def _all():
    text = (DATA / "symbols.txt").read_text(encoding="utf-8")
    return {name: int(value, 16) for name, value in re.findall(r"^(\w+) = 0x([0-9A-Fa-f]+);", text, re.M)}


def address(name):
    """Address of a symbol; `D_80012345` and `func_80012345` hold theirs in their name."""
    known = _all().get(name)
    if known is None:
        known = int(re.fullmatch(r"(?:D|func)_([0-9A-F]{8})", name)[1], 16)
    return known
