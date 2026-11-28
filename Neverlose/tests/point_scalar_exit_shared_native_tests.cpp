#include "fc/point_scalar_exit_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "native_scalar_min_max_fixture.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include "fc/scalar_primary_trace_native.hpp"
#include <array>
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
namespace exit_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
std::size_t checks{};std::set<U> coverage;U last_pc{};
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> observer;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored loss input failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped loss address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short loss region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void byte(U a,U value){raw(a,1)[0]=std::uint8_t(value);}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual loss GP");return *phases.at(p.ordinal).gp[U(r)];}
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
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Common final:fc::CandidateEntryCollectionEffects {
 U count{};std::function<void(U)> before;
 fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++count;if(before)before(count);return 0x20000;}
 U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Operands final:fc::WrapperInstructionOperands {
 std::vector<U> sites;std::optional<U> missing;
 U instruction_operand_word(U a)override{sites.push_back(a);if(missing==a)throw Failure("missing reached exit operand");switch(a){case 0x4137176A:return 0x60000;case 0x413719A3:return 0x62000;case 0x413700B2:return 0x64000;case 0x41371B08:return 0xA00001;case 0x41371B4B:return 0xA00002;case 0x41371BD0:return 0xA00003;default:throw Failure("unexpected exit wrapper operand");}}
};
enum class Primitive{Contents,Engine,Entity,Class,Client};
struct Case;
struct Effects final:fc::PointScalarExitSharedNativeEffects,fc::ScalarPrimaryTraceNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&,U=0,U=0);
 void contents_virtual00_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Contents,e,v,t,p);}
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Entity,e,v,t,p);}
 void class_virtual08_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Class,e,v,t,p);}
 void client_check_from_target(const Entry& e,const View& v,U p)override{method(Primitive::Client,e,v,0,p);}
 void engine_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Engine,e,v,t,p);}
};
struct Trace {U fraction=0x3F000000,solid{},all{},flags{},entity{};std::array<U,3> normal{};};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::PointScalarExitSharedNativeComponents&);
struct Case {
 static constexpr U context=0x100000,start=0x110000,direction=0x120000,output=0x130000,entity_a=0x140000,entity_b=0x150000,actor=0x180000,filter=0x190000,cookie=0xC37A519D,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Effects effects;Backend numeric;
 fc::ScalarPrimaryTraceNativeComponents primary;fc::PointScalarExitSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,frame,last_phase{},throw_site{},contents_table=0x61000,contents_target=0xA000,zero_entity{},contents_count{},engine_count{},class_count{},client_count{},mask=0x0600400B;
 bool trace;std::vector<U> contents;std::vector<Trace> traces;std::vector<std::array<U,3>> points;std::vector<U> calls,receivers;std::map<U,U> accepted;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 explicit Case(bool t=false,U top=0x6000):cpu(m,{0x1000,0x10000,"authored exit physical frames"},inputs,532),fp(fpin,532),flags(532),effects(*this),primary{common,effects,operands,numeric},components{common,effects,operands,numeric,primary},q(top),frame(top-0x78),trace(t){
  m.map(0x1000,0xF000,0xA5);for(U a:{context,start,direction,output,entity_a,entity_b,actor,filter})m.map(a,0x1000);m.map(0x160000,0x10000);m.map(0x20000,0x1000);for(U a:{0x60000u,0x61000u,0x62000u,0x63000u,0x64000u,0x65000u})m.map(a,0x1000);m.map(0x42050000,0x30000);m.map(0x42260000,0x10000);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,context);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);
  m.put(q,start);m.put(q+4,direction);m.put(q+8,output);m.put(q+12,bits(0));parent=cpu.begin_call(0x41372029,5);
  m.put(0x42262700,cookie);m.put(0x200A8,0x20);m.put(context,actor);m.byte(context+0x1B,1);m.put(context+0xD4,filter);m.put(context+0x84,0x1234FFF9);m.put(direction,bits(1));
  for(U n=0;n<0x54;++n)m.byte(output+n,0xCD);
  m.put(0x60000,contents_table);m.put(contents_table,contents_target);m.put(0x62000,0x63000);m.put(0x6300C,0xA00C);m.put(0x64000,0x65000);m.put(0x65014,0xA014);
  for(U who:{entity_a,entity_b}){m.put(who,who+0x100);m.put(who+8,who+0x100);m.put(who+0x108,who==entity_a?0xB008:0xC008);m.put(who+0x308,who+0x400);accepted[who]=1;set_class(who,0x11111111,0);}
  m.put(0x4206CDF4,bits(0.25f));m.put(0x4205A580,bits(4));m.put(0x4205A554,bits(1));for(U n=0;n<4;++n)m.put(0x4206DB80+n*4,bits(4));
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void set_class(U who,U prefix,U suffix){m.put(who+0x208+8,who+0x400);m.put(who+0x400,prefix);m.put(who+0x407,suffix);}
 void bound(U value){m.put(q+12,value);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::find_point_scalar_exit_413715b0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(bool value){check(cpu.reg(R::Esp).read()==q+16&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"exit owns all four saved words and actual RET16");check((cpu.reg(R::Eax).read()&255)==U(value),"actual exit AL matches independent corridor result");check(cpu.exception_chain_head()==(last_phase?0xF0000000u+last_phase:fs),"exit preserves current returned FS0 without an invented frame");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);}
