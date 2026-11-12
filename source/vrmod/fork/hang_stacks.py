"""Where every thread of a hung process is waiting (read only: each thread is suspended for a moment, its RIP and the words
of its stack read, then resumed; no debugger). Each stack word that points into a loaded module is listed as module+rva;
for evr_diagnostic.dll and evr_hooks*.dll the linker maps (CMake /MAP, build/*.map) name the function.

    py -3.12 -W ignore hang_stacks.py <pid or exe name> [output.txt] [--words 4096]
"""
import bisect
import ctypes
import ctypes.wintypes as w
import glob
import os
import re
import sys

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
TH32CS_SNAPTHREAD, TH32CS_SNAPMODULE, TH32CS_SNAPMODULE32, TH32CS_SNAPPROCESS = 0x4, 0x8, 0x10, 0x2
PROCESS_ALL = 0x0400 | 0x0010   # query information, vm read
THREAD_ALL = 0x0002 | 0x0008 | 0x0010 | 0x0040   # suspend/resume, get context, query information
CONTEXT_CONTROL, CONTEXT_INTEGER = 0x100001, 0x100002
MAPS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "build")


class THREADENTRY32(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("cntUsage", w.DWORD), ("th32ThreadID", w.DWORD), ("th32OwnerProcessID", w.DWORD),
                ("tpBasePri", w.LONG), ("tpDeltaPri", w.LONG), ("dwFlags", w.DWORD)]


class MODULEENTRY32W(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("th32ModuleID", w.DWORD), ("th32ProcessID", w.DWORD), ("GlblcntUsage", w.DWORD),
                ("ProccntUsage", w.DWORD), ("modBaseAddr", ctypes.c_void_p), ("modBaseSize", w.DWORD), ("hModule", w.HMODULE),
                ("szModule", ctypes.c_wchar * 256), ("szExePath", ctypes.c_wchar * 260)]


class PROCESSENTRY32W(ctypes.Structure):
    _fields_ = [("dwSize", w.DWORD), ("cntUsage", w.DWORD), ("th32ProcessID", w.DWORD), ("th32DefaultHeapID", ctypes.c_void_p),
                ("th32ModuleID", w.DWORD), ("cntThreads", w.DWORD), ("th32ParentProcessID", w.DWORD), ("pcPriClassBase", w.LONG),
                ("dwFlags", w.DWORD), ("szExeFile", ctypes.c_wchar * 260)]


k32.CreateToolhelp32Snapshot.restype = w.HANDLE
k32.OpenProcess.restype = w.HANDLE
k32.OpenThread.restype = w.HANDLE


def find_pid(name):
    snap = k32.CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
    e = PROCESSENTRY32W(); e.dwSize = ctypes.sizeof(e)
    ok = k32.Process32FirstW(snap, ctypes.byref(e))
    while ok:
        if e.szExeFile.lower() == name.lower():
            k32.CloseHandle(snap)
            return e.th32ProcessID
        ok = k32.Process32NextW(snap, ctypes.byref(e))
    k32.CloseHandle(snap)
    return 0


def modules(pid):
    snap = k32.CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid)
    e = MODULEENTRY32W(); e.dwSize = ctypes.sizeof(e)
    out = []
    ok = k32.Module32FirstW(snap, ctypes.byref(e))
    while ok:
        out.append((e.modBaseAddr, e.modBaseSize, e.szModule))
        ok = k32.Module32NextW(snap, ctypes.byref(e))
    k32.CloseHandle(snap)
    return sorted(out)


def threads(pid):
    snap = k32.CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0)
    e = THREADENTRY32(); e.dwSize = ctypes.sizeof(e)
    out = []
    ok = k32.Thread32First(snap, ctypes.byref(e))
    while ok:
        if e.th32OwnerProcessID == pid:
            out.append(e.th32ThreadID)
        ok = k32.Thread32Next(snap, ctypes.byref(e))
    k32.CloseHandle(snap)
    return out


