"""World scale against the stereo script, with the view held still: one bug report capture, and during it the mod menu
(keyboard only, so the pad never touches the game) sets World scale 100% -> 50% -> 100%. Pairs before, during and
after are compared with stereo_check.py: at 50% every horizontal parallax should be about twice the 100% value
(momotori's eye offsets are multiplied by worldUnitsPerMeter = 1 / scale), vertical stays near 0.

    py -3.12 -W ignore world_scale_test.py <evidence folder>
"""
import os
import shutil
import subprocess
import sys
import time
import zipfile

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
LOG = os.path.join(GAME, r"EnshroudedVR\logs\mod_menu.log")
STEREO = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stereo_check.py")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def keys(*names):
    for n in names:
        lab("key", n)
        time.sleep(0.15)


def stamp(marks, what):
    marks.append((time.time(), what))
    print(time.strftime("%H:%M:%S"), what, flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    marks = []
    try:
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        print(r.stdout.strip()[-120:], flush=True)
        if r.returncode:
            sys.exit("to_game failed")
        lab("pad", "b:100 wait:1500")
        time.sleep(12)
        before = set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_"))
        lab("pad", "start:100 wait:1500 ls_click:150 wait:800 b:100")
        stamp(marks, "capture started")
        time.sleep(9)
        stamp(marks, "to 50%")
        keys("insert", "down", *["left"] * 10, "esc")
        stamp(marks, "at 50%")
        time.sleep(9)
        stamp(marks, "to 100%")
        keys("insert", *["right"] * 10, "esc")
        stamp(marks, "at 100%")
        end = time.time() + 90
        zp = None
        while time.time() < end:
            new = sorted(set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_")) - before)
            if new:
                zp = os.path.join(GAME, new[-1])
                time.sleep(4)
                break
            time.sleep(2)
        # HUD tab (two tabs right): Follows head, Hidden, Fixed, one menu visit each; mod_menu.log says where the quad went
        for i, mode in enumerate(("follows_head", "hidden", "fixed")):
            keys("insert", *(["pagedown", "pagedown"] if i == 0 else []), "right", "esc")
            time.sleep(2)
            subprocess.run(["py", "-3.12", "-W", "ignore", r"C:\VRLab\games\OriVR\tools\vr_window_shot.py",
                            os.path.join(out, f"hud_{mode}.png")], capture_output=True)
        print(open(LOG, encoding="utf-8", errors="replace").read()[-2500:], flush=True)
        if not zp:
            sys.exit("no bug report zip")
        dst = os.path.join(out, "pairs")
        os.makedirs(dst, exist_ok=True)
        with zipfile.ZipFile(zp) as z:
            for m in z.namelist():
                base = m.replace("\\", "/").split("/")[-1]
                if (base.startswith("pair-") and base.endswith(".jpg")) or base == "frames.csv":
                    with z.open(m) as a, open(os.path.join(dst, base), "wb") as b:
                        shutil.copyfileobj(a, b)
        shutil.copy2(LOG, os.path.join(out, "mod_menu.log"))
    finally:
        print(lab("stop"), flush=True)
    for f in sorted(n for n in os.listdir(os.path.join(out, "pairs")) if n.startswith("pair-")):
        s = subprocess.run(["py", "-3.12", "-I", STEREO, os.path.join(out, "pairs", f)], capture_output=True, text=True).stdout
        vals = [l.split("median")[1].split("px")[0].strip() for l in s.splitlines() if "median" in l]
        print(f, *vals, flush=True)


if __name__ == "__main__":
    main()
