"""Where a frame's time goes, native against Alternate eye, in one game start (2026-11-13, Steve: "performance has to get
much much better"; his 0.1.11 run on RigA: Alternate eye 45 XR frames/s against native 52 to 55).

One start with momotori's GPU timer on (layer/gpu_timing.hpp, EVR_GPU_TIMING_EVERY=N: every render pass and compute block
of the game's command buffers in one XR frame of N, logged as gpu_timing), standing still in the start vault (the game's
idle camera movement is off on RigB): native for PHASE seconds, then Alternate eye switched on by request file, PHASE
seconds, then back. Reads game_speed.log (XR frames/s), the gpu_timing events and the warp's GPU time (eye_warp).

    py -3.12 -W ignore perf_profile.py <evidence folder> [extra [Environment] lines ...]
    py -3.12 -W ignore perf_profile.py --analyse <start folder> <evidence folder>
"""
import glob
import json
import os
import re
import subprocess
import sys
import time
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f

PHASE = int(os.environ.get("PERF_PHASE", "45"))


def request(text):
    nx = os.path.join(f.newest_start(), "native-xr")
    with open(os.path.join(nx, "fork-set.request"), "w") as fh:
        fh.write(text + chr(10))


def events(path, name):
    out = []
    if not os.path.exists(path):
        return out
    for line in open(path, encoding="utf-8", errors="replace"):
        if '"event":"%s"' % name in line:
            try:
                out.append(json.loads(line))
            except ValueError:
                pass
    return out


def summarise(samples, eye_area):
    """samples: list of gpu_timing events. Returns per-sample totals and the passes ranked by mean time."""
    totals, spans = [], []
    passes = defaultdict(list)   # (kind, w, h) -> ms per sample
    big = defaultdict(float)
    for s in samples:
        tot, lo, hi = 0.0, 1e18, 0.0
        per = defaultdict(float)
        for c in s["cmds"]:
            for seg in c["segs"]:
                kind, start, ms, w, h = seg[0], seg[1], seg[2], seg[3], seg[4]
                tot += ms
                lo, hi = min(lo, start), max(hi, start + ms)
                key = ("pass %dx%d" % (w, h)) if kind == "B" else "compute/copy"
                per[key] += ms
                if kind == "B" and w * h > eye_area * 1.01:
                    big["%dx%d" % (w, h)] += ms
        totals.append(tot)
        spans.append(hi - lo if hi > lo else 0.0)
        for k, v in per.items():
            passes[k].append(v)
    n = max(len(samples), 1)
    ranked = sorted(((sum(v) / n, k) for k, v in passes.items()), reverse=True)
    return totals, spans, ranked, {k: v / n for k, v in big.items()}


def median(v):
    v = sorted(v)
    return v[len(v) // 2] if v else float("nan")


def analyse(start, out):
    nx = os.path.join(start, "native-xr", "openxr.jsonl")
    probe = os.path.join(start, "world-1-vr", "view-resource-probe.jsonl")
    live = events(probe, "fork_alternate_eyes_live")
    on = [e["us"] for e in live if e.get("on")]
    off = [e["us"] for e in live if not e.get("on")]
    t_on = on[0] if on else None
    t_off = next((t for t in off if t_on and t > t_on), None)
    timing = events(nx, "gpu_timing") + events(os.path.join(start, "vulkan.jsonl"), "gpu_timing")
    eye = events(nx, "native_eye_source")
    w, h = (eye[0]["width"], eye[0]["height"]) if eye else (0, 0)
    report = ["eye image %d x %d; alternate eye on at us %s, off at us %s; gpu_timing samples %d" % (w, h, t_on, t_off, len(timing))]
    groups = {"native": [], "alternate": []}
    for e in timing:
        if t_on and e["us"] >= t_on + 3e6 and (not t_off or e["us"] < t_off):
            groups["alternate"].append(e)
        elif not t_on or e["us"] < t_on:
            groups["native"].append(e)
    for name, g in groups.items():
        totals, spans, ranked, big = summarise(g, w * h)
        report.append("== %s: %d samples, game GPU work per XR frame %.2f ms (sum of segments), span %.2f ms" % (name, len(g), median(totals), median(spans)))
        for ms, k in ranked[:12]:
            report.append("   %6.2f ms  %s" % (ms, k))
        if big:
            report.append("   above the eye size: " + ", ".join("%s %.2f ms" % kv for kv in big.items()))
    warp = events(nx, "eye_warp")
    if warp:
        report.append("warp GPU mean %.2f ms, max %.2f ms (eye_warp)" % (warp[-1].get("gpu_mean_ms", -1), warp[-1].get("gpu_max_ms", -1)))
    cpu = events(nx, "native_completion_cpu_timing")
    if cpu:
        keys = ["transfer_and_capture_us", "eye_copy_us", "ui_us", "end_frame_us", "total_us"]
        report.append("completion CPU (median of %d, us): " % len(cpu) + ", ".join("%s %d" % (k, median([c.get(k, 0) for c in cpu])) for k in keys))
    speed = os.path.join(f.LOGS, "game_speed.log")
    if os.path.exists(speed):
        report.append("game_speed.log (last 30 lines):")
        report += ["   " + l.rstrip() for l in open(speed, encoding="utf-8", errors="replace").readlines()[-30:]]
    text = "\n".join(report)
    os.makedirs(out, exist_ok=True)
    open(os.path.join(out, "perf_report.txt"), "w", encoding="utf-8").write(text + "\n")
    print(text)


def main():
    if sys.argv[1] == "--analyse":
        analyse(sys.argv[2], sys.argv[3])
        return
    out = sys.argv[1]
    extra = sys.argv[2:]
    os.makedirs(out, exist_ok=True)
    original = open(f.INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", original)
    text = re.sub(r"(?m)^EyeWarp=\d", "EyeWarp=2", text)
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=2\nEVR_GPU_TIMING_EVERY=30\n" + "".join(e + "\n" for e in extra)
    open(f.INI, "w", encoding="utf-8").write(text)
    start = None
    try:
        for attempt in range(2):
            if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                break
            f.lab("stop")
            time.sleep(8)
        else:
            sys.exit("to_game failed twice")
        f.lab("pad", "b:100 wait:1500")
        start = f.newest_start()
        time.sleep(15 + PHASE)
        request("stereo=1")
        time.sleep(PHASE)
        request("stereo=0")
        time.sleep(6)
    finally:
        f.lab("stop")
        time.sleep(3)
        open(f.INI, "w", encoding="utf-8").write(original)
    if start:
        analyse(start, out)


if __name__ == "__main__":
    main()
