"""R3 eye mismatch, live in one launch (the game starts every load in the vault, so the outdoor spot is reached once and
every setting is changed through the game's own Settings menu). Helpers, run one at a time while watching shots:

    py -3.12 -W ignore live_r3.py val <key>                 the value in local_settings.json
    py -3.12 -W ignore live_r3.py step <key> <left|right> [max]   press left or right until the file's value stops changing;
                                                            prints how many presses changed it
    py -3.12 -W ignore live_r3.py cap <out> <name>          from the open start menu: L3 (bug report), B, wait for the zip,
                                                            keep its pair pictures in <out>\\<name>
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile

LAB = r"C:\VRLab\tools\lab.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")


def pad(steps):
    subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", "pad", steps], capture_output=True)


def val(key):
    text = open(SETTINGS, encoding="utf-8", errors="replace").read()
    m = re.search(rf'"{key}"\s*:\s*"?([^",\n]*)"?', text)
    return m.group(1) if m else None


def step(key, direction, most=8):
    changes = 0
    before = val(key)
    for _ in range(most):
        pad(f"{direction}:100 wait:1800")
        now = val(key)
        if now == before:
            break
        changes += 1
        print(f"{key}: {before} -> {now}", flush=True)
        before = now
    print(f"{key}: {changes} changes, now {before}", flush=True)
    return changes


def cap(out, name):
    before = set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_"))
    pad("ls_click:150 wait:800 b:100")
    end = time.time() + 120
    zp = None
    while time.time() < end:
        new = sorted(set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_")) - before)
        if new:
            zp = os.path.join(GAME, new[-1])
            time.sleep(4)
            break
        time.sleep(2)
    if not zp:
        print(name, "no bug report zip", flush=True)
        return
    dst = os.path.join(out, name)
    os.makedirs(dst, exist_ok=True)
    with zipfile.ZipFile(zp) as z:
        for m in z.namelist():
            base = m.replace("\\", "/").split("/")[-1]
            if (base.startswith("pair-") and base.endswith(".jpg")) or base == "frames.csv":
                with z.open(m) as a, open(os.path.join(dst, base), "wb") as b:
                    shutil.copyfileobj(a, b)
    shutil.copy2(SETTINGS, os.path.join(dst, "local_settings.json"))
    print(name, "pairs", len([n for n in os.listdir(dst) if n.startswith("pair-")]), "from", os.path.basename(zp), flush=True)


if __name__ == "__main__":
    c = sys.argv[1]
    if c == "val":
        print(val(sys.argv[2]))
    elif c == "step":
        step(sys.argv[2], sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 8)
    elif c == "cap":
        cap(sys.argv[2], sys.argv[3])
