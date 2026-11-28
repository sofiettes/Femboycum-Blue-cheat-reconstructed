#include "fc/candidate_filter_native.hpp"
#include <array>
#ifndef FC_FILTER_NATIVE_TRACE
#define FC_FILTER_NATIVE_TRACE(va,cpu) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
U filter_word(CandidateNativeAbiState& cpu,U address){
    const auto bytes=cpu.read_stack_bytes(address,4);
    if(bytes.size()!=4)throw UnsupportedCandidateNativeAbiPath("filter short physical formal");
    U out=0;for(U n=0;n<4;++n)out|=U(bytes[n])<<(n*8);return out;
}
void filter_store(CandidateNativeAbiState& cpu,U address,U value){
    std::array<std::uint8_t,4> bytes{};for(U n=0;n<4;++n)bytes[n]=static_cast<std::uint8_t>(value>>(n*8));
    cpu.storage().write_bytes(address,bytes);
}
}
void construct_candidate_filter_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu){
    (void)cpu.primitive_context(call);
    if(cpu.reg(R::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("filter entry ESP differs from issued CALL");
    FC_FILTER_NATIVE_TRACE(0x41B7FCA0u,cpu);cpu.push_word(cpu.reg(R::Esi).read());
    FC_FILTER_NATIVE_TRACE(0x41B7FCA1u,cpu);cpu.reg(R::Eax)=cpu.reg(R::Ecx);
    FC_FILTER_NATIVE_TRACE(0x41B7FCA3u,cpu);cpu.define_register(R::Ecx,filter_word(cpu,cpu.reg(R::Esp).read()+0x10));
    FC_FILTER_NATIVE_TRACE(0x41B7FCA7u,cpu);cpu.define_register(R::Edx,filter_word(cpu,cpu.reg(R::Esp).read()+0xC));
    FC_FILTER_NATIVE_TRACE(0x41B7FCABu,cpu);cpu.define_register(R::Esi,filter_word(cpu,cpu.reg(R::Esp).read()+8));
    FC_FILTER_NATIVE_TRACE(0x41B7FCAFu,cpu);filter_store(cpu,cpu.reg(R::Eax).read(),0x4206D2C4);
    FC_FILTER_NATIVE_TRACE(0x41B7FCB5u,cpu);filter_store(cpu,cpu.reg(R::Eax).read()+4,cpu.reg(R::Esi).read());
    FC_FILTER_NATIVE_TRACE(0x41B7FCB8u,cpu);filter_store(cpu,cpu.reg(R::Eax).read()+8,cpu.reg(R::Edx).read());
    FC_FILTER_NATIVE_TRACE(0x41B7FCBBu,cpu);filter_store(cpu,cpu.reg(R::Eax).read()+0xC,cpu.reg(R::Ecx).read());
    FC_FILTER_NATIVE_TRACE(0x41B7FCBEu,cpu);cpu.define_register(R::Esi,cpu.pop_word());
    FC_FILTER_NATIVE_TRACE(0x41B7FCBFu,cpu);cpu.return_from_closed(call.return_eip,0xC);
}
}
