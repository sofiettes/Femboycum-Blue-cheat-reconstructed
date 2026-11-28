#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;
using Op=CandidateNativeFpOpcode;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using C=CandidateNativeFpCompletion;using WB=CandidateNativeFpWriteback;using D=CandidateNativeFpResultDestination;
constexpr K mx{F::Mxcsr,0};U checks{};
constexpr std::array<Op,7> operations{Op::Mulsd,Op::Subsd,Op::Divsd,Op::Addpd,Op::Mulpd,Op::Cvtdq2pd,Op::Cvtsd2si32};
static_assert(U(Op::Addsd)==14&&U(Op::Cvttss2si)==20&&U(Op::FaddpSt)==51&&U(Op::Mulsd)==52&&U(Op::Cvtsd2si32)==58);
void check(bool result,const char* message){++checks;if(!result)throw std::runtime_error(message);}
template<class Fn>void rejected(Fn fn,const char* message){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,message);}
B bits(W value,U width=4){B b{};b.size=std::uint8_t(width);for(U n=0;n<width;++n)b.bytes[n]=std::uint8_t(value>>(n*8));return b;}
B pattern(U width,U seed=0x60){B b{};b.size=std::uint8_t(width);for(U n=0;n<width;++n)b.bytes[n]=std::uint8_t(seed+n);return b;}
bool equal(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
U word(const B& b){U value=0;for(U n=0;n<b.size;++n)value|=U(b.bytes[n])<<(n*8);return value;}
void set(CandidateNativeFpState& fp,K key,B b,U offset=0){fp.write_field(key,offset,{b.bytes.data(),b.size});}
struct Inputs final:CandidateNativeFpInputs {
 std::vector<std::tuple<K,U,U>> reads;std::array<std::uint8_t,4> old_control{0x80,0x1F,0,0};
 bool supply_control{};std::function<void()> on_read;
 std::span<const std::uint8_t> read(K key,U offset,U count){reads.emplace_back(key,offset,count);if(on_read)on_read();if(!supply_control||key!=mx||offset||count!=4)throw UnsupportedCandidateNativeAbiPath("unbound protocol field run");return old_control;}
 std::span<const std::uint8_t> bytes_at_entry(K k,U o,U n)override{return read(k,o,n);}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K k,U o,U n)override{return read(k,o,n);}
};
struct Backend final:CandidateNativeFpInstructionBackend {
 E effects{};U calls{};std::function<void(const I&,const CandidateNativeFpReadView&)> before;
 E prepare_instruction(const I& i,const CandidateNativeFpReadView& view)override{++calls;if(before)before(i,view);return effects;}
};
I request(Op op,bool memory=false,bool alias=false){I i{};i.opcode=op;i.xmm_destination=op==Op::Cvtsd2si32?0u:3u;i.xmm_source=memory?0u:alias?i.xmm_destination:5u;
 i.origin.evidence_instruction=0x73001000;i.origin.virtual_instruction=0x74001000;i.origin.code_selector=std::uint16_t{0x33};i.origin.data_selector=std::uint16_t{0x2B};
 i.operand_kind=memory?CandidateNativeFpOperandKind::CapturedMemory:CandidateNativeFpOperandKind::XmmRegister;
 if(memory){i.origin.memory_token=0x88000;i.captured_operand=pattern(op==Op::Addpd||op==Op::Mulpd?16u:8u);}return i;}
bool exact(Op op){return op==Op::Cvtdq2pd;}bool gp(Op op){return op==Op::Cvtsd2si32;}
U width(Op op){return op==Op::Addpd||op==Op::Mulpd||exact(op)?16u:8u;}
E advanced(const I& i,U control=0x1F80){E e{};e.completion=C::Advanced;
 if(gp(i.opcode)){e.writeback=WB::Produced;e.result_destination=D::FullGp32;e.result=bits(0x89ABCDEF);}
 else e.writes[e.write_count++]={{F::XmmRegister,i.xmm_destination},0,pattern(width(i.opcode))};
 if(!exact(i.opcode))e.writes[e.write_count++]={mx,0,bits(control)};return e;}
