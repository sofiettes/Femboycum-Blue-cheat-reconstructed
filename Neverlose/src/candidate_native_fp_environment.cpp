#include "fc/candidate_native_fp_environment.hpp"
#include "candidate_native_fp_environment_detail.hpp"
#include <algorithm>

namespace fc { namespace {
using U=std::uint32_t;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using Image=CandidateNativeX87Environment28;
using I=CandidateNativeEnvFpInstruction;using E=CandidateNativeEnvFpEffects;
using Op=CandidateNativeEnvFpOpcode;using Profile=CandidateNativeEnvFpProfile;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr std::array<K,8> keys{{cw,sw,tw,{F::X87Opcode,0},{F::X87InstructionPointer,0},
    {F::X87InstructionSelector,0},{F::X87DataPointer,0},{F::X87DataSelector,0}}};
constexpr std::array<U,8> offsets{0,4,8,18,12,16,20,24};
[[noreturn]]void reject(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
bool gap(U n){return n==2||n==3||n==6||n==7||n==10||n==11||n==26||n==27;}
U width(K k){return k.field==F::X87InstructionPointer||k.field==F::X87DataPointer?4u:2u;}
U get(const std::uint8_t* bytes,U at,U count){U out=0;for(U n=0;n<count;++n)out|=U(bytes[at+n])<<(8*n);return out;}
void put(std::uint8_t* bytes,U at,U count,U value){for(U n=0;n<count;++n)bytes[at+n]=std::uint8_t(value>>(8*n));}
U read(const CandidateNativeFpReadView& before,K key){const U count=width(key);const B b=before.read_field(key,0,count);
    if(b.size!=count)reject("ENV28 architectural input has an incorrect extent");return get(b.bytes.data(),0,count);}
bool canonical_cw(U value){return (value&0xF0C0u)==0x0040u&&(value&0x0300u)!=0x0100u;}
bool masked_cw(U value){return canonical_cw(value)&&(value&0x3Fu)==0x3Fu;}
U pending(U control,U status){return status&~control&0x3Fu;}
bool coherent(U control,U status){return (status&0x8080u)==(pending(control,status)?0x8080u:0u);}
void validate_profile(Profile p){if(p!=Profile::MaskedCoherentSupplied)reject("unsupported ENV28 processor/source profile");}
void append(E& e,K key,U value){B b{};b.size=std::uint8_t(width(key));put(b.bytes.data(),0,b.size,value);e.writes[e.write_count++]={key,0,b};}
U classify(const B& b){const U exponent=get(b.bytes.data(),8,2)&0x7FFFu;
    const bool zero=std::all_of(b.bytes.begin(),b.bytes.begin()+8,[](std::uint8_t x){return x==0;});
    if(!exponent&&zero)return 1;
    return exponent&&exponent<0x7FFFu&&(b.bytes[7]&0x80u)?0u:2u;
}
E canonical_effects(const I& i,const CandidateNativeFpReadView& before){
    E e{};e.completion=CandidateNativeFpCompletion::Advanced;
    if(i.opcode==Op::FnstenvProtected32){
        const auto& observed=*i.captured_save;
        const U old_cw=read(before,cw),old_sw=read(before,sw);
        if(!masked_cw(observed.serialized_cw)||observed.serialized_cw!=old_cw||
            !masked_cw(observed.post_cw)||observed.post_cw!=old_cw||
            ((U(observed.post_sw)^old_sw)&~0x4700u))
            reject("ENV28 supplied save controls/status are outside the canonical masked domain");
        CandidateNativeEnvFpStore output{};output.byte_writes=observed.byte_writes;
        for(U n=0;n<keys.size();++n){U value=n==0?observed.serialized_cw:n==1?old_sw:read(before,keys[n]);
            if(n==3)value&=0x7FFu;put(output.bytes.data(),offsets[n],width(keys[n]),value);}
        for(U n=0;n<28;++n)if(gap(n)&&output.byte_writes[n])output.bytes[n]=observed.gap_values[n];
        e.writeback=CandidateNativeFpWriteback::Produced;e.result_destination=CandidateNativeFpResultDestination::MemoryOperand;
        e.memory_output=output;append(e,cw,observed.post_cw);append(e,sw,observed.post_sw);
    }else{
        const auto& image=*i.captured_load;
        const U control=get(image.data(),0,2),status=get(image.data(),4,2),loaded_tags=get(image.data(),8,2);
        U tags=0;
        for(U p=0;p<8;++p){U tag=3;
            if(((loaded_tags>>(p*2))&3u)!=3u){const B raw=before.read_field({F::X87PhysicalRegister,std::uint8_t(p)},0,10);
                if(raw.size!=10)reject("ENV28 loaded-nonempty slot requires its complete retained raw80 payload");tag=classify(raw);}
            tags|=tag<<(p*2);}
        for(U n=0;n<keys.size();++n)append(e,keys[n],n==2?tags:get(image.data(),offsets[n],width(keys[n])));
        e.pending_x87_causes_after=std::uint16_t(pending(control,status));
    }
    return e;
}
} // namespace

namespace environment_fp_detail {
void validate_instruction(const I& i){
    validate_profile(i.profile);
    if(i.layout!=CandidateNativeEnvFpLayout::Protected32Operand32)reject("ENV28 requires protected32 operand32 layout");
    switch(i.opcode){
    case Op::FnstenvProtected32:
        if(i.captured_load||!i.captured_save)reject("FNSTENV28 requires only supplied save observations");
        if(!masked_cw(i.captured_save->serialized_cw)||!masked_cw(i.captured_save->post_cw)||(i.captured_save->post_sw&0x8080u))
            reject("ENV28 save observation has noncanonical controls or pending status outside this profile");
        for(U n=0;n<28;++n){const auto& observation=*i.captured_save;const U mask=observation.byte_writes[n];
            if(mask!=0&&mask!=0xFFu)reject("ENV28 memory masks must describe full byte writes or retention");
            if(!gap(n)&&mask!=0xFFu)reject("ENV28 assigned fields must be written completely");
            if(gap(n)&&mask&&observation.gap_known_mask[n]!=0xFFu)reject("ENV28 written gap byte has no genuine value binding");}
        break;
    case Op::FldenvProtected32:{
        if(!i.captured_load||i.captured_save)reject("FLDENV28 requires only its actual owned28-byte input");
        const auto& image=*i.captured_load;const U control=get(image.data(),0,2),status=get(image.data(),4,2);
        if(!canonical_cw(control)||!coherent(control,status))reject("ENV28 load CW/status is noncanonical or incoherent");
        if(get(image.data(),18,2)&0xF800u)reject("ENV28 Intel-layout FOP high five bits must be zero");
        break;}
    default:reject("unsupported ENV28 opcode");
    }
}
void validate_current(const CandidateNativeFpReadView& before){
    const U control=read(before,cw),status=read(before,sw);
    if(!masked_cw(control)||(status&0x8080u))reject("ENV28 current state must be canonical, fully masked and coherent nonpending");
}
void validate_effects(const I& i,const E& e,const CandidateNativeFpReadView& before){
    validate_instruction(i);validate_current(before);
    const bool save=i.opcode==Op::FnstenvProtected32;
    if(e.completion!=CandidateNativeFpCompletion::Advanced||e.delivery||
        e.writeback!=(save?CandidateNativeFpWriteback::Produced:CandidateNativeFpWriteback::None)||
        e.result_destination!=(save?CandidateNativeFpResultDestination::MemoryOperand:CandidateNativeFpResultDestination::None)||
        e.memory_output.has_value()!=save||e.write_count!=(save?2u:8u))
        reject("ENV28 effects have an incorrect completion, output role or exact field count");
    std::array<bool,8> seen{};
    for(U n=0;n<e.write_count;++n){const auto& w=e.writes[n];const auto found=std::find(keys.begin(),keys.end(),w.field);
        if(found==keys.end())reject("ENV28 attempted an unrelated FP/XMM/raw-register write");
        const U slot=U(found-keys.begin());
        if((save&&slot>=2u)||seen[slot]||w.offset||w.captured.size!=width(w.field))reject("ENV28 field delta overlaps or has an incorrect extent/role");
        seen[slot]=true;}
    const E expected=canonical_effects(i,before);
    if(e.pending_x87_causes_after!=expected.pending_x87_causes_after)reject("ENV28 pending audit differs from the loaded state");
    if(save){if(e.memory_output->bytes!=expected.memory_output->bytes||e.memory_output->byte_writes!=expected.memory_output->byte_writes)
        reject("ENV28 store bytes/mask differ from prestate and supplied written-gap observations");}
    for(U n=0;n<e.write_count;++n){const auto& w=e.writes[n];const auto end=expected.writes.begin()+expected.write_count;
        const auto found=std::find_if(expected.writes.begin(),end,[&](const auto& x){return x.field==w.field;});
        if(found==end||!std::equal(found->captured.bytes.begin(),found->captured.bytes.begin()+found->captured.size,w.captured.bytes.begin()))
            reject("ENV28 state delta differs from its exact supplied/classified effect");}
}
} // namespace environment_fp_detail
CandidateNativeEnvFpSourceJoinBackend::CandidateNativeEnvFpSourceJoinBackend(Profile profile):profile_(profile){validate_profile(profile_);}
E CandidateNativeEnvFpSourceJoinBackend::prepare_environment_instruction(const I& i,const CandidateNativeFpReadView& before){
    validate_profile(profile_);environment_fp_detail::validate_instruction(i);environment_fp_detail::validate_current(before);return canonical_effects(i,before);
}
} // namespace fc
