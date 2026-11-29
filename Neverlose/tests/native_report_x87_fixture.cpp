#include "native_report_x87_fixture.hpp"
#include <algorithm>
#include <cstring>
#include <intrin.h>

namespace {
using U=std::uint32_t;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using Op=fc::CandidateNativeFpOpcode;
using State=std::array<std::uint8_t,108>;
struct alignas(16) Image {std::array<std::uint8_t,512> bytes{};};
using Machine=void(*)(const void*,void*,void*,void*,void*);
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
[[noreturn]] void reject(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
U get(const std::uint8_t* bytes,U at,U count){U value=0;for(U n=0;n<count;++n)value|=U(bytes[at+n])<<(8*n);return value;}
void put(std::uint8_t* bytes,U at,U count,U value){for(U n=0;n<count;++n)bytes[at+n]=std::uint8_t(value>>(8*n));}
B bits(U value,U width){B out{};out.size=std::uint8_t(width);put(out.bytes.data(),0,width,value);return out;}
B capture(const std::uint8_t* source,U width){B out{};out.size=std::uint8_t(width);std::copy_n(source,width,out.bytes.begin());return out;}
void write(E& effects,K key,U offset,B value){effects.writes[effects.write_count++]={key,offset,value};}
bool same_host(const Image& a,const Image& b){
    // Defined protected-mode fields: CW/SW/abridged tags/opcode/pointers,
    // MXCSR/mask, eight raw80 payloads and eight XMM registers. Reserved bytes
    // in the512-byte FXSAVE object are deliberately outside this comparison.
    if(!std::equal(a.bytes.begin(),a.bytes.begin()+5,b.bytes.begin())||
        !std::equal(a.bytes.begin()+8,a.bytes.begin()+14,b.bytes.begin()+8)||
        !std::equal(a.bytes.begin()+16,a.bytes.begin()+22,b.bytes.begin()+16)||
        !std::equal(a.bytes.begin()+24,a.bytes.begin()+32,b.bytes.begin()+24)||
        (get(a.bytes.data(),6,2)&0x7FFu)!=(get(b.bytes.data(),6,2)&0x7FFu)||
        !std::equal(a.bytes.begin()+160,a.bytes.begin()+288,b.bytes.begin()+160))return false;
    for(U n=0;n<8;++n)
        if(!std::equal(a.bytes.begin()+32+n*16,a.bytes.begin()+42+n*16,b.bytes.begin()+32+n*16))return false;
    return true;
}
void origins(E& effects,const I& instruction){
    const auto field=[&](F f,std::optional<U> value,U width){
        if(value)write(effects,{f,0},0,bits(*value,width));
        else effects.unbound_environment_fields[effects.unbound_environment_count++]={f,0};
    };
    field(F::X87Opcode,instruction.origin.x87_opcode?std::optional<U>{*instruction.origin.x87_opcode}:std::nullopt,2);
    field(F::X87InstructionPointer,instruction.origin.virtual_instruction,4);
    field(F::X87InstructionSelector,instruction.origin.code_selector?std::optional<U>{*instruction.origin.code_selector}:std::nullopt,2);
    if(instruction.opcode==Op::Fistp32){
        field(F::X87DataPointer,instruction.origin.memory_token,4);
        field(F::X87DataSelector,instruction.origin.data_selector?std::optional<U>{*instruction.origin.data_selector}:std::nullopt,2);
    }
}

// Each arm owns one complete host-preservation interval. FNINIT is
// nonwaiting, so scratch FRSTOR cannot deliver a pre-existing host exception.
// Only the fixed authored numeric opcode occurs before nonwaiting FNSAVE.
extern "C" __declspec(noinline) void native_report_fucomp_st1_machine(
    const void* input,void* output,void* saved,void* restored,void*) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDD
        _emit 0xE9
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_report_fmulp_st1_machine(
    const void* input,void* output,void* saved,void* restored,void*) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDE
        _emit 0xC9
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_report_fistp32_machine(
    const void* input,void* output,void* saved,void* restored,void* integer_result) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        mov ecx,integer_result
        fistp dword ptr[ecx]
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_report_fdivrp_st1_machine(
    const void* input,void* output,void* saved,void* restored,void*) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDE
        _emit 0xF1
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}
extern "C" __declspec(noinline) void native_report_fldpi_machine(
    const void* input,void* output,void* saved,void* restored,void*) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD9
        _emit 0xEB
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}
constexpr std::array<Machine,5> machines{native_report_fucomp_st1_machine,native_report_fmulp_st1_machine,
    native_report_fistp32_machine,native_report_fdivrp_st1_machine,native_report_fldpi_machine};

