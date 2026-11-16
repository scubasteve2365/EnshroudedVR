r"""Shimmer on vegetation (Steve's list item 4): the game or the mod? Flat (no headset), Steve's game settings and save at his
Flame Altar, the same view, alternating: the mod loaded with VR=0, and the mod off ([Fork] ModOff=1, the loader does nothing).
Each start: 90 frames of the game window grabbed as fast as possible; in the upper part of the picture (trees against the
sky) flicker = mean |b - (a + c) / 2| of three frames in a row (a pixel that jumps and comes back: shimmer), step = mean
|b - a| (anything that moves, wind sway too). Printed per start; the ratio flicker / step tells shimmer from sway.

    py -3.12 -W ignore shimmer_ab.py <out folder> [rounds]
"""
import json
import os
import shutil
import subprocess
import sys
import time

import mss
import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repro
import steve_spot as s

LAB = r"C:\VRLab\tools\lab.py"
REPO = r"C:\VRLab\games\EnshroudedVR"
BASE = r"C:\VRLab\evidence\EnshroudedVR\2026-11-15\steve_spot\base.ini"


def lab(*a):
    return subprocess.run(["py", "-3.12", LAB, "EnshroudedVR", *a], capture_output=True, text=True)


def stage(off):
    text = open(BASE, encoding="utf-8").read().replace("\nVR=1 ", "\nVR=0 ")
    if off:
        text += "\n[Fork]\nModOff=1\n" if "\n[Fork]" not in text else ""
        if "ModOff=1" not in text:
            text = text.replace("\n[Fork]\n", "\n[Fork]\nModOff=1\n", 1)
    open(os.path.join(REPO, "stage", "EnshroudedVR", "EnshroudedVR.ini"), "w", encoding="utf-8").write(text)
    r = lab("deploy")
    if r.stdout.count(" OK") < 70:
        sys.exit("deploy failed:\n" + r.stdout[-800:])


def settings():   # Steve's game settings, as repro.start does, without its VR start
    if not os.path.exists(repro.BACKUP):
        shutil.copy2(repro.a.SETTINGS, repro.BACKUP)
    text = repro.a.apply(open(repro.BACKUP, encoding="utf-8").read(), list(dict(repro.steve_pairs()).items()))
    open(repro.a.SETTINGS, "w", encoding="utf-8").write(text)


def to_world():
    r = lab("launch")
    print(r.stdout.strip()[-200:], flush=True)
    time.sleep(75)
    lab("pad", "a:100 wait:3000 a:100 wait:3000 a:100 wait:2500 left:100 wait:600 left:100 wait:600 a:100 wait:500")
    time.sleep(45)
    lab("pad", "b:100 wait:1500")


def grab(n=90):
    frames, times = [], []
    with mss.mss() as m:
        mon = m.monitors[1]
        for _ in range(n):
            g = m.grab(mon)
            times.append(time.perf_counter())
            frames.append(np.asarray(g, dtype=np.uint8)[:, :, :3])
    return frames, times


def score(frames):
    h = frames[0].shape[0]
    f = [x[: int(h * 0.45)].astype(np.float32).mean(axis=2) for x in frames]
    # keep only frames that changed (a grab faster than the game repeats the last frame)
    uniq = [f[0]]
    for x in f[1:]:
        if np.abs(x - uniq[-1]).mean() > 0.05:
            uniq.append(x)
    fl = [float(np.abs(uniq[k] - (uniq[k - 1] + uniq[k + 1]) / 2).mean()) for k in range(1, len(uniq) - 1)]
    st = [float(np.abs(uniq[k] - uniq[k - 1]).mean()) for k in range(1, len(uniq))]
    return len(uniq), float(np.median(fl)) if fl else None, float(np.median(st)) if st else None


def main():
    out = sys.argv[1]
    rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 2
    os.makedirs(out, exist_ok=True)
    rows = []
    try:
        for r in range(rounds):
            for off in (False, True):
                tag = "%d_%s" % (r, "modoff" if off else "modon")
                s.put_save_back()
                stage(off)
                settings()
                to_world()
                lab("shot", tag)
                frames, times = grab()
                n, fl, st = score(frames)
                fps = (len(times) - 1) / (times[-1] - times[0])
                Image.fromarray(frames[0][:, :, ::-1]).save(os.path.join(out, tag + "_first.png"))
                Image.fromarray(frames[1][:, :, ::-1]).save(os.path.join(out, tag + "_second.png"))
                row = {"tag": tag, "time": time.strftime("%H:%M:%S"), "grab_fps": round(fps, 1), "distinct": n, "flicker": fl, "step": st,
                       "ratio": (fl / st) if fl and st else None}
                rows.append(row)
                print(json.dumps(row), flush=True)
                lab("stop")
                time.sleep(5)
    finally:
        repro.stop()   # stops the game, puts his settings file back
        s.put_save_back()
        json.dump(rows, open(os.path.join(out, "shimmer_ab.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
