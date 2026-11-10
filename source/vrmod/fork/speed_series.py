"""Game speed series for reference v1.9 section 2a: fake headset at each rate, mod settings and game defaults, every stereo mode.

    py -3.12 -W ignore speed_series.py <evidence folder> [rates] [modes] [settings]
      rates     comma list, default 72,90,120
      modes     comma list of native,alt,warp1,warp2 (default all)
      settings  comma list of defaults,mod (default both)

Before touching SteamVR it checks `lab.py EnshroudedVR rigb` says RigB is free for EnshroudedVR, and stops the whole run if
not (section 11, "Only while RigB is yours"). Each rate starts with a SteamVR restart, so the first case at each rate is also
the "after a SteamVR restart" case. At the end the fake headset goes back to 144 Hz and the mod's ini to its lab values.
Game speed is read by clock_probe.py (read only). Results: <evidence>/speed_results.jsonl and the console.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import time

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
PROBE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "clock_probe.py")
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
INI = os.path.join(GAME, "EnshroudedVR", "EnshroudedVR.ini")
LOGS = os.path.join(GAME, "EnshroudedVR", "logs")
VRSETTINGS = r"C:\Program Files (x86)\Steam\config\steamvr.vrsettings"
VRSTARTUP = r"C:\Program Files (x86)\Steam\steamapps\common\SteamVR\bin\win64\vrstartup.exe"
VRCMD = r"C:\Program Files (x86)\Steam\steamapps\common\SteamVR\bin\win64\vrcmd.exe"
SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")
MODES = {"native": (0, 0), "alt": (1, 0), "warp1": (1, 1), "warp2": (1, 2)}


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True)


def mine():
    out = lab("rigb").stdout
    if "RigB is free for EnshroudedVR" not in out:
        print("RigB is not ours, stopping the whole run:", out.strip(), flush=True)
        return False
    return True


def running(name):
    return name.lower() in subprocess.run(["tasklist"], capture_output=True, text=True).stdout.lower()


def set_rate(hz, out):
    if not mine():
        sys.exit(3)
    for n in ("vrmonitor", "vrcompositor", "vrserver", "vrdashboard", "vrwebhelper", "vrstartup"):
        subprocess.run(["taskkill", "/F", "/IM", n + ".exe"], capture_output=True)
    for _ in range(20):
        if not running("vrserver.exe"):
            break
        time.sleep(1)
    backup = os.path.join(out, "steamvr.vrsettings.before")
    if not os.path.exists(backup):
        shutil.copy2(VRSETTINGS, backup)
    with open(VRSETTINGS, encoding="utf-8") as f:
        d = json.load(f)
    d.setdefault("driver_null", {})["displayFrequency"] = hz
    d["driver_null"]["secondsFromVsyncToPhotons"] = 1.0 / hz
    with open(VRSETTINGS, "w", encoding="utf-8") as f:
        json.dump(d, f, indent=3)
    if not running("steam.exe"):
        sys.exit("Steam is not running; not starting it here")
    os.startfile(VRSTARTUP)
    for _ in range(60):
        if running("vrcompositor.exe"):
            break
        time.sleep(2)
    time.sleep(8)
    subprocess.run([VRCMD, "--hidedashboard"], capture_output=True, timeout=30)
    print(f"SteamVR restarted at {hz} Hz", flush=True)


def set_ini(alternate, warp, game_vsync):
    with open(INI, encoding="utf-8-sig", newline="") as f:
        t = f.read()
    nl = "\r\n" if "\r\n" in t else "\n"
    t = re.sub(r"(?m)^AlternateEyes=\d", f"AlternateEyes={alternate}", t)
    t = re.sub(r"(?m)^EyeWarp=\d", f"EyeWarp={warp}", t)
    t = re.sub(r"(?m)^\[Fork\][^\[]*", "", t)
    if game_vsync:
        t = t.rstrip() + nl + nl + "[Fork]" + nl + "GameVsync=1" + nl
    with open(INI, "w", encoding="utf-8", newline="") as f:
        f.write(t)


def set_game_vsync(on):
    with open(SETTINGS, encoding="utf-8", newline="") as f:
        t = f.read()
    t2, n = re.subn(r'("vsync"\s*:\s*)(true|false)', r"\g<1>" + ("true" if on else "false"), t)
    if n == 1:
        with open(SETTINGS, "w", encoding="utf-8", newline="") as f:
            f.write(t2)


def case(rate, mode, setting, out):
    if not mine():
        sys.exit(3)
    alt, warp = MODES[mode]
    set_ini(alt, warp, setting == "defaults")
    if setting == "defaults":
        set_game_vsync(True)
    name = f"{rate}hz_{mode}_{setting}"
    r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "480"], capture_output=True, text=True)
    row = {"case": name, "rate": rate, "mode": mode, "settings": setting, "time": time.strftime("%H:%M:%S")}
    if r.returncode:
        row["error"] = (r.stdout + r.stderr).strip()[-400:]
        lab("stop")
        print(json.dumps(row), flush=True)
        return row
    start = max(n for n in os.listdir(LOGS) if n.startswith("2026"))
    probe = os.path.join(LOGS, start, "world-1-vr", "view-resource-probe.jsonl")
    for _ in range(45):
        if os.path.exists(probe) and '"auto_recenter"' in open(probe, encoding="utf-8", errors="replace").read():
            break
        time.sleep(2)
    subprocess.run([VRCMD, "--hidedashboard"], capture_output=True, timeout=30)
    time.sleep(10)
    clocks = os.path.join(out, name + "_clocks.json")
    f = subprocess.run(["py", "-3.12", "-I", PROBE, "find", clocks], capture_output=True, text=True)
    row["find"] = f.stdout.strip()[-300:]
    speeds = []
    if os.path.exists(clocks):
        for _ in range(2):
            s = subprocess.run(["py", "-3.12", "-I", PROBE, "speed", clocks, "20"], capture_output=True, text=True).stdout
            speeds.append(s.strip())
    row["speed"] = speeds
    loader = open(os.path.join(LOGS, "loader.log"), encoding="utf-8", errors="replace").read()
    row["loader_vsync"] = [l[20:] for l in loader.splitlines()[-30:] if "vsync" in l.lower() or "GameVsync" in l][-2:]
    with open(SETTINGS, encoding="utf-8") as fs:
        m = re.search(r'"vsync"\s*:\s*(true|false)', fs.read())
    row["file_vsync"] = m.group(1) if m else None
    shutil.copy2(os.path.join(LOGS, start, "native-xr", "openxr.jsonl"), os.path.join(out, name + "_openxr.jsonl")) if os.path.exists(os.path.join(LOGS, start, "native-xr", "openxr.jsonl")) else None
    lab("stop")
    print(json.dumps(row), flush=True)
    return row


def main():
    out = sys.argv[1]
    rates = [int(x) for x in (sys.argv[2] if len(sys.argv) > 2 else "72,90,120").split(",")]
    modes = (sys.argv[3] if len(sys.argv) > 3 else "native,alt,warp1,warp2").split(",")
    settings = (sys.argv[4] if len(sys.argv) > 4 else "defaults,mod").split(",")
    os.makedirs(out, exist_ok=True)
    try:
        with open(os.path.join(out, "speed_results.jsonl"), "a", encoding="utf-8") as res:
            for rate in rates:
                set_rate(rate, out)
                for mode in modes:
                    for setting in settings:
                        res.write(json.dumps(case(rate, mode, setting, out)) + "\n")
                        res.flush()
    finally:
        set_ini(0, 0, False)
        set_game_vsync(False)
        if mine():
            set_rate(144, out)
        else:
            print("RigB is not ours at the end: the fake headset rate was NOT put back to 144; do it when RigB is free", flush=True)


if __name__ == "__main__":
    main()
