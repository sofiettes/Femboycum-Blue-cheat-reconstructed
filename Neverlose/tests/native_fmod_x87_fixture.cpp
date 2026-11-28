#include "native_fmod_x87_fixture.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <intrin.h>
namespace {
using U=std::uint32_t;using W=std::uint64_t;using F=fc::CandidateNativeFpField;
using K=fc::CandidateNativeFpFieldKey;using B=fc::CandidateNativeFpBytes;
using O=fc::CandidateNativeFpOpcode;using E=fc::CandidateNativeFpInstructionEffects;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
[[noreturn]]void reject(const char* text){throw fc::UnsupportedCandidateNativeAbiPath(text);}
U word(const B& b){U n=0;for(U k=0;k<b.size&&k<4;++k)n|=U(b.bytes[k])<<(8*k);return n;}
B value(U n,U width){B b{};b.size=std::uint8_t(width);for(U k=0;k<width;++k)b.bytes[k]=std::uint8_t(n>>(8*k));return b;}
B capture(const std::uint8_t* p,U n){B b{};b.size=std::uint8_t(n);std::copy_n(p,n,b.bytes.begin());return b;}
U get(const std::uint8_t* p,U a,U n){U v=0;for(U k=0;k<n;++k)v|=U(p[a+k])<<(8*k);return v;}
void put(std::uint8_t* p,U a,U n,U v){for(U k=0;k<n;++k)p[a+k]=std::uint8_t(v>>(8*k));}
struct alignas(16) Image{std::array<std::uint8_t,512>b{};};
void write(E& e,K k,U offset,B b){e.writes[e.write_count++]={k,offset,b};}
void output(E& e,B b,fc::CandidateNativeFpResultDestination d=fc::CandidateNativeFpResultDestination::MemoryOperand){e.writeback=fc::CandidateNativeFpWriteback::Produced;e.result_destination=d;e.result=b;}
bool control(O o){return o==O::Fnstcw||o==O::FnstswAx||o==O::FnstswMemory16||o==O::Wait||o==O::Fldcw;}
bool memory(O o){return o==O::Fld64||o==O::Fld80||o==O::Fst64||o==O::Fstp64||o==O::Fstp32||o==O::Fstp80||o==O::Fcomp64||o==O::Fmul64;}
void origins(E& e,const fc::CandidateNativeFpInstruction& i){
 const auto add=[&](F f,std::optional<U> n,U width){if(n)write(e,{f,0},0,value(*n,width));else e.unbound_environment_fields[e.unbound_environment_count++]={f,0};};
 add(F::X87InstructionPointer,i.origin.virtual_instruction,4);add(F::X87InstructionSelector,i.origin.code_selector?std::optional<U>{*i.origin.code_selector}:std::nullopt,2);add(F::X87Opcode,i.origin.x87_opcode?std::optional<U>{*i.origin.x87_opcode}:std::nullopt,2);
 if(memory(i.opcode)){add(F::X87DataPointer,i.origin.memory_token,4);add(F::X87DataSelector,i.origin.data_selector?std::optional<U>{*i.origin.data_selector}:std::nullopt,2);}
}
}
fc::CandidateNativeFpInstructionEffects NativeFmodX87Fixture::prepare_instruction(
 const fc::CandidateNativeFpInstruction& i,const fc::CandidateNativeFpReadView& before){
 using namespace fc;const O op=i.opcode;E e{};e.completion=CandidateNativeFpCompletion::Advanced;
 const auto read=[&](K k,U offset,U n){return word(before.read_field(k,offset,n));};
 if(op==O::Fnstcw){output(e,before.read_field(cw,0,2));return e;}
 if(op==O::FnstswAx||op==O::FnstswMemory16){output(e,before.read_field(sw,0,2),op==O::FnstswAx?CandidateNativeFpResultDestination::LowAx:CandidateNativeFpResultDestination::MemoryOperand);return e;}
 const U status=read(sw,0,2),top=(status>>11)&7;
 std::optional<U> supplied_control;
 const auto controls=[&](){if(!supplied_control)supplied_control=read(cw,0,2);return *supplied_control;};
 const U pending=(status&0x3Fu)?status&~controls()&0x3Fu:0;
 if(pending){e.completion=CandidateNativeFpCompletion::ExceptionDelivered;e.detected_x87_causes=std::uint16_t{0};e.pending_x87_causes_after=std::uint16_t(pending);e.delivery=CandidateNativeFpDelivery{16,std::uint16_t(status),0,pending,i.origin,{}};return e;}
 if(status&0x8080u)reject("one-instruction fixture requires coherent before pending status");
 if(op==O::Wait)return e;
 const bool sign=op==O::Fabs||op==O::Fchs,exam=op==O::Fxam;
 U control_word=(sign||exam)?supplied_control.value_or(0x37F):controls();
 if((control_word&0x3Fu)!=0x3Fu||!(control_word&0x40u)||(control_word&~0x1F7Fu)||(control_word&0x300u)==0x100u)reject("numerical fixture requires supported fully masked x87 controls and PC00/10/11; unmasked cases use protocol evidence");
 std::array<std::optional<U>,2> tag_bytes{};
 const auto tag_byte=[&](U n){if(!tag_bytes[n])tag_bytes[n]=read(tw,n,1);return *tag_bytes[n];};
 const auto tag=[&](U physical){return (tag_byte(physical/4)>>((physical%4)*2))&3u;};
 std::array<std::uint8_t,108> input{},after{};U input_tags=0xFFFF;
 put(input.data(),0,2,control_word);put(input.data(),2,2,0xFFFF);put(input.data(),4,2,op==O::Fldcw?status:status&~0x3Fu);put(input.data(),6,2,0xFFFF);put(input.data(),10,2,0xFFFF);put(input.data(),26,2,0xFFFF);
 for(U n=0;n<8;++n){input[28+n*10+7]=0x80;input[28+n*10+8]=0xFF;input[28+n*10+9]=0x3F;}
 const auto occupancy=[&](U physical){const U t=tag(physical);input_tags=(input_tags&~(3u<<(physical*2)))|(t<<(physical*2));return t;};
 const auto use=[&](U logical,bool only_sign=false,bool empty_sign=false){const U physical=(top+logical)&7,t=occupancy(physical);if(t!=3){const auto raw=before.read_field({F::X87PhysicalRegister,std::uint8_t(physical)},only_sign?9u:0u,only_sign?1u:10u);std::copy_n(raw.bytes.begin(),raw.size,input.begin()+28+logical*10+(only_sign?9:0));}else if(empty_sign)input[28+logical*10+9]=std::uint8_t(read({F::X87PhysicalRegister,std::uint8_t(physical)},9,1));};
 const bool loading=op==O::Fld64||op==O::Fld80||op==O::FldSt||op==O::Fldz;
 const bool popping=op==O::Fstp64||op==O::Fstp32||op==O::Fstp80||op==O::FstpSt||op==O::Fcomp64||op==O::FaddpSt;
 if(op==O::Fldcw){if(i.captured_operand.size!=2||(word(i.captured_operand)&0x300u)==0x100u)reject("FLDCW needs captured2 and supported precision profile");}
 else if(loading){const U target=(top+7)&7,t=occupancy(target);if(op==O::FldSt){if(i.logical_st_index>=8)reject("FLD ST index invalid");const U source_tag=occupancy((top+i.logical_st_index)&7);if(t==3&&source_tag!=3)use(i.logical_st_index);}else if(op==O::Fld64||op==O::Fld80){if(i.captured_operand.size!=(op==O::Fld64?8u:10u))reject("FLD memory extent invalid");}}
 else if(sign||exam)use(0,sign,exam);
 else {use(0);if(op==O::FxchSt||op==O::FaddpSt){if(i.logical_st_index>=8)reject("binary ST index invalid");use(i.logical_st_index);}else if(op==O::Fscale||op==O::Fprem)use(1);}
 if(sign&&tag(top)==3){control_word=controls();if((control_word&0x3Fu)!=0x3Fu)reject("stack-fault hardware probe requires masked invalid");put(input.data(),0,2,control_word);}
 put(input.data(),8,2,input_tags);
 if((op==O::Fcomp64||op==O::Fmul64)&&i.captured_operand.size!=8)reject("memory arithmetic needs captured8");
 const bool accepted=control(op)||memory(op)||op==O::FldSt||op==O::Fldz||op==O::Fabs||op==O::Fchs||op==O::Fscale||op==O::Fxam||op==O::Fprem||op==O::FaddpSt||op==O::FxchSt||op==O::FstpSt;
 if(!accepted)reject("opcode outside one-instruction fmod fixture");
 Image host,restored;_fxsave(host.b.data());const auto* input_image=input.data();auto* output_image=after.data();const auto* saved=host.b.data();auto* restored_ptr=restored.b.data();auto* operand=i.captured_operand.bytes.data();std::array<std::uint8_t,10> result{};auto* destination=result.data();
 // Protected32 FRSTOR/FNSAVE preserve the complete extended register image.
 // Only touched virtual tag slots are overlaid below: FRSTOR may normalize
 // nonempty class tags, which must not silently rewrite unrelated metadata.
 // The selected switch arm contains exactly one requested instruction.
 __asm {fninit}
 __asm {mov eax,input_image}
 __asm {frstor [eax]}
 switch(op){
 case O::Fldcw:__asm{mov eax,operand}__asm{fldcw word ptr[eax]}break;
 case O::Fld64:__asm{mov eax,operand}__asm{fld qword ptr[eax]}break;
 case O::Fld80:__asm{mov eax,operand}__asm{fld tbyte ptr[eax]}break;
 case O::Fst64:__asm{mov eax,destination}__asm{fst qword ptr[eax]}break;
 case O::Fstp64:__asm{mov eax,destination}__asm{fstp qword ptr[eax]}break;
 case O::Fstp32:__asm{mov eax,destination}__asm{fstp dword ptr[eax]}break;
 case O::Fstp80:__asm{mov eax,destination}__asm{fstp tbyte ptr[eax]}break;
 case O::FldSt:switch(i.logical_st_index){
 #define FLD_ARM(n) case n:__asm{fld st(n)}break;
 FLD_ARM(0) FLD_ARM(1) FLD_ARM(2) FLD_ARM(3) FLD_ARM(4) FLD_ARM(5) FLD_ARM(6) FLD_ARM(7)
 #undef FLD_ARM
 }break;
 case O::FaddpSt:switch(i.logical_st_index){
 #define ADD_ARM(n) case n:__asm{faddp st(n),st(0)}break;
 ADD_ARM(0) ADD_ARM(1) ADD_ARM(2) ADD_ARM(3) ADD_ARM(4) ADD_ARM(5) ADD_ARM(6) ADD_ARM(7)
 #undef ADD_ARM
 }break;
 case O::FxchSt:switch(i.logical_st_index){
 #define XCH_ARM(n) case n:__asm{fxch st(n)}break;
 XCH_ARM(0) XCH_ARM(1) XCH_ARM(2) XCH_ARM(3) XCH_ARM(4) XCH_ARM(5) XCH_ARM(6) XCH_ARM(7)
 #undef XCH_ARM
 }break;
 case O::FstpSt:switch(i.logical_st_index){
 #define STP_ARM(n) case n:__asm{fstp st(n)}break;
 STP_ARM(0) STP_ARM(1) STP_ARM(2) STP_ARM(3) STP_ARM(4) STP_ARM(5) STP_ARM(6) STP_ARM(7)
 #undef STP_ARM
 }break;
 case O::Fldz:__asm{fldz}break;
 case O::Fabs:__asm{fabs}break;
 case O::Fchs:__asm{fchs}break;
 case O::Fscale:__asm{fscale}break;
 case O::Fxam:__asm{fxam}break;
 case O::Fprem:__asm{fprem}break;
 case O::Fcomp64:__asm{mov eax,operand}__asm{fcomp qword ptr[eax]}break;
 case O::Fmul64:__asm{mov eax,operand}__asm{fmul qword ptr[eax]}break;
 default:break;
 }
 __asm{mov eax,output_image}__asm{fnsave [eax]}
 __asm{mov eax,saved}__asm{fxrstor [eax]}
 __asm{mov eax,restored_ptr}__asm{fxsave [eax]}
 ++instructions;last_host_restored=std::equal(host.b.begin(),host.b.begin()+28,restored.b.begin())&&std::equal(host.b.begin()+160,host.b.begin()+288,restored.b.begin()+160);
 for(U n=0;n<8;++n)last_host_restored=last_host_restored&&std::equal(host.b.begin()+32+n*16,host.b.begin()+42+n*16,restored.b.begin()+32+n*16);
 U after_status=get(after.data(),4,2);const U detected=after_status&0x3Fu;
 if(op!=O::Fldcw)after_status|=status&0x3Fu;
 write(e,sw,0,value(after_status,2));
 if(op==O::Fldcw){write(e,cw,0,capture(after.data(),2));e.pending_x87_causes_after=std::uint16_t(after_status&~get(after.data(),0,2)&0x3Fu);return e;}
 std::array<bool,8> changed{};std::array<bool,8> touched{};const U new_top=(after_status>>11)&7;
 if(loading)changed[(top+7)&7]=touched[(top+7)&7]=true;
 else if(op==O::Fscale||op==O::Fprem||op==O::Fmul64)changed[top]=touched[top]=true;
 else if(op==O::FaddpSt)changed[(top+i.logical_st_index)&7]=touched[(top+i.logical_st_index)&7]=true;
 else if(op==O::FxchSt)changed[top]=touched[top]=changed[(top+i.logical_st_index)&7]=touched[(top+i.logical_st_index)&7]=true;
 else if(op==O::FstpSt)changed[(top+i.logical_st_index)&7]=touched[(top+i.logical_st_index)&7]=true;
 else if(sign&&tag(top)==3)changed[top]=touched[top]=true;
 if(popping)touched[top]=true;
 for(U physical=0;physical<8;++physical)if(changed[physical])write(e,{F::X87PhysicalRegister,std::uint8_t(physical)},0,capture(after.data()+28+((physical+8-new_top)&7)*10,10));
 if(sign&&tag(top)!=3)write(e,{F::X87PhysicalRegister,std::uint8_t(top)},9,capture(after.data()+28+9,1));
 const U hardware_tags=get(after.data(),8,2);
 U next_full_tags=0;
 for(U n=0;n<2;++n){U mask=0;for(U k=0;k<4;++k)if(touched[n*4+k])mask|=3u<<(k*2);if(mask||op==O::Fld80||op==O::Fstp80){const U next=(tag_byte(n)&~mask)|((hardware_tags>>(n*8))&mask);if(op==O::Fld80||op==O::Fstp80)next_full_tags|=next<<(n*8);else write(e,tw,n,value(next,1));}}
 if(op==O::Fld80||op==O::Fstp80)write(e,tw,0,value(next_full_tags,2));
 e.detected_x87_causes=std::uint16_t(detected);e.pending_x87_causes_after=std::uint16_t{0};
 if(op==O::Fst64||op==O::Fstp64||op==O::Fstp32||op==O::Fstp80)output(e,capture(result.data(),op==O::Fstp80?10u:op==O::Fstp32?4u:8u));
 origins(e,i);return e;
}
