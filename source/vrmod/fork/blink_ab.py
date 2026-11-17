r"""One-eye shadow blink in Rebuilt Stereo, A/B of the per-eye shadow frame count (hooks/shadow_projection_bridge.hpp,
EVR_FORK_SHADOW_EYE_FRAMES=0 off). Steve's altar in daylight, standing. Per start: 8 captures of 48 frames per eye; per frame
the mean of the shadowed pixels (grey 15..60 in the capture's median frame); a flash = a frame 8 % or more above the
capture's median. Prints flash counts per eye and the sequences (for the period).

    py -3.12 -W ignore blink_ab.py <out folder> [rounds] [name:ENV=V,ENV=V ...]
"""
import json
import os
import sys
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import eye_blink as eb
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s
import vr_shimmer as v


def seqs(out, tag, n=8):
    res = {}
    for eye in (0, 1):
        rows = []
        for i in range(n):
            fr, k = f.capture("%s_e%d_%d" % (tag, eye, i), out, 48, eye)
            if len(fr) < 8:
                continue
            g = np.stack([x.mean(axis=2) for x in fr])
            med = np.median(g, axis=0)
            m = (med >= 15) & (med < 60)
            vals = [float(x[m].mean()) for x in g]
            base = float(np.median(vals))
            rows.append({"kinds": "".join(k), "vals": [round(x, 2) for x in vals], "flashes": int(sum(1 for x in vals if x >= base * 1.08))})
        res["eye%d" % eye] = rows
    return res


def main():
    out = sys.argv[1]
    rounds = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    os.makedirs(out, exist_ok=True)
    allr = []
    try:
        for r in range(rounds):
            cases = [tuple(c.split(":", 1)) for c in sys.argv[3:]] or [("fix_on", ""), ("fix_off", "EVR_FORK_SHADOW_EYE_FRAMES=0")]
            for name, envtext in cases:
                env = [tuple(p.split("=", 1)) for p in envtext.split(",") if p]
                v.stage([], env)
                s.put_save_back()
                repro.start("")
                day = eb.wait_day(out)
                t0 = time.time()
                time.sleep(15)
                fpsv = pc.xr_fps_since(t0)
                fps = float(np.median(fpsv)) if fpsv else None
                res = seqs(out, "%d_%s" % (r, name))
                row = {"round": r, "case": name, "daylight": day, "fps": fps, "res": res}
                allr.append(row)
                print(name, "daylight", day, "fps", fps, {e: [x["flashes"] for x in res[e]] for e in res}, flush=True)
                repro.stop()
                s.put_save_back()
    finally:
        repro.stop()
        s.put_save_back()
        json.dump(allr, open(os.path.join(out, "blink_ab.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
