"""Find the Settings > Display row that changes a key of local_settings.json (the menu open, cursor on 'Reset to Default').
Steps down one row at a time from `start`, presses right, waits for the file, notes what changed, presses left to undo.

    py -3.12 -W ignore find_row.py <key> <first row> <last row>
"""
import os
import re
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")


def pad(steps):
    subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", "pad", steps], capture_output=True)


def values():
    t = open(SETTINGS, encoding="utf-8", errors="replace").read()
    return dict(re.findall(r'"(\w+)"\s*:\s*"?([^",\n{]*)"?', t))


def main():
    key, first, last = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    pad(" ".join(["down:100 wait:350"] * first)) if first > 0 else None
    for row in range(first, last + 1):
        before = values()
        pad("right:100 wait:3500")
        after = values()
        changed = {k: (before.get(k), v) for k, v in after.items() if before.get(k) != v}
        print(row, changed, flush=True)
        if changed:
            pad("left:100 wait:3500")
        if key in changed:
            print("FOUND", key, "at row", row)
            return
        pad("down:100 wait:350")


if __name__ == "__main__":
    main()
