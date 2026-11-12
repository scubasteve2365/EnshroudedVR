"""0.1.4 one-launch test (2026-11-12): the new menu rows and logs. Keyboard only.
General: VR status, Reset to defaults (after a world scale change), Close. HUD: Lock on the Health part refuses Size.
Developer ([Fork] Developer=1 in the lab ini): Snapshot, Snapshot series (jpg files in EnshroudedVR\\snaps).
Then waits past 5 minutes for status.log. Copies the logs, the snaps and the menu picture to the evidence folder.

    py -3.12 -W ignore rows014_test.py <evidence folder>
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
MOD = os.path.join(GAME, "EnshroudedVR")
INI = os.path.join(MOD, "EnshroudedVR.ini")
LOGS = os.path.join(MOD, "logs")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def keys(*names):
    for n in names:
        lab("key", n)
        time.sleep(0.35)


def menu_log():
    with open(os.path.join(LOGS, "mod_menu.log"), encoding="utf-8", errors="replace") as f:
        return f.read()


def ini_value(key):
    for line in open(INI, encoding="utf-8", errors="replace"):
        if line.split("=")[0].strip() == key:
            return line.split("=", 1)[1].split(";")[0].strip()
    return None


def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + (": " + detail if detail else ""))


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    shutil.rmtree(os.path.join(MOD, "snaps"), ignore_errors=True)
    t0 = time.time()
    for attempt in range(2):
        if subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
            break
        lab("stop")
        time.sleep(8)
    else:
        sys.exit("to_game failed twice")
    lab("pad", "b:100 wait:1500")
    time.sleep(5)
    before = len(menu_log())
    # General: open, show the VR row, change world scale, reset, close by the Close row
    keys("insert")
    time.sleep(1)
    shutil.copy(os.path.join(LOGS, "mod_menu.bmp"), os.path.join(out, "1_general.bmp"))
    keys("down", "down", "right", "right")
    time.sleep(1)
    scale = ini_value("WorldScale")
    keys("down", "down", "down", "down", "enter", "enter")
    time.sleep(1.5)
    log = menu_log()[before:]
    check("world scale changed before reset", scale is not None and abs(float(scale) - 1.1) < 1e-6, str(scale))
    check("reset to defaults", "reset to defaults:" in log and abs(float(ini_value("WorldScale")) - 1.0) < 1e-6, str(ini_value("WorldScale")))
    keys("down", "enter")
    time.sleep(1)
    log = menu_log()[before:]
    check("close row", "menu closed by its Close row" in log)
    # HUD: Adjust > Health, Lock On, Size refused, Lock Off
    keys("insert", "pagedown", "pagedown", "down", "right", "down", "right")
    time.sleep(1)
    lock_on = ini_value("HudVitalsLock")
    keys("down", "right")
    time.sleep(1)
    log = menu_log()[before:]
    check("lock saved", lock_on == "1", str(lock_on))
    check("size refused while locked", "refused hud_size" in log)
    shutil.copy(os.path.join(LOGS, "mod_menu.bmp"), os.path.join(out, "2_hud_locked.bmp"))
    keys("up", "right")
    time.sleep(1)
    check("lock off again", ini_value("HudVitalsLock") == "0", str(ini_value("HudVitalsLock")))
    # Developer: Snapshot, then Snapshot series
    keys("pagedown", "pagedown", "pagedown")
    time.sleep(1)
    shutil.copy(os.path.join(LOGS, "mod_menu.bmp"), os.path.join(out, "3_developer.bmp"))
    keys("enter")
    time.sleep(8)
    log = menu_log()[before:]
    check("snapshot", "snapshot saved in EnshroudedVR" in log)
    keys("insert", "down", "enter")
    time.sleep(16)
    log = menu_log()[before:]
    check("snapshot series", "snapshot series saved" in log)
    snaps = sorted(glob.glob(os.path.join(MOD, "snaps", "*.jpg")))
    check("snap files", len(snaps) == 6, str(len(snaps)))
    for s in snaps + glob.glob(os.path.join(MOD, "snaps", "index.txt")):
        shutil.copy(s, out)
    # status.log after 5 minutes
    while time.time() - t0 < 400:
        time.sleep(10)
    check("status.log", os.path.exists(os.path.join(LOGS, "status.log")) and os.path.getsize(os.path.join(LOGS, "status.log")) > 0)
    for f in ["loader.log", "startup.log", "status.log", "mod_menu.log", "previous_start.log"]:
        p = os.path.join(LOGS, f)
        if os.path.exists(p):
            shutil.copy(p, out)
    vl = os.path.join(MOD, "vrlab_logs", "index.txt")
    if os.path.exists(vl):
        shutil.copy(vl, os.path.join(out, "vrlab_logs_index.txt"))
    lab("stop")


if __name__ == "__main__":
    main()
