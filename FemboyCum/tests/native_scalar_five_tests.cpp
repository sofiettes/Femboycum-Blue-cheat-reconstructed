#include "scalar_five_fixture_fp.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <vector>
#include <xmmintrin.h>
namespace {
using namespace fc; using U=std::uint32_t; using W=std::uint64_t;
using O=CandidateNativeFpOpcode;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using C=CandidateNativeFpCompletion;using D=CandidateNativeFpResultDestination;using WB=CandidateNativeFpWriteback;
constexpr K mx{F::Mxcsr,0},x0{F::XmmRegister,0},x1{F::XmmRegister,1};
constexpr O operations[]{O::Addss,O::Subss,O::Sqrtss,O::Divss,O::CmpLtSs};
constexpr O old_values[]{O::Stmxcsr,O::Fnstcw,O::Wait,O::Fldcw,O::FnstswAx,O::Fld64,O::Fst64,O::Fstp64,O::Fstp32,
 O::Frndint,O::FxchSt,O::FaddSt,O::FucomSt,O::FstpSt,O::Addsd,O::CmpNlePd,O::Ucomisd,O::Cvtsi2ss,O::Mulss,O::Cvtss2sd,O::Cvttss2si,O::Ucomiss};
static_assert([]{for(int n=0;n<22;++n)if(static_cast<int>(old_values[n])!=n)return false;return true;}());
static_assert([]{for(int n=0;n<5;++n)if(static_cast<int>(operations[n])!=22+n)return false;return true;}());
int checks=0;
void check(bool v,const char* reason){++checks;if(!v)throw std::runtime_error(reason);}
template<class Fn>void rejected(Fn action,const char* reason){bool hit=false;try{action();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,reason);}
B bits(U value){B b{};b.size=4;for(U n=0;n<4;++n)b.bytes[n]=static_cast<std::uint8_t>(value>>(8*n));return b;}
U word(B b){check(b.size==4,"exact observed low32 word");U value=0;for(U n=0;n<4;++n)value|=U(b.bytes[n])<<(8*n);return value;}
void set(CandidateNativeFpState& fp,K key,U value){const B b=bits(value);fp.write_field(key,0,{b.bytes.data(),4});}
I request(O op,U site=0x4147948B){I i{};i.opcode=op;i.origin.evidence_instruction=site;i.xmm_destination=0;i.xmm_source=1;i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;return i;}
struct Inputs:CandidateNativeFpInputs {
 U left=0x3F800000,right=0x40000000,control=0x1F80;int unavailable=-1,short_field=-1;U short_size=3;W phase=0;bool upper=false;
 std::array<std::uint8_t,16> scratch{};std::vector<std::tuple<W,K,U,U>> reads;
 std::span<const std::uint8_t> get(W actual,K key,U offset,U count){
  reads.emplace_back(actual,key,offset,count);if(actual!=phase)throw UnsupportedCandidateNativeAbiPath("wrong scalar input phase");
  if(upper&&key==x0&&offset>=4&&offset+count<=16){for(U n=0;n<count;++n)scratch[n]=static_cast<std::uint8_t>(0x50+offset+n);return{scratch.data(),count};}
  const int field=key==mx?0:(key==x0?1:(key==x1?2:-1));
  if(field<0||field==unavailable||offset!=0||count!=4)throw UnsupportedCandidateNativeAbiPath("unbound unused scalar input");
  scratch=bits(field==0?control:(field==1?left:right)).bytes;return{scratch.data(),field==short_field?short_size:count};
 }
 std::span<const std::uint8_t> bytes_at_entry(K k,U o,U n)override{return get(0,k,o,n);}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
void numeric(O op,U left,U right,U expected,U status,U control=0x1F80,bool memory=false){
 Inputs input;input.left=left;input.right=right;input.control=control;if(op==O::Sqrtss)input.unavailable=1;
 CandidateNativeFpState fp(input,101);CandidateNativeConditionState cond(101);fixtures::ScalarFiveFixtureFp backend;
 cond.apply({0x8D5,0x895,0});auto i=request(op);if(memory){i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(right);}
 const U host=_mm_getcsr();auto ticket=fp.prepare_instruction(i,backend,cond);
 check(ticket.completion()==C::Advanced&&ticket.writeback()==WB::None&&ticket.result_destination()==D::None&&ticket.result_bytes().size==0,"new scalar normal output is field-only");
 check(cond.read(0x8D5)==0x895,"prepare preserves integer conditions");
 check(word(fp.read_field(mx,0,4))==control,"MXCSR waits for joint commit");
 const auto expected_reads=(op==O::Sqrtss?1u:2u)+(memory?0u:1u);
 check(input.reads.size()==expected_reads,"only reached scalar inputs acquired; SQRT never consumes old destination");
 check(std::all_of(input.reads.begin(),input.reads.end(),[](auto r){return std::get<2>(r)==0&&std::get<3>(r)==4;}),"all acquisitions exact low32 or MXCSR");
 fp.commit_instruction(ticket,cond);check(word(fp.read_field(x0,0,4))==expected,"literal numerical or predicate oracle");
 const U after=word(fp.read_field(mx,0,4));check((after&0x3F)==status,"literal sticky-status oracle");
 check((after&~0x3Fu)==(control&~0x3Fu),"actual control fields retained");check(_mm_getcsr()==host,"authored host MXCSR restored");
 check(cond.read(0x8D5)==0x895,"scalar result does not overwrite integer conditions");
 rejected([&]{fp.read_field(x0,4,12);},"untouched unknown upper lanes stay deferred");
}
void literal_numeric(){
 struct T{O op;U left,right,result,status;};
 const T cases[]{
 {O::Addss,0x3F800000,0x40000000,0x40400000,0},{O::Addss,0x80000000,0x80000000,0x80000000,0},
 {O::Addss,0x80000000,0,0,0},{O::Addss,0x7F800000,0x3F800000,0x7F800000,0},
 {O::Addss,0x7F800000,0xFF800000,0xFFC00000,1},{O::Addss,0x3F800000,0x7FC12345,0x7FC12345,0},
 {O::Addss,0x3F800000,0x7F812345,0x7FC12345,1},{O::Addss,1,0,1,2},
 {O::Addss,0x7F7FFFFF,0x7F7FFFFF,0x7F800000,0x28},
 {O::Subss,0x40400000,0x3F800000,0x40000000,0},{O::Subss,0x80000000,0,0x80000000,0},
 {O::Subss,0,0x80000000,0,0},{O::Subss,0xFF800000,0x7F800000,0xFF800000,0},
 {O::Subss,0x7F800000,0x7F800000,0xFFC00000,1},{O::Subss,0x7FC12345,0,0x7FC12345,0},
 {O::Subss,0x7F812345,0,0x7FC12345,1},{O::Subss,1,0,1,2},
 {O::Sqrtss,0xDEADBEEF,0x40800000,0x40000000,0},{O::Sqrtss,0,0x80000000,0x80000000,0},
 {O::Sqrtss,0,0,0,0},{O::Sqrtss,0,0x7F800000,0x7F800000,0},
 {O::Sqrtss,0,0xBF800000,0xFFC00000,1},{O::Sqrtss,0,0x7FC12345,0x7FC12345,0},
 {O::Sqrtss,0,0x7F812345,0x7FC12345,1},
 {O::Divss,0x40C00000,0x40000000,0x40400000,0},{O::Divss,0x3F800000,0,0x7F800000,4},
 {O::Divss,0xBF800000,0,0xFF800000,4},{O::Divss,0,0,0xFFC00000,1},
 {O::Divss,0x7F800000,0x7F800000,0xFFC00000,1},{O::Divss,0x3F800000,0x7F800000,0,0},
 {O::Divss,0x80000000,0x3F800000,0x80000000,0},{O::Divss,0x7FC12345,0x3F800000,0x7FC12345,0},
 {O::Divss,0x7F812345,0x3F800000,0x7FC12345,1},{O::Divss,1,0x3F800000,1,2},
 {O::CmpLtSs,0x3F800000,0x40000000,0xFFFFFFFF,0},{O::CmpLtSs,0x40000000,0x3F800000,0,0},
 {O::CmpLtSs,0x80000000,0,0,0},{O::CmpLtSs,0xFF800000,0x7F800000,0xFFFFFFFF,0},
 {O::CmpLtSs,0x7FC12345,0,0,1},{O::CmpLtSs,0,0x7FC12345,0,1},
 {O::CmpLtSs,0x7F812345,0,0,1},{O::CmpLtSs,0x80000001,0,0xFFFFFFFF,2}};
 for(const auto& t:cases)for(bool memory:{false,true})numeric(t.op,t.left,t.right,t.result,t.status,0x1F80,memory);
 const U add[]{0x3F800000,0x3F800000,0x3F800001,0x3F800000};
 const U sub[]{0x3F800000,0x3F7FFFFF,0x3F800000,0x3F7FFFFF};
 const U divide[]{0x3EAAAAAB,0x3EAAAAAA,0x3EAAAAAB,0x3EAAAAAA};
 const U root[]{0x3FB504F3,0x3FB504F3,0x3FB504F4,0x3FB504F3};
 for(U rc=0;rc<4;++rc)for(bool memory:{false,true}){
  const U control=0x1F80|(rc<<13);numeric(O::Addss,0x3F800000,0x33800000,add[rc],0x20,control,memory);
  numeric(O::Subss,0x3F800000,0x33000000,sub[rc],0x20,control,memory);
  numeric(O::Divss,0x3F800000,0x40400000,divide[rc],0x20,control,memory);
  numeric(O::Sqrtss,0,0x40000000,root[rc],0x20,control,memory);
 }
 for(bool memory:{false,true}){
  numeric(O::Addss,1,0,0,0,0x1FC0,memory);numeric(O::Subss,1,0,0,0,0x1FC0,memory);
  numeric(O::Sqrtss,0,1,0,0,0x1FC0,memory);numeric(O::Divss,1,0x3F800000,0,0,0x1FC0,memory);
  numeric(O::CmpLtSs,0x80000001,0,0,0,0x1FC0,memory);
  numeric(O::Divss,0x00800000,0x40000000,0,0x30,0x9F80,memory);
  numeric(O::Addss,0x3F800000,0x40000000,0x40400000,0x15,0x9F95,memory);
 }
}
struct Protocol:CandidateNativeFpInstructionBackend{std::function<E()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{return action();}};
E valid(){E e{};e.completion=C::Advanced;e.writes[0]={x0,0,bits(0)};e.writes[1]={mx,0,bits(0x1F80)};e.write_count=2;return e;}
void malformed(){
 for(O op:operations)for(U fault=0;fault<30;++fault){Inputs in;CandidateNativeFpState fp(in,201);CandidateNativeConditionState cond(201);cond.apply({0x8D5,0x895,0});
  Protocol b;b.action=[=]{auto e=valid();switch(fault){
   case 0:e.write_count=0;break;case 1:e.write_count=1;break;case 2:e.writes[1]=e.writes[0];break;
   case 3:e.writes[0].captured.size=8;break;case 4:e.writes[0].offset=4;break;case 5:e.writes[0].field=x1;break;
   case 6:e.writes[1].captured.size=2;break;case 7:e.writes[1].offset=1;break;case 8:e.writes[1].field.index=1;break;
   case 9:e.writes[0].field={F::X87PhysicalRegister,0};e.writes[0].captured.size=10;break;
   case 10:e.unbound_environment_fields[0]={F::X87Opcode,0};e.unbound_environment_count=1;break;
   case 11:e.detected_x87_causes=std::uint16_t(0);break;case 12:e.pending_x87_causes_after=std::uint16_t(0);break;
   case 13:e.conditions={1,1,0};break;case 14:e.conditions={0,0,1};break;case 15:e.conditions={0,1,0};break;
   case 16:e.writeback=WB::Suppressed;break;case 17:e.writeback=WB::Produced;break;
   case 18:e.result=bits(0);break;case 19:e.result_destination=D::FullGp32;break;case 20:e.result_destination=D::MemoryOperand;break;
   case 21:e.completion=C::Unspecified;break;case 22:e.completion=C::ExceptionDelivered;break;
   case 23:e.writes[2]=e.writes[1];e.write_count=3;break;case 24:e.writes[0].captured.size=0;break;
   case 25:e.writes[0].offset=16;break;case 26:e.writes[0].field.index=8;break;
   case 27:e.writes[0].field={F::X87ControlWord,0};e.writes[0].captured.size=2;break;
   case 28:e.delivery=CandidateNativeFpDelivery{19,0,0x1F01,1,request(op).origin,{}};break;
   default:e.writes[1].field={F::X87DataPointer,0};break;}return e;};
  rejected([&]{fp.prepare_instruction(request(op),b,cond);},"malformed new scalar effects rejected before staging");
  check(cond.read(0x8D5)==0x895&&in.reads.empty(),"malformed backend cannot acquire or alter source condition data");
 }
 for(U mask:{1u,0x80000000u,0x7FFFFFFFu}){Inputs in;CandidateNativeFpState fp(in,202);CandidateNativeConditionState c(202);Protocol b;b.action=[=]{auto e=valid();e.writes[0].captured=bits(mask);return e;};rejected([&]{fp.prepare_instruction(request(O::CmpLtSs),b,c);},"CMPSS01 result must be a complete boolean mask");}
}
void delivered(){
 for(O op:operations){Inputs in;in.unavailable=1;CandidateNativeFpState fp(in,301);CandidateNativeConditionState c(301);c.apply({0x8D5,0x895,0});Protocol b;
  b.action=[=]{auto e=valid();e.completion=C::ExceptionDelivered;e.writes[0]={mx,0,bits(0x1F01)};e.write_count=1;e.delivery=CandidateNativeFpDelivery{19,0,0x1F01,1,request(op).origin,{}};return e;};
  auto t=fp.prepare_instruction(request(op),b,c);check(t.completion()==C::ExceptionDelivered&&t.delivery()->native_vector==19,"protocol SIMD delivery is distinct from normal result");fp.commit_instruction(t,c);
  check(c.read(0x8D5)==0x895&&in.reads.empty(),"protocol delivery preserves prior conditions without inventing numeric operands");check(word(fp.read_field(mx,0,4))==0x1F01,"delivery commits actual represented status");
  rejected([&]{fp.read_field(x0,0,4);},"delivery has no invented scalar destination");
  for(U fault=0;fault<9;++fault){Inputs other;CandidateNativeFpState f(other,302);CandidateNativeConditionState q(302);Protocol bad;bad.action=[=]{auto e=b.action();switch(fault){case 0:e.delivery->native_vector=16;break;case 1:e.delivery->x87_status=1;break;case 2:e.delivery->mxcsr_status=0;break;case 3:e.delivery->unmasked_causes=0;break;case 4:e.delivery->unmasked_causes=0x40;break;case 5:e.delivery->unmasked_causes=2;break;case 6:e.delivery->delivery_origin.evidence_instruction++;break;case 7:e.writes[1]={x0,0,bits(0)};e.write_count=2;break;default:e.writeback=WB::Suppressed;break;}return e;};rejected([&]{f.prepare_instruction(request(op),bad,q);},"invalid delivered new scalar representation rejected");}
 }
}
void missing_and_alias(){
 fixtures::ScalarFiveFixtureFp b;
 for(O op:operations){
  for(int missing=0;missing<3;++missing){if(op==O::Sqrtss&&missing==1)continue;Inputs in;in.unavailable=missing;CandidateNativeFpState f(in,401);CandidateNativeConditionState c(401);rejected([&]{f.prepare_instruction(request(op),b,c);},"missing actual low operand or MXCSR fails at demand");}
  for(int short_field:{0,2})for(U count:{0u,1u,2u,3u}){Inputs in;in.short_field=short_field;in.short_size=count;CandidateNativeFpState f(in,402);CandidateNativeConditionState c(402);rejected([&]{f.prepare_instruction(request(op),b,c);},"short consumed field rejected");}
  for(U bad=0;bad<6;++bad){Inputs in;CandidateNativeFpState f(in,403);CandidateNativeConditionState c(403);auto i=request(op);switch(bad){case 0:i.operand_kind=CandidateNativeFpOperandKind::None;break;case 1:i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;i.captured_operand=bits(1);break;case 2:i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand.size=3;break;case 3:i.captured_operand.size=1;break;case 4:i.xmm_destination=8;break;default:i.xmm_source=8;break;}rejected([&]{f.prepare_instruction(i,b,c);},"exact new opcode request shape enforced");check(in.reads.empty(),"malformed request rejected before FP input");}
  for(U control:{0u,0x1F00u,0x1D80u,0x80001F80u}){Inputs in;in.control=control;CandidateNativeFpState f(in,404);CandidateNativeConditionState c(404);rejected([&]{f.prepare_instruction(request(op),b,c);},"hardware fixture explicitly rejects unmasked or unsupported controls");}
  Inputs in;in.left=0x40800000;in.unavailable=2;CandidateNativeFpState f(in,405);CandidateNativeConditionState c(405);auto i=request(op);i.xmm_source=0;
  auto t=f.prepare_instruction(i,b,c);f.commit_instruction(t,c);check(in.reads.size()==2,"same register low32 acquired exactly once plus MXCSR");
  const U expected=op==O::Addss?0x41000000u:(op==O::Subss||op==O::CmpLtSs?0u:(op==O::Sqrtss?0x40000000u:0x3F800000u));check(word(f.read_field(x0,0,4))==expected,"same-register literal numerical result");
 }
}
struct Storage:CandidateStorageEffects {
 std::array<std::uint8_t,4096> data{};
 std::span<std::uint8_t> bind_bytes(U a,U n)override{if(a>4096||n>4096-a)throw UnsupportedCandidateNativeAbiPath("test storage extent");return{data.data()+a,n};}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{return bind_bytes(a,n);}
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unused");}void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}
};
struct CpuInputs:CandidateNativeAbiInputs {
 U register_after_call(CandidateNativeCallPhase,CandidateNativeRegister)override{throw UnsupportedCandidateNativeAbiPath("unused GP");}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused stack");}
 U exception_chain_head_at_entry()override{throw UnsupportedCandidateNativeAbiPath("unused FS");}U exception_chain_head_after_call(CandidateNativeCallPhase)override{throw UnsupportedCandidateNativeAbiPath("unused FS");}
};
void phases(){
 for(O op:operations){Storage storage;CpuInputs ci;Inputs input;input.phase=1;input.upper=true;
  CandidateNativeAbiState cpu(storage,{0,4096,"authored phase stack"},ci,501);CandidateNativeFpState fp(input,501);CandidateNativeConditionState cond(501);cpu.define_register(CandidateNativeRegister::Esp,0x800);
  const auto call=cpu.begin_call(0x4147944C,5);{CandidateNativeOpaqueFpCall guard(call,cpu,fp,cond);guard.complete();}
  auto retained=fp.snapshot_view();fixtures::ScalarFiveFixtureFp b;auto t=fp.prepare_instruction(request(op),b,cond);
  const auto upper=retained->read_field(x0,4,12);fp.commit_instruction(t,cond);const auto current=fp.read_field(x0,4,12);
  check(upper.size==12&&upper.bytes[0]==0x54&&upper.bytes[11]==0x5F,"retained upper lanes use exact opaque phase");check(std::equal(upper.bytes.begin(),upper.bytes.begin()+12,current.bytes.begin()),"scalar result retains upper-lane metadata");
  check(std::all_of(input.reads.begin(),input.reads.end(),[](auto r){return std::get<0>(r)==1;}),"no entry fallback in actual returned phase");
 }
}
void corridors(){
 Inputs in;CandidateNativeFpState fp(in,601);CandidateNativeConditionState c(601);fixtures::ScalarFiveFixtureFp fresh;RuntimeMathFixtureFp old;
 set(fp,mx,0x1F80);set(fp,x0,0x41000000);set(fp,x1,0x40C00000);set(fp,{F::XmmRegister,2},0x40000000);
 const auto step=[&](O op,U dest,U source,U site,std::optional<U> memory={}){auto i=request(op,site);i.xmm_destination=static_cast<std::uint8_t>(dest);i.xmm_source=static_cast<std::uint8_t>(source);if(memory){i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(*memory);}auto t=fp.prepare_instruction(i,op==O::Mulss?static_cast<CandidateNativeFpInstructionBackend&>(old):fresh,c);fp.commit_instruction(t,c);};
 // Actual selected prescreen distance suffix, with literal reached memory words.
 step(O::Subss,1,0,0x4147946E,0x40400000);step(O::Subss,0,0,0x41479473,0x40800000);step(O::Subss,2,0,0x4147947E,0x40000000);
 step(O::Mulss,1,1,0x41479483);step(O::Mulss,0,0,0x41479487);step(O::Addss,0,1,0x4147948B);step(O::Mulss,2,2,0x4147948F);step(O::Addss,2,0,0x41479493);const std::array<std::uint8_t,16> zero{};fp.write_field(x0,0,zero);step(O::Sqrtss,0,2,0x4147949A);
 check(word(fp.read_field(x0,0,4))==0x40A00000,"actual selected scalar distance suffix reaches five without a function result callback");
 step(O::Mulss,0,0,0x414794BB,0x40000000);step(O::Addss,0,0,0x414794C3,0x3F800000);check(word(fp.read_field(x0,0,4))==0x41300000,"actual later captured-add source is consumed");
 set(fp,x0,0x3F800000);set(fp,x1,0x40400000);set(fp,{F::XmmRegister,2},0x40800000);set(fp,{F::XmmRegister,3},0x40C00000);
 step(O::Subss,1,0,0x4137113F,0x3F800000);step(O::Divss,2,0,0x41371159,0x40000000);step(O::Subss,3,2,0x41371162);step(O::CmpLtSs,0,1,0x41371166);
 check(word(fp.read_field(x1,0,4))==0x40000000&&word(fp.read_field({F::XmmRegister,2},0,4))==0x40000000&&word(fp.read_field({F::XmmRegister,3},0,4))==0x40800000,"actual adjustment scalar sequence preserves order");
 check(word(fp.read_field(x0,0,4))==0xFFFFFFFF,"actual predicate01 feeds an XMM bitmask, not CPU flags");check(in.reads.empty(),"known scalar corridors never acquire irrelevant upper or x87 inputs");
}
}
int main(){try{literal_numeric();malformed();delivered();missing_and_alias();phases();corridors();std::cout<<"native scalar five: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"scalar five after "<<checks<<": "<<e.what()<<'\n';return 1;}}
