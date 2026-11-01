// millionaire at 19
// :money_mouth:
#include <windows.h>
#include <cstdint>
#include <cstring>

static constexpr uintptr_t CL_PTR_OFF  = 0x59F19C;
static constexpr uintptr_t CL_VIEWENT  = 0x180;
static constexpr uintptr_t CL_SLOT     = 0x184;
static constexpr uintptr_t DRIVER_OFF  = 0xD64B0;
static constexpr uintptr_t DRIVER_GLOB = 0xA;
static constexpr uintptr_t RELEASE_OFF = 0x1D91B0;
static const uint8_t RELEASE_SIG[6]    = {0x56,0x8B,0xF1,0x8D,0x4E,0xF8};
static const uintptr_t ENT_CANDS[2]    = {0x28, 0x2003C};
static const uint32_t  MAX_IDX         = 256;

static uintptr_t g_engine = 0, g_list_global = 0, g_release = 0, g_resume = 0;
static uintptr_t g_nl_lo  = 0, g_nl_hi = 0;

extern "C" int __cdecl should_skip(uint32_t* regs){
    __try {
        uintptr_t thisptr = regs[6];
        uintptr_t caller  = *(uint32_t*)((uintptr_t)regs + 0x24);
        uint32_t list = g_list_global ? *(uint32_t*)g_list_global : 0;
        uint32_t cl   = *(uint32_t*)(g_engine + CL_PTR_OFF);
        if (!list || !cl) return 0;
        uint32_t idx[2] = { *(uint32_t*)(cl + CL_VIEWENT) + 1, *(uint32_t*)(cl + CL_SLOT) + 1 };
        bool local = false;
        for (int i = 0; i < 2 && !local; ++i) {
            uint32_t k = idx[i]; if (k == 0 || k >= MAX_IDX) continue;
            for (int c = 0; c < 2; ++c) {
                uint32_t e = *(uint32_t*)(list + ENT_CANDS[c] + k * 8);
                if (e && (e == thisptr || e == thisptr - 8)) { local = true; break; }
            }
        }
        if (!local) return 0;
        if (caller >= g_nl_lo && caller < g_nl_hi) return 1;
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((void*)caller, &mbi, sizeof(mbi))) return 1;
        if (mbi.Type == MEM_IMAGE) return 0;
        g_nl_lo = (uintptr_t)mbi.BaseAddress; g_nl_hi = g_nl_lo + mbi.RegionSize;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

__declspec(naked) static void release_hook(){
    __asm {
        pushfd
        pushad
        push esp
        call should_skip
        add  esp, 4
        test eax, eax
        jnz  do_skip
        popad
        popfd
        push esi
        mov  esi, ecx
        lea  ecx, [esi-8]
        jmp  dword ptr [g_resume]
    do_skip:
        popad
        popfd
        ret
    }
}

static bool mod_range(const char* name, uintptr_t& lo, uintptr_t& hi){
    HMODULE h = GetModuleHandleA(name); if (!h) return false;
    IMAGE_DOS_HEADER* d = (IMAGE_DOS_HEADER*)h; if (d->e_magic != IMAGE_DOS_SIGNATURE) return false;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)((uint8_t*)h + d->e_lfanew);
    lo = (uintptr_t)h; hi = lo + nt->OptionalHeader.SizeOfImage; return true;
}

static uintptr_t scan(uintptr_t lo, uintptr_t hi, const int* pat, int n){
    const DWORD EX = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    MEMORY_BASIC_INFORMATION mbi; uintptr_t a = lo;
    while (a < hi && VirtualQuery((void*)a, &mbi, sizeof(mbi))){
        uintptr_t rs = (uintptr_t)mbi.BaseAddress, re = rs + mbi.RegionSize; if (re > hi) re = hi;
        if (mbi.State == MEM_COMMIT && (mbi.Protect & EX) && !(mbi.Protect & PAGE_GUARD))
            for (uintptr_t p = (rs < lo ? lo : rs); p + n <= re; ++p){
                int j = 0; for (; j < n; ++j){ if (pat[j] == 0x100) continue; if (*(uint8_t*)(p + j) != (uint8_t)pat[j]) break; }
                if (j == n) return p;
            }
        a = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    }
    return 0;
}

static void resolve_list_global(){
    uintptr_t lo, hi; if (!mod_range("engine.dll", lo, hi)) return;
    const int sig[] = {0x55,0x8B,0xEC,0x51,0x53,0x56,0x8B,0xF1,0x8B,0x0D, 0x100,0x100,0x100,0x100, 0x57,0x56,0x8B,0x01,0xFF,0x10};
    uintptr_t drv = scan(lo, hi, sig, (int)(sizeof(sig) / sizeof(int)));
    if (!drv) drv = g_engine + DRIVER_OFF;
    g_list_global = *(uint32_t*)(drv + DRIVER_GLOB);
}

static bool install_hook(){
    uintptr_t lo, hi; if (!mod_range("client.dll", lo, hi)) return false;
    g_release = lo + RELEASE_OFF; g_resume = g_release + 6;
    if (memcmp((void*)g_release, RELEASE_SIG, 6) != 0) return false;
    uint8_t patch[6];
    patch[0] = 0xE9;
    *(int32_t*)(patch + 1) = (int32_t)((uintptr_t)&release_hook - (g_release + 5));
    patch[5] = 0x90;
    DWORD old; VirtualProtect((void*)g_release, 6, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)g_release, patch, 6);
    VirtualProtect((void*)g_release, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)g_release, 6);
    return true;
}

static DWORD WINAPI worker(LPVOID){
    for (int i = 0; i < 600 && (!GetModuleHandleA("client.dll") || !GetModuleHandleA("engine.dll")); ++i) Sleep(50);
    g_engine = (uintptr_t)GetModuleHandleA("engine.dll");
    if (!g_engine) return 0;
    resolve_list_global();
    install_hook();
    return 0;
}

#include "internal_fixes.h"

void apply_missing_entity_fix(){
    CreateThread(nullptr, 0, worker, nullptr, 0, nullptr);
}