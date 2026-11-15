r"""One start in Steve's own world at his spawn spot (his RigA save placed in RigB's lab account), measuring Native and
Alternate eye with flicker captures standing and walking. The lab copy of his save is put back before the start, so every
start begins at the same spot (the game saves the position on quit).

    py -3.12 -W ignore steve_spot.py <out folder> <tag> [timing seconds]

With timing seconds: no Native and no captures, Alternate eye standing for that long (for the walk cycle or the A/B masks).

Before: deploy the mod ini you want (EyeWarp 2 or 3). Game settings: Steve's (repro.py). Output: <out>\<tag>\captures.json,
shots, and the start's gpu_timing.log lines.
"""
import json
import os
import shutil
import subprocess
import sys
import threading
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro

SAVE = r"C:\VRLab\evidence\EnshroudedVR\steve_save\20261115_1724"
REMOTE = r"C:\Program Files (x86)\Steam\userdata\647088516\1203620\remote"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"


def put_save_back():
    for n in ("world0.ksd", "character0.ksd", "global.ksd"):
        shutil.copy2(os.path.join(SAVE, n), os.path.join(REMOTE, n))


def ratio(fr, kinds):
    fl = [(kinds[k], float(np.abs(fr[k] - (fr[k - 1] + fr[k + 1]) / 2).mean())) for k in range(1, len(fr) - 1)]
    r = [e for k, e in fl if k == "R"]
    d = [e for k, e in fl if k == "D"]
    step = float(np.median([np.abs(fr[k] - fr[k - 1]).mean() for k in range(1, len(fr))])) if len(fr) > 1 else None
    return (float(np.median(r) / max(np.median(d), 1e-6)) if r and d else None), step


def caps(out, label, seconds, walk):
    res = []
    t0 = time.time()
    i = 0
    while time.time() - t0 < seconds:
        th = None
        if walk:
            th = threading.Thread(target=f.lab, args=("pad", "ls:0,1:2500" if i % 2 == 0 else "ls:0,-1:2500"))
            th.start()
            time.sleep(0.5)
        t1 = time.strftime("%H:%M:%S")
        fr, k = f.capture("%s%02d_%s" % (label, i, t1.replace(":", "")), out, 8)
        t2 = time.strftime("%H:%M:%S")
        if th:
            th.join()
        r, step = ratio(fr, k) if len(fr) >= 3 else (None, None)
        res.append((label, t1, t2, "".join(k), r, step, float(np.mean([x.mean() for x in fr])) if fr else 0))
        print(res[-1], flush=True)
        i += 1
    return res


def main():
    out = os.path.join(sys.argv[1], sys.argv[2])
    os.makedirs(out, exist_ok=True)
    put_save_back()
    marks = {}
    res = []
    try:
        repro.start("")            # Steve's game settings, start, Alternate eye on
        if len(sys.argv) > 3:
            marks["alt"] = time.strftime("%H:%M:%S")
            subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, "spawn.png")], capture_output=True)
            time.sleep(int(sys.argv[3]))
            marks["end"] = time.strftime("%H:%M:%S")
            return
        pc.request("stereo=0")     # Native first
        time.sleep(15)
        subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, "spawn.png")], capture_output=True)
        marks["native"] = time.strftime("%H:%M:%S")
        time.sleep(45)
        res += caps(out, "native_stand", 20, False)
        pc.request("stereo=1")
        time.sleep(5)
        marks["alt"] = time.strftime("%H:%M:%S")
        time.sleep(40)
        res += caps(out, "alt_stand", 45, False)
        marks["alt_walk"] = time.strftime("%H:%M:%S")
        res += caps(out, "alt_walk", 45, True)
        marks["end"] = time.strftime("%H:%M:%S")
    finally:
        shutil.copy2(repro.GPU_LOG, os.path.join(out, "gpu_timing.log"))
        for n in ("mod_menu.log", "game_speed.log", "startup.log"):
            p = os.path.join(f.LOGS, n)
            if os.path.exists(p):
                shutil.copy2(p, os.path.join(out, n))
        repro.stop()
        put_save_back()
        json.dump({"marks": marks, "captures": res}, open(os.path.join(out, "captures.json"), "w"))
        print("marks", marks, flush=True)


if __name__ == "__main__":
    main()
