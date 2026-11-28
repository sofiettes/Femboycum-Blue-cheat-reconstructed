#include "fc/candidate_context_shared_native.hpp"
#include <bit>
#ifndef FC_HISTORY_CONTEXT_SHARED_TRACE
#define FC_HISTORY_CONTEXT_SHARED_TRACE(va,cpu,flags) ((void)0)
#endif
namespace fc {
void candidate_context_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu, CandidateNativeConditionState& flags) {
    using U = std::uint32_t;
    using R = CandidateNativeRegister;
    (void)cpu.primitive_context(call);
    if (cpu.reg(R::Esp).read() != call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("shared context entry ESP differs from issued CALL");
    const auto word = [&](U address, bool stack) {
        const auto bytes = stack ? cpu.read_stack_bytes(address, 4) : cpu.storage().read_bytes(address, 4);
        if (bytes.size() != 4)
            throw UnsupportedCandidateNativeAbiPath("shared context short current DWORD");
        U value = 0;
        for (U n = 0; n < 4; ++n) value |= U(bytes[n]) << (n * 8);
        return value;
    };
    FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B20u,cpu,flags);
    cpu.define_register(R::Ecx, word(cpu.reg(R::Esp).read() + 4, true));
    FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B24u,cpu,flags);
    cpu.define_register(R::Eax, 0);
    flags.apply({0x8C5, 0x44, 0x10});
    FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B26u,cpu,flags);
    const U a = cpu.reg(R::Ecx).read(), b = 64, out = a - b;
    flags.apply({0x8D5, (a < b ? 1u : 0u) | (out == 0 ? 0x40u : 0u)
        | ((out & 0x80000000u) ? 0x80u : 0u) | ((a ^ b ^ out) & 0x10u)
        | ((((a ^ b) & (a ^ out) & 0x80000000u) != 0) ? 0x800u : 0u)
        | ((std::popcount(out & 0xFFu) % 2 == 0) ? 4u : 0u), 0});
    FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B29u,cpu,flags);
    if (flags.read(0x41) != 0) {
        FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B2Bu,cpu,flags);
        cpu.define_register(R::Eax, word(0x424F45B0 + a * 4, false));
    }
    FC_HISTORY_CONTEXT_SHARED_TRACE(0x41343B32u,cpu,flags);
    cpu.return_from_closed(call.return_eip, 0);
}
}
