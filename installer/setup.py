#!/usr/bin/env python3
"""Tekken Tag Tournament for PS1: makes the disc image from the player's own arcade ROM and Tekken 3 disc.

    python installer/setup.py                                              a window, or questions here without Tk
    python installer/setup.py --arcade tektagt.zip --tekken3 "Tekken 3.cue" [--output FOLDER]

The disc image (TTT-PS1.bin and TTT-PS1.cue) goes in the folder `disc` beside the installer unless told otherwise."""
import argparse
import json
import os
import queue
import signal
import subprocess
import sys
import threading
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
import pipeline  # noqa: E402

TITLE = "Tekken Tag Tournament for PS1"
DEFAULT = HERE.parent / "disc"
ARCADE = "Tekken Tag Tournament, arcade ROM (MAME .zip)"
TEKKEN3 = "Tekken 3, PlayStation disc image (.cue, .bin or .iso)"


def outcome(cue, different):
    text = f"Your disc is ready:\n{cue}\n\nOpen the .cue in a PS1 emulator, or burn it on a CD-R for a console that can read one."
    if different:
        text += "\n\nThese files are not exactly those of the tested disc: " + ", ".join(different) + "."
    return text


# --- Without a window ---

def run_here(arcade, tekken3, output, keep_work):
    def report(text, done):
        print(f"[{100 * done:3.0f}%] {text}", flush=True)

    try:
        print("\n" + outcome(*pipeline.build(arcade, tekken3, output, report, keep_work)))
        return 0
    except pipeline.Stop as e:
        print(f"\n{e}", file=sys.stderr)
        return 1


def ask():
    """The questions of the window, in the terminal. A dropped file may come between quotes, or with escaped spaces."""
    def path(question):
        while True:
            answer = input(question).strip()
            if os.name != "nt":
                answer = answer.replace("\\ ", " ")
            answer = answer.strip("'\"")
            if answer:
                return Path(answer).expanduser()

    print(TITLE + "\nDrag each file onto this window (or type its path), then press Return.\n")
    while True:
        files = path(ARCADE + ":\n> "), path(TEKKEN3 + ":\n> ")
        try:
            pipeline.check(*files)
            return files
        except pipeline.Stop as e:
            print(f"\n{e}\n")


# --- The window ---

