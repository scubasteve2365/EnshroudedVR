r"""0.1.35 Auto-fade HUD check (Steve 2026-11-16: "can we make the HUD autofade turn off?"): in VR at his altar, the HUD with the
menu row Off (the default) after 12 s, then On after 12 s, then Off again. Mirror shots and the log's native_ui_hud lines.

    py -3.12 -W ignore hud_fade_check.py <out folder>
"""
import glob
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import perf_cpu as pc
import repro
import steve_spot as s

SHOT = r"C:\VRLab\games\OriVR\tools\vr_window_shot.py"


def shot(out, name):
    subprocess.run(["py", "-3.12", "-W", "ignore", SHOT, os.path.join(out, name + ".png")], capture_output=True)
    print(name, time.strftime("%H:%M:%S"), flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    s.put_save_back()
    try:
        repro.start("")
        time.sleep(12)
        shot(out, "a_off_12s")
        pc.request("hud_autofade=1")
        time.sleep(12)
        shot(out, "b_on_12s")
        pc.request("hud_autofade=0")
        time.sleep(3)
        shot(out, "c_off_again")
        folder = max(glob.glob(os.path.join(f.LOGS, "2026*")))
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        for l in open(xr, encoding="utf-8", errors="replace"):
            if '"native_ui_hud"' in l:
                print(l[:200].rstrip())
    finally:
        repro.stop()
        s.put_save_back()


if __name__ == "__main__":
    main()
