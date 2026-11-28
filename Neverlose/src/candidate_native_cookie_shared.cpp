#include "fc/candidate_native_cookie.hpp"
#include "fc/candidate_native_fp.hpp"
#include <bit>
#ifndef FC_COOKIE_SHARED_TRACE
#define FC_COOKIE_SHARED_TRACE(va,cpu,flags) ((void)0)
#endif
namespace fc {
void check_candidate_cookie_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){
    (void)cpu.primitive_context(call);
    if(cpu.reg(CandidateNativeRegister::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("cookie entry ESP differs from issued CALL");
    FC_COOKIE_SHARED_TRACE(0x41DA7C5Cu,cpu,flags);
    const std::uint32_t left=cpu.reg(CandidateNativeRegister::Ecx).read();
    const auto bytes=cpu.storage().read_bytes(0x42262700u,4);
    if(bytes.size()!=4)throw UnsupportedCandidateNativeAbiPath("cookie short current global word");
    std::uint32_t right=0;for(unsigned n=0;n<4;++n)right|=std::uint32_t(bytes[n])<<(n*8u);
    const std::uint32_t out=left-right;
    const std::uint32_t value=(left<right?1u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u)|
        ((left^right^out)&0x10u)|(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|
        (((left^right)&(left^out)&0x80000000u)?0x800u:0u);
    flags.apply({0x8D5u,value,0});
    FC_COOKIE_SHARED_TRACE(0x41DA7C62u,cpu,flags);
    if(flags.read(0x40u)==0){
        FC_COOKIE_SHARED_TRACE(0x41DA7C65u,cpu,flags);
        throw UnsupportedCandidateNativeAbiPath("cookie comparison reaches nonreturning failure runtime");
    }
    FC_COOKIE_SHARED_TRACE(0x41DA7C64u,cpu,flags);
    cpu.return_from_closed(call.return_eip,0);
}
}
