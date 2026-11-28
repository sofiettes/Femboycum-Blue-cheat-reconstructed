#include "fc/target_feedback_update_native.hpp"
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
namespace update_native_fixture {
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
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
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
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpEqPsFixture equality;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::CmpEqPs)return equality.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Operands final:fc::WrapperInstructionOperands {
 std::vector<U> sites;bool missing{};
 U instruction_operand_word(U site)override{sites.push_back(site);check(site==0x413FE387||site==0x413FE465||site==0x41B6908C,"actual update/resource operands only");if(missing)throw Failure{};return site==0x413FE387?0x1D0000:site==0x413FE465?0x1D1000:0x1D2000;}
};
struct ResourceData final:fc::CandidateEntryStateNativeData {U tls_array_word_for_fs2c_load(U)override{return 0x44000;}};
struct Case;
enum class Primitive{History,Bounds,Resource,Scalar,Trace,Fmod,Atan2,Suppression};
struct Effects final:fc::TargetFeedbackUpdateNativeEffects,fc::CandidateHistorySuppressionNativeEffects,fc::CandidateDirectionAnglesNativeEffects,
 fc::CandidateActorResourceNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){}
 void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void history_413f3ac0(const Entry& e,const View& v)override{method(Primitive::History,e,v);}
 void bounds_412f6f30(const Entry& e,const View& v)override{method(Primitive::Bounds,e,v);}
 void resource_41b68fe0(const Entry&,const View&)override{throw Failure("update must enter real actor-resource source");}
 void resource_virtual08_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Resource,e,v,t,p);}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure("unreached cold actor-resource atexit");}
 void thread_header_41da7c6a(const Entry&,const View&)override{throw Failure("unreached cold actor-resource header");}
 void thread_footer_41da7ce4(const Entry&,const View&)override{throw Failure("unreached cold actor-resource footer");}
 void scalar_4136df20(const Entry& e,const View& v)override{method(Primitive::Scalar,e,v);}
 void trace_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Trace,e,v,t,p);}
 void fmod_42031040(const Entry& e,const View& v)override{method(Primitive::Fmod,e,v);}
 void atan2_4202f7d0(const Entry& e,const View& v)override{method(Primitive::Atan2,e,v);}
 void virtual34_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Suppression,e,v,t,p);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::TargetFeedbackUpdateNativeComponents&,fc::TargetFeedbackUpdateNativeOrigins);
