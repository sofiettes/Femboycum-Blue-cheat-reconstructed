#include "ucomiss_fixture_fp.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <vector>
#include <xmmintrin.h>

namespace {
using namespace fc;
using U=std::uint32_t; using W=std::uint64_t;
using O=CandidateNativeFpOpcode; using F=CandidateNativeFpField; using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes; using I=CandidateNativeFpInstruction; using E=CandidateNativeFpInstructionEffects;
using C=CandidateNativeFpCompletion; using WB=CandidateNativeFpWriteback; using D=CandidateNativeFpResultDestination;
constexpr K mx{F::Mxcsr,0}, x0{F::XmmRegister,0}, x1{F::XmmRegister,1};
constexpr U flags=0x8D5;
int checks=0;
constexpr O old_values[]={O::Stmxcsr,O::Fnstcw,O::Wait,O::Fldcw,O::FnstswAx,O::Fld64,O::Fst64,O::Fstp64,O::Fstp32,
 O::Frndint,O::FxchSt,O::FaddSt,O::FucomSt,O::FstpSt,O::Addsd,O::CmpNlePd,O::Ucomisd,O::Cvtsi2ss,O::Mulss,O::Cvtss2sd,O::Cvttss2si};
static_assert([]{for(int n=0;n<21;++n)if(static_cast<int>(old_values[n])!=n)return false;return true;}());
static_assert(static_cast<int>(O::Ucomiss)==21);
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn action,const char* why){bool hit=false;try{action();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bits(U value){B out{};out.size=4;for(U n=0;n<4;++n)out.bytes[n]=static_cast<std::uint8_t>(value>>(n*8));return out;}
U word(B bytes){check(bytes.size==4,"exact four-byte observation");U out=0;for(U n=0;n<4;++n)out|=U(bytes.bytes[n])<<(n*8);return out;}
void set(CandidateNativeFpState& fp,K field,U value){const B b=bits(value);fp.write_field(field,0,{b.bytes.data(),4});}
I compare(U site=0x414AB63F){I i{};i.opcode=O::Ucomiss;i.origin.evidence_instruction=site;i.xmm_destination=0;i.xmm_source=1;i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;return i;}
struct Inputs:CandidateNativeFpInputs {
 U left=0x3F800000,right=0x40000000,control=0x1F80;int unavailable=-1,short_field=-1;U short_size=3;
 bool phase_only=false,upper_available=false;
 std::vector<std::tuple<W,K,U,U>> reads;std::array<std::uint8_t,16> scratch{};
 std::span<const std::uint8_t> get(W phase,K field,U offset,U count){
  reads.emplace_back(phase,field,offset,count);
  if((phase_only&&phase!=1)||(!phase_only&&phase!=0))throw UnsupportedCandidateNativeAbiPath("wrong FP input phase");
  if(upper_available&&field==x0&&offset>=4&&offset+count<=16){for(U n=0;n<count;++n)scratch[n]=static_cast<std::uint8_t>(0x40+offset+n);return{scratch.data(),count};}
  const int number=field==mx?0:(field==x0?1:(field==x1?2:-1));
  if(number<0||number==unavailable||offset!=0||count!=4)throw UnsupportedCandidateNativeAbiPath("unused or missing sparse FP field");
  const B b=bits(number==0?control:(number==1?left:right));scratch=b.bytes;
  return{scratch.data(),number==short_field?short_size:count};
 }
 std::span<const std::uint8_t> bytes_at_entry(K f,U o,U n)override{return get(0,f,o,n);}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K f,U o,U n)override{return get(p.ordinal,f,o,n);}
};
struct Numeric {U conditions,status;};
Numeric numeric(U left,U right,U control,U expected_flags,U expected_status){
 Inputs input;input.left=left;input.right=right;input.control=control;
 CandidateNativeFpState fp(input,101);CandidateNativeConditionState cond(101);fixtures::UcomissFixtureFp backend;
 cond.apply({flags,0x895,0});const U host=_mm_getcsr();auto ticket=fp.prepare_instruction(compare(),backend,cond);
 check(ticket.completion()==C::Advanced&&ticket.writeback()==WB::None&&ticket.result_destination()==D::None&&ticket.result_bytes().size==0,"UCOMISS advances without numeric output");
 check(cond.read(flags)==0x895,"compare conditions await joint commit");
 check(word(fp.read_field(mx,0,4))==control,"MXCSR status awaits joint commit");
 const auto writes=ticket.condition_writes();check(writes.known_mask==flags&&writes.undefined_mask==0&&writes.value==expected_flags,"literal architectural condition oracle");
 fp.commit_instruction(ticket,cond);const U status=word(fp.read_field(mx,0,4));
 check(cond.read(flags)==expected_flags,"joint commit publishes all six compare flags");
 check((status&0x3F)==expected_status,"literal sticky/exception status oracle");
 check((status&~0x3Fu)==(control&~0x3Fu),"actual MXCSR controls retained");
 check(_mm_getcsr()==host,"authored host MXCSR restored");
 check(word(fp.read_field(x0,0,4))==left&&word(fp.read_field(x1,0,4))==right,"no source XMM destination changed");
 check(input.reads.size()==3&&std::all_of(input.reads.begin(),input.reads.end(),[](const auto& r){return std::get<2>(r)==0&&std::get<3>(r)==4;}),"only two low32 and MXCSR acquired");
 rejected([&]{fp.read_field(x0,4,12);},"unused source upper lanes remain unbound, not hardware placeholders");
 return{expected_flags,status};
}
void numeric_oracles(){
 struct T{U left,right,condition,status;};
 const T cases[]={
  {0x40000000,0x3F800000,0,0},{0x3F800000,0x40000000,1,0},{0x3FC00000,0x3FC00000,0x40,0},
  {0xBF800000,0xC0000000,0,0},{0xC0000000,0xBF800000,1,0},
  {0,0x80000000,0x40,0},{0x80000000,0,0x40,0},{0,0,0x40,0},{0x80000000,0x80000000,0x40,0},
  {0x7F800000,0x7F800000,0x40,0},{0xFF800000,0xFF800000,0x40,0},{0x7F800000,0xFF800000,0,0},
  {0xFF800000,0x7F800000,1,0},{0x7F800000,0x7F7FFFFF,0,0},{0xFF800000,0xFF7FFFFF,1,0},
  {0x7FC12345,0x3F800000,0x45,0},{0x3F800000,0x7FC12345,0x45,0},{0xFFC12345,0,0x45,0},{0,0xFFC12345,0x45,0},
  {0x7F812345,0x3F800000,0x45,1},{0x3F800000,0x7F812345,0x45,1},{0xFF812345,0,0x45,1},{0,0xFF812345,0x45,1},
  {1,0,0,2},{0,1,1,2},{0x80000001,0,1,2},{0,0x80000001,0,2},{3,1,0,2},{0x00800000,1,0,2}};
 for(const auto& t:cases)numeric(t.left,t.right,0x1F80,t.condition,t.status);
 for(const auto& t:cases)if((t.left&0x7FFFFFFF)<0x00800000&&(t.right&0x7FFFFFFF)<0x00800000)
  numeric(t.left,t.right,0x1FC0,0x40,0);
 for(U rc:{0u,0x2000u,0x4000u,0x6000u})for(U ftz:{0u,0x8000u})
  numeric(0x3F800000,0x40000000,0x1F95|rc|ftz,1,0x15);
 numeric(0x7F812345,0,0x1F94,0x45,0x15);
 numeric(1,0,0x1F91,0,0x13);
 numeric(1,0,0x1FC2,0x40,2);
 numeric(0x7FC12345,0,0x1F81,0x45,1);
}
struct Protocol:CandidateNativeFpInstructionBackend {
 std::function<E()> action;
 E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{return action();}
};
E valid(){E e{};e.completion=C::Advanced;e.write_count=1;e.writes[0]={mx,0,bits(0x1F80)};e.conditions={flags,0x40,0};return e;}
void malformed_effects(){
 for(unsigned fault=0;fault<25;++fault){Inputs input;CandidateNativeFpState fp(input,201);CandidateNativeConditionState cond(201);Protocol backend;
  cond.apply({flags,0x895,0});backend.action=[=]{auto e=valid();switch(fault){
   case 0:e.write_count=0;break;case 1:e.writes[1]=e.writes[0];e.write_count=2;break;
   case 2:e.writes[0].captured.size=2;break;case 3:e.writes[0].offset=1;break;
   case 4:e.writes[0].field=x0;break;case 5:e.writes[0].field={F::X87StatusWord,0};e.writes[0].captured.size=2;break;
   case 6:e.writes[0].field={F::X87ControlWord,0};e.writes[0].captured.size=2;break;
   case 7:e.unbound_environment_fields[0]={F::X87Opcode,0};e.unbound_environment_count=1;break;
   case 8:e.detected_x87_causes=std::uint16_t(1);break;case 9:e.pending_x87_causes_after=std::uint16_t(1);break;
   case 10:e.writeback=WB::Suppressed;break;
   case 11:e.writeback=WB::Produced;e.result_destination=D::MemoryOperand;e.result=bits(1);break;
   case 12:e.result_destination=D::FullGp32;e.result=bits(1);break;
   case 13:e.conditions.known_mask=0;break;case 14:e.conditions.known_mask&=~1u;e.conditions.undefined_mask=1;break;
   case 15:e.conditions.value=0x80;break;case 16:e.conditions.value=0x800;break;case 17:e.conditions.value=0x10;break;
   case 18:e.conditions.value=4;break;case 19:e.conditions.value=0x41;break;case 20:e.conditions.value=0x1000;break;
   case 21:e.result=bits(0);break;case 22:e.completion=C::Unspecified;break;
   case 23:e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,compare().origin,{}};break;
   default:e.writes[0].field.index=1;break;}return e;};
  rejected([&]{fp.prepare_instruction(compare(),backend,cond);},"malformed new compare effect rejected");
  check(cond.read(flags)==0x895&&input.reads.empty(),"rejected protocol effect has no condition or input effects");
 }
 for(U truth:{0u,1u,0x40u,0x45u}){Inputs in;CandidateNativeFpState fp(in,202);CandidateNativeConditionState cond(202);Protocol b;b.action=[=]{auto e=valid();e.conditions.value=truth;return e;};
  auto t=fp.prepare_instruction(compare(),b,cond);fp.commit_instruction(t,cond);check(cond.read(flags)==truth,"four exact normal truth-table shapes accepted");}
}
void missing_inputs_and_requests(){
 fixtures::UcomissFixtureFp backend;
 for(int which=0;which<3;++which)for(U extent:{0u,1u,2u,3u,4u}){Inputs in;in.short_field=which;in.short_size=extent;if(extent==4)in.unavailable=which;
  CandidateNativeFpState fp(in,301);CandidateNativeConditionState cond(301);cond.apply({flags,0x895,0});
  rejected([&]{fp.prepare_instruction(compare(),backend,cond);},"missing or short actual compare operand fails at consumption");
  check(cond.read(flags)==0x895,"failed operand acquisition leaves conditions unchanged");
  check(in.reads.size()==static_cast<std::size_t>(which+1),"consumption stops at the missing field without upper/x87 queries");}
 for(U control:{0u,0x1F00u,0x1D80u,0x80001F80u}){Inputs in;in.control=control;CandidateNativeFpState fp(in,302);CandidateNativeConditionState cond(302);
  rejected([&]{fp.prepare_instruction(compare(),backend,cond);},"unmasked or unsupported MXCSR is not silently masked and executed");}
 for(unsigned bad=0;bad<6;++bad){Inputs in;CandidateNativeFpState fp(in,303);CandidateNativeConditionState cond(303);auto i=compare();
  switch(bad){case 0:i.operand_kind=CandidateNativeFpOperandKind::None;break;
   case 1:i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(1);i.origin.memory_token=0x880;break;
   case 2:i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;i.captured_operand=bits(1);break;
   case 3:i.captured_operand.size=1;break;case 4:i.xmm_destination=8;break;default:i.xmm_source=8;break;}
  rejected([&]{fp.prepare_instruction(i,backend,cond);},"register-register request shape is exact");check(in.reads.empty(),"bad request rejected before any FP input");}
}
void protocol_delivery(){
 // Synthetic protocol delivery only, never a claim of host unmasked #XM parity.
 for(bool prior_known:{false,true}){Inputs input;CandidateNativeFpState fp(input,401);CandidateNativeConditionState cond(401);Protocol backend;
  if(prior_known)cond.apply({flags,0x895,0});const auto i=compare();
  backend.action=[=]{auto e=valid();e.completion=C::ExceptionDelivered;e.conditions={};e.writes[0].captured=bits(0x1F81);
   e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,i.origin,{}};return e;};
  auto ticket=fp.prepare_instruction(i,backend,cond);check(ticket.completion()==C::ExceptionDelivered,"represented delivery leaves normal compare flow");
  bool ordinary=false;if(ticket.completion()==C::ExceptionDelivered)fp.commit_instruction(ticket,cond);else ordinary=true;
  check(!ordinary&&word(fp.read_field(mx,0,4))==0x1F81,"delivery commits status without ordinary compare destination");
  if(prior_known)check(cond.read(flags)==0x895,"delivered UCOMISS preserves previous flags exactly");
  else rejected([&]{cond.read(1);},"delivery preserves unavailable flags rather than inventing compare conditions");
  check(input.reads.empty(),"protocol-only delivery supplies no invented numeric input");
 }
 for(unsigned bad=0;bad<7;++bad){Inputs input;CandidateNativeFpState fp(input,402);CandidateNativeConditionState cond(402);Protocol backend;auto i=compare();
  backend.action=[=]{auto e=valid();e.completion=C::ExceptionDelivered;e.conditions={};e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,i.origin,{}};
   switch(bad){case 0:e.conditions={1,1,0};break;case 1:e.conditions={0,0,1};break;case 2:e.conditions={0,1,0};break;
    case 3:e.writeback=WB::Suppressed;break;case 4:e.result=bits(0);e.result_destination=D::FullGp32;break;
    case 5:e.delivery.reset();break;default:e.delivery->delivery_origin.evidence_instruction++;break;}return e;};
  rejected([&]{fp.prepare_instruction(i,backend,cond);},"malformed delivered compare cannot publish conditions/results or mismatched delivery");}
}
struct Storage:CandidateStorageEffects {
 std::array<std::uint8_t,4096> data{};
 std::vector<std::pair<U,U>> reads;
 std::span<std::uint8_t> bind_bytes(U a,U n)override{if(a>data.size()||n>data.size()-a)throw UnsupportedCandidateNativeAbiPath("authored stack extent");return{data.data()+a,n};}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{reads.emplace_back(a,n);return bind_bytes(a,n);}
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unused allocation");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unused disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused aligned disposal");}
};
struct CpuInputs:CandidateNativeAbiInputs {
 unsigned queries=0;
 U register_after_call(CandidateNativeCallPhase,CandidateNativeRegister)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused GP input");}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused stack input");}
 U exception_chain_head_at_entry()override{++queries;throw UnsupportedCandidateNativeAbiPath("unused FS0");}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused returned FS0");}
};
void actual_phase_and_retained_lanes(){
 Storage storage;CpuInputs cpu_input;Inputs input;input.phase_only=true;input.upper_available=true;
 CandidateNativeAbiState cpu(storage,{0,4096,"authored stack"},cpu_input,501);CandidateNativeFpState fp(input,501);CandidateNativeConditionState cond(501);
 cpu.define_register(CandidateNativeRegister::Esp,0x800);const auto call=cpu.begin_call(0x414AB62B,5);
 {CandidateNativeOpaqueFpCall guard(call,cpu,fp,cond);guard.complete();}
 auto retained=fp.snapshot_view();fixtures::UcomissFixtureFp backend;auto ticket=fp.prepare_instruction(compare(),backend,cond);
 check(input.reads.size()==3&&cpu_input.queries==0,"actual opaque phase needs only reached low operands and MXCSR");
 auto upper=retained->read_field(x0,4,12);check(upper.size==12&&upper.bytes[0]==0x44&&upper.bytes[11]==0x4F,"retained upper lanes come from exact actual phase");
 fp.commit_instruction(ticket,cond);check(cond.read(flags)==1,"lazy retained materialization does not stale or erase prepared compare ticket");
 auto current=fp.read_field(x0,4,12);check(std::equal(upper.bytes.begin(),upper.bytes.begin()+12,current.bytes.begin()),"current and retained upper metadata remain the original source phase");
 check(std::all_of(input.reads.begin(),input.reads.end(),[](const auto& r){return std::get<0>(r)==1;}),"no entry fallback for opaque phase operands or retained lanes");
 check(cpu_input.queries==0,"comparison does not acquire returned GP/ESP/FS0");
 Inputs known_input;CandidateNativeFpState known(known_input,502);CandidateNativeConditionState known_cond(502);
 const std::array<std::uint8_t,12> pattern{1,3,5,7,9,11,13,15,17,19,21,23};known.write_field(x0,4,pattern);
 auto next=known.prepare_instruction(compare(),backend,known_cond);known.commit_instruction(next,known_cond);auto high=known.read_field(x0,4,12);
 check(std::equal(pattern.begin(),pattern.end(),high.bytes.begin()),"known upper lane bytes are untouched by compare");
 for(U raw:{0x3F800000u,0x7F812345u}){Inputs alias;alias.left=raw;alias.unavailable=2;CandidateNativeFpState same(alias,503);CandidateNativeConditionState same_cond(503);
  auto i=compare();i.xmm_source=0;auto t=same.prepare_instruction(i,backend,same_cond);same.commit_instruction(t,same_cond);
  check(same_cond.read(flags)==(raw==0x3F800000?0x40u:0x45u),"same-register operand retains equal versus signaling unordered behavior");
  check(alias.reads.size()==2,"same-register compare materializes its one shared low32 only once");}
}
bool signed_cmp_jle(U left,U right){const U result=left-right;const bool sign=(result&0x80000000u)!=0;
 const bool overflow=((left^right)&(left^result)&0x80000000u)!=0;return result==0||sign!=overflow;}
