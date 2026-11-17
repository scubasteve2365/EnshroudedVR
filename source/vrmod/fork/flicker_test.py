"""Alternate eye flicker in real alternation (2026-11-12, Rift Apart guide step 0 for Enshrouded): fork_seq_capture.hpp copies
24 consecutive right-eye pictures (drawn or rebuilt) while the player stands still. Scores per sequence:
  step:  mean |frame k - frame k-1| over the crop (everything that changes between frames: animation and flicker)
  flip:  mean |frame k - (k-1 + k+1)/2| (alternation: a frame that differs from both neighbours the same way; smooth
         animation cancels), also on the brightest 2 % of pixels (lights, fire, shiny things), where flicker shows.
One launch per method (EyeWarp 2 or 3, [Environment] EVR_EYE_WARP); in each: native, then Alternate eye switched live.

    py -3.12 -W ignore flicker_test.py <evidence folder> <method 2|3>
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import time

import numpy as np
from PIL import Image

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
MOD = os.path.join(GAME, "EnshroudedVR")
INI = os.path.join(MOD, "EnshroudedVR.ini")
LOGS = os.path.join(MOD, "logs")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def keys(*names, gap=0.3):
    for n in names:
        lab("key", n)
        time.sleep(gap)


def newest_start():
    return sorted(d for d in glob.glob(os.path.join(LOGS, "20*")) if os.path.isdir(d))[-1]


def capture(tag, out, n=int(os.environ.get("FLICKER_N", "24")), eye=1):   # eye: 0 left, 1 right (fork_seq_capture.hpp)
    nx = os.path.join(newest_start(), "native-xr")
    for f in glob.glob(os.path.join(nx, "seq-*.ppm")):
        os.remove(f)
    with open(os.path.join(nx, "fork-seq.request"), "w") as fh:
        fh.write("%d %d" % (n, eye))
    for _ in range(80):
        time.sleep(0.5)
        files = sorted(glob.glob(os.path.join(nx, "seq-*.ppm")))
        if len(files) == n:
            time.sleep(1.0)
            break
    files = sorted(glob.glob(os.path.join(nx, "seq-*.ppm")))
    frames = [np.asarray(Image.open(f).convert("RGB"), dtype=np.float32) for f in files]
    kinds = ["R" if "rebuilt" in f else "D" for f in files]
    d = os.path.join(out, tag)
    os.makedirs(d, exist_ok=True)
    for f in files[:4]:
        Image.open(f).save(os.path.join(d, os.path.basename(f).replace(".ppm", ".png")))
    return frames, kinds


def score(frames, kinds=None):
    if len(frames) < 3:
        return None
    lum = [f.mean(axis=2) for f in frames]
    thr = np.percentile(np.stack(lum), 98)
    step, flip, flipb = [], [], []
    for k in range(1, len(frames) - 1):
        a, b, c = frames[k - 1], frames[k], frames[k + 1]
        step.append(float(np.abs(b - a).mean()))
        e = np.abs(b - (a + c) / 2).mean(axis=2)
        flip.append(float(e.mean()))
        bright = lum[k] >= thr
        flipb.append(float(e[bright].mean()) if bright.any() else 0.0)
    two_apart = [float(np.abs(frames[k] - frames[k - 2]).mean()) for k in range(2, len(frames))]
    print("   two frames apart: %.2f" % np.median(two_apart))
    if kinds and "R" in kinds and "D" in kinds:
        # frame-rate independent: how much the rebuilt frames stick out against the drawn ones in the same sequence
        # (about 1 without a rebuild artifact, even while turning; flip itself grows with the motion per frame)
        r = [flip[k - 1] for k in range(1, len(frames) - 1) if kinds[k] == "R"]
        d = [flip[k - 1] for k in range(1, len(frames) - 1) if kinds[k] == "D"]
        rb = [flipb[k - 1] for k in range(1, len(frames) - 1) if kinds[k] == "R"]
        db = [flipb[k - 1] for k in range(1, len(frames) - 1) if kinds[k] == "D"]
        print("   rebuilt / drawn flip: %.2f, on the brightest 2 %%: %.2f" % (np.median(r) / max(np.median(d), 1e-6), np.median(rb) / max(np.median(db), 1e-6)))
    return np.median(step), np.median(flip), np.median(flipb)


def main():
    out, method = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    original = open(INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", original)
    text = re.sub(r"(?m)^EyeWarp=\d", "EyeWarp=%s" % method, text)
    extra = sys.argv[3:]   # more [Environment] lines, e.g. EVR_EYE_WARP_SHARP=4
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=%s\n" % method + "".join(e + "\n" for e in extra)
    if extra:
        method = method + "_" + "_".join(e.replace("EVR_", "").replace("=", "").lower() for e in extra)
    open(INI, "w", encoding="utf-8").write(text)
    try:
        for attempt in range(2):
            if subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                break
            lab("stop")
            time.sleep(8)
        else:
            sys.exit("to_game failed twice")
        lab("pad", "b:100 wait:1500")
        time.sleep(25)
        results = {}
        fr, kinds = capture("native", out)
        results["native"] = (score(fr), "".join(kinds))
        keys("insert", "pagedown", *["down"] * 6, "right", "esc")   # Performance > Stereo: Alternate eye (live)
        time.sleep(10)
        fr, kinds = capture("alt_mode%s" % method, out)
        results["alt_mode%s" % method] = (score(fr), "".join(kinds))
        keys("insert", "left", "esc")   # back to Native (the menu kept its tab and row)
        time.sleep(2)
        for k, (s, kinds) in results.items():
            print(k, kinds, "step %.2f  flip %.2f  flip on brightest 2%% %.2f" % s if s else "no frames")
        for f in ["startup.log", "mod_menu.log"]:
            shutil.copy(os.path.join(LOGS, f), os.path.join(out, "method%s_%s" % (method, f)))
    finally:
        lab("stop")
        time.sleep(3)
        open(INI, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
