"""Character ghosting score (2026-11-13, Steve: "the most ghosting around the character"). Reads the same-moment check's
pictures of a run (native-xr/same-<frame>-mode<m>.ppm and same-<frame>-real.ppm: the right eye rebuilt by each mode and the
real right eye of the same frame) and scores a crop around the character (lower middle of the eye): mean abs error and the
share of pixels off by more than 24 and 64 levels (ghost outlines are large, local errors). Frame-rate independent: each
rebuilt picture is compared with the real one of the same moment. Writes side-by-side crops of the worst check.

    py -3.12 -W ignore char_crop.py <run's native-xr folder> <out folder> [x0 y0 x1 y1 as fractions]
"""
import glob
import os
import re
import sys

import numpy as np
from PIL import Image


def main():
    d, out = sys.argv[1], sys.argv[2]
    box = [float(v) for v in sys.argv[3:7]] if len(sys.argv) >= 7 else [0.36, 0.50, 0.64, 1.0]
    os.makedirs(out, exist_ok=True)
    frames = sorted({int(re.search(r"same-(\d+)-", p).group(1)) for p in glob.glob(os.path.join(d, "same-*-real.ppm"))})
    rows = {m: [] for m in (1, 2, 3, 4)}
    worst = (None, -1)
    for fr in frames:
        real = np.asarray(Image.open(os.path.join(d, "same-%d-real.ppm" % fr)).convert("RGB"), dtype=np.float32)
        h, w = real.shape[:2]
        x0, y0, x1, y1 = int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h)
        rc = real[y0:y1, x0:x1]
        for m in (1, 2, 3, 4):
            p = os.path.join(d, "same-%d-mode%d.ppm" % (fr, m))
            if not os.path.exists(p):
                continue
            made = np.asarray(Image.open(p).convert("RGB"), dtype=np.float32)[y0:y1, x0:x1]
            e = np.abs(made - rc).mean(axis=2)
            rows[m].append((float(e.mean()), float((e > 24).mean() * 100), float((e > 64).mean() * 100)))
            if m == 2 and e.mean() > worst[1]:
                worst = (fr, float(e.mean()))
    print("checks with pictures:", len(frames))
    for m, v in rows.items():
        if v:
            a = np.array(v)
            print("mode %d  crop mean %.2f  off>24 %.2f %%  off>64 %.2f %%" % (m, np.median(a[:, 0]), np.median(a[:, 1]), np.median(a[:, 2])))
    if worst[0] is not None:
        fr = worst[0]
        real = Image.open(os.path.join(d, "same-%d-real.ppm" % fr)).convert("RGB")
        w, h = real.size
        crop = (int(box[0] * w), int(box[1] * h), int(box[2] * w), int(box[3] * h))
        tiles = [real.crop(crop)] + [Image.open(os.path.join(d, "same-%d-mode%d.ppm" % (fr, m))).convert("RGB").crop(crop) for m in (2, 3)]
        tw, th = tiles[0].size
        o = Image.new("RGB", (tw * 3, th))
        for i, t in enumerate(tiles):
            o.paste(t, (i * tw, 0))
        o.save(os.path.join(out, "worst_%d_real_mode2_mode3.png" % fr))
        print("worst mode 2 check: frame", fr)


if __name__ == "__main__":
    main()