U subtract_flags(U left,U right){const U result=left-right;unsigned parity=0;for(U n=0;n<8;++n)parity^=(result>>n)&1u;
 return (left<right?1u:0u)|(parity==0?4u:0u)|((left^right^result)&0x10u)|(result==0?0x40u:0u)|
  (result&0x80000000u?0x80u:0u)|(((left^right)&(left^result)&0x80000000u)?0x800u:0u);}
void actual_feedback_corridors(){
 // These are the exact compare/JB/conversion/CMP corridors after the already
 // captured prescreen FSTP32 and source MOVSS. They are not a full Feedback entry.
 struct Case{U result,threshold,minimum;bool skip,qualify;U converted,status;};
 const Case cases[]={
  {0x3FC00000,1,1,false,true,1,0x20},{0x3FC00000,1,2,false,false,1,0x20},
  {0x3FC00000,2,0,true,false,0,0},{0x7FC12345,0,0,true,false,0,0},
  {0x7F812345,0,0,true,false,0,1},{0x7F800000,0,0x80000000,false,true,0x80000000,1},
  {0x7F800000,0,0,false,false,0x80000000,1},{0xBFC00000,0xFFFFFFFE,0xFFFFFFFF,false,true,0xFFFFFFFF,0x20},
  {0xBFC00000,0,0,true,false,0,0},{0x80000000,0,0xFFFFFFFF,false,true,0,0},
  {0x4EFFFFFF,0,0x80000000,false,true,0x7FFFFF80,0}};
 for(U site:{0x414AB63Fu,0x414AB66Cu})for(const auto& test:cases){Inputs input;CandidateNativeFpState fp(input,601);CandidateNativeConditionState cond(601);
  Storage storage;CpuInputs cpu_input;CandidateNativeAbiState cpu(storage,{0,4096,"authored corridor storage"},cpu_input,601);
  cpu.define_register(CandidateNativeRegister::Esi,0x100);cpu.define_register(CandidateNativeRegister::Eax,0xA5B6C7D8);
  const B threshold_bytes=bits(test.threshold),minimum_bytes=bits(test.minimum);
  std::copy_n(threshold_bytes.bytes.begin(),4,storage.data.begin()+0x154);std::copy_n(minimum_bytes.bytes.begin(),4,storage.data.begin()+0x150);
  const auto load_word=[&](U token){const auto bytes=cpu.storage().read_bytes(token,4);U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(n*8);return value;};
  fixtures::UcomissFixtureFp compare_backend;RuntimeMathFixtureFp old_backend;set(fp,mx,0x1F80);set(fp,x0,test.result);
  if(site==0x414AB66C){const std::array<std::uint8_t,16> zeros{};fp.write_field(x1,0,zeros);}
  I threshold{};threshold.opcode=O::Cvtsi2ss;threshold.xmm_destination=1;threshold.origin.evidence_instruction=site==0x414AB63F?0x414AB634:0x414AB662;
  threshold.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;threshold.captured_operand=bits(load_word(cpu.reg(CandidateNativeRegister::Esi).read()+0x54));
  auto converted_threshold=fp.prepare_instruction(threshold,old_backend,cond);fp.commit_instruction(converted_threshold,cond);
  auto comparison=fp.prepare_instruction(compare(site),compare_backend,cond);fp.commit_instruction(comparison,cond);
  const bool skip=cond.read(1)!=0;const U branch=site==0x414AB63F?0x414AB642:0x414AB66F;
  const U skipped_target=site==0x414AB63F?0x414AB64D:0x414AB67A;
  check(branch+2==(site==0x414AB63F?0x414AB644u:0x414AB671u)&&skipped_target>branch,"both actual source JB/conversion corridors identified");
  check(skip==test.skip,"UCOMISS CF controls actual JB skip");check(cpu.reg(CandidateNativeRegister::Eax).read()==0xA5B6C7D8,"UCOMISS has no shared ABI GP result");bool qualify=false;
  if(!skip){I cvtt{};cvtt.opcode=O::Cvttss2si;cvtt.xmm_source=0;cvtt.operand_kind=CandidateNativeFpOperandKind::XmmRegister;
   cvtt.origin.evidence_instruction=site==0x414AB63F?0x414AB644:0x414AB671;auto output=fp.prepare_instruction(cvtt,old_backend,cond);
   check(output.result_destination()==D::FullGp32&&output.writeback()==WB::Produced,"actual CVTT follows compare with full GP output");
   const U before_status=word(fp.read_field(mx,0,4));cpu.reg(CandidateNativeRegister::Eax)=word(output.result_bytes());
   check(word(fp.read_field(mx,0,4))==before_status,"actual shared EAX output precedes joint conversion status commit");fp.commit_instruction(output,cond);
   const U eax=cpu.reg(CandidateNativeRegister::Eax).read();const U minimum=load_word(cpu.reg(CandidateNativeRegister::Esi).read()+0x50);
   cond.apply({flags,subtract_flags(minimum,eax),0});const U actual_conditions=cond.read(0x8C0);
   qualify=(actual_conditions&0x40)!=0||((actual_conditions&0x80)!=0)!=((actual_conditions&0x800)!=0);
   check(eax==test.converted,"literal CVTT result oracle");
   check(qualify==(std::bit_cast<std::int32_t>(minimum)<=std::bit_cast<std::int32_t>(eax)),"signed CMP/JLE overflow corridor matches independent signed oracle");
  }else check(cpu.reg(CandidateNativeRegister::Eax).read()==0xA5B6C7D8,"unordered/less JB skips CVTT without inventing EAX");
  check(qualify==test.qualify,"literal qualification result after actual compare/conversion corridor");
  check((word(fp.read_field(mx,0,4))&0x3F)==test.status,"skipped conversion does not add invalid/precision status");
  check(input.reads.empty(),"known low32 corridor never acquires irrelevant upper/x87 state");
  const std::vector<std::pair<U,U>> expected_reads=skip?std::vector<std::pair<U,U>>{{0x154u,4u}}:std::vector<std::pair<U,U>>{{0x154u,4u},{0x150u,4u}};
  check(storage.reads==expected_reads,"actual currentSI threshold/minimum reads retain reached widths and skip order");
  check(cpu_input.queries==0,"corridor acquires no unrelated GP/ESP/FS0 metadata");
 }
 check(!signed_cmp_jle(0x7FFFFFFF,0x80000000)&&signed_cmp_jle(0x80000000,0x7FFFFFFF),"signed CMP boundary is not an unsigned or wrapping-sign shortcut");
}
}
int main(){try{numeric_oracles();malformed_effects();missing_inputs_and_requests();protocol_delivery();actual_phase_and_retained_lanes();actual_feedback_corridors();
 std::cout<<"native UCOMISS: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"UCOMISS after "<<checks<<": "<<e.what()<<'\n';return 1;}}
