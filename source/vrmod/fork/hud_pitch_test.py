"""One launch for STANDARDS.md "Build 1 baseline" items 12, 4 and 5 (2026-11-11). Lab ini UiAutoHide=0 for the run (put back after).

    py -3.12 -W ignore hud_pitch_test.py <evidence folder>

12, Decoupled pitch: the right stick up for 0.6 s with PitchLock On, then Off (General row 2, Left), a Headset Window shot
   before and after each; the picture's vertical shift between the two shots is measured (phase correlation, left eye).
4, HUD modes: HUD tab row 0 to Hidden and to Follows head, a shot each, back to Fixed.
5, per element: HUD tab, Adjust = Health and buffs, Size +0.25, Horizontal +0.3 m; Adjust = Compass, Vertical +0.1 m; shot.
"""
import os
import shutil
import subprocess
import sys
import time

import numpy as np
from PIL import Image

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
INI = os.path.join(GAME, r"EnshroudedVR\EnshroudedVR.ini")
LOG = os.path.join(GAME, r"EnshroudedVR\logs\mod_menu.log")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def keys(*names):
    for n in names:
        lab("key", n)
        time.sleep(0.3)


def shot(out, name):
    p = os.path.join(out, name + ".png")
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, p], capture_output=True)
    return p


def vshift(a, b):
    """Vertical shift of picture b against a (left eye, middle band), pixels; positive = moved down."""
    def load(p):
        im = np.asarray(Image.open(p).convert("L"), dtype=float)
        return im[150:930, 120:840]
    A, B = load(a), load(b)
    wa = np.hanning(A.shape[0])[:, None] * np.hanning(A.shape[1])[None, :]
    R = np.fft.fft2((B - B.mean()) * wa) * np.conj(np.fft.fft2((A - A.mean()) * wa))
    R /= np.abs(R) + 1e-9
    c = np.fft.ifft2(R).real
    y, x = np.unravel_index(np.argmax(c), c.shape)
    h, w = c.shape
    return (y - h if y > h / 2 else y), (x - w if x > w / 2 else x)


def into_world():
    for attempt in range(2):
        r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
        if r.returncode == 0:
            lab("pad", "b:100 wait:1500")
            return
        lab("stop")
        time.sleep(8)
    sys.exit("to_game failed twice")


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    original = open(INI, encoding="utf-8", errors="replace").read()
    open(INI, "w", encoding="utf-8").write(original.replace("UiAutoHide=1", "UiAutoHide=0", 1))
    try:
        into_world()
        time.sleep(10)
        # 12: pitch On
        a = shot(out, "p1_on_before")
        lab("pad", "rs:0,1:600 wait:800")
        b = shot(out, "p2_on_after")
        lab("pad", "rs:0,-1:600 wait:800")
        keys("insert", "down", "down", "left", "esc")   # General row 2: Decoupled pitch Off
        time.sleep(1)
        c = shot(out, "p3_off_before")
        lab("pad", "rs:0,1:600 wait:800")
        d = shot(out, "p4_off_after")
        lab("pad", "rs:0,-1:600 wait:800")
        keys("insert", "right", "esc")                  # back On (the cursor stays on the row)
        on, off = vshift(a, b), vshift(c, d)
        print(f"pitch On: picture moved {on[0]} px vertically ({on[1]} px across); Off: {off[0]} px vertically ({off[1]} px across)", flush=True)
        # 4: HUD modes
        keys("insert", "pagedown", "pagedown", "right", "right", "esc")   # HUD tab (a tab change puts the cursor on row 0): Hidden
        time.sleep(1.5)
        shot(out, "h1_hidden")
        keys("insert", "right", "right", "esc")                          # Hidden -> Fixed -> Follows head
        time.sleep(1.5)
        shot(out, "h2_follows_head")
        keys("insert", "right", "right", "esc")                          # -> Hidden -> Fixed
        time.sleep(1.5)
        shot(out, "h3_fixed")
        # 5: per element
        keys("insert", "down", "right",                                  # Adjust: Health and buffs
             "down", "right", "right", "right", "right", "right",          # Size +0.25
             "down", *["right"] * 15,                                     # Horizontal +0.3 m
             "up", "up", "right",                                         # Adjust: Compass
             "down", "down", "down", *["right"] * 5, "esc")              # Vertical +0.1 m
        time.sleep(1.5)
        shot(out, "e1_elements")
        print("\n".join(l for l in open(LOG, encoding="utf-8", errors="replace").read().splitlines() if "HUD" in l or "set " in l), flush=True)
        shutil.copy2(LOG, out)
        print([l.strip()[:40] for l in open(INI, encoding="utf-8", errors="replace") if l.startswith(("HudVitals", "HudCompass", "PitchLock", "HudMode"))], flush=True)
    finally:
        print(lab("stop"), flush=True)
        open(INI, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
