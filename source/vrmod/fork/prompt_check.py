r"""Clipped button prompt check (Steve 2026-11-16, "Press Y to harvest" cut off): in VR at his Flame Altar, a snapshot (eyes and
the HUD picture) with the altar's "Commune with the Flame" prompt near the view centre, then with the camera moved so the altar
is towards the edge. The HUD picture is momotori's UI image, made with the game's flat camera: if the prompt is in the eyes'
view but cut or missing in the HUD picture, the flat camera's field is the cause.

    py -3.12 -W ignore prompt_check.py <out folder>
"""
import glob
import os
import shutil
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f
import repro
import steve_spot as s

SNAPS = r"D:\SteamLibrary\steamapps\common\Enshrouded\EnshroudedVR\snaps"


def snap(out, tag):
    before = set(glob.glob(os.path.join(SNAPS, "*")))
    for k in ("insert", "pagedown", "pageup", "up", "up", "up", "enter"):
        f.lab("key", k)
        time.sleep(0.4)
    time.sleep(6)
    # the Snapshot row closes the menu itself
    new = sorted(set(glob.glob(os.path.join(SNAPS, "*"))) - before)
    for p in new:
        shutil.copy2(p, os.path.join(out, tag + "_" + os.path.basename(p)))
    print(tag, [os.path.basename(p) for p in new], flush=True)


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    s.put_save_back()
    try:
        repro.start("")
        time.sleep(4)
        f.lab("pad", "rs:0.8,0:1800")            # face the altar (4 x 450 ms in the first run)
        time.sleep(1)
        f.lab("pad", "ls:-0.35,1:1300")          # walk up to it
        time.sleep(1.5)
        snap(out, "a_altar")
        steps = [("b_up1", "rs:0,0.8:250"), ("c_up2", "rs:0,0.8:250"), ("d_up3", "rs:0,0.8:250"),
                 ("e_dn", "rs:0,-0.8:1200"), ("f_turn", "rs:0,0.8:500 wait:200 rs:0.8,0:300"), ("g_turn2", "rs:0.8,0:300")]
        for tag, pad in steps:
            f.lab("pad", pad)
            time.sleep(1.5)
            snap(out, tag)
    finally:
        repro.stop()
        s.put_save_back()


if __name__ == "__main__":
    main()