void Effects::method(Primitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"exact exit primitive has its actual physical CALL word");
 U eax=0xDEAD0000u|U(call.phase.ordinal),cleanup=0;
 switch(kind){
 case Primitive::Contents:{check(call.instruction==0x413717A1&&call.return_eip==0x413717A3&&e.reg(R::Ecx).read()==0x60000&&table==c.contents_table&&target==c.contents_target,"contents captures exact interface/table/target and two-byte CALL");check(arg(e,1)==c.mask&&arg(e,2)==0,"contents has cached native mask and literal null entity");std::array<U,3> point{};for(U n=0;n<3;++n)point[n]=word(e.native().storage.read_bytes(arg(e,0)+n*4,4));c.points.push_back(point);eax=c.contents_count<c.contents.size()?c.contents[c.contents_count]:0;++c.contents_count;cleanup=12;break;}
 case Primitive::Engine:{check(call.instruction==0x413700E6&&table==0x65000&&target==0xA014,"both exit trace CALLs enter actual Primary source before engine primitive");const U ray=arg(e,0),out=arg(e,3),parent_return=word(e.stack_bytes(e.reg(R::Ebp).read()+4,4));check(parent_return==0x41371841||parent_return==0x413718D2,"Primary retains actual first/second Exit continuation");check(out==Case::output,"Primary receives the actual caller-owned exit trace buffer");const auto count=c.engine_count++;const auto result=count<c.traces.size()?c.traces[count]:Trace{};
  check(arg(e,1)==(parent_return==0x413718D2?0x0600400Bu:c.mask),"actual trace mask follows the source first/secondary path");if(parent_return==0x413718D2){check(word(e.native().storage.read_bytes(arg(e,2),4))==0x4206DBB4,"secondary filter source owns the exact vtable override");check(word(e.native().storage.read_bytes(arg(e,2)+0x10,4))==c.traces.front().entity,"secondary filter retains ignored entity");}else if(c.m.raw(Case::context+0x1B,1)[0]==0)check(word(e.native().storage.read_bytes(arg(e,2),4))==0x4206D2C4&&word(e.native().storage.read_bytes(arg(e,2)+4,4))==Case::actor,"first filter enters real11-row constructor and native actor formal");else check(arg(e,2)==Case::filter,"context filter remains its actual current token");
  check(word(e.native().storage.read_bytes(ray+0x20,4))==0&&e.native().storage.read_bytes(ray+0x44,1)[0]==1,"real Primary source supplies its own Ray fields");store(e,out+0x2C,result.fraction);for(U n=0;n<3;++n)store(e,out+0x18+n*4,result.normal[n]);store(e,out+0x4C,result.entity);const std::array<std::uint8_t,2> states{std::uint8_t(result.solid),std::uint8_t(result.all)},surface{std::uint8_t(result.flags),std::uint8_t(result.flags>>8)};e.native().storage.write_bytes(out+0x36,states);e.native().storage.write_bytes(out+0x42,surface);cleanup=16;break;}
 case Primitive::Entity:check(call.instruction==0x413719D1&&table==0x63000&&target==0xA00C&&arg(e,0)==0,"fallback entity lookup has actual index0 and captured interface target");eax=c.zero_entity;cleanup=4;break;
 case Primitive::Class:{++c.class_count;const U who=e.reg(R::Ecx).read()-8;c.receivers.push_back(who);check((who==Case::entity_a||who==Case::entity_b)&&table==who+0x100&&target==(who==Case::entity_a?0xB008u:0xC008u),"class virtual8 captures current native entity target");eax=who+0x208;break;}
 case Primitive::Client:{++c.client_count;const U who=e.reg(R::Ecx).read();check(target==(call.instruction==0x41371B30?0xA00001u:call.instruction==0x41371B73?0xA00002u:0xA00003u),"client check uses its own reached runtime signature binding");check(word(e.stack_bytes(call.entry_esp+0x38,4))==target,"client target is the captured current local slot");eax=c.accepted.at(who);break;}
 }
 if(c.throw_site==call.instruction){store(e,Case::context+0xF0,0x76543210);throw Failure("authored exact exit primitive failure");}
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.gp[U(R::Eax)]=eax;returned.fs=0xF0000000u+U(call.phase.ordinal);
 FpPhase numerical=c.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(c.on_return)c.on_return(kind,e,returned,numerical);returned.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));c.last_phase=U(call.phase.ordinal);
}
}
#define FC_SCALAR_EXIT_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::exit_shared_fixture::last_pc=va,::exit_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define find_point_scalar_exit_413715b0_with_abi_ordinary exit_shared_trace_entry
#include "../src/point_scalar_exit_shared_native.cpp"
#undef find_point_scalar_exit_413715b0_with_abi_ordinary
#undef FC_SCALAR_EXIT_SHARED_NATIVE_TRACE
namespace exit_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::PointScalarExitSharedNativeComponents& c){fc::exit_shared_trace_entry(call,cpu,fp,flags,c);}
void basic(bool trace){
 {Case c(trace);c.run();c.normal(true);check(c.contents_count==1&&c.engine_count==1&&c.points[0]==std::array<U,3>{bits(4),0,0},"first actual step is four units and directly traces through Primary");check(c.m.raw(Case::output,1)[0]==0xCD,"source does not initialize unrelated output bytes");}
 for(U raw:{bits(-4),bits(-5),0x7FC12345u,0x7F800000u}){Case c(trace);c.bound(raw);c.run();c.normal(false);check(c.calls.empty()&&c.m.raw(Case::output+0x2C,1)[0]==0xCD,"negative or indefinite CVTT step count leaves effects/output untouched");}
 for(U n=0;n<=3;++n){Case c(trace);c.bound(bits(float(n*4+3)));c.contents.assign(n+1,1);c.run();c.normal(false);check(c.contents_count==n+1&&c.engine_count==0,"native count has inclusive final step without a trace");for(U k=0;k<=n;++k)check(c.points[k]==std::array<U,3>{bits(float((k+1)*4)),0,0},"cached source step progression matches literal points");}
 {Case c(trace);c.bound(bits(8));c.contents={0x40000001,0x40000001,0x40000002};c.run();c.normal(true);check(c.contents_count==3&&c.engine_count==1,"first nonzero contents remain cached until changed extra contents triggers trace");}
 for(U flag:{0u,1u,0x80u}){Case c(trace);c.m.byte(Case::context+0x1B,flag);c.mask=flag?0x0600400B:0x4600400B;c.run();c.normal(true);check(c.operands.sites==std::vector<U>{0x4137176A,0x413700B2},"unreached entity/signature operands remain lazy after first trace success");}
}
void trace_paths(bool trace){
 for(U fraction:{bits(.5f),bits(1),0x7FC12345u})for(U solid:{0u,0x80u})for(U all:{0u,0x80u}){Case c(trace);c.traces={Trace{bits(.5f),0,1,0x8000,Case::entity_a,{}},Trace{fraction,solid,all,0,0,{}}};c.run();c.normal((fraction==bits(.5f)||solid!=0)&&all==0);check(c.engine_count==2,"secondary source route issues exactly two actual Primary trace calls");}
 for(U normal:{bits(1),bits(2),0x7FC12345u}){Case c(trace);Trace t;t.normal[0]=normal;c.traces={t};c.run();c.normal(normal!=bits(2));}
 for(U prefix:{0x73614243u,0x65724243u,0x11111111u})for(bool same:{false,true}){Case c(trace);c.m.put(Case::context+0x90,same?Case::entity_a:Case::entity_b);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};c.set_class(Case::entity_a,prefix,prefix==0x73614243?0x79746974:prefix==0x65724243?0x53656C62:0);c.set_class(Case::entity_b,0x11111111,0);c.run();c.normal(true);check(c.class_count==U(same?1:2),"same accepted entity bypasses only the second class query");}
 for(U result:{0u,0x80u}){Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};c.accepted[Case::entity_a]=result;c.run();c.normal(result!=0);check(c.client_count==1,"fallback uses its actual signature check after unknown class");}
 {Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};c.set_class(Case::entity_a,0x65724243,0x53656C62);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Engine){for(U n=0;n<3;++n){store(e,Case::start+n*4,bits(float(10+n*10)));store(e,Case::direction+n*4,bits(float(2+n)));}}};c.run();c.normal(true);check(c.m.peek(Case::output+0xC)==bits(12)&&c.m.peek(Case::output+0x10)==bits(23)&&c.m.peek(Case::output+0x14)==bits(34)&&c.m.raw(Case::output+0x40,1)[0]==0xF9,"fallback rereads unscaled live vectors and actual surface WORD");}
}

