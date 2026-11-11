"""Panel mode: is anything of momotori's HUD drawn over the open mod menu? (2026-11-11 fix: his UI quads are left out
while the menu is open.) Lab ini UiAutoHide=0 for the run so the HUD is up.

    py -3.12 -W ignore overlap_test.py <evidence folder>
"""
import os
import shutil
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
INI = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")
LOG = os.path.join(GAME, r"EnshroudedVR\logs\mod_menu.log")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)


def set_autohide(v):
    text = open(INI, encoding="utf-8", errors="replace").read()
    text = text.replace(f"UiAutoHide={1 - v}", f"UiAutoHide={v}", 1)
    open(INI, "w", encoding="utf-8").write(text)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    set_autohide(0)
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-120:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(10)
        shot(out, "0_hud")
        lab("key", "insert")
        time.sleep(1.5)
        shot(out, "1_menu_panel")
        lab("key", "esc")
        time.sleep(1.5)
        shot(out, "2_closed")
        shutil.copy2(LOG, os.path.join(out, "mod_menu.log"))
        print(open(LOG, encoding="utf-8", errors="replace").read()[-1200:], flush=True)
    finally:
        print(lab("stop"), flush=True)
        set_autohide(1)


if __name__ == "__main__":
    main()
