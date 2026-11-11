"""Live test of the mod menu (fork_menu_layer.hpp) with the lab's virtual pad and keyboard.

    py -3.12 -W ignore menu_test.py <evidence folder>

Steps: into the world (to_game.py), open with Insert, move and change World scale, try to walk while it is open (the
game must not move), close with Esc, open by holding both sticks, Recenter, close with B, then read mod_menu.log, the
saved ini values and the picture dump. SteamVR must be running; RigB claim through lab.py.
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
LOG = os.path.join(GAME, r"EnshroudedVR\logs\mod_menu.log")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)


def log():
    try:
        with open(LOG, encoding="utf-8", errors="replace") as f:
            return f.read()
    except OSError:
        return ""


def step(name, *cmds, wait=1.0):
    for c in cmds:
        lab(*c)
    time.sleep(wait)
    print(f"--- {name}\n" + "\n".join(log().splitlines()[-3:]), flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
    print(r.stdout.strip()[-200:], flush=True)
    if r.returncode:
        sys.exit("to_game failed")
    lab("pad", "b:100 wait:1500")
    time.sleep(12)
    print("--- start\n" + log(), flush=True)
    shot(out, "1_before")
    step("open with Insert", ("key", "insert"))
    step("down, right (World scale up one step)", ("key", "down"), ("key", "right"))
    shot(out, "2_menu_open")
    step("walk forward 2 s while open (game must not move)", ("pad", "ls:0,1:2000 wait:300"), wait=0.5)
    shot(out, "3_after_walk_attempt")
    step("Esc closes", ("key", "esc"))
    step("walk forward 2 s with the menu closed (game moves)", ("pad", "ls:0,1:2000 wait:300"), wait=0.5)
    shot(out, "4_after_walk_closed")
    step("hold both sticks 0.7 s opens", ("pad", "ls_click+rs_click:700 wait:300"))
    step("Recenter (row 0, A)", ("pad", "up:100 wait:300 a:100 wait:300"))
    step("tab right twice to HUD, back to General", ("pad", "rb:100 wait:300 rb:100 wait:300 lb:100 wait:300 lb:100 wait:300"))
    step("B closes", ("pad", "b:100 wait:300"))
    print("--- full log\n" + log(), flush=True)
    ini = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")
    print("--- ini [Fork]\n" + "\n".join(l for l in open(ini, encoding="utf-8", errors="replace").read().splitlines() if l.startswith(("WorldScale", "PitchLock", "MenuSound"))), flush=True)
    for name in ("mod_menu.log", "mod_menu.bmp", "game_speed.log"):
        p = os.path.join(GAME, "EnshroudedVR", "logs", name)
        if os.path.exists(p):
            shutil.copy2(p, os.path.join(out, name))
    print(lab("stop"), flush=True)


if __name__ == "__main__":
    main()
