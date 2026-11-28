#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_rsqrtss_fixture.hpp"
#include "native_scalar_min_max_fixture.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace generator_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored generator input failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped generator address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short generator region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual generator GP");return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000||(missing_stack&&W(a)<=*missing_stack&&*missing_stack<W(a)+n))throw Failure{};return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
const std::vector<Key>& keys(){static const std::vector<Key> all=[] {std::vector<Key> v{{Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0}};for(U i=0;i<8;++i)v.push_back({Field::X87PhysicalRegister,std::uint8_t(i)});for(U i=0;i<8;++i)v.push_back({Field::XmmRegister,std::uint8_t(i)});v.push_back({Field::Mxcsr,0});for(auto f:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})v.push_back({f,0});return v;}();return all;}
U index(Key key){const auto it=std::find(keys().begin(),keys().end(),key);if(it==keys().end())throw Failure{};return U(it-keys().begin());}
U width(Key key){if(key.field==Field::X87PhysicalRegister)return 10;if(key.field==Field::XmmRegister)return 16;if(key.field==Field::Mxcsr||key.field==Field::X87InstructionPointer||key.field==Field::X87DataPointer)return 4;return 2;}
struct FpPhase{std::array<Bytes,25> fields{};};
void put(FpPhase& p,Key key,U value){auto& b=p.fields[index(key)];b.size=std::uint8_t(width(key));if(b.size>4)throw Failure{};for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(value>>(n*8u));}
U get(const FpPhase& p,Key key){const auto& b=p.fields[index(key)];if(b.size>4)throw Failure{};U value=0;for(U n=0;n<b.size;++n)value|=U(b.bytes[n])<<(n*8u);return value;}
struct FpInputs final:fc::CandidateNativeFpInputs {
    FpPhase initial;std::map<W,FpPhase> phases;
    FpInputs(){for(auto k:keys())initial.fields[index(k)].size=std::uint8_t(width(k));put(initial,{Field::X87ControlWord,0},0x37F);put(initial,{Field::X87TagWord,0},0xFFFF);put(initial,{Field::Mxcsr,0},0x1F80);}
    std::span<const std::uint8_t> read(const FpPhase& p,Key k,U o,U n){const auto& b=p.fields[index(k)];if(o+n>b.size)throw Failure{};return {b.bytes.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return read(initial,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{if(!phases.contains(p.ordinal))throw Failure{};return read(phases.at(p.ordinal),k,o,n);}
};
// This builds the exact extended representation of an authored binary32 return.
// It is no implementation or observation of the original CRT math algorithm.
void return_float(FpPhase& p,U value){
    const U sign=value>>31,exponent=(value>>23)&255,frac=value&0x7FFFFF;
    U tag=0,biased=0;W significand=0;
    if(exponent==255){biased=0x7FFF;significand=(W(1)<<63)|(W(frac)<<40);tag=2;}
    else if(exponent){biased=exponent-127+16383;significand=W(0x800000|frac)<<40;}
    else if(frac){const U count=std::bit_width(frac);biased=U(int(count)-150+16383);significand=W(frac)<<(64-count);}
    else tag=1;
    const U sw=get(p,{Field::X87StatusWord,0}),top=(((sw>>11)&7)+7)&7;
    put(p,{Field::X87StatusWord,0},(sw&~0x3800u)|(top<<11));const U tw=get(p,{Field::X87TagWord,0});put(p,{Field::X87TagWord,0},(tw&~(3u<<(top*2)))|(tag<<(top*2)));
    auto& b=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];b.size=10;
    for(U n=0;n<8;++n)b.bytes[n]=std::uint8_t(significand>>(n*8u));b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t((biased>>8)|(sign<<7));
}

struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativeRsqrtssFixture reciprocal;NativeScalarMinMaxFixture clamp;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Rsqrtss)return reciprocal.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Minss)return clamp.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
enum class Primitive{Grow,Fill,Movement,Fmod};
struct Case;
struct Effects final:fc::CandidateHistoryGeneratorSharedNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&);
 void grow_history_4134e3e0(const Entry& e,const View& v)override{method(Primitive::Grow,e,v);}
 void fill_4200cf20(const Entry& e,const View& v)override{method(Primitive::Fill,e,v);}
 void movement_4146b2e0(const Entry& e,const View& v)override{method(Primitive::Movement,e,v);}
 void fmod_42031040(const Entry& e,const View& v)override{method(Primitive::Fmod,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistoryGeneratorSharedNativeComponents&);
struct Case {
 static constexpr U owner=0x100000,bank=0x200100,new_bank=0x300100,time=0x40000,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Effects effects;Backend numeric;fc::CandidateHistoryGeneratorSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,frame,throw_site{},last_phase{},move_count{},grow_count{},fill_count{};bool trace;std::vector<U> calls;std::vector<double> fmod_args;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U requested=2,U top=0x6000):cpu(m,{0x1000,0x10000,"authored generator physical and redirected frames"},inputs,421),fp(fpin,421),flags(421),effects(*this),components{effects,numeric,{}},q(top),frame(top-0x80),trace(t){
  m.map(0x1000,0xF000,0xA5);m.map(owner,0x2000);m.map(bank-0x100,0x10100,0xA5);m.map(new_bank-0x100,0x10100,0xCC);m.map(time,0x100);m.map(0x42050000,0x30000);m.map(0x42230000,0x50000);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,owner);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);m.put(q,requested);parent=cpu.begin_call(0x4135F495,5);
  m.put(0x4223CA04,time);m.put(time+0x20,bits(.015625f));m.put(0x4223DC24,64);m.put(owner+0x25C,bank);m.put(owner+0x260,bank);m.put(owner+0x264,bank+16*56);m.put(owner,4);m.put(owner+0x2C,1);m.put(owner+0x38,4);m.put(owner+0x7C,1);m.raw(owner+0x94,1)[0]=1;m.put(owner+0x224,0x7C31);for(U n=4;n<56;n+=4)m.put(owner+0x224+n,0x3F000000+n);m.put(owner+0x240,bits(10));m.put(owner+0x88,bits(25));m.put(owner+0x104,bits(10));m.put(owner+0x120,bits(10));m.put(owner+0x124,0);m.put(owner+0x128,0);m.put(owner+0x174,1);m.put(owner+0x194,bits(64));
  const std::pair<U,std::vector<U>> constants[]{{0x4205A530,{0xBF000000}},{0x4205A534,{0xC0400000}},{0x4205A540,{0x7FFFFFFF,0x7FFFFFFF,0x7FFFFFFF,0x7FFFFFFF}},{0x4205A550,{0x00800000}},{0x4205A560,{0x80000000,0x80000000,0x80000000,0x80000000}},{0x4205A5C4,{0}},{0x4205A620,{0x41F00000}},{0x4206CDC8,{0,0x40768000}},{0x4206CDD0,{0xC3B40000}},{0x4206CDD4,{0x43340000}},{0x4206CDD8,{0x43B40000}},{0x4206CDDC,{0xC3340000}},{0x4206CF00,{0x44536000}},{0x4206CF04,{0x42B40000}},{0x4206CF08,{0x43E10000,0xC3E10000}},{0x4206CF10,{0x42580000,0x42900000}}};for(const auto& [a,v]:constants)for(U n=0;n<v.size();++n)m.put(a+n*4,v[n]);
  for(U n=0;n<2;++n){auto& o=components.origins.result_stores[n];o.virtual_instruction=0x71421000+n*16;o.code_selector=std::uint16_t(0x31+n);o.data_selector=std::uint16_t(0x41+n);o.x87_opcode=std::uint16_t(0x150+n);}
  numeric.observer=[this](const Request& r){if(r.opcode!=Op::Fstp32)return;const U n=r.origin.evidence_instruction==0x41343488?0u:1u;check(r.origin.evidence_instruction==(n?0x413438F6u:0x41343488u),"generator result belongs to one of the two actual FSTP instructions");check(r.origin.virtual_instruction==0x71421000+n*16&&r.origin.code_selector==std::uint16_t(0x31+n)&&r.origin.data_selector==std::uint16_t(0x41+n)&&r.origin.x87_opcode==std::uint16_t(0x150+n),"distinct actual FSTP metadata is retained per source occurrence");check(r.origin.memory_token==cpu.reg(R::Esp).read()+(n?0x44u:0x48u),"FSTP destination follows current returned ESP rather than entry frame");};flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void phase(bool copied=true){m.raw(owner+0x94,1)[0]=copied?1:0;m.raw(owner+0x84,1)[0]=1;m.put(owner,1);m.put(owner+0x38,1);m.put(owner+0x7C,2);m.put(owner+0x3C,bits(170));m.put(owner+0x40,bits(190));m.put(owner+0x24C,bits(5));}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::generate_candidate_context_history_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q+4&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"generator restores four physical saves and RET4");check(cpu.exception_chain_head()==(last_phase?0xF0000000u+last_phase:fs),"generator preserves its actual last returned FS0 phase");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);}
