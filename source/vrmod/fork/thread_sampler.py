"""Sampling profiler for one thread of the running game, without admin rights (2026-11-13, performance work).
Suspends the thread about 1000 times a second, reads its instruction pointer and the return addresses on its stack (a plain
scan of the first 512 bytes above RSP for addresses inside loaded modules: approximate, but enough to say which module the
time is spent in and which module called it), and counts per module. Used by perf_cpu.py (PERF_SAMPLE=1).

    from thread_sampler import sample; text = sample(pid, tid, seconds)
"""
import ctypes
import ctypes.wintypes as wt
import time
from collections import Counter

k32 = ctypes.windll.kernel32
psapi = ctypes.windll.psapi
k32.OpenThread.restype = wt.HANDLE
k32.OpenProcess.restype = wt.HANDLE
psapi.EnumProcessModulesEx.argtypes = [ctypes.c_void_p, ctypes.c_void_p, wt.DWORD, ctypes.POINTER(wt.DWORD), wt.DWORD]
psapi.GetModuleBaseNameW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_wchar_p, wt.DWORD]
psapi.GetModuleInformation.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, wt.DWORD]
k32.SuspendThread.argtypes = [ctypes.c_void_p]
k32.SuspendThread.restype = wt.DWORD
k32.ResumeThread.argtypes = [ctypes.c_void_p]
k32.GetThreadContext.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
k32.ReadProcessMemory.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
k32.CloseHandle.argtypes = [ctypes.c_void_p]
THREAD_ALL = 0x0002 | 0x0008 | 0x0040   # suspend/resume, get context, query information
PROCESS_READ = 0x0010 | 0x0400           # vm read, query information
CONTEXT_AMD64 = 0x00100000
SYSTEM = {"ntdll.dll", "kernelbase.dll", "kernel32.dll", "win32u.dll", "msvcp140.dll", "vcruntime140.dll", "ucrtbase.dll"}
CONTEXT_CONTROL = CONTEXT_AMD64 | 0x1
CONTEXT_INTEGER = CONTEXT_AMD64 | 0x2


class M128(ctypes.Structure):
    _fields_ = [("lo", ctypes.c_uint64), ("hi", ctypes.c_int64)]


class CONTEXT(ctypes.Structure):
    _fields_ = [("P1Home", ctypes.c_uint64), ("P2Home", ctypes.c_uint64), ("P3Home", ctypes.c_uint64),
                ("P4Home", ctypes.c_uint64), ("P5Home", ctypes.c_uint64), ("P6Home", ctypes.c_uint64),
                ("ContextFlags", wt.DWORD), ("MxCsr", wt.DWORD),
                ("SegCs", wt.WORD), ("SegDs", wt.WORD), ("SegEs", wt.WORD), ("SegFs", wt.WORD), ("SegGs", wt.WORD), ("SegSs", wt.WORD),
                ("EFlags", wt.DWORD),
                ("Dr0", ctypes.c_uint64), ("Dr1", ctypes.c_uint64), ("Dr2", ctypes.c_uint64), ("Dr3", ctypes.c_uint64),
                ("Dr6", ctypes.c_uint64), ("Dr7", ctypes.c_uint64),
                ("Rax", ctypes.c_uint64), ("Rcx", ctypes.c_uint64), ("Rdx", ctypes.c_uint64), ("Rbx", ctypes.c_uint64),
                ("Rsp", ctypes.c_uint64), ("Rbp", ctypes.c_uint64), ("Rsi", ctypes.c_uint64), ("Rdi", ctypes.c_uint64),
                ("R8", ctypes.c_uint64), ("R9", ctypes.c_uint64), ("R10", ctypes.c_uint64), ("R11", ctypes.c_uint64),
                ("R12", ctypes.c_uint64), ("R13", ctypes.c_uint64), ("R14", ctypes.c_uint64), ("R15", ctypes.c_uint64),
                ("Rip", ctypes.c_uint64),
                ("FltSave", ctypes.c_byte * 512),
                ("VectorRegister", M128 * 26), ("VectorControl", ctypes.c_uint64),
                ("DebugControl", ctypes.c_uint64), ("LastBranchToRip", ctypes.c_uint64), ("LastBranchFromRip", ctypes.c_uint64),
                ("LastExceptionToRip", ctypes.c_uint64), ("LastExceptionFromRip", ctypes.c_uint64)]


