"""PlayStation pad test with a virtual DS4 (ViGEm, VID 054C PID 05C4). RigB has no DualSense: the DualSense report layout
is not tested here.

    py -3.12 -W ignore ds4_test.py <evidence folder>

Steps: into the world (to_game.py, with the lab's Xbox pad), then a DS4 is plugged in and stays: walk with its left stick
(does the game read it?), hold L3+R3 0.7 s (the mod menu must open), walk while it is open (must not move), Circle
closes, Options opens the start menu, L2 there (momotori's view reset, read through evrForkPadState), Circle closes.
"""
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, r"C:\VRLab\tools")
import lab as labmod  # noqa: E402
import vgamepad as vg  # noqa: E402

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
LOGS = os.path.join(GAME, r"EnshroudedVR\logs")
MENU_LOG = os.path.join(LOGS, "mod_menu.log")
B = vg.DS4_BUTTONS


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)


def tail(n=4):
    try:
        return "\n".join(open(MENU_LOG, encoding="utf-8", errors="replace").read().splitlines()[-n:])
    except OSError:
        return ""


def front():
    try:
        labmod.bring_front(labmod.game_window(labmod.load("EnshroudedVR")))
    except BaseException as e:
        print("front:", e)


def hold(g, buttons, ms):
    for b in buttons:
        g.press_button(button=b)
    g.update()
    time.sleep(ms / 1000)
    for b in buttons:
        g.release_button(button=b)
    g.update()
    time.sleep(0.4)


def stick(g, x, y, ms):
    g.left_joystick_float(x_value_float=x, y_value_float=y)
    g.update()
    time.sleep(ms / 1000)
    g.left_joystick_float(x_value_float=0.0, y_value_float=0.0)
    g.update()
    time.sleep(0.4)


def step(name, n=3):
    time.sleep(0.8)
    print(f"--- {name}\n{tail(n)}", flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    early = "--early" in sys.argv
    if early:  # plugged in before the game starts: the game may only look for pads at its start
        g = vg.VDS4Gamepad()
        g.update()
        time.sleep(3)
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-120:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(10)
        if not early:
            g = vg.VDS4Gamepad()
            g.update()
        time.sleep(5)
        front()
        step("DS4 plugged in", 8)
        shot(out, "1_before_walk")
        stick(g, 0.0, 1.0, 2000)
        shot(out, "2_after_ds4_walk")
        step("walked with the DS4, menu closed")
        hold(g, [B.DS4_BUTTON_THUMB_LEFT, B.DS4_BUTTON_THUMB_RIGHT], 700)
        step("L3+R3 0.7 s")
        shot(out, "3_menu_open")
        stick(g, 0.0, 1.0, 2000)
        shot(out, "4_after_walk_menu_open")
        hold(g, [B.DS4_BUTTON_CIRCLE], 120)
        step("Circle closes", 2)
        hold(g, [B.DS4_BUTTON_OPTIONS], 120)
        time.sleep(1.5)
        shot(out, "5_start_menu")
        g.left_trigger_float(value_float=1.0)
        g.update()
        time.sleep(0.3)
        g.left_trigger_float(value_float=0.0)
        g.update()
        time.sleep(1.0)
        hold(g, [B.DS4_BUTTON_CIRCLE], 120)
        time.sleep(1.0)
        print("--- full mod_menu.log\n" + tail(200), flush=True)
        newest = sorted(n for n in os.listdir(LOGS) if n.startswith("2026"))[-1]
        probe = os.path.join(LOGS, newest, "world-1-vr", "view-resource-probe.jsonl")
        if os.path.exists(probe):
            lines = [l for l in open(probe, encoding="utf-8", errors="replace") if '"view_reset"' in l or '"pad_settings' in l]
            print("--- probe view_reset / pad_settings\n" + "".join(l[:300] for l in lines[-12:]), flush=True)
        shutil.copy2(MENU_LOG, os.path.join(out, "mod_menu.log"))
        del g
    finally:
        print(lab("stop"), flush=True)


if __name__ == "__main__":
    main()
