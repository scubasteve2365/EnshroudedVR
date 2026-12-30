"""Where a minidump crashed: exception code, address, module + RVA, and the access address. Stack words that point into
modules too (a rough call stack).   py -3.12 -I dump_where.py <file.dmp>"""
import struct, sys
d = open(sys.argv[1], "rb").read()
sig, ver, n, dirrva = struct.unpack_from("<IIII", d, 0)
streams = {}
for i in range(n):
    t, size, rva = struct.unpack_from("<III", d, dirrva + 12 * i); streams.setdefault(t, (size, rva))
def s16(rva):
    ln = struct.unpack_from("<I", d, rva)[0]; return d[rva + 4:rva + 4 + ln].decode("utf-16le")
mods = []
size, rva = streams[4]; cnt = struct.unpack_from("<I", d, rva)[0]
for i in range(cnt):
    o = rva + 4 + 108 * i
    base, sz = struct.unpack_from("<QI", d, o); name = s16(struct.unpack_from("<I", d, o + 20)[0])
    mods.append((base, sz, name.split("\\")[-1]))
def where(a):
    for b, s, nme in mods:
        if b <= a < b + s: return f"{nme}+0x{a-b:x}"
    return None
size, rva = streams[6]
tid = struct.unpack_from("<I", d, rva)[0]
code, flags, rec, addr, np_ = struct.unpack_from("<IIQQI", d, rva + 8)
params = struct.unpack_from("<15Q", d, rva + 8 + 32)
ctx_size, ctx_rva = struct.unpack_from("<II", d, rva + 8 + 152)
print(f"thread {tid} code 0x{code:x} at 0x{addr:x} = {where(addr)}  params {[hex(p) for p in params[:np_]]}")
rsp = struct.unpack_from("<Q", d, ctx_rva + 0x98)[0]; rip = struct.unpack_from("<Q", d, ctx_rva + 0xf8)[0]
regs = ["rax","rcx","rdx","rbx","rsp","rbp","rsi","rdi","r8","r9","r10","r11","r12","r13","r14","r15"]
print("rip", hex(rip), where(rip)); print(" ".join(f"{r}={struct.unpack_from('<Q', d, ctx_rva + 0x78 + 8*i)[0]:x}" for i, r in enumerate(regs)))
# stack memory from the memory list (stream 5 or 9)
def mem(addr, ln):
    if 9 in streams:
        size, rva = streams[9]; cnt, base_rva = struct.unpack_from("<QQ", d, rva); off = base_rva
        for i in range(cnt):
            start, sz = struct.unpack_from("<QQ", d, rva + 16 + 16 * i)
            if start <= addr < start + sz: return d[off + addr - start: off + addr - start + ln]
            off += sz
    if 5 in streams:
        size, rva = streams[5]; cnt = struct.unpack_from("<I", d, rva)[0]
        for i in range(cnt):
            start, sz, mrva = struct.unpack_from("<QII", d, rva + 4 + 16 * i)
            if start <= addr < start + sz: return d[mrva + addr - start: mrva + addr - start + ln]
    return b""
st = mem(rsp, 0x2000)
print("stack:")
k = 0
for i in range(0, len(st) - 7, 8):
    v = struct.unpack_from("<Q", st, i)[0]; w = where(v)
    if w and (w.startswith("enshrouded") or "evr" in w): print(f"  rsp+0x{i:x}: {w}"); k += 1
    if k > 25: break
