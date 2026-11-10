"""Temporary measurement probe for the game speed test (reference v1.9 section 2a). Read only: it opens enshrouded.exe with
PROCESS_VM_READ and never writes to it.

    py -3.12 -I clock_probe.py find  <out.json>          finds the game clock (needs the lab pad: pauses and resumes the game)
    py -3.12 -I clock_probe.py speed <out.json> [seconds] game seconds per real second for the clock(s) in out.json

find: two snapshots of every committed private read/write region, a few seconds apart; keeps 8-byte doubles and 4-byte
floats that advanced at 0.3 to 3 times real time; pauses the game (start menu, single player pauses), keeps only values
that stopped; resumes and keeps those that run again. What is left is the game's own clock (the reflected DaytimeSync
ecsTime / gameTime, which the exe names). speed: samples those addresses against QueryPerformanceCounter.
"""
import ctypes
import ctypes.wintypes as w
import json
import subprocess
import sys
import time
import numpy as np

k32 = ctypes.windll.kernel32
LAB = r"C:\VRLab\tools\lab.py"


class MBI(ctypes.Structure):
    _fields_ = [("BaseAddress", ctypes.c_void_p), ("AllocationBase", ctypes.c_void_p), ("AllocationProtect", w.DWORD),
                ("PartitionId", w.WORD), ("RegionSize", ctypes.c_size_t), ("State", w.DWORD), ("Protect", w.DWORD), ("Type", w.DWORD)]


def pid():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq enshrouded.exe", "/FO", "CSV", "/NH"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        if '","' in line:
            return int(line.split('","')[1])
    sys.exit("enshrouded.exe is not running")


def open_process(p):
    h = k32.OpenProcess(0x0400 | 0x0010, False, p)   # QUERY_INFORMATION | VM_READ
    if not h:
        sys.exit(f"OpenProcess failed {k32.GetLastError()}")
    return h


def regions(h):
    a, m = 0, MBI()
    while k32.VirtualQueryEx(h, ctypes.c_void_p(a), ctypes.byref(m), ctypes.sizeof(m)):
        base, size = m.BaseAddress or 0, m.RegionSize
        if m.State == 0x1000 and m.Type == 0x20000 and m.Protect in (0x04, 0x40) and size <= 1 << 30:   # committed, private, RW / RWX
            yield base, size
        a = base + size


def read(h, addr, size):
    buf = (ctypes.c_char * size)()
    got = ctypes.c_size_t()
    if not k32.ReadProcessMemory(h, ctypes.c_void_p(addr), buf, size, ctypes.byref(got)) or got.value != size:
        return None
    return np.frombuffer(buf, dtype=np.uint8).copy()


def snapshot(h):
    t = time.perf_counter()
    snap = {}
    for base, size in regions(h):
        b = read(h, base, size)
        if b is not None:
            snap[base] = b
    return (t + time.perf_counter()) / 2, snap


def advancing(s1, s2, dt, lo=0.3, hi=3.0):
    found = []
    for base, a in s1[1].items():
        b = s2[1].get(base)
        if b is None or len(b) != len(a):
            continue
        n8 = len(a) // 8 * 8
        da, db = a[:n8].view(np.float64), b[:n8].view(np.float64)
        with np.errstate(all="ignore"):
            r = (db - da) / dt
            ok = np.isfinite(da) & (da > 1.0) & (da < 1e9) & (r > lo) & (r < hi)
        for i in np.nonzero(ok)[0]:
            found.append((base + int(i) * 8, "f64"))
        n4 = len(a) // 4 * 4
        fa, fb = a[:n4].view(np.float32), b[:n4].view(np.float32)
        with np.errstate(all="ignore"):
            r = (fb.astype(np.float64) - fa) / dt
            ok = np.isfinite(fa) & (fa > 1.0) & (fa < 1e6) & (r > lo) & (r < hi)
        for i in np.nonzero(ok)[0]:
            found.append((base + int(i) * 4, "f32"))
    return found


def value(h, addr, kind):
    b = read(h, addr, 8 if kind == "f64" else 4)
    if b is None:
        return None
    return float(b.view(np.float64)[0] if kind == "f64" else b.view(np.float32)[0])


def sample(h, cands):
    t0 = time.perf_counter()
    vals = [value(h, a, k) for a, k in cands]
    return (t0 + time.perf_counter()) / 2, vals


def pad(steps):
    subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", "pad", steps], capture_output=True)


def find(out):
    h = open_process(pid())
    s1 = snapshot(h)
    time.sleep(4)
    s2 = snapshot(h)
    dt = s2[0] - s1[0]
    cands = advancing(s1, s2, dt)
    print("advancing:", len(cands), "over", round(dt, 2), "s", flush=True)
    del s1, s2
    # Running: keep the ones whose rate stays steady.
    a = sample(h, cands); time.sleep(2); b = sample(h, cands)
    run1 = [(c, (vb - va) / (b[0] - a[0])) for c, va, vb in zip(cands, a[1], b[1]) if va is not None and vb is not None]
    run1 = [(c, r) for c, r in run1 if 0.3 < r < 3.0]
    cands = [c for c, _ in run1]
    print("steady:", len(cands), flush=True)
    pad("start:120 wait:1500")       # pause
    a = sample(h, cands); time.sleep(3); b = sample(h, cands)
    stopped = [c for c, va, vb in zip(cands, a[1], b[1]) if va is not None and vb is not None and va == vb]
    print("stopped while paused:", len(stopped), flush=True)
    pad("b:120 wait:1500")           # resume
    a = sample(h, stopped); time.sleep(3); b = sample(h, stopped)
    clocks = []
    for c, va, vb in zip(stopped, a[1], b[1]):
        if va is not None and vb is not None:
            r = (vb - va) / (b[0] - a[0])
            if 0.3 < r < 3.0:
                clocks.append({"address": hex(c[0]), "kind": c[1], "value": vb, "rate": r})
    print("clocks:", json.dumps(clocks[:20], indent=1), flush=True)
    json.dump({"pid": pid(), "clocks": clocks}, open(out, "w"), indent=1)


def speed(path, seconds=20.0):
    d = json.load(open(path))
    h = open_process(d["pid"])
    cands = [(int(c["address"], 16), c["kind"]) for c in d["clocks"]]
    a = sample(h, cands)
    time.sleep(seconds)
    b = sample(h, cands)
    for (addr, kind), va, vb in zip(cands, a[1], b[1]):
        r = None if va is None or vb is None else (vb - va) / (b[0] - a[0])
        print(f"0x{addr:x} {kind} game s per real s {r:.4f} over {b[0] - a[0]:.2f} s" if r is not None else f"0x{addr:x} unreadable")


if __name__ == "__main__":
    if sys.argv[1] == "find":
        find(sys.argv[2])
    else:
        speed(sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 20.0)
