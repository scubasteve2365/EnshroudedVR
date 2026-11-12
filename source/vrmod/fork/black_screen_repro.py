"""RigA black screen (2026-11-11): Enshrouded started in VR and never submitted a frame. Repro on RigB.

    py -3.12 -W ignore black_screen_repro.py <evidence folder> <name> <after_app|dashboard|plain>

after_app: another OpenXR app (momotori's evr_xr_probe, 900 frames) runs and exits, then 60 s later the game starts.
dashboard: the SteamVR dashboard is opened (vrcmd --showdashboard) and the game started under it.
plain: the game started with nothing else (control).
The game counts as reaching VR when to_game.py reaches "VR running"; if not within its timeout, every thread of the game
is sampled with hang_stacks.py before it is stopped. Keeps loader.log, openxr.jsonl's session lines and vulkan.jsonl's last lines.
"""
import glob
import os
import shutil
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
LOGS = os.path.join(GAME, r"EnshroudedVR\logs")
VRCMD = r"C:\Program Files (x86)\Steam\steamapps\common\SteamVR\bin\win64\vrcmd.exe"
HERE = os.path.dirname(os.path.abspath(__file__))
PROBE = os.path.join(HERE, "..", "build", "bin", "Release", "evr_xr_probe.exe")


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True).stdout.strip()


def main():
    out, name, how = sys.argv[1], sys.argv[2], sys.argv[3]
    dst = os.path.join(out, name)
    os.makedirs(dst, exist_ok=True)
    before = set(glob.glob(os.path.join(LOGS, "2026*")))
    if how == "after_app":
        t = time.time()
        r = subprocess.run([PROBE, "--frames", "900", "--quiet", "--capture-every", "0", "--output", os.path.join(dst, "probe")],
                           capture_output=True, text=True, timeout=300)
        print(f"probe app: exit {r.returncode} after {time.time() - t:.0f} s; {r.stdout.strip()[-200:]} {r.stderr.strip()[-200:]}", flush=True)
        time.sleep(60)
    elif how == "dashboard":
        r = subprocess.run([VRCMD, "--showdashboard"], capture_output=True, text=True, timeout=60)
        print("showdashboard:", r.returncode, r.stdout.strip()[-120:], flush=True)
        time.sleep(5)
    t = time.time()
    r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "240"], capture_output=True, text=True)
    reached = r.returncode == 0
    print(f"to_game: {'VR running' if reached else 'FAILED'} after {time.time() - t:.0f} s; {r.stdout.strip()[-200:]}", flush=True)
    if not reached:
        subprocess.run(["py", "-3.12", "-W", "ignore", os.path.join(HERE, "hang_stacks.py"), "enshrouded.exe",
                        os.path.join(dst, "hang_stacks.txt")], capture_output=True, text=True, timeout=120)
        print("hang stacks sampled", flush=True)
    new = sorted(set(glob.glob(os.path.join(LOGS, "2026*"))) - before)
    if new:
        folder = new[-1]
        for f in ("loader.log",):
            if os.path.exists(os.path.join(folder, f)):
                shutil.copy2(os.path.join(folder, f), dst)
        xr = os.path.join(folder, "native-xr", "openxr.jsonl")
        if os.path.exists(xr):
            lines = [l for l in open(xr, encoding="utf-8", errors="replace")
                     if any(k in l for k in ('"session_state"', '"runtime"', '"xr_system"', '"xr_slow_call"', '"session_created"', 'error'))]
            open(os.path.join(dst, "openxr_session.jsonl"), "w", encoding="utf-8").writelines(lines[:200])
            print(f"openxr: {len(lines)} session lines; states {[l.split('state')[1][2:5] for l in lines if 'session_state' in l][:12]}", flush=True)
        vk = os.path.join(folder, "vulkan.jsonl")
        if os.path.exists(vk):
            tail = open(vk, encoding="utf-8", errors="replace").readlines()[-30:]
            open(os.path.join(dst, "vulkan_tail.jsonl"), "w", encoding="utf-8").writelines(tail)
    print(lab("stop"), flush=True)
    if how == "dashboard":
        subprocess.run([VRCMD, "--hidedashboard"], capture_output=True, timeout=60)


if __name__ == "__main__":
    main()