class MODULEINFO(ctypes.Structure):
    _fields_ = [("base", ctypes.c_void_p), ("size", wt.DWORD), ("entry", ctypes.c_void_p)]


def modules(hproc):
    arr = (wt.HMODULE * 2048)()
    need = wt.DWORD()
    psapi.EnumProcessModulesEx(hproc, arr, ctypes.sizeof(arr), ctypes.byref(need), 3)
    out = []
    for i in range(need.value // ctypes.sizeof(wt.HMODULE)):
        name = ctypes.create_unicode_buffer(260)
        psapi.GetModuleBaseNameW(hproc, arr[i], name, 260)
        mi = MODULEINFO()
        psapi.GetModuleInformation(hproc, arr[i], ctypes.byref(mi), ctypes.sizeof(mi))
        out.append((mi.base or 0, (mi.base or 0) + mi.size, name.value))
    out.sort()
    return out


def which(mods, a):
    lo, hi = 0, len(mods) - 1
    while lo <= hi:
        mid = (lo + hi) // 2
        b, e, n = mods[mid]
        if a < b:
            hi = mid - 1
        elif a >= e:
            lo = mid + 1
        else:
            return n
    return None


def sample(pid, tid, seconds, rate=1000):
    hp = k32.OpenProcess(PROCESS_READ, False, pid)
    ht = k32.OpenThread(THREAD_ALL, False, tid)
    if not hp or not ht:
        return "sampler: cannot open thread %d" % tid
    mods = modules(hp)
    buf = ctypes.c_buffer(16 + ctypes.sizeof(CONTEXT))
    off = (16 - ctypes.addressof(buf) % 16) % 16
    ctx = CONTEXT.from_buffer(buf, off)
    stack = (ctypes.c_uint64 * 64)()
    got = ctypes.c_size_t()
    leaf, caller, pair, waits = Counter(), Counter(), Counter(), Counter()
    n = 0
    end = time.perf_counter() + seconds
    while time.perf_counter() < end:
        if k32.SuspendThread(ht) == 0xFFFFFFFF:
            break
        ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER
        ok = k32.GetThreadContext(ht, ctypes.byref(ctx))
        rip, rsp = ctx.Rip, ctx.Rsp
        read = ok and k32.ReadProcessMemory(hp, ctypes.c_void_p(rsp), stack, ctypes.sizeof(stack), ctypes.byref(got))
        k32.ResumeThread(ht)
        if not ok:
            continue
        n += 1
        m = which(mods, rip) or "?"
        leaf[m] += 1
        # the first return address on the stack that lies in another module: who called into this one
        if read:
            for v in stack:
                c = which(mods, v)
                if c and c != m:
                    caller[c] += 1
                    pair["%s <- %s" % (m, c)] += 1
                    break
            # for time in Windows itself (waits, locks): the first module on the stack that is not Windows' own
            if m.lower() in SYSTEM:
                for v in stack:
                    c = which(mods, v)
                    if c and c.lower() not in SYSTEM:
                        waits[c] += 1
                        break
        time.sleep(1.0 / rate)
    k32.CloseHandle(ht)
    k32.CloseHandle(hp)
    if not n:
        return "sampler: no samples"
    lines = ["   samples %d over %.0f s; where the thread is (leaf module):" % (n, seconds)]
    lines += ["     %5.1f %%  %s" % (100.0 * c / n, k) for k, c in leaf.most_common(12)]
    lines.append("   leaf <- first caller in another module:")
    lines += ["     %5.1f %%  %s" % (100.0 * c / n, k) for k, c in pair.most_common(15)]
    lines.append("   time in Windows and the C/C++ runtime, by the first other module on the stack (who waited or locked):")
    lines += ["     %5.1f %%  %s" % (100.0 * c / n, k) for k, c in waits.most_common(8)]
    return "\n".join(lines)
