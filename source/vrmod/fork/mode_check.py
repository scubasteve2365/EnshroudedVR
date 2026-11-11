"""Same-moment check of alternate eye modes 1, 2 and 3 (fork/fork_alt_eye.hpp): both eyes drawn every frame, every N frames
the right eye made by each mode from its own one-frame-old picture plus the left eye of this frame, compared with the real
right eye. Standing 15 s, turning the camera 6 s, walking 6 s, standing 10 s.

    py -3.12 -W ignore mode_check.py <evidence folder> <name> [ENV=value ...]

Writes <name>.jsonl (the fork_mode_check lines), the first checks' pictures, and prints medians per phase. Ini put back.
"""
import glob
import json
import os
import re
import shutil
import statistics
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
INI = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")
LOGS = os.path.join(GAME, r"EnshroudedVR\logs")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def main():
    out, name = sys.argv[1], sys.argv[2]
    env = ["EVR_EYE_WARP=2", "EVR_FORK_SAME_MOMENT=30", "EVR_FORK_SAME_MOMENT_CAPTURE=3"] + sys.argv[3:]
    os.makedirs(out, exist_ok=True)
    original = open(INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", original)
    text = text.rstrip("\n") + "\n\n[Environment]\n" + "\n".join(env) + "\n"
    open(INI, "w", encoding="utf-8").write(text)
    marks = {}
    try:
        for attempt in range(2):
            r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
            if r.returncode == 0:
                break
            lab("stop")
            time.sleep(8)
        else:
            sys.exit("to_game failed twice")
        lab("pad", "b:100 wait:1500")
        marks["stand"] = time.time()
        time.sleep(15)
        marks["turn"] = time.time()
        lab("pad", "rs:0.6,0:3000 wait:100 rs:-0.6,0:3000")
        marks["walk"] = time.time()
        lab("pad", "ls:0,1:3000 wait:100 ls:0,-1:3000")
        marks["stand2"] = time.time()
        time.sleep(10)
        marks["end"] = time.time()
        folder = max(glob.glob(os.path.join(LOGS, "2026*")))
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        rows = [json.loads(l) for l in open(xr, encoding="utf-8", errors="replace") if '"fork_mode_check' in l]
        with open(os.path.join(out, name + ".jsonl"), "w", encoding="utf-8") as f:
            for r_ in rows:
                f.write(json.dumps(r_) + "\n")
        for p in glob.glob(os.path.join(folder, "native-xr", "same-*.ppm")):
            shutil.copy2(p, out)
        print(f"{name}: {len(rows)} checks ({sum(1 for r_ in rows if r_.get('event') == 'fork_mode_check_failed')} failed)", flush=True)
        ok = [r_ for r_ in rows if r_.get("event") == "fork_mode_check"]
        if ok:
            # the log's us clock against the wall clock: the last check is close to the end
            for key in ("mean", "off24", "bright", "holes"):
                vals = {m: statistics.median(r_[f"mode{m}"][key] for r_ in ok) for m in (1, 2, 3, 4)}
                print(f"  {key:6s} median  mode1 {vals[1]:.4g}  mode2 {vals[2]:.4g}  mode3 {vals[3]:.4g}  mode4 {vals[4]:.4g}", flush=True)
            print("  own picture age (ticks) median", statistics.median(r_["own_age_ticks"] for r_ in ok), flush=True)
            worst = sorted(ok, key=lambda r_: -r_["mode2"]["bright"])[:3]
            for r_ in worst:
                print("  worst bright frame", r_["frame"], {m: round(r_[f"mode{m}"]["bright"], 2) for m in (1, 2, 3, 4)}, flush=True)
    finally:
        print(lab("stop"), flush=True)
        open(INI, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
