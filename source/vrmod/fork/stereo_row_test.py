"""Performance > Stereo row: launch 1 sets Alternate eye in the menu (keyboard), launch 2 must start in alternate eye
(AlternateEyes=1, EyeWarp=2: eye_warp_enabled with from_other_eye, game speed and frames logged), then the row is set back
to Native. Insert, Page Down to Performance, Down x5 to Stereo, Right / Left.

    py -3.12 -W ignore stereo_row_test.py <evidence folder>
"""
import glob
import os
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


def keys(*names):
    for n in names:
        lab("key", n)
        time.sleep(0.3)


def into_world():
    for attempt in range(2):
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        if r.returncode == 0:
            lab("pad", "b:100 wait:1500")
            return
        lab("stop")
        time.sleep(8)
    sys.exit("to_game failed twice")


def ini_lines():
    return [l.split(";")[0].strip() for l in open(INI, encoding="utf-8", errors="replace") if l.startswith(("AlternateEyes", "EyeWarp"))]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    print("ini before:", ini_lines(), flush=True)
    try:
        into_world()
        time.sleep(8)
        keys("insert", "pagedown", *["down"] * 5, "right", "esc")
        time.sleep(1)
        print("ini after the menu:", ini_lines(), flush=True)
        log = open(os.path.join(LOGS, "mod_menu.log"), encoding="utf-8", errors="replace").read()
        print("\n".join(l for l in log.splitlines() if "stereo" in l), flush=True)
        lab("stop")
        time.sleep(8)
        into_world()
        time.sleep(40)
        folder = max(glob.glob(os.path.join(LOGS, "2026*")))
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        enabled = [l.strip()[:220] for l in open(xr, encoding="utf-8", errors="replace") if '"eye_warp_enabled"' in l]
        print("second start:", enabled, flush=True)
        speed = [l.strip() for l in open(os.path.join(LOGS, "game_speed.log"), encoding="utf-8", errors="replace") if "game speed" in l][-4:]
        print("\n".join(speed), flush=True)
        for name in ("mod_menu.log", "game_speed.log"):
            shutil.copy2(os.path.join(LOGS, name), out)
        shutil.copy2(xr, os.path.join(out, "openxr_second_start.jsonl"))
        keys("insert", "left", "esc")   # the menu keeps its tab and row: back to Native
        time.sleep(1)
        print("ini at the end:", ini_lines(), flush=True)
    finally:
        print(lab("stop"), flush=True)


if __name__ == "__main__":
    main()
