r"""One-eye lighting blink in Alternate eye (Steve, 0.1.38: sun spots under trees blink in ONE eye, not always the same; gone in
Native; after switching back it can take up to 10 s to start). Steve's save at his Flame Altar, standing still, his settings.

Per phase, 24 frames of each eye (fork_seq_capture.hpp, "N E" request): mean brightness of each frame, its kind (drawn or
rebuilt) and the blink = median over pixels of |b - (a + c) / 2| on the 2 % most blinking pixels (sun spots), plus the
drawn-minus-rebuilt brightness in those pixels. Phases: alt (15 s in), native, alt again at once, alt again after 15 s.

    py -3.12 -W ignore eye_blink.py <out folder> [ENV=value,...]
"""
import json
import os
import sys
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s
import vr_shimmer as v


def analyse(frames, kinds):
    g = [x.mean(axis=2) for x in frames]
    st = np.stack(g)
    blink = np.abs(st[1:-1] - (st[:-2] + st[2:]) / 2).mean(axis=0)
    thr = np.percentile(blink, 98)
    m = blink >= thr
    means = [float(x[m].mean()) for x in g]
    d = [means[i] for i, k in enumerate(kinds) if k == "D"]
    r = [means[i] for i, k in enumerate(kinds) if k == "R"]
    alt = float(np.median(np.abs(np.diff(means))))   # frame-to-frame step of the spots' brightness
    return {"blink_p98": float(thr), "blink_mean_top": float(blink[m].mean()), "spot_step": alt,
            "drawn_minus_rebuilt": (float(np.mean(d)) - float(np.mean(r))) if d and r else None,
            "kinds": "".join(kinds), "spot_means": [round(x, 1) for x in means]}


SHOT = os.path.join("C:" + os.sep, "VRLab", "games", "OriVR", "tools", "vr_window_shot.py")


def brightness(out):   # the mirror window's mean grey (daylight check)
    import subprocess
    from PIL import Image
    p = os.path.join(out, "_bright.png")
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, p], capture_output=True)
    try:
        return float(np.asarray(Image.open(p).convert("L"), dtype=np.float32).mean())
    except Exception:
        return 0.0


def wait_day(out, need=50.0, limit_s=3000):
    t0 = time.time()
    while time.time() - t0 < limit_s:
        b = brightness(out)
        print("brightness %.1f at %s" % (b, time.strftime("%H:%M:%S")), flush=True)
        if b >= need:
            return b
        time.sleep(60)
    return None


def grab(out, tag):
    res = {}
    for eye in (0, 1):
        fr, k = f.capture("%s_eye%d" % (tag, eye), out, 24, eye)
        res["eye%d" % eye] = analyse(fr, k) if len(fr) >= 3 else None
        np.save(os.path.join(out, "%s_eye%d.npy" % (tag, eye)), np.stack([x.mean(axis=2).astype(np.float16) for x in fr]))
    return res


def main():
    out = sys.argv[1]
    env = [tuple(p.split("=", 1)) for p in sys.argv[2].split(",")] if len(sys.argv) > 2 and sys.argv[2] else []
    os.makedirs(out, exist_ok=True)
    rows = {}
    try:
        v.stage([], env)
        s.put_save_back()
        repro.start("")          # Alternate eye on
        rows["daylight"] = wait_day(out)
        time.sleep(15)
        rows["alt"] = grab(out, "alt")
        pc.request("stereo=0")
        time.sleep(5)
        rows["native"] = grab(out, "native")
        pc.request("stereo=1")
        time.sleep(1)
        rows["alt_again_now"] = grab(out, "alt2")
        time.sleep(15)
        rows["alt_again_15s"] = grab(out, "alt3")
    finally:
        repro.stop()
        s.put_save_back()
        json.dump(rows, open(os.path.join(out, "eye_blink.json"), "w"), indent=1)
    for p, r in rows.items():
        if not isinstance(r, dict):
            print(p, r)
            continue
        for e, a in r.items():
            if a:
                print("%-14s %s blink %.2f  spot step %.2f  drawn-rebuilt %s  %s" % (p, e, a["blink_mean_top"], a["spot_step"],
                      "%.1f" % a["drawn_minus_rebuilt"] if a["drawn_minus_rebuilt"] is not None else "-", a["kinds"]))


if __name__ == "__main__":
    main()
