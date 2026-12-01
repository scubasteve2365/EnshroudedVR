r"""Rebuilt Stereo: shading that differs between the eyes (Steve, 2026-11-30, RigA snap in a lantern-lit cave: "mismatched
shaders when in rebuilt stereo"). The game must be running, the character standing still.

Captures 8 frames of the left eye, then 8 of the right (fork_seq_capture.hpp "N E", the centre crop), takes each eye's
median frame of its drawn ones (D) and of its rebuilt ones (R), removes the parallax tile by tile (eye_mismatch.py's phase
correlation) and prints the mean absolute grey difference between the eyes (MAD, median and p90 over the tiles) and the
signed right-minus-left mean. Also writes <out>/<tag>_pair.png (left | right drawn medians) for a look.

    py -3.12 -W ignore light_mismatch.py <out folder> <tag> [rounds]
"""
import json
import os
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f


def shift(a, b):   # eye_mismatch.py's phase correlation (importing it runs its command line)
    wa = np.hanning(a.shape[0])[:, None] * np.hanning(a.shape[1])[None, :]
    R = np.fft.fft2((b - b.mean()) * wa) * np.conj(np.fft.fft2((a - a.mean()) * wa))
    R /= np.abs(R) + 1e-9
    c = np.fft.ifft2(R).real
    y, x = np.unravel_index(np.argmax(c), c.shape)
    h, w = c.shape
    return (x - w if x > w / 2 else x), (y - h if y > h / 2 else y), c[y, x]


def tiles(L, R, T=128):
    h, w = L.shape
    mads, signed = [], []
    for ty in range(T // 2, h - T - T // 2, T):
        for tx in range(T // 2, w - T - T // 2, T):
            a = L[ty:ty + T, tx:tx + T]
            if a.std() < 2:
                continue
            dx, dy, p = shift(a, R[ty:ty + T, tx:tx + T])
            if p < 0.08:
                continue
            x2, y2 = tx + int(dx), ty + int(dy)
            if x2 < 0 or y2 < 0 or x2 + T > w or y2 + T > h:
                continue
            d = (R[y2:y2 + T, x2:x2 + T] - a)[8:-8, 8:-8]
            mads.append(float(np.abs(d).mean()))
            signed.append(float(d.mean()))
    return np.array(mads), np.array(signed)


def grab(out, tag, n=8):
    eyes = {}
    for eye in (0, 1):
        fr, k = f.capture("%s_e%d" % (tag, eye), out, n, eye)
        eyes[eye] = (fr, k)
    return eyes


def med(fr, k, kind):
    sel = [x for x, kk in zip(fr, k) if kk == kind]
    return np.median(np.stack(sel), axis=0) if sel else None


def main():
    out, tag = sys.argv[1], sys.argv[2]
    rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 1
    os.makedirs(out, exist_ok=True)
    res = []
    for r in range(rounds):
        eyes = grab(out, "%s_r%d" % (tag, r))
        row = {"tag": tag, "round": r, "kinds": {e: "".join(eyes[e][1]) for e in eyes}}
        for kind in ("D", "R"):
            l, rr = med(*eyes[0], kind), med(*eyes[1], kind)
            if l is None or rr is None:
                continue
            m, s = tiles(l.mean(axis=2), rr.mean(axis=2))
            if not len(m):
                continue
            row[kind] = {"tiles": len(m), "mad_median": round(float(np.median(m)), 2), "mad_p90": round(float(np.percentile(m, 90)), 2),
                         "signed_median": round(float(np.median(s)), 2), "signed_p90_abs": round(float(np.percentile(np.abs(s), 90)), 2),
                         "left_mean": round(float(l.mean()), 2), "right_mean": round(float(rr.mean()), 2)}
            if kind == "D" and r == 0:
                pair = np.concatenate([l, np.full((l.shape[0], 16, 3), 255.0), rr], axis=1)
                Image.fromarray(np.clip(pair, 0, 255).astype(np.uint8)).save(os.path.join(out, tag + "_pair.png"))
        # Native or one-kind runs: the drawn frames of both eyes (all D)
        print(json.dumps(row), flush=True)
        res.append(row)
    with open(os.path.join(out, "light_mismatch.jsonl"), "a") as fh:
        for row in res:
            fh.write(json.dumps(row) + "\n")




# ---- same-frame pairs (2026-11-30): the menu's Snapshot through the lab request "eyesnap=1" ----
SNAPS = os.path.join(f.MOD, "snaps")


def snap_pair(timeout=20):
    import glob
    import time
    import perf_cpu as pc
    before = set(glob.glob(os.path.join(SNAPS, "snap-*.png")))
    pc.request("eyesnap=1")
    end = time.time() + timeout
    while time.time() < end:
        new = sorted(set(glob.glob(os.path.join(SNAPS, "snap-*.png"))) - before)
        new = [n for n in new if not n.endswith("-hud.png")]
        if new and os.path.exists(new[-1][:-4] + ".txt"):
            time.sleep(1.0)
            txt = open(new[-1][:-4] + ".txt", encoding="utf-8", errors="replace").read()
            line = [l for l in txt.splitlines() if l.startswith("this frame:")]
            return new[-1], (line[0] if line else "")
        time.sleep(0.5)
    return None, ""


def score_pair(path, crop=None):
    im = np.asarray(Image.open(path).convert("L"), dtype=np.float64)
    half = im.shape[1] // 2
    L, R = im[:, :half], im[:, half:half * 2]
    if crop:
        x0, y0, x1, y1 = crop
        L, R = L[y0:y1, x0:x1], R[y0:y1, x0:x1]
    m, s = tiles(L, R, 192)
    return {"tiles": len(m), "mad_median": round(float(np.median(m)), 2), "mad_p90": round(float(np.percentile(m, 90)), 2),
            "signed_median": round(float(np.median(s)), 2), "left_mean": round(float(L.mean()), 2), "right_mean": round(float(R.mean()), 2)}


def snaps_main(out, tag, n):
    os.makedirs(out, exist_ok=True)
    for i in range(n):
        p, frame = snap_pair()
        if not p:
            print(json.dumps({"tag": tag, "i": i, "error": "no snapshot"}), flush=True)
            continue
        row = {"tag": tag, "i": i, "file": os.path.basename(p), "frame": frame}
        row.update(score_pair(p))
        print(json.dumps(row), flush=True)
        with open(os.path.join(out, "snap_scores.jsonl"), "a") as fh:
            fh.write(json.dumps(row) + "\n")


if __name__ == "__main__":
    if sys.argv[1] == "snaps":   # light_mismatch.py snaps <out> <tag> [n]
        snaps_main(sys.argv[2], sys.argv[3], int(sys.argv[4]) if len(sys.argv) > 4 else 4)
    else:
        main()