NativeReportX87HostProfile identify_host(){
    NativeReportX87HostProfile out{};int cpu[4]{};__cpuid(cpu,0);
    std::memcpy(out.vendor.data(),cpu+1,4);std::memcpy(out.vendor.data()+4,cpu+3,4);std::memcpy(out.vendor.data()+8,cpu+2,4);
    __cpuid(cpu,1);out.signature=U(cpu[0]);
    const U base_family=(out.signature>>8)&15u,base_model=(out.signature>>4)&15u;
    out.family=base_family==15u?base_family+((out.signature>>20)&255u):base_family;
    out.model=base_family==6u||base_family==15u?base_model+((out.signature>>12)&0xF0u):base_model;
    out.stepping=out.signature&15u;out.fpu=(U(cpu[3])&1u)!=0;out.fxsr=(U(cpu[3])&(1u<<24))!=0;
    out.sse2=(U(cpu[3])&(1u<<26))!=0;out.hypervisor=(U(cpu[2])&(1u<<31))!=0;
    if(out.hypervisor){__cpuid(cpu,0x40000000);out.hypervisor_max_leaf=U(cpu[0]);std::memcpy(out.hypervisor_vendor.data(),cpu+1,12);}
    if(out.fxsr){Image image{};_fxsave(image.bytes.data());out.hardware_mxcsr_mask=get(image.bytes.data(),28,4);}
    return out;
}
} // namespace

