#include "native_ucomiss_memory_fixture.hpp"
#include <algorithm>
#include <array>
#include <intrin.h>

namespace fc::fixtures {
namespace {
using U=std::uint32_t;using B=CandidateNativeFpBytes;using F=CandidateNativeFpField;
struct alignas(16) Image {std::array<std::uint8_t,512> bytes{};};
[[noreturn]] void reject(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
U word(const B& b){if(b.size!=4)reject("memory comparison needs exact current4");U v=0;for(U n=0;n<4;++n)v|=U(b.bytes[n])<<(8*n);return v;}
U get(const Image& i,U at){U v=0;for(U n=0;n<4;++n)v|=U(i.bytes[at+n])<<(8*n);return v;}
void put(Image& i,U at,U value){for(U n=0;n<4;++n)i.bytes[at+n]=static_cast<std::uint8_t>(value>>(8*n));}
B bits(U value){B b{};b.size=4;for(U n=0;n<4;++n)b.bytes[n]=static_cast<std::uint8_t>(value>>(8*n));return b;}
UcomissMemoryHostInfo inspect_host(){
    int leaf[4]{};__cpuid(leaf,1);
    UcomissMemoryHostInfo h{static_cast<U>(leaf[0]),static_cast<U>(leaf[2]),static_cast<U>(leaf[3]),0,0};
    if((h.cpuid1_edx&0x07000000u)!=0x07000000u)reject("strict I386 fixture host lacks genuine FXSR/SSE/SSE2 support");
    Image image;_fxsave(image.bytes.data());h.raw_mxcsr_mask=get(image,28);h.effective_mxcsr_mask=ucomiss_memory_effective_mask(h.raw_mxcsr_mask);return h;
}
}
std::uint32_t ucomiss_memory_effective_mask(std::uint32_t raw) noexcept{return raw?raw:0xFFBFu;}
const UcomissMemoryHostInfo& ucomiss_memory_host_info(){static const auto h=inspect_host();return h;}
CandidateNativeFpInstructionEffects UcomissMemoryFixtureFp::prepare_instruction(
    const CandidateNativeFpInstruction& i,const CandidateNativeFpReadView& before){
    if(i.opcode!=CandidateNativeFpOpcode::Ucomiss||i.operand_kind!=CandidateNativeFpOperandKind::CapturedMemory||
        i.captured_operand.size!=4||i.xmm_destination>=8||i.xmm_source||i.logical_st_index)
        reject("new memory adapter accepts only canonical opcode21 captured4");
    last_instruction=i;
    const U control=word(before.read_field({F::Mxcsr,0},0,4));
    const auto& host_info=ucomiss_memory_host_info();
    if((control&0x1F80u)!=0x1F80u)reject("memory fixture executes fully masked requests only");
    if(control&~host_info.effective_mxcsr_mask)reject("memory fixture rejects actual unsupported MXCSR bits");
    const U left=word(before.read_field({F::XmmRegister,i.xmm_destination},0,4));
    // Copy exactly the already owned4 bytes into aligned host scratch. This
    // seeding and FXRSTOR are not extra virtual source instructions or writes.
    const U owned_operand=word(i.captured_operand);
    Image host,input,after,restored;_fxsave(host.bytes.data());input=host;
    put(input,24,control);std::fill_n(input.bytes.data()+160,16,std::uint8_t{});put(input,160,left);
    auto* supplied=input.bytes.data();auto* output=after.bytes.data();auto* saved=host.bytes.data();auto* checked=restored.bytes.data();
    const auto* operand=&owned_operand;U conditions=0;
    __asm {
        mov eax,supplied
        fxrstor [eax]
        mov eax,operand
        ucomiss xmm0,dword ptr [eax]
        pushfd
        pop eax
        mov conditions,eax
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,checked
        fxsave [eax]
    }
    ++executions;
    last_host_restored=std::equal(host.bytes.begin(),host.bytes.begin()+28,restored.bytes.begin());
    for(U n=0;n<8;++n)last_host_restored=last_host_restored&&std::equal(host.bytes.begin()+32+n*16,host.bytes.begin()+42+n*16,restored.bytes.begin()+32+n*16);
    last_host_restored=last_host_restored&&std::equal(host.bytes.begin()+160,host.bytes.begin()+288,restored.bytes.begin()+160);
    CandidateNativeFpInstructionEffects e{};e.completion=CandidateNativeFpCompletion::Advanced;
    e.writes[e.write_count++]={{F::Mxcsr,0},0,bits(get(after,24))};e.conditions={0x8D5,conditions&0x8D5,0};return e;
}
}
