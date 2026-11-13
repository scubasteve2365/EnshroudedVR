"""GI cost (2026-11-13): fps native and Alternate eye (switched live) with the game's dynamicGi High and Performance, one
launch each, standing in the start vault; and one native picture per setting (Developer > Snapshot) to compare the look.

    py -3.12 -W ignore gi_cost.py <evidence folder>
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import v017_test as t   # lab(), keys(), fps_now(), open_at(), snapshot()

SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    original = open(SETTINGS, encoding="utf-8").read()
    try:
        for gi in ("High", "Performance"):
            open(SETTINGS, "w", encoding="utf-8").write(re.sub(r'("dynamicGi"\s*:\s*")[^"]*(")', r"\g<1>%s\g<2>" % gi, original))
            t.tab[0] = 0
            for attempt in range(2):
                if subprocess.run(["py", "-3.12", "-W", "ignore", t.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                    break
                t.lab("stop")
                time.sleep(8)
            t.lab("pad", "b:100 wait:1500")
            time.sleep(20)
            native, nv = t.fps_now(30)
            snap = t.snapshot()
            if snap:
                shutil.copy(snap, os.path.join(out, "native_gi_%s.jpg" % gi))
            t.open_at(1)
            t.keys(*["down"] * 6, "right", "esc")
            time.sleep(8)
            alt, av = t.fps_now(30)
            t.open_at(1)
            t.keys(*["down"] * 6, "left", "esc")
            print("GI %s: native %.1f fps %s | alternate %.1f fps %s" % (gi, native or 0, nv, alt or 0, av), flush=True)
            t.lab("stop")
            time.sleep(5)
    finally:
        open(SETTINGS, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
