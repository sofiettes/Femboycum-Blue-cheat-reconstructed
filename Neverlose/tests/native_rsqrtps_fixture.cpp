#include "native_rsqrtps_fixture.hpp"
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using F=fc::CandidateNativeFpField;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
[[noreturn]]void reject(const char* s){throw fc::UnsupportedCandidateNativeAbiPath(s);}
// Exactly one requested legacy SSE instruction; no C++ runs between restores.
extern "C" __declspec(noinline)void native_rsqrtps_self_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        rsqrtps xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_rsqrtps_distinct_machine(const void* input,void* output,const void* saved,void* restored){
    __asm{mov eax,input
        fxrstor [eax]
        rsqrtps xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
extern "C" __declspec(noinline)void native_rsqrtps_memory_machine(const void* input,void* output,const void* saved,void* restored,const void* operand){
    __asm{mov eax,input
        mov edx,operand
        fxrstor [eax]
        rsqrtps xmm1,xmmword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]}
}
}
NativeRsqrtpsFixture::NativeRsqrtpsFixture(){
    int leaf[4]{};__cpuid(leaf,0);if(leaf[0]<1)reject("RSQRTPS needs CPUID feature information");
    __cpuid(leaf,1);if((U(leaf[3])&(7u<<24))!=(7u<<24))reject("RSQRTPS needs FXSAVE/SSE/SSE2 support");
    Image host;_fxsave(host.bytes.data());
    for(U n=0;n<4;++n)mxcsr_mask|=U(host.bytes[28+n])<<(n*8);
    if(!mxcsr_mask)mxcsr_mask=0xFFBF; // Architectural fallback excludes optional DAZ.
}
fc::CandidateNativeFpInstructionEffects NativeRsqrtpsFixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    using Kind=fc::CandidateNativeFpOperandKind;
    if(r.opcode!=fc::CandidateNativeFpOpcode::Rsqrtps||r.xmm_destination>=8||r.xmm_source>=8||r.logical_st_index||
        (r.operand_kind!=Kind::XmmRegister&&r.operand_kind!=Kind::CapturedMemory)||
        (r.operand_kind==Kind::XmmRegister&&r.captured_operand.size)||
        (r.operand_kind==Kind::CapturedMemory&&(r.captured_operand.size!=16||r.xmm_source)))
        reject("RSQRTPS requires canonical unary register or captured16 operand");
    const auto source=r.operand_kind==Kind::CapturedMemory?r.captured_operand:before.read_field({F::XmmRegister,r.xmm_source},0,16);
    if(source.size!=16)reject("RSQRTPS needs exact source128");
    // The result is independent of virtual controls, and no FP exception flag
    // changes. Preserve the actual legal host image; acquire no virtual MXCSR.
    alignas(16) std::array<std::uint8_t,16> operand{};std::memcpy(operand.data(),source.bytes.data(),16);
    Image host,input,output,restored;_fxsave(host.bytes.data());input=host;
    std::memcpy(input.bytes.data()+160,source.bytes.data(),16);U form=0,offset=160;
    if(r.operand_kind==Kind::CapturedMemory){form=2;offset=176;native_rsqrtps_memory_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data(),operand.data());}
    else if(r.xmm_destination==r.xmm_source)native_rsqrtps_self_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else{form=1;offset=176;native_rsqrtps_distinct_machine(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());}
    ++executions[form];last_host_restored=std::memcmp(host.bytes.data(),restored.bytes.data(),512)==0;
    if(!last_host_restored)reject("RSQRTPS adapter failed exact host restore");
    if(std::memcmp(host.bytes.data()+24,output.bytes.data()+24,4))reject("RSQRTPS unexpectedly changed actual MXCSR");
    fc::CandidateNativeFpInstructionEffects effects{};effects.completion=fc::CandidateNativeFpCompletion::Advanced;
    fc::CandidateNativeFpBytes value{};value.size=16;std::memcpy(value.bytes.data(),output.bytes.data()+offset,16);
    effects.writes[0]={{F::XmmRegister,r.xmm_destination},0,value};effects.write_count=1;return effects;
}