double real_arg(const Entry& e,U n){const auto b=e.stack_bytes(e.native().call.entry_esp+4+n*8,8);W raw=0;for(U k=0;k<8;++k)raw|=W(b[k])<<(8*k);return std::bit_cast<double>(raw);}
void Effects::method(Primitive kind,const Entry& e,const View& before){const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"exact primitive receives its own physical CALL continuation");if(c.throw_site==call.instruction){store(e,Case::owner+0x1F0,0x76543210);throw Failure{};}U cleanup=0;std::optional<U> result;
 switch(kind){
 case Primitive::Fill:{const U target=arg(e,0),value=arg(e,1)&255,count=arg(e,2);check(value==0&&count<=4096,"actual in-place fill consumes physical destination, zero byte and extent");std::vector<std::uint8_t> image(count,std::uint8_t(value));e.native().storage.write_bytes(target,image);++c.fill_count;break;}
 case Primitive::Grow:{check(e.reg(R::Ecx).read()==Case::owner+0x25C&&arg(e,1)==e.native().call.pre_call_esp+0x24,"growth receives actual descriptor and unused tag-cell address");const U count=arg(e,0);check(count<=64,"bounded authored native growth request");std::vector<std::uint8_t> image(count*56,0);e.native().storage.write_bytes(Case::new_bank,image);store(e,Case::owner+0x25C,Case::new_bank);store(e,Case::owner+0x260,Case::new_bank+count*56);store(e,Case::owner+0x264,Case::new_bank+count*56);cleanup=8;++c.grow_count;break;}
 case Primitive::Movement:{check(e.reg(R::Ecx).read()==Case::owner+0xFC&&arg(e,0)==Case::owner+0x98,"movement receives actual receiver and current argument-cell pointer");const float dt=std::bit_cast<float>(c.m.peek(Case::time+0x20));for(U n=0;n<3;++n){const float pos=std::bit_cast<float>(c.m.peek(Case::owner+0xFC+n*4)),velocity=std::bit_cast<float>(c.m.peek(Case::owner+0x120+n*4));store(e,Case::owner+0xFC+n*4,bits(pos+velocity*dt));}cleanup=4;++c.move_count;break;}
 case Primitive::Fmod:{const double x=real_arg(e,0),y=real_arg(e,1);check(y==360,"actual fmod modulus is the captured binary64 operand");c.fmod_args.push_back(x);result=bits(float(std::fmod(x,y)));break;}
 }
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.gp[U(R::Eax)]=0xDEAD0000u|U(call.phase.ordinal);p.fs=0xF0000000u+U(call.phase.ordinal);p.site=call.instruction;
 FpPhase numerical=c.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numerical,*result);if(c.on_return)c.on_return(kind,e,p,numerical);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));c.last_phase=U(call.phase.ordinal);
}
}
#define FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::generator_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define generate_candidate_context_history_with_abi_ordinary history_generator_shared_trace_entry
#include "../src/candidate_history_generator_shared_native.cpp"
#undef generate_candidate_context_history_with_abi_ordinary
#undef FC_HISTORY_GENERATOR_SHARED_NATIVE_TRACE
namespace generator_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateHistoryGeneratorSharedNativeComponents& c){fc::history_generator_shared_trace_entry(call,cpu,fp,flags,c);}
void paths(bool trace){
 {Case c(trace);c.run();c.normal();check(c.fill_count==1&&c.move_count==0&&c.m.peek(Case::owner+0x260)==Case::bank+112,"copied source path publishes two records after its exact fill");for(U n=0;n<2;++n){check((c.m.peek(Case::bank+n*56)&0xFFFF)==0x7C31,"native copied header retains carried AH and AL");check(c.m.peek(Case::bank+n*56+0x1C)==bits(10+float(n+1)*.015625f),"source timestamp advances once per copied record");check(c.m.peek(Case::bank+n*56+40)==bits(25),"native copied phase value is preserved");}}
 for(bool copied:{false,true}){Case c(trace);c.phase(copied);c.run();c.normal();check(c.fmod_args==std::vector<double>{195,175},"both native fmod sites receive the actual widened phase values");check(c.m.peek(Case::owner+0x88)==bits(175),"second source normalization publishes the literal current phase");}
 {Case c(trace,3);c.m.raw(Case::owner+0x94,1)[0]=0;c.run();c.normal();check(c.move_count==3,"each generated live record enters one exact movement boundary");for(U n=0;n<3;++n)check(c.m.peek(Case::bank+n*56+4)==bits(float(n+1)*.15625f),"authored native movement effects connect to actual source record stores");}
}
void variants(bool trace){
 {Case c(trace,3);c.m.put(Case::owner+0x25C,0);c.m.put(Case::owner+0x260,0);c.m.put(Case::owner+0x264,0);c.run();c.normal();check(c.grow_count==1&&c.fill_count==0&&c.m.peek(Case::owner+0x260)==Case::new_bank+168,"actual growth boundary owns RET8 and parent SUB ESP8 resumes its physical frame");check((c.m.peek(Case::new_bank)&0xFFFF)==0x7C31,"parent fills actual records in the new native descriptor storage");}
 {Case c(trace,1);c.m.put(Case::owner+0x25C,Case::bank+56);c.m.put(Case::owner+0x260,Case::bank);c.run();c.normal();check(c.fill_count==0&&c.grow_count==0&&c.m.peek(Case::owner+0x260)==Case::bank+112,"signed negative count and unsigned borrow preserve wrapped shrink publication");check((c.m.peek(Case::bank)&0xFFFF0000)==0xA5A50000,"raw shrink path keeps unfilled record padding");}
 {Case c(trace,0);c.run();c.normal();check(c.calls.empty()&&c.m.peek(Case::owner+0x260)==Case::bank,"not-needed count exits without fill or numerical input");}
 {Case c(trace,20);c.m.put(0x4223DC24,1);c.run();c.normal();check(c.m.peek(Case::owner+0x260)==Case::bank+280,"signed five-times global cap limits requested records");}
 for(bool copied:{false,true}){Case c(trace,5);c.m.raw(Case::owner+0x94,1)[0]=copied?1:0;c.m.put(Case::owner+0x38,1);c.m.put(Case::owner,1);c.run();c.normal();check(c.m.peek(Case::owner+0x30)==5,"unphased rollover uses the exact signed division and current counters");}
 for(U old:{0u,1u})for(U jumping:{0u,1u}){Case c(trace,1);c.m.raw(Case::owner+0x94,1)[0]=0;c.m.raw(Case::owner+0x93,1)[0]=std::uint8_t(old);c.m.raw(Case::owner+0x97,1)[0]=std::uint8_t(jumping);c.m.put(Case::owner+0x20C,bits(17));c.run();c.normal();check(c.move_count==1,"ground command alternatives all enter their actual movement boundary");if(old)check(c.m.peek(Case::owner+0xC0)==0,"previous ground command ends with the literal zero command word");}
 for(U phase:{0u,2u}){Case c(trace,1);c.m.raw(Case::owner+0x94,1)[0]=0;c.m.raw(Case::owner+0x91,1)[0]=1;c.m.put(Case::owner+0x34,phase);c.m.put(Case::owner+0xC8,0x12345678);c.run();c.normal();check(c.move_count==1,"half-cycle command mask joins retain native rounded signed midpoint");}
 {Case c(trace,1);c.m.raw(Case::owner+0x94,1)[0]=0;c.m.raw(Case::owner+0x91,1)[0]=1;c.m.put(Case::owner+0x174,0);c.run();c.normal();check(c.m.raw(Case::owner+0x91,1)[0]==0,"air command clears the reached cached-ground selector");}
 for(float angle:{-10.f,0.f,10.f,40.f})for(U flip:{0u,1u}){Case c(trace,1);c.m.raw(Case::owner+0x94,1)[0]=0;c.m.put(Case::owner+0x174,0);c.m.put(Case::owner+0x120,bits(100));c.m.put(Case::owner+0x21C,bits(angle));c.m.raw(Case::owner+0x96,1)[0]=std::uint8_t(flip);c.run();c.normal();if(angle==10)check(c.m.peek(Case::owner+0xC0)==bits(-450),"positive intermediate angle selects the literal negative command");if(angle==-10)check(c.m.peek(Case::owner+0xC0)==bits(450),"negative intermediate angle selects the literal positive command");check(c.move_count==1,"reciprocal-square-root air policy enters exactly one native movement call");}
 for(bool copied:{false,true})for(U special:{0x7FC01234u,0x7F800000u}){Case c(trace,1);c.phase(copied);c.m.put(Case::owner+0x3C,special);c.m.put(Case::owner+0x40,special);c.m.put(Case::owner+0x24C,0);c.run();c.normal();check(c.fmod_args==std::vector<double>{0},"direct classifier source neutralizes reached NaN and infinity before widening the fmod argument");}
}