struct Case {
 static constexpr U entry=0x80000,object=0x90000,resource=0xA0000,reference=0xB0000,actor_cell=0xC0000,actor=0xD0000,cookie=0x11223344;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Operands operands;Backend backend;Effects effects;ResourceData resource_data;fc::CandidateActorResourceNativeComponents resource_components;
 fc::CandidateDirectionAnglesNativeComponents transform;fc::TargetFeedbackUpdateNativeComponents components;
 fc::TargetFeedbackUpdateNativeOrigins origins;fc::CandidateNativeCallBoundary parent;U q,s,bp,frame,throw_site{},last_phase{},bounds_count{},scalar_count{},trace_count{};bool trace;
 U resource_valid=1,suppression=0;std::array<bool,5> bounds_ready{true,true,true,true,true};std::array<U,2> scalars{0x41200000,0};
 std::array<U,3> distances{};std::array<U,2> fractions{0x3F000000,0x3F800000};std::vector<U> calls,banks;std::vector<std::array<double,2>> math_args;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,bool with_resource=true,U top=0x6000,U caller=0x413FEC0A):cpu(m,{0x1000,0x10000,"authored update aligned physical frame"},input,761),fp(fpin,761),flags(761),effects(*this),resource_components{common,resource_data,effects,effects,operands},transform{effects,backend,{}},components{common,effects,effects,transform,operands,backend,resource_components},q(top),s(top-4),bp(top-8),frame(((top-20)&~15u)-0x280),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,entry);cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(caller,5);
  for(U a=q-0x1000;a<q-4;++a)m.byte(a,0xA5);m.put(q,object);m.put(q+4,with_resource?resource:0);m.put(q+8,reference);
  for(U a=entry;a<entry+0xB000;++a)m.byte(a,0);for(U n=0;n<3;++n)m.put(reference+n*4,0);m.put(entry+0x74,bits(90));m.put(entry+0x78,bits(-90));
  m.put(0x42262700,cookie);m.put(0x424AFD68,actor_cell);m.put(actor_cell,actor);m.put(0x42508430,0);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(0x1D0000,0x1E0000);m.put(0x1D1000,0x1E1000);m.put(0x1E0014,0x1E2014);m.put(0x1E1014,0x1E3014);
  m.put(0x1D2000,0x1E2000);m.put(0x1E2008,0x1E4008);m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B03B4,0);m.put(0x424B0028,0x120);m.put(resource+0x120,0x8123);
  for(const auto row:std::array<std::pair<U,U>,17>{{{0x4205A518,0x3F000000},{0x4205A554,0x3F800000},{0x4205A580,0x40800000},{0x4205A5CC,0x34000000},{0x4205AC74,0x42800000},{0x4205AC84,0x40A00000},{0x4205AF40,0xC1900000},{0x4206CDBC,0x3DCCCCCD},{0x4206CDD0,0xC3B40000},{0x4206CDD4,0x43340000},{0x4206CDD8,0x43B40000},{0x4206CDDC,0xC3340000},{0x420747F0,0x42000000},{0x420747F8,0xC2B40000},{0x420747FC,0x42B40000},{0x4206CEE0,0x42652EE0},{0x4205AFC0,0x41800000}}})m.put(row.first,row.second);
  m.put(0x4205A5C4,0);m.put(0x4209FD28,0x42B40000);m.put(0x4209FD2C,0x43870000);
  m.put64(0x4206CDC8,0x4076800000000000ull);for(U n=0;n<4;++n){m.put(0x4205A520+n*4,n<2?0x3F000000:0);m.put(0x4206D060+n*4,n<2?0xBF000000:0);m.put(0x4205A540+n*4,0x7FFFFFFF);m.put(0x4205A560+n*4,0x80000000);m.put(0x4205A5D0+n*4,n==0?0x3F800000:0);m.put(0x4205AF30+n*4,n==1?0xBF800000:0);}
  for(U n=0;n<4;++n){auto& o=origins.result_stores[n];o.virtual_instruction=0x71700000+n*0x20;o.code_selector=std::uint16_t(0x33+n);o.data_selector=std::uint16_t(0x2B+n);o.x87_opcode=std::uint16_t(0x15D+n);}
  for(U n=0;n<2;++n){auto& o=transform.origins.result_stores[n];o.virtual_instruction=0x71800000+n*0x20;o.code_selector=std::uint16_t{0x43};o.data_selector=std::uint16_t{0x3B};o.x87_opcode=std::uint16_t{0x16D};}
  backend.observer=[this](const Request& r){if(r.opcode!=Op::Fstp32)return;
   constexpr std::array<U,4> sites{0x413FDCDD,0x413FDE2D,0x413FE5AD,0x413FE675},offsets{0x2C,0x28,0x24,0x20};
   const auto it=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);
   if(it!=sites.end()){const U n=U(it-sites.begin());check(r.origin.virtual_instruction==0x71700000+n*0x20&&r.origin.memory_token==cpu.reg(R::Esp).read()+offsets[n],"four parent FSTP requests keep distinct supplied PC and actual current ESP destination");check(r.origin.code_selector==std::uint16_t(0x33+n)&&r.origin.data_selector==std::uint16_t(0x2B+n)&&r.origin.x87_opcode==std::uint16_t(0x15D+n),"each parent FSTP retains its own selectors and opcode");}
   else{const U n=r.origin.evidence_instruction==0x415751DB?0u:1u;check(r.origin.evidence_instruction==(n?0x41575256u:0x415751DBu)&&r.origin.virtual_instruction==0x71800000+n*0x20,"transform FSTP uses only its distinct child origin");check(r.origin.memory_token==cpu.reg(R::Esp).read()+(n?0x10u:0x14u),"transform FSTP retains actual current child ESP destination");check(r.origin.code_selector==std::uint16_t{0x43}&&r.origin.data_selector==std::uint16_t{0x3B}&&r.origin.x87_opcode==std::uint16_t{0x16D},"child selectors/opcode never reuse parent metadata");}
  };
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 double arg64(const Entry& e,U n){return std::bit_cast<double>(W(arg(e,n))|(W(arg(e,n+1))<<32));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components,origins);else fc::update_target_feedback_413fd8f0_with_abi_ordinary(parent,cpu,fp,flags,components,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==q+12,"update owns actual RET12");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"update physically restores four saved GP cells");}
};
void Effects::method(Primitive p,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"update boundary receives physical CALL return word");U cleanup=0;std::optional<U> eax,result;
 switch(p){
  case Primitive::History:check(e.reg(R::Ecx).read()==Case::entry&&(c.arg(e,1)&0xFF)==0,"history actual ECX and physical option byte");cleanup=8;break;
  case Primitive::Bounds:{const U out=e.reg(R::Ecx).read(),bank=c.arg(e,2);check(c.arg(e,0)==Case::object&&c.arg(e,1)==0,"bounds owns three exact physical formals");c.banks.push_back(bank);const U n=c.bounds_count++;check(n<c.bounds_ready.size(),"bounded authored bounds occurrences");for(U i=0;i<0x60;++i){const std::array<std::uint8_t,1> zero{};e.native().storage.write_bytes(out+i,zero);}const std::array<std::uint8_t,1> ready{std::uint8_t(c.bounds_ready[n])};e.native().storage.write_bytes(out,ready);const U x=n<3?c.distances[n]:0;c.store(e,out+8,x);c.store(e,out+0x14,x);cleanup=12;break;}
  case Primitive::Resource:check(call.instruction==0x41B690E9&&call.return_eip==0x41B690EB&&e.reg(R::Ecx).read()==0x1D2000&&table==0x1E2000&&target==0x1E4008,"real actor-resource source reaches its captured two-byte virtual08 CALL");check(c.arg(e,0)==0xFFFF8123,"resource source sign-extends fresh physical index WORD");eax=c.resource_valid;cleanup=4;break;
  case Primitive::Scalar:check(e.reg(R::Ecx).read()==c.frame+0xD0,"scalar current physical context");check(c.scalar_count<2,"two actual scalar occurrences only");result=c.scalars[c.scalar_count++];cleanup=20;break;
  case Primitive::Trace:{const U n=c.trace_count++;check(n<2&&table==(n?0x1E1000u:0x1E0000u)&&target==(n?0x1E3014u:0x1E2014u),"trace retains actual separately captured interface table and target");check(c.arg(e,1)==0x0600400B,"exact source-folded physical trace mask");check(c.arg(e,2)==c.frame+0x68,"trace receives real inline filter pointer");c.store(e,c.arg(e,3)+0x2C,c.fractions[n]);cleanup=16;break;}
  case Primitive::Fmod:{const double a=c.arg64(e,0),b=c.arg64(e,2);c.math_args.push_back({a,b});check(b==360,"physical fmod divisor");result=bits(float(std::fmod(a,b)));break;}
  case Primitive::Atan2:{const double y=c.arg64(e,0),x=c.arg64(e,2);c.math_args.push_back({y,x});result=bits(float(std::atan2(y,x)));break;}
  case Primitive::Suppression:check(e.reg(R::Ecx).read()==0x1F0000&&table==0x1F1000&&target==0x1F1034,"shared suppression actual target");eax=c.suppression;break;
 }
 if(call.instruction==c.throw_site){c.store(e,Case::reference+0x20,0x76543210);throw Failure("authored actual update primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numeric,*result);
 if(c.on_return)c.on_return(p,e,phase,numeric);phase.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace update_native_fixture
#define FC_UPDATE_NATIVE_TRACE(va,cpu,fp,flags) (::update_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define update_target_feedback_413fd8f0_with_abi_ordinary fixture_update_native
#define update_target_feedback_413fd8f0_with_abi_baseline_ordinary fixture_update_baseline_native
#include "../src/target_feedback_update_native.cpp"
#undef update_target_feedback_413fd8f0_with_abi_baseline_ordinary
#undef update_target_feedback_413fd8f0_with_abi_ordinary
#undef FC_UPDATE_NATIVE_TRACE
namespace update_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::TargetFeedbackUpdateNativeComponents& c,fc::TargetFeedbackUpdateNativeOrigins o){fc::fixture_update_native(p,cpu,fp,flags,c,o);}
void warm(bool trace){
 {Case c(trace);c.run();c.normal();check(c.m.peek(Case::entry+0x48)==2&&c.m.cells[Case::entry+0x44]==1,"actual first-positive scalar corridor publishes literal action2 and flag");check(c.scalar_count==2&&c.trace_count==0,"early scalar choice stops before fallback traces");}
 {Case c(trace);c.scalars={0,0x41200000};c.run();c.normal();check(c.m.peek(Case::entry+0x48)==1,"actual second-positive scalar corridor publishes literal action1");}
 for(bool suppressed:{false,true})for(bool alternate:{false,true}){Case c(trace);c.m.put(Case::entry+0xB0,alternate?0x20:0);c.suppression=U(suppressed);if(suppressed){c.m.put(0x42508430,0x1F0000);c.m.put(0x1F0000,0x1F1000);c.m.put(0x1F1034,0x1F1034);}c.run();c.normal();
  check(c.banks.size()==2&&c.banks[0]==Case::entry+(suppressed?(alternate?0x30C0u:0xC0u):(alternate?0xA8C0u:0x78C0u))&&c.banks[1]==Case::entry+(suppressed?(alternate?0x18C0u:0xC0u):(alternate?0x90C0u:0x78C0u)),"two actual bank selections consume suppression AL and current flag20 independently");}
 for(bool reverse:{false,true}){Case c(trace);c.scalars=reverse?std::array<U,2>{bits(20),bits(10)}:std::array<U,2>{bits(10),bits(20)};c.run();c.normal();check(c.m.peek(Case::entry+0x48)==(reverse?2u:1u),"literal unequal positive scalar outputs select through real absolute difference and SETA");}
 {Case c(trace);c.scalars={0,0};c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase&){if(p==Primitive::Scalar&&c.scalar_count==2)c.m.put(Case::entry+0x48,3);};c.run();c.normal();check(c.m.peek(Case::entry+0x48)==3&&c.m.cells[Case::entry+0x44]==1&&c.trace_count==0,"fresh completed primitive action survives near-equal scalar path and sets original flag");}
 for(bool first:{false,true})for(bool second:{false,true})for(U scalar:{0u,0x41200000u}){Case c(trace);c.bounds_ready[0]=first;c.bounds_ready[1]=second;c.scalars={scalar,scalar};c.run();c.normal();}
 for(bool resource:{false,true}){Case c(trace,resource);c.resource_valid=0;c.run();c.normal();check(c.trace_count==2&&c.m.peek(Case::entry+0x48)==1,"fallback derives action1 through actual traces and source angle comparison");check(c.m.cells[Case::entry+0x44]==0,"fallback preserves literal initial flag0");}
 {Case c(trace,false);c.m.put(Case::entry+0x74,bits(-90));c.m.put(Case::entry+0x78,bits(90));c.run();c.normal();check(c.m.peek(Case::entry+0x48)==2,"swapped raw angle words select other fallback result");}
 for(U n=0;n<3;++n){Case c(trace,false);c.distances[n]=bits(40);c.run();c.normal();}
 {Case c(trace,false);c.m.put(Case::entry,bits(10));c.run();c.normal();check(c.trace_count==2,"nonzero XY delta takes actual packed reciprocal-normalization route");}
 {Case c(trace,false);c.fractions={0x3F000000,0x3F000000};c.run();c.normal();check(c.m.peek(Case::entry+0x48)==0&&c.math_args.empty(),"equal trace fractions skip transform and angle formals");}
 for(U raw:{0x7FC12345u,0x7F800000u}){Case c(trace,false);c.m.put(Case::entry+0x74,raw);c.m.put(Case::entry+0x78,raw);c.run();c.normal();}
 for(U residue=0;residue<16;residue+=4){Case c(trace,true,0x6000+residue);c.run();c.normal();}
}
void current_and_failures(bool trace){
 {Case c(trace);c.scalars={0,0};c.m.put(Case::entry,bits(10));c.run();c.normal();std::set<U> seen;for(const auto& r:c.backend.requests)if(r.opcode==Op::Fstp32)seen.insert(r.origin.evidence_instruction);check(seen==std::set<U>{0x413FDCDD,0x413FDE2D,0x413FE5AD,0x413FE675,0x415751DB,0x41575256},"one connected source route exercises all four parent and two distinct transform origins");}
 for(U actor:{0u,0xFFFu,0x1000u}){Case c(trace);c.m.put(Case::actor_cell,actor);if(actor==0xFFF){rejected([&]{c.run();},"low nonzero actor enters first explicit unsupported guard");check(c.scalar_count==0,"actor guard precedes actual scalar CALL");}else{c.run();c.normal();}}
 {Case c(trace);c.m.before_read=[&](U a,U){if(a==Case::actor_cell&&c.m.reads[a]==2)c.m.put(a,0xFFF);};rejected([&]{c.run();},"second actor guard consumes fresh pointer cell");check(c.scalar_count==0&&c.m.reads[Case::actor_cell]==2,"second guarded operand is read twice before filter/scalar");}
 {Case c(trace,false);c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"first actual PEB guard rejects before operand binding");check(c.operands.sites.empty()&&c.trace_count==0,"first guard has no interface or trace fallback");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase&){if(p==Primitive::Trace&&c.trace_count==1)c.m.put(c.common.page+0xA8,0x21);};rejected([&]{c.run();},"second PEB guard observes actual trace mutation");check(c.operands.sites==std::vector<U>{0x413FE387}&&c.trace_count==1,"second guard rejects before its own operand and CALL");}
 {Case c(trace,false);c.operands.missing=true;rejected([&]{c.run();},"reached wrapper operand has no default pointer");check(c.operands.sites==std::vector<U>{0x413FE387}&&c.trace_count==0,"missing actual interface binding retains source prefix");}
 {Case c(trace,false);c.m.put(Case::entry+0xB0,0x20);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::History&&e.native().call.instruction==0x413FDF89)c.input.missing_stack=c.frame+0xC;};rejected([&]{c.run();},"CMOVE memory source is acquired even when its condition is false");check(c.bounds_count==1,"unavailable false-CMOVE source precedes second bounds CALL");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::History&&e.native().call.instruction==0x413FDEDE){c.store(e,c.bp-4,0x31415926);c.store(e,c.bp-8,0x27182818);c.store(e,c.bp-12,0x16180339);c.store(e,c.bp,0x12345678);}};c.run();check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.reg(R::Ebx).read()==0x31415926&&c.cpu.reg(R::Edi).read()==0x27182818&&c.cpu.reg(R::Esi).read()==0x16180339&&c.cpu.reg(R::Ebp).read()==0x12345678,"actual saved-word mutations control all four final POPs");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Trace||c.trace_count!=2)return;const auto old=e.native().storage.read_bytes(c.frame,0x280);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,image);phase.gp[U(R::Esp)]=c.frame;};c.run();c.normal();check(c.m.peek(Case::entry+0x48)==1,"current returned ESP redirects subsequent local arguments without changing saved EBP epilogue");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Trace&&c.trace_count==1)c.store(e,0x1E0014,0xDEADC0DE);};c.run();c.normal();check(c.m.peek(0x1E0014)==0xDEADC0DE,"captured trace target survives actual source-cell mutation");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Fmod&&e.native().call.instruction==0x413FE66D)for(R r:{R::Edi,R::Ebx,R::Ecx,R::Edx,R::Eax})phase.gp[U(r)].reset();};c.run();c.normal();rejected([&]{(void)c.cpu.reg(R::Edx).read();},"unconsumed returned EDX remains lazy after source return");}
 for(U site:{0x413FD942u,0x413FD9E6u,0x41B690E9u,0x413FDCD8u,0x413FE3E4u,0x413FE5A5u,0x41575249u}){const bool resource=site<0x413FDE00||site==0x41B690E9;Case c(trace,resource);c.throw_site=site;if(site==0x41575249)c.m.put(Case::entry,bits(10));rejected([&]{c.run();},"actual named boundary failure propagates");check(c.m.peek(Case::reference+0x20)==0x76543210&&c.calls.back()==site,"boundary failure preserves prior checked mutation without later call");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint call poisons unresolved CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed joint call poisons unresolved FP");}
 for(U index=0;index<4;++index)for(U prefix=0;prefix<4;++prefix){Case c(trace,index<2);constexpr std::array<U,4> offsets{0x2C,0x28,0x24,0x20};constexpr std::array<U,4> sites{0x413FDCDD,0x413FDE2D,0x413FE5AD,0x413FE675};c.m.failed_address=c.frame+offsets[index];c.m.prefix=prefix;rejected([&]{c.run();},"partial FSTP output rejects before FP commit");check(c.backend.requests.back().origin.evidence_instruction==sites[index],"only the actually reached genuine FSTP is responsible");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3800,"failed genuine FSTP retains actual returned ST0");}
 {Case c(trace,false);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Fmod&&e.native().call.instruction==0x413FE66D)c.m.put(0x42262700,Case::cookie^1);};rejected([&]{c.run();},"cookie uses current global after actual math callback");check(c.m.peek(c.frame-4)==0x413FE6FE&&c.cpu.reg(R::Esp).read()==c.frame-4,"failed cookie owns actual CALL prefix without fabricated epilogue");}
 {Case c(trace);c.m.short_address=c.q+4;rejected([&]{c.run();},"short actually reached resource formal fails before opaque boundary");check(c.calls.empty()&&c.m.peek(Case::entry+0x48)==0,"short formal retains only completed source clears");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::update_target_feedback_413fd8f0_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components,c.origins);},"forged source entry rejects before prologue");check(c.m.writes.empty(),"invalid entry creates no source prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed source entry cannot be reused");}
}
}
int main(){using namespace update_native_fixture;try{for(bool trace:{false,true}){warm(trace);current_and_failures(trace);}check(coverage.size()==761,"all761 selected update source instructions reached");std::ofstream out("feedback-update-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"feedback update native: "<<checks<<" checks passed; "<<coverage.size()<<" of761 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"update after "<<checks<<": "<<e.what()<<'\n';return 1;}}
