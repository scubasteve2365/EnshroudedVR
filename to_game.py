"""Get Enshrouded from launch to VR gameplay in the offline lab world, with the virtual pad.

    py -3.12 C:\\VRLab\\games\\EnshroudedVR\\to_game.py [timeout_s]

Route: main menu A (Play), A (Start a session), A (first world), left twice (session mode Offline, the leftmost card: RigB's
VR Lab Steam account preselects Friends Only), A (Start), then wait for
the loader's "VR: running". Keeps hiding the SteamVR dashboard meanwhile, because it holds the OpenXR session at state 4
(and launch 1 of 2026-11-07 hung with it up). Exit code 0 when VR runs in the world, and prints this start's log folder.
SteamVR must be running first. Stops rather than guess if the loader says VR did not start.
"""
import os
import re
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
VRCMD = r"C:\Program Files (x86)\Steam\steamapps\common\SteamVR\bin\win64\vrcmd.exe"
LOGS = r"D:\SteamLibrary\steamapps\common\Enshrouded\EnshroudedVR\logs"
LOADER = os.path.join(LOGS, "loader.log")


def lab(*args):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *args], capture_output=True, text=True)


def hide():
    subprocess.run([VRCMD, "--hidedashboard"], capture_output=True, timeout=20)


def tail_from(pos):
    with open(LOADER, encoding="utf-8", errors="replace") as f:
        f.seek(pos)
        return f.read()


def main():
    timeout = float(sys.argv[1]) if len(sys.argv) > 1 else 420.0
    start = time.time()
    pos = os.path.getsize(LOADER) if os.path.exists(LOADER) else 0
    hide()
    r = lab("launch")
    print(r.stdout.strip() or r.stderr.strip())
    if r.returncode:
        sys.exit(r.returncode)
    # The title menu: the loader says the plate is up, then the game needs a while for its first menu.
    while time.time() - start < timeout:
        hide()
        text = tail_from(pos)
        if "waiting for a world" in text:
            break
        if re.search(r"status: Off|did not|could not", text):
            sys.exit("loader:\n" + text[-800:])
        time.sleep(2)
    else:
        sys.exit("no VR plate in time")
    for _ in range(12):
        hide()
        time.sleep(3)
    print(lab("pad", "a:100 wait:3000 a:100 wait:3000 a:100 wait:2500 left:100 wait:600 left:100 wait:600 a:100 wait:500").stdout.strip())
    while time.time() - start < timeout:
        hide()
        text = tail_from(pos)
        m = re.search(r"this start's folder: logs\\(\S+)", text)
        if "VR: running" in text:
            print("VR running; log folder:", os.path.join(LOGS, m.group(1)) if m else "?")
            return
        if "VR session ended" in text or "status: Off" in text:
            sys.exit("loader:\n" + text[-800:])
        time.sleep(3)
    sys.exit("VR did not start in time. Loader:\n" + tail_from(pos)[-800:])


if __name__ == "__main__":
    main()
