"""Runs the C helpers of installer/native, compiled once to WebAssembly (native.wasm).

The same file runs on Windows, Linux and macOS and gives the same bytes on each: no compiler is needed on the player's
computer, and WebAssembly arithmetic does not depend on the processor. Calls release Python's lock: threads are enough
to use several cores."""
import threading

import wasmtime

from .paths import INSTALLER

WASM = INSTALLER / "native" / "native.wasm"
_lock = threading.Lock()
_loaded = None


def _module():
    global _loaded
    with _lock:
        if _loaded is None:
            engine = wasmtime.Engine()
            _loaded = engine, wasmtime.Module(engine, WASM.read_bytes())
        return _loaded


def call(name, data, *numbers):
    """Calls helper `name` with a block of bytes and integers; returns the block of bytes it produces.

    Every call has its own memory, freed on return. A helper stops with a message through `fail`."""
    engine, module = _module()
    store = wasmtime.Store(engine)
    message = []

    def fail(where, length):
        message.append(bytes(memory.read(store, where, where + length)).decode())
        raise RuntimeError(f"{name}: {message[0]}")

    link = wasmtime.Linker(engine)
    try:
        link.define_func("env", "host_fail", wasmtime.FuncType([wasmtime.ValType.i32()] * 2, []), fail)
        exports = link.instantiate(store, module).exports(store)
        memory = exports["memory"]
        place = exports["block_new"](store, len(data)) & 0xFFFFFFFF
        memory.write(store, data, place)
        # a returned block: its length, then its bytes
        out = exports[name](store, place, len(data), *numbers) & 0xFFFFFFFF
        length = int.from_bytes(memory.read(store, out, out + 4), "little")
        return bytes(memory.read(store, out + 4, out + 4 + length))
    finally:
        # The store holds `fail`, which holds the store: without this, the memory of every call stays until the end.
        link.close()
        store.close()
