#include "fc/candidate_history_suppression_native.hpp"
#include <bit>
#ifndef FC_SUPPRESSION_NATIVE_TRACE
#define FC_SUPPRESSION_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
U suppression_word(CandidateNativeAbiState& cpu,U address){
    const auto bytes=cpu.storage().read_bytes(address,4);
    if(bytes.size()!=4)throw UnsupportedCandidateNativeAbiPath("suppression short integer operand");
    U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(n*8);return value;
}
void suppression_test(CandidateNativeConditionState& flags,U value){
    const U known=0x8C5,value_flags=(value==0?0x40u:0u)|(value&0x80000000u?0x80u:0u)|
        (std::popcount(value&0xFFu)%2==0?4u:0u);
    flags.apply({known,value_flags,0x10});
}
}
void candidate_history_suppressed_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateHistorySuppressionNativeEffects& effects){
    (void)cpu.primitive_context(call);
    if(cpu.reg(R::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("suppression entry ESP differs from issued CALL");
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD90u,cpu,fp,flags);
    cpu.define_register(R::Ecx,suppression_word(cpu,0x42508430));
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD96u,cpu,fp,flags);
    suppression_test(flags,cpu.reg(R::Ecx).read());
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD98u,cpu,fp,flags);
    if(flags.read(0x40)!=0){
        FC_SUPPRESSION_NATIVE_TRACE(0x41B8ADA5u,cpu,fp,flags);
        cpu.define_register(R::Eax,0);suppression_test(flags,0);
        FC_SUPPRESSION_NATIVE_TRACE(0x41B8ADA7u,cpu,fp,flags);
        cpu.return_from_closed(call.return_eip,0);return;
    }
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD9Au,cpu,fp,flags);
    cpu.define_register(R::Eax,suppression_word(cpu,cpu.reg(R::Ecx).read()));
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD9Cu,cpu,fp,flags);
    const U table=cpu.reg(R::Eax).read(),target=suppression_word(cpu,table+0x34);
    const auto child=cpu.begin_call(0x41B8AD9C,3);
    CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);
    CandidateNativePrimitiveEntry entry(child,cpu);
    effects.virtual34_from_target(entry,joint.context().entry_fp,table,target);joint.complete();
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8AD9Fu,cpu,fp,flags);
    suppression_test(flags,cpu.reg(R::Eax).read());
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8ADA1u,cpu,fp,flags);
    cpu.reg(R::Eax).write_masked(0xFF,flags.read(0x40)==0?1u:0u);
    FC_SUPPRESSION_NATIVE_TRACE(0x41B8ADA4u,cpu,fp,flags);
    cpu.return_from_closed(call.return_eip,0);
}
}
