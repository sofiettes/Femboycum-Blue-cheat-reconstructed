#include "native_cmpneqss_fixture.hpp"
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using B=fc::CandidateNativeFpBytes;using F=fc::CandidateNativeFpField;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
[[noreturn]]void reject(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
U word(const std::uint8_t* p){U v=0;for(U n=0;n<4;++n)v|=U(p[n])<<(n*8);return v;}
void put(std::uint8_t* p,U v){for(U n=0;n<4;++n)p[n]=std::uint8_t(v>>(n*8));}
B owned(const std::uint8_t* p,U count){B out{};out.size=std::uint8_t(count);for(U n=0;n<count;++n)out.bytes[n]=p[n];return out;}
// Intel SDM253666-082US: CMPSS predicate04 is unordered/non-signaling NEQ;
// low32 is a mask, upper96 unchanged. SNaN/denormal may set IE/DE.
// https://cdrdv2-public.intel.com/812383/253666-sdm-vol-2a.pdf (3-204..206)
// No C++/allocation/call between scratch FXRSTOR and full saved-host restore.
extern "C" __declspec(noinline)void native_cmpneqss_self_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        cmpneqss xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_cmpneqss_distinct_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        cmpneqss xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_cmpneqss_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        mov edx,operand
        fxrstor [eax]
        cmpneqss xmm0,dword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
}
NativeCmpNeqSsFixture::NativeCmpNeqSsFixture(){int leaf[4]{};__cpuid(leaf,0);if(leaf[0]<1)reject("CMPNEQSS requires CPUID feature information");__cpuid(leaf,1);if((U(leaf[3])&(7u<<24))!=(7u<<24))reject("CMPNEQSS requires FXSAVE/SSE/SSE2 host support");Image host;_fxsave(host.bytes.data());const U mask=word(host.bytes.data()+28);mxcsr_mask=mask?mask:0xFFBFu;}
fc::CandidateNativeFpInstructionEffects NativeCmpNeqSsFixture::prepare_instruction(const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    using O=fc::CandidateNativeFpOperandKind;
    if(r.opcode!=fc::CandidateNativeFpOpcode::CmpNeqSs||r.xmm_destination>=8||r.xmm_source>=8||r.logical_st_index||
        (r.operand_kind!=O::XmmRegister&&r.operand_kind!=O::CapturedMemory)||
        (r.operand_kind==O::XmmRegister&&r.captured_operand.size)||
        (r.operand_kind==O::CapturedMemory&&(r.captured_operand.size!=4||r.xmm_source)))reject("CMPNEQSS fixture requires canonical low32 operands");
    const B controls=before.read_field({F::Mxcsr,0},0,4);if(controls.size!=4)reject("CMPNEQSS needs exact MXCSR4");const U csr=word(controls.bytes.data());
    if((csr&0x1F80u)!=0x1F80u||(csr&~mxcsr_mask))reject("CMPNEQSS unmasked/unsupported controls rejected before host scratch restore");
    const B a=before.read_field({F::XmmRegister,r.xmm_destination},0,4),b=r.operand_kind==O::CapturedMemory?r.captured_operand:before.read_field({F::XmmRegister,r.xmm_source},0,4);if(a.size!=4||b.size!=4)reject("CMPNEQSS needs exact low32 sources");
    Image host,input,output,restored;_fxsave(host.bytes.data());input=host;put(input.bytes.data()+24,csr);const bool memory=r.operand_kind==O::CapturedMemory,self=!memory&&r.xmm_destination==r.xmm_source;const U offset=self||memory?160u:176u;
    std::memcpy(input.bytes.data()+offset,a.bytes.data(),4);
    if(memory)native_cmpneqss_memory_machine(input.bytes.data(),b.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else if(self)native_cmpneqss_self_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else{std::memcpy(input.bytes.data()+160,b.bytes.data(),4);native_cmpneqss_distinct_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());}
    last_host_restored=std::memcmp(host.bytes.data(),restored.bytes.data(),512)==0;if(!last_host_restored)reject("CMPNEQSS failed complete saved host restore");++executions[memory?2u:self?0u:1u];
    fc::CandidateNativeFpInstructionEffects e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.write_count=2;e.writes[0]={{F::XmmRegister,r.xmm_destination},0,owned(output.bytes.data()+offset,4)};e.writes[1]={{F::Mxcsr,0},0,owned(output.bytes.data()+24,4)};return e;
}
