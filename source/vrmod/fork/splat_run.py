r"""0.1.30 lab: at Steve's Flame Altar (his save, steve_spot.py), the guide and the forward splat alternating 15 s each
(EVR_FORK_SPLAT_CYCLE=1 in the deployed ini), captures at the altar, then a walk into the trees and captures there.

    py -3.12 -W ignore splat_run.py <out folder> [walk pad steps]
"""
import json, os, shutil, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import steve_spot as s, flicker_test as f, repro

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
s.put_save_back()
marks = {}
res = []
try:
    repro.start("")
    marks["alt"] = time.strftime("%H:%M:%S")
    time.sleep(10)
    subprocess.run(["py", "-3.12", "-W", "ignore", s.SHOT, os.path.join(out, "altar.png")], capture_output=True)
    res += s.caps(out, "altar", 65, False)
    marks["altar_end"] = time.strftime("%H:%M:%S")
    if len(sys.argv) > 2:
        f.lab("pad", sys.argv[2])
        time.sleep(3)
        subprocess.run(["py", "-3.12", "-W", "ignore", s.SHOT, os.path.join(out, "trees.png")], capture_output=True)
        marks["trees"] = time.strftime("%H:%M:%S")
        res += s.caps(out, "trees", 65, False)
        marks["trees_end"] = time.strftime("%H:%M:%S")
finally:
    for n in ("gpu_timing.log", "mod_menu.log", "game_speed.log", "startup.log"):
        p = os.path.join(f.LOGS, n)
        if os.path.exists(p):
            shutil.copy2(p, os.path.join(out, n))
    repro.stop()
    s.put_save_back()
    json.dump({"marks": marks, "captures": res}, open(os.path.join(out, "captures.json"), "w"))
    print("marks", marks, flush=True)