void suffix_paths(bool trace){
 {Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};c.set_class(Case::entity_a,0x73614243,0x79746974);c.run();c.normal(true);check(c.client_count==0,"fallback BaseEntity suffix succeeds without client check");}
 for(U prefix:{0x73614243u,0x65724243u}){Case c(trace);c.m.put(Case::context+0x90,Case::entity_b);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};c.set_class(Case::entity_a,0x73614243,0x79746974);c.set_class(Case::entity_b,prefix,prefix==0x73614243?0x79746974:0x53656C62);c.run();c.normal(true);check(c.class_count==2&&c.client_count==0,"second native class query selects each actual known suffix");}
}
void current_and_failures(bool trace){
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Contents){const std::array<std::uint8_t,1> b{0};e.native().storage.write_bytes(Case::context+0x1B,b);}};c.run();c.normal(true);check(c.mask==0x0600400B,"contents mask was acquired before current callback filter mutation");}
 {Case c(trace);c.bound(bits(4));Trace first;first.normal[0]=bits(2);c.traces={first,Trace{}};c.on_return=[](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Engine)store(e,Case::direction,bits(2));};c.run();c.normal(true);check(c.points==std::vector<std::array<U,3>>{{bits(4),0,0},{bits(8),0,0}},"loop step remains cached while normal test rereads mutated live direction");}
 {Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};c.m.missing=Case::entity_a+0x407;c.run();c.normal(true);check(c.client_count==1,"unknown class prefix never acquires unused suffix bytes");}
 {Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};c.set_class(Case::entity_a,0x73614243,0x79746974);c.m.missing=Case::entity_a+0x407;rejected([&]{c.run();},"missing reached native class suffix fails after class primitive");check(c.class_count==1&&c.client_count==0,"suffix failure does not invent acceptance or client completion");}
 {Case c(trace);c.contents={1};c.m.missing=c.q+8;c.run();c.normal(false);check(c.engine_count==0,"solid-content loop leaves unused output formal unavailable");}
 {Case c(trace);c.bound(bits(-4));for(U n=0;n<11;++n)c.fpin.initial.fields[n].size=0;c.run();c.normal(false);check(c.calls.empty(),"negative CVTT corridor acquires no x87 state or native primitive");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Contents)return;const auto old=e.stack_bytes(c.frame,0x88);const std::vector<std::uint8_t> image(old.begin(),old.end());e.native().storage.write_bytes(0x7000,image);store(e,0x7060,Case::cookie^0x7000);c.frame=0x7000;c.q=0x7078;phase.gp[U(R::Esp)]=c.frame;};c.run();c.normal(true);check(c.m.reads[0x7060]>0,"current returned ESP owns cookie, saves, formals and physical RET16");}
 {Case c(trace);c.on_return=[](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Contents)phase.gp[U(R::Edx)].reset();};c.run();c.normal(true);check(c.engine_count==1,"unconsumed returned EDX stays lazy until later source definitions");}
 {Case c(trace);c.contents_table=c.frame-16;c.contents_target=0xA0B0C0D0;c.m.put(0x60000,c.contents_table);c.m.put(c.contents_table,c.contents_target);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Contents)check(word(e.stack_bytes(c.contents_table,4))==0x413717A3,"contents target is captured before actual CALL aliases its slot");};c.run();c.normal(true);}
 for(U stage:{1u,3u}){Case c(trace);if(stage==3){c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};}c.common.before=[&](U n){if(n==stage)c.m.put(0x200A8,0x21);};rejected([&]{c.run();},"actual Exit PEB successor rejects after checksum prefix");check(c.m.peek(c.frame+0x34)==0x20&&c.flags.read(0x8D5)==0x95,"guard retains real decoded checksum and unsigned failure flags");}
 for(U cell:{0x4137176Au,0x413700B2u,0x413719A3u,0x41371B08u,0x41371B4Bu,0x41371BD0u}){Case c(trace);if(cell==0x413719A3||cell==0x41371B08){c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};}if(cell==0x41371B4B||cell==0x41371BD0){c.m.put(Case::context+0x90,Case::entity_b);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};if(cell==0x41371BD0)c.set_class(Case::entity_a,0x73614243,0x79746974);}c.operands.missing=cell;rejected([&]{c.run();},"missing live Exit/Primary operand has no raw-image fallback");check(c.operands.sites.back()==cell,"failure occurs at the actual reached wrapper operand");}
 for(U site:{0x413717A1u,0x413700E6u,0x413719D1u,0x413719F0u,0x41371AD4u,0x41371BA3u,0x41371B30u,0x41371B73u,0x41371BF8u}){Case c(trace);c.throw_site=site;if(site==0x413719D1||site==0x413719F0||site==0x41371B30){c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};}if(site==0x41371AD4||site==0x41371BA3||site==0x41371B73||site==0x41371BF8){c.m.put(Case::context+0x90,Case::entity_b);c.traces={Trace{bits(.5f),0,0,0x80,Case::entity_a,{}}};}rejected([&]{c.run();},"actual named primitive failure stops the recovered Exit body");check(c.calls.back()==site&&c.m.peek(Case::context+0xF0)==0x76543210,"failed native call exposes its exact mutation prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed native joint poisons CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed native joint poisons FP");rejected([&]{(void)c.flags.read(1);},"failed native joint poisons conditions");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0x60;c.m.prefix=prefix;rejected([&]{c.run();},"partial cookie store fails before numerical work");const auto expected=bytes(Case::cookie^c.frame);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0x60+n,1)[0]==(n<prefix?expected[n]:0xA5),"cookie store retains only exact completed byte prefix");check(c.calls.empty(),"cookie prefix failure has no native primitive");}
 {Case c(trace);c.m.put(c.q-4,0xBAD00000);rejected([&]{c.run();},"mismatched actual return word rejects after source POPs");check(c.cpu.reg(R::Esi).read()==0x22222222&&c.engine_count==1,"physical return rejection keeps completed source effects and saves");}
 {Case c(trace);auto bad=c.parent;++bad.phase.ordinal;rejected([&]{fc::find_point_scalar_exit_413715b0_with_abi_ordinary(bad,c.cpu,c.fp,c.flags,c.components);},"forged entry rejects before source frame");check(c.m.writes.empty(),"forged Exit entry has no source store prefix");}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal(true);}
}

