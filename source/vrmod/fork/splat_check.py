r"""Reads a splat_run.py folder: per phase (GUIDE / SPLAT) at the altar and in the trees, the flicker ratio and the frame step
medians, and a picture sheet (splat rebuilt | drawn | difference x4) as splat_check.png.

    py -3.12 -W ignore splat_check.py <folder>
"""
import datetime, glob, json, os, re, statistics, sys
import numpy as np
from PIL import Image

folder = sys.argv[1]
os.chdir(folder)
d = json.load(open("captures.json"))
start = d["marks"].get("alt", "00:00:00")
ph = []
for l in open("gpu_timing.log", encoding="utf-8"):
    m = re.match(r"(\d\d:\d\d:\d\d)\s+Alternate eye, (GUIDE|SPLAT) for ([\d.]+) s.*?([\d.]+) XR frames/s; whole rebuild GPU ([\d.]+)", l)
    if m and m[1] >= start:
        ph.append((m[1], m[2], float(m[3]), float(m[4]), float(m[5])))
        print(l.strip()[:160])
t = lambda s: datetime.datetime.strptime(s, "%H:%M:%S")
rows = {}
for lab, t1, t2, k, r, step, g in d["captures"]:
    for e, n, dur, *_ in ph:
        if t(e) - datetime.timedelta(seconds=dur) <= t(t1) and t(t2) <= t(e):
            rows.setdefault((lab, n), []).append((t1, r, step))
for kk, v in sorted(rows.items()):
    print(kk, len(v), "ratio %.3f step %.3f" % (statistics.median([x[1] for x in v]), statistics.median([x[2] for x in v])))
out = []
for lab in ("altar", "trees"):
    v = rows.get((lab, "SPLAT"))
    if not v:
        continue
    dd = [x for x in glob.glob(lab + "*") if x.endswith(v[0][0].replace(":", ""))][0]
    fs = sorted(glob.glob(dd + "/*.png"))
    a = Image.open([f for f in fs if "rebuilt" in f][0]).convert("RGB")
    b = Image.open([f for f in fs if "drawn" in f][0]).convert("RGB")
    w, h = a.size
    diff = Image.fromarray(np.clip(np.abs(np.asarray(a, float) - np.asarray(b, float)) * 4, 0, 255).astype("uint8"))
    row = Image.new("RGB", (3 * w // 2, h // 2))
    for i, im in enumerate((a, b, diff)):
        row.paste(im.resize((w // 2, h // 2)), (i * w // 2, 0))
    out.append(row)
if out:
    s = Image.new("RGB", (out[0].size[0], out[0].size[1] * len(out)))
    for i, r in enumerate(out):
        s.paste(r, (0, i * out[0].size[1]))
    s.save("splat_check.png")
