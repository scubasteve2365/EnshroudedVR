"""CPU and GPU load of Enshrouded, phase by phase (2026-11-13, Steve: "CPU usage is really high in every mode"; RigA fpsVR:
CPU 18.6 ms against GPU 12.6 ms a frame at 72 Hz).

Per phase: the game process's threads (psutil, CPU seconds per real second, named with GetThreadDescription when the game
names them), the whole process's CPU, the GPU's busy share (nvidia-smi, every 0.5 s) and the XR frames per second
(game_speed.log). One start; VR native, then Alternate eye switched live by request file, then native again.

    py -3.12 -W ignore perf_cpu.py <evidence folder> <RenderScale> [extra [Environment] lines ...]
    (RenderScale: the mod's eye resolution factor, e.g. 0.5 so that RigB's GPU is not the limit, as on RigA's RTX 5090)
"""
import ctypes
import ctypes.wintypes as wt
import os
import re
import subprocess
import sys
import threading
import time

import psutil

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f

PHASE = int(os.environ.get("PERF_PHASE", "30"))
k32 = ctypes.windll.kernel32
k32.OpenThread.restype = wt.HANDLE
THREAD_QUERY_LIMITED_INFORMATION = 0x0800


def thread_name(tid):
    h = k32.OpenThread(THREAD_QUERY_LIMITED_INFORMATION, False, tid)
    if not h:
        return ""
    try:
        p = ctypes.c_wchar_p()
        if k32.GetThreadDescription(h, ctypes.byref(p)) >= 0 and p.value:
            name = p.value
            k32.LocalFree(p)
            return name
        return ""
    finally:
        k32.CloseHandle(h)


def game():
    for p in psutil.process_iter(["name"]):
        if (p.info["name"] or "").lower() == "enshrouded.exe":
            return p
    return None


def gpu_sampler(stop, out):
    while not stop.is_set():
        r = subprocess.run(["nvidia-smi", "--query-gpu=utilization.gpu", "--format=csv,noheader,nounits"], capture_output=True, text=True)
        try:
            out.append(float(r.stdout.strip().splitlines()[0]))
        except (ValueError, IndexError):
            pass
        time.sleep(0.5)


def xr_fps_since(t0):
    """XR frames/s lines of game_speed.log written after t0 (local clock HH:MM:SS)."""
    path = os.path.join(f.LOGS, "game_speed.log")
    vals = []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = re.match(r"(\d\d):(\d\d):(\d\d)\s.*?([\d.]+) XR frames/s", line)
        if not m:
            continue
        t = time.localtime()
        stamp = time.mktime((t.tm_year, t.tm_mon, t.tm_mday, int(m[1]), int(m[2]), int(m[3]), 0, 0, -1))
        if stamp >= t0 + 5:
            vals.append(float(m[4]))
    return vals


def measure(tag, seconds, report):
    p = game()
    if not p:
        report.append("%s: no game process" % tag)
        return
    before = {t.id: t.user_time + t.system_time for t in p.threads()}
    cpu0 = p.cpu_times()
    gpu, stop = [], threading.Event()
    th = threading.Thread(target=gpu_sampler, args=(stop, gpu))
    th.start()
    t0 = time.time()
    time.sleep(seconds)
    stop.set()
    th.join()
    dt = time.time() - t0
    cpu1 = p.cpu_times()
    after = {t.id: t.user_time + t.system_time for t in p.threads()}
    per = sorted(((after[i] - before.get(i, 0.0)) / dt, i) for i in after)
    per.reverse()
    fps = xr_fps_since(t0)
    fps_m = sorted(fps)[len(fps) // 2] if fps else float("nan")
    total = ((cpu1.user + cpu1.system) - (cpu0.user + cpu0.system)) / dt
    gpu_m = sum(gpu) / len(gpu) if gpu else float("nan")
    report.append("== %s: XR frames/s %.1f; process CPU %.2f cores; GPU busy %.0f %%; threads %d" % (tag, fps_m, total, gpu_m, len(after)))
    if fps == fps and fps_m > 0:
        report.append("   CPU per XR frame, all threads: %.1f ms" % (total * 1000.0 / fps_m))
    if os.environ.get("PERF_SAMPLE") == "1" and per:
        from thread_sampler import sample
        for share, tid in per[:2]:
            report.append("   thread %d (%.2f cores):" % (tid, share))
            report.append(sample(p.pid, tid, 8))
    for share, tid in per[:12]:
        report.append("   %5.2f cores  %6.1f ms a frame  thread %6d %s" % (share, share * 1000.0 / fps_m if fps_m == fps_m and fps_m > 0 else 0, tid, thread_name(tid)))


def request(text):
    nx = os.path.join(f.newest_start(), "native-xr")
    with open(os.path.join(nx, "fork-set.request"), "w") as fh:
        fh.write(text + chr(10))


def main():
    out, scale = sys.argv[1], sys.argv[2]
    extra = sys.argv[3:]
    os.makedirs(out, exist_ok=True)
    original = open(f.INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", original)
    text = re.sub(r"(?m)^EyeWarp=\d", "EyeWarp=2", text)
    text = re.sub(r"(?m)^RenderScale=[\d.]+", "RenderScale=%s" % scale, text)
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=2\n" + "".join(e + "\n" for e in extra)
    open(f.INI, "w", encoding="utf-8").write(text)
    report = ["RenderScale %s, extra %s" % (scale, extra)]
    try:
        for attempt in range(2):
            if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                break
            f.lab("stop")
            time.sleep(8)
        else:
            sys.exit("to_game failed twice")
        f.lab("pad", "b:100 wait:1500")
        time.sleep(20)
        measure("VR native", PHASE, report)
        request("stereo=1")
        time.sleep(8)
        measure("VR alternate eye", PHASE, report)
        request("stereo=0")
        time.sleep(8)
        measure("VR native again", PHASE, report)
    finally:
        f.lab("stop")
        time.sleep(3)
        open(f.INI, "w", encoding="utf-8").write(original)
    text = "\n".join(report)
    open(os.path.join(out, "perf_cpu_%s.txt" % scale), "w", encoding="utf-8").write(text + "\n")
    print(text)


if __name__ == "__main__":
    main()
