"""RigB reproduction of the RigA rebuild slowdown (review thread, 2026-11-15): Steve's game settings (RigA game_settings.log),
then one start, Alternate eye, and the 0.1.28 phase lines (GRID 320 / GUIDE 320 / 160 / 80) of gpu_timing.log.

    py -3.12 -W ignore repro.py start [key=value,...]   game settings = Steve's plus overrides, start, Alternate eye (game left running)
    py -3.12 -W ignore repro.py ws <scale>              world scale live (menu row world_scale)
    py -3.12 -W ignore repro.py phases <since HH:MM:SS> print the phase lines since that time
    py -3.12 -W ignore repro.py stop                    stop the game, put local_settings.json back

The original local_settings.json is kept beside it as local_settings.json.repro_backup until stop.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import await_settings as a
import flicker_test as f
import perf_cpu as pc

STEVE = r"C:\VRLab\evidence\EnshroudedVR\2026-11-15\riga_20261115_154854_EnshroudedVR_logs_game_settings.log"
BACKUP = a.SETTINGS + ".repro_backup"
GPU_LOG = os.path.join(f.LOGS, "gpu_timing.log")


def steve_pairs():
    d = json.load(open(STEVE, encoding="utf-8"))
    g = d["graphics"]
    pairs = [("useDefaultRenderSettings", "false"), ("renderScale", g["renderScale"])]
    pairs += [(k, v) for k, v in g["render"].items()]
    return pairs


def start(over):
    if not os.path.exists(BACKUP):
        shutil.copy2(a.SETTINGS, BACKUP)
    pairs = dict(steve_pairs())
    for p in filter(None, over.split(",")):
        k, v = p.split("=", 1)
        pairs[k] = v
    text = a.apply(open(BACKUP, encoding="utf-8").read(), list(pairs.items()))
    open(a.SETTINGS, "w", encoding="utf-8").write(text)
    r = subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True)
    print("to_game", r.returncode, flush=True)
    if r.returncode:
        sys.exit(1)
    f.lab("pad", "b:100 wait:1500")
    time.sleep(8)
    pc.request("stereo=1")
    time.sleep(3)
    print("alternate eye on at", time.strftime("%H:%M:%S"), flush=True)


def phases(since):
    out = []
    for l in open(GPU_LOG, encoding="utf-8", errors="replace"):
        if l[:8] >= since and ("rebuild GRID" in l or "rebuild GUIDE" in l or "that phase" in l or " GPU: " in l or "per variant" in l):
            out.append(l.rstrip())
    print("\n".join(out))


def stop():
    f.lab("stop")
    time.sleep(3)
    if os.path.exists(BACKUP):
        shutil.copy2(BACKUP, a.SETTINGS)
        os.remove(BACKUP)
    print("stopped, settings put back", flush=True)


if __name__ == "__main__":
    c = sys.argv[1]
    if c == "start":
        start(sys.argv[2] if len(sys.argv) > 2 else "")
    elif c == "ws":
        pc.request("world_scale=" + sys.argv[2])
    elif c == "phases":
        phases(sys.argv[2])
    elif c == "stop":
        stop()
