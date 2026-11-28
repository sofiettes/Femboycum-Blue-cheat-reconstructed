#include "fc/candidate_vector_rotation_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"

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
namespace rotation_native_fixture {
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
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;std::vector<Request> requests;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;
struct Algorithms final:fc::CandidateVectorRotationNativeEffects {
 Case& c;explicit Algorithms(Case& v):c(v){};void method(const Entry&,const View&,bool sine);
 void sin_420338d0(const Entry& e,const View& v)override{method(e,v,true);}void cos_42030390(const Entry& e,const View& v)override{method(e,v,false);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateVectorRotationNativeComponents&);
struct Case {
 static constexpr U input=0x20000,angles=0x30000,output=0x40000;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Backend backend;Algorithms algorithms;fc::CandidateVectorRotationNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,s,frame,throw_site{};bool trace;std::vector<U> calls;std::vector<double> arguments;std::array<U,6> returns{0,bits(1),0,bits(1),0,bits(1)};std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U stack=0x6000):cpu(m,{0x1000,0x10000,"authored vector rotation physical/current frame"},inputs,106),fp(fpin,106),flags(106),algorithms(*this),components{algorithms,backend,{}},q(stack),s(stack-4),frame(stack-0x74),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(0x412F7426,5);for(U a=q-0x300;a<q-4;++a)m.byte(a,0xA5);m.put(s+4,output);m.put(s+8,input);m.put(s+12,angles);for(U n=0;n<3;++n){m.put(input+n*4,bits(float(n+1)));m.put(angles+n*4,0);m.put(output+n*4,0xCCCCCCCC);}m.put(0x4206D040,0x3C8EFA35);m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::rotate_candidate_vector_41574fb0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 std::array<U,3> result(){run();normal();return {m.peek(output),m.peek(output+4),m.peek(output+8)};}
 void normal(){check(cpu.reg(R::Esp).read()==q,"rotation physical plainRET preserves three formals");check(cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Ebx).read()==0x11111111,"rotation restores three real saved words");check(cpu.reg(R::Eax).read()==output,"rotation returns current output pointer");}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
};
void Algorithms::method(const Entry& e,const View& view,bool sine){
 const auto call=e.native().call;const U index=U(c.calls.size());check(index<6,"six actual trigonometric source occurrences only");constexpr std::array<U,6> sites{0x41574FDE,0x41574FF2,0x41575016,0x41575035,0x41575066,0x41575085};check(call.instruction==sites[index]&&sine==(index%2==0),"actual sin/cos targets and source order");check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"trigonometric physical return cell");const auto b=e.stack_bytes(call.entry_esp+4,8);W raw=0;for(U n=0;n<8;++n)raw|=W(b[n])<<(n*8);c.arguments.push_back(std::bit_cast<double>(raw));c.calls.push_back(call.instruction);if(call.instruction==c.throw_site){c.store(e,Case::output,0x12345678);throw Failure("authored actual rotation math failure");}
 Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xABCD0000+U(call.phase.ordinal);FpPhase numeric;for(U n=0;n<20;++n)numeric.fields[n]=view.read_field(keys()[n],0,width(keys()[n]));return_float(numeric,c.returns[index]);if(c.on_return)c.on_return(e,p,numeric);p.stack=c.m.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
}
#define FC_VECTOR_ROTATION_NATIVE_TRACE(va,cpu,fp,flags) (::rotation_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define rotate_candidate_vector_41574fb0_with_abi_ordinary fixture_vector_rotation_native
#include "../src/candidate_vector_rotation_native.cpp"
#undef rotate_candidate_vector_41574fb0_with_abi_ordinary
#undef FC_VECTOR_ROTATION_NATIVE_TRACE
namespace rotation_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& c,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateVectorRotationNativeComponents& parts){fc::fixture_vector_rotation_native(c,cpu,fp,flags,parts);}
void numerical(bool trace){
 struct Axis{std::array<U,3> angles;std::array<U,6> trig;std::array<U,3> expected;};
 const Axis axes[]{
 {{0,0,0},{0,bits(1),0,bits(1),0,bits(1)},{bits(1),bits(2),bits(3)}},
 {{0,bits(90),0},{bits(1),0,0,bits(1),0,bits(1)},{bits(-2),bits(1),bits(3)}},
 {{bits(90),0,0},{0,bits(1),bits(1),0,0,bits(1)},{bits(3),bits(2),bits(-1)}},
 {{0,0,bits(90)},{0,bits(1),0,bits(1),bits(1),0},{bits(1),bits(-3),bits(2)}},
 {{bits(90),bits(90),bits(90)},{bits(1),0,bits(1),0,bits(1),0},{bits(3),bits(2),bits(-1)}}};
 for(const auto& a:axes){Case c(trace);for(U n=0;n<3;++n)c.m.put(Case::angles+n*4,a.angles[n]);c.returns=a.trig;check(c.result()==a.expected,"independent identity/quarter-turn axis rotation literals");check(c.calls.size()==6,"all six physical math boundaries used");for(U n=0;n<6;++n){const U angle=a.angles[n<2?1:n<4?0:2];const U radians=(angle&0x7FFFFFFF)==0?angle:0x3FC90FDB;check(c.arguments[n]==double(number(radians)),"actual degree multiply is binary32 before argument widening");}}
}
void current_and_failures(bool trace){
 {Case c(trace);c.m.put(c.s+4,Case::input);c.run();check(c.cpu.reg(R::Eax).read()==Case::input&&c.m.peek(Case::input)==bits(1)&&c.m.peek(Case::input+4)==bits(2)&&c.m.peek(Case::input+8)==bits(3),"input/output aliases remain safe through actual read/store order");}
 {Case c(trace);for(U n=0;n<3;++n)c.m.put(0x41000+n*4,0xCCCCCCCC);c.on_return=[&](const Entry&,Phase& p,FpPhase&){if(c.calls.size()==6)p.gp[U(R::Esi)]=0x41000;};c.run();check(c.cpu.reg(R::Eax).read()==0x41000&&c.m.peek(0x41000)==bits(1)&&c.m.peek(Case::output)==0xCCCCCCCC,"current returned ESI controls actual destination and full EAX");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(c.calls.size()!=1)return;const auto old=e.native().storage.read_bytes(c.frame,0x80);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,image);p.gp[U(R::Esp)]=c.frame;};c.run();check(c.cpu.reg(R::Esp).read()==0x7074&&c.m.peek(Case::output+8)==bits(3),"current returned ESP controls subsequent arguments/saves/plainRET");}
 for(U index=0;index<6;++index){Case c(trace);constexpr std::array<U,6> stores{0x41574FE3,0x41574FF7,0x4157501B,0x4157503A,0x4157506B,0x4157508A},offsets{0x1C,0x20,0x2C,0x30,0x24,0x28};c.m.failed_address=c.frame+offsets[index];c.m.prefix=2;rejected([&]{c.run();},"each actual FSTP checked store fails before shared commit");check(c.backend.requests.back().origin.evidence_instruction==stores[index]&&c.calls.size()==index+1,"only actual reached store and math prefix occur");}
 {Case c(trace);c.throw_site=0x41575035;rejected([&]{c.run();},"actual cos callback failure");check(c.calls.size()==4&&c.m.peek(Case::output)==0x12345678,"opaque failure preserves callee side effect and stops later calls");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"failed math call poisons unresolved GP state");}
 {Case c(trace);c.m.short_address=Case::input+4;rejected([&]{c.run();},"short actual vector input after math");check(c.calls.size()==6&&c.m.peek(Case::output)==0xCCCCCCCC,"short vector input preserves only complete math prefix");}
 {Case c(trace);for(U n=0;n<6;++n){auto& o=c.components.origins.result_stores[n];o.evidence_instruction=0xDEAD0000+n;o.memory_token=0xBAD00000+n;o.virtual_instruction=0x71B00000+n*0x20;o.code_selector=std::uint16_t(0x33+n);o.data_selector=std::uint16_t(0x2B+n);o.x87_opcode=std::uint16_t(0x15C+n);}c.run();constexpr std::array<U,6> sites{0x41574FE3,0x41574FF7,0x4157501B,0x4157503A,0x4157506B,0x4157508A},offsets{0x1C,0x20,0x2C,0x30,0x24,0x28};U count=0;for(const auto& r:c.backend.requests)if(r.opcode==Op::Fstp32){const U n=count++;check(r.origin.evidence_instruction==sites[n]&&r.origin.memory_token==c.frame+offsets[n],"six genuine source result sites replace only actual evidence/current token");check(r.origin.virtual_instruction==0x71B00000+n*0x20&&r.origin.code_selector==std::uint16_t(0x33+n)&&r.origin.data_selector==std::uint16_t(0x2B+n)&&r.origin.x87_opcode==std::uint16_t(0x15C+n),"six independent virtual PCs/selectors/opcodes survive");}check(count==6,"all six result origins checked");}
}
}
int main(){using namespace rotation_native_fixture;try{for(bool trace:{false,true}){numerical(trace);current_and_failures(trace);}check(coverage.size()==106,"all106 native rotation instructions exercised through real entry");std::ofstream out("vector-rotation-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"vector rotation native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
