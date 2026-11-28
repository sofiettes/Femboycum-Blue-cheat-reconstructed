#include "fc/point_scalar_target_gate_shared_native.hpp"
#include "native_rsqrtps_fixture.hpp"
#include "native_cmple_fixture.hpp"
#include "fc/point_scalar_armor_native.hpp"
#include "native_cmpneqss_fixture.hpp"
#include "native_rsqrtss_fixture.hpp"
#include "native_fld32_fixture.hpp"
#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_direction_angles_native.hpp"
#include "native_cmpeqps_fixture.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "native_scalar_min_max_fixture.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace target_gate_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored native collector input failure"):std::runtime_error(why) {}};
template<class Fn>void rejected(Fn fn,const char* reason){bool caught=false;try{fn();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,reason);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8u);return value;}
U bits(float f){return std::bit_cast<U>(f);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;
    std::map<U,U> reads,writes;std::optional<U> missing,short_address,failed_address;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        ++reads[a];if(before_read)before_read(a,n);if(missing==a)throw Failure{};scratch.clear();
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound target-gate byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
        return {scratch.data(),short_address==a?n-1:n};
    }
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];for(U n=0;n<b.size();++n){if(failed_address==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[a+n]=b[n];}
    void put64(U a,W value){for(U n=0;n<8;++n)cells[a+n]=std::uint8_t(value>>(n*8u));}
    void byte(U a,U value){cells[a]=std::uint8_t(value);}
    U peek(U a){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n){if(!cells.contains(a+n))throw Failure{};b[n]=cells.at(a+n);}return word(b);}
};
struct Phase{std::array<std::optional<U>,8> gp;std::map<U,std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;
    std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure("missing scalar returned GP "+std::to_string(U(r))+" at phase "+std::to_string(p.ordinal));return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(missing_stack==a||!phases.contains(p.ordinal))throw Failure{};const auto& m=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!m.contains(a+i))throw Failure{};scratch.push_back(m.at(a+i));}return scratch;}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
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
float number(U value){return std::bit_cast<float>(value);}
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpEqPsFixture equality;NativeCmpNeqSsFixture inequality;NativeRsqrtssFixture reciprocal;NativeRsqrtpsFixture reciprocal_packed;NativeCmpLeFixture le;NativeFld32Fixture fld;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(r.opcode==Op::Rsqrtps)return reciprocal_packed.prepare_instruction(r,v);if(r.opcode==Op::CmpLePs||r.opcode==Op::CmpLeSs)return le.prepare_instruction(r,v);if(observer)observer(r);if(r.opcode==Op::CmpNeqSs)return inequality.prepare_instruction(r,v);if(r.opcode==Op::Rsqrtss)return reciprocal.prepare_instruction(r,v);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::CmpEqPs)return equality.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;
struct Effects final:fc::PointScalarTargetGateSharedNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}
 void pow_42032780(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::PointScalarTargetGateSharedNativeComponents&);
