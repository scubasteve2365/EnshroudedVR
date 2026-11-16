r"""World motion at Steve's World scale (2026-11-16): real Alternate eye, the fix on (default) and off (EVR_FORK_SCALED_MOTION=0,
momotori's world motion and stale pose only at World scale 1), alternating, two rounds. Per start: 4 turning and 4 walking
captures of 16 right-eye frames (fork_seq_capture.hpp); ratio = median flicker of rebuilt frames / of drawn frames
(steve_spot.ratio; 1 = the rebuilt eye steps like a drawn one).

    py -3.12 -W ignore alt_motion_ab.py <out folder>
"""
import json
import os
import statistics
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import repro
import steve_spot as s
import vr_shimmer as v


def phase(out, tag, pad):
    res = []
    for i in range(4):
        th = threading.Thread(target=f.lab, args=("pad", pad))
        th.start()
        time.sleep(0.6)
        fr, k = f.capture("%s_%d" % (tag, i), out, 16)
        th.join()
        if len(fr) >= 3:
            r, step = s.ratio(fr, k)
            if r:
                res.append(r)
    return res


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    rows = []
    try:
        for rnd in range(2):
            for name, env in (("fix_on", []), ("fix_off", [("EVR_FORK_SCALED_MOTION", "0")])):
                v.stage([], env)
                s.put_save_back()
                repro.start("")   # Alternate eye on
                time.sleep(3)
                turn = phase(out, "%d_%s_turn" % (rnd, name), "rs:0.6,0:2500")
                walk = phase(out, "%d_%s_walk" % (rnd, name), "ls:0,1:2500")
                row = {"round": rnd, "case": name, "turn": statistics.median(turn) if turn else None, "walk": statistics.median(walk) if walk else None,
                       "turn_all": turn, "walk_all": walk}
                rows.append(row)
                print(json.dumps(row), flush=True)
                repro.stop()
                s.put_save_back()
    finally:
        repro.stop()
        s.put_save_back()
        json.dump(rows, open(os.path.join(out, "alt_motion_ab.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
