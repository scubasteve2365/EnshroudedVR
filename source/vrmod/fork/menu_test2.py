"""Second live test of the mod menu: World scale against the stereo script, Controller names, the two Load buttons,
HUD modes and Recenter. Uses the lab's virtual pad only.

    py -3.12 -W ignore menu_test2.py <evidence folder>

Steps: into the world (to_game.py), bug report pairs at World scale 100%, menu to 50%, bug report pairs again, back to
100%, Controller to PlayStation (Headset Window shot) and back, Load best VR performance then Load VR baseline (each A
twice, the second press confirms), HUD Follows head / Hidden / Fixed with a shot each, Recenter, then copy mod_menu.log,
the ini lines and local_settings.json. The game's local_settings.json is put back at the end.
"""
import os
import shutil
import subprocess
import sys
import time
import zipfile

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
LOG = os.path.join(GAME, r"EnshroudedVR\logs\mod_menu.log")
SETTINGS = os.path.join(os.path.expanduser("~"), r"Saved Games\keen games\Enshrouded\local_settings.json")
OPEN = "ls_click+rs_click:700 wait:400"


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


def step(name, steps, wait=1.0, lines=3):
    lab("pad", steps)
    time.sleep(wait)
    print(f"--- {name}\n" + "\n".join(log().splitlines()[-lines:]), flush=True)


def bug_report(out, name):
    before = set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_"))
    lab("pad", "b:100 wait:1000 start:100 wait:1500 ls_click:150 wait:800 b:100")
    end = time.time() + 90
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
            if base.startswith("pair-") and base.endswith(".jpg"):
                with z.open(m) as a, open(os.path.join(dst, base), "wb") as b:
                    shutil.copyfileobj(a, b)
    print(name, "pairs", len([n for n in os.listdir(dst) if n.startswith("pair-")]), "from", os.path.basename(zp), flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    shutil.copy2(SETTINGS, os.path.join(out, "local_settings_before.json"))
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-200:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(12)
        print("--- start\n" + log(), flush=True)
        bug_report(out, "scale100")
        time.sleep(3)
        # the cursor starts on General, row 0 (Recenter); row 1 is World scale, 0.05 a step
        step("World scale to 50%", OPEN + " down:100 wait:250" + " left:100 wait:200" * 10 + " b:100 wait:300", lines=4)
        time.sleep(3)
        bug_report(out, "scale50")
        time.sleep(3)
        step("World scale back to 100%, Controller to PlayStation", OPEN + " right:100 wait:200" * 10 +
             " down:100 wait:250 down:100 wait:250 right:100 wait:250 right:100 wait:600", lines=4)
        shot(out, "1_playstation_names")
        time.sleep(1)
        step("Controller back to Auto, close", "left:100 wait:250 left:100 wait:250 b:100 wait:300")
        time.sleep(3)
        bug_report(out, "scale100_again")
        time.sleep(3)
        step("open, tab to Performance", OPEN + " rb:100 wait:400")
        step("Load best VR performance (A, then A to confirm)", " ".join(["down:100 wait:250"] * 4) + " a:100 wait:500", lines=2)
        shot(out, "2_confirm_prompt")
        step("confirm", "a:100 wait:1500", lines=6)
        step("Load VR baseline (A, then A to confirm)", "up:100 wait:250 a:100 wait:500 a:100 wait:1500", lines=6)
        shutil.copy2(SETTINGS, os.path.join(out, "local_settings_after_baseline.json"))
        step("HUD tab, Follows head, close", "rb:100 wait:400 right:100 wait:300 b:100 wait:300")
        time.sleep(1)
        shot(out, "3_hud_follows_head")
        step("HUD Hidden, close", OPEN + " right:100 wait:300 b:100 wait:300")
        time.sleep(1)
        shot(out, "4_hud_hidden")
        step("HUD Fixed, close", OPEN + " right:100 wait:300 b:100 wait:300")
        time.sleep(1)
        shot(out, "5_hud_fixed")
        step("General tab, Recenter, close", OPEN + " lb:100 wait:400 lb:100 wait:400 a:100 wait:500 b:100 wait:300", lines=4)
        print("--- full log\n" + log(), flush=True)
        ini = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")
        keys = ("WorldScale", "PitchLock", "Controller", "HudMode", "AutoRecenter", "RenderScale", "MenuSound")
        print("--- ini\n" + "\n".join(l for l in open(ini, encoding="utf-8", errors="replace").read().splitlines() if l.startswith(keys)), flush=True)
        for name in ("mod_menu.log", "mod_menu.bmp", "game_speed.log"):
            p = os.path.join(GAME, "EnshroudedVR", "logs", name)
            if os.path.exists(p):
                shutil.copy2(p, os.path.join(out, name))
    finally:
        print(lab("stop"), flush=True)
        time.sleep(3)
        shutil.copy2(os.path.join(out, "local_settings_before.json"), SETTINGS)
        print("local_settings.json put back", flush=True)


if __name__ == "__main__":
    main()