void output_prefixes(bool trace){
 for(U stage=0;stage<3;++stage)for(U prefix=0;prefix<(stage==0?8u:stage==1?4u:2u);++prefix){
  Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};c.set_class(Case::entity_a,0x73614243,0x79746974);
  for(U n=0;n<3;++n){c.m.put(Case::start+n*4,bits(float(10+n*10)));c.m.put(Case::direction+n*4,bits(float(2+n)));}
  const U address=Case::output+(stage==0?0xCu:stage==1?0x14u:0x40u);c.m.failed=address;c.m.prefix=prefix;
  rejected([&]{c.run();},"partial fallback store stops at the actual source instruction");
  std::array<std::uint8_t,8> wanted{};const auto first=bytes(bits(12)),second=bytes(bits(23)),z=bytes(bits(34));
  if(stage==0){std::copy(first.begin(),first.end(),wanted.begin());std::copy(second.begin(),second.end(),wanted.begin()+4);}else if(stage==1)std::copy(z.begin(),z.end(),wanted.begin());else{wanted[0]=0xF9;wanted[1]=0xFF;}
  for(U n=0;n<(stage==0?8u:stage==1?4u:2u);++n)check(c.m.raw(address+n,1)[0]==(n<prefix?wanted[n]:0xCD),"fallback publication retains only exact directional store bytes");
  if(stage>0)check(c.m.peek(Case::output+0xC)==bits(12)&&c.m.peek(Case::output+0x10)==bits(23),"later store failure retains completed native XY publication");
  if(stage<2)check(c.m.raw(Case::output+0x40,1)[0]==0xCD,"earlier fallback failure leaves surface WORD unpublished");
  check(c.class_count==1&&c.client_count==0,"fallback prefix occurs after genuine class acceptance");
 }
 {Case c(trace);c.run();c.normal(true);check(c.cpu.reg(R::Eax).read()==0x11111101,"true path retains actual incoming EBX upper24 through cached BL");}
 {Case c(trace);c.m.put(Case::context+0x90,Case::entity_a);c.traces={Trace{bits(1),0,0,0,0,{}}};c.set_class(Case::entity_a,0x73614243,0x79746974);c.on_return=[](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Class)store(e,Case::context+0x84,0xAABB0080);};c.run();c.normal(true);check(c.m.raw(Case::output+0x40,1)[0]==0x80&&c.m.raw(Case::output+0x41,1)[0]==0,"fallback copies only the current source surface WORD after native class mutation");}
}
}
int main(){using namespace exit_shared_fixture;try{for(bool trace:{false,true}){basic(trace);trace_paths(trace);suffix_paths(trace);current_and_failures(trace);output_prefixes(trace);}check(coverage.size()==532,"all532 selected Exit rows execute");std::ofstream receipt("scalar-exit-shared-coverage.txt");for(U a:coverage)receipt<<std::hex<<a<<'\n';std::cout<<"shared exit: "<<checks<<" checks passed; "<<coverage.size()<<" of532 rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared exit: "<<e.what()<<" after "<<checks<<" checks at "<<std::hex<<last_pc<<"\n";return 1;}}
