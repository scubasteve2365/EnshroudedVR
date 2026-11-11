"""Alternate eye, step 1: one launch with [Picture] AlternateEyes and EyeWarp set, momotori's self-check on (on frames that
draw both eyes, an eye made from the other compared with the drawn one), its pictures captured.

    py -3.12 -W ignore alt_measure.py <evidence folder> <AlternateEyes 0|1> <EyeWarp 0|1|2|3> [check every n]

Standing 25 s, then the camera turned left and right for 15 s, then standing. Keeps openxr.jsonl's eye_warp lines,
the check pictures (native-xr/check-*), game_speed.log and loader.log. The ini is put back at the end.
"""
import glob
import os
import re
import shutil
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
    out, alt, warp = sys.argv[1], sys.argv[2], sys.argv[3]
    every = sys.argv[4] if len(sys.argv) > 4 else "30"
    os.makedirs(out, exist_ok=True)
    original = open(INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", f"AlternateEyes={alt}", original)
    text = re.sub(r"(?m)^EyeWarp=\d", f"EyeWarp={warp}", text)
    text = text.rstrip("\n") + f"\n\n[Environment]\nEVR_EYE_WARP_CHECK={every}\nEVR_EYE_WARP_CHECK_CAPTURE=6\n"
    open(INI, "w", encoding="utf-8").write(text)
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-120:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(25)
        lab("pad", "rs:-0.5,0:3000 wait:300 rs:0.5,0:6000 wait:300 rs:-0.5,0:3000 wait:300")
        time.sleep(10)
        folder = max(glob.glob(os.path.join(LOGS, "2026*")))
        print("log folder", folder, flush=True)
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        lines = [l for l in open(xr, encoding="utf-8", errors="replace") if '"eye_warp' in l or '"alternate' in l]
        open(os.path.join(out, "eye_warp_lines.jsonl"), "w", encoding="utf-8").writelines(lines)
        print(len(lines), "eye_warp lines", flush=True)
        for p in glob.glob(os.path.join(folder, "native-xr", "check-*")):
            shutil.copy2(p, out)
        for name in ("game_speed.log",):
            p = os.path.join(LOGS, name)
            if os.path.exists(p):
                shutil.copy2(p, out)
        if os.path.exists(os.path.join(folder, "loader.log")):
            shutil.copy2(os.path.join(folder, "loader.log"), out)
    finally:
        print(lab("stop"), flush=True)
        open(INI, "w", encoding="utf-8").write(original)
        print("ini put back", flush=True)


if __name__ == "__main__":
    main()
