"""Live test of the game speed log: normal play, the pause menu, and V-Sync toggled in the game's Display menu during VR.

    py -3.12 -W ignore speed_log_test.py <evidence folder>

Launches through to_game.py (lab.py, RigB claim), copies EnshroudedVR\\logs\\game_speed.log after each step, takes Headset
Window shots of the menus, and stops the game at the end. SteamVR must be running.
"""
import os
import shutil
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
LOG = r"D:\SteamLibrary\steamapps\common\Enshrouded\EnshroudedVR\logs\game_speed.log"
VRCMD = r"C:\Program Files (x86)\Steam\steamapps\common\SteamVR\bin\win64\vrcmd.exe"


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)


def keep(out, name):
    if os.path.exists(LOG):
        shutil.copy2(LOG, os.path.join(out, name + "_game_speed.log"))
        print(f"--- {name}")
        print(open(LOG, encoding="utf-8", errors="replace").read()[-1500:], flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
    print(r.stdout.strip()[-300:], r.stderr.strip()[-300:], flush=True)
    if r.returncode:
        sys.exit("to_game failed")
    subprocess.run([VRCMD, "--hidedashboard"], capture_output=True, timeout=30)
    time.sleep(5)
    lab("pad", "b:100 wait:1500")       # a reward pop-up, if any
    time.sleep(40)
    keep(out, "1_play")
    lab("pad", "start:150 wait:2000")   # pause
    shot(out, "2_pause")
    time.sleep(16)
    keep(out, "2_pause")
    lab("pad", "b:150 wait:2000")       # resume
    time.sleep(16)
    keep(out, "3_resumed")
    # Display tab of the game's settings, V-Sync is the fifth row (after Reset to Default, Window Mode, Resolution, 3D Render Scale).
    lab("pad", "start:150 wait:2000 down:100 wait:500 a:100 wait:2500 lb:100 wait:900 lb:100 wait:1500 "
               "down:100 wait:400 down:100 wait:400 down:100 wait:400 down:100 wait:600")
    shot(out, "4_vsync_row")
    lab("pad", "right:100 wait:1500")
    shot(out, "5_vsync_on")
    lab("pad", "b:100 wait:2500")
    shot(out, "6_after_close")
    lab("pad", "b:100 wait:1500 b:100 wait:1500")
    time.sleep(14)
    keep(out, "6_vsync_on")
    # And back off, so the next start finds it as before.
    lab("pad", "start:150 wait:2000 down:100 wait:500 a:100 wait:2500 lb:100 wait:900 lb:100 wait:1500 "
               "down:100 wait:400 down:100 wait:400 down:100 wait:400 down:100 wait:600 right:100 wait:1500")
    shot(out, "7_vsync_off")
    lab("pad", "b:100 wait:2500 b:100 wait:1500 b:100 wait:1500")
    time.sleep(14)
    keep(out, "7_vsync_off")
    print(lab("stop"), flush=True)


if __name__ == "__main__":
    main()
