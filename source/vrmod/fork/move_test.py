"""Alternate eye under movement (2026-11-13), camera idle movement off. One start per method (EyeWarp 2 or 3): native
standing, native turning (right stick held at a steady 0.3 while 48 frames are captured), then Alternate eye (live, by
request file) standing and turning. Native's own scores while turning are the yardstick (motion raises them anyway).

    py -3.12 -W ignore move_test.py <evidence folder> <method 2|3>
"""
import os
import re
import subprocess
import sys
import time

os.environ.setdefault("FLICKER_N", "48")
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f

LAB = r"C:\VRLab\tools\lab.py"


def request(text):
    nx = os.path.join(f.newest_start(), "native-xr")
    with open(os.path.join(nx, "fork-set.request"), "w") as fh:
        fh.write(text + chr(10))
    time.sleep(4)


def turning(tag, out, seconds=8):
    p = subprocess.Popen(["py", "-3.12", "-W", "ignore", LAB, "EnshroudedVR", "pad", "rs:0.3,0:%d" % (seconds * 1000)],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(1.5)
    fr, kinds = f.capture(tag, out)
    p.wait()
    time.sleep(1)
    return fr, kinds


def main():
    out, method = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    original = open(f.INI, encoding="utf-8", errors="replace").read()
    text = re.sub(r"(?m)^AlternateEyes=\d", "AlternateEyes=0", original)
    text = re.sub(r"(?m)^EyeWarp=\d", "EyeWarp=%s" % method, text)
    text = text.rstrip("\n") + "\n\n[Environment]\nEVR_EYE_WARP=%s\n" % method
    open(f.INI, "w", encoding="utf-8").write(text)
    rows = []
    try:
        for attempt in range(2):
            if subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "480"], capture_output=True, text=True).returncode == 0:
                break
            f.lab("stop")
            time.sleep(8)
        else:
            sys.exit("to_game failed twice")
        f.lab("pad", "b:100 wait:1500")
        time.sleep(15)
        fr, k = f.capture("native_still", out); rows.append(("native_still", f.score(fr, k), k))
        fr, k = turning("native_turn", out); rows.append(("native_turn", f.score(fr, k), k))
        request("stereo=1")
        time.sleep(6)
        fr, k = f.capture("alt_still", out); rows.append(("alt%s_still" % method, f.score(fr, k), k))
        fr, k = turning("alt_turn", out); rows.append(("alt%s_turn" % method, f.score(fr, k), k))
        request("stereo=0")
        for tag, s, k in rows:
            print(tag, "".join(k)[:6], "step %.2f flip %.2f bright %.2f" % s if s else "none", flush=True)
    finally:
        f.lab("stop")
        time.sleep(3)
        open(f.INI, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
