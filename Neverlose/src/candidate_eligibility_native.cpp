#include "fc/candidate_eligibility_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <array>
#include <bit>

#ifndef FC_TYPE_SOURCE_TRACE
#define FC_TYPE_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc {
namespace {
using U = std::uint32_t;
using R = CandidateNativeRegister;
U decode(std::span<const std::uint8_t> bytes) {
    if (bytes.size() != 4) throw UnsupportedCandidateNativeAbiPath("native type DWORD extent");
    U value{};
    for (U i=0; i<4; ++i) value |= U(bytes[i]) << (i*8u);
    return value;
}
void stack_word(CandidateNativeAbiState& abi,U address,U value) {
    const std::array<std::uint8_t,4> bytes{static_cast<std::uint8_t>(value),
        static_cast<std::uint8_t>(value>>8),static_cast<std::uint8_t>(value>>16),
        static_cast<std::uint8_t>(value>>24)};
    abi.write_stack_bytes(address,bytes);
}
} // namespace
void candidate_type_object_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
    CandidateEntryStateNativeData& data) {
    (void)abi.primitive_context(call);
    if (abi.reg(R::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("native type ESP differs from issued CALL");
    auto& bp=abi.reg(R::Ebp); auto& bx=abi.reg(R::Ebx);
    auto& di=abi.reg(R::Edi); auto& si=abi.reg(R::Esi);
    auto& sp=abi.reg(R::Esp); auto& ax=abi.reg(R::Eax);
    auto& cx=abi.reg(R::Ecx); auto& dx=abi.reg(R::Edx);
    FC_TYPE_SOURCE_TRACE(0x41B70940u);abi.push_word(bp);
    FC_TYPE_SOURCE_TRACE(0x41B70941u);bp=sp;
    FC_TYPE_SOURCE_TRACE(0x41B70943u);abi.push_word(bx);
    FC_TYPE_SOURCE_TRACE(0x41B70944u);abi.push_word(di);
    FC_TYPE_SOURCE_TRACE(0x41B70945u);abi.push_word(si);
    FC_TYPE_SOURCE_TRACE(0x41B70946u);sp=sp.read()-0x14u;
    FC_TYPE_SOURCE_TRACE(0x41B70949u);si=cx;
    FC_TYPE_SOURCE_TRACE(0x41B7094Bu);stack_word(abi,bp.read()-0x1Cu,sp);
    FC_TYPE_SOURCE_TRACE(0x41B7094Eu);stack_word(abi,bp.read()-0x10u,0xFFFFFFFFu);
    FC_TYPE_SOURCE_TRACE(0x41B70955u);ax=bp.read()-0x18u;
    FC_TYPE_SOURCE_TRACE(0x41B70958u);stack_word(abi,bp.read()-0x14u,0x41B70580u);
    FC_TYPE_SOURCE_TRACE(0x41B7095Fu);cx=abi.exception_chain_head();
    FC_TYPE_SOURCE_TRACE(0x41B70966u);stack_word(abi,bp.read()-0x18u,cx);
    FC_TYPE_SOURCE_TRACE(0x41B70969u);abi.define_exception_chain_head(ax);
    FC_TYPE_SOURCE_TRACE(0x41B7096Fu);ax=decode(abi.storage().read_bytes(0x42515D58u,4));
    FC_TYPE_SOURCE_TRACE(0x41B70974u);cx=decode(abi.storage().read_bytes(0x42518540u,4));
    FC_TYPE_SOURCE_TRACE(0x41B7097Au);dx=data.tls_array_word_for_fs2c_load(0x41B7097Au);
    FC_TYPE_SOURCE_TRACE(0x41B70981u);cx=decode(abi.storage().read_bytes(dx.read()+cx.read()*4u,4));
    FC_TYPE_SOURCE_TRACE(0x41B70984u);const U cached=ax;const U current=decode(abi.storage().read_bytes(cx.read()+8u,4));
    FC_TYPE_SOURCE_TRACE(0x41B7098Au);if(std::bit_cast<std::int32_t>(cached)>std::bit_cast<std::int32_t>(current))
        throw UnsupportedCandidateNativeAbiPath("native type reaches unselected cold initializer");
    FC_TYPE_SOURCE_TRACE(0x41B7098Cu);si=si.read()|1u;
    FC_TYPE_SOURCE_TRACE(0x41B7098Fu);si=si.read()+decode(abi.storage().read_bytes(0x42515CC4u,4));
    FC_TYPE_SOURCE_TRACE(0x41B70995u);ax=decode(abi.read_stack_bytes(bp.read()-0x18u,4));
    FC_TYPE_SOURCE_TRACE(0x41B70998u);abi.define_exception_chain_head(ax);
    FC_TYPE_SOURCE_TRACE(0x41B7099Eu);ax=si;
    FC_TYPE_SOURCE_TRACE(0x41B709A0u);sp=sp.read()+0x14u;
    FC_TYPE_SOURCE_TRACE(0x41B709A3u);si=abi.pop_word();
    FC_TYPE_SOURCE_TRACE(0x41B709A4u);di=abi.pop_word();
    FC_TYPE_SOURCE_TRACE(0x41B709A5u);bx=abi.pop_word();
    FC_TYPE_SOURCE_TRACE(0x41B709A6u);bp=abi.pop_word();
    FC_TYPE_SOURCE_TRACE(0x41B709A7u);abi.return_from_closed(call.return_eip,0);
}
} // namespace fc