class Run:
    """The pipeline in its own process, and the events it prints."""

    def __init__(self, arcade, tekken3, output):
        output.mkdir(parents=True, exist_ok=True)
        self.log, self.events = output / f"{pipeline.NAME} log.txt", queue.Queue()
        how = {"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt" else {"start_new_session": True}
        python = Path(sys.executable)
        if python.name.lower() == "pythonw.exe":
            python = python.with_name("python.exe")
        self.process = subprocess.Popen([str(python), "-u", str(HERE / "pipeline.py"), str(arcade), str(tekken3), str(output)],
                                        stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                        encoding="utf-8", errors="replace",
                                        env=dict(os.environ, PYTHONDONTWRITEBYTECODE="1", PYTHONUTF8="1"), **how)
        threading.Thread(target=self._read, daemon=True).start()

    def _read(self):
        with open(self.log, "w", encoding="utf-8") as log:
            for line in self.process.stdout:
                log.write(line)
                log.flush()
                if line.startswith("{"):
                    self.events.put(json.loads(line))
        self.process.wait()
        self.events.put({"ended": True})

    def cancel(self):
        """Stops the pipeline and the processes it started."""
        if self.process.poll() is not None:
            return
        if os.name == "nt":
            subprocess.run(["taskkill", "/T", "/F", "/PID", str(self.process.pid)], capture_output=True,
                           creationflags=subprocess.CREATE_NO_WINDOW)
        else:
            os.killpg(self.process.pid, signal.SIGKILL)
        self.process.wait()


def reveal(path):
    if os.name == "nt":
        os.startfile(str(path))
    else:
        subprocess.Popen(["open" if sys.platform == "darwin" else "xdg-open", str(path)])


def window():
    import shutil
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    root = tk.Tk()
    root.title(TITLE)
    root.resizable(False, False)
    box = ttk.Frame(root, padding=20)
    box.grid()
    ttk.Label(box, text=TITLE, font=("TkDefaultFont", 16, "bold")).grid(columnspan=2, sticky="w")
    ttk.Label(box, text="Choose your two games. Your files stay on this computer and are not changed.").grid(
        columnspan=2, sticky="w", pady=(2, 12))
    chosen, buttons, state = {}, [], {"run": None, "cue": None}

    def row(key, label, start, browse):
        chosen[key] = tk.StringVar(value=start)
        ttk.Label(box, text=label).grid(columnspan=2, sticky="w")
        entry = ttk.Entry(box, textvariable=chosen[key], width=70)
        entry.grid(column=0, sticky="we", pady=(2, 10))
        button = ttk.Button(box, text="Browse...", command=lambda: chosen[key].set(browse() or chosen[key].get()))
        button.grid(row=entry.grid_info()["row"], column=1, padx=(8, 0), pady=(2, 10))
        buttons.extend((entry, button))

    row("arcade", ARCADE, "", lambda: filedialog.askopenfilename(filetypes=[("MAME archive", "*.zip"), ("All files", "*")]))
    row("tekken3", TEKKEN3, "", lambda: filedialog.askopenfilename(
        filetypes=[("Disc image", "*.cue *.bin *.iso *.img"), ("All files", "*")]))
    row("output", "Folder for the new disc image", str(DEFAULT), filedialog.askdirectory)
    bar = ttk.Progressbar(box, maximum=1.0)
    bar.grid(columnspan=2, sticky="we", pady=(6, 4))
    status = tk.StringVar(value="It takes a few minutes.")
    ttk.Label(box, textvariable=status, wraplength=640, justify="left").grid(columnspan=2, sticky="w")
    foot = ttk.Frame(box)
    foot.grid(columnspan=2, sticky="e", pady=(14, 0))
    main_button = ttk.Button(foot, text="Make the disc")
    main_button.grid()

    def lock(on):
        for w in buttons:
            w.state(["disabled" if on else "!disabled"])

    def start():
        if state["cue"]:
            reveal(state["cue"].parent)
            return
        files = [chosen[k].get().strip().strip('"') for k in ("arcade", "tekken3", "output")]
        if not all(files):
            messagebox.showinfo(TITLE, "Choose your two games first.")
            return
        try:
            state["run"] = Run(files[0], files[1], Path(files[2]).expanduser())
        except OSError as e:
            messagebox.showerror(TITLE, f"Cannot write in {files[2]}: {e.strerror}.")
            return
        lock(True)
        main_button.configure(text="Cancel", command=cancel)
        root.after(100, follow, state["run"])

    def stopped(text):
        state["run"] = None
        lock(False)
        bar.configure(value=0)
        status.set(text)
        main_button.configure(text="Make the disc", command=start)

    def cancel():
        run, work = state["run"], Path(chosen["output"].get()) / f"{pipeline.NAME} work"
        run.cancel()
        shutil.rmtree(work, ignore_errors=True)
        stopped("Cancelled.")

    def follow(run):
        while run is state["run"] and not run.events.empty():
            event = run.events.get()
            if "text" in event:
                status.set(event["text"])
                bar.configure(value=event["done"])
            elif "cue" in event:
                state["run"], state["cue"] = None, Path(event["cue"])
                status.set(outcome(event["cue"], event["different"]))
                main_button.configure(text="Open the folder", command=start)
            elif "stop" in event:
                stopped("")
                messagebox.showerror(TITLE, event["stop"])
            elif "ended" in event:
                stopped(f"The setup stopped without a message. Log: {run.log}")
        if run is state["run"]:
            root.after(100, follow, run)

    def close():
        if state["run"]:
            if not messagebox.askokcancel(TITLE, "Stop making the disc?"):
                return
            if state["run"]:
                cancel()
        root.destroy()

    main_button.configure(command=start)
    root.protocol("WM_DELETE_WINDOW", close)
    root.mainloop()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--arcade", metavar="FILE", help=ARCADE)
    ap.add_argument("--tekken3", metavar="FILE", help=TEKKEN3)
    ap.add_argument("--output", metavar="FOLDER", type=Path, default=DEFAULT, help="where to write the disc image")
    ap.add_argument("--text", action="store_true", help="ask in the terminal instead of opening a window")
    ap.add_argument("--keep-work", action="store_true", help="keep the files made on the way (they hold data of the games)")
    a = ap.parse_args()
    if a.arcade and a.tekken3:
        return run_here(a.arcade, a.tekken3, a.output, a.keep_work)
    if not a.text:
        try:
            import tkinter
            tkinter.Tk().destroy()
        except Exception:           # no Tk, or no screen
            pass
        else:
            window()
            return 0
    return run_here(*ask(), a.output, a.keep_work)


if __name__ == "__main__":
    sys.exit(main())
