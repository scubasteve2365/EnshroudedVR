r"""Score the Alternate eye rebuilds against the real eye (Rift Apart's guide, "Testing"), in Steve's world at his Flame Altar.

Native (both eyes drawn every frame); every 30 frames the right eye is not kept, so its kept picture is a frame old as in
alternation, and the right eye is made by each rebuild into a scratch picture and compared with the real right eye of the
same frame (fork/fork_alt_eye.hpp sameMomentCheck; modes 1 to 4 the old ones, 5 the splat). Standing, turning, walking.

    py -3.12 -W ignore realeye.py <out folder> [ENV=value ...]

Before: deploy the mod ini (Steve's, RenderScale 0.8324) with [Environment] EVR_FORK_SAME_MOMENT=30 (+ CAPTURE=3) and any
extras; the game settings are Steve's (repro.py). Prints per phase and mode: mean grey difference, share of pixels off by
more than 24, the brightest 2 % pixels' difference. Writes checks.jsonl.
"""
import glob
import json
import os
import shutil
import statistics
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    s.put_save_back()
    marks = []

    def count():   # checks logged so far (the phase marks: by count, the jsonl's clock is its own)
        folder = max(glob.glob(os.path.join(f.LOGS, "2026*")))
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        return sum(1 for l in open(xr, encoding="utf-8", errors="replace") if '"fork_mode_check"' in l) if os.path.exists(xr) else 0
    try:
        repro.start(os.environ.get("REALEYE_GAME", ""))   # e.g. dlss=Quality
        pc.request("stereo=0")   # Native: both eyes drawn, the check needs them
        if os.environ.get("REALEYE_REQUEST"):   # e.g. view=PadFirst (first person)
            pc.request(os.environ["REALEYE_REQUEST"].replace("|", chr(10)))
            time.sleep(2)
        if os.environ.get("REALEYE_ROUTE"):   # e.g. face the altar's flame first (stand phase: an animated effect in view)
            for step in os.environ["REALEYE_ROUTE"].split("|"):
                f.lab("pad", step)
                time.sleep(1)
        time.sleep(8)
        marks.append(("stand", count()))
        time.sleep(25)
        marks.append(("turn", count()))
        for _ in range(3):
            f.lab("pad", "rs:0.6,0:2500 wait:100 rs:-0.6,0:2500")
        marks.append(("walk", count()))
        for _ in range(3):
            f.lab("pad", "ls:0,1:2500 wait:100 ls:0,-1:2500")
        marks.append(("end", count()))
    finally:
        folder = max(glob.glob(os.path.join(f.LOGS, "2026*")))
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        rows = []
        if os.path.exists(xr):
            for l in open(xr, encoding="utf-8", errors="replace"):
                if '"fork_mode_check"' in l:
                    try:
                        rows.append(json.loads(l))
                    except ValueError:
                        pass
        with open(os.path.join(out, "checks.jsonl"), "w") as fo:
            for r in rows:
                fo.write(json.dumps(r) + "\n")
        for p in glob.glob(os.path.join(folder, "native-xr", "same-*.ppm")):
            shutil.copy2(p, out)
        repro.stop()
        s.put_save_back()
    names = ["mode1", "mode2", "mode3", "mode4", "mode5", "mode6", "mode7", "mode8", "mode9", "mode10", "mode11", "mode12", "mode13"]
    label = {"mode1": "1 own warped", "mode2": "2 grid/guide (momotori)", "mode3": "3 own first", "mode4": "4 own + nearer", "mode5": "5 splat (0.1.31)", "mode6": "6 splat + step 7", "mode7": "7 splat + steps 7, 8", "mode8": "8 splat + steps 7, 8, 9", "mode9": "9 splat, Catmull-Rom reads", "mode10": "10 + effects from the drawn eye", "mode11": "11 9 + edge blend", "mode12": "12 9, previous frame motion", "mode13": "13 9, no world motion"}
    for i, (phase, a) in enumerate(marks[:-1]):
        b = marks[i + 1][1]
        sel = rows[a:b]
        print("== %s: %d checks" % (phase, len(sel)))
        for m in names:
            v = [r[m] for r in sel if m in r]
            if v:
                print("   %-26s mean %.2f  off24 %.4f  bright %.2f" % (label[m], statistics.median(x["mean"] for x in v),
                      statistics.median(x["off24"] for x in v), statistics.median(x["bright"] for x in v)))


if __name__ == "__main__":
    main()
