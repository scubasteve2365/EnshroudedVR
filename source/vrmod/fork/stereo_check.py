"""Stereo check of momotori bug-report pairs: left half = left eye, right half = right eye (same xr frame by file name).
Per tile, the shift of the right eye against the left (phase correlation, sub-pixel by parabola).
Expect: vertical shift near 0 everywhere; horizontal shift (xL - xR) larger for near tiles than for far ones.
    py -3.12 -I stereo_check.py <pair.jpg> [...]
"""
import sys
import numpy as np
from PIL import Image


def shift(a, b):
    """(dx, dy, peak) such that b(x) ~ a(x - dx): b is a moved by dx to the right."""
    wa = np.hanning(a.shape[0])[:, None] * np.hanning(a.shape[1])[None, :]
    A = np.fft.fft2((a - a.mean()) * wa)
    B = np.fft.fft2((b - b.mean()) * wa)
    R = B * np.conj(A)
    R /= np.abs(R) + 1e-9
    c = np.fft.ifft2(R).real
    y, x = np.unravel_index(np.argmax(c), c.shape)

    def sub(cm, cc, cp):
        d = cm - 2 * cc + cp
        return 0.0 if d == 0 else 0.5 * (cm - cp) / d
    h, w = c.shape
    dx = x + sub(c[y, (x - 1) % w], c[y, x], c[y, (x + 1) % w])
    dy = y + sub(c[(y - 1) % h, x], c[y, x], c[(y + 1) % h, x])
    if dx > w / 2: dx -= w
    if dy > h / 2: dy -= h
    return dx, dy, c[y, x]


for path in sys.argv[1:]:
    im = np.asarray(Image.open(path).convert("L"), dtype=np.float64)
    H, W = im.shape
    half = W // 2
    L, R = im[:, :half], im[:, W - half:]
    # momotori draws a 1 px divider; trim the edges
    L, R = L[:, 8:-8], R[:, 8:-8]
    h, w = L.shape
    rows = []
    T = 256
    for ty in range(T, h - T, T):
        for tx in range(T, w - 2 * T, T):
            a, b = L[ty:ty + T, tx:tx + T], R[ty:ty + T, tx:tx + T]
            if a.std() < 4:
                continue
            dx, dy, p = shift(a, b)
            if p > 0.08:
                rows.append((ty / h, -dx, dy, p))   # -dx = xL - xR
    r = np.array(rows)
    print(path.replace("\\", "/").split("/")[-1], f"eye {w}x{h}", f"tiles {len(r)}")
    print(f"  vertical dy: median {np.median(r[:,2]):+.2f} px, max |dy| {np.abs(r[:,2]).max():.2f} px")
    for lo, hi, name in ((0.0, 0.45, "top (far ceiling)"), (0.45, 0.7, "middle (far wall)"), (0.7, 1.0, "bottom (near floor, character)")):
        s = r[(r[:, 0] >= lo) & (r[:, 0] < hi)]
        if len(s):
            print(f"  {name:32s} xL-xR median {np.median(s[:,1]):+7.2f} px  ({len(s)} tiles)")
