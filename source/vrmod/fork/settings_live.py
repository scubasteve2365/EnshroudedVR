r"""Which of the game's graphics settings apply live in VR (Steve doubts "all need a restart"; 2026-11-17). Steve's altar, his
2026-11-17 settings, Native. The game's pause menu, Settings, DISPLAY: the world behind is frozen (paused), so a setting that
applies live changes the eye picture. Per setting: 6 right-eye frames before (fork_seq_capture.hpp) and the XR fps, the setting
moved with the pad (left), 6 frames and the fps after; the mean absolute grey difference of the pictures (the paused picture's
own noise is measured first, twice before with no change). The setting is moved back afterwards.

    py -3.12 -W ignore settings_live.py <out folder> <mode: vr|flat>

flat: VR=0 with [Fork] ModOff=1 (the game alone), the game window's picture (lab.py shot) outside the menu's panel.
"""
import json
import os
import subprocess
import sys
import time

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s
import shimmer_ab as sab

STEVE17 = "dlss=Balanced,shadows=Medium,dynamicGi=High,ssao=Medium,contactShadows=Enabled,pointLightShadows=Medium,models=Quality,textureAnisotropy=High"
# (name, downs from the DISPLAY tab's top row "Reset to Default") - filled in from the menu's pages (settings_rows.txt)
ROWS = []


def lab(*a):
    return subprocess.run(["py", "-3.12", r"C:\VRLab\tools\lab.py", "EnshroudedVR", *a], capture_output=True, text=True)


def picture(out, tag, mode):
    if mode == "vr":
        fr, _ = f.capture(tag, out, 6, 1)
        return np.mean([x.mean(axis=2) for x in fr], axis=0) if fr else None
    r = lab("shot", tag)
    p = r.stdout.strip().splitlines()[-1] if r.stdout.strip() else ""
    if not os.path.exists(p):
        return None
    g = np.asarray(Image.open(p).convert("L"), dtype=np.float32)
    return g[:, int(g.shape[1] * 0.62):]   # right of the menu's panel


def fps(mode, secs=8):
    if mode != "vr":
        return None
    t0 = time.time()
    time.sleep(secs)
    v = pc.xr_fps_since(t0 - 5)
    return float(np.median(v)) if v else None


def main():
    out, mode = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    rows = ROWS
    if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "settings_rows.json")):
        rows = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "settings_rows.json")))
    if os.environ.get("SETTINGS_ONLY"):
        keep = os.environ["SETTINGS_ONLY"].split(",")
        rows = [r for r in rows if r[0] in keep]
    res = []
    try:
        s.put_save_back()
        if mode == "vr":
            repro.start(STEVE17)
            pc.request("stereo=0")
            if os.environ.get("SETTINGS_DAY"):   # 2026-11-17: sunny daytime, facing the altar's flame (a point light)
                import eye_blink as eb
                eb.wait_day(out, float(os.environ["SETTINGS_DAY"]))
            for step in filter(None, os.environ.get("SETTINGS_ROUTE", "").split("|")):
                lab("pad", step)
                time.sleep(1)
        else:
            sab.stage(True)
            sab.settings()
            sab.to_world()
        time.sleep(4)
        lab("pad", "start:100 wait:1000 down:100 wait:300 a:100 wait:1500 lb:100 wait:400 lb:100 wait:1000")   # Settings, DISPLAY
        base0 = picture(out, "noise_a", mode)
        time.sleep(2)
        base1 = picture(out, "noise_b", mode)
        noise = float(np.abs(base1 - base0).mean()) if base0 is not None and base1 is not None else None
        print("noise", noise, flush=True)
        at = 0
        for name, row, way in rows:
            moves = row - at
            lab("pad", " ".join(["down:80 wait:150"] * moves) + " wait:400" if moves > 0 else "wait:100")
            at = row
            before = picture(out, name + "_before", mode)
            fb = fps(mode)
            lab("pad", way + ":80 wait:1500")
            after = picture(out, name + "_after", mode)
            fa = fps(mode)
            lab("pad", ("right" if way == "left" else "left") + ":80 wait:1500")   # back
            diff = float(np.abs(after - before).mean()) if before is not None and after is not None else None
            r = {"setting": name, "way": way, "diff": diff, "noise": noise, "fps_before": fb, "fps_after": fa}
            res.append(r)
            print(json.dumps(r), flush=True)
    finally:
        repro.stop()
        s.put_save_back()
        json.dump(res, open(os.path.join(out, "settings_live_%s.json" % mode), "w"), indent=1)


if __name__ == "__main__":
    main()
