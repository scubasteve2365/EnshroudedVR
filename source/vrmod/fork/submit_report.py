"""Reads fork_submit_timing events (fork/fork_submit_timing.hpp) from a start's vulkan.jsonl and prints, per window: the GPU
busy share (union of the batches' GPU intervals over the window), GPU ms per XR frame, and the batches grouped by queue family
and their size in command buffers, largest first. Windows are labelled native / alternate by the live switch's time
(view-resource-probe.jsonl fork_alternate_eyes_live) when present.

    py -3.12 submit_report.py <start folder> [xr fps native] [xr fps alternate]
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


def union(intervals):
    total, end = 0.0, -1e18
    for a, b in sorted(intervals):
        if b <= end:
            continue
        total += b - max(a, end)
        end = b
    return total


def main():
    start = sys.argv[1]
    fps = {"native": float(sys.argv[2]) if len(sys.argv) > 2 else 0.0, "alternate": float(sys.argv[3]) if len(sys.argv) > 3 else 0.0}
    wins = events(os.path.join(start, "vulkan.jsonl"), "fork_submit_timing")
    live = events(os.path.join(start, "world-1-vr", "view-resource-probe.jsonl"), "fork_alternate_eyes_live")
    switches = sorted((e["us"], bool(e.get("on"))) for e in live)
    for w in wins:
        mode = "native"
        for t, on in switches:
            if t <= w["us"]:
                mode = "alternate" if on else "native"
        rows = w["list"]
        if not rows:
            continue
        span = max(r[2] + r[3] for r in rows) - min(r[2] for r in rows)
        busy = union([(r[2], r[2] + r[3]) for r in rows])
        groups = defaultdict(list)
        for fam, cpu, gs, ms, n, first in rows:
            groups[(fam, n)].append(ms)
        per_frame = (1000.0 / fps[mode]) if fps.get(mode) else 0.0
        frames = span / per_frame if per_frame else 0.0
        print("== window %d (%s): %d batches over %.0f ms GPU span, GPU busy %.0f %%%s" % (
            w["window"], mode, len(rows), span, 100.0 * busy / span if span else 0,
            ", %.2f ms GPU per XR frame (union)" % (busy / frames) if frames else ""))
        ranked = sorted(groups.items(), key=lambda kv: -sum(kv[1]))
        for (fam, n), ms in ranked[:14]:
            line = "   family %d, %3d cmd buffers: %4d batches, %.2f ms each (mean), %.1f ms total" % (fam, n, len(ms), sum(ms) / len(ms), sum(ms))
            if frames:
                line += ", %.2f ms per XR frame" % (sum(ms) / frames)
            print(line)


if __name__ == "__main__":
    main()
