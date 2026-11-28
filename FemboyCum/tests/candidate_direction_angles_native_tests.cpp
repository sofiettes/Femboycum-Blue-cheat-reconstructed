#include "fc/candidate_direction_angles_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"

#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_cmpeqps_fixture.hpp"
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
namespace direction_native_fixture {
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
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound native collector byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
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
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(!phases.contains(p.ordinal))throw Failure{};const auto& m=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!m.contains(a+i))throw Failure{};scratch.push_back(m.at(a+i));}return scratch;}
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
float number(U raw){return std::bit_cast<float>(raw);}
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativeCmpEqPsFixture equal;fc::fixtures::UcomissMemoryFixtureFp compare;
 std::vector<Request> requests;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(r.opcode==Op::CmpEqPs)return equal.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Sqrtss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;
struct Effects final:fc::CandidateDirectionAnglesNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){}
 void atan2_4202f7d0(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateDirectionAnglesNativeComponents&);
struct Case {
 static constexpr U direction=0x20000,angles=0x30000;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Backend backend;Effects effects;fc::CandidateDirectionAnglesNativeComponents components;
 fc::CandidateNativeCallBoundary parent;bool trace;U q,s,frame,throw_site{},last_phase{};std::vector<U> calls;std::vector<std::array<double,2>> arguments;std::map<U,U> results;std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U stack=0x6000):cpu(m,{0x1000,0x10000,"authored direction actual/current frame"},inputs,67),fp(fpin,67),flags(67),effects(*this),components{effects,backend,{}},trace(t),q(stack),s(stack-4),frame(stack-0x44){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(0x413490F8,5);for(U a=q-0x200;a<q-4;++a)m.byte(a,0xA5);m.put(s+4,direction);m.put(s+8,angles);
  for(U n=0;n<3;++n){m.put(direction+n*4,n?0:bits(1));m.put(angles+n*4,0xCCCCCCCC);}m.put(0x4206CEE0,0x42652EE0);m.put(0x4206CDD8,bits(360));m.put(0x4205A5C4,0);m.put(0x4209FD28,bits(90));m.put(0x4209FD2C,bits(270));for(U n=0;n<4;++n)m.put(0x4205A560+n*4,0x80000000);m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::candidate_direction_angles_41575170_with_abi_ordinary(parent,cpu,fp,flags,components);}
 std::array<U,3> result(){run();normal();return {m.peek(angles),m.peek(angles+4),m.peek(angles+8)};}
 void normal(){check(cpu.reg(R::Esp).read()==q,"direction physical plainRET retains both formals");check(cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"direction two actual saved-register POPs");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111,"unchanged authored callee preserved GP inputs");}
 double arg(const Entry& e,U offset){const auto b=e.stack_bytes(e.native().call.entry_esp+offset,8);W raw=0;for(U n=0;n<8;++n)raw|=W(b[n])<<(n*8);return std::bit_cast<double>(raw);}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
};
void Effects::atan2_4202f7d0(const Entry& e,const View& view){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"atan2 physical CALL return cell");const double y=c.arg(e,4),x=c.arg(e,12);c.arguments.push_back({y,x});if(call.instruction==c.throw_site){c.store(e,Case::angles,0x12345678);throw Failure("authored atan2 failure");}
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xABCD0000+U(call.phase.ordinal);FpPhase numerical;for(U n=0;n<20;++n)numerical.fields[n]=view.read_field(keys()[n],0,width(keys()[n]));return_float(numerical,c.results.contains(call.instruction)?c.results.at(call.instruction):bits(float(std::atan2(y,x))));if(c.on_return)c.on_return(e,p,numerical);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
}
#define FC_DIRECTION_ANGLES_NATIVE_TRACE(va,cpu,fp,flags) (::direction_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_direction_angles_41575170_with_abi_ordinary direction_angles_native_trace
#include "../src/candidate_direction_angles_native.cpp"
#undef candidate_direction_angles_41575170_with_abi_ordinary
#undef FC_DIRECTION_ANGLES_NATIVE_TRACE
namespace direction_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateDirectionAnglesNativeComponents& c){fc::direction_angles_native_trace(call,cpu,fp,flags,c);}
void numerical(bool trace){
 for(U x:{0u,0x80000000u})for(U y:{0u,0x80000000u})for(U z:{0u,0x80000000u,0x3F800000u,0xBF800000u,0x7FC12345u}){Case c(trace);c.m.put(Case::direction,x);c.m.put(Case::direction+4,y);c.m.put(Case::direction+8,z);check(c.result()==std::array<U,3>{bits(z==0x3F800000u||z==0x7FC12345u?270.f:90.f),0,0},"literal vertical/signedzero/unordered-z path");check(c.calls.empty(),"zero XY route omits both unused CRT algorithms");}
 struct Row{U x,y,z,pitch,yaw;};constexpr Row rows[]{{0x3F800000,0,0,0x80000000,0},{0,0x3F800000,0,0x80000000,0x42B40000},{0xBF800000,0,0,0x80000000,0x43340000},{0,0xBF800000,0,0x80000000,0x43870000},{0x3F800000,0,0x3F800000,0x439D8000,0},{0x3F800000,0,0xBF800000,0x42340000,0}};
 for(const auto& r:rows){Case c(trace);c.m.put(Case::direction,r.x);c.m.put(Case::direction+4,r.y);c.m.put(Case::direction+8,r.z);check(c.result()==std::array<U,3>{r.pitch,r.yaw,0},"literal Cartesian/quadrant direction result bits");check(c.calls==std::vector<U>{0x415751D6,0x41575249},"exact two atan2 source CALLs in order");}
}
void verticals_and_aliases(bool trace){
 for(U z:{0u,0x80000000u,0x3F800000u,0xBF800000u,0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u}){Case c(trace);c.m.put(Case::direction,0x80000000);c.m.put(Case::direction+4,0);c.m.put(Case::direction+8,z);const bool up=(z&0x7FFFFFFFu)>0x7F800000u||((z&0x80000000u)==0&&(z&0x7FFFFFFFu)!=0);check(c.result()==std::array<U,3>{bits(up?270.f:90.f),0,0},"zero XY uses exact UCOMISS/SETB table including unordered/signed zero");check(c.calls.empty(),"vertical path never acquires an atan2 dependency");}
 {Case c(trace);c.m.put(c.s+8,Case::direction);c.run();c.normal();check(c.m.peek(Case::direction)==0x80000000&&c.m.peek(Case::direction+4)==0&&c.m.peek(Case::direction+8)==0,"source/output alias preserves actual read-before-store ordering");}
 {Case c(trace);for(U n=0;n<3;++n){c.m.put(0x21000+n*4,n==2?bits(20):0);c.m.put(0x31000+n*4,0xCCCCCCCC);}c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction==0x415751D6){p.gp[U(R::Edi)]=0x21000;p.gp[U(R::Esi)]=0x31000;}};c.run();c.normal();check(c.arguments[1]==std::array<double,2>{-20,1},"second atan2 uses current returned EDI for Z and saved original XY");check(c.m.peek(Case::angles)==0xCCCCCCCC&&c.m.peek(0x31008)==0,"three final outputs use current returned ESI object token");check(c.cpu.exception_chain_head()==0xABCD0000+c.last_phase,"helper preserves actual final returned FS0 without implicit restoration");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction==0x415751D6){for(U n=0;n<0x4C;++n)c.m.cells[c.frame+0x80+n]=c.m.cells.at(c.frame+n);p.gp[U(R::Esp)]=c.frame+0x80;}};c.run();check(c.cpu.reg(R::Esp).read()==c.q+0x80,"actual returned ESP selects subsequent locals/saves and physical RET");check(c.m.peek(Case::angles)==0x80000000&&c.m.peek(Case::angles+4)==0,"redirected physical argument/local frame retains correct direction result");}
 for(U top:{0x6004u,0x6008u,0x600Cu}){Case c(trace,top);check(c.result()==std::array<U,3>{0x80000000,0,0},"MOVUPS frame permits actual unaligned incoming stack");}
}
void origins_and_failures(bool trace){
 {Case c(trace);for(U n=0;n<2;++n){auto& o=c.components.origins.result_stores[n];o.evidence_instruction=0xDEAD0000+n;o.virtual_instruction=0x71900000+n*0x20;o.memory_token=0xBAD00000+n;o.code_selector=std::uint16_t(0x33+n*8);o.data_selector=std::uint16_t(0x2B+n*8);o.x87_opcode=std::uint16_t(0x15D+n);}check(c.result()==std::array<U,3>{0x80000000,0,0},"independent genuine transform FSTP origins preserve result");U count=0;for(const auto& r:c.backend.requests)if(r.opcode==Op::Fstp32){const U n=count++;check(r.origin.evidence_instruction==(n?0x41575256u:0x415751DBu)&&r.origin.memory_token==c.frame+(n?0x10u:0x14u),"source replaces evidence/token with actual current frame output cell");check(r.origin.virtual_instruction==0x71900000+n*0x20&&r.origin.code_selector==std::uint16_t(0x33+n*8)&&r.origin.data_selector==std::uint16_t(0x2B+n*8)&&r.origin.x87_opcode==std::uint16_t(0x15D+n),"distinct transform origins preserve actual PC/selectors/opcode");}check(count==2,"both actual transform result stores observed");check(c.flags.read(0x8D5)==0x10,"final flags belong to actual ADDESP38");}
 {Case c(trace);c.m.short_address=Case::direction;rejected([&]{c.run();},"short actual direction MOVSD input");check(c.calls.empty()&&c.backend.requests.empty(),"short input fails before packed comparison and opaque call");}
 {Case c(trace);c.throw_site=0x415751D6;rejected([&]{c.run();},"actual atan2 exception");check(c.m.peek(Case::angles)==0x12345678,"actual callee exception preserves side effect");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"failed joint phase invalidates stale GP");}
 {Case c(trace);c.m.failed_address=Case::angles;c.m.prefix=2;rejected([&]{c.run();},"partial physical destination store");check(c.m.peek(Case::angles)==0xCCCC0000&&c.m.peek(Case::angles+4)==0xCCCCCCCC,"output fault exposes only two written bytes before remaining stores");}
 {Case c(trace);c.m.failed_address=c.frame+0x14;c.m.prefix=2;rejected([&]{c.run();},"first FSTP checked write fault before FP commit");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);const U status=U(sw.bytes[0])|(U(sw.bytes[1])<<8);const auto tw=c.fp.read_field({Field::X87TagWord,0},0,2);const U tags=U(tw.bytes[0])|(U(tw.bytes[1])<<8);check(((tags>>(((status>>11)&7)*2))&3)!=3,"failed FSTP retains unpopped actual returned ST0");}
}
}
int main(){using namespace direction_native_fixture;try{for(bool trace:{false,true}){numerical(trace);verticals_and_aliases(trace);origins_and_failures(trace);}check(coverage.size()==67,"all67 selected native direction rows reached");std::ofstream out("direction-angles-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"direction angles native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
