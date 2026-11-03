#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <tuple>
#include <xmmintrin.h>
namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;
using O=CandidateNativeFpOpcode;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using D=CandidateNativeFpResultDestination;using C=CandidateNativeFpCompletion;using WB=CandidateNativeFpWriteback;
constexpr K mx{F::Mxcsr,0};int checks=0;
static_assert(static_cast<int>(O::Ucomisd)==16&&static_cast<int>(O::Cvtsi2ss)==17&&static_cast<int>(O::Cvttss2si)==20);
static_assert(static_cast<int>(CandidateNativeFpOperandKind::CapturedMemory)==2&&static_cast<int>(CandidateNativeFpOperandKind::CapturedSigned32)==3);
static_assert(static_cast<int>(D::LowAx)==2&&static_cast<int>(D::FullGp32)==3);
void check(bool v,const char* why){++checks;if(!v)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bits(W value,U count=4){B b{};b.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)b.bytes[n]=static_cast<std::uint8_t>(value>>(n*8));return b;}
W value(B b){W v=0;for(U n=0;n<b.size;++n)v|=W(b.bytes[n])<<(n*8);return v;}
void set(CandidateNativeFpState& fp,K k,W v,U count=4){const B b=bits(v,count);fp.write_field(k,0,{b.bytes.data(),count});}
struct Inputs:CandidateNativeFpInputs{
 std::vector<std::tuple<W,K,U,U>> reads;std::array<std::uint8_t,16> scratch{};bool phase_upper=false;
 std::span<const std::uint8_t> get(W phase,K key,U offset,U count){
  reads.emplace_back(phase,key,offset,count);
  if(!phase_upper||phase==0||key!=K{F::XmmRegister,0}||offset<4)throw UnsupportedCandidateNativeAbiPath("deliberately unbound FP field run");
  for(U n=0;n<count;++n)scratch[n]=static_cast<std::uint8_t>(phase*32+offset+n);return {scratch.data(),count};
 }
 std::span<const std::uint8_t> bytes_at_entry(K k,U o,U n)override{return get(0,k,o,n);}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
I request(O op,U source=0){I i{};i.opcode=op;i.origin.evidence_instruction=0x4149E14F;i.xmm_destination=0;i.xmm_source=1;
 if(op==O::Cvtsi2ss){i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;i.captured_operand=bits(source);}
 else i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;return i;}
struct Result{W output;U status;};
Result numeric(O op,U left,U right,U control,bool memory=false){
 Inputs inputs;CandidateNativeFpState fp(inputs,41);CandidateNativeConditionState conditions(41);RuntimeMathFixtureFp backend;
 conditions.apply({0x8D5,0x895,0});set(fp,mx,control);if(op==O::Mulss)set(fp,{F::XmmRegister,0},left);
 auto i=request(op,left);if(op!=O::Cvtsi2ss){if(memory){i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(right);}else set(fp,{F::XmmRegister,1},right);}
 const U host=_mm_getcsr();auto ticket=fp.prepare_instruction(i,backend,conditions);check(ticket.completion()==C::Advanced,"masked opcode advanced");
 W out=0;if(op==O::Cvttss2si){check(ticket.writeback()==WB::Produced&&ticket.result_destination()==D::FullGp32&&ticket.result_bytes().size==4,"CVTT exact external GP output");out=value(ticket.result_bytes());}
 else check(ticket.writeback()==WB::None&&ticket.result_destination()==D::None,"XMM result is field delta only");
 fp.commit_instruction(ticket,conditions);
 if(op!=O::Cvttss2si)out=value(fp.read_field({F::XmmRegister,0},0,op==O::Cvtss2sd?8u:4u));
 const U status=static_cast<U>(value(fp.read_field(mx,0,4)));
 check((status&~0x3Fu)==(control&~0x3Fu),"opcode preserves actual MXCSR controls");check(_mm_getcsr()==host,"host MXCSR restored exactly");
 check(conditions.read(0x8D5)==0x895,"scalar SSE preserves integer conditions");check(inputs.reads.empty(),"no unrelated FP/x87/upper lane query");
 rejected([&]{fp.read_field({F::XmmRegister,0},op==O::Cvtss2sd?8u:4u,1);},"preserved upper lane still unbound at later real consumption");
 return{out,status&0x3Fu};
}
void numeric_oracles(){
 struct T{O op;U a,b,csr;W output;U flags;};
 const T cases[]={
 {O::Cvtsi2ss,0xFFFFFFFFu,0,0x1F80,0xBF800000,0},{O::Cvtsi2ss,0x80000000u,0,0x1F80,0xCF000000,0},
 {O::Cvtsi2ss,0x7FFFFFFFu,0,0x1F80,0x4F000000,0x20},{O::Cvtsi2ss,16777217,0,0x1F80,0x4B800000,0x20},
 {O::Cvtsi2ss,16777217,0,0x5F80,0x4B800001,0x20},{O::Cvtsi2ss,0xFEFFFFFFu,0,0x3F80,0xCB800001,0x20},
 {O::Cvtsi2ss,0xFEFFFFFFu,0,0x7F80,0xCB800000,0x20},
 {O::Mulss,0x3FC00000,0x40000000,0x1F80,0x40400000,0},{O::Mulss,0x80000000,0x40000000,0x1F80,0x80000000,0},
 {O::Mulss,0x3F800001,0x3F800001,0x1F80,0x3F800002,0x20},{O::Mulss,0x3F800001,0x3F800001,0x5F80,0x3F800003,0x20},
 {O::Mulss,0x7F7FFFFF,0x40000000,0x1F80,0x7F800000,0x28},{O::Mulss,0x7F7FFFFF,0x40000000,0x7F80,0x7F7FFFFF,0x28},
 {O::Mulss,0x00800000,0x3F000000,0x1F80,0x00400000,0},{O::Mulss,0x00800000,0x3F000000,0x9F80,0,0x30},
 {O::Mulss,1,0x3F800000,0x1F80,1,2},{O::Mulss,1,0x3F800000,0x1FC0,0,0},
 {O::Mulss,0x7F812345,0x3F800000,0x1F80,0x7FC12345,1},{O::Mulss,0x7FC12345,0x3F800000,0x1F80,0x7FC12345,0},
 {O::Cvtss2sd,0,0x80000000,0x1F80,0x8000000000000000ull,0},
 {O::Cvtss2sd,0,0x3F800001,0x1F80,0x3FF0000020000000ull,0},
 {O::Cvtss2sd,0,1,0x1F80,0x36A0000000000000ull,2},{O::Cvtss2sd,0,1,0x1FC0,0,0},
 {O::Cvttss2si,0,0x3FC00000,0x1F80,1,0x20},{O::Cvttss2si,0,0xBFC00000,0x5F80,0xFFFFFFFF,0x20},
 {O::Cvttss2si,0,0x4F000000,0x1F80,0x80000000,1},{O::Cvttss2si,0,0xCF000000,0x1F80,0x80000000,0},
 {O::Cvttss2si,0,0x7FC12345,0x1F80,0x80000000,1},{O::Cvttss2si,0,0x7F800000,0x1F80,0x80000000,1},
 {O::Cvttss2si,0,1,0x1F80,0,0x20},{O::Cvttss2si,0,1,0x1FC0,0,0}};
 for(const auto& t:cases)for(bool memory:{false,true}){if(memory&&t.op==O::Cvtsi2ss)continue;
  const auto got=numeric(t.op,t.a,t.b,t.csr,memory);check(got.output==t.output,"independent raw numeric oracle");check(got.status==t.flags,"independent MXCSR status oracle");}
 for(U rc:{0u,0x2000u,0x4000u,0x6000u}){const auto r=numeric(O::Cvttss2si,0,0xBFC00000,0x1F80|rc);check(r.output==0xFFFFFFFF&&r.status==0x20,"CVTT truncates independently of rounding control");}
 const auto retained=numeric(O::Mulss,0x3F800000,0x3F800000,0x1F95);check(retained.output==0x3F800000&&retained.status==0x15,"pre-existing MXCSR sticky flags retained");
}
struct Backend:CandidateNativeFpInstructionBackend{std::function<E()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{return action();}};
E valid(O op){E e{};e.completion=C::Advanced;e.writes[0]={mx,0,bits(0x1F80)};e.write_count=1;
 if(op==O::Cvttss2si){e.writeback=WB::Produced;e.result_destination=D::FullGp32;e.result=bits(7);}
 else e.writes[e.write_count++]={{F::XmmRegister,0},0,bits(0,op==O::Cvtss2sd?8u:4u)};return e;}
void malformed_and_missing(){
 for(O op:{O::Cvtsi2ss,O::Mulss,O::Cvtss2sd,O::Cvttss2si}){
  for(unsigned fault=0;fault<8;++fault){Inputs in;CandidateNativeFpState fp(in,52);CandidateNativeConditionState cond(52);Backend b;
   b.action=[=]{auto e=valid(op);switch(fault){case 0:e.write_count=0;break;case 1:e.writes[0].captured.size=2;break;
    case 2:e.writes[e.write_count++]={{F::X87ControlWord,0},0,bits(0x37F,2)};break;
    case 3:e.writes[e.write_count++]={{F::XmmRegister,0},4,bits(0)};break;
    case 4:e.conditions={1,1,0};break;case 5:e.unbound_environment_fields[0]={F::X87Opcode,0};e.unbound_environment_count=1;break;
    case 6:if(op==O::Cvttss2si){e.writeback=WB::Suppressed;e.result={};}else e.writes[1].captured.size=16;break;
    default:if(op==O::Cvttss2si)e.result_destination=D::LowAx;else e.writes[1].offset=4;break;}return e;};
   rejected([&]{fp.prepare_instruction(request(op,3),b,cond);},"malformed new scalar delta rejected");}
  Inputs in;CandidateNativeFpState fp(in,53);CandidateNativeConditionState cond(53);RuntimeMathFixtureFp b;
  rejected([&]{fp.prepare_instruction(request(op,1),b,cond);},"missing actual MXCSR fails");set(fp,mx,0x1F80);
  if(op!=O::Cvtsi2ss)rejected([&]{fp.prepare_instruction(request(op),b,cond);},"missing actual low operand fails");
  set(fp,mx,0);rejected([&]{fp.prepare_instruction(request(op,1),b,cond);},"unmasked numeric SSE remains outside adapter");
  for(U size:{0u,2u,8u}){auto i=request(op,1);i.operand_kind=op==O::Cvtsi2ss?CandidateNativeFpOperandKind::CapturedSigned32:CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(1,size);
   rejected([&]{fp.prepare_instruction(i,b,cond);},"captured scalar input exact width required");}
 }
 // Protocol-only delivered outcome: numeric unmasked exception delivery is not claimed.
 Inputs in;CandidateNativeFpState fp(in,61);CandidateNativeConditionState cond(61);Backend b;
 auto i=request(O::Cvttss2si);b.action=[&]{auto e=valid(O::Cvttss2si);e.completion=C::ExceptionDelivered;e.writeback=WB::None;e.result_destination=D::None;e.result={};e.writes[0].captured=bits(0x1F81);
  e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,i.origin,{}};return e;};
 U gp=0xABCDEF01;bool ordinary=false;auto t=fp.prepare_instruction(i,b,cond);
 if(t.completion()==C::ExceptionDelivered)fp.commit_instruction(t,cond);else{gp=static_cast<U>(value(t.result_bytes()));fp.commit_instruction(t,cond);ordinary=true;}
 check(!ordinary&&gp==0xABCDEF01&&value(fp.read_field(mx,0,4))==0x1F81,"delivered protocol commits status without normal GP write or continuation");
 b.action=[&]{auto e=valid(O::Cvttss2si);e.completion=C::ExceptionDelivered;e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,i.origin,{}};return e;};
 rejected([&]{fp.prepare_instruction(i,b,cond);},"delivered SSE cannot expose numeric GP output");
 for(U width:{0u,2u,8u}){b.action=[=]{auto e=valid(O::Cvttss2si);e.result.size=static_cast<std::uint8_t>(width);return e;};
  rejected([&]{fp.prepare_instruction(i,b,cond);},"normal CVTT output requires exact four bytes");}
 b.action=[]{auto e=valid(O::Cvttss2si);e.writeback=WB::None;e.result_destination=D::None;e.result={};return e;};
 rejected([&]{fp.prepare_instruction(i,b,cond);},"normal CVTT cannot omit external result");
}
void actual_E14F_E15B_and_untouched_metadata(){
 Inputs in;CandidateNativeFpState fp(in,71);CandidateNativeConditionState cond(71);RuntimeMathFixtureFp b;set(fp,mx,0x1F80);
 auto i=request(O::Cvtsi2ss,11);auto t=fp.prepare_instruction(i,b,cond);fp.commit_instruction(t,cond);set(fp,{F::XmmRegister,1},0x3F800000);
 auto m=request(O::Mulss);m.xmm_destination=1;m.xmm_source=0;m.origin.evidence_instruction=0x4149E15B;auto u=fp.prepare_instruction(m,b,cond);fp.commit_instruction(u,cond);
 check(value(fp.read_field({F::XmmRegister,1},0,4))==0x41300000&&in.reads.empty(),"actual E14F->E15B path works with all upper lanes unavailable");
 rejected([&]{fp.read_field({F::XmmRegister,0},4,12);},"unused original upper96 fails only at later consumer");
 // Preserve known upper bytes exactly as well as unavailable ones.
 const std::array<std::uint8_t,12> upper{1,3,5,7,9,11,13,15,17,19,21,23};fp.write_field({F::XmmRegister,0},4,upper);
 auto c=request(O::Cvtsi2ss,22);auto v=fp.prepare_instruction(c,b,cond);fp.commit_instruction(v,cond);auto actual=fp.read_field({F::XmmRegister,0},4,12);
 check(std::equal(upper.begin(),upper.end(),actual.bytes.begin()),"known upper96 preserved byte exactly");
}
struct Storage:CandidateStorageEffects{
 std::array<std::uint8_t,4096> data{};
 std::span<std::uint8_t> bind_bytes(U a,U n)override{if(a>data.size()||n>data.size()-a)throw UnsupportedCandidateNativeAbiPath("missing fixture memory");return{data.data()+a,n};}
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation primitive");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy primitive");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal primitive");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no aligned disposal primitive");}
};
struct CpuInputs:CandidateNativeAbiInputs{
 unsigned queries=0;
 U register_after_call(CandidateNativeCallPhase,CandidateNativeRegister)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused actual returned GP");}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused returned stack");}
 U exception_chain_head_at_entry()override{++queries;throw UnsupportedCandidateNativeAbiPath("unused FS0");}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++queries;throw UnsupportedCandidateNativeAbiPath("unused returned FS0");}
};
void actual_phase_preservation_and_GP_order(){
 Storage storage;CpuInputs ci;Inputs in;in.phase_upper=true;CandidateNativeAbiState cpu(storage,{0,4096,"authored stack"},ci,81);
 CandidateNativeFpState fp(in,81);CandidateNativeConditionState cond(81);RuntimeMathFixtureFp backend;
 cpu.define_register(CandidateNativeRegister::Esp,0x800);const auto call=cpu.begin_call(0x42030145,5);
 {CandidateNativeOpaqueFpCall guard(call,cpu,fp,cond);guard.complete();}
 auto retained=fp.snapshot_view();set(fp,mx,0x1F80);
 auto i=request(O::Cvtsi2ss,3);auto t=fp.prepare_instruction(i,backend,cond);fp.commit_instruction(t,cond);
 check(in.reads.empty()&&ci.queries==0,"opaque metadata and scalar overwrite materialize no unused state");
 const auto high=fp.read_field({F::XmmRegister,0},4,12);const auto old=retained->read_field({F::XmmRegister,0},4,12);
 check(high.size==12&&old.size==12&&high.bytes[0]==36&&high.bytes[11]==47,"preserved upper run comes from actual issued phase1");
 check(std::equal(high.bytes.begin(),high.bytes.begin()+12,old.bytes.begin()),"retained and current upper metadata share original phase");
 check(std::all_of(in.reads.begin(),in.reads.end(),[](auto q){return std::get<0>(q)==1&&std::get<2>(q)>=4;}),"no entry or eager whole-XMM phase fallback");
 set(fp,{F::XmmRegister,1},0x3FC00000);auto c=request(O::Cvttss2si);auto p=fp.prepare_instruction(c,backend,cond);
 cpu.reg(CandidateNativeRegister::Eax)=static_cast<U>(value(p.result_bytes()));
 check(cpu.reg(CandidateNativeRegister::Eax).read()==1&&value(fp.read_field(mx,0,4))==0x1F80,"source GP output precedes deferred FP status commit");
 fp.commit_instruction(p,cond);
 check(value(fp.read_field(mx,0,4))==0x1FA0&&ci.queries==0,"joint commit publishes precision without reading old GP or FS0");
}
}
int main(){try{numeric_oracles();malformed_and_missing();actual_E14F_E15B_and_untouched_metadata();actual_phase_preservation_and_GP_order();
 std::cout<<"native scalar SSE: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"scalar SSE after "<<checks<<": "<<e.what()<<'\n';return 1;}}
