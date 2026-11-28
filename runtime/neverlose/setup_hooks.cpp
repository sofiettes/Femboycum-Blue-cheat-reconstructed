#define WIN32_NO_STATUS
#include <winsock2.h>
#include <Windows.h>

#undef WIN32_NO_STATUS
#include <ntstatus.h>

#include "neverlose.h"
#include "HookFn.h"
#include "neverlosesdk.hpp"
#include "internal_fixes.h"
#include <cstdint>
#include <cstring>

volatile bool g_menu_initialized = false;

static void set_nl_logo(const char* name)
{
    constexpr size_t MAXLEN = 16;

    char buffer[MAXLEN] = {};

    size_t len = strlen(name);
    if (len > MAXLEN)
        len = MAXLEN;

    memcpy(buffer, name, len);

    auto* buff = reinterpret_cast<uint32_t*>(buffer);

    *reinterpret_cast<uint32_t*>(0x4160555E) = buff[0] ^ 0xD7E76FF9;
    *reinterpret_cast<uint32_t*>(0x41605558) = buff[1] ^ 0xBA5A7287;
    *reinterpret_cast<uint32_t*>(0x41605576) = buff[2] ^ 0x2D725D76;
    *reinterpret_cast<uint32_t*>(0x41605570) = buff[3] ^ 0x4066CCAE;
}

// The native Clan Tag toggle still controls when this call is reached.
static void __cdecl set_branded_clan_tag(const char*)
{
    using SetClanTag = void(__cdecl*)(const char*);
    reinterpret_cast<SetClanTag>(0x415936C0)("neverlose");
}

static bool set_clan_tag_branding()
{
    auto* call = reinterpret_cast<unsigned char*>(0x414DD9CC);
    constexpr unsigned char expected[] = { 0xE8, 0xEF, 0x5C, 0x0B, 0x00 };
    if (std::memcmp(call, expected, sizeof(expected)) != 0)
        return false;

    DWORD protection = 0;
    if (!VirtualProtect(call, sizeof(expected), PAGE_EXECUTE_READWRITE, &protection))
        return false;
    const auto displacement = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&set_branded_clan_tag))
        - static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(call + sizeof(expected)));
    std::memcpy(call + 1, &displacement, sizeof(displacement));
    FlushInstructionCache(GetCurrentProcess(), call, sizeof(expected));
    DWORD ignored = 0;
    VirtualProtect(call, sizeof(expected), protection, &ignored);
    return true;
}

HMODULE WaitForSingleModule(const char* module_name)
{
    HMODULE mod = nullptr;

    while (!mod)
    {
        mod = GetModuleHandleA(module_name);
        Sleep(0);
    }

    return mod;
}

void WSAAPI ProceedGetAddrInfo(
    PVOID retaddr,
    PCSTR* ppNodeName,
    PCSTR* ppServiceName)
{
    PVOID pBase = nullptr;

    if (RtlPcToFileHeader(retaddr, &pBase) == reinterpret_cast<PVOID>(0x412A0000))
    {
        *ppNodeName = "127.0.0.1";
        *ppServiceName = "30030";
    }
}

void* getaddr_tram = nullptr;

INT __declspec(naked) WSAAPI hkgetaddrinfo(
    PCSTR pNodeName,
    PCSTR pServiceName,
    const ADDRINFOA* pHints,
    PADDRINFOA* ppResult)
{
    __asm
    {
        push ebp
        mov ebp, esp

        lea eax, [ebp + 12]
        push eax

        lea eax, [ebp + 8]
        push eax

        push[ebp + 4]
        call ProceedGetAddrInfo

        mov esp, ebp
        pop ebp

        push ebp
        mov ebp, esp
        jmp getaddr_tram
    }
}

void* term_tramp = nullptr;

NTSTATUS NTAPI hkterm(HANDLE hProc, NTSTATUS st)
{
    PVOID pBase = nullptr;

    if (hProc == NtCurrentProcess() &&
        RtlPcToFileHeader(_ReturnAddress(), &pBase) == reinterpret_cast<PVOID>(0x412A0000))
    {
        return STATUS_SUCCESS;
    }

    return reinterpret_cast<decltype(&NtTerminateProcess)>(term_tramp)(hProc, st);
}

void* exit_tramp = nullptr;

void hkexit(int)
{
    return;
}

void __fastcall performmenu(neverlosesdk::gui::Menu& menu)
{
    g_menu_initialized = true;
    menu.IsOpen = !menu.IsOpen;

    if (!menu.IsOpen)
    {
        auto config_entry =
            reinterpret_cast<PDWORD>(*reinterpret_cast<DWORD*>(0x425006F0));

        if (config_entry)
        {
            if (config_entry[39] == static_cast<DWORD>(-1))
                config_entry[39] = config_entry[38];

            reinterpret_cast<void(__thiscall*)(PDWORD)>(0x4153DFD0)(config_entry);
        }
    }
}

void neverlose::setup_hooks()
{
    set_nl_logo("NEVERLOSE");
    if (!set_clan_tag_branding())
        OutputDebugStringA("Neverlose: supplied-core clan-tag branding check failed.\n");

    HMODULE ws2 = WaitForSingleModule("ws2_32.dll");
    FARPROC getaddrinfo = GetProcAddress(ws2, "getaddrinfo");

    getaddr_tram = reinterpret_cast<PBYTE>(getaddrinfo) + 5;
    HookFn(getaddrinfo, hkgetaddrinfo, 0);

    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    FARPROC ntterm = GetProcAddress(ntdll, "NtTerminateProcess");

    HookFn(ntterm, hkterm, 0, &term_tramp);
    HookFn(reinterpret_cast<PVOID>(0x42026080), hkexit, 0, &exit_tramp);

    HookFn(reinterpret_cast<PVOID>(0x415E9086), performmenu, 0);
    HookFn(reinterpret_cast<PVOID>(0x41609C80), performmenu, 0);

    HMODULE cl = GetModuleHandleA("client.dll");
    if (cl)
    {
        apply_client_patches(cl);
    }
}
