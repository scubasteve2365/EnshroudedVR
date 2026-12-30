"""Stage B prototype 2: windowed unique search plus neighbour consensus, scored on real code addresses only.

    py -3.12 -I proto_map.py <repo> <rev_known> <exe_known> <rev_other> <exe_other>
"""
import sys, importlib.util, os
spec = importlib.util.spec_from_file_location("pm", os.path.join(os.path.dirname(__file__), "proto_match_lib.py"))
pm = importlib.util.module_from_spec(spec); spec.loader.exec_module(pm)
repo, rev_k, exe_k, rev_o, exe_o = sys.argv[1:6]
K, ks, ke = pm.load(exe_k); O, os_, oe = pm.load(exe_o)
pairs = pm.pairs(repo, rev_k, rev_o, ks, ke, os_, oe)
# real code addresses: moved by the port, or same place with the same 16 bytes in both
real = {a: b for a, b in pairs.items() if a != b or K[a:a + 16] == O[b:b + 16]}
W = 0x200000
anchors = {}
strong = set()
for a in sorted(real):
    sig, mask = pm.signature(K, a, 40)
    if sum(mask) < 16: continue
    lo, hi = max(os_, a - W), min(oe, a + W)
    hits = pm.find_all(O, lo, hi + 40, sig, mask)
    if len(hits) != 1:
        g = pm.find_all(O, os_, oe, sig, mask)
        if len(g) != 1: continue
        hits = g
    anchors[a] = hits[0] - a
    if len(pm.find_all(O, os_, oe, sig, mask)) == 1 and sum(mask) >= 32: strong.add(a)
# consensus: keep an anchor when a neighbour within 64 KB has the same delta
keys = sorted(anchors); keep = {}
for i, a in enumerate(keys):
    d = anchors[a]
    near = [anchors[keys[j]] for j in (i - 1, i + 1) if 0 <= j < len(keys) and abs(keys[j] - a) < 0x10000]
    if d in near or (a in strong and not near): keep[a] = d
kk = sorted(keep)
import bisect
def translate(a):
    if a in keep: return a + keep[a], "anchor"
    i = bisect.bisect_right(kk, a)
    lo = keep[kk[i - 1]] if i > 0 else None; hi = keep[kk[i]] if i < len(kk) else None
    if lo is not None and lo == hi: return a + lo, "between"
    return None, "unsure"
right = wrong = unsure = 0; bad = []
for a, b in real.items():
    t, how = translate(a)
    if t is None: unsure += 1
    elif t == b: right += 1
    else: wrong += 1; bad.append((hex(a), hex(b), hex(t), how))
print(f"real code addresses {len(real)}: right {right}, wrong {wrong}, left unsure {unsure}; anchors {len(anchors)} kept {len(keep)}")
for x in bad[:20]: print("WRONG", x)
if os.environ.get("SHOW_UNSURE"):
    for a, b in sorted(real.items()):
        if translate(a)[1] == "unsure":
            sig, mask = pm.signature(K, a, 40)
            print("UNSURE", hex(a), hex(b), "masked", sum(mask), "in-anchors" if a in anchors else "")
