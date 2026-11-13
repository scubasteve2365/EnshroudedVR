"""Same-start A/B (2026-11-13): momotori's DLSS motion fix in Alternate eye, switched live on the Developer tab.
One start: native, Alternate eye with the fix On, Off, On again; 48 frames each; prints the drawn eye's stability (two apart)
and the bright flip for each. Lab ini with [Fork] Developer=1.

    py -3.12 -W ignore ab_motion_fix.py <evidence folder>
"""
import os
import subprocess
import sys
import time

os.environ.setdefault("FLICKER_N", "48")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f   # capture(), score(), lab(), keys()
import v017_test as v      # open_at(), tab


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    v.tab[0] = 0
    for attempt in range(2):
        if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
            break
        f.lab("stop")
        time.sleep(8)
    else:
        sys.exit("to_game failed twice")
    f.lab("pad", "b:100 wait:1500")
    time.sleep(25)
    rows = []

    def measure(tag):
        fr, kinds = f.capture(tag, out)
        rows.append((tag, f.score(fr), "".join(kinds)))

    def request(text):   # menu rows set without key presses (fork_menu_layer.hpp labRequest, checked every 2 s)
        nx = os.path.join(f.newest_start(), "native-xr")
        with open(os.path.join(nx, "fork-set.request"), "w") as fh:
            fh.write(text + chr(10))
        time.sleep(4)

    def motion_fix(on):
        request("motion_fix=%d" % (1 if on else 0))

    measure("native")
    request("stereo=1")   # Stereo: Alternate eye
    time.sleep(6)
    measure("alt_fix_on")
    motion_fix(False)
    measure("alt_fix_off")
    motion_fix(True)
    measure("alt_fix_on_again")
    request("stereo=0")
    for tag, s, kinds in rows:
        print(tag, kinds[:8], "step %.2f flip %.2f bright %.2f" % s if s else "none", flush=True)
    f.lab("stop")


if __name__ == "__main__":
    main()
