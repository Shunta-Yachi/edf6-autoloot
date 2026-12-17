#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

// ============================================================================
// EDFModLoader v1.x Plugin API (EDF6)
// ============================================================================
struct PluginInfo {
    uint32_t infoVersion;
    const char* name;
    uint64_t version;

    static constexpr uint32_t MaxInfoVer = 1;
};

static constexpr uint64_t MakePluginVersion(uint16_t major, uint16_t minor, uint16_t patch, uint16_t build) {
    return (static_cast<uint64_t>(major) << 48) |
           (static_cast<uint64_t>(minor) << 32) |
           (static_cast<uint64_t>(patch) << 16) |
           static_cast<uint64_t>(build);
}

// ============================================================================
// Configuration
// ============================================================================
struct AutoLootConfig {
    bool enabled = true;
    bool collectWeapon = true;     // Item type 0: Weapon (Green crate)
    bool collectArmor = true;      // Item type 1: Armor (Red crate)
    bool collectHealSmall = false; // Item type 2: Small Health (White crate, 15%)
    bool collectHealBig = false;   // Item type 3: Big Health (White crate, 30%)
};

static HMODULE g_selfModule = nullptr;
static FILE* g_logFile = nullptr;

static void LogOpen(const wchar_t* logPath) {
    if (g_logFile) return;
    _wfopen_s(&g_logFile, logPath, L"w");
}

static void LogClose() {
    if (g_logFile) {
        fflush(g_logFile);
        fclose(g_logFile);
        g_logFile = nullptr;
    }
}

