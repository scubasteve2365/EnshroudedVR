"""Which of the game's settings carry its cost per view (2026-11-13, Steve: "performance has to get much much better";
lowering resolution helped little). One start per variant (one or more keys of the game's local_settings.json changed
before the start, put back after), each measured by perf_cpu.measure: native, then Alternate eye switched live.

    py -3.12 -W ignore settings_perf.py <evidence folder> <RenderScale> [variant names ...]
"""
import os
import re
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import flicker_test as f
import perf_cpu as pc

SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")
LOW = {"shadows": "Low", "contactShadows": "Disabled", "dynamicGi": "Performance", "reflections": "Performance", "water": "Low",
       "fog": "Low", "ssao": "Disabled", "distantObjects": "Low", "decoObjects": "Low", "detailScattering": "Low",
       "voxelMeshQuality": "Low", "tessellation": "Low", "pointLightShadows": "Low"}
VARIANTS = {
    "baseline": {},
    "shadows_low": {"shadows": "Low"},
    "gi_perf": {"dynamicGi": "Performance"},
    "fog_low": {"fog": "Low"},
    "refl_perf": {"reflections": "Performance"},
    "pointshadows_low": {"pointLightShadows": "Low"},
    "distance_low": {"distantObjects": "Low", "decoObjects": "Low", "detailScattering": "Low"},
    "all_low": LOW,
    "window_small": "small_window",
    # Steve's RigA settings after "Load best VR performance" (13:20) and DLSS Ultra Performance (include/evr/recommended_graphics.hpp)
    "steve_preset": {"preset": "Custom", "shadows": "Low", "contactShadows": "Disabled", "reflections": "Balance", "water": "Balance",
                     "fog": "Medium", "ssao": "Disabled", "distantObjects": "Medium", "decoObjects": "Medium", "detailScattering": "Medium",
                     "voxelMeshQuality": "Low", "tessellation": "Medium", "pointLightShadows": "Low", "textureAnisotropy": "High",
                     "models": "Balance", "dynamicGi": "High", "dlss": "UltraPerformance"},
}


def small_window(text):
    """the game's own window 640 x 360, windowed: the flat view it still partly renders every frame is sized from it"""
    import json
    j = json.loads(text)
    g = j["graphics"]
    g["windowMode"] = "Windowed"
    g["windowSize"] = {"x": 640, "y": 360}
    g["forceWindowClientSizeResolution"] = {"x": 640, "y": 360}
    return json.dumps(j, indent="	")


def apply(text, changes):
    if isinstance(changes, str):
        return globals()[changes](text)
    for k, v in changes.items():
        text, n = re.subn(r'("%s"\s*:\s*")[^"]*(")' % k, r"\g<1>%s\g<2>" % v, text)
        if not n:
            raise SystemExit("no key " + k)
    return text


def main():
    out, scale = sys.argv[1], sys.argv[2]
    names = sys.argv[3:] or list(VARIANTS)
    os.makedirs(out, exist_ok=True)
    original = open(SETTINGS, encoding="utf-8").read()
    ini = open(f.INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", ini)
    text = re.sub(r"(?m)^EyeWarp=\d", "EyeWarp=2", text)
    text = re.sub(r"(?m)^RenderScale=[\d.]+", "RenderScale=%s" % scale, text)
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=2\n"
    summary = []
    try:
        for name in names:
            open(f.INI, "w", encoding="utf-8").write(text)   # every start: the mod saves Stereo when it is switched live
            open(SETTINGS, "w", encoding="utf-8").write(apply(original, VARIANTS[name]))
            report = ["### %s %s" % (name, VARIANTS[name])]
            for attempt in range(2):
                if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                    break
                f.lab("stop")
                time.sleep(8)
            else:
                summary.append("%s: to_game failed" % name)
                continue
            f.lab("pad", "b:100 wait:1500")
            time.sleep(20)
            pc.measure("native", 20, report)
            pc.request("stereo=1")
            time.sleep(8)
            pc.measure("alternate", 20, report)
            pc.request("stereo=0")
            time.sleep(3)
            f.lab("stop")
            time.sleep(5)
            print("\n".join(report), flush=True)
            open(os.path.join(out, "settings_perf_%s.txt" % scale), "a", encoding="utf-8").write("\n".join(report) + "\n")
            heads = [l for l in report if l.startswith("==")]
            summary.append("%-18s %s" % (name, " | ".join(h.replace("== ", "") for h in heads)))
    finally:
        f.lab("stop")
        time.sleep(3)
        open(SETTINGS, "w", encoding="utf-8").write(original)
        open(f.INI, "w", encoding="utf-8").write(ini)
    print("\n".join(summary))


if __name__ == "__main__":
    main()