void current_and_failures(bool trace){
 for(bool copied:{false,true}){Case c(trace,1);c.phase(copied);c.on_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Fmod)return;constexpr U next=0x7000;const auto raw=e.native().storage.read_bytes(c.frame,0x84);const std::vector<std::uint8_t> image(raw.begin(),raw.end());e.native().storage.write_bytes(next,image);c.frame=next;p.gp[U(R::Esp)]=next;};c.run();check(c.cpu.reg(R::Esp).read()==0x7084&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Edi).read()==0x33333333&&c.cpu.reg(R::Ebx).read()==0x11111111&&c.cpu.reg(R::Ebp).read()==0x44444444,"current fmod-returned ESP owns both genuine FSTP destinations, later locals and physical POP/RET4 cells");}
 {Case c(trace,1);c.on_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Fill)return;constexpr U other=Case::owner+0x800;const auto raw=e.native().storage.read_bytes(Case::owner,0x300);const std::vector<std::uint8_t> image(raw.begin(),raw.end());e.native().storage.write_bytes(other,image);store(e,other+0x25C,Case::new_bank);store(e,c.frame+0x1C,other+0x25C);p.gp[U(R::Esi)]=other;};c.run();c.normal();check(c.m.peek(Case::owner+0x260)==Case::bank&&c.m.peek(Case::owner+0xA60)==Case::bank+56,"returned ESI owns the fresh descriptor end publication");check((c.m.peek(Case::new_bank)&0xFFFF)==0x7C31&&(c.m.peek(Case::new_bank)&0xFFFF0000)==0xCCCC0000,"record stores consume the current saved descriptor pointer and preserve redirected unfilled padding");}
 {Case c(trace,1);c.on_return=[](Primitive kind,const Entry&,Phase& p,FpPhase&){if(kind==Primitive::Fill){p.gp[U(R::Ebx)]=Case::bank+56;p.gp[U(R::Eax)].reset();p.gp[U(R::Edx)].reset();}};c.run();c.normal();check(c.m.peek(Case::owner+0x260)==Case::bank+112,"post-fill ADD consumes actual returned EBX without an assumed calling convention");}
 {Case c(trace,1);c.on_return=[](Primitive kind,const Entry&,Phase&,FpPhase& p){if(kind==Primitive::Fill){p.fields[index({Field::XmmRegister,6})].size=0;p.fields[index({Field::XmmRegister,7})].size=0;}};c.run();c.normal();const auto time=c.fp.read_field({Field::XmmRegister,7},0,4);check(word({time.bytes.data(),4})==bits(10.015625f),"source reloads saved XMM7 before consuming a missing returned carrier");rejected([&]{(void)c.fp.read_field({Field::XmmRegister,6},0,4);},"unused returned XMM6 remains lazy after normal source completion");}
 {Case c(trace,1);c.on_return=[&](Primitive kind,const Entry&,Phase& p,FpPhase&){if(kind==Primitive::Fill)p.gp[U(R::Esp)]=0x7400;};c.inputs.missing_stack=0x7414;rejected([&]{c.run();},"post-fill missing current stack local rejects at its first reload");check(c.cpu.reg(R::Esp).read()==0x7400&&c.m.peek(Case::owner+0x260)==Case::bank&&c.m.peek(Case::bank)==0,"shifted-stack failure keeps fill effects before end publication");}
 for(bool copied:{false,true})for(U phase=0;phase<3;++phase){Case c(trace,1);c.m.raw(Case::owner+0x94,1)[0]=copied?1:0;c.m.raw(Case::owner+0x84,1)[0]=phase==2?1:0;c.m.put(Case::owner,1);c.m.put(Case::owner+0x38,1);c.m.put(Case::owner+(phase?0x7Cu:0x2Cu),0);rejected([&]{c.run();},"each actual generator IDIV zero-divisor site rejects after its completed prefix");check(c.m.peek(Case::owner+0x30)==1&&c.m.peek(Case::owner+0x34)==0&&c.m.peek(Case::owner+0x260)==Case::bank+56,"divide failure retains counter resets and prior extent publication");check(c.fmod_args.empty()&&c.move_count==(copied?0u:1u),"divide fault issues only the actually preceding movement and no later fmod");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace,1);c.phase();c.m.failed=c.frame+0x48;c.m.prefix=prefix;rejected([&]{c.run();},"partial FSTP store fails before committing the FP transaction");const auto expected=bytes(bits(195));for(U n=0;n<4;++n)check(c.m.raw(c.frame+0x48+n,1)[0]==(n<prefix?expected[n]:0xA5),"FSTP memory exposes exactly its committed directional prefix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800,"failed result store retains the genuine returned ST0 and TOP before FSTP commit");check(c.m.peek(Case::bank)==0,"failed phase store precedes first record header publication");}
 for(U site:{0x413432ACu,0x413432CCu,0x41343753u,0x41343483u,0x413438F1u}){Case c(trace,1);if(site==0x413432AC){c.m.put(Case::owner+0x25C,0);c.m.put(Case::owner+0x260,0);c.m.put(Case::owner+0x264,0);}if(site==0x41343753)c.m.raw(Case::owner+0x94,1)[0]=0;if(site==0x41343483||site==0x413438F1)c.phase(site==0x41343483);c.throw_site=site;rejected([&]{c.run();},"exact named generator primitive failure escapes");check(c.calls.back()==site&&c.m.peek(Case::owner+0x1F0)==0x76543210,"failed child effect remains at its actual source boundary");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed child invalidates unresolved CPU state");rejected([&]{(void)c.fp.read_field({Field::XmmRegister,0},0,4);},"failed child invalidates unresolved FP state");rejected([&]{(void)c.flags.read(1);},"failed child invalidates unresolved integer conditions");}
 {Case c(trace,1);c.m.missing=Case::time+0x20;rejected([&]{c.run();},"missing current timing operand rejects at actual ADDSS");check(c.fill_count==1&&c.m.peek(Case::owner+0x260)==Case::bank+56&&c.m.peek(Case::bank)==0,"missing scalar input retains fill and end publication before a record store");}
 {Case c(trace,1);c.m.put(c.q-4,0xBADD0000);rejected([&]{c.run();},"closed RET mismatch follows actual POPs");check(c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.m.peek(Case::bank+0x1C)==bits(10.015625f),"return failure retains restored saved registers and completed source record");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::generate_candidate_context_history_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged generator boundary rejects before the prologue");check(c.m.writes.empty(),"invalid boundary writes no frame or descriptor prefix");}
 {Case c(trace,1);c.run();rejected([&]{c.run();},"closed generator boundary cannot be reused");}
}

}
int main(){using namespace generator_shared_fixture;try{for(bool trace:{false,true}){paths(trace);variants(trace);current_and_failures(trace);}check(coverage.size()==421,"all 421 selected generator rows are reached through the actual entry");std::ofstream out("history-generator-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"shared generator: "<<checks<<" checks passed; "<<coverage.size()<<" of421 rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
