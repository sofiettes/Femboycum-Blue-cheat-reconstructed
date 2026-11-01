#include "HookFn.h"

static void FixRels(PVOID Address, PVOID Trampoline)
{
    BYTE* og = static_cast<BYTE*>(Address);
    INT32 absolute = 0;

    switch (*og)
    {
    case 0xE8:
    case 0xE9:
        absolute = reinterpret_cast<INT32>(og) +
            *reinterpret_cast<INT32*>(og + 1) + 5;

        *reinterpret_cast<INT32*>(
            static_cast<BYTE*>(Trampoline) + 1
            ) = absolute - reinterpret_cast<INT32>(Trampoline) - 5;
        break;

    case 0x0F:
        if (og[1] >= 0x80 && og[1] < 0x90)
        {
            absolute = reinterpret_cast<INT32>(og) +
                *reinterpret_cast<INT32*>(og + 2) + 6;

            *reinterpret_cast<INT32*>(
                static_cast<BYTE*>(Trampoline) + 2
                ) = absolute - reinterpret_cast<INT32>(Trampoline) - 6;
        }
        break;

    default:
        break;
    }
}

NTSTATUS HookFn(
    void* Dst,
    void* Src,
    SIZE_T NopBytes,
    void** TrampOut,
    size_t TrampOffset)
{
    NTSTATUS status = STATUS_SUCCESS;

    INT32 rel32 =
        static_cast<INT32>(
            static_cast<BYTE*>(Src) -
            static_cast<BYTE*>(Dst) - 5
            );

    DWORD OldProto = 0;
    SIZE_T regsize = 5 + NopBytes;

    PVOID baseaddr = Dst;
    SIZE_T localRegSize = regsize;

    status = NtProtectVirtualMemory(
        NtCurrentProcess(),
        &baseaddr,
        &localRegSize,
        PAGE_EXECUTE_READWRITE,
        &OldProto
    );

    if (!NT_SUCCESS(status))
        goto fail;

    if (TrampOut)
    {
        PVOID pTramp = nullptr;

        size_t tramp_copy_size = regsize - TrampOffset;
        SIZE_T TrampSizeLocal = tramp_copy_size + 5;

        status = NtAllocateVirtualMemory(
            NtCurrentProcess(),
            &pTramp,
            0,
            &TrampSizeLocal,
            MEM_RESERVE | MEM_COMMIT,
            PAGE_EXECUTE_READWRITE
        );

        if (!NT_SUCCESS(status))
            goto fail;

        memcpy(
            pTramp,
            static_cast<char*>(Dst) + TrampOffset,
            tramp_copy_size
        );

        FixRels(
            static_cast<char*>(Dst) + TrampOffset,
            pTramp
        );

        *(static_cast<BYTE*>(pTramp) + tramp_copy_size) =
            static_cast<BYTE>(0xE9);

        *reinterpret_cast<INT32*>(
            static_cast<BYTE*>(pTramp) + tramp_copy_size + 1
            ) =
            static_cast<INT32>(
                static_cast<BYTE*>(Dst) + regsize -
                (static_cast<BYTE*>(pTramp) + tramp_copy_size) - 5
                );

        *TrampOut = pTramp;
    }

    *static_cast<BYTE*>(Dst) = static_cast<BYTE>(0xE9);

    *reinterpret_cast<INT32*>(
        static_cast<BYTE*>(Dst) + 1
        ) = rel32;

    if (NopBytes)
        memset(
            static_cast<char*>(Dst) + 5,
            0x90,
            NopBytes
        );

    status = NtProtectVirtualMemory(
        NtCurrentProcess(),
        &baseaddr,
        &regsize,
        OldProto,
        &OldProto
    );

    if (NT_SUCCESS(status))
    {
        status = NtFlushInstructionCache(
            NtCurrentProcess(),
            Dst,
            regsize
        );
    }

fail:
    return status;
}