E delivered(const I& i,U control,U cause){E e{};e.completion=C::ExceptionDelivered;e.writes[0]={mx,0,bits(control|cause)};e.write_count=1;e.delivery=CandidateNativeFpDelivery{19,0,control|cause,cause,i.origin,i.origin};return e;}
struct Case {
 Inputs inputs;CandidateNativeFpState fp{inputs,52};CandidateNativeConditionState flags{52};Backend backend;
 Case(){flags.apply({0x8D5,0x895,0});}
 void csr(U control){set(fp,mx,bits(control));}
 auto prepare(const I& i){return fp.prepare_instruction(i,backend,flags);}
 void run(const I& i){auto p=prepare(i);fp.commit_instruction(p,flags);}
};
void ordinary_shapes(){
 for(Op op:operations)for(bool memory:{false,true})for(bool alias:{false,true}){Case c;const auto i=request(op,memory,alias);if(!exact(op))c.csr(0x1F80);c.backend.effects=advanced(i);auto p=c.prepare(i);
  check(p.completion()==C::Advanced,"constructed per-instruction effect advances");
  if(gp(op))check(p.writeback()==WB::Produced&&p.result_destination()==D::FullGp32&&equal(p.result_bytes(),bits(0x89ABCDEF)),"rounded double conversion exposes exactly its authored GP32 result");
  else check(p.writeback()==WB::None&&p.result_bytes().size==0,"XMM result uses state delta without external writeback");
  c.fp.commit_instruction(p,c.flags);check(c.flags.read(0x8D5)==0x895&&c.inputs.reads.empty(),"protocol preserves integer flags and never acquires unrelated FP fields");
  if(!gp(op)){check(equal(c.fp.read_field({F::XmmRegister,i.xmm_destination},0,width(op)),pattern(width(op))),"full produced destination run commits atomically");
   if(width(op)==8)rejected([&]{(void)c.fp.read_field({F::XmmRegister,i.xmm_destination},8,8);},"scalar high64 remains unavailable rather than read or fabricated");
  }else rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,16);},"GP conversion cannot manufacture an XMM destination");
  if(exact(op))rejected([&]{(void)c.fp.read_field(mx,0,4);},"exact signed-pair conversion leaves MXCSR unbound and unchanged");
 }
 for(Op op:operations){Case c;const auto i=request(op);if(!exact(op))c.csr(0x1F80);set(c.fp,{F::XmmRegister,i.xmm_destination},pattern(16,0xA0));c.backend.effects=advanced(i);c.run(i);
  if(width(op)==8&&!gp(op))check(equal(c.fp.read_field({F::XmmRegister,i.xmm_destination},8,8),pattern(8,0xA8)),"scalar result preserves the exact old high64 bytes");
 }
}
void malformed_requests(){
 for(Op op:operations)for(U fault=0;fault<11;++fault){Case c;auto i=request(op,true);c.backend.effects=advanced(i);
  switch(fault){case 0:i.xmm_destination=8;break;case 1:i.xmm_source=8;break;case 2:i.logical_st_index=1;break;case 3:i.captured_operand.size=7;break;case 4:i.captured_operand.size=17;break;case 5:i.xmm_source=1;break;case 6:i.operand_kind=CandidateNativeFpOperandKind::None;break;case 7:i.operand_kind=CandidateNativeFpOperandKind::CapturedSigned32;i.captured_operand=bits(0);break;case 8:i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;break;case 9:i.operand_kind=static_cast<CandidateNativeFpOperandKind>(255);break;case 10:i.captured_operand.size=width(op)==16&&!exact(op)?8:16;break;}
  rejected([&]{(void)c.prepare(i);},"malformed double request rejects before numeric backend");check(c.backend.calls==0,"request validation precedes backend acquisition");
 }
 {Case c;auto i=request(Op::Cvtsd2si32);i.xmm_destination=1;c.backend.effects=advanced(i);rejected([&]{(void)c.prepare(i);},"unused GP-conversion XMM destination must be canonical zero");}
}
void malformed_effects(){
 for(Op op:operations)for(U fault=0;fault<16;++fault){Case c;const auto i=request(op);c.csr(0x1F80);auto& e=c.backend.effects;e=advanced(i);const U csr=exact(op)?0u:e.write_count-1;
  switch(fault){
  case 0:e.completion=C::Unspecified;break;
  case 1:e.conditions.known_mask=1;break;
  case 2:e.conditions.value=1;break;
  case 3:e.conditions.undefined_mask=4;break;
  case 4:e.detected_x87_causes=std::uint16_t{0};break;
  case 5:e.pending_x87_causes_after=std::uint16_t{0};break;
  case 6:e.unbound_environment_fields[0]={F::X87Opcode,0};e.unbound_environment_count=1;break;
  case 7:e.writes[e.write_count++]={{F::X87StatusWord,0},0,bits(0,2)};break;
  case 8:e.write_count=0;break;
  case 9:e.writes[csr].captured.size=3;break;
  case 10:e.writes[0].offset=1;break;
  case 11:e.writes[0].field={F::XmmRegister,7};break;
  case 12:e.result=bits(0,8);break;
  case 13:e.writeback=WB::Suppressed;break;
  case 14:e.delivery=CandidateNativeFpDelivery{19,0,0x1F81,1,i.origin,{}};break;
  case 15:if(gp(op))e.result_destination=D::LowAx;else e.writes[0].captured.size=width(op)==16?8:16;break;
  }
  rejected([&]{(void)c.prepare(i);},"malformed backend cannot expose unrelated, partial or missing outputs");check(word(c.fp.read_field(mx,0,4))==0x1F80&&c.flags.read(0x8D5)==0x895,"rejected backend leaves current controls/conditions uncommitted");
 }
 {Case c;const auto i=request(Op::Cvtdq2pd);c.backend.effects=advanced(i);c.backend.effects.writes[c.backend.effects.write_count++]={mx,0,bits(0x1F80)};rejected([&]{(void)c.prepare(i);},"exact conversion cannot demand or publish even an unchanged MXCSR delta");check(c.inputs.reads.empty(),"exact conversion effect rejection never materializes MXCSR");}
}
std::vector<U> cause_bits(Op op){if(gp(op))return {1,0x20};if(op==Op::Divsd)return {1,2,4,8,0x10,0x20};return {1,2,8,0x10,0x20};}
void sticky_status(){
 for(Op op:operations){if(exact(op))continue;const auto i=request(op);const auto causes=cause_bits(op);
  for(U old=0;old<64;++old){std::set<U> reachable{old};for(U cause:causes){const auto prior=reachable;for(U status:prior)reachable.insert(status|cause);}
   for(U current=0;current<64;++current){Case c;c.csr(0x1F80|old);c.backend.effects=advanced(i,0x1F80|current);
    if(reachable.contains(current)){c.run(i);check(word(c.fp.read_field(mx,0,4))==(0x1F80|current),"allowed cause powerset preserves every old sticky flag");}
    else rejected([&]{(void)c.prepare(i);},"cleared sticky or impossible instruction cause rejects");
   }
  }
  for(U rc=0;rc<4;++rc)for(U denormal_control:{0u,0x40u,0x8000u,0x8040u}){Case c;const U control=0x1F80|(rc<<13)|denormal_control;c.csr(control);c.backend.effects=advanced(i,control);c.run(i);check(word(c.fp.read_field(mx,0,4))==control,"current rounding/DAZ/FTZ controls are preserved as supplied");}
  for(U bit=6;bit<32;++bit){Case c;c.csr(0x1F80);c.backend.effects=advanced(i,0x1F80^(1u<<bit));rejected([&]{(void)c.prepare(i);},"backend cannot alter a control or reserved MXCSR bit");}
  {Case c;c.csr(0x11F81);c.backend.effects=advanced(i,0x11F81);rejected([&]{(void)c.prepare(i);},"reserved old high MXCSR bits reject without being normalized");}
  {Case c;c.csr(0x1F01);c.backend.effects=advanced(i,0x1F01);c.run(i);check(word(c.fp.read_field(mx,0,4))==0x1F01,"an old unmasked sticky IE alone does not constitute a newly detected SIMD fault");}
 }
}
void immediate_faults(){
 for(Op op:operations){if(exact(op))continue;const auto i=request(op);
  for(U cause:cause_bits(op)){const U control=0x1F80&~(cause<<7);
   {Case c;c.csr(control);set(c.fp,{F::XmmRegister,i.xmm_destination},pattern(16,0xA0));c.backend.effects=delivered(i,control,cause);auto p=c.prepare(i);check(p.completion()==C::ExceptionDelivered&&p.writeback()==WB::None,"constructed unmasked SIMD fault suppresses all external output");c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field(mx,0,4))==(control|cause)&&equal(c.fp.read_field({F::XmmRegister,i.xmm_destination},0,16),pattern(16,0xA0)),"immediate fault commits status while preserving entire old XMM destination");check(c.flags.read(0x8D5)==0x895,"SIMD delivery preserves native integer conditions");}
   {Case c;c.csr(control);c.backend.effects=advanced(i,control|cause);rejected([&]{(void)c.prepare(i);},"new unmasked cause cannot falsely advance normally");}
   for(U fault=0;fault<12;++fault){Case c;c.csr(control);auto& e=c.backend.effects;e=delivered(i,control,cause);auto& d=*e.delivery;
    switch(fault){case 0:d.native_vector=16;break;case 1:d.x87_status=1;break;case 2:d.mxcsr_status^=0x20;break;case 3:d.unmasked_causes=0;break;case 4:d.unmasked_causes=0x40;break;case 5:d.delivery_origin.virtual_instruction=0x1234;break;case 6:d.delivery_origin.code_selector=std::uint16_t{0x43};break;case 7:d.detection_origin->memory_token=0xBAD;break;case 8:e.writes[e.write_count++]={{F::XmmRegister,i.xmm_destination},0,pattern(width(op))};break;case 9:e.writeback=WB::Produced;e.result_destination=D::FullGp32;e.result=bits(0);break;case 10:e.writes[0].captured=bits(0x1F80|cause);d.mxcsr_status=0x1F80|cause;break;case 11:d.delivery_origin.evidence_instruction+=1;break;}
    rejected([&]{(void)c.prepare(i);},"malformed fault cannot change cause/control/origin or publish a normal result");
   }
  }
 }
}
void transactions(){
 for(Op op:operations){const auto i=request(op);
  {Case c;if(!exact(op))c.csr(0x1F80);c.backend.effects=advanced(i);auto p=c.prepare(i);c.flags.apply({1,1,0});rejected([&]{c.fp.commit_instruction(p,c.flags);},"condition generation change invalidates the prepared double instruction");}
  {Case c;if(!exact(op))c.csr(0x1F80);c.backend.effects=advanced(i);auto p=c.prepare(i);set(c.fp,{F::XmmRegister,7},pattern(16,0xA0));rejected([&]{c.fp.commit_instruction(p,c.flags);},"FP generation change invalidates the prepared double instruction");}
  {Case c;if(!exact(op))c.csr(0x1F80);c.backend.effects=advanced(i);c.backend.before=[&](const I&,const CandidateNativeFpReadView&){c.flags.apply({1,0,0});};rejected([&]{(void)c.prepare(i);},"callback state mutation prevents any prepared publication");}
  if(exact(op))continue;
  {Case c;c.inputs.supply_control=true;c.backend.effects=advanced(i);c.inputs.on_read=[&]{set(c.fp,mx,bits(0x3F80));};rejected([&]{(void)c.prepare(i);},"MXCSR provider replacement during validation preserves source snapshot but rejects a stale transaction");check(word(c.fp.read_field(mx,0,4))==0x3F80,"provider's actual mutation survives without publishing the synthetic instruction");}
  {Case c;c.backend.effects=advanced(i);rejected([&]{(void)c.prepare(i);},"nonexact double form requires its actual MXCSR input");check(c.inputs.reads.size()==1&&std::get<0>(c.inputs.reads[0])==mx&&std::get<2>(c.inputs.reads[0])==4,"only consumed control run is acquired before unavailable-control rejection");}
 }
}
}
int main(){try{ordinary_shapes();malformed_requests();malformed_effects();sticky_status();immediate_faults();transactions();std::cout<<"Double SSE protocol: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Double SSE protocol after "<<checks<<": "<<e.what()<<'\n';return 1;}}