static void LogMsg(const char* fmt, ...) {
    if (!g_logFile) return;
    SYSTEMTIME st{};
    GetLocalTime(&st);
    fprintf(g_logFile, "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [EDF6AutoLoot] ",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list args;
    va_start(args, fmt);
    vfprintf(g_logFile, fmt, args);
    va_end(args);
    fprintf(g_logFile, "\n");
    fflush(g_logFile);
}

static std::wstring GetDirectoryOfModule(HMODULE mod) {
    wchar_t path[MAX_PATH] = {};
    if (GetModuleFileNameW(mod, path, MAX_PATH) == 0) {
        return L".";
    }
    wchar_t* slash = wcsrchr(path, L'\\');
    if (slash) *slash = L'\0';
    return std::wstring(path);
}

static AutoLootConfig LoadConfig() {
    AutoLootConfig cfg{};
    std::wstring pluginDir = GetDirectoryOfModule(g_selfModule);
    std::wstring iniPath = pluginDir + L"\\EDF6AutoLoot.ini";

    DWORD attrs = GetFileAttributesW(iniPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        // Fallback: also check game root directory
        std::wstring gameDir = GetDirectoryOfModule(nullptr);
        std::wstring altPath = gameDir + L"\\EDF6AutoLoot.ini";
        if (GetFileAttributesW(altPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
            iniPath = altPath;
            attrs = GetFileAttributesW(iniPath.c_str());
        }
    }

    if (attrs != INVALID_FILE_ATTRIBUTES) {
        cfg.enabled          = GetPrivateProfileIntW(L"AutoLoot", L"Enabled",          1, iniPath.c_str()) != 0;
        cfg.collectWeapon    = GetPrivateProfileIntW(L"AutoLoot", L"CollectWeapon",    1, iniPath.c_str()) != 0;
        cfg.collectArmor     = GetPrivateProfileIntW(L"AutoLoot", L"CollectArmor",     1, iniPath.c_str()) != 0;
        cfg.collectHealSmall = GetPrivateProfileIntW(L"AutoLoot", L"CollectHealSmall", 0, iniPath.c_str()) != 0;
        cfg.collectHealBig   = GetPrivateProfileIntW(L"AutoLoot", L"CollectHealBig",   0, iniPath.c_str()) != 0;
        LogMsg("Loaded config from INI (Enabled=%d, Weapon=%d, Armor=%d, HealSmall=%d, HealBig=%d)",
               cfg.enabled, cfg.collectWeapon, cfg.collectArmor, cfg.collectHealSmall, cfg.collectHealBig);
    } else {
        LogMsg("No EDF6AutoLoot.ini found; using defaults (Weapon=1, Armor=1, HealSmall=0, HealBig=0)");
    }
    return cfg;
}

// ============================================================================
// Pattern Scanner (targets .text section of EDF.dll)
// ============================================================================
static uint8_t* FindPatternInRange(uint8_t* base, size_t size, const int16_t* pattern, size_t patLen, size_t* outMatchCount) {
    uint8_t* firstMatch = nullptr;
    size_t matches = 0;
    if (size < patLen) {
        if (outMatchCount) *outMatchCount = 0;
        return nullptr;
    }
    const size_t limit = size - patLen;
    for (size_t i = 0; i <= limit; ++i) {
        bool ok = true;
        for (size_t j = 0; j < patLen; ++j) {
            if (pattern[j] >= 0 && base[i + j] != static_cast<uint8_t>(pattern[j])) {
                ok = false;
                break;
            }
        }
        if (ok) {
            if (!firstMatch) firstMatch = base + i;
            ++matches;
        }
    }
    if (outMatchCount) *outMatchCount = matches;
    return firstMatch;
}

static bool GetTextSection(HMODULE mod, uint8_t** outBase, size_t* outSize) {
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(mod);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(reinterpret_cast<uint8_t*>(mod) + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (memcmp(sec[i].Name, ".text", 5) == 0) {
            *outBase = reinterpret_cast<uint8_t*>(mod) + sec[i].VirtualAddress;
            *outSize = sec[i].Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

// ============================================================================
// Near Memory Allocator (within +/- 1.5GB so 32-bit rel jumps always reach)
// ============================================================================
static void* AllocNear(uintptr_t target, size_t size) {
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    const uintptr_t gran = si.dwAllocationGranularity ? si.dwAllocationGranularity : 0x10000;
    const uintptr_t maxDelta = 0x60000000ULL; // 1.5 GB (< 2 GB rel32 limit)

    uintptr_t minAddr = (target > maxDelta) ? (target - maxDelta) : gran;
    if (minAddr < reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress)) {
        minAddr = reinterpret_cast<uintptr_t>(si.lpMinimumApplicationAddress);
    }
    uintptr_t maxAddr = target + maxDelta;
    if (maxAddr > reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress)) {
        maxAddr = reinterpret_cast<uintptr_t>(si.lpMaximumApplicationAddress);
    }

    uintptr_t cur = (target + gran - 1) & ~(gran - 1);
    while (cur < maxAddr) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<void*>(cur), &mbi, sizeof(mbi))) break;
        if (mbi.State == MEM_FREE && mbi.RegionSize >= size) {
            uintptr_t candidate = (reinterpret_cast<uintptr_t>(mbi.BaseAddress) + gran - 1) & ~(gran - 1);
            if (candidate + size <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize &&
                candidate < maxAddr) {
                void* p = VirtualAlloc(reinterpret_cast<void*>(candidate), size,
                                       MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
                if (p) return p;
            }
        }
        cur = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        cur = (cur + gran - 1) & ~(gran - 1);
    }

    // Search downwards if upwards failed
    cur = target & ~(gran - 1);
    while (cur > minAddr) {
        if (cur < gran) break;
        cur -= gran;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<void*>(cur), &mbi, sizeof(mbi))) break;
        if (mbi.State == MEM_FREE && mbi.RegionSize >= size) {
            void* p = VirtualAlloc(reinterpret_cast<void*>(cur), size,
                                   MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (p) return p;
        } else {
            uintptr_t base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            if (base <= minAddr) break;
            cur = base & ~(gran - 1);
        }
    }
    return nullptr;
}

