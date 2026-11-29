#include "native_pow_x87_fixture.hpp"
#include <algorithm>
#include <cstring>
#include <intrin.h>

namespace {
using U=std::uint32_t;using W=std::uint64_t;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;
using E=fc::CandidateNativeFpInstructionEffects;using Op=fc::CandidateNativeFpOpcode;
using Profile=fc::CandidateNativeFpX87CompareStatusProfile;
using State=std::array<std::uint8_t,108>;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
using Machine=void(*)(const void*,void*,void*,void*,U*);
constexpr K sw{F::X87StatusWord,0},cw{F::X87ControlWord,0},tw{F::X87TagWord,0};
[[noreturn]]void reject(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
U get(const std::uint8_t* p,U at,U count){U v=0;for(U n=0;n<count;++n)v|=U(p[at+n])<<(8*n);return v;}
void put(std::uint8_t* p,U at,U count,U value){for(U n=0;n<count;++n)p[at+n]=std::uint8_t(value>>(8*n));}
B bits(U value,U count){B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(8*n));return b;}
B bytes(const std::uint8_t* p,U count){B b{};b.size=std::uint8_t(count);std::copy_n(p,count,b.bytes.begin());return b;}
U number(const B& b){return get(b.bytes.data(),0,b.size);}
B raw(W sig,U exponent){B b{};b.size=10;for(U n=0;n<8;++n)b.bytes[n]=std::uint8_t(sig>>(8*n));b.bytes[8]=std::uint8_t(exponent);b.bytes[9]=std::uint8_t(exponent>>8);return b;}
W significand(const B& b){W n=0;for(U k=0;k<8;++k)n|=W(b.bytes[k])<<(8*k);return n;}
enum class Class{Zero,Normal,Denormal,Infinity,Qnan,Snan,Unsupported};
Class kind(const B& b){const U e=get(b.bytes.data(),8,2)&0x7FFF;const W s=significand(b);if(!e)return !s?Class::Zero:Class::Denormal;if(!(s>>63))return Class::Unsupported;if(e!=0x7FFF)return Class::Normal;if(s==0x8000000000000000ULL)return Class::Infinity;return s&0x4000000000000000ULL?Class::Qnan:Class::Snan;}
U classification(const B& b){const auto c=kind(b);return c==Class::Zero?1u:c==Class::Normal?0u:2u;}
void write(E& e,K key,U at,B b){e.writes[e.write_count++]={key,at,b};}
bool same_host(const Image& a,const Image& b){if(!std::equal(a.bytes.begin(),a.bytes.begin()+32,b.bytes.begin())||!std::equal(a.bytes.begin()+160,a.bytes.begin()+288,b.bytes.begin()+160))return false;for(U n=0;n<8;++n)if(!std::equal(a.bytes.begin()+32+n*16,a.bytes.begin()+42+n*16,b.bytes.begin()+32+n*16))return false;return true;}
void seed(State& input,U control,U status){put(input.data(),0,2,control);put(input.data(),2,2,0xFFFF);put(input.data(),4,2,status);put(input.data(),6,2,0xFFFF);put(input.data(),8,2,0xFFFF);put(input.data(),10,2,0xFFFF);put(input.data(),26,2,0xFFFF);for(U n=0;n<8;++n){input[28+n*10+7]=0x80;input[28+n*10+8]=0xFF;input[28+n*10+9]=0x3F;}}

// Every arm owns the whole temporary machine interval. FNINIT is nonwaiting:
// it prevents a pending host exception from being delivered by scratch FRSTOR.
// Only the single pinned numeric opcode runs before the nonwaiting FNSAVE.
extern "C" __declspec(noinline) void native_pow_fld1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD9
        _emit 0xE8
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fcom_st1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD8
        _emit 0xD1
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fcomp_st1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD8
        _emit 0xD9
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fcompp_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDE
        _emit 0xD9
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fucompp_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDA
        _emit 0xE9
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fucomip_st1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDF
        _emit 0xE9
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fsubr_st1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDC
        _emit 0xE1
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_f2xm1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD9
        _emit 0xF0
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fyl2x_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD9
        _emit 0xF1
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_frndint_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xD9
        _emit 0xFC
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline) void native_pow_fucom_st1_machine(const void* input,void* output,void* saved,void* restored,U* flags) {
    __asm {
        mov eax,saved
        fxsave [eax]
        fninit
        mov eax,input
        frstor [eax]
        _emit 0xDD
        _emit 0xE1
        pushfd
        pop edx
        mov eax,flags
        mov [eax],edx
        mov eax,output
        fnsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

constexpr std::array<Machine,11> machines{native_pow_fld1_machine,native_pow_fcom_st1_machine,native_pow_fcomp_st1_machine,native_pow_fcompp_machine,native_pow_fucompp_machine,native_pow_fucomip_st1_machine,native_pow_fsubr_st1_machine,native_pow_f2xm1_machine,native_pow_fyl2x_machine,native_pow_frndint_machine,native_pow_fucom_st1_machine};
U index(Op op){switch(op){case Op::Fld1:return 0;case Op::FcomSt:return 1;case Op::FcompSt:return 2;case Op::Fcompp:return 3;case Op::Fucompp:return 4;case Op::FucomipSt:return 5;case Op::FsubrSt:return 6;case Op::F2xm1:return 7;case Op::Fyl2x:return 8;case Op::Frndint:return 9;case Op::FucomSt:return 10;default:reject("opcode outside eleven pow x87 numerical forms");}}
void request(const I& i){const U n=index(i.opcode);const bool indexed=n==1||n==2||n==5||n==6||n==10;if(i.xmm_destination||i.xmm_source||i.logical_st_index!=(indexed?1u:0u)||i.operand_kind!=fc::CandidateNativeFpOperandKind::None||i.captured_operand.size)reject("pow x87 numerical request has noncanonical operands");if(i.x87_compare_status_profile!=Profile::IntelSdm093&&(n!=5||i.x87_compare_status_profile!=Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv))reject("unrelated or unknown x87 comparison profile");if(i.origin.x87_opcode&&*i.origin.x87_opcode>0x7FF)reject("x87 origin FOP must be an encoded eleven-bit value");}
void control(U value){if((value&0x3F)!=0x3F||!(value&0x40)||(value&~0x1F7Fu)||(value&0x300)==0x100)reject("numerical pow x87 probe needs supported fully masked CW and PC00/10/11");}
void origins(E& e,const I& i){const auto add=[&](F field,std::optional<U> value,U width){if(value)write(e,{field,0},0,bits(*value,width));else e.unbound_environment_fields[e.unbound_environment_count++]={field,0};};add(F::X87InstructionPointer,i.origin.virtual_instruction,4);add(F::X87InstructionSelector,i.origin.code_selector?std::optional<U>{*i.origin.code_selector}:std::nullopt,2);add(F::X87Opcode,i.origin.x87_opcode?std::optional<U>{*i.origin.x87_opcode}:std::nullopt,2);}
NativePowX87HostProfile detect(){
 NativePowX87HostProfile out{};int cpu[4]{};__cpuid(cpu,0);
 std::memcpy(out.vendor.data(),cpu+1,4);std::memcpy(out.vendor.data()+4,cpu+3,4);std::memcpy(out.vendor.data()+8,cpu+2,4);
 __cpuid(cpu,1);out.signature=U(cpu[0]);const U family=(out.signature>>8)&15;
 out.family=family+(family==15?((out.signature>>20)&255):0);
 out.model=((out.signature>>4)&15)|((family==6||family==15)?((out.signature>>12)&0xF0):0);
 out.stepping=out.signature&15;out.hypervisor=(U(cpu[2])>>31)!=0;
 if((U(cpu[3])&((1u<<0)|(1u<<15)|(1u<<24)|(1u<<26)))!=((1u<<0)|(1u<<15)|(1u<<24)|(1u<<26)))reject("pow numerical fixture requires FPU/CMOV/FXSR/SSE2 host support");
 if(out.hypervisor){__cpuid(cpu,0x40000000);out.hypervisor_max_leaf=U(cpu[0]);std::memcpy(out.hypervisor_vendor.data(),cpu+1,4);std::memcpy(out.hypervisor_vendor.data()+4,cpu+2,4);std::memcpy(out.hypervisor_vendor.data()+8,cpu+3,4);}
 bool intel=true,zero=true,intel_denormal=true,observed=true,restored_all=true;
 for(U top:{0u,7u})for(U c1=0;c1<2;++c1)for(U shape=0;shape<10;++shape){
  State input{},after{};seed(input,0x37F,(top<<11)|0x4500|(c1<<9));U tags=0xFFFF;
  const B a=shape==1?raw(0xC000000000000001ULL,0x7FFF):shape==2?raw(0x8000000000000001ULL,0x7FFF):shape==3?raw(0x4000000000000000ULL,0x3FFF):shape==6?raw(1,0):shape==7?raw(0x8000000000000000ULL,0):shape>=8?raw(0x8000000000000000ULL,0x4000):raw(0x8000000000000000ULL,0x3FFF);
  const B b=shape==8?raw(1,0):shape==9?raw(0x8000000000000000ULL,0):raw(0x8000000000000000ULL,0x4000);
  for(U k=0;k<2;++k){const B& value=k?b:a;const bool empty=(shape==4&&k==0)||(shape==5&&k==1);const U physical=(top+k)&7;tags=(tags&~(3u<<(physical*2)))|((empty?3u:classification(value))<<(physical*2));std::copy_n(value.bytes.begin(),10,input.begin()+28+k*10);}
  put(input.data(),8,2,tags);Image saved,restored;U flags=0;machines[5](input.data(),after.data(),saved.bytes.data(),restored.bytes.data(),&flags);++out.admission_instructions;
  restored_all=restored_all&&same_host(saved,restored);const U status=get(after.data(),4,2);const bool fault=shape==4||shape==5;
  const U expected_flags=shape==0||shape==6||shape==7?1u:shape>=8?0u:0x45u;
  const bool shared=(flags&0x8D5)==expected_flags&&(status&0x4500)==0x4500&&((status>>11)&7)==((top+1)&7)&&((get(after.data(),8,2)>>(top*2))&3)==3&&((status&0x40)==(fault?0x40u:0u));
  if(shape>=6){intel_denormal=intel_denormal&&shared&&(status&0x3F)==0;if(!c1)intel_denormal=intel_denormal&&!(status&0x200);observed=observed&&shared&&(status&0x3F)==2&&((status&0x200)==(c1<<9));}
  else{const bool causes=(status&0x3F)==(shape>=2?1u:0u);intel=intel&&shared&&causes&&!(status&0x200);observed=observed&&shared&&causes&&((status&0x200)==(fault?0u:c1<<9));if(!c1||fault)zero=zero&&shared&&causes&&!(status&0x200);}
 }
 out.admission_host_restored=restored_all;if(!restored_all)reject("native admission probe failed full host FP restoration");
 out.intel_fucomip_admitted=intel;out.zero_c1_fucomip_admitted=zero;out.intel_denormal_fucomip_admitted=intel_denormal;
 out.observed_fucomip_admitted=observed&&out.signature==0x00B40F40&&out.hypervisor&&out.hypervisor_max_leaf==0x4000000C&&std::strcmp(out.vendor.data(),"AuthenticAMD")==0&&std::strcmp(out.hypervisor_vendor.data(),"Microsoft Hv")==0;
 return out;
}
} // namespace
NativePowX87Fixture::NativePowX87Fixture():profile(detect()){}
fc::CandidateNativeFpInstructionEffects NativePowX87Fixture::prepare_instruction(const I& i,const fc::CandidateNativeFpReadView& before){
 request(i);const U n=index(i.opcode);E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;
 const auto read=[&](K key,U at,U count){return number(before.read_field(key,at,count));};
 const U status=read(sw,0,2),top=(status>>11)&7,other=(top+1)&7,pushed=(top+7)&7;
 std::optional<U> supplied_control;const auto controls=[&](){if(!supplied_control)supplied_control=read(cw,0,2);return *supplied_control;};
 const U pending=(status&0x3F)?status&~controls()&0x3F:0;
 if(pending){e.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;e.detected_x87_causes=std::uint16_t{0};e.pending_x87_causes_after=std::uint16_t(pending);e.delivery=fc::CandidateNativeFpDelivery{16,std::uint16_t(status),0,pending,i.origin,{}};return e;}
 if(status&0x8080)reject("pow numerical fixture needs coherent prior pending status");
 const bool flags_compare=n==5,compare=n==1||n==2||n==3||n==4||flags_compare||n==10;
 const bool observed=i.x87_compare_status_profile==Profile::ObservedAmdFamily26Model68Stepping0MicrosoftHv;
 if(observed&&!profile.observed_fucomip_admitted)reject("requested Microsoft-Hv comparison profile is not admitted by measured host probes");
 const bool arithmetic=!compare&&n!=0;
 if(arithmetic||observed)control(controls());
 std::array<std::optional<U>,2> tag_bytes{};
 const auto tag_byte=[&](U at){if(!tag_bytes[at])tag_bytes[at]=read(tw,at,1);return *tag_bytes[at];};
 const auto tag=[&](U physical){return (tag_byte(physical/4)>>((physical%4)*2))&3;};
 U input_tags=0xFFFF;
 const auto occupy=[&](U physical){const U t=tag(physical);input_tags=(input_tags&~(3u<<(physical*2)))|(t<<(physical*2));return t;};
 const U primary_tag=occupy(n==0?pushed:top);bool fault=n==0?primary_tag!=3:primary_tag==3;
 const bool binary=n!=0&&n!=7&&n!=9;
 if(binary&&!fault)fault=occupy(other)==3;
 if(flags_compare&&!profile.intel_fucomip_admitted&&!observed){if(!profile.zero_c1_fucomip_admitted||(!fault&&(status&0x200)))reject("Intel C1zero request is incompatible with measured nonempty C1one host behavior");}
 const U pops=(n==3||n==4)?2u:(n==2||n==5||n==8)?1u:0u;
 const U destination=n==0?pushed:(n==6||n==8)?other:top;
 std::array<bool,8> touched{};if(!compare)touched[destination]=true;for(U k=0;k<pops;++k)touched[(top+k)&7]=true;
 for(U p=0;p<8;++p)if(touched[p])(void)tag_byte(p/4);
 State input{},after{};B first{},second{};
 if(!fault&&n!=0){first=before.read_field({F::X87PhysicalRegister,std::uint8_t(top)},0,10);if(binary)second=before.read_field({F::X87PhysicalRegister,std::uint8_t(other)},0,10);}
 if(fault)control(controls());
 if(flags_compare&&!fault&&!observed&&!profile.intel_denormal_fucomip_admitted&&(kind(first)==Class::Denormal||kind(second)==Class::Denormal))reject("Intel IE-only profile is incompatible with measured denormal DE before hardware");
 if(compare&&!fault){const auto cause=[&](const B& value){const Class c=kind(value);return c==Class::Snan||c==Class::Unsupported||((n==1||n==2||n==3)&&c==Class::Qnan)||(n!=5&&c==Class::Denormal);};if(cause(first)||cause(second))control(controls());}
 if(n==7&&!fault){const Class c=kind(first);const U exp=get(first.bytes.data(),8,2)&0x7FFF;if(c==Class::Infinity||((c==Class::Normal||c==Class::Denormal)&&(exp>0x3FFF||(exp==0x3FFF&&significand(first)>0x8000000000000000ULL))))reject("F2XM1 finite source outside [-1,+1] is not a numerical observation contract");}
 const U control_word=supplied_control.value_or(0x37F);control(control_word);seed(input,control_word,status&~0x3Fu);put(input.data(),8,2,input_tags);
 if(first.size)std::copy_n(first.bytes.begin(),10,input.begin()+28);if(second.size)std::copy_n(second.bytes.begin(),10,input.begin()+38);
 Image saved,restored;U condition=0;machines[n](input.data(),after.data(),saved.bytes.data(),restored.bytes.data(),&condition);++instructions;++executions[n];last_host_restored=same_host(saved,restored);if(!last_host_restored)reject("pow instruction failed full host FP restoration");
 U after_status=get(after.data(),4,2);const U causes=after_status&0x3F;after_status|=status&0x3F;write(e,sw,0,bits(after_status,2));
 const U new_top=(after_status>>11)&7;
 if(!compare)write(e,{F::X87PhysicalRegister,std::uint8_t(destination)},0,bytes(after.data()+28+((destination+8-new_top)&7)*10,10));
 const U hardware_tags=get(after.data(),8,2);
 for(U byte=0;byte<2;++byte){U mask=0;for(U k=0;k<4;++k)if(touched[byte*4+k])mask|=3u<<(k*2);if(mask)write(e,tw,byte,bits((tag_byte(byte)&~mask)|((hardware_tags>>(byte*8))&mask),1));}
 e.detected_x87_causes=std::uint16_t(causes);e.pending_x87_causes_after=std::uint16_t{0};if(flags_compare)e.conditions={0x8D5,condition&0x8D5,0};origins(e,i);return e;
}
