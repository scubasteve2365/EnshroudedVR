r"""Shimmer mitigations in VR (coordinator 2026-11-16, after the flat A/B showed the shimmer is the game's): Native, Steve's save at
his Flame Altar and his game settings, one start per condition, conditions in turn and repeated (weather and light drift).
Per start: 48 right-eye frames from the layer (fork_seq_capture.hpp, a 1400 x 1400 centre crop), upper half (trees against
the sky): flicker = median |b - (a + c) / 2|, step = median |b - a|; and the XR frame rate over 10 s (perf_cpu.xr_fps_since; RigB's
SteamVR at 144 Hz, so GPU-bound) as the cost.

    py -3.12 -W ignore vr_shimmer.py <out folder> <rounds> <condition> [<condition> ...]

A condition is game settings for repro.start ("dlss=Quality"), mod ini values ("ini:Sharpness=0.2") and/or game environment
values ("env:EVR_FORK_LOD_BIAS=-1") and/or a DLSS library from C:\VRLab\games\EnshroudedVR\dlss ("dll:nvngx_dlss_310.9.16.dll",
deployed through lab.json, the game's own put back at the end), joined by commas.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s

LAB = r"C:\VRLab\tools\lab.py"
REPO = r"C:\VRLab\games\EnshroudedVR"
GAME_DLL = "nvngx_dlss_310.9.1_game.dll"   # the game's own; "dll:<file in dlss>" deploys another through lab.json
BASE = r"C:\VRLab\evidence\EnshroudedVR\2026-11-15\steve_spot\base.ini"


def lab(*a):
    return subprocess.run(["py", "-3.12", LAB, "EnshroudedVR", *a], capture_output=True, text=True)


def stage(ini, env=()):
    text = open(BASE, encoding="utf-8").read()
    if env:
        text = text.rstrip(chr(10)) + chr(10) + "[Environment]" + chr(10) + "".join("%s=%s%s" % (k, v, chr(10)) for k, v in env)
    for k, v in ini:
        text, n = re.subn(r"(?m)^%s=[^ ;\r\n]*" % k, "%s=%s" % (k, v), text)
        if not n:
            sys.exit("no ini key " + k)
    open(os.path.join(REPO, "stage", "EnshroudedVR", "EnshroudedVR.ini"), "w", encoding="utf-8").write(text)
    r = lab("deploy")
    if r.stdout.count(" OK") < 70:
        sys.exit("deploy failed:\n" + r.stdout[-800:])


def loaded_dlss():   # the DLSS library the game process has loaded: path and file version
    ps = ("$p = Get-Process enshrouded -ErrorAction SilentlyContinue; if ($p) { $p.Modules | Where-Object { $_.ModuleName -like 'nvngx_dlss*' } | "
          "ForEach-Object { $_.FileName + ' ' + $_.FileVersionInfo.FileVersion } }")
    r = subprocess.run(["powershell", "-NoProfile", "-Command", ps], capture_output=True, text=True)
    return " | ".join(l.strip() for l in r.stdout.splitlines() if l.strip())


def preset_log():   # what the hooks set (fork_dlss_preset) in this start
    import glob
    folder = max(glob.glob(os.path.join(f.LOGS, "2026*")))
    out = []
    for p in glob.glob(os.path.join(folder, "*", "view-resource-probe.jsonl")):
        for l in open(p, encoding="utf-8", errors="replace"):
            if '"fork_dlss_preset"' in l:
                m = re.search(r'"name":"DLSS.Hint.Render.Preset.(\w+)","game":(\d+),"set":(\d+)', l)
                if m and m.group(1) not in [o[0] for o in out]:
                    out.append((m.group(1), int(m.group(2)) & 0xff, int(m.group(3))))
    return out


def score(frames):
    up = [x[: x.shape[0] // 2].mean(axis=2) for x in frames]
    fl = [float(np.abs(up[k] - (up[k - 1] + up[k + 1]) / 2).mean()) for k in range(1, len(up) - 1)]
    st = [float(np.abs(up[k] - up[k - 1]).mean()) for k in range(1, len(up))]
    return float(np.median(fl)), float(np.median(st))


def main():
    out, rounds, conds = sys.argv[1], int(sys.argv[2]), sys.argv[3:]
    os.makedirs(out, exist_ok=True)
    rows = []
    try:
        for r in range(rounds):
            for c in conds:
                game = ",".join(p for p in c.split(",") if p and not p.startswith(("ini:", "env:", "dll:")))
                dll = [p[4:] for p in c.split(",") if p.startswith("dll:")]
                shutil.copy2(os.path.join(REPO, "dlss", dll[0] if dll else GAME_DLL), os.path.join(REPO, "dlss", "nvngx_dlss.dll"))
                env = [tuple(p[4:].split("=", 1)) for p in c.split(",") if p.startswith("env:")]
                ini = [tuple(p[4:].split("=", 1)) for p in c.split(",") if p.startswith("ini:")]
                tag = "%d_%s" % (r, re.sub(r"[^A-Za-z0-9.=]+", "_", c))
                stage(ini, env)
                s.put_save_back()
                repro.start(game)
                pc.request("stereo=0")   # Native
                time.sleep(8)
                frames, kinds = f.capture(tag, out, 48)
                fl, st = score(frames) if len(frames) >= 3 else (None, None)
                t0 = time.time()
                time.sleep(10)
                v = pc.xr_fps_since(t0 - 5)
                fps = ["%.1f" % float(np.median(v)) if v else ""]
                dlls = loaded_dlss()
                presets = preset_log()
                row = {"tag": tag, "time": time.strftime("%H:%M:%S"), "frames": len(frames), "flicker": fl, "step": st,
                       "ratio": fl / st if fl and st else None, "fps": fps[-1] if fps else "", "dlss_loaded": dlls, "preset_forced": presets}
                rows.append(row)
                print(json.dumps(row), flush=True)
                repro.stop()
                s.put_save_back()
    finally:
        repro.stop()
        s.put_save_back()
        shutil.copy2(os.path.join(REPO, "dlss", GAME_DLL), os.path.join(REPO, "dlss", "nvngx_dlss.dll"))
        lab("deploy")   # the game's own DLSS back
        json.dump(rows, open(os.path.join(out, "vr_shimmer.json"), "w"), indent=1)


if __name__ == "__main__":
    main()
