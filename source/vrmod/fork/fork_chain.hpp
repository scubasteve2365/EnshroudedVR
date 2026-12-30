#pragma once
// Fork (scubasteve2365) 2026-12-27: another mod's dinput8.dll keeps working beside
// ours. The installer renames it to dinput8_chain.dll; the game's DirectInput8Create then goes to that one, which goes on to
// Windows' own. Only that exact name is taken. A copy of this mod under that name (it would start the mod twice) is refused.
#include <windows.h>
#include <string>
#include <vector>

namespace evr::fork::chain {

// Our loader and momotori's both hold this wide text; no other dinput8.dll has a reason to.
inline bool isThisMod(const std::vector<char>& bytes) {
    static const wchar_t mark[] = L"EnshroudedVR";
    const std::string all(bytes.begin(), bytes.end());
    return all.find(std::string(reinterpret_cast<const char*>(mark), sizeof mark - sizeof(wchar_t))) != std::string::npos;
}

// Returns the chained library, or null with the reason in note (empty: there is none).
inline HMODULE load(const std::wstring& gameFolder, std::string& note) {
    const std::wstring path = gameFolder + L"\\dinput8_chain.dll";
    const HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return nullptr;
    LARGE_INTEGER size{};
    std::vector<char> bytes;
    DWORD got = 0;
    if (GetFileSizeEx(f, &size) && size.QuadPart > 0 && size.QuadPart < 256ll * 1024 * 1024) {
        bytes.resize(size_t(size.QuadPart));
        if (!ReadFile(f, bytes.data(), DWORD(bytes.size()), &got, nullptr)) got = 0;
    }
    CloseHandle(f);
    if (!got || got != bytes.size()) { note = "dinput8_chain.dll could not be read, left out"; return nullptr; }
    if (isThisMod(bytes)) { note = "dinput8_chain.dll is a copy of this mod, left out"; return nullptr; }
    const HMODULE library = LoadLibraryW(path.c_str());
    if (!library) { note = "dinput8_chain.dll could not be loaded (error " + std::to_string(GetLastError()) + ")"; return nullptr; }
    if (!GetProcAddress(library, "DirectInput8Create")) { note = "dinput8_chain.dll loaded, but has no DirectInput8Create; the game gets Windows' own"; return nullptr; }
    note = "dinput8_chain.dll loaded (another mod's), the game's input goes through it";
    return library;
}

}  // namespace evr::fork::chain
