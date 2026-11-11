"""Alternate eye flicker, measured in real alternation (2026-11-11). Standing still in the start vault, one bug report;
its frames.csv says which eyes each frame drew. For eye 1 (right) the pair pictures split into frames where it was drawn
and frames where it was made (warped); with the camera still, any difference between the two groups is what the eye
shows changing from frame to frame: flicker. Native: the same split by frame parity gives the noise floor.

    py -3.12 -W ignore alt_flicker.py <evidence folder> <name> <AlternateEyes> <EyeWarp> [ENV=value ...]

Prints and writes <name>.txt: pairs per group, mean abs difference of the group means (all pixels, brightest 2 percent),
share of pixels off by more than 12. The ini is put back at the end.
"""
import csv
import glob
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile

import numpy as np
from PIL import Image

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
INI = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def collect(dst):
    """The newest log folder's check (drawn eye 1, both eyes drawn) and warp (made eye 1) pictures."""
    folder = max(glob.glob(os.path.join(GAME, "EnshroudedVR", "logs", "2026*")))
    os.makedirs(dst, exist_ok=True)
    n = 0
    for p in glob.glob(os.path.join(folder, "native-xr", "check-*-drawn.ppm")) + glob.glob(os.path.join(folder, "native-xr", "warp-*-eye-1.ppm")):
        shutil.copy2(p, dst)
        n += 1
    return n


def analyse(dst, alternate):
    def load(p):
        return np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    drawn = [load(p) for p in sorted(glob.glob(os.path.join(dst, "check-*-drawn.ppm")))]
    made = [load(p) for p in sorted(glob.glob(os.path.join(dst, "warp-*-eye-1.ppm")))]
    if len(drawn) < 2:
        return f"too few drawn pictures ({len(drawn)})"
    ref = np.mean(drawn, axis=0)
    bright = ref >= np.percentile(ref, 98)
    def score(images):
        d = [np.abs(im - ref) for im in images]
        return (np.mean([x.mean() for x in d]), np.mean([x[bright].mean() for x in d]), np.mean([100 * (x > 12).mean() for x in d]))
    noise = score(drawn)
    out = f"drawn {len(drawn)} (noise: mean {noise[0]:.2f}, bright {noise[1]:.2f}, off>12 {noise[2]:.2f} %)"
    if made:
        m = score(made)
        out += f"; made {len(made)}: mean {m[0]:.2f}, bright {m[1]:.2f}, off>12 {m[2]:.2f} %"
    return out


def main():
    out, name, alt, warp = sys.argv[1:5]
    env = sys.argv[5:]
    os.makedirs(out, exist_ok=True)
    original = open(INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", f"AlternateEyes={alt}", original)
    text = re.sub(r"(?m)^EyeWarp=\d", f"EyeWarp={warp}", text)
    env = ["EVR_EYE_WARP_CHECK=20", "EVR_EYE_WARP_CHECK_CAPTURE=6", "EVR_EYE_WARP_CAPTURE=12", "EVR_EYE_WARP_CAPTURE_FROM=8400"] + env
    if env:
        text = text.rstrip("\n") + "\n\n[Environment]\n" + "\n".join(env) + "\n"
    open(INI, "w", encoding="utf-8").write(text)
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        if r.returncode:   # to_game now and then misses the menu on RigB: one more try
            print("to_game failed once, again:", r.stdout.strip()[-150:], flush=True)
            lab("stop")
            time.sleep(8)
            r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        if r.returncode:
            sys.exit("to_game failed: " + r.stdout[-200:])
        lab("pad", "b:100 wait:1500")
        time.sleep(30)
        dst = os.path.join(out, name)
        ok = collect(dst) > 0
    finally:
        print(lab("stop"), flush=True)
        open(INI, "w", encoding="utf-8").write(original)
    result = analyse(dst, alt == "1") if ok else "no pictures"
    line = f"{name}: AlternateEyes={alt} EyeWarp={warp} {' '.join(env)} -> {result}"
    print(line, flush=True)
    with open(os.path.join(out, "flicker.txt"), "a", encoding="utf-8") as f:
        f.write(line + "\n")


if __name__ == "__main__":
    main()
