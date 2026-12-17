#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

struct AutoLootConfig {
    bool enabled = true;
    bool collectWeapon = true;
    bool collectArmor = true;
    bool collectHealSmall = false;
    bool collectHealBig = false;
};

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
        p[0] = 0x83; p[1] = 0xBF; p[2] = 0xC0; p[3] = 0x00; p[4] = 0x00; p[5] = 0x00; p[6] = itemType;
        p += 7;
        p[0] = 0x0F; p[1] = 0x84;
        p += 2;
        return emitRel32(collectAddr);
    };
    if (cfg.collectWeapon    && !emitAutoCollectType(0)) return false;
    if (cfg.collectArmor     && !emitAutoCollectType(1)) return false;
    if (cfg.collectHealSmall && !emitAutoCollectType(2)) return false;
    if (cfg.collectHealBig   && !emitAutoCollectType(3)) return false;
    if (remaining() < 14) return false;
    p[0] = 0x0F; p[1] = 0x2F; p[2] = 0xC1; p += 3;
    p[0] = 0x0F; p[1] = 0x86; p += 2;
    if (!emitRel32(skipAddr)) return false;
    p[0] = 0xE9; p += 1;
    if (!emitRel32(collectAddr)) return false;
    if (outWritten) *outWritten = static_cast<size_t>(p - cave);
    return true;
}

// Execute the actual generated x64 code cave with mock Item struct and real xmm0/xmm1!
// Wrapper ABI: int __fastcall RunTest(void* fakeItem (rcx), float radiusSq (xmm1), float distSq (xmm2))
static bool RunCpuExecutionTest() {
    uint8_t* page = static_cast<uint8_t*>(
        VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
    if (!page) return false;

    // Layout inside page:
    //   +0x000: wrapper function (sets rdi = rcx, xmm0 = xmm1, xmm1 = xmm2, jumps to cave)
    //   +0x100: collectTarget -> mov eax, 1; pop rdi; ret
    //   +0x120: skipTarget    -> xor eax, eax; pop rdi; ret
    //   +0x200: generated code cave
    uint8_t* wrapper = page + 0x000;
    uint8_t* collectTarget = page + 0x100;
    uint8_t* skipTarget = page + 0x120;
    uint8_t* cave = page + 0x200;

    // collectTarget: mov eax, 1; pop rdi; ret
    uint8_t collectCode[] = { 0xB8, 0x01, 0x00, 0x00, 0x00, 0x5F, 0xC3 };
    memcpy(collectTarget, collectCode, sizeof(collectCode));

    // skipTarget: xor eax, eax; pop rdi; ret
    uint8_t skipCode[] = { 0x31, 0xC0, 0x5F, 0xC3 };
    memcpy(skipTarget, skipCode, sizeof(skipCode));

    // wrapper:
    //   57          push rdi
    //   48 89 CF    mov  rdi, rcx
    //   0F 28 C1    movaps xmm0, xmm1   (radiusSq)
    //   0F 28 CA    movaps xmm1, xmm2   (distSq)
    //   E9 rel32    jmp  cave
    uint8_t* w = wrapper;
    *w++ = 0x57;
    *w++ = 0x48; *w++ = 0x89; *w++ = 0xCF;
    *w++ = 0x0F; *w++ = 0x28; *w++ = 0xC1;
    *w++ = 0x0F; *w++ = 0x28; *w++ = 0xCA;
    *w++ = 0xE9;
    int32_t relToCave = static_cast<int32_t>(cave - (w + 4));
    memcpy(w, &relToCave, 4);

    AutoLootConfig cfg{};
    cfg.collectWeapon = true;
    cfg.collectArmor = true;
    cfg.collectHealSmall = false;
    cfg.collectHealBig = false;

    size_t caveSize = 0;
    if (!BuildCodeCave(cave, 0x200, reinterpret_cast<uintptr_t>(collectTarget),
                       reinterpret_cast<uintptr_t>(skipTarget), cfg, &caveSize)) {
        printf("FAIL: BuildCodeCave returned false\n");
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), page, 0x1000);

    using TestFn = int(__fastcall*)(void* item, float radiusSq, float distSq);
    auto fn = reinterpret_cast<TestFn>(wrapper);

    struct TestCase {
        uint32_t itemType;
        const char* name;
        float radiusSq;
        float distSq;
        int expected;
    };

    TestCase cases[] = {
        { 0, "Weapon (far 10000m)",     9.0f, 100000000.0f, 1 },
        { 0, "Weapon (near 1m)",        9.0f, 1.0f,         1 },
        { 1, "Armor (far 10000m)",      9.0f, 100000000.0f, 1 },
        { 1, "Armor (near 1m)",         9.0f, 1.0f,         1 },
        { 2, "HealSmall (far 100m)",    9.0f, 10000.0f,     0 },
        { 2, "HealSmall (edge 3m)",     9.0f, 9.0f,         0 },
        { 2, "HealSmall (near 2m)",     9.0f, 4.0f,         1 },
        { 3, "HealBig (far 100m)",      9.0f, 10000.0f,     0 },
        { 3, "HealBig (near 1m)",       9.0f, 1.0f,         1 },
        { 4, "UnknownType (far 100m)",  9.0f, 10000.0f,     0 },
        { 4, "UnknownType (near 1m)",   9.0f, 1.0f,         1 },
    };

    alignas(16) uint8_t fakeItem[0x100] = {};
    bool allPass = true;
    for (const auto& tc : cases) {
        memcpy(fakeItem + 0xC0, &tc.itemType, sizeof(uint32_t));
        int got = fn(fakeItem, tc.radiusSq, tc.distSq);
        bool pass = (got == tc.expected);
        printf("[%s] %-24s -> got=%d expected=%d\n", pass ? "PASS" : "FAIL", tc.name, got, tc.expected);
        if (!pass) allPass = false;
    }

    VirtualFree(page, 0, MEM_RELEASE);
    return allPass;
}

int main() {
    printf("=== Running x64 Code Cave Execution Tests ===\n");
    if (!RunCpuExecutionTest()) {
        printf("TESTS FAILED!\n");
        return 1;
    }
    printf("ALL TESTS PASSED!\n");
    return 0;
}
