"""Walk helper for the lab character (R3 outdoors): steer by the HUD compass's quest marker.

    py -3.12 -W ignore walk_helper.py marker            show the HUD, print the marker's offset from the compass centre
    py -3.12 -W ignore walk_helper.py face [tries]      turn in small taps until the marker is centred
    py -3.12 -W ignore walk_helper.py shot <name>       Headset Window shot, left eye, half size, to the scratch folder

The HUD fades when idle; opening and closing the inventory brings it back. The compass is a strip at the top of the
HUD quad; the quest marker is the orange diamond in it. Offsets are in Headset Window pixels (left eye, 960 wide).
"""
import os
import subprocess
import sys
import time

from PIL import Image

LAB = r"C:\VRLab\tools\lab.py"
SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"
OUT = os.environ.get("WALK_OUT", os.path.join(os.environ["TEMP"], "walk"))
os.makedirs(OUT, exist_ok=True)


def pad(steps):
    subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", "pad", steps], capture_output=True)


def shot(name):
    p = os.path.join(OUT, name + ".png")
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, p], capture_output=True)
    return p


def marker(name="marker"):
    """x offset of the orange marker from the compass centre, or None."""
    pad("wait:50")   # UiAutoHide=0 in the lab ini keeps the HUD up
    im = Image.open(shot(name)).convert("RGB")
    x0, x1, y0, y1, centre = 385, 600, 310, 372, 485   # compass strip, left eye; centre is the compass's own mark
    px = im.load()
    cols = {}
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b = px[x, y]
            if r > 200 and 110 < g < 190 and b < 90:
                cols[x] = cols.get(x, 0) + 1
    im.crop((x0, y0, x1, y1)).resize(((x1 - x0) * 4, (y1 - y0) * 4)).save(os.path.join(OUT, name + "_compass.png"))
    # the largest run of neighbouring columns is the marker (embers in the scene are a pixel or two)
    best, run = [], []
    for x in range(x0, x1 + 1):
        if cols.get(x):
            run.append(x)
        else:
            if sum(cols[c] for c in run) > sum(cols[c] for c in best):
                best = run
            run = []
    if sum(cols[c] for c in best) < 12:
        return None
    return (best[0] + best[-1]) / 2 - centre


def face(tries=8):
    for i in range(tries):
        dx = marker(f"face{i}")
        print("marker offset", dx, flush=True)
        if dx is None:
            pad("rs:1,0:300 wait:400")   # look elsewhere
            continue
        if abs(dx) < 8:
            return True
        ms = int(min(400, max(60, abs(dx) * 2.5)))
        pad(f"rs:{1 if dx > 0 else -1},0:{ms} wait:400")
    return False


def go(steps=10, walk_ms=2000):
    """Face the marker, walk, repeat. Two nearly identical shots in a row mean stuck: back off and sidestep."""
    import numpy as np
    last = None
    side = 1
    for i in range(steps):
        face(4)
        pad(f"ls:0,1:{walk_ms} wait:300")
        p = shot(f"go{i}")
        a = np.asarray(Image.open(p).convert("L").crop((0, 0, 960, 1080)).resize((240, 270)), dtype=float)
        diff = None if last is None else float(np.abs(a - last).mean())
        print(f"step {i}: picture change {diff}", flush=True)
        if diff is not None and diff < 2.0:
            pad(f"ls:0,-1:800 wait:100 ls:{side},0:1200 wait:200")
            side = -side
        last = a


if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "marker":
        print(marker())
    elif cmd == "face":
        print("faced" if face(int(sys.argv[2]) if len(sys.argv) > 2 else 8) else "not faced")
    elif cmd == "go":
        go(int(sys.argv[2]) if len(sys.argv) > 2 else 10)
    elif cmd == "shot":
        p = shot(sys.argv[2])
        Image.open(p).crop((0, 0, 960, 1080)).resize((480, 540)).save(os.path.join(OUT, sys.argv[2] + "c.png"))
        print(os.path.join(OUT, sys.argv[2] + "c.png"))
