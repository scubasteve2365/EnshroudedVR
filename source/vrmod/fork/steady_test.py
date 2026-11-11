"""R2 live test: the mod menu as a quad (Panel) and drawn into the eye images (Steady), switched in the menu.

    py -3.12 -W ignore steady_test.py <evidence folder>

Into the world, Insert opens the menu, Page Down four times to Experimental, shot (Auto = Panel on SteamVR), Right sets
Steady, shot, then the bug report records the eye pairs with the menu open (the menu must be in the pairs only in Steady:
it is then part of each eye's image); Right twice more back to Auto, shot, Esc. mod_menu.log and the pairs are kept.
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


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def keys(*names):
    for n in names:
        lab("key", n)
        time.sleep(0.25)


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)


def tail(n=3):
    return "\n".join(open(LOG, encoding="utf-8", errors="replace").read().splitlines()[-n:])


def capture(out, name):
    """Bug report with the menu kept open: the game's start menu is not used, so the capture starts from the pad's L3
    hold in the start menu... not possible with the mod menu open. Instead: close the mod menu, start the report from
    the start menu, reopen the mod menu (Insert) within the 30 s it records."""
    before = set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_"))
    keys("esc")
    lab("pad", "start:100 wait:1500 ls_click:150 wait:800 b:100 wait:600")
    keys("insert")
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
            if base.startswith("pair-") and base.endswith(".jpg"):
                with z.open(m) as a, open(os.path.join(dst, base), "wb") as b:
                    shutil.copyfileobj(a, b)
    print(name, "pairs", len(os.listdir(dst)), flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-120:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(10)
        keys("insert", "pagedown", "pagedown", "pagedown", "pagedown")
        time.sleep(1)
        print("--- Experimental tab\n" + tail(4), flush=True)
        shot(out, "1_panel")
        capture(out, "pairs_panel")
        keys("right")
        time.sleep(1.5)
        print("--- Steady\n" + tail(4), flush=True)
        shot(out, "2_steady")
        capture(out, "pairs_steady")
        print("--- after the Steady capture\n" + tail(4), flush=True)
        keys("right", "right")
        time.sleep(1)
        shot(out, "3_auto_again")
        keys("esc")
        print("--- full log\n" + open(LOG, encoding="utf-8", errors="replace").read(), flush=True)
        shutil.copy2(LOG, os.path.join(out, "mod_menu.log"))
    finally:
        print(lab("stop"), flush=True)


if __name__ == "__main__":
    main()