def load_maps():
    """{dll name lower: (sorted rvas, names)} from MSVC /MAP files: 'Publics by Value' lines."""
    maps = {}
    for path in glob.glob(os.path.join(MAPS, "**", "*.map"), recursive=True):
        rvas, names = [], []
        base = 0x180000000
        for line in open(path, encoding="utf-8", errors="replace"):
            m = re.match(r"\s*Preferred load address is ([0-9a-fA-F]+)", line)
            if m:
                base = int(m.group(1), 16)
            m = re.match(r"\s*[0-9a-fA-F]{4}:[0-9a-fA-F]{8}\s+(\S+)\s+([0-9a-fA-F]{16})\s", line)
            if m:
                va = int(m.group(2), 16)
                if va >= base:
                    rvas.append(va - base); names.append(m.group(1))
        if rvas:
            order = sorted(range(len(rvas)), key=lambda i: rvas[i])
            dll = os.path.splitext(os.path.basename(path))[0].lower()
            maps[dll] = ([rvas[i] for i in order], [names[i] for i in order])
    return maps


def name_of(maps, module, rva):
    key = module.lower().split(".")[0]
    if key.startswith("evr_hooks"):
        key = "evr_view_resource_probe"
    if key not in maps:
        return ""
    rvas, names = maps[key]
    i = bisect.bisect_right(rvas, rva) - 1
    return f" {names[i]}+0x{rva - rvas[i]:x}" if i >= 0 else ""


def main():
    target = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("--") else None
    words = int(sys.argv[sys.argv.index("--words") + 1]) if "--words" in sys.argv else 4096
    pid = int(target) if target.isdigit() else find_pid(target)
    if not pid:
        sys.exit("no such process")
    mods = modules(pid)
    starts = [m[0] for m in mods]
    maps = load_maps()

    def where(addr):
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0 and addr < mods[i][0] + mods[i][1]:
            rva = addr - mods[i][0]
            return f"{mods[i][2]}+0x{rva:x}{name_of(maps, mods[i][2], rva)}"
        return None

    proc = k32.OpenProcess(PROCESS_ALL, False, pid)
    lines = [f"pid {pid}, {len(mods)} modules, maps for {sorted(maps)}"]
    raw = ctypes.create_string_buffer(1232 + 16)
    ctx_addr = (ctypes.addressof(raw) + 15) & ~15
    for tid in threads(pid):
        th = k32.OpenThread(THREAD_ALL, False, tid)
        if not th:
            continue
        ctypes.memset(ctx_addr, 0, 1232)
        ctypes.c_uint32.from_address(ctx_addr + 0x30).value = CONTEXT_CONTROL | CONTEXT_INTEGER
        stack = b""
        k32.SuspendThread(th)
        try:
            if k32.GetThreadContext(th, ctypes.c_void_p(ctx_addr)):
                rsp = ctypes.c_uint64.from_address(ctx_addr + 0x98).value
                rip = ctypes.c_uint64.from_address(ctx_addr + 0xF8).value
                buf = ctypes.create_string_buffer(words * 8)
                got = ctypes.c_size_t(0)
                k32.ReadProcessMemory(proc, ctypes.c_void_p(rsp), buf, words * 8, ctypes.byref(got))
                stack = buf.raw[:got.value]
            else:
                rip = rsp = 0
        finally:
            k32.ResumeThread(th)
            k32.CloseHandle(th)
        frames = []
        for i in range(0, len(stack) - 7, 8):
            v = int.from_bytes(stack[i:i + 8], "little")
            p = where(v)
            if p and not p.lower().startswith("ntdll") or (p and len(frames) < 3):
                frames.append(f"    +0x{i:x} {p}")
            if len(frames) >= 40:
                break
        lines.append(f"thread {tid}: rip {where(rip) or hex(rip)}")
        lines.extend(frames)
    k32.CloseHandle(proc)
    text = "\n".join(lines)
    if out:
        open(out, "w", encoding="utf-8").write(text + "\n")
    print(text)


if __name__ == "__main__":
    main()
