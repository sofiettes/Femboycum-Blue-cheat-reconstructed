#include "native_raw80_fixture.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using F=fc::CandidateNativeFpField;using B=fc::CandidateNativeFpBytes;
struct alignas(16) Image{std::array<std::uint8_t,512>b{};};
[[noreturn]]void reject(const char* s){throw fc::UnsupportedCandidateNativeAbiPath(s);}
U word(const B& b){U v=0;for(U n=0;n<b.size&&n<4;++n)v|=U(b.bytes[n])<<(n*8);return v;}
U get(const Image& image,U a,U n){U v=0;for(U k=0;k<n;++k)v|=U(image.b[a+k])<<(8*k);return v;}
void put(Image& image,U a,U n,U value){for(U k=0;k<n;++k)image.b[a+k]=std::uint8_t(value>>(8*k));}
B value(U n,U width){B b{};b.size=std::uint8_t(width);for(U k=0;k<width;++k)b.bytes[k]=std::uint8_t(n>>(8*k));return b;}
B captured(const std::uint8_t* p,U n){B b{};b.size=std::uint8_t(n);std::copy_n(p,n,b.bytes.begin());return b;}
}
fc::CandidateNativeFpInstructionEffects NativeRaw80Fixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    using namespace fc;const bool loading=r.opcode==CandidateNativeFpOpcode::Fld80;
    if((!loading&&r.opcode!=CandidateNativeFpOpcode::Fstp80)||r.xmm_destination||r.xmm_source||r.logical_st_index||
        r.operand_kind!=(loading?CandidateNativeFpOperandKind::CapturedMemory:CandidateNativeFpOperandKind::None)||r.captured_operand.size!=(loading?10:0))
        reject("raw80 fixture requires canonical captured10 load or no-input store");
    const U cw=word(before.read_field({F::X87ControlWord,0},0,2)),sw=word(before.read_field({F::X87StatusWord,0},0,2)),tw=word(before.read_field({F::X87TagWord,0},0,2));
    if((cw&0x3F)!=0x3F||!(cw&0x40)||(cw&~0x1F7Fu)||(sw&0x8080)||(sw&~cw&0x3F))reject("raw80 fixture requires fully masked coherent source controls");
    const U top=(sw>>11)&7,target=(top+7)&7;const bool occupied=((tw>>(top*2))&3)!=3,collision=((tw>>(target*2))&3)!=3;
    Image host,input,after,restored;_fxsave(host.b.data());input=host;put(input,0,2,cw);put(input,2,2,sw);
    U ftw=0;for(U n=0;n<8;++n)if(((tw>>(n*2))&3)!=3)ftw|=1u<<n;put(input,4,1,ftw);
    // Unconsumed scratch registers merely retain occupancy. Their placeholder
    // values never become virtual outputs or substitute for source raw80.
    std::fill_n(input.b.data()+32,128,std::uint8_t{});for(U n=0;n<8;++n){input.b[32+n*16+7]=0x80;input.b[32+n*16+8]=0xFF;input.b[32+n*16+9]=0x3F;}
    if(!loading&&occupied){const auto source=before.read_field({F::X87PhysicalRegister,std::uint8_t(top)},0,10);std::copy_n(source.bytes.begin(),10,input.b.begin()+32);}
    std::array<std::uint8_t,10> output{};std::array<std::uint8_t,28> environment{};
    auto* supplied=input.b.data();auto* result=after.b.data();auto* saved=host.b.data();auto* checked=restored.b.data();
    auto* destination=output.data();auto* full_environment=environment.data();const auto* operand=r.captured_operand.bytes.data();
    // Exactly the requested transfer is executed. FNSTENV observes the actual
    // full tag classification; its masking side effect is discarded when the
    // saved host context is restored. No C++ executes in the restored interval.
    if(loading){__asm{
        mov eax,supplied
        fxrstor [eax]
        mov eax,operand
        fld tbyte ptr [eax]
        mov eax,result
        fxsave [eax]
        mov eax,full_environment
        fnstenv [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,checked
        fxsave [eax]
    }++loads;}else{__asm{
        mov eax,supplied
        fxrstor [eax]
        mov eax,destination
        fstp tbyte ptr [eax]
        mov eax,result
        fxsave [eax]
        mov eax,full_environment
        fnstenv [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,checked
        fxsave [eax]
    }++stores;}
    last_host_restored=std::equal(host.b.begin(),host.b.begin()+28,restored.b.begin());
    for(U n=0;n<8;++n)last_host_restored=last_host_restored&&std::equal(host.b.begin()+32+n*16,host.b.begin()+42+n*16,restored.b.begin()+32+n*16);
    last_host_restored=last_host_restored&&std::equal(host.b.begin()+160,host.b.begin()+288,restored.b.begin()+160);
    CandidateNativeFpInstructionEffects effects{};effects.completion=CandidateNativeFpCompletion::Advanced;
    effects.writes[effects.write_count++]={{F::X87StatusWord,0},0,value(get(after,2,2),2)};
    U next_tags=tw;
    if(loading){const U actual_tags=U(environment[8])|(U(environment[9])<<8);next_tags=(tw&~(3u<<(target*2)))|(actual_tags&(3u<<(target*2)));
        effects.writes[effects.write_count++]={{F::X87PhysicalRegister,std::uint8_t(target)},0,captured(after.b.data()+32,10)};
    }else{next_tags|=3u<<(top*2);effects.writeback=CandidateNativeFpWriteback::Produced;effects.result_destination=CandidateNativeFpResultDestination::MemoryOperand;effects.result=captured(output.data(),10);}
    effects.writes[effects.write_count++]={{F::X87TagWord,0},0,value(next_tags,2)};
    effects.detected_x87_causes=std::uint16_t((loading?collision:!occupied)?1:0);effects.pending_x87_causes_after=std::uint16_t{0};
    const auto environment_value=[&](F f,std::optional<U> n,U count){if(n)effects.writes[effects.write_count++]={{f,0},0,value(*n,count)};else effects.unbound_environment_fields[effects.unbound_environment_count++]={f,0};};
    environment_value(F::X87InstructionPointer,r.origin.virtual_instruction,4);environment_value(F::X87InstructionSelector,r.origin.code_selector?std::optional<U>{*r.origin.code_selector}:std::nullopt,2);
    environment_value(F::X87DataPointer,r.origin.memory_token,4);environment_value(F::X87DataSelector,r.origin.data_selector?std::optional<U>{*r.origin.data_selector}:std::nullopt,2);
    environment_value(F::X87Opcode,r.origin.x87_opcode?std::optional<U>{*r.origin.x87_opcode}:std::nullopt,2);return effects;
}
