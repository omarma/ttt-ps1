"""Makes the disc image from the player's two files, step by step.

build() runs in this process; `python pipeline.py ARCADE TEKKEN3 OUTPUT` prints one JSON object per line, for the window."""
import hashlib
import importlib
import json
import os
import shutil
import sys
import time
import traceback
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from convert import inputs  # noqa: E402
from convert.paths import DATA  # noqa: E402

NAME = "TTT-PS1"
# (module of convert/, what the player reads, its share of the time in seconds)
STEPS = [
    ("rom", "Reading the arcade ROM", 1),
    ("program", "Making the program", 1),
    ("guests", "Reading Dr. Bosconovitch and Gon", 8),
    ("moves_extract", "Moves", 1),
    ("anims_extract", "Animations", 1),
    ("moves_build", "Moves: sorting", 6),
    ("anims_build", "Animations: compressing", 26),
    ("camera", "Cameras of the throws", 2),
    ("models", "Fighters", 12),
    ("floors", "Floors", 2),
    ("stages", "Stages", 15),
    ("sounds", "Sounds and voices", 55),
    ("music", "Music", 13),
    ("movies", "Introduction movies", 30),
    ("disc", "Writing the disc image", 3),
]
SPACE = 1_600_000_000           # bytes needed in the output folder while it works


class Stop(Exception):
    """A problem the player can solve; the message is shown as it is."""


def expected():
    """{file: (SHA-1, bytes left out: first, count)} of what the steps make, for every accepted version of the two games."""
    lines = (DATA / "expected.txt").read_text(encoding="utf-8").splitlines()
    lines = [line.split() for line in lines if line and not line.startswith("#")]
    return {name: (digest, *(int(n, 0) for n in left_out or ("0", "0"))) for digest, name, *left_out in lines}


def sha1(path, first, count):
    """SHA-1 of a file without the `count` bytes from `first`."""
    h = hashlib.sha1()
    with open(path, "rb") as f:
        h.update(f.read(first))
        f.seek(count, 1)
        while block := f.read(1 << 20):
            h.update(block)
    return h.hexdigest()


def check(arcade, tekken3):
    """(arcade version, Tekken 3 version, its data track). Stops if a file cannot be used."""
    try:
        version = inputs.check_arcade(arcade).version
        track, tekken3_version = inputs.check_tekken3(tekken3)
    except inputs.WrongFile as e:
        raise Stop(str(e)) from None
    return version, tekken3_version, track


def build(arcade, tekken3, output, report, keep_work=False):
    """Writes TTT-PS1.bin and TTT-PS1.cue in `output`. report(text, share of the work done from 0 to 1)."""
    report("Checking your files", 0)
    version, tekken3_version, track = check(arcade, tekken3)
    report(f"Arcade: {version}. Tekken 3: {tekken3_version}.", 0)
    output = Path(output).resolve()
    work = output / (NAME + " work")
    try:
        output.mkdir(parents=True, exist_ok=True)
        shutil.rmtree(work, ignore_errors=True)
        work.mkdir()
        free = shutil.disk_usage(output).free
    except OSError as e:
        raise Stop(f"Cannot write in {output}: {e.strerror}.") from None
    if free < SPACE:
        work.rmdir()
        raise Stop(f"Not enough space in {output}: {SPACE / 1e9:.1f} GB are needed, {free / 1e9:.1f} GB are free.")
    os.environ["TTT_WORK"] = str(work)
    try:
        (work / "tektagt.txt").write_text(str(Path(arcade).resolve()), encoding="utf-8")
        (work / "tekken3.txt").write_text(str(Path(track).resolve()), encoding="utf-8")
        wanted, different = expected(), []
        total, done = sum(s for _, _, s in STEPS), 0
        for name, text, share in STEPS:
            report(text, done / total)
            start = time.time()
            importlib.import_module("convert." + name).main()
            print(f"  {time.time() - start:.1f} s", flush=True)
            # the stages step adds to the file of the floors
            for file in [f for f in wanted if (work / f).is_file() and (name, f) != ("floors", "ttt-floors.bin")]:
                digest, *left_out = wanted.pop(file)
                if sha1(work / file, *left_out) != digest:
                    different.append(file)
                    print(f"  {file} is not the expected one", flush=True)
            done += share
        os.replace(work / "disc.bin", output / f"{NAME}.bin")
        (output / f"{NAME}.cue").write_bytes(
            f'FILE "{NAME}.bin" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n'.encode())
        report("Done", 1)
        return output / f"{NAME}.cue", different
    finally:
        if not keep_work:
            shutil.rmtree(work, ignore_errors=True)


def main():
    def send(**event):
        print(json.dumps(event), flush=True)

    try:
        cue, different = build(*sys.argv[1:4], lambda text, done: send(text=text, done=done))
        send(cue=str(cue), different=different)
    except Stop as e:
        send(stop=str(e))
        return 1
    except Exception:
        traceback.print_exc()
        send(stop="Something went wrong. The details are in the log.")
        return 1
    return 0


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    sys.exit(main())