// ============================================================================
// Code Cave Builder
//   Target site in EDF.dll (ItemManager::CheckPickup, around EDF.dll+0x2C8B97):
//     0F 2F C1           comiss xmm0, xmm1   ; xmm0 = pickupRadius^2, xmm1 = dist^2
//     0F 86 7E 00 00 00  jbe    skipAddr     ; skip if radius^2 <= dist^2
//   At this point:
//     rdi        = Item*
//     [rdi+0xC0] = uint32_t itemType (0=Weapon, 1=Armor, 2=HealSmall, 3=HealBig)
//     xmm0, xmm1 = pickupRadius^2, dist^2
//   Cave preserves ALL general-purpose & XMM registers and stack untouched.
// ============================================================================
static bool BuildCodeCave(
    uint8_t* cave,
    size_t caveCapacity,
    uintptr_t collectAddr,
    uintptr_t skipAddr,
    const AutoLootConfig& cfg,
    size_t* outWritten)
{
    uint8_t* p = cave;
    auto remaining = [&]() -> size_t { return caveCapacity - static_cast<size_t>(p - cave); };

    auto emitRel32 = [&](uintptr_t dst) -> bool {
        int64_t rel = static_cast<int64_t>(dst) - static_cast<int64_t>(reinterpret_cast<uintptr_t>(p) + 4);
        if (rel < INT32_MIN || rel > INT32_MAX) return false;
        int32_t r32 = static_cast<int32_t>(rel);
        memcpy(p, &r32, 4);
        p += 4;
        return true;
    };

    auto emitAutoCollectType = [&](uint8_t itemType) -> bool {
        if (remaining() < 13) return false;
        // cmp dword ptr [rdi + 0xC0], imm8
        p[0] = 0x83;
        p[1] = 0xBF;
        p[2] = 0xC0;
        p[3] = 0x00;
        p[4] = 0x00;
        p[5] = 0x00;
        p[6] = itemType;
        p += 7;
        // je collectAddr
        p[0] = 0x0F;
        p[1] = 0x84;
        p += 2;
        return emitRel32(collectAddr);
    };

    if (cfg.collectWeapon    && !emitAutoCollectType(0)) return false;
    if (cfg.collectArmor     && !emitAutoCollectType(1)) return false;
    if (cfg.collectHealSmall && !emitAutoCollectType(2)) return false;
    if (cfg.collectHealBig   && !emitAutoCollectType(3)) return false;

    if (remaining() < 14) return false;
    // Original distance comparison for non-auto-collected items (e.g. Health crates):
    // comiss xmm0, xmm1
    p[0] = 0x0F;
    p[1] = 0x2F;
    p[2] = 0xC1;
    p += 3;

    // jbe skipAddr
    p[0] = 0x0F;
    p[1] = 0x86;
    p += 2;
    if (!emitRel32(skipAddr)) return false;

    // jmp collectAddr
    p[0] = 0xE9;
    p += 1;
    if (!emitRel32(collectAddr)) return false;

    if (outWritten) *outWritten = static_cast<size_t>(p - cave);
    return true;
}