struct Case {
 static constexpr U context=0x80000,origin=0x81000,end=0x82000,object=0xA0000,entry_fs=0x12349876;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Backend backend;Effects effects;fc::PointScalarTargetGateSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,frame,context_after=context,esp_after,eax_after=0xAABBCC01,esi_after=0x22222222,pow_count{},factor=0x3E800000;W exponent_bits{};bool trace,throw_pow{},expect_pow=true;
 std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored target-gate physical stack"},input,112),fp(fpin,112),flags(112),effects(*this),components{effects,backend,{}},q(top),frame(top-0x1C),esp_after(top+32),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,context);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(0x4136E154,5);
  for(U a=q-0x200;a<q-4;++a)m.byte(a,0xA5);
  const std::array<U,8> args{origin,end,bits(3),bits(4),bits(1),0,0,0x12340001};for(U n=0;n<8;++n)m.put(q+n*4,args[n]);
  for(U n=0;n<0x100;++n)m.byte(context+n,0);m.byte(context+0x1B,1);m.put(context+4,0x90000);m.put(context+8,object);m.put(context+0x90,0x90000);m.put(context+0x20,bits(100));m.put(context+0x28,bits(4));m.put(context+0x70,bits(0.5f));
  for(U n=0;n<3;++n){m.put(origin+n*4,n?0:bits(5));m.put(end+n*4,n?0:bits(2));}
  m.put(object+0x110,bits(0.5f));m.put(0x4205A554,bits(1));m.put(0x4206DB50,0x3B03126F);
  for(U n=0;n<4;++n){m.put(0x4206CE60+n*4,0xBF000000);m.put(0x4206CE70+n*4,0xC0400000);m.put(0x4206CE80+n*4,0x00800000);m.put(0x4205A540+n*4,0x7FFFFFFF);}
  auto& o=components.origins.result_store;o.virtual_instruction=0x75100010;o.code_selector=std::uint16_t{0x43};o.data_selector=std::uint16_t{0x3B};o.x87_opcode=std::uint16_t{0x15D};
  backend.observer=[&](const Request& r){if(r.opcode!=Op::Fstp32)return;check(r.origin.evidence_instruction==0x413725F6&&r.origin.memory_token==cpu.reg(R::Esp).read()+0x10,"genuine result origin retains actual current ESP destination");check(r.origin.virtual_instruction==0x75100010u&&r.origin.code_selector==std::uint16_t{0x43}&&r.origin.data_selector==std::uint16_t{0x3B}&&r.origin.x87_opcode==std::uint16_t{0x15D},"supplied FSTP virtualPC/selectors/opcode remain intact");};
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::apply_point_scalar_target_gate_413724b0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(U eax){check(cpu.reg(R::Esp).read()==esp_after&&cpu.reg(R::Esi).read()==esi_after,"gate owns actual ADDESP14/POPESI/RET32");check(cpu.reg(R::Eax).read()==eax,"gate retains raw EAX upper bytes with actual partial AL");check(cpu.exception_chain_head()==(pow_count?0xABCD1234:entry_fs),"gate preserves its actual current FS0 without a fabricated save");}
 void fallback(U fraction=0x3F000000){m.byte(context+0x1B,0);m.put(context+0x28,0);m.put(context+0x70,fraction);expect_pow=false;}
};
void Effects::pow_42032780(const Entry& e,const View& before){
 ++c.pow_count;const auto call=e.native().call;check(call.instruction==0x413725F1&&call.return_eip==0x413725F6&&call.entry_esp==c.frame-4,"pow enters its actual five-byte CALL and 0x14 scratch frame");check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"pow has physical return word");
 const W base=W(c.arg(e,0))|(W(c.arg(e,1))<<32),exponent=W(c.arg(e,2))|(W(c.arg(e,3))<<32);c.exponent_bits=exponent;check(base==0x3FE0000000000000ull,"source independently widens actual base0.5 into first double");const double actual=std::bit_cast<double>(exponent);check(actual==static_cast<double>(static_cast<float>(actual))||std::isnan(actual),"second physical double is separately widened from a binary32 source");
 if(c.throw_pow){c.store(e,Case::context+0x20,bits(80));throw Failure("authored exact pow failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.gp[U(R::Eax)]=0xAABBCCDD;phase.fs=0xABCD1234;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));return_float(numeric,c.factor);
 if(c.on_return)c.on_return(e,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace target_gate_shared_fixture
#define FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::target_gate_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define apply_point_scalar_target_gate_413724b0_with_abi_ordinary fixture_gate_shared_native
#include "../src/point_scalar_target_gate_shared_native.cpp"
#undef apply_point_scalar_target_gate_413724b0_with_abi_ordinary
#undef FC_SCALAR_TARGET_GATE_SHARED_NATIVE_TRACE
namespace target_gate_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& a,fc::CandidateNativeAbiState& b,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& d,fc::PointScalarTargetGateSharedNativeComponents& c){fc::fixture_gate_shared_native(a,b,f,d,c);}
void paths(bool trace){
 {Case c(trace);c.run();c.normal(c.eax_after);check(c.pow_count==1&&c.m.peek(Case::context+0x20)==bits(25),"source ratio/pow/FSTP/current scalar multiplication publishes25");const double exponent=std::bit_cast<double>(c.exponent_bits);check(exponent>0.009999&&exponent<0.010001,"ratio1/2 timesretained4 plusaccumulated3 reaches actual pow exponent0.01");}
 for(U fraction:{0x3F800000u,0x3F000000u,0x7FC12345u}){Case c(trace);c.fallback(fraction);c.m.put(c.q,0);c.m.put(c.q+4,0);c.run();const bool rejected=fraction!=0x3F000000;c.normal(rejected?1u:0u);check(c.pow_count==0&&c.m.peek(Case::context+0x20)==(rejected?bits(-1):bits(100)),"zero-threshold fallback handles equal/unordered fraction and leaves unused null formals lazy");}
 {Case c(trace);c.m.put(c.q+28,0x7FC00000);c.m.put(Case::context+0x28,0);c.m.put(Case::context+0x70,bits(1));c.run();c.normal(Case::origin|1);check(c.pow_count==0&&c.m.peek(Case::context+0x20)==bits(-1),"only low option byte selects fallback, preserving raw origin EAX");}
 for(U distance:{bits(3),bits(4),bits(5)}){Case c(trace);c.m.byte(Case::context+0x1B,0);c.m.put(Case::origin,distance);c.run();c.normal(distance>=bits(4)?Case::origin|1:0);check(c.pow_count==0&&c.m.peek(Case::context+0x20)==bits(100),"fallback exact distance below/equal/above threshold has native AL result");}
 for(U distance:{bits(3),bits(5)}){Case c(trace);c.m.put(Case::context+0x90,0);c.m.put(Case::origin,distance);c.run();c.normal(distance==bits(5)?c.eax_after:0);check(c.pow_count==U(distance==bits(5)),"different actual hit checks source distance before entering ratio/pow");}
 {Case c(trace);c.m.put(c.q+16,bits(3));c.run();c.normal(Case::end|1);check(c.pow_count==0&&c.m.peek(Case::context+0x20)==bits(-1),"ratio greater than1 stores literal failure before pow");}
 for(U raw:{0x7FC12345u,0x7F812345u}){Case c(trace);c.m.put(c.q+16,raw);c.run();c.normal(c.eax_after);check(c.pow_count==1,"unordered ratio follows native JA false into exact pow");}
}
void current_and_failures(bool trace){
 {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){c.store(e,Case::context+0x20,bits(80));};c.run();c.normal(c.eax_after);check(c.m.peek(Case::context+0x20)==bits(20),"postpow source reads current context scalar80");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){const auto old=e.native().storage.read_bytes(Case::context,0x100);const std::vector<std::uint8_t> copy(old.begin(),old.end());e.native().storage.write_bytes(0x84000,copy);c.store(e,0x84020,bits(80));p.gp[U(R::Esi)]=0x84000;};c.run();c.normal(c.eax_after);check(c.m.peek(0x84020)==bits(20)&&c.m.peek(Case::context+0x20)==bits(100),"actual returned ESI redirects current scalar read/store");}
 {Case c(trace);c.esp_after=0x703C;c.esi_after=0x55667788;c.on_return=[&](const Entry& e,Phase& p,FpPhase&){c.store(e,0x7014,c.esi_after);c.store(e,0x7018,c.parent.return_eip);p.gp[U(R::Esp)]=0x7000;};c.run();c.normal(c.eax_after);check(c.m.peek(0x7010)==c.factor,"actual returned ESP redirects FSTP/pop/RET32 physical cells");}
 for(U rc:{0u,2u}){Case c(trace);c.on_return=[&](const Entry&,Phase&,FpPhase& p){put(p,{Field::X87ControlWord,0},0x37F|(rc<<10));const U top=(get(p,{Field::X87StatusWord,0})>>11)&7;auto& raw=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];const W exact=0x8000008000000000ull;for(U n=0;n<8;++n)raw.bytes[n]=std::uint8_t(exact>>(n*8));raw.bytes[8]=0xFF;raw.bytes[9]=0x3F;};c.run();c.normal(c.eax_after);check(c.m.peek(Case::context+0x20)==(rc?0x42C80002u:bits(100)),"genuine FSTP consumes current x87 rounding before source multiplication");}
 {Case c(trace);c.throw_pow=true;rejected([&]{c.run();},"exact pow failure propagates");check(c.m.peek(Case::context+0x20)==bits(80),"pow failure retains actual mutation prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint poisons CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed joint poisons FP at same phase");}
 for(R missing:{R::Esp,R::Esi}){Case c(trace);c.on_return=[&](const Entry&,Phase& p,FpPhase&){p.gp[U(missing)].reset();};rejected([&]{c.run();},"unavailable current returned register fails lazily");check(c.m.peek(Case::context+0x20)==bits(100)&&c.pow_count==1,"no context publication after unavailable register");if(missing==R::Esi)check(c.m.peek(c.frame+0x10)==c.factor,"FSTP completes before missing current ESI scalar read");}
 {Case c(trace);c.m.failed_address=c.frame+0x10;c.m.prefix=2;rejected([&]{c.run();},"partial FSTP store propagates before x87 commit");check(c.m.cells.at(c.frame+0x10)==0&&c.m.cells.at(c.frame+0x11)==0&&c.m.cells.at(c.frame+0x12)==0xA5&&c.m.peek(Case::context+0x20)==bits(100),"FSTP retains exact partial memory prefix without context write");}
 {Case c(trace);c.fallback();for(U n=0;n<11;++n)c.fpin.initial.fields[n].size=0;c.run();c.normal(0);check(c.pow_count==0,"fallback never acquires x87 fields");}
 {Case c(trace);c.m.short_address=Case::end+8;rejected([&]{c.run();},"short reached end operand rejects before pow");check(c.pow_count==0,"short source operand has no manufactured factor");}
 {Case c(trace);c.run();check(c.flags.read(0x8D5)==0,"final ADDESP14 defines actual arithmetic flags before flag-neutral POP/RET");check(std::any_of(c.backend.requests.begin(),c.backend.requests.end(),[&](const Request& r){return r.opcode==Op::Fstp32&&r.origin.virtual_instruction==0x75100010u&&r.origin.memory_token==c.frame+0x10;}),"actual FSTP request retains genuine PC and current result token");}
 {Case c(trace,0x6008);c.run();c.normal(c.eax_after);check(c.flags.read(0x8D5)==0x14,"caller residue carries AF/PF from the actual final ADDESP14");}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal(c.eax_after);check(c.pow_count==1,"unaligned gate scratch and physical RET32 support every caller residue");}
 {Case c(trace);c.on_return=[&](const Entry&,Phase& p,FpPhase&){p.gp[U(R::Esi)]=c.frame-0x10;};c.run();c.normal(c.eax_after);check(c.m.peek(c.frame+0x10)==bits(0.0625f)&&c.m.peek(Case::context+0x20)==bits(100),"FSTP physical store precedes aliased current-context scalar read and write");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){c.store(e,c.frame+0x14,0x55667788);};c.esi_after=0x55667788;c.run();c.normal(c.eax_after);check(c.pow_count==1,"live saved ESI cell controls physical POP without restoration snapshot");}
 {Case c(trace);c.on_return=[](const Entry&,Phase& p,FpPhase&){for(R r:{R::Ebx,R::Ecx,R::Edx,R::Edi,R::Ebp})p.gp[U(r)].reset();};c.run();c.normal(c.eax_after);check(c.pow_count==1,"unused current returned GP fields remain lazy throughout epilogue");}
 {Case c(trace);c.components.origins={};c.backend.observer={};c.run();c.normal(c.eax_after);rejected([&]{(void)c.fp.read_field({Field::X87InstructionPointer,0},0,4);},"missing genuine origin remains unbound rather than inventing an address from evidence");check(c.m.peek(Case::context+0x20)==bits(25),"unbound environment does not invent a different numeric/store result");}
 for(U threshold:{0x7FC12345u,0x7F812345u,0x80000000u}){Case c(trace);c.fallback(bits(1));c.m.put(Case::context+0x28,threshold);c.m.put(c.q,0);c.run();c.normal(1);check(c.pow_count==0,"zero/unordered threshold skips an unavailable distance operand lazily");}
 {Case c(trace);c.m.put(c.q+28,0x7F800001);c.run();c.normal(c.eax_after);const auto mx=c.fp.read_field({Field::Mxcsr,0},0,4);check((word({mx.bytes.data(),4})&1)!=0,"raw upper option lanes participate in signaling packed comparison and retain invalid sticky state");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::apply_point_scalar_target_gate_413724b0_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged entry rejected before source prologue");check(c.m.writes.empty(),"forged entry has no physical stores");}
}
}
int main(){using namespace target_gate_shared_fixture;try{for(bool trace:{false,true}){paths(trace);current_and_failures(trace);}check(coverage.size()==112,"all112 target-gate source rows reached");std::ofstream out("target-gate-shared-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"target gate shared native: "<<checks<<" checks passed; "<<coverage.size()<<" of112 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"target gate shared after "<<checks<<": "<<e.what()<<'\n';return 1;}}
