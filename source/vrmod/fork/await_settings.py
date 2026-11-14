"""Which game setting takes the world's detail owner away (2026-11-14: Steve's world View has wrapper flags 0xea705bf, without
the world bit 0x40 momotori's world detection asks for; RigB's has 0xee727ff). One start per variant of the game's
local_settings.json (put back after): start, load the lab world, wait, then read await_world.log's last line.

    py -3.12 -W ignore await_settings.py <variant name> ...    (names: key=value,key=value)
"""
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import flicker_test as f

SETTINGS = os.path.expandvars(r"%USERPROFILE%\Saved Games\keen games\Enshrouded\local_settings.json")
AWAIT = os.path.join(f.LOGS, "await_world.log")


def apply(text, pairs):
    for k, v in pairs:
        if v in ("true", "false"):
            text, n = re.subn(r'("%s"\s*:\s*)(true|false)' % k, r"\g<1>%s" % v, text)
            if not n:
                raise SystemExit("no key " + k)
            continue
        text, n = re.subn(r'("%s"\s*:\s*")[^"]*(")' % k, r"\g<1>%s\g<2>" % v, text)
        if not n:
            raise SystemExit("no key " + k)
    return text


def main():
    original = open(SETTINGS, encoding="utf-8").read()
    try:
        for spec in sys.argv[1:]:
            pairs = [p.split("=", 1) for p in spec.split(",")]
            open(SETTINGS, "w", encoding="utf-8").write(apply(original, pairs))
            r = subprocess.run(["py", "-3.12", "-W", "ignore", f.TO_GAME, "200"], capture_output=True, text=True)
            time.sleep(3)
            last = [l for l in open(AWAIT, encoding="utf-8", errors="replace") if "render calls" in l][-1:] if os.path.exists(AWAIT) else []
            print("%-45s to_game %s | %s" % (spec, "VR running" if r.returncode == 0 else "no VR", last[0].strip()[:200] if last else "no await log"), flush=True)
            f.lab("stop")
            time.sleep(6)
    finally:
        f.lab("stop")
        time.sleep(3)
        open(SETTINGS, "w", encoding="utf-8").write(original)


if __name__ == "__main__":
    main()
