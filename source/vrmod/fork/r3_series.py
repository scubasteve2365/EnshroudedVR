"""Baseline item R3: one game setting changed per launch, a bug report capture of both eyes for each.

    py -3.12 r3_series.py <evidence folder> [name ...]

For each case: edit the game's local_settings.json, launch through to_game.py (lab.py, RigB claim), wait for the automatic
recenter, take a bug report with the view still, keep its pair pictures, stop the game. The settings file is put back at the end.
Compare the cases with eye_mismatch.py. Run only with SteamVR up and RigB free.
"""
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile

LAB = r"C:\VRLab\tools\lab.py"
TO_GAME = r"C:\VRLab\games\EnshroudedVR\to_game.py"
GAME = r"D:\SteamLibrary\steamapps\common\Enshrouded"
LOGS = os.path.join(GAME, "EnshroudedVR", "logs")
SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")
CASES = {
    "baseline": ("sharpness", "0"),  # nothing changed
    "water_low": ("water", "Performance"),
    "contact_off": ("contactShadows", "Disabled"),
    "ssao_off": ("ssao", "Disabled"),
    "reflections_low": ("reflections", "Performance"),
    "gi_low": ("dynamicGi", "Performance"),
    "fog_low": ("fog", "Low"),
    "bloom_low": ("bloomStrength", "bf800000"),
    "baseline2": ("sharpness", "0")  # nothing changed: the noise floor,
}


def lab(*a):
    return subprocess.run(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", *a], capture_output=True, text=True)


def newest(pattern_dir, prefix):
    names = [n for n in os.listdir(pattern_dir) if n.startswith(prefix)]
    return os.path.join(pattern_dir, max(names)) if names else None


def run_case(name, out, original):
    field, value = CASES[name]
    text, n = re.subn(rf'("{field}"\s*:\s*")[^"]*(")', rf"\g<1>{value}\g<2>", original)
    if n != 1:
        sys.exit(f"{field}: found {n} times in the settings")
    with open(SETTINGS, "w", encoding="utf-8", newline="") as f:
        f.write(text)
    print(name, field, "=", value, flush=True)
    r = subprocess.run(["py", "-3.12", "-W", "ignore", TO_GAME, "420"], capture_output=True, text=True)
    print(r.stdout.strip(), r.stderr.strip()[-300:], flush=True)
    if r.returncode:
        lab("stop")
        sys.exit(f"{name}: to_game failed ({r.returncode})")
    start = newest(LOGS, "2026")
    vr = os.path.join(start, "world-1-vr")
    probe = os.path.join(vr, "view-resource-probe.jsonl")
    end = time.time() + 90
    while time.time() < end:
        with open(probe, encoding="utf-8", errors="replace") as f:
            if '"auto_recenter"' in f.read():
                break
        time.sleep(2)
    else:
        print(name, "no auto_recenter line", flush=True)
    time.sleep(8)
    before = set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_"))
    lab("pad", "b:100 wait:1000 start:100 wait:1500 ls_click:150 wait:800 b:100")
    end = time.time() + 90
    zp = None
    while time.time() < end:
        new = sorted(set(n for n in os.listdir(GAME) if n.startswith("VR_bug_report_")) - before)
        if new:
            zp = os.path.join(GAME, new[-1])
            time.sleep(4)
            break
        time.sleep(2)
    lab("stop")
    if not zp:
        print(name, "no bug report zip", flush=True)
        return
    dst = os.path.join(out, name)
    os.makedirs(dst, exist_ok=True)
    with zipfile.ZipFile(zp) as z:
        for m in z.namelist():
            base = m.replace("\\", "/").split("/")[-1]
            if base.startswith("pair-") and base.endswith(".jpg"):
                with z.open(m) as a, open(os.path.join(dst, base), "wb") as b:
                    shutil.copyfileobj(a, b)
    shutil.copy2(os.path.join(start, "loader.log"), dst) if os.path.exists(os.path.join(start, "loader.log")) else None
    print(name, "pairs", len([n for n in os.listdir(dst) if n.startswith("pair-")]), "from", os.path.basename(zp), flush=True)


def main():
    out = sys.argv[1]
    names = sys.argv[2:] or list(CASES)
    os.makedirs(out, exist_ok=True)
    with open(SETTINGS, encoding="utf-8", newline="") as f:
        original = f.read()
    with open(os.path.join(out, "local_settings_before.json"), "w", encoding="utf-8", newline="") as f:
        f.write(original)
    try:
        for name in names:
            run_case(name, out, original)
            time.sleep(3)
    finally:
        with open(SETTINGS, "w", encoding="utf-8", newline="") as f:
            f.write(original)
        print("settings file put back", flush=True)


if __name__ == "__main__":
    main()
