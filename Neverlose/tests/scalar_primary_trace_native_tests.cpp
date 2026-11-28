#include "fc/scalar_primary_trace_native.hpp"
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
namespace primary_native_fixture {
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
using Common=query_fixture::Common;
float number(U value){return std::bit_cast<float>(value);}
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpEqPsFixture equality;NativeCmpNeqSsFixture inequality;NativeRsqrtssFixture reciprocal;NativeFld32Fixture fld;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::CmpNeqSs)return inequality.prepare_instruction(r,v);if(r.opcode==Op::Rsqrtss)return reciprocal.prepare_instruction(r,v);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::CmpEqPs)return equality.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};

struct Operands final:fc::WrapperInstructionOperands{U object=0x210000;bool missing{};std::vector<U> sites;U instruction_operand_word(U a)override{sites.push_back(a);check(a==0x413700B2,"actual primary interface operand");if(missing)throw Failure{};return object;}};
struct Case;
struct Effects final:fc::ScalarPrimaryTraceNativeEffects {Case& c;explicit Effects(Case& c):c(c){}void engine_virtual14_from_target(const Entry&,const View&,U,U)override;};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::ScalarPrimaryTraceNativeComponents&);
struct Case {
 static constexpr U start=0x90000,end=0x91000,filter=0x92000,output=0x93000,cookie=0x11223344,mask=0x0600400B;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Backend backend;Effects effects;fc::ScalarPrimaryTraceNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame,table=0x211000,target=0x211114,swept=1,calls{};bool trace,fail{};std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored primary trace stack"},input,103),fp(fpin,103),flags(103),effects(*this),components{common,effects,operands,backend},q(top),bp(top-8),frame(((top-20)&~15u)-0x70),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);parent=cpu.begin_call(0x4136E09E,5);
  for(U a=q-0x800;a<q-4;++a)m.byte(a,0xA5);m.put(q,start);m.put(q+4,end);m.put(q+8,mask);m.put(q+12,filter);m.put(q+16,output);
  for(U n=0;n<3;++n){m.put(start+n*4,bits(float(n+1)));m.put(end+n*4,bits(float(n+1)+(n==0?5.f:n==1?7.f:11.f)));}
  for(U n=0;n<0x54;++n)m.byte(output+n,0xCC);m.put(0x42262700,cookie);common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(operands.object,table);m.put(table+0x14,target);flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::trace_scalar_primary_4136ffa0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q,"primary plainRET leaves five cdecl words for caller");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"all saved physical GP words restored");check(cpu.reg(R::Eax).read()==0xAABBCCDD&&flags.read(0x8D5)==0x44,"raw engine EAX retained and actual cookie CMP flags survive return");}
};
void Effects::engine_virtual14_from_target(const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;++c.calls;check(call.instruction==0x413700E6&&call.return_eip==0x413700E9&&word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"primary actual three-byte virtual CALL owns physical return word");check(table==c.table&&target==c.target&&e.reg(R::Ecx).read()==c.operands.object,"current interface/table/target captured before CALL write");
 const U ray=word(e.stack_bytes(call.entry_esp+4,4));check(ray==c.frame+0x10,"actual aligned local Ray pointer");check(word(e.stack_bytes(call.entry_esp+8,4))==Case::mask&&word(e.stack_bytes(call.entry_esp+12,4))==Case::filter&&word(e.stack_bytes(call.entry_esp+16,4))==Case::output,"actual Ray/mask/filter/output argument order");
 for(U n:{0x20u,0x24u,0x28u,0x30u,0x34u,0x38u,0x40u})check(word(e.native().storage.read_bytes(ray+n,4))==0,"source initializes only actual zero ray fields");check(e.native().storage.read_bytes(ray+0x44,1)[0]==1&&e.native().storage.read_bytes(ray+0x45,1)[0]==c.swept,"source stores literal ray flag and UCOMISS/SETNE swept byte");for(U n:{0xCu,0xDu,0xEu,0xFu,0x1Cu,0x2Cu,0x3Cu,0x46u,0x4Fu})check(e.native().storage.read_bytes(ray+n,1)[0]==0xA5,"unwritten Ray padding retains supplied backing");
 const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::output,b);if(c.fail)throw Failure("authored primary engine failure");
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+20;phase.gp[U(R::Eax)]=0xAABBCCDD;phase.fs=0xABCD1234;FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));if(c.on_return)c.on_return(e,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace primary_native_fixture
#define FC_SCALAR_PRIMARY_NATIVE_TRACE(va,cpu,fp,flags) (::primary_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define trace_scalar_primary_4136ffa0_with_abi_ordinary fixture_primary_native
#include "../src/scalar_primary_trace_native.cpp"
#undef trace_scalar_primary_4136ffa0_with_abi_ordinary
#undef FC_SCALAR_PRIMARY_NATIVE_TRACE
namespace primary_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& flags,fc::ScalarPrimaryTraceNativeComponents& components){fc::fixture_primary_native(p,c,f,flags,components);}
void cases(bool trace){
 {Case c(trace);c.run();c.normal();check(c.m.peek(c.frame+0x20)==bits(5)&&c.m.peek(c.frame+0x24)==bits(7)&&c.m.peek(c.frame+0x28)==bits(11),"literal independent XYZ delta and native packed lane order");check(c.m.peek(Case::output)==0x76543210&&c.m.cells[Case::output+4]==0xCC,"only actual engine output prefix is published");check(c.cpu.exception_chain_head()==0xABCD1234,"primary has no invented FS0 save or restoration");}
 for(U raw:{0u,0x7FC12345u,0x7F812345u}){Case c(trace);for(U n=0;n<3;++n){c.m.put(Case::start+n*4,0);c.m.put(Case::end+n*4,n==0?raw:0);}c.swept=0;c.run();c.normal();}
 for(U residue=0;residue<16;residue+=4){Case c(trace,0x6000+residue);c.run();c.normal();}
 {Case c(trace);c.table=c.frame-0x28;c.target=0xABCDEF12;c.m.put(c.operands.object,c.table);c.m.put(c.table+0x14,c.target);c.on_return=[&](const Entry& e,Phase&,FpPhase&){check(word(e.stack_bytes(c.table+0x14,4))==0x413700E9,"actual target slot aliases and is overwritten by CALL word only after capture");};c.run();c.normal();}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& phase,FpPhase&){const U returned=0x7000;const auto cookie_bytes=bytes(Case::cookie^c.bp);e.native().storage.write_bytes(returned+0x68,cookie_bytes);phase.gp[U(R::Esp)]=returned;};c.run();c.normal();check(c.m.reads[0x7068]==1,"cookie load follows actual returned ESP");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){const U next=Case::cookie^1;auto b=bytes(next);e.native().storage.write_bytes(0x42262700,b);b=bytes(next^c.bp);e.native().storage.write_bytes(c.frame+0x68,b);};c.run();c.normal();check(c.cpu.reg(R::Ecx).read()==(Case::cookie^1),"cookie reads current saved local and current global after real engine call");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){const auto b=bytes(Case::cookie^1);e.native().storage.write_bytes(0x42262700,b);};rejected([&]{c.run();},"changed current cookie fails real child source");check(c.cpu.reg(R::Esp).read()==c.frame-4&&c.m.peek(c.frame-4)==0x413700F4,"failed cookie retains its own physical CALL prefix");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing wrapper operand is explicit");check(c.calls==0&&c.m.cells[c.frame+0x54]==1,"missing binding retains earlier Ray initialization");}
 {Case c(trace);c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"actual PEB ordinary guard refuses opaque alternative");check(c.operands.sites.empty()&&c.m.peek(c.frame+0xC)==0x20,"guard stores decoded20 before failure without pointer fallback");}
 {Case c(trace);c.fail=true;rejected([&]{c.run();},"real engine boundary failure propagates");check(c.m.peek(Case::output)==0x76543210,"engine failure retains its real output prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"engine failure poisons CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"engine failure poisons FP");}
 {Case c(trace);c.m.short_address=Case::start;rejected([&]{c.run();},"short current vector operand rejects lazily");check(c.calls==0&&c.m.peek(c.frame+0x68)==(Case::cookie^c.bp),"short vector keeps completed source cookie prefix");}
 {Case c(trace);auto bad=c.parent;++bad.phase.ordinal;rejected([&]{fc::trace_scalar_primary_4136ffa0_with_abi_ordinary(bad,c.cpu,c.fp,c.flags,c.components);},"forged entry rejected before prologue");check(c.m.writes.empty(),"invalid entry has no source effects");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed entry cannot be reused");}
}
}
int main(){using namespace primary_native_fixture;try{for(bool trace:{false,true})cases(trace);check(coverage.size()==103,"all103 selected primary instructions reached");std::ofstream out("scalar-primary-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"primary trace native: "<<checks<<" checks passed; "<<coverage.size()<<" of103 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"primary trace after "<<checks<<": "<<e.what()<<'\n';return 1;}}