static bool InstallAutoLootHook(const AutoLootConfig& cfg) {
    if (!cfg.enabled) {
        LogMsg("AutoLoot is disabled in INI; nothing patched.");
        return true;
    }
    if (!cfg.collectWeapon && !cfg.collectArmor && !cfg.collectHealSmall && !cfg.collectHealBig) {
        LogMsg("All item types disabled in INI; nothing patched.");
        return true;
    }

    HMODULE edfMod = GetModuleHandleW(L"EDF.dll");
    if (!edfMod) {
        LogMsg("ERROR: EDF.dll module not found.");
        return false;
    }

    uint8_t* textBase = nullptr;
    size_t textSize = 0;
    if (!GetTextSection(edfMod, &textBase, &textSize)) {
        LogMsg("ERROR: Failed to locate .text section of EDF.dll.");
        return false;
    }

    // Unique signature inside ItemManager::CheckPickup (EDF.dll+0x2C8B8F):
    //   +00: 0F C6 DB AA           shufps xmm3, xmm3, 0xAA
    //   +04: F3 0F 58 CB           addss  xmm1, xmm3
    //   +08: 0F 2F C1              comiss xmm0, xmm1       <-- patchAddr
    //   +0B: 0F 86 ?? ?? 00 00     jbe    skipAddr
    //   +11: 48 8B 05 ?? ?? ?? ??  mov    rax, [rip+...]
    //   +18: 8B 48 38              mov    ecx, [rax+0x38]
    //   +1B: 83 F9 FF              cmp    ecx, -1
    static constexpr int16_t kPattern[] = {
        0x0F, 0xC6, 0xDB, 0xAA, 0xF3, 0x0F, 0x58, 0xCB,
        0x0F, 0x2F, 0xC1, 0x0F, 0x86,   -1,   -1, 0x00, 0x00,
        0x48, 0x8B, 0x05,   -1,   -1,   -1,   -1,
        0x8B, 0x48, 0x38, 0x83, 0xF9, 0xFF
    };

    size_t matchCount = 0;
    uint8_t* match = FindPatternInRange(textBase, textSize, kPattern, sizeof(kPattern) / sizeof(kPattern[0]), &matchCount);
    if (!match || matchCount != 1) {
        LogMsg("ERROR: Pattern scan failed (matches=%zu). Game version may be unsupported or already patched.", matchCount);
        return false;
    }

    uint8_t* patchSite = match + 8; // 0F 2F C1 0F 86 <rel32> (9 bytes total)
    int32_t origJbeRel = 0;
    memcpy(&origJbeRel, patchSite + 5, 4);

    uintptr_t patchAddr   = reinterpret_cast<uintptr_t>(patchSite);
    uintptr_t collectAddr = patchAddr + 9;
    uintptr_t skipAddr    = static_cast<uintptr_t>(static_cast<int64_t>(collectAddr) + origJbeRel);
    uintptr_t rva         = patchAddr - reinterpret_cast<uintptr_t>(edfMod);

    LogMsg("Found pickup distance check at EDF.dll+0x%llX (collect=+0x%llX, skip=+0x%llX)",
           static_cast<unsigned long long>(rva),
           static_cast<unsigned long long>(collectAddr - reinterpret_cast<uintptr_t>(edfMod)),
           static_cast<unsigned long long>(skipAddr - reinterpret_cast<uintptr_t>(edfMod)));

    uint8_t* cave = static_cast<uint8_t*>(AllocNear(patchAddr, 0x1000));
    if (!cave) {
        LogMsg("ERROR: Failed to allocate executable code cave within +/-1.5GB of patch site.");
        return false;
    }

    size_t caveBytes = 0;
    if (!BuildCodeCave(cave, 0x1000, collectAddr, skipAddr, cfg, &caveBytes)) {
        LogMsg("ERROR: Failed to build code cave (jump out of rel32 range).");
        VirtualFree(cave, 0, MEM_RELEASE);
        return false;
    }

    DWORD dummyProt = 0;
    VirtualProtect(cave, 0x1000, PAGE_EXECUTE_READ, &dummyProt);
    FlushInstructionCache(GetCurrentProcess(), cave, caveBytes);

    int64_t jmpRel64 = static_cast<int64_t>(reinterpret_cast<uintptr_t>(cave)) -
                       static_cast<int64_t>(patchAddr + 5);
    if (jmpRel64 < INT32_MIN || jmpRel64 > INT32_MAX) {
        LogMsg("ERROR: Code cave address out of rel32 jump range.");
        VirtualFree(cave, 0, MEM_RELEASE);
        return false;
    }

    uint8_t detour[9] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90 };
    int32_t jmpRel32 = static_cast<int32_t>(jmpRel64);
    memcpy(detour + 1, &jmpRel32, 4);

    DWORD oldProt = 0;
    if (!VirtualProtect(patchSite, sizeof(detour), PAGE_EXECUTE_READWRITE, &oldProt)) {
        LogMsg("ERROR: VirtualProtect failed (err=%lu).", GetLastError());
        VirtualFree(cave, 0, MEM_RELEASE);
        return false;
    }

    memcpy(patchSite, detour, sizeof(detour));
    VirtualProtect(patchSite, sizeof(detour), oldProt, &dummyProt);
    FlushInstructionCache(GetCurrentProcess(), patchSite, sizeof(detour));

    LogMsg("Hook installed successfully! Code cave at 0x%p (%zu bytes).", cave, caveBytes);
    return true;
}

// ============================================================================
// DLL Entry & EDFModLoader Export
// ============================================================================
extern "C" __declspec(dllexport) bool __fastcall EML6_Load(PluginInfo* pluginInfo) {
    std::wstring gameDir = GetDirectoryOfModule(nullptr);
    std::wstring logPath = gameDir + L"\\EDF6AutoLoot.log";
    LogOpen(logPath.c_str());
    LogMsg("EDF6AutoLoot v1.0.0 initializing...");

    if (pluginInfo) {
        pluginInfo->infoVersion = PluginInfo::MaxInfoVer;
        pluginInfo->name = "EDF6AutoLoot";
        pluginInfo->version = MakePluginVersion(1, 0, 0, 0);
    }

    AutoLootConfig cfg = LoadConfig();
    bool ok = InstallAutoLootHook(cfg);
    LogMsg("Initialization %s.", ok ? "succeeded" : "failed");
    LogClose();
    return ok;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID /*lpReserved*/) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_selfModule = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}
