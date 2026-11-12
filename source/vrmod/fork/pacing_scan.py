"""Static search of enshrouded.exe for the game's own frame pacing (TECHNIQUES.md "Windows, aspect and game settings"). Read only.

Finds float and double constants that look like tick lengths or rates (60, 1/60, 16.67, 33.3, 8.33, 4.17, 12.5 and the
like) in the read-only data, then every RIP-relative operand in .text that points at one, and disassembles each site.
Also lists strings about VSync, frame caps and time scale.

    py -3.12 -I pacing_scan.py <enshrouded.exe> [out.txt]
"""
import struct
import sys
import numpy as np
import pefile
import capstone

exe = sys.argv[1]
out = open(sys.argv[2], "w", encoding="utf-8") if len(sys.argv) > 2 else sys.stdout
pe = pefile.PE(exe, fast_load=True)
base = pe.OPTIONAL_HEADER.ImageBase
data = pe.__data__
secs = {s.Name.rstrip(b"\0").decode(): s for s in pe.sections}
text = secs[".text"]
tb = data[text.PointerToRawData:text.PointerToRawData + text.SizeOfRawData]

VALUES = {
    "60": 60.0, "1/60": 1 / 60, "16.67 ms": 16.6666667, "30": 30.0, "1/30": 1 / 30, "33.33 ms": 33.3333333,
    "120": 120.0, "1/120": 1 / 120, "8.33 ms": 8.3333333, "240": 240.0, "1/240": 1 / 240, "4.17 ms": 4.1666667,
    "12.5": 12.5, "0.0125": 0.0125, "1/144": 1 / 144, "144": 144.0, "1/90": 1 / 90, "1/72": 1 / 72, "0.1 s max step": 0.1,
    "0.25 s max step": 0.25, "0.05": 0.05,
}
consts = {}  # rva -> (name, kind)
for sname in (".rdata", ".data"):
    s = secs.get(sname)
    if not s:
        continue
    raw = data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]
    for name, v in VALUES.items():
        for kind, fmt, tol in (("f32", "<f", 1e-6), ("f64", "<d", 1e-12)):
            pat = struct.pack(fmt, v)
            i = raw.find(pat)
            n = 0
            while i != -1 and n < 50:
                if i % (4 if kind == "f32" else 8) == 0:
                    consts[s.VirtualAddress + i] = (name, kind)
                i = raw.find(pat, i + 1)
                n += 1

# Every 4-byte window of .text read as a RIP-relative displacement; keep those that land on a constant.
arr = np.frombuffer(tb[: len(tb) // 4 * 4 + 0], dtype=np.uint8)
disp = np.lib.stride_tricks.sliding_window_view(np.frombuffer(tb, dtype=np.uint8), 4)
disp = disp[:, 0].astype(np.int64) | (disp[:, 1].astype(np.int64) << 8) | (disp[:, 2].astype(np.int64) << 16) | (disp[:, 3].astype(np.int64) << 24)
disp = np.where(disp >= 2**31, disp - 2**32, disp)
pos = np.arange(len(disp), dtype=np.int64)
cands = {}
keys = np.array(sorted(consts), dtype=np.int64)
for extra in (4, 5, 8):   # displacement followed by 0, 1 or 4 immediate bytes
    target = text.VirtualAddress + pos + extra + disp
    hit = np.isin(target, keys)
    for p in np.nonzero(hit)[0]:
        cands.setdefault(int(target[p]), []).append(int(p))

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
counts = {}
lines = []
for rva, sites in sorted(cands.items()):
    name, kind = consts[rva]
    for p in sites:
        # find an instruction that starts before p and whose operand is that constant
        for back in range(2, 11):
            st = p - back
            if st < 0:
                continue
            ins = next(md.disasm(tb[st:st + 16], base + text.VirtualAddress + st), None)
            if ins and ins.size == back + 4 + (len(ins.bytes) - back - 4) and st + ins.size > p and "rip" in ins.op_str:
                tgt = ins.address + ins.size + int.from_bytes(tb[p:p + 4], "little", signed=True)
                if tgt - base == rva:
                    counts[name] = counts.get(name, 0) + 1
                    lines.append(f"{name:16s} {kind} const 0x{base + rva:x}  site 0x{ins.address:x}  {ins.mnemonic} {ins.op_str}")
                    break
print("Constants found (rva count):", len(consts), file=out)
print("Instruction sites per value:", dict(sorted(counts.items(), key=lambda x: -x[1])), file=out)
for l in lines:
    print(l, file=out)

import re
strs = set()
for m in re.finditer(rb"[ -~]{5,80}", data):
    s = m.group(0).decode()
    if re.search(r"(?i)vsync|frameLimit|fpsCap|frame_?cap|targetFrame|timeScale|time_scale|fixedStep|fixed_?dt|maxDelta|deltaTime|frameRate|tickRate|simulationRate|refresh ?rate", s):
        strs.add(s)
print("\nStrings:", file=out)
for s in sorted(strs)[:200]:
    print("  ", s, file=out)
