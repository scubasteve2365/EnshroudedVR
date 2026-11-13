"""GPU use per process (nvidia-smi pmon, SM %) while the game runs, native then Alternate eye (2026-11-13). RigB showed the
GPU 96 % busy whatever the game's settings, and SteamVR's compositor at 26 % with no game.

    py -3.12 -W ignore gpu_split.py <RenderScale>
"""
import re
import subprocess
import sys
import time
from collections import defaultdict

import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc


def pmon(seconds):
    acc = defaultdict(list)
    end = time.time() + seconds
    while time.time() < end:
        r = subprocess.run(["nvidia-smi", "pmon", "-c", "1", "-s", "u"], capture_output=True, text=True)
        for line in r.stdout.splitlines():
            if line.startswith("#"):
                continue
            p = line.split()
            if len(p) >= 9 and p[3] not in "-":
                try:
                    acc[p[-1]].append(float(p[3]))
                except ValueError:
                    pass
        time.sleep(0.5)
    return {k: sum(v) / len(v) for k, v in acc.items()}


def main():
    scale = sys.argv[1]
    print("idle before:", pmon(4))
    ini = open(f.INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", ini)
    text = re.sub(r"(?m)^RenderScale=[\d.]+", "RenderScale=%s" % scale, text)
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=2\n"
    open(f.INI, "w", encoding="utf-8").write(text)
    try:
        if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode:
            sys.exit("to_game failed")
        f.lab("pad", "b:100 wait:1500")
        time.sleep(15)
        print("native:", pmon(12), "fps", pc.xr_fps_since(time.time() - 12))
        pc.request("stereo=1")
        time.sleep(8)
        print("alternate:", pmon(12), "fps", pc.xr_fps_since(time.time() - 12))
        pc.request("stereo=0")
        time.sleep(3)
    finally:
        f.lab("stop")
        time.sleep(3)
        open(f.INI, "w", encoding="utf-8").write(ini)


if __name__ == "__main__":
    main()
