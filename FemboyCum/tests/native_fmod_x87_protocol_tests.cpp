#include "fc/candidate_native_fp.hpp"
#include <array>
#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <vector>
namespace {
using namespace fc;using U=std::uint32_t;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using O=CandidateNativeFpOpcode;using C=CandidateNativeFpCompletion;using WB=CandidateNativeFpWriteback;
constexpr K sw{F::X87StatusWord,0},cw{F::X87ControlWord,0},tw{F::X87TagWord,0};
U checks{};
void check(bool p,const char* why){++checks;if(!p)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bytes(U v,U count=2){B b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(v>>(8*n));return b;}
B indefinite(){B b{};b.size=10;b.bytes[7]=0xC0;b.bytes[8]=0xFF;b.bytes[9]=0xFF;return b;}
U word(const B& b){U v=0;for(U n=0;n<b.size&&n<4;++n)v|=U(b.bytes[n])<<(8*n);return v;}
struct Input final:CandidateNativeFpInputs {
 struct Cell{K key;U offset;std::uint8_t value;};std::vector<Cell> cells;
 std::vector<std::array<U,4>> reads;std::array<std::uint8_t,16> scratch{};
 void set(K k,U offset,const B& b){for(U n=0;n<b.size;++n)cells.push_back({k,offset+n,b.bytes[n]});}
 std::span<const std::uint8_t> bytes_at_entry(K k,U offset,U count)override{
  reads.push_back({U(k.field),k.index,offset,count});
  for(U n=0;n<count;++n){const auto found=std::find_if(cells.rbegin(),cells.rend(),[&](const Cell& c){return c.key==k&&c.offset==offset+n;});
   if(found==cells.rend())throw UnsupportedCandidateNativeAbiPath("unconsumed protocol input unavailable");scratch[n]=found->value;}
  return {scratch.data(),count};
 }
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{throw UnsupportedCandidateNativeAbiPath("no protocol opaque phase");}
};
struct Case{Input input;CandidateNativeFpState fp{input,4151};CandidateNativeConditionState flags{4151};Case(){flags.apply({0x8D5,0x895,0});}};
struct Backend final:CandidateNativeFpInstructionBackend{E effect{};std::function<void()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{if(action)action();return effect;}};
I request(O op){I i{};i.opcode=op;i.origin.evidence_instruction=0x64001000;return i;}
void env(E& e){for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector})e.unbound_environment_fields[e.unbound_environment_count++]={f,0};}
E computational(U status,U cause=0){E e{};e.completion=C::Advanced;e.writes[e.write_count++]={sw,0,bytes(status)};e.detected_x87_causes=std::uint16_t(cause);e.pending_x87_causes_after=std::uint16_t{0};env(e);return e;}
void normal_flags(Case& c){check(c.flags.read(0x8D5)==0x895,"x87 preserves actual integer flags");}
void status_store(){
 for(U status:{0u,0x82A5u,0xFFFFu}){Case c;c.input.set(sw,0,bytes(status));Backend b;b.effect.completion=C::Advanced;b.effect.writeback=WB::Produced;b.effect.result_destination=CandidateNativeFpResultDestination::MemoryOperand;b.effect.result=bytes(status);
  auto p=c.fp.prepare_instruction(request(O::FnstswMemory16),b,c.flags);check(word(p.result_bytes())==status,"no-wait status store returns exact current two bytes");c.fp.commit_instruction(p,c.flags);normal_flags(c);
  check(c.input.reads==std::vector<std::array<U,4>>{{U(F::X87StatusWord),0,0,2}},"status store never demands CW, tags, raw values or environment");
 }
 for(U fault=0;fault<4;++fault){Case c;c.input.set(sw,0,bytes(0x82A5));Backend b;b.effect.completion=C::Advanced;b.effect.writeback=WB::Produced;b.effect.result_destination=CandidateNativeFpResultDestination::MemoryOperand;b.effect.result=bytes(0x82A5);
  if(fault==0)b.effect.result.bytes[0]^=1;else if(fault==1)b.effect.writes[b.effect.write_count++]={cw,0,bytes(0x37F)};else if(fault==2)env(b.effect);else b.effect.pending_x87_causes_after=std::uint16_t{1};
  rejected([&]{auto p=c.fp.prepare_instruction(request(O::FnstswMemory16),b,c.flags);(void)p;},"malformed no-wait store cannot invent status/environment/control effects");normal_flags(c);
 }
 {Case c;c.input.set(sw,0,bytes(0x1234));Backend b;b.effect.completion=C::Advanced;b.effect.writeback=WB::Produced;b.effect.result_destination=CandidateNativeFpResultDestination::MemoryOperand;b.effect.result=bytes(0x1234);auto p=c.fp.prepare_instruction(request(O::FnstswMemory16),b,c.flags);c.flags.apply({1,0,0});rejected([&]{(void)p.result_bytes();},"changed condition generation invalidates produced status before exposure");}
}
void signs_and_empty(){
 for(O op:{O::Fabs,O::Fchs}){Case c;c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0xFC,1));c.input.set({F::X87PhysicalRegister,0},9,bytes(0xBF,1));Backend b;b.effect=computational(0);b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,0},9,bytes(0x3F,1)};
  auto p=c.fp.prepare_instruction(request(op),b,c.flags);c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field({F::X87PhysicalRegister,0},9,1))==0x3F,"normal sign operation updates only the current sign byte");normal_flags(c);
  check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](const auto& r){return r[0]==U(F::X87ControlWord)||(r[0]==U(F::X87PhysicalRegister)&&r[2]!=9);}),"normal sign operation leaves controls and magnitude unavailable");
  rejected([&]{(void)c.fp.read_field({F::X87PhysicalRegister,0},0,1);},"sign operation cannot fabricate old magnitude bytes");
 }
 for(U negative:{0u,1u}){Case c;c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0xFF,1));c.input.set({F::X87PhysicalRegister,0},9,bytes(negative?0x80u:0u,1));Backend b;b.effect=computational(negative?0x4300u:0x4100u);
  auto p=c.fp.prepare_instruction(request(O::Fxam),b,c.flags);c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field(sw,0,2))==(negative?0x4300u:0x4100u),"empty FXAM retains actual sign in C1 and empty class");normal_flags(c);
  check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](const auto& r){return r[0]==U(F::X87ControlWord)||(r[0]==U(F::X87PhysicalRegister)&&r[2]!=9);}),"empty classification consumes sign without absent raw magnitude or CW");
 }
}
void load_stack_priority(){
 // Literal states independently observed with isolated FLD ST1 probes. An
 // empty source wins C1=0 over simultaneous occupied push target, and no raw
 // source/target value is consumed to invent the masked indefinite result.
 for(bool empty_source:{false,true}){Case c;c.input.set(cw,0,bytes(0x37F));c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(empty_source?0x3FFCu:0x3FF0u));Backend b;b.effect=computational(empty_source?0x3841u:0x3A41u,1);b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,7},0,indefinite()};b.effect.writes[b.effect.write_count++]={tw,1,bytes(0xBF,1)};auto i=request(O::FldSt);i.logical_st_index=1;
  auto p=c.fp.prepare_instruction(i,b,c.flags);c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field(sw,0,2))==(empty_source?0x3841u:0x3A41u),"FLD source-empty and source-full collisions have distinct actual C1 priority");check(word(c.fp.read_field(tw,0,2))==(empty_source?0xBFFCu:0xBFF0u),"only current push slot tag changes");normal_flags(c);
  check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](const auto& r){return r[0]==U(F::X87PhysicalRegister);}),"masked FLD collision does not demand unavailable raw source magnitude");
 }
 {Case c;c.input.set(cw,0,bytes(0x37F));c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0x3FFC));Backend b;b.effect=computational(0x3A41,1);b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,7},0,indefinite()};b.effect.writes[b.effect.write_count++]={tw,1,bytes(0xBF,1)};auto i=request(O::FldSt);i.logical_st_index=1;rejected([&]{auto p=c.fp.prepare_instruction(i,b,c.flags);(void)p;},"simultaneous underflow/overflow must not report overflow C1");}
}
void pending_and_origins(){
 {Case c;c.input.set(cw,0,bytes(0x37E));c.input.set(sw,0,bytes(0x8081));Backend b;auto i=request(O::Fabs);b.effect.completion=C::ExceptionDelivered;b.effect.detected_x87_causes=std::uint16_t{0};b.effect.pending_x87_causes_after=std::uint16_t{1};b.effect.delivery=CandidateNativeFpDelivery{16,0x8081,0,1,i.origin,{}};
  auto p=c.fp.prepare_instruction(i,b,c.flags);check(p.completion()==C::ExceptionDelivered&&p.delivery()->unmasked_causes==1,"waiting sign operation exposes only exact old pending envelope");c.fp.commit_instruction(p,c.flags);normal_flags(c);check(std::none_of(c.input.reads.begin(),c.input.reads.end(),[](const auto& r){return r[0]==U(F::X87TagWord)||r[0]==U(F::X87PhysicalRegister);}),"pending delivery never demands normal tag/raw operands");
 }
 {Case c;c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0xFC,1));c.input.set({F::X87PhysicalRegister,0},9,bytes(0xBF,1));c.input.set({F::X87DataPointer,0},0,bytes(0x12345678,4));Backend b;b.effect=computational(0);b.effect.unbound_environment_count=0;auto i=request(O::Fabs);i.origin.virtual_instruction=0x71000000;i.origin.code_selector=std::uint16_t{0x33};i.origin.x87_opcode=std::uint16_t{0x1E1};b.effect.writes[b.effect.write_count++]={{F::X87InstructionPointer,0},0,bytes(0x71000000,4)};b.effect.writes[b.effect.write_count++]={{F::X87InstructionSelector,0},0,bytes(0x33)};b.effect.writes[b.effect.write_count++]={{F::X87Opcode,0},0,bytes(0x1E1)};b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,0},9,bytes(0x3F,1)};
  auto p=c.fp.prepare_instruction(i,b,c.flags);c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field({F::X87InstructionPointer,0},0,4))==0x71000000&&word(c.fp.read_field({F::X87DataPointer,0},0,4))==0x12345678,"register computation maps genuine FIP while preserving prior FDP");normal_flags(c);
 }
}
// Constructed protocol evidence from Intel SDM Vol1 sections8.5.4-8.5.6
// and Vol2A FCOM/FCOMP. No unmasked hardware instruction is executed here.
void memory_env(E& e){env(e);for(F f:{F::X87DataPointer,F::X87DataSelector})e.unbound_environment_fields[e.unbound_environment_count++]={f,0};}
B raw_power(U exponent,bool negative=false){B b{};b.size=10;b.bytes[7]=0x80;b.bytes[8]=std::uint8_t(exponent);b.bytes[9]=std::uint8_t((exponent>>8)|(negative?0x80u:0u));return b;}
I memory_request(O op){auto i=request(op);i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand.size=8;i.captured_operand.bytes[7]=0x40;return i;}
void independently_constructed_unmasked_contracts(){
 // Ordered QNaN compare, unmasked invalid: C1 clears; old comparison bits and TOP remain.
 {Case c;c.input.set(cw,0,bytes(0x37E));c.input.set(sw,0,bytes(0x0300));c.input.set(tw,0,bytes(0xFFFE));auto nan=raw_power(0x7FFF);nan.bytes[7]=0xC0;c.input.set({F::X87PhysicalRegister,0},0,nan);Backend b;b.effect=computational(0x8181,1);b.effect.unbound_environment_count=0;memory_env(b.effect);b.effect.pending_x87_causes_after=std::uint16_t{1};auto i=memory_request(O::Fcomp64);
  auto p=c.fp.prepare_instruction(i,b,c.flags);Backend bad;bad.effect=b.effect;bad.effect.writes[0].captured=bytes(0xC581);rejected([&]{auto q=c.fp.prepare_instruction(i,bad,c.flags);(void)q;},"unmasked ordered compare cannot establish a new comparison outcome");c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field(sw,0,2))==0x8181&&word(c.fp.read_field(tw,0,2))==0xFFFE,"ordered unmasked invalid retains comparison bits, stack and tags but clears C1");normal_flags(c);
 }
 // Exact wide overflow into the adjusted exponent domain still writes ST0.
 {Case c;c.input.set(cw,0,bytes(0x377));c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0xFFFC));B maximum{};maximum.size=10;for(U n=0;n<8;++n)maximum.bytes[n]=0xFF;maximum.bytes[8]=0xFE;maximum.bytes[9]=0x7F;c.input.set({F::X87PhysicalRegister,0},0,maximum);B adjusted=maximum;adjusted.bytes[8]=0xFF;adjusted.bytes[9]=0x1F;Backend b;b.effect=computational(0x8088,8);b.effect.unbound_environment_count=0;memory_env(b.effect);b.effect.pending_x87_causes_after=std::uint16_t{8};b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,0},0,adjusted};auto i=memory_request(O::Fmul64);
  auto p=c.fp.prepare_instruction(i,b,c.flags);Backend bad;bad.effect=b.effect;bad.effect.write_count=1;rejected([&]{auto q=c.fp.prepare_instruction(i,bad,c.flags);(void)q;},"newly unmasked register overflow must not suppress the adjusted destination");c.fp.commit_instruction(p,c.flags);check(c.fp.read_field({F::X87PhysicalRegister,0},0,10).bytes==adjusted.bytes,"overflow adjusted result is retained with pending OE");normal_flags(c);
 }
 // 1+2^-64 at64-bit precision rounds to1 (tie-even). Unmasked PE still writes and pops.
 {Case c;c.input.set(cw,0,bytes(0x35F));c.input.set(sw,0,bytes(0));c.input.set(tw,0,bytes(0xFFF0));auto one=raw_power(0x3FFF);c.input.set({F::X87PhysicalRegister,0},0,raw_power(0x3FBF));c.input.set({F::X87PhysicalRegister,1},0,one);Backend b;b.effect=computational(0x88A0,0x20);b.effect.pending_x87_causes_after=std::uint16_t{0x20};b.effect.writes[b.effect.write_count++]={{F::X87PhysicalRegister,1},0,one};b.effect.writes[b.effect.write_count++]={tw,0,bytes(0xF3,1)};auto i=request(O::FaddpSt);i.logical_st_index=1;
  auto p=c.fp.prepare_instruction(i,b,c.flags);Backend bad;bad.effect=b.effect;bad.effect.write_count=2;rejected([&]{auto q=c.fp.prepare_instruction(i,bad,c.flags);(void)q;},"newly unmasked precision does not suppress the FADDP pop");c.fp.commit_instruction(p,c.flags);check(word(c.fp.read_field(sw,0,2))==0x88A0&&word(c.fp.read_field(tw,0,2))==0xFFF3,"unmasked precision commits rounded register result and exact pop");normal_flags(c);
 }
}
}
int main(){try{independently_constructed_unmasked_contracts();status_store();signs_and_empty();load_stack_priority();pending_and_origins();std::cout<<"fmod x87 protocol: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"fmod x87 protocol after "<<checks<<": "<<e.what()<<'\n';return 1;}}
