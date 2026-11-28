#include "native_fld32_fixture.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <intrin.h>

namespace {
using namespace fc;
using U = std::uint32_t;
using W = std::uint64_t;
using F = CandidateNativeFpField;
using B = CandidateNativeFpBytes;
using K = CandidateNativeFpFieldKey;
struct alignas(16) Image { std::array<std::uint8_t,512> data{}; };
[[noreturn]] void reject(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
U integer(const B& b) { U n=0;for(U i=0;i<b.size && i<4;++i)n|=U(b.bytes[i])<<(8*i);return n; }
U get(const Image& a,U offset,U count) { U n=0;for(U i=0;i<count;++i)n|=U(a.data[offset+i])<<(8*i);return n; }
void put(Image& a,U offset,U count,U n) { for(U i=0;i<count;++i)a.data[offset+i]=static_cast<std::uint8_t>(n>>(8*i)); }
B bytes(const std::uint8_t* p,U count) { B b{};b.size=static_cast<std::uint8_t>(count);std::copy_n(p,count,b.bytes.begin());return b; }
B word(U n) { B b{};b.size=2;b.bytes[0]=static_cast<std::uint8_t>(n);b.bytes[1]=static_cast<std::uint8_t>(n>>8);return b; }
U tag_for(const std::uint8_t* raw) {
    W sig=0;for(U n=0;n<8;++n)sig|=W(raw[n])<<(8*n);
    const U e=(U(raw[8])|(U(raw[9])<<8))&0x7FFF;
    if(!e && !sig)return 1;
    return !e || e==0x7FFF || !(sig>>63) ? 2u : 0u;
}
}

fc::CandidateNativeFpInstructionEffects NativeFld32Fixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& i,const fc::CandidateNativeFpReadView& before) {
    using namespace fc;
    if(i.opcode!=CandidateNativeFpOpcode::Fld32 || i.operand_kind!=CandidateNativeFpOperandKind::CapturedMemory ||
        i.captured_operand.size!=4 || i.xmm_destination || i.xmm_source || i.logical_st_index)
        reject("test-only FLD32 adapter requires canonical captured4 opcode27");
    const U control=integer(before.read_field({F::X87ControlWord,0},0,2));
    const U status=integer(before.read_field({F::X87StatusWord,0},0,2));
    const U tags=integer(before.read_field({F::X87TagWord,0},0,2));
    if((control&0x3F)!=0x3F || (control&0x300)==0x100 || !(control&0x40) || (control&~0x1F7Fu))
        reject("test-only FLD32 adapter supports all masks and documented PC only");
    if((status&0x8080) || (status&~control&0x3F))
        reject("test-only FLD32 adapter requires coherent no-preexisting-pending status");
    const U top=(status>>11)&7,target=(top+7)&7;
    const bool occupied=((tags>>(target*2))&3)!=3;
    const U bits=integer(i.captured_operand),exponent=(bits>>23)&255,fraction=bits&0x7FFFFF;
    const U cause=occupied || (exponent==255 && fraction && !(fraction&0x400000)) ? 1u :
        (exponent==0 && fraction ? 2u : 0u);
    Image host,input,output,restored;
    _fxsave(host.data.data());input=host;
    put(input,0,2,control);put(input,2,2,status);
    U compressed=0;
    for(U physical=0;physical<8;++physical)if(((tags>>(physical*2))&3)!=3)compressed|=1u<<physical;
    put(input,4,1,compressed);
    // FTW needs occupancy only. Unconsumed scratch payloads do not stand in for
    // virtual raw80 or full tags, and never escape into a virtual delta.
    std::fill_n(input.data.data()+32,128,std::uint8_t{});
    for(U logical=0;logical<8;++logical) {
        input.data[32+logical*16+7]=0x80;
        input.data[32+logical*16+8]=0xFF;
        input.data[32+logical*16+9]=0x3F;
    }
    auto* supplied=input.data.data();auto* after=output.data.data();auto* saved=host.data.data();
    auto* checked=restored.data.data();const auto* operand=i.captured_operand.bytes.data();
    // One actual FLD m32. No C++ call, allocation, FWAIT or FSTP occurs between
    // loading scratch and restoring the complete saved host context.
    __asm {
        mov eax,supplied
        fxrstor [eax]
        mov eax,operand
        fld dword ptr [eax]
        mov eax,after
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,checked
        fxsave [eax]
    }
    ++executions;
    // Reserved FXSAVE bytes are not state. Compare all defined controls, x87
    // payloads and x86 XMM registers; host environment is never a virtual value.
    last_host_restored=std::equal(host.data.begin(),host.data.begin()+28,restored.data.begin());
    for(U n=0;n<8;++n)
        last_host_restored=last_host_restored && std::equal(host.data.begin()+32+n*16,host.data.begin()+42+n*16,restored.data.begin()+32+n*16);
    last_host_restored=last_host_restored && std::equal(host.data.begin()+160,host.data.begin()+288,restored.data.begin()+160);
    auto e=CandidateNativeFpInstructionEffects{};e.completion=CandidateNativeFpCompletion::Advanced;
    e.writes[e.write_count++]={{F::X87StatusWord,0},0,word(get(output,2,2))};
    const U new_tag=tag_for(output.data.data()+32);
    e.writes[e.write_count++]={{F::X87TagWord,0},0,word((tags&~(3u<<(target*2)))|(new_tag<<(target*2)))};
    e.writes[e.write_count++]={{F::X87PhysicalRegister,static_cast<std::uint8_t>(target)},0,bytes(output.data.data()+32,10)};
    e.detected_x87_causes=static_cast<std::uint16_t>(cause);
    e.pending_x87_causes_after=std::uint16_t{0};
    // Genuine original-runtime policy is unknown. Neither supplied metadata
    // alone nor host FXSAVE proves which fields the target binding preserves.
    for(F field:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})
        e.unbound_environment_fields[e.unbound_environment_count++]={field,0};
    return e;
}
