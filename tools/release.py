#!/usr/bin/env python3
"""Makes the release ZIPs, one for each system, with their own Python: the player installs nothing.

    python tools/release.py [Windows] [Linux] [macOS] [--output build/release]

A ZIP holds the installer, its start script (packaging/), the documents, and runtime/: Python with Tk (python-build-standalone, checked by
the SHA-256 in tools/runtime.json) and the packages of installer/requirements.txt. What the installer never runs is left out.

The Windows one also holds "TTT-PS1 Setup.exe", built from packaging/windows with MinGW-w64, GCC or Clang."""
import argparse
import hashlib
import json
import posixpath
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LOCK = json.loads((ROOT / "tools/runtime.json").read_text(encoding="utf-8"))
NAME, VERSION = "TTT-PS1", "1.0.0"
LAUNCHER = "TTT-PS1 Setup.exe"
START = {"Windows": ["Setup.cmd"], "Linux": ["Setup.sh"], "macOS": ["Setup.sh", "Setup.command"]}
DOCUMENTS = ["README.md", "SACRIFICES.md", "LICENSE", "THIRD_PARTY_NOTICES.md", "licenses"]
USELESS = {"test", "tests", "idlelib", "ensurepip", "turtledemo", "__pycache__", "include", "share", "pkgconfig", "Scripts",
           "libs", "pip"}
DATE = (2026, 12, 26, 0, 0, 0)          # one fixed date for every file


def fetch(entry, cache):
    path = cache / entry["url"].rsplit("/", 1)[1].replace("%2B", "+")
    if not path.is_file():
        print(f"downloading {path.name}", flush=True)
        path.parent.mkdir(parents=True, exist_ok=True)
        with urllib.request.urlopen(entry["url"], timeout=120) as response, open(path, "wb") as out:
            shutil.copyfileobj(response, out)
    if hashlib.sha256(path.read_bytes()).hexdigest() != entry["sha256"]:
        sys.exit(f"{path}: not the expected file; delete it and try again")
    return path


def useful(name):
    parts = name.split("/")
    return not (set(parts[:-1]) & USELESS or name.endswith((".pyc", "-config", ".tbd.in")) or "libpython3" in parts[-1] and
                parts[0] == "lib" and ".so" in parts[-1] or any(p.startswith("pip-") for p in parts) or
                parts[0] == "bin" and parts[-1] != "python3")


def python_files(archive):
    """{name: (content, executable)}; a link becomes a copy of what it names."""
    out = {}
    with tarfile.open(archive) as t:
        members = {m.name: m for m in t.getmembers()}
        for m in members.values():
            name, target = m.name.split("/", 1)[-1], m
            if m.isdir() or not useful(name):
                continue
            while target and not target.isfile():
                link = target.linkname if target.islnk() else posixpath.join(posixpath.dirname(target.name), target.linkname)
                target = members.get(posixpath.normpath(link))
            if target:
                out[name] = t.extractfile(target).read(), bool(target.mode & 0o111)
    return out


def package_files(entry, folder, wheels):
    shutil.rmtree(folder, ignore_errors=True)
    command = [sys.executable, "-m", "pip", "install", "--quiet", "--disable-pip-version-check", "--no-compile", "--no-deps",
               "--target", str(folder), "--python-version", "3.13", "--implementation", "cp", "--abi", "cp313", "--abi", "none",
               "--only-binary=:all:", "--require-hashes", "-r", str(ROOT / "installer/requirements.txt")]
    for platform in entry["wheels"]:
        command += ["--platform", platform]
    if wheels:
        command += ["--no-index", "--find-links", str(wheels)]
    subprocess.run(command, check=True)
    return {p.relative_to(folder).as_posix(): p.read_bytes() for p in sorted(folder.rglob("*")) if p.is_file()}


def launcher(cc, folder):
    """The program that opens the installer on Windows."""
    found = cc or shutil.which("x86_64-w64-mingw32-gcc") or shutil.which("x86_64-w64-mingw32-clang")
    if not found:
        sys.exit("x86_64-w64-mingw32-gcc is needed for the Windows release: give its path with --cc")
    source, windres = ROOT / "packaging/windows", re.sub(r"(gcc|clang)(\.exe)?$", r"windres\2", str(found))
    folder.mkdir(parents=True, exist_ok=True)
    resources, out = folder / "launcher.o", folder / LAUNCHER
    subprocess.run([windres, "launcher.rc", str(resources)], cwd=source, check=True)
    subprocess.run([str(found), "-Os", "-Wall", "-Wextra", "-Wno-unused-parameter", "-s", "-mwindows", "-static",
                    "-Wl,--no-insert-timestamp", "launcher.c", str(resources), "-o", str(out)], cwd=source, check=True)
    return out.read_bytes()


def make(system, output, cache, wheels, cc):
    files = {}                              # name -> (content, executable)
    for name in START[system]:
        files[name] = (ROOT / "packaging" / name).read_bytes(), name != "Setup.cmd"
    if system == "Windows":
        files[LAUNCHER] = launcher(cc, cache / "launcher"), True
    for source in [ROOT / name for name in [*DOCUMENTS, "installer"]]:
        if not source.exists():
            sys.exit(f"{source} is missing")
        for path in sorted(source.rglob("*")) if source.is_dir() else [source]:
            if path.is_file() and "__pycache__" not in path.parts:
                files[path.relative_to(ROOT).as_posix()] = path.read_bytes(), False
    for entry in LOCK[system]:
        for name, content in python_files(fetch(entry, cache)).items():
            files[f"{entry['into']}/{name}"] = content
        site = "Lib/site-packages" if system == "Windows" else "lib/python3.13/site-packages"
        for name, content in package_files(entry, cache / "packages", wheels).items():
            if not set(name.split("/")[:-1]) & {"tests", "test", "bin", "__pycache__"}:
                files[f"{entry['into']}/{site}/{name}"] = content, name.endswith((".so", ".dylib"))
    path = output / f"{NAME}-{VERSION}-{system}.zip"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, (content, executable) in sorted(files.items()):
            info = zipfile.ZipInfo(f"{NAME}-{VERSION}/{name}", DATE)
            info.create_system, info.compress_type = 3, zipfile.ZIP_DEFLATED        # 3: Unix permissions
            info.external_attr = (0o100755 if executable else 0o100644) << 16
            z.writestr(info, content)
    print(f"{path}: {len(files)} files, {path.stat().st_size / 1e6:.0f} MB")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("systems", nargs="*", choices=[*START, []], help="all three by default")
    ap.add_argument("--output", type=Path, default=ROOT / "build/release")
    ap.add_argument("--cache", type=Path, default=ROOT / "build/cache", help="where downloads are kept")
    ap.add_argument("--wheels", type=Path, help="folder with the wheels, instead of downloading them")
    ap.add_argument("--cc", type=Path, help="the MinGW-w64 compiler of the Windows program, if it is not in the PATH")
    a = ap.parse_args()
    a.output.mkdir(parents=True, exist_ok=True)
    for system in a.systems or START:
        make(system, a.output.resolve(), a.cache.resolve(), a.wheels, a.cc)


if __name__ == "__main__":
    main()
