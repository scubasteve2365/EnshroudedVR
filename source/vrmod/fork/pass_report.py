"""Reads momotori's gpu_timing events (layer/gpu_timing.hpp, EVR_GPU_TIMING_EVERY; fork fix of its pool size 2026-11-13)
from a start's openxr.jsonl and prints, for native and Alternate eye samples (split by the live switch's time), the total GPU
time of the timed command buffers and the passes and compute blocks ranked by mean time per sample.
Segment fields: kind (B render pass, else the block before the next mark: S start, D dispatch, E pass end), start ms, ms,
width, height, colours, draws, dispatches, pipeline, gx, gy, gz, sets, site, site2 (game RVAs of the recording code).

    py -3.12 pass_report.py <start folder> [top N]
"""
import json
import os
import sys
from collections import defaultdict


def events(path, name):
    out = []
    if os.path.exists(path):
        for line in open(path, encoding="utf-8", errors="replace"):
            if '"event":"%s"' % name in line:
                try:
                    out.append(json.loads(line))
                except ValueError:
                    pass
    return out


def main():
    start = sys.argv[1]
    top = int(sys.argv[2]) if len(sys.argv) > 2 else 30
    timing = events(os.path.join(start, "native-xr", "openxr.jsonl"), "gpu_timing")
    live = events(os.path.join(start, "world-1-vr", "view-resource-probe.jsonl"), "fork_alternate_eyes_live")
    switches = sorted((e["us"], bool(e.get("on"))) for e in live)
    groups = {"native": [], "alternate": []}
    for e in timing:
        mode = "native"
        for t, on in switches:
            if t <= e["us"]:
                mode = "alternate" if on else "native"
        total = sum(seg[2] for c in e["cmds"] for seg in c["segs"])
        if total > 3:   # in play (the title and loading samples are small)
            groups[mode].append(e)
    for mode, samples in groups.items():
        if not samples:
            continue
        n = len(samples)
        totals = sorted(sum(seg[2] for c in e["cmds"] for seg in c["segs"]) for e in samples)
        print("== %s: %d samples, timed GPU per frame median %.2f ms" % (mode, n, totals[n // 2]))
        acc = defaultdict(float)
        cnt = defaultdict(int)
        for e in samples:
            for c in e["cmds"]:
                for seg in c["segs"]:
                    kind, ms, w, h, draws, disp, site = seg[0], seg[2], seg[3], seg[4], seg[6], seg[7], seg[13]
                    if kind == "B":
                        k = "pass %dx%d" % (w, h)
                    else:
                        k = "compute site %x" % site if site else "compute/copy"
                    acc[k] += ms
                    cnt[k] += 1
        for k, ms in sorted(acc.items(), key=lambda kv: -kv[1])[:top]:
            print("   %6.2f ms per frame  %5.1f times  %s" % (ms / n, cnt[k] / n, k))


if __name__ == "__main__":
    main()
