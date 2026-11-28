#include "native_rsqrtps_fixture.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <iostream>
#include <vector>
#include <xmmintrin.h>
namespace {
using U=std::uint32_t;using V=std::array<U,4>;using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;using B=fc::CandidateNativeFpBytes;
using I=fc::CandidateNativeFpInstruction;using E=fc::CandidateNativeFpInstructionEffects;using O=fc::CandidateNativeFpOpcode;using Kind=fc::CandidateNativeFpOperandKind;
std::size_t checks{};void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,"invalid unary protocol must fail");}
B encode(V v,U size=16){B b{};b.size=std::uint8_t(size);for(U n=0;n<size;++n)b.bytes[n]=std::uint8_t(v[n/4]>>((n%4)*8));return b;}
V lanes(B b){check(b.size==16,"exact unary128-bit result");V v{};for(U n=0;n<16;++n)v[n/4]|=U(b.bytes[n])<<((n%4)*8);return v;}
struct Inputs final:fc::CandidateNativeFpInputs {
 U source,destination;V value;bool missing_destination=true;std::vector<std::array<U,4>> reads;std::array<std::uint8_t,16> scratch{};
 Inputs(U d,U s,V v):source(s),destination(d),value(v){}
 std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{reads.push_back({U(key.field),key.index,offset,count});if(key!=K{F::XmmRegister,std::uint8_t(source)}||offset+count>16||(missing_destination&&key.index==destination&&source!=destination))throw fc::UnsupportedCandidateNativeAbiPath("unconsumed old destination/control/environment unavailable");const auto b=encode(value);std::copy_n(b.bytes.begin()+offset,count,scratch.begin());return {scratch.data(),count};}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("unrequested opaque phase");}
};
struct Case {
 Inputs input;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;I request{};
 Case(V source,U d=2,U s=7,bool memory=false):input(d,s,source),fp(input,38),flags(38){request.opcode=O::Rsqrtps;request.xmm_destination=std::uint8_t(d);request.xmm_source=memory?0:std::uint8_t(s);request.operand_kind=memory?Kind::CapturedMemory:Kind::XmmRegister;if(memory)request.captured_operand=encode(source);request.origin.evidence_instruction=0x4136F287;flags.apply({0x8D5,0x895,0});}
};
V execute(Case& c,NativeRsqrtpsFixture& backend){auto ticket=c.fp.prepare_instruction(c.request,backend,c.flags);check(ticket.completion()==fc::CandidateNativeFpCompletion::Advanced&&ticket.result_bytes().size==0,"unary reciprocal produces no external result");c.fp.commit_instruction(ticket,c.flags);const auto result=lanes(c.fp.read_field({F::XmmRegister,c.request.xmm_destination},0,16));check(c.flags.read(0x8D5)==0x895&&backend.last_host_restored,"integer flags and entire host FP image retained");check(c.input.reads.size()==(c.request.operand_kind==Kind::CapturedMemory?0u:1u),"exact unary source only; old destination and all environment remain lazy");return result;}
struct Canned final:fc::CandidateNativeFpInstructionBackend{E value{};U calls{};std::function<void(const fc::CandidateNativeFpReadView&)> action;E prepare_instruction(const I&,const fc::CandidateNativeFpReadView& before)override{++calls;if(action)action(before);return value;}};
E normal(const Case& c,V value){E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.write_count=1;e.writes[0]={{F::XmmRegister,c.request.xmm_destination},0,encode(value)};return e;}
void numerical(NativeRsqrtpsFixture& backend){
 // Intel SDM090 RSQRTPS: independent of RC/DAZ/FTZ and no SIMD FP exceptions.
 // Positive normal approximations satisfy relative error <=1.5*2^-12; exact
 // estimate identity across different processors is not an asserted contract.
 // https://cdrdv2-public.intel.com/874240/325462-090-sdm-vol-1-2abcd-3abcd-4.pdf
 struct Literal{V input,result;};const Literal cases[]{
  {{0,0x80000000,0x7F800000,0xFF800000},{0x7F800000,0xFF800000,0,0xFFC00000}},
  {{1,0x80000001,0x007FFFFF,0x807FFFFF},{0x7F800000,0xFF800000,0x7F800000,0xFF800000}},
  {{0xBF800000,0xC0400000,0x7FC12345,0xFFC54321},{0xFFC00000,0xFFC00000,0x7FC12345,0xFFC54321}},
  {{0x7F812345,0xFF854321,0x7FC00000,0xFFC00000},{0x7FC12345,0xFFC54321,0x7FC00000,0xFFC00000}}
 };
 for(const auto& v:cases)for(U d=0;d<8;++d)for(U s=0;s<8;++s){Case c(v.input,d,s);check(execute(c,backend)==v.result,"independent literal mixed-lane special values");}
 for(const auto& v:cases){Case c(v.input,3,0,true);check(execute(c,backend)==v.result,"captured memory preserves exact four input encodings");}
 for(U n=0;n<128;++n){const V input{0x00800000u+((n*7919u)&0x7FFFFFu),0x3E000000u+((n*123457u)&0x00FFFFFFu),0x40000000u+((n*91919u)&0x00FFFFFFu),0x7E000000u+((n*65993u)&0x00FFFFFFu)};Case self(input,4,4),distinct(input,1,6),memory(input,7,0,true);const auto a=execute(self,backend),b=execute(distinct,backend),c=execute(memory,backend);check(a==b&&b==c,"one host produces identical lane estimates for self/distinct/memory forms");for(U lane=0;lane<4;++lane){const double source=double(std::bit_cast<float>(input[lane])),result=double(std::bit_cast<float>(a[lane])),reference=1.0/std::sqrt(source);check(std::abs((result-reference)/reference)<=1.5/4096.0,"independent SDM approximation error bound for positive normal lane");}}
 const U saved=_mm_getcsr();struct Restore{U csr;~Restore(){_mm_setcsr(csr);}}restore{saved};const U daz_count=(backend.mxcsr_mask&0x40)?2u:1u,ftz_count=(backend.mxcsr_mask&0x8000)?2u:1u;
 for(U rc=0;rc<4;++rc)for(U daz=0;daz<daz_count;++daz)for(U ftz=0;ftz<ftz_count;++ftz)for(U sticky:{0u,0x15u,0x3Fu})for(U masks:{0u,0x1F80u}){const U csr=(rc<<13)|(daz<<6)|(ftz<<15)|sticky|masks;_mm_setcsr(csr);Case c(cases[2].input);check(execute(c,backend)==cases[2].result,"actual host controls/sticky/masks do not affect reciprocal special results");check(_mm_getcsr()==csr,"host MXCSR including unmasked sticky input is exactly restored");}
}
void protocols(NativeRsqrtpsFixture& backend){
 check(U(O::Rsqrtps)==38&&U(O::CmpNeqSs)==37,"unary packed opcode appended38");Case model({});std::vector<I> invalid;
 for(U size:{0u,2u,4u,8u}){auto r=model.request;r.operand_kind=Kind::CapturedMemory;r.xmm_source=0;r.captured_operand.size=std::uint8_t(size);invalid.push_back(r);}for(U n=0;n<4;++n){auto r=model.request;if(n==0)r.logical_st_index=1;if(n==1)r.xmm_destination=8;if(n==2){r.operand_kind=Kind::CapturedMemory;r.captured_operand.size=16;}if(n==3){r.operand_kind=Kind::CapturedSigned32;r.captured_operand.size=4;}invalid.push_back(r);}for(auto r:invalid){Case c({});Canned b;rejected([&]{(void)c.fp.prepare_instruction(r,b,c.flags);});check(b.calls==0&&c.input.reads.empty(),"invalid unary request precedes all providers");}
 for(U variant=0;variant<9;++variant){Case c({});Canned b;b.value=normal(c,{});if(variant==0)b.value.writes[0].captured.size=4;if(variant==1)b.value.writes[0].offset=4;if(variant==2)b.value.writes[0].field={F::XmmRegister,1};if(variant==3)b.value.write_count=0;if(variant==4){b.value.write_count=2;b.value.writes[1]={{F::Mxcsr,0},0,encode({},4)};}if(variant==5)b.value.conditions={1,1,0};if(variant==6)b.value.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;if(variant==7)b.value.detected_x87_causes=std::uint16_t{1};if(variant==8){b.value.unbound_environment_count=1;b.value.unbound_environment_fields[0]={F::X87InstructionPointer,0};}rejected([&]{(void)c.fp.prepare_instruction(c.request,b,c.flags);});check(c.input.reads.empty(),"unary output validator never queries unrelated environment even on malformed delta");}
 Case stale({0x3F800000,0x40000000,0x40400000,0x40800000});auto t=stale.fp.prepare_instruction(stale.request,backend,stale.flags);stale.flags.apply({1,1,0});rejected([&]{stale.fp.commit_instruction(t,stale.flags);});
 Case mutate({0x3F800000,0x40000000,0x40400000,0x40800000});Canned b;b.value=normal(mutate,{});b.action=[&](const fc::CandidateNativeFpReadView& before){const auto changed=encode({});mutate.fp.write_field({F::XmmRegister,7},0,{changed.bytes.data(),16});check(lanes(before.read_field({F::XmmRegister,7},0,16))==mutate.input.value,"retained unary snapshot still resolves original lazy source after live replacement");};rejected([&]{(void)mutate.fp.prepare_instruction(mutate.request,b,mutate.flags);});
}
}
int main(){try{NativeRsqrtpsFixture backend;numerical(backend);protocols(backend);for(auto n:backend.executions)check(n>0,"all three exact reciprocal machine adapters executed");std::cout<<"RSQRTPS native: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"RSQRTPS after "<<checks<<": "<<e.what()<<'\n';return 1;}}
