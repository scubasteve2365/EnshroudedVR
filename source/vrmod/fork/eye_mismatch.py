"""How much the two eyes disagree in shading, after parallax is removed. Baseline item R3.

For each tile of a bug report pair picture: find the right eye's shift (stereo_check's phase correlation), compare the
aligned overlap, and report the mean absolute difference in 0..255 grey levels (MAD) and the signed mean difference.
Run on the same spot with one game setting changed at a time: a setting that shades the eyes differently lowers MAD when
turned off. Flat and featureless tiles are skipped because their shift cannot be measured.

    py -3.12 -I eye_mismatch.py <pair.jpg> [...]
"""
import sys
import numpy as np
from PIL import Image


def shift(a, b):
    wa = np.hanning(a.shape[0])[:, None] * np.hanning(a.shape[1])[None, :]
    R = np.fft.fft2((b - b.mean()) * wa) * np.conj(np.fft.fft2((a - a.mean()) * wa))
    R /= np.abs(R) + 1e-9
    c = np.fft.ifft2(R).real
    y, x = np.unravel_index(np.argmax(c), c.shape)
    h, w = c.shape
    return (x - w if x > w / 2 else x), (y - h if y > h / 2 else y), c[y, x]


def measure(path, T=256):
    im = np.asarray(Image.open(path).convert("L"), dtype=np.float64)
    half = im.shape[1] // 2
    L, R = im[:, :half][:, 8:-8], im[:, -half:][:, 8:-8]
    h, w = L.shape
    mads, signed = [], []
    for ty in range(T, h - 2 * T, T):
        for tx in range(T, w - 2 * T, T):
            a, b = L[ty:ty + T, tx:tx + T], R[ty:ty + T, tx:tx + T]
            if a.std() < 4:
                continue
            dx, dy, p = shift(a, b)
            if p < 0.08:
                continue
            x2, y2 = tx + int(dx), ty + int(dy)
            if x2 < 0 or y2 < 0 or x2 + T > w or y2 + T > h:
                continue
            d = R[y2:y2 + T, x2:x2 + T] - a
            m = 12    # the tile's edge can hold what only one eye sees
            d = d[m:-m, m:-m]
            mads.append(np.abs(d).mean())
            signed.append(d.mean())
    return np.array(mads), np.array(signed), (w, h)


for path in sys.argv[1:]:
    m, s, size = measure(path)
    print(f"{path.replace(chr(92), '/').split('/')[-1]} eye {size[0]}x{size[1]} tiles {len(m)}: "
          f"MAD median {np.median(m):.2f}, p90 {np.percentile(m, 90):.2f}; signed R-L median {np.median(s):+.2f}, p90 |.| {np.percentile(np.abs(s), 90):.2f}")
