// The build of enshrouded.exe the mod's fixed addresses belong to (2026-10-16: the 1.0 update moved every address;
// until then the three numbers were written into ten files). The loader, the layer and the hooks compare the loaded
// image's PE header with these and stand aside when it is another build ("Off: this version of the game is not the one
// the mod was made for"). A new build: tools/match_functions.py maps the hooks' addresses, then these change.
#pragma once
#include <cstdint>
#include <cstring>
#include <windows.h>
#include <evr/code_map.hpp>   // fork Stage B
namespace evr::gameBuild {
// fork (scubasteve2365) 0.1.50: Enshrouded, Steam build 27410447 (2026-12-15, game update of December 15); SHA-256 of enshrouded.exe
// 189a2b130a91ebcd87a5735c48e54ec6f6e29f8c91db6d49c3fece672add8478. Ported by the fork (momotori had no port yet): the addresses
// carried from 27234833 with tools/shift_rematch.py --keep ffffff 1000000.
// Before it, fork 0.1.47: Enshrouded, Steam build 27234833 (2026-12-10, game update of December 9); SHA-256 of enshrouded.exe
// 598f0973a2bc5752f0e9ce1f70a5fccbe1387f9b9a0a19100b8aa80dabdf21d6. Addresses carried from 27093864 with momotori's 0.9.34 port
// commit 550732d (his port of the same exe, applied line by line onto the fork's files).
// Before it, fork 0.1.45: Enshrouded, Steam build 27093864 (2026-12-03, Hotfix 1.0.2.3); SHA-256 of enshrouded.exe
// 12360f808cd3116e4169269e7f8ffd012cdb37ed38956c8dbfebf3bc0bb4bc33. Addresses carried from 27063612 with momotori's 0.9.29 map
// (his port of the same exe) and tools/shift_rematch.py where his map has none.
// Before it, fork 0.1.44: Enshrouded, Steam build 27063612 (2026-12-01, after 27054636 the same morning); SHA-256 of
// enshrouded.exe 20f1d447dffba3f027295ce8923296305b3ca7cd3db7e582c6030b958c306e9d. Ported by the fork itself (momotori had not
// released one yet): the addresses carried from 26430625 with tools/match_functions.py + apply_rematch.py, ten patterns and
// offsets fixed by hand. Old executables are kept outside this repository.
// Before it: Enshrouded, Steam build 26430625 (2026-11-05 00:19, a small update after build 26320373); SHA-256 of enshrouded.exe
// 5d9ef2f140b8ed49e30dbee655841b89d08baec20f799a1817e171a18a850c77 (a copy in vrmod/output/exe-backups/5d9ef2f1-20261105-build26430625/;
// the addresses carried from build 26320373 by tools/shift_rematch.py).
constexpr uint32_t timeDateStamp=1797334255u;   // IMAGE_FILE_HEADER.TimeDateStamp (27234833: 1796740897; 27093864: 1796228141)
constexpr uint32_t sizeOfImage=44310528u;       // IMAGE_OPTIONAL_HEADER64.SizeOfImage (0x2a42000; 27234833: 0x2a7c000)
constexpr const char* sha256Prefix="189a2b130a91";   // 27234833: 598f0973a2bc; 27093864: 12360f808cd3
// Build 26320373 (2026-11-02 19:44, SHA-256 0403981fd2e8...): TimeDateStamp 1793351710, SizeOfImage 44302336. Its executable
// is kept in vrmod/output/exe-backups/0403981f-20261102-build26320373/.
// Build 26082781 (2026-10-21 19:21, SHA-256 d64966e23b1a...): TimeDateStamp 1792507660, SizeOfImage 44163072. Its executable
// is kept in vrmod/output/exe-backups/d64966e2-20261021-build26082781/.
// Build 25988036 (2026-10-16 23:56, a hotfix after 1.0.0.1, SHA-256 82e5020a8736...): TimeDateStamp 1792148057, SizeOfImage
// 44146688. Its executable is kept in vrmod/output/exe-backups/82e5020a-20261017-build25988036/.
// Hotfix 1.0.0.1 (Steam build 25966634, 2026-10-16 09:33, SHA-256 4d6d43ea4a91...): TimeDateStamp 1792083981, SizeOfImage
// 44142592. Its executable is kept in vrmod/output/exe-backups/4d6d43ea-20261016-hotfix-1.0.0.1/.
// 1.0 (Steam build 25936191, 2026-10-16 morning, SHA-256 b331a6d037c5...): TimeDateStamp 1791978644, SizeOfImage 44142592.
// Its executable was replaced by Steam before a copy was kept; its function features are in
// vrmod/output/hook-rematch-20261016-hotfix/cache-b331a6d0.pkl.
// The build before it (June 30 2026, Steam build 23966345, SHA-256 af2f5a1227911d8a...): TimeDateStamp 1782724296,
// SizeOfImage 47869952. Its executable is kept in vrmod/output/exe-backups/af2f5a12-20260630/.
// fork (scubasteve2365) 0.1.44 (headset feedback 2026-12-01: "lets go independent"): the build check is no longer the exe header alone. The
// mod runs when the header is the one above, or when every critical signature below is at its address (a game update that left
// the mod's code untouched). Each hook still checks its own signature at install and stays out alone when it differs.
struct CriticalSignature {uint32_t rva;const char* name;uint8_t bytes[24];uint8_t length;};
inline constexpr CriticalSignature criticalSignatures[]{
    {0x12dd40u,"render",{0x4c,0x89,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x55,0x53,0x56,0x57},24},
    {0x11bbb0u,"eye_projection",{0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x30,0x0f,0x29,0x74,0x24,0x20,0x48,0x8b,0xfa,0x0f,0x28,0xf2,0x48,0x8b,0xd9},24},
    {0x67980u,"clustered_lights",{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xa8,0x68,0xfe,0xff},24},
};
// nullptr when supported; otherwise the reason (for the log).
inline const char* unsupportedReason(const void* module){
    const auto base=static_cast<const uint8_t*>(module);
    if(!base)return "no module";
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0||dos->e_lfanew>4096)return "no PE header";
    const auto nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE)return "no PE header";
    if(nt->FileHeader.TimeDateStamp==timeDateStamp&&nt->OptionalHeader.SizeOfImage==sizeOfImage)return nullptr;
    // fork Stage B (2026-12-13): another exe runs when the code map found enough of the mod's anchors (a hotfix that moved
    // the code) and the critical signatures are where the map moved them (include/evr/code_map.hpp).
    if(module==GetModuleHandleW(nullptr)&&!evr::codeMap::ensure().usable)return "code map: too few anchors found";
    for(const auto& s:criticalSignatures){
        const uintptr_t at=module==GetModuleHandleW(nullptr)?evr::codeMap::forward(s.rva):s.rva;
        if(at+s.length>nt->OptionalHeader.SizeOfImage||std::memcmp(base+at,s.bytes,s.length))return s.name;
    }
    return nullptr;
}
inline bool supported(const void* module){return unsupportedReason(module)==nullptr;}
}