NativeReportX87Fixture::NativeReportX87Fixture():profile(identify_host()){}
fc::CandidateNativeFpInstructionEffects NativeReportX87Fixture::prepare_instruction(
    const I& instruction,const fc::CandidateNativeFpReadView& before){
    using namespace fc;const Op op=instruction.opcode;
    U index=0;
    switch(op){case Op::FucompSt:index=0;break;case Op::FmulpSt:index=1;break;
    case Op::Fistp32:index=2;break;case Op::FdivrpSt:index=3;break;case Op::Fldpi:index=4;break;
    default:reject("opcode outside private five-form report x87 fixture");}
    const bool load=op==Op::Fldpi,store=op==Op::Fistp32;
    const bool binary=op==Op::FucompSt||op==Op::FmulpSt||op==Op::FdivrpSt;
    if(instruction.xmm_destination||instruction.xmm_source||instruction.logical_st_index!=(binary?1u:0u)||
        instruction.operand_kind!=CandidateNativeFpOperandKind::None||instruction.captured_operand.size||
        instruction.x87_compare_status_profile!=CandidateNativeFpX87CompareStatusProfile::IntelSdm093)
        reject("private report x87 fixture requires its exact selected form and default status contract");
    if(instruction.origin.x87_opcode&&*instruction.origin.x87_opcode>0x7FFu)
        reject("private report x87 fixture genuine FOP exceeds its eleven-bit field");
    const auto read=[&](K key,U offset,U count){
        const auto value=before.read_field(key,offset,count);
        if(value.size!=count)reject("private report x87 fixture input has an incorrect captured extent");
        return value;
    };
    const U status=get(read(sw,0,2).bytes.data(),0,2),top=(status>>11)&7u;
    std::optional<U> supplied_control;
    const auto controls=[&]()->U{if(!supplied_control)supplied_control=get(read(cw,0,2).bytes.data(),0,2);return *supplied_control;};
    E effects{};effects.completion=CandidateNativeFpCompletion::Advanced;
    const U pending=(status&0x3Fu)?status&~controls()&0x3Fu:0u;
    if(pending){
        effects.completion=CandidateNativeFpCompletion::ExceptionDelivered;
        effects.detected_x87_causes=std::uint16_t{0};effects.pending_x87_causes_after=std::uint16_t(pending);
        effects.delivery=CandidateNativeFpDelivery{16,std::uint16_t(status),0,pending,instruction.origin,{}};
        return effects;
    }
    if(status&0x8080u)reject("private report x87 fixture requires coherent prior pending status");
    // Executed numerical requests require CURRENT virtual masks and supported
    // precision. A by-value old CW, host CW or a PI example cannot admit them.
    const U control=controls();
    if((control&required_control_bits)!=required_control_bits||(control&~supported_control_bits)||
        (control&0x300u)==0x100u||!profile.fpu||!profile.fxsr||!profile.sse2)
        reject("private report x87 native execution requires fully masked supported PC00/10/11 controls and host features");
    std::array<std::optional<U>,2> tag_bytes{};
    const auto tag_byte=[&](U byte)->U{if(!tag_bytes[byte])tag_bytes[byte]=get(read(tw,byte,1).bytes.data(),0,1);return *tag_bytes[byte];};
    const auto tag=[&](U physical){return (tag_byte(physical/4u)>>((physical%4u)*2u))&3u;};
    State input{},after{};put(input.data(),0,2,control);put(input.data(),2,2,0xFFFF);
    // Scratch cause isolation measures newly detected native low6 flags. The
    // returned virtual SW retains its old sticky flags; no new native cause,
    // C1, SF or NaN payload is cleared/normalized to satisfy the validator.
    put(input.data(),4,2,status&~0x3Fu);put(input.data(),6,2,0xFFFF);
    put(input.data(),10,2,0xFFFF);put(input.data(),26,2,0xFFFF);
    U input_tags=0xFFFF;
    for(U n=0;n<8;++n){input[28+n*10+7]=0x80;input[28+n*10+8]=0xFF;input[28+n*10+9]=0x3F;}
    const auto occupancy=[&](U physical){const U value=tag(physical);input_tags=(input_tags&~(3u<<(physical*2u)))|(value<<(physical*2u));return value;};
    const auto raw_operand=[&](U logical){
        const U physical=(top+logical)&7u;const B value=read({F::X87PhysicalRegister,std::uint8_t(physical)},0,10);
        const U exponent=get(value.bytes.data(),8,2)&0x7FFFu;
        const bool zero_significand=std::all_of(value.bytes.begin(),value.bytes.begin()+8,
            [](std::uint8_t byte){return byte==0;});
        const U raw_tag=!exponent&&zero_significand?1u:
            exponent&&exponent!=0x7FFFu&&(value.bytes[7]&0x80u)?0u:2u;
        if(tag(physical)!=raw_tag)
            reject("private report x87 fixture consumed nonempty tag/raw class is incoherent");
        std::copy_n(value.bytes.begin(),10,input.begin()+28+logical*10);
    };
    const U pushed=(top+7u)&7u,other=(top+1u)&7u;
    if(load)occupancy(pushed);
    else {
        const U first=occupancy(top);
        if(binary){
            // Empty ST0 already establishes masked stack invalid. No raw
            // operand or unused ST1 tag is needed to compute that envelope.
            if(first!=3u){const U second=occupancy(other);if(second!=3u){raw_operand(0);raw_operand(1);}}
        } else if(first!=3u)raw_operand(0);
    }
    put(input.data(),8,2,input_tags);
    // A partial tag-byte overlay must preserve its other physical slots. An
    // empty ST0 can avoid acquiring ST1's tag/payload for arithmetic, but the
    // byte containing its result still must be bound before native execution.
    // FUCOMP/FISTP empty ST0 touch only the already acquired oldTOP byte.
    if(load||op==Op::FmulpSt||op==Op::FdivrpSt)
        (void)tag_byte((load?pushed:other)/4u);
    Image saved{},restored{};std::array<std::uint8_t,4> integer_result{};
    machines[index](input.data(),after.data(),saved.bytes.data(),restored.bytes.data(),integer_result.data());
    ++executions[index];++instructions;last_host_restored=same_host(saved,restored);
    if(!last_host_restored)reject("private report x87 kernel did not restore defined host FP fields");
    const U native_status=get(after.data(),4,2),detected=native_status&0x3Fu;
    const U next_status=native_status|(status&0x3Fu),new_top=(native_status>>11)&7u;
    write(effects,sw,0,bits(next_status,2));
    std::array<bool,8> touched{};
    if(load||op==Op::FmulpSt||op==Op::FdivrpSt){
        const U destination=load?pushed:other;
        write(effects,{F::X87PhysicalRegister,std::uint8_t(destination)},0,
            capture(after.data()+28+((destination+8u-new_top)&7u)*10u,10));
        touched[destination]=true;
    }
    if(!load)touched[top]=true;
    const U native_tags=get(after.data(),8,2);
    for(U byte=0;byte<2;++byte){
        U mask=0;for(U n=0;n<4;++n)if(touched[byte*4u+n])mask|=3u<<(n*2u);
        if(mask)write(effects,tw,byte,bits((tag_byte(byte)&~mask)|((native_tags>>(byte*8u))&mask),1));
    }
    if(store){effects.writeback=CandidateNativeFpWriteback::Produced;effects.result_destination=CandidateNativeFpResultDestination::MemoryOperand;effects.result=capture(integer_result.data(),4);}
    effects.detected_x87_causes=std::uint16_t(detected);effects.pending_x87_causes_after=std::uint16_t{0};
    origins(effects,instruction);return effects;
}
