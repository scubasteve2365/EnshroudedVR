"""Alternate eye block 3 (2026-11-13): which game setting makes the drawn eye unstable in alternation. One launch per
variant (one key of the game's local_settings.json changed before the start, put back after), each running flicker_test.py
method 2 (native, then Alternate eye live). Prints per variant: native and alternate 'two frames apart', bright flip.

    py -3.12 -W ignore settings_flicker.py <evidence folder>
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")
COMBO = [("gi_perf_ssao_off", "dynamicGi+ssao", "Performance+Disabled")]
VARIANTS = COMBO if "--combo" in sys.argv else [("baseline", None, None), ("dlaa", "antiAliasing", "Dlaa"), ("ssao_off", "ssao", "Disabled"),
            ("gi_perf", "dynamicGi", "Performance"), ("refl_perf", "reflections", "Performance"), ("fog_low", "fog", "Low"),
            ("contact_off", "contactShadows", "Disabled")]


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    original = open(SETTINGS, encoding="utf-8").read()
    rows = []
    try:
        for name, key, value in VARIANTS:
            text = original
            for k, v in ([] if not key else list(zip(key.split("+"), value.split("+")))):   # several keys: "a+b", "x+y"
                text = re.sub(r'("%s"\s*:\s*")[^"]*(")' % k, r"\g<1>%s\g<2>" % v, text)
            open(SETTINGS, "w", encoding="utf-8").write(text)
            r = subprocess.run(["py", "-3.12", "-W", "ignore", os.path.join(HERE, "flicker_test.py"), os.path.join(out, name), "2"],
                               capture_output=True, text=True)
            two = re.findall(r"two frames apart: ([\d.]+)", r.stdout)
            bright = re.findall(r"flip on brightest 2% ([\d.]+)", r.stdout)
            rows.append((name, two, bright))
            print(name, "two apart (native, alt):", two, "bright flip (native, alt):", bright, flush=True)
    finally:
        open(SETTINGS, "w", encoding="utf-8").write(original)
    print("done")


if __name__ == "__main__":
    main()
