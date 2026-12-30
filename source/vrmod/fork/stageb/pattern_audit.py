"""Stage B: which of the mod's (address, pattern) pairs still match in another game build once the code map has moved
the address. A pattern that breaks only on bytes of a call distance or a RIP-relative offset should wildcard them.

    py -3.12 -I pattern_audit.py <vrmod> <exe_known> <exe_other> <code_map_check.exe>
"""
import os, re, sys, subprocess, pefile
root, ek, eo, tool = sys.argv[1:5]
def load(p):
    pe = pefile.PE(p, fast_load=True); return pe.get_memory_mapped_image()
K, O = load(ek), load(eo)
pairs = []
for sub in ("hooks", "layer"):
    for dp, _, fs in os.walk(os.path.join(root, sub)):
        for f in fs:
            if not f.endswith((".hpp", ".cpp")): continue
            txt = open(os.path.join(dp, f), encoding="utf-8", errors="replace").read()
            for m in re.finditer(r'0x([0-9a-fA-F]{5,8})u?\s*,[^"\n]{0,80}?"([0-9A-Fa-f?]{1,2}(?: [0-9A-Fa-f?]{1,2})+)"', txt):
                pairs.append((f, int(m.group(1), 16), m.group(2)))
            for m in re.finditer(r'rva=0x([0-9a-fA-F]{5,8})[^;]*;[^\n]*?pattern="([0-9A-Fa-f? ]+)"', txt):
                pairs.append((f, int(m.group(1), 16), m.group(2)))
rvas = sorted({p[1] for p in pairs})
out = subprocess.run([tool, eo] + [f"{a:x}" for a in rvas], capture_output=True, text=True).stdout.split("\n")
fw = {int(a, 16): int(b, 16) for a, b in (l.split() for l in out[1:] if l.strip())}
def pat(s): return [None if '?' in t else int(t, 16) for t in s.split()]
bad = 0
for f, a, s in pairs:
    p = pat(s)
    if any(b is not None and K[a + i] != b for i, b in enumerate(p)): continue  # not a pattern of this address
    t = fw.get(a)
    diff = [i for i, b in enumerate(p) if b is not None and (t is None or t + len(p) > len(O) or O[t + i] != b)]
    if diff:
        bad += 1; print(f"{f}: 0x{a:x} -> 0x{t:x}: bytes {diff} differ  pattern \"{s}\"")
print(len(pairs), "pairs,", bad, "break in the other build")
