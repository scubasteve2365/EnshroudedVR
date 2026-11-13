"""0.1.7 one-launch test (2026-11-12), keyboard only, lab ini with [Fork] Developer=1 and EVR_FORK_MENU_DUMP=1.
1. Eye size readout (startup.log line, menu picture of the Performance tab).
2. Stereo switched during play: native 30 s, Alternate eye 30 s, native again 30 s; fps from status/startup lines and the
   hooks' fork_alternate_eyes_live events.
3. World scale direction: Developer > Snapshot at 100%, then World scale to 300%, Snapshot again; the character's parallax
   between the eyes is measured from the JPEGs (larger parallax at 300% = you bigger = world a miniature).

    py -3.12 -W ignore v017_test.py <evidence folder>
"""
import glob
import os
import re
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


def keys(*names, gap=0.3):
    for n in names:
        lab("key", n)
        time.sleep(gap)


def text(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def ini_value(key):
    for line in open(INI, encoding="utf-8", errors="replace"):
        if line.split("=")[0].strip() == key:
            return line.split("=", 1)[1].split(";")[0].strip()
    return None


def fps_now(seconds):
    """Mean of the 'game N fps' values in the next `seconds` (startup.log, or status.log after 5 minutes)."""
    t0 = time.time()
    time.sleep(seconds)
    vals = []
    for name in ("startup.log", "status.log"):
        p = os.path.join(LOGS, name)
        if not os.path.exists(p):
            continue
        for line in text(p).splitlines():
            m = re.match(r"(\d\d):(\d\d):(\d\d)\s+t\+\d+ s:.*game (\d+) fps", line)
            if not m:
                continue
            lt = time.localtime()
            stamp = time.mktime((lt.tm_year, lt.tm_mon, lt.tm_mday, int(m.group(1)), int(m.group(2)), int(m.group(3)), 0, 0, -1))
            if t0 + 5 <= stamp <= time.time() + 1:
                vals.append(int(m.group(4)))
    return (sum(vals) / len(vals), vals) if vals else (None, vals)


def parallax(jpg):
    """Horizontal shift of the lower-middle region (the character) between the left and right halves."""
    from PIL import Image
    import numpy as np
    im = Image.open(jpg).convert("L")
    w, h = im.size
    a = np.asarray(im, dtype=np.float32)
    left, right = a[:, : w // 2], a[:, w // 2:]
    ew = w // 2
    y0, y1, x0, x1 = int(h * 0.55), int(h * 0.9), int(ew * 0.40), int(ew * 0.60)
    patch = left[y0:y1, x0:x1]
    patch = patch - patch.mean()
    best = (None, -1e30)
    for dx in range(-160, 161):
        if x0 + dx < 0 or x1 + dx > ew:
            continue
        other = right[y0:y1, x0 + dx:x1 + dx]
        other = other - other.mean()
        s = float((patch * other).sum() / (np.sqrt((patch ** 2).sum() * (other ** 2).sum()) + 1e-6))
        if s > best[1]:
            best = (dx, s)
    return best


TABS = 7   # General, Performance, HUD, Mod Menu, momotori's mods, Experimental, Developer
tab = [0]


def open_at(want):
    """Opens the menu and pages to tab `want` (the menu keeps its last tab and row; rows reset on a tab change)."""
    keys("insert")
    time.sleep(0.8)
    steps = (want - tab[0]) % TABS
    if steps == 0:
        keys("pagedown")
        keys("pageup")   # back to the same tab, row 0
    for _ in range(steps):
        keys("pagedown")
    tab[0] = want


def snapshot():
    before = set(glob.glob(os.path.join(MOD, "snaps", "*.jpg")))
    open_at(6)
    keys("enter")   # Developer tab, row 0: Snapshot (closes the menu)
    for _ in range(20):
        time.sleep(1)
        new = set(glob.glob(os.path.join(MOD, "snaps", "*.jpg"))) - before
        if new:
            return sorted(new)[-1]
    return None


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    shutil.rmtree(os.path.join(MOD, "snaps"), ignore_errors=True)
    for attempt in range(2):
        if subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
            break
        lab("stop")
        time.sleep(8)
    else:
        sys.exit("to_game failed twice")
    lab("pad", "b:100 wait:1500")
    time.sleep(20)
    s = text(os.path.join(LOGS, "startup.log"))
    eye = re.findall(r"eye size: .*", s)
    print("eye size line:", eye[:1])
    print("world scale marker:", ini_value("WorldScaleMeaning"))
    # Performance tab picture (Eye size now row)
    open_at(1)
    time.sleep(1.5)
    shutil.copy(os.path.join(LOGS, "mod_menu.bmp"), os.path.join(out, "performance_tab.bmp"))
    keys("esc")
    # Stereo live
    native1, v1 = fps_now(30)
    open_at(1)
    keys(*["down"] * 6, "right", "esc")
    alt, v2 = fps_now(30)
    open_at(1)
    keys(*["down"] * 6, "left", "esc")
    native2, v3 = fps_now(30)
    m = text(os.path.join(LOGS, "mod_menu.log"))
    print("menu log stereo lines:", re.findall(r"Stereo now [^\n]*", m))
    print("fps native %s %s | alternate %s %s | native again %s %s" % (native1, v1, alt, v2, native2, v3))
    print("ini AlternateEyes", ini_value("AlternateEyes"), "EyeWarp", ini_value("EyeWarp"))
    # World scale: 100% snapshot, then 300%
    s100 = snapshot()
    time.sleep(2)
    open_at(0)
    keys("down", "down")   # General: VR, Recenter, World scale
    keys(*["right"] * 40, gap=0.15)
    keys("esc")
    time.sleep(2)
    print("WorldScale now", ini_value("WorldScale"))
    s300 = snapshot()
    for f, tag in ((s100, "100"), (s300, "300")):
        if f:
            shutil.copy(f, os.path.join(out, "snap_%s.jpg" % tag))
            print("parallax at %s%%:" % tag, parallax(f))
    open_at(0)
    keys("down", "down")
    keys(*["left"] * 40, gap=0.15)
    keys("esc")
    for f in ["loader.log", "startup.log", "mod_menu.log", "status.log"]:
        p = os.path.join(LOGS, f)
        if os.path.exists(p):
            shutil.copy(p, out)
    lab("stop")


if __name__ == "__main__":
    main()
