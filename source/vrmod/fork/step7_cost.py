r"""Guide step 7's cost in the real Rebuilt Stereo rebuild: EVR_FORK_SPLAT_STEPS 128 (0.1.38 default) vs 144 (+ step 7), two rounds,
eye_warp gpu_mean_ms after 25 s standing at Steve's altar.

    py -3.12 -W ignore step7_cost.py
"""
import glob
import json
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import repro
import steve_spot as s
import vr_shimmer as v

res = {}
try:
    for rnd in range(2):
        for name, steps in (("128", "128"), ("144", "144")):
            v.stage([], [("EVR_FORK_SPLAT_STEPS", steps)])
            s.put_save_back()
            repro.start("")
            time.sleep(25)
            d = max(glob.glob(os.path.join(f.LOGS, "2026*")))
            ms = [float(m) for l in open(os.path.join(d, "native-xr", "openxr.jsonl"), encoding="utf-8", errors="replace") if '"eye_warp"' in l
                  for m in re.findall(r'"gpu_mean_ms":([\d.]+)', l)]
            res.setdefault(name, []).append(ms[-1] if ms else None)
            print(name, ms[-3:], flush=True)
            repro.stop()
            s.put_save_back()
finally:
    repro.stop()
    s.put_save_back()
print(json.dumps(res))
