#include "native_cmpeqps_fixture.hpp"
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using B=fc::CandidateNativeFpBytes;using F=fc::CandidateNativeFpField;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
[[noreturn]]void reject(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
U word(const std::uint8_t* p){U v=0;for(U n=0;n<4;++n)v|=U(p[n])<<(n*8);return v;}
void put(std::uint8_t* p,U v){for(U n=0;n<4;++n)p[n]=std::uint8_t(v>>(n*8));}
B owned(const std::uint8_t* p,U count){B out{};out.size=std::uint8_t(count);for(U n=0;n<count;++n)out.bytes[n]=p[n];return out;}
// No C++/allocation/call or waiting x87 operation between scratch restore and
// complete saved-host restore. Register allocation is fixed in each adapter.
extern "C" __declspec(noinline)void native_cmpeqps_self_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        cmpeqps xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_cmpeqps_distinct_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        cmpeqps xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
}
NativeCmpEqPsFixture::NativeCmpEqPsFixture(){int leaf[4]{};__cpuid(leaf,0);if(leaf[0]<1)reject("CMPEQPS requires CPUID feature information");__cpuid(leaf,1);if((U(leaf[3])&(7u<<24))!=(7u<<24))reject("CMPEQPS requires FXSAVE/SSE/SSE2 host support");Image host;_fxsave(host.bytes.data());const U mask=word(host.bytes.data()+28);mxcsr_mask=mask?mask:0xFFBFu;}
fc::CandidateNativeFpInstructionEffects NativeCmpEqPsFixture::prepare_instruction(const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    if(r.opcode!=fc::CandidateNativeFpOpcode::CmpEqPs||r.xmm_destination>=8||r.xmm_source>=8||r.logical_st_index||r.captured_operand.size||r.operand_kind!=fc::CandidateNativeFpOperandKind::XmmRegister)reject("CMPEQPS fixture requires canonical register128 operands");
    const B controls=before.read_field({F::Mxcsr,0},0,4);if(controls.size!=4)reject("CMPEQPS needs exact MXCSR4");const U csr=word(controls.bytes.data());
    if((csr&0x1F80u)!=0x1F80u||(csr&~mxcsr_mask))reject("CMPEQPS unmasked/unsupported controls rejected before host scratch restore");
    const B a=before.read_field({F::XmmRegister,r.xmm_destination},0,16),b=before.read_field({F::XmmRegister,r.xmm_source},0,16);if(a.size!=16||b.size!=16)reject("CMPEQPS needs complete128-bit sources");
    Image host,input,output,restored;_fxsave(host.bytes.data());input=host;put(input.bytes.data()+24,csr);const bool self=r.xmm_destination==r.xmm_source;const U offset=self?160u:176u;
    std::memcpy(input.bytes.data()+offset,a.bytes.data(),16);if(self)native_cmpeqps_self_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());else{std::memcpy(input.bytes.data()+160,b.bytes.data(),16);native_cmpeqps_distinct_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());}
    last_host_restored=std::memcmp(host.bytes.data(),restored.bytes.data(),512)==0;if(!last_host_restored)reject("CMPEQPS failed complete saved host restore");++executions[self?0u:1u];
    fc::CandidateNativeFpInstructionEffects e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.write_count=2;e.writes[0]={{F::XmmRegister,r.xmm_destination},0,owned(output.bytes.data()+offset,16)};e.writes[1]={{F::Mxcsr,0},0,owned(output.bytes.data()+24,4)};return e;
}
