// Carry Dismembered Ped (v1.0.0)
// Standalone ViceHook ASI mod for GTA VI (build 1.0.2.1 / version 0x6AF783D4).
//
// Unlocks the game's native Pick Up / Carry prompt (F) and vanilla carry
// animations on dismembered NPC corpses by bypassing the 0x4C gibs rejection
// inside the engine's proximity-gated interaction eligibility check.
//
// Technical detail (RVA 0x00D0DA6E):
//   0x00D0DA66: call 0x00456DE0           ; FindGibEntry(kGibs, entity)
//   0x00D0DA6B: test rax, rax
//   0x00D0DA6E: je   0x00D0D987           ; 0F 84 13 FF FF FF (original)
//   ...
//   0x00D0DA94: test qword ptr [rax+0x28], 0xFFFFFFFFFFFFEDB7
//   0x00D0DA9C: mov  ebx, 0x4C            ; rejection reason: dismembered
//   0x00D0DAA1: jne  0x00D0D8D2           ; reject pickup
//
// Patching 0x00D0DA6E to `jmp 0x00D0D987; nop` (E9 14 FF FF FF 90) makes the
// eligibility check treat dismembered corpses identically to intact corpses.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>

// Minimal ViceHook C API imports (no external SDK headers required).
extern "C" {
__declspec(dllimport) void     scriptRegister(HMODULE module, void (*main)());
__declspec(dllimport) void     scriptUnregister(HMODULE module);
__declspec(dllimport) void     scriptWait(DWORD ms);
__declspec(dllimport) uint32_t getGameVersion();
__declspec(dllimport) void*    getGameBase();
__declspec(dllimport) void     logLine(const char* utf8);
}

namespace {

constexpr uint32_t  kExpectedGameVersion = 0x6AF783D4u;
constexpr uintptr_t kRvaEligibilityJump  = 0x00D0DA6Eull;

// Original: je 0x00D0D987 (6 bytes)
constexpr uint8_t kOrigBytes[6]  = { 0x0F, 0x84, 0x13, 0xFF, 0xFF, 0xFF };
// Patched:  jmp 0x00D0D987; nop (6 bytes)
constexpr uint8_t kPatchBytes[6] = { 0xE9, 0x14, 0xFF, 0xFF, 0xFF, 0x90 };

uintptr_t g_gameBase    = 0;
bool      g_patchActive = false;

bool safeRead(uintptr_t addr, void* out, size_t len) {
    if (!addr || !out || !len) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<const void*>(addr), &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    const DWORD prot = mbi.Protect & 0xFFu;
    if (prot == PAGE_NOACCESS || (mbi.Protect & PAGE_GUARD)) return false;
    const uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (addr + len > regionEnd) return false;
    std::memcpy(out, reinterpret_cast<const void*>(addr), len);
    return true;
}

bool writeCode(uintptr_t addr, const uint8_t* data, size_t len) {
    void* target = reinterpret_cast<void*>(addr);
    DWORD oldProt = 0, ignored = 0;
    if (!VirtualProtect(target, len, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    std::memcpy(target, data, len);
    FlushInstructionCache(GetCurrentProcess(), target, len);
    VirtualProtect(target, len, oldProt, &ignored);
    return true;
}

void applyPatch() {
    if (g_patchActive) return;

    const uintptr_t base = reinterpret_cast<uintptr_t>(getGameBase());
    if (!base) return;
    g_gameBase = base;

    const uint32_t ver = getGameVersion();
    if (ver != kExpectedGameVersion) {
        char msg[160]{};
        std::snprintf(msg, sizeof(msg),
                      "[CarryDismemberedPed] Unsupported game version 0x%08X (expected 0x%08X); patch skipped.",
                      ver, kExpectedGameVersion);
        logLine(msg);
        return;
    }

    uint8_t cur[sizeof(kOrigBytes)]{};
    const uintptr_t addr = g_gameBase + kRvaEligibilityJump;
    if (!safeRead(addr, cur, sizeof(cur))) {
        logLine("[CarryDismemberedPed] Target address unreadable; patch skipped.");
        return;
    }

    if (std::memcmp(cur, kPatchBytes, sizeof(kPatchBytes)) == 0) {
        logLine("[CarryDismemberedPed] Patch already applied externally.");
        return;
    }

    if (std::memcmp(cur, kOrigBytes, sizeof(kOrigBytes)) != 0) {
        char msg[160]{};
        std::snprintf(msg, sizeof(msg),
                      "[CarryDismemberedPed] Byte mismatch at RVA 0x%08X (%02X %02X %02X %02X %02X %02X); patch skipped.",
                      static_cast<unsigned>(kRvaEligibilityJump),
                      cur[0], cur[1], cur[2], cur[3], cur[4], cur[5]);
        logLine(msg);
        return;
    }

    if (!writeCode(addr, kPatchBytes, sizeof(kPatchBytes))) {
        logLine("[CarryDismemberedPed] VirtualProtect failed; patch not applied.");
        return;
    }

    g_patchActive = true;
    logLine("[CarryDismemberedPed] Native carry unlocked for dismembered peds (RVA 0x00D0DA6E).");
}

void restorePatch() {
    if (!g_patchActive || !g_gameBase) return;
    uint8_t cur[sizeof(kPatchBytes)]{};
    const uintptr_t addr = g_gameBase + kRvaEligibilityJump;
    if (safeRead(addr, cur, sizeof(cur)) &&
        std::memcmp(cur, kPatchBytes, sizeof(kPatchBytes)) == 0) {
        writeCode(addr, kOrigBytes, sizeof(kOrigBytes));
    }
    g_patchActive = false;
}

void scriptMain() {
    while (!getGameBase()) {
        scriptWait(100);
    }

    applyPatch();

    for (;;) {
        scriptWait(5000);
    }
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hInst);
        scriptRegister(hInst, scriptMain);
        break;
    case DLL_PROCESS_DETACH:
        restorePatch();
        scriptUnregister(hInst);
        break;
    default:
        break;
    }
    return TRUE;
}
