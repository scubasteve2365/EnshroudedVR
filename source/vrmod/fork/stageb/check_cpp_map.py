"""Stage B: the C++ code map (code_map_check.exe) against a verified port. Real code addresses only.
    py -3.12 -I check_cpp_map.py <repo> <rev_known> <exe_known> <rev_other> <exe_other> <code_map_check.exe>
"""
import sys, os, subprocess, importlib.util
spec = importlib.util.spec_from_file_location("pm", os.path.join(os.path.dirname(__file__), "proto_match_lib.py"))
pm = importlib.util.module_from_spec(spec); spec.loader.exec_module(pm)
repo, rk, ek, ro, eo, tool = sys.argv[1:7]
K, ks, ke = pm.load(ek); O, os_, oe = pm.load(eo)
pairs = pm.pairs(repo, rk, ro, ks, ke, os_, oe)
real = {a: b for a, b in pairs.items() if a != b or K[a:a + 16] == O[b:b + 16]}
out = subprocess.run([tool, eo] + [f"{a:x}" for a in sorted(real)], capture_output=True, text=True).stdout.split("\n")
print(out[0])
import collections
vals = collections.Counter(l.split()[1] for l in out[1:] if l.strip())
nowhere = int(vals.most_common(1)[0][0], 16) if vals and vals.most_common(1)[0][1] > 3 else None
right = wrong = unsure = 0; bad = []
for l in out[1:]:
    if not l.strip(): continue
    a, t = (int(x, 16) for x in l.split())
    if t == nowhere:
        unsure += 1
        if os.environ.get('SHOW'): print('UNSURE', hex(a), hex(real[a]))
    elif t == real[a]: right += 1
    else: wrong += 1; bad.append((hex(a), hex(real[a]), hex(t), K[a:a+16] == O[real[a]:real[a]+16]))
print(f"real code addresses {len(real)}: forward right {right}, wrong {wrong}, unsure (feature stays off) {unsure}")
for b in bad[:30]: print("WRONG known", b[0], "truth", b[1], "map", b[2], "same-bytes" if b[3] else "")
