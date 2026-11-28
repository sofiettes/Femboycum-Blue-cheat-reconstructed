#include "native_rsqrtss_fixture.hpp"
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using F=fc::CandidateNativeFpField;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
[[noreturn]]void reject(const char* s){throw fc::UnsupportedCandidateNativeAbiPath(s);}
// Exactly one requested legacy SSE instruction; no C++ runs between restores.
extern "C" __declspec(noinline)void native_rsqrtss_self_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        rsqrtss xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_rsqrtss_distinct_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        rsqrtss xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_rsqrtss_memory_machine(const void* input,void* output,const void* saved,void* restored,const void* operand){
    __asm{mov eax,input
        mov edx,operand
        fxrstor [eax]
        rsqrtss xmm1,dword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
}
NativeRsqrtssFixture::NativeRsqrtssFixture(){
    int leaf[4]{};__cpuid(leaf,0);if(leaf[0]<1)reject("RSQRTSS needs CPUID feature information");
    __cpuid(leaf,1);if((U(leaf[3])&(7u<<24))!=(7u<<24))reject("RSQRTSS needs FXSAVE/SSE/SSE2 support");
    Image host;_fxsave(host.bytes.data());
    for(U n=0;n<4;++n)mxcsr_mask|=U(host.bytes[28+n])<<(n*8);
    if(!mxcsr_mask)mxcsr_mask=0xFFBF; // Architectural fallback excludes optional DAZ.
}
fc::CandidateNativeFpInstructionEffects NativeRsqrtssFixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    using Kind=fc::CandidateNativeFpOperandKind;
    if(r.opcode!=fc::CandidateNativeFpOpcode::Rsqrtss||r.xmm_destination>=8||r.xmm_source>=8||r.logical_st_index||
        (r.operand_kind!=Kind::XmmRegister&&r.operand_kind!=Kind::CapturedMemory)||
        (r.operand_kind==Kind::XmmRegister&&r.captured_operand.size)||
        (r.operand_kind==Kind::CapturedMemory&&(r.captured_operand.size!=4||r.xmm_source)))
        reject("RSQRTSS requires canonical unary register or captured4 operand");
    const auto source=r.operand_kind==Kind::CapturedMemory?r.captured_operand:before.read_field({F::XmmRegister,r.xmm_source},0,4);
    if(source.size!=4)reject("RSQRTSS needs exact source low32");
    // The result is independent of virtual controls, and no FP exception flag
    // changes. Preserve the actual legal host image; acquire no virtual MXCSR.
    Image host,input,output,restored;_fxsave(host.bytes.data());input=host;
    std::memcpy(input.bytes.data()+160,source.bytes.data(),4);U form=0,offset=160;
    if(r.operand_kind==Kind::CapturedMemory){form=2;offset=176;native_rsqrtss_memory_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data(),source.bytes.data());}
    else if(r.xmm_destination==r.xmm_source)native_rsqrtss_self_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else{form=1;offset=176;native_rsqrtss_distinct_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());}
    ++executions[form];last_host_restored=std::memcmp(host.bytes.data(),restored.bytes.data(),512)==0;
    if(!last_host_restored)reject("RSQRTSS adapter failed exact host restore");
    if(std::memcmp(host.bytes.data()+24,output.bytes.data()+24,4))reject("RSQRTSS unexpectedly changed actual MXCSR");
    fc::CandidateNativeFpInstructionEffects effects{};effects.completion=fc::CandidateNativeFpCompletion::Advanced;
    fc::CandidateNativeFpBytes value{};value.size=4;std::memcpy(value.bytes.data(),output.bytes.data()+offset,4);
    effects.writes[0]={{F::XmmRegister,r.xmm_destination},0,value};effects.write_count=1;return effects;
}
