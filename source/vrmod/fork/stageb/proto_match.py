"""Stage B prototype (fork, 2026-12-13): can the mod find its code addresses in another game build by itself?

Builds a masked byte signature at each code address in the known exe (rel32 branch targets and RIP-relative
displacements wildcarded), then searches the other exe for it and picks the match nearest the expected place.
Compares with a verified port (pairs of addresses aligned by source line between two git revisions).

    py -3.12 -I proto_match.py <repo> <rev_known> <exe_known> <rev_other> <exe_other> [sig_len]
"""
import sys, re, subprocess, bisect
import pefile, capstone
from capstone import x86

repo, rev_k, exe_k, rev_o, exe_o = sys.argv[1:6]
SIG = int(sys.argv[6]) if len(sys.argv) > 6 else 40


def load(p):
    pe = pefile.PE(p, fast_load=True)
    m = pe.get_memory_mapped_image()
    t = [s for s in pe.sections if s.Name.startswith(b".text")][0]
    return m, t.VirtualAddress, t.VirtualAddress + t.Misc_VirtualSize


K, ks, ke = load(exe_k)
O, os_, oe = load(exe_o)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True


def git(*a):
    return subprocess.run(["git", "-c", "core.autocrlf=false", *a], cwd=repo, capture_output=True, text=True,
                          encoding="utf-8", errors="replace").stdout


def literals(rev):
    out = {}
    files = [f for f in git("ls-tree", "-r", "--name-only", rev, "source/vrmod").split("\n")
             if f.endswith((".hpp", ".cpp", ".inl")) and "/tests/" not in f and "/tools/" not in f]
    for f in files:
        for i, l in enumerate(git("show", f"{rev}:{f}").split("\n")):
            c = re.sub(r"/\*.*?\*/", "", l.split("//")[0])
            out[(f, i)] = [int(x, 16) for x in re.findall(r"0x[0-9a-fA-F]{5,8}", c)]
    return out


def signature(img, rva, n):
    """bytes and mask (True = must match) for n bytes of instructions from rva."""
    data = bytes(img[rva:rva + n + 16])
    b, m = bytearray(), []
    for ins in md.disasm(data, rva):
        raw = ins.bytes
        mask = [True] * len(raw)
        try:
            dx = ins.disp_offset
            if dx and ins.disp_size == 4:
                for op in ins.operands:
                    if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_RIP:
                        for j in range(dx, dx + 4): mask[j] = False
            if ins.imm_offset and ins.imm_size == 4 and (ins.group(capstone.CS_GRP_JUMP) or ins.group(capstone.CS_GRP_CALL)):
                for j in range(ins.imm_offset, ins.imm_offset + 4): mask[j] = False
        except Exception:
            pass
        b += raw; m += mask
        if len(b) >= n: break
    return bytes(b), m


def longest_run(m):
    best, cur, start, bs = 0, 0, 0, 0
    for i, v in enumerate(m + [False]):
        if v:
            if cur == 0: start = i
            cur += 1
        else:
            if cur > best: best, bs = cur, start
            cur = 0
    return bs, best


def find_all(img, lo, hi, sig, mask):
    s, n = longest_run(mask)
    needle = sig[s:s + n]
    hits = []
    i = img.find(needle, lo + s, hi)
    while i >= 0:
        st = i - s
        if all((not mk) or img[st + j] == sig[j] for j, mk in enumerate(mask)):
            hits.append(st)
        i = img.find(needle, i + 1, hi)
    return hits


lk, lo = literals(rev_k), literals(rev_o)
pairs = {}
for key, vk in lk.items():
    vo = lo.get(key)
    if vo is None or len(vo) != len(vk): continue
    for a, b in zip(vk, vo):
        if ks <= a < ke and os_ <= b < oe:
            pairs.setdefault(a, set()).add(b)
pairs = {a: next(iter(b)) for a, b in pairs.items() if len(b) == 1}
# drop constants that are not code places in either exe (masks like 0x100000): same value both sides and bytes differ a lot
known = sorted(pairs)
ok = wrong = amb = miss = 0
deltas = []
report = []
for a in known:
    truth = pairs[a]
    sig, mask = signature(K, a, SIG)
    hits = find_all(O, os_, oe, sig, mask)
    if not hits:
        miss += 1; report.append(("MISS", a, truth, 0)); continue
    # expected place: a plus the median delta of the addresses solved so far near a (simple: last good delta)
    exp = a + (deltas[-1] if deltas else 0)
    pick = min(hits, key=lambda h: abs(h - exp))
    if len(hits) > 1: amb += 1
    if pick == truth:
        ok += 1; deltas.append(pick - a)
    else:
        wrong += 1; report.append(("WRONG", a, truth, len(hits), pick))
print(f"addresses {len(known)}  found right {ok}  wrong {wrong}  not found {miss}  (several matches {amb})")
for r in report[:60]:
    print(r[0], hex(r[1]), "truth", hex(r[2]), "hits", r[3], ("pick " + hex(r[4])) if len(r) > 4 else "")
