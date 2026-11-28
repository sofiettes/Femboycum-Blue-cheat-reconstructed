#include "fc/target_feedback_selection_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "native_cmpeqps_fixture.hpp"
#include "native_fld32_fixture.hpp"
#include "native_raw80_fixture.hpp"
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
namespace selection_native_fixture {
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
using Common=query_fixture::Common;
float number(U value){return std::bit_cast<float>(value);}
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;std::map<U,U> overrides;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return overrides.contains(site)?overrides.at(site):0x44000;}};
struct Operands final:fc::WrapperInstructionOperands {std::vector<U> sites;bool missing{};U instruction_operand_word(U site)override{sites.push_back(site);check(site==0x41349187,"selection only actual engine operand");if(missing)throw Failure{};return 0x1D0000;}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpEqPsFixture packed_equal;NativeFld32Fixture load32;NativeRaw80Fixture raw80;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Fld32)return load32.prepare_instruction(r,v);if(r.opcode==Op::Fld80||r.opcode==Op::Fstp80)return raw80.prepare_instruction(r,v);if(r.opcode==Op::CmpEqPs)return packed_equal.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;
enum class Primitive {Initial,ViewAngles,Atan2,Fmod,Header,Footer,Atexit,Formatter,Suppression,Sin,Cos};
struct Effects final:fc::TargetFeedbackSelectionNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects,fc::CandidateHistorySuppressionNativeEffects,fc::CandidateAngleVectorsNativeEffects,fc::CandidateAngleNormalizationNativeEffects,fc::CandidateAngleDifferenceNativeEffects,fc::CandidateDirectionAnglesNativeEffects {
 Case& c;explicit Effects(Case& owner):c(owner){}
 void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void initial_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Initial,e,v,t,p);}
 void engine_virtual48_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::ViewAngles,e,v,t,p);}
 void sin_420338d0(const Entry& e,const View& v)override{method(Primitive::Sin,e,v);}
 void cos_42030390(const Entry& e,const View& v)override{method(Primitive::Cos,e,v);}
 void atan2_4202f7d0(const Entry& e,const View& v)override{method(Primitive::Atan2,e,v);}
 void fmod_42031040(const Entry& e,const View& v)override{method(Primitive::Fmod,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void diagnostic_formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void virtual34_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Suppression,e,v,t,p);}
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::TargetFeedbackSelectionNativeComponents&,fc::TargetFeedbackSelectionNativeOrigins,std::vector<U>&,std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)>*);
struct Case {
 static constexpr U actor=0x80000,object=0x90000,table=0xA0000,position=0xB0000,cell=0xC0000,entry_fs=0x12349876;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Data data;Operands operands;Backend backend;Effects effects;fc::CandidateAngleVectorsNativeComponents angle_components;fc::CandidateAngleNormalizationNativeComponents normalization;fc::CandidateAngleDifferenceNativeComponents difference;fc::CandidateDirectionAnglesNativeComponents direction;fc::TargetFeedbackSelectionNativeComponents components;fc::TargetFeedbackSelectionNativeOrigins origins;
 fc::CandidateNativeCallBoundary parent;bool trace;U q,s,bp,frame,view_yaw=bits(90),suppression=0,throw_site{},difference_count{},formatter_count{};bool skip_header{},repopulate=true;
 std::vector<U> rows,calls;std::map<U,U> difference_results,math_results;std::vector<std::array<double,2>> math_args;std::vector<std::array<std::string,4>> diagnostics;std::set<U> skip_headers;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> observer;
 Case(bool t,U stack=0x6000,U caller=0x413FEB1B):cpu(m,{0x1000,0x10000,"authored selection native aligned frame"},input,852),fp(fpin,852),flags(852),effects(*this),angle_components{effects,backend,{}},normalization{effects,backend,{}},difference{effects,backend,{}},direction{effects,backend,{}},components{common,data,effects,effects,effects,effects,angle_components,normalization,difference,direction,operands,backend},parent{},trace(t),q(stack),s(stack-4),bp(stack-8),frame(((stack-20)&~15u)-0xF0){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(caller,5);
  for(U a=q-0x800;a<q-4;++a)m.byte(a,0xA5);m.put(s+4,object);m.put(s+8,bits(90));m.put(s+12,bits(-90));
  m.put(0x424AFD68,cell);m.put(cell,actor);for(U a=actor;a<actor+0x500;++a)m.byte(a,0);for(U a=object;a<object+0x500;++a)m.byte(a,0);
  m.put(actor,table);m.put(table+0x28,0xA1028);for(U n=0;n<3;++n)m.put(position+n*4,0);
  m.put(0x1D0000,0x1E0000);m.put(0x1E0048,0x1E1048);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B1C50,0);
  m.put(0x424B03C0,0);m.put(0x424B03D0,0x100);m.put(0x424FD7AC,0);m.put(0x424F4B24,0x200);m.put(0x424FDDA0,0);m.put(0x425006E8,0x300);
  m.put(object+0x200,bits(10));m.put(0x42508430,0);
  m.put(0x4205A518,bits(.5f));for(U n=0;n<4;++n)m.put(0x4205A520+n*4,n<2?bits(.5f):0);for(U n=0;n<4;++n)m.put(0x4205A540+n*4,0x7FFFFFFF);
  m.put(0x4205A554,bits(1));m.put(0x4205A5CC,0x34000000);m.put(0x4205AFC0,bits(16));m.put64(0x4206CDC8,0x4076800000000000ull);
  m.put(0x4206CDD0,bits(-360));m.put(0x4206CDD4,bits(180));m.put(0x4206CDD8,bits(360));m.put(0x4206CDDC,bits(-180));m.put(0x4206CEE0,0x42652EE0);m.put(0x4206CF04,bits(90));m.put(0x4206CF60,bits(-90));seed();m.reads.clear();m.writes.clear();
  m.put(0x4206D040,0x3C8EFA35);for(U n=0;n<4;++n)m.put(0x4205A560+n*4,0x80000000);
  m.put(0x4205A5C4,0);m.put(0x4209FD28,bits(90));m.put(0x4209FD2C,bits(270));m.put(0x42262700,0xA123B456);m.put(0x4206CDEC,bits(89));m.put(0x4206CDF0,bits(-89));m.put(0x4206FC10,bits(-45));m.put(0x4206FC14,bits(45));
 }
 void seed(U a=0x100,U b=0x200,U collision=0x300){
  m.put(0x424F4B04,0xD0000);m.put(0x424F4B08,0xD0058);m.put(0x424F4B0C,0xD0058);
  const std::array<U,2> classes{0x801EE124,0x66A47C54};
  for(U n=0;n<2;++n){const U r=0xD0000+n*44,list=0xD1000+n*0x100;for(U k=0;k<44;++k)m.byte(r+k,0);m.put(r,classes[n]);m.put(r+0x10,list);m.put(r+0x14,list+(n?16u:8u));m.put(r+0x1C,0xD9000);m.put(r+0x20,0xD9000);}
  m.put(0xD1000,0x42AA3499);m.put(0xD1004,0xD2000);m.put(0xD202C,a);
  m.put(0xD1100,0xA07B2CB7);m.put(0xD1104,0xD2100);m.put(0xD212C,b);m.put(0xD1108,0x9E175FDD);m.put(0xD110C,0xD2200);m.put(0xD222C,collision);
 }
 U arg(const Entry& e,U d){return word(e.stack_bytes(e.native().call.entry_esp+d,4));}
 double arg64(const Entry& e,U d){return std::bit_cast<double>(W(arg(e,d))|(W(arg(e,d+4))<<32));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void vector(const Entry& e,U address,std::array<float,3> v){for(U n=0;n<3;++n)store(e,address+n*4,bits(v[n]));}
 std::string string(const Entry& e,U a){std::string out;for(U n=0;n<128;++n){const auto b=e.native().storage.read_bytes(a+n,1);if(b[0]==0)return out;out.push_back(char(b[0]));}throw Failure("unterminated native formatter argument");}
 void run(){try{if(trace)traced(parent,cpu,fp,flags,components,origins,rows,observer?&observer:nullptr);else fc::select_feedback_heading_41348a60_with_abi_baseline_ordinary(parent,cpu,fp,flags,components,origins);}catch(...){coverage.insert(rows.begin(),rows.end());throw;}coverage.insert(rows.begin(),rows.end());}
 U result(){run();normal();return cpu.reg(R::Eax).read();}
 void normal(){check(cpu.reg(R::Esp).read()==q,"selection actual plainRET");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"selection four physical GP POPs");check(cpu.exception_chain_head()==entry_fs,"selection physical FS0 restore");}
};
void Effects::method(Primitive primitive,const Entry& entry,const View& before,U table,U target){
 const auto call=entry.native().call;c.calls.push_back(call.instruction);check(c.arg(entry,0)==call.return_eip,"selection primitive actual return cell");U cleanup=0;std::optional<U> eax,result;
 const auto a=[&](U n){return c.arg(entry,4+n*4);};
 switch(primitive){
 case Primitive::Initial:check(entry.reg(R::Ecx).read()==Case::actor&&table==Case::table&&target==0xA1028,"actual initial virtual28 receiver/table/target");eax=Case::position;break;
 case Primitive::ViewAngles:check(entry.reg(R::Ecx).read()==0x1D0000&&table==0x1E0000&&target==0x1E1048,"actual required engine virtual48 target");c.vector(entry,a(0),{0,number(c.view_yaw),0});cleanup=4;break;
 case Primitive::Atan2:{const double y=c.arg64(entry,4),x=c.arg64(entry,12);c.math_args.push_back({y,x});result=bits(float(std::atan2(y,x)));break;}
 case Primitive::Sin:result=bits(float(std::sin(c.arg64(entry,4))));break;
 case Primitive::Cos:result=bits(float(std::cos(c.arg64(entry,4))));break;
 case Primitive::Fmod:{if(call.instruction==0x41573CAA)++c.difference_count;const double x=c.arg64(entry,4),mod=c.arg64(entry,12);check(mod==360,"selection exact physical modulus360");result=bits(float(std::fmod(x,mod)));break;}
 case Primitive::Header:c.store(entry,a(0),c.skip_header||c.skip_headers.contains(a(0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:c.store(entry,a(0),0);if(a(0)==0x424B1C50&&c.repopulate)c.seed();break;
 case Primitive::Atexit:check(a(0)==0x412E8B30,"actual registered property cleanup pointer");break;
 case Primitive::Formatter:{++c.formatter_count;std::array<std::string,4> strings;for(U n=0;n<4;++n)strings[n]=c.string(entry,a(n));check(strings[0]=="%s %s %s is 0\n","full actual formatter format string");c.diagnostics.push_back(strings);eax=0;break;}
 case Primitive::Suppression:check(entry.reg(R::Ecx).read()==0x1F0000&&table==0x1F1000&&target==0x1F1034,"actual suppression virtual target");eax=c.suppression;break;
 }
 if(call.instruction==c.throw_site){c.store(entry,0x42500800,0x13579BDF);throw Failure("authored actual selection boundary failed");}
 if(c.math_results.contains(call.instruction))result=c.math_results.at(call.instruction);
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numeric,*result);
 if(c.on_return)c.on_return(primitive,entry,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
}
#define FC_SELECTION_NATIVE_TRACE(va,cpu,fp,flags) (::selection_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags),::selection_native_fixture::observe(va,cpu,fp,flags))
namespace selection_native_fixture {
thread_local std::vector<U>* active_rows=nullptr;
thread_local std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)>* active_observer=nullptr;
void observe(U va,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags){if(active_rows)active_rows->push_back(va);if(active_observer)(*active_observer)(va,cpu,fp,flags);}
}
#define select_feedback_heading_41348a60_with_abi_baseline_ordinary fixture_selection_native
#include "../src/target_feedback_selection_native.cpp"
#undef select_feedback_heading_41348a60_with_abi_baseline_ordinary
#undef FC_SELECTION_NATIVE_TRACE
namespace selection_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::TargetFeedbackSelectionNativeComponents& components,fc::TargetFeedbackSelectionNativeOrigins origins,std::vector<U>& rows,std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)>* observer){active_rows=&rows;active_observer=observer;try{fc::fixture_selection_native(call,cpu,fp,flags,components,origins);}catch(...){active_rows=nullptr;active_observer=nullptr;throw;}active_rows=nullptr;active_observer=nullptr;}
void warm(bool trace){
 {Case c(trace);check(c.result()==1,"native selection compares actual angle distances and chooses first");}
 {Case c(trace);c.m.put(c.s+8,bits(-90));c.m.put(c.s+12,bits(90));check(c.result()==2,"native selection compares swapped angles and chooses second");}
 {Case c(trace);c.view_yaw=0;check(c.result()==0,"native angle gate uses actual null suppression source");}
 {Case c(trace);c.view_yaw=0;c.suppression=1;c.m.put(0x42508430,0x1F0000);c.m.put(0x1F0000,0x1F1000);c.m.put(0x1F1034,0x1F1034);check(c.result()==3,"native suppression source AL contributes original result3");}
}
}
namespace selection_native_fixture {
void cold(bool trace){
 constexpr std::array<U,4> guards{0x424B03C0,0x424FD7AC,0x424FDDA0,0x424FDDA0};
 for(U i=0;i<4;++i)for(bool shared:{false,true})for(bool skip_shared:{false,true}){
  Case c(trace);c.m.put(guards[i],1);c.m.put(0x424B1C50,shared?1:0);if(skip_shared)c.skip_headers.insert(0x424B1C50);
  if(i==3){c.m.put(guards[i],0);c.data.overrides[0x41348DE9]=0x46000;c.m.put(0x4600C,0x47000);c.m.put(0x47008,0xFFFFFFFF);}
  check(c.result()==1,"cold native property/cache source preserves geometry policy");check(c.m.peek(guards[i])==0,"outer native footer publishes guard");
  const U cache=i==0?0x424B03D0:i==1?0x424F4B24:0x425006E8;check(c.m.peek(cache)==(i==0?0x100u:i==1?0x200u:0x300u),"actual property source result published at selected cache");
  check(std::count(c.calls.begin(),c.calls.end(),0x413498C8u)+std::count(c.calls.begin(),c.calls.end(),0x4134991Fu)+std::count(c.calls.begin(),c.calls.end(),0x41349980u)+std::count(c.calls.begin(),c.calls.end(),0x413499E1u)==(shared&&!skip_shared?1:0),"only actual shared cold initializer registers cleanup");
 }
 for(U i=0;i<4;++i){Case c(trace);c.m.put(guards[i],1);c.skip_header=true;if(i==3){c.m.put(guards[i],0);c.data.overrides[0x41348DE9]=0x46000;c.m.put(0x4600C,0x47000);c.m.put(0x47008,0xFFFFFFFF);}check(c.result()==1,"outer header zero follows actual skip-initialization edge");}
 {Case c(trace);c.m.put(0x425006E8,0);check(c.result()==1,"zero collision cache reaches both recovered formatter bodies");check(c.formatter_count==2,"two independent diagnostic call sites execute");for(const auto& a:c.diagnostics)check(a==std::array<std::string,4>{"%s %s %s is 0\n","m_Collision","DT_BaseEntity","m_Collision"},"each source formatter receives four full decoded argument strings");}
}
void property_domains(bool trace){
 constexpr std::array<U,4> guards{0x424B03C0,0x424FD7AC,0x424FDDA0,0x424FDDA0};
 constexpr std::array<U,4> footers{0x413495B7,0x4134968B,0x41349781,0x41349863};
 constexpr std::array<U,4> caches{0x424B03D0,0x424F4B24,0x425006E8,0x425006E8};
 for(U i=0;i<4;++i)for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){
  Case c(trace);c.m.put(guards[i],1);if(i==3){c.m.put(guards[i],0);c.data.overrides[0x41348DE9]=0x46000;c.m.put(0x4600C,0x47000);c.m.put(0x47008,0xFFFFFFFF);}
  const U old=c.m.peek(caches[i]);c.seed(i==0?raw:0x100,i==1?raw:0x200,i>=2?raw:0x300);c.throw_site=footers[i];
  rejected([&]{c.run();},"property supported guard or actual footer failure is explicit");
  const bool supported=raw<=0x12000u||raw>=0xFFFFFF00u;
  check(c.m.peek(caches[i])==(supported?raw:old),"property guard preserves exact signed/wrapped allowed domain before publication");
  check(c.m.cells.contains(0x42500800)==supported,"only supported property offset reaches actual footer callback");
  if(supported)rejected([&]{(void)c.cpu.exception_chain_head();},"failed joint footer invalidates unresolved FS0 phase");else check(c.cpu.exception_chain_head()!=Case::entry_fs,"rejected guard retains live installed exception frame");
 }
}
void failures_and_aliases(bool trace){
 {Case c(trace);c.m.put(Case::cell,0x3FFFF);rejected([&]{c.run();},"initial actor low nonzero pointer ordinary guard");check(c.calls.empty(),"first actor guard precedes physical virtual CALL");check(c.m.peek(c.frame+0xE0)==Case::entry_fs,"initial guard retains saved FS0 prefix");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase&){if(p==Primitive::Initial)c.m.put(Case::cell,0x3FFFF);};rejected([&]{c.run();},"fresh second actor pointer ordinary guard");check(c.calls==std::vector<U>{0x41348AE5},"second guard uses reread actor after actual initial virtual mutation");}
 {Case c(trace);c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"actual PEB sum ordinary guard");check(c.operands.sites.empty(),"PEB failure precedes required engine operand");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing actually reached engine operand");check(c.operands.sites==std::vector<U>{0x41349187},"runtime operand consumed exactly at live wrapper instruction");}
 {Case c(trace);c.view_yaw=0;c.m.missing=c.s+8;check(c.result()==0,"suppression path does not read unused first comparison formal");}
 {Case c(trace);c.m.short_address=Case::position+8;rejected([&]{c.run();},"short scalar position source read");check(c.calls==std::vector<U>{0x41348AE5},"short memory operand preserves actual initial call prefix");}
 {Case c(trace);c.m.failed_address=c.frame+0xE4;c.m.prefix=2;rejected([&]{c.run();},"partial checked handler store");check(c.m.peek(c.frame+0xE4)==0xA5A5F500,"handler store exposes only physically committed two bytes");check(c.cpu.exception_chain_head()==Case::entry_fs,"failed handler store precedes FS0 exchange");}
 {Case c(trace);c.throw_site=0x413491B5;rejected([&]{c.run();},"actual virtual algorithm failure");check(c.m.peek(0x42500800)==0x13579BDF,"opaque native exception preserves actual callee side effect");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"failed joint call does not retain stale EAX");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Initial){c.store(e,c.bp-4,0x31415926);c.store(e,c.bp-8,0x27182818);c.store(e,c.bp-12,0x16180339);c.store(e,c.bp,0x12345678);}};c.run();check(c.cpu.reg(R::Esp).read()==c.q,"mutated saved frame retains physical plainRET");check(c.cpu.reg(R::Ebx).read()==0x31415926&&c.cpu.reg(R::Edi).read()==0x27182818&&c.cpu.reg(R::Esi).read()==0x16180339&&c.cpu.reg(R::Ebp).read()==0x12345678,"four POPs consume mutable actual saved cells");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Atan2&&e.native().call.instruction==0x41349275){phase.gp[U(R::Esp)]=e.native().call.entry_esp+4+0x20;c.store(e,c.frame+0xE0,0x24681357);}};c.run();check(c.cpu.reg(R::Esp).read()==c.q,"epilogue derives actual saved EBP after dynamic returned ESP");check(c.cpu.exception_chain_head()==0x24681357,"epilogue restores current physical saved FS0 after child mutation");}
 for(U stack:{0x6004u,0x6008u,0x600Cu,0x6010u}){Case c(trace,stack);check(c.result()==1,"all actual incoming alignment residues preserve full source frame");}
}
void numerical_edges(bool trace){
 {Case c(trace);c.view_yaw=bits(-90);c.m.put(Case::object+0x200,bits(100));check(c.result()==2,"negative heading follows actual minus90 source branch");}
 for(U raw:{0x7FC00001u,0x7F800000u}){Case c(trace);c.math_results[0x41349275]=raw;check(c.result()==1,"nonfinite authored atan2 return reaches real classifier and sanitizes to zero");}
 for(U raw:{0x7FC00001u,0x7F800000u}){Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Fmod&&e.native().call.instruction==0x41573E07&&c.difference_count==1)c.store(e,c.frame+0x64,raw);};check(c.result()==1,"mutable angle word reaches second real classifier and sanitizes to zero");}
}
void origins_and_current_state(bool trace){
 constexpr std::array<U,6> stores{0x4134927D,0x413492FE,0x4134936A,0x41349429,0x41349499,0x413494D7};
 constexpr std::array<U,6> offsets{0xC8,0xC0,0xC4,0xB4,0xBC,0xB8};
 {Case c(trace);for(U n=0;n<6;++n){auto& o=c.origins.result_stores[n];o.evidence_instruction=0xDEAD0000+n;o.virtual_instruction=0x71500000+n*0x20;o.memory_token=0xBAD00000+n;o.code_selector=std::uint16_t(0x33+n);o.data_selector=std::uint16_t(0x2B+n);o.x87_opcode=std::uint16_t(0x15D+n);auto& child=c.angle_components.origins.result_stores[n];child.virtual_instruction=0x71600000+n*0x20;child.code_selector=std::uint16_t{0x43};child.data_selector=std::uint16_t{0x3B};child.x87_opcode=std::uint16_t{0x16D};}
  for(U n=0;n<2;++n){auto& o=c.normalization.origins.result_stores[n];o.virtual_instruction=0x71700000+n*0x20;o.code_selector=std::uint16_t{0x53};o.data_selector=std::uint16_t{0x4B};o.x87_opcode=std::uint16_t{0x17D};}
  for(U n=0;n<2;++n){auto& o=c.direction.origins.result_stores[n];o.virtual_instruction=0x71800000+n*0x20;o.code_selector=std::uint16_t{0x63};o.data_selector=std::uint16_t{0x5B};o.x87_opcode=std::uint16_t{0x15C};}
  for(U n=0;n<6;++n){auto& o=c.difference.origins.memory_instructions[n];o.virtual_instruction=0x71A00000+n*0x20;o.code_selector=std::uint16_t{0x73};o.data_selector=std::uint16_t{0x6B};o.x87_opcode=std::uint16_t(n<3?0x15C:n==3?0x144:n==4?0x37C:0x36C);}
  check(c.result()==1,"separate genuine parent/child FSTP origins preserve scalar result");std::set<U> seen;U child_count=0,normalized_count=0;
  for(const auto& r:c.backend.requests)if(r.opcode==Op::Fstp32){const auto it=std::find(stores.begin(),stores.end(),r.origin.evidence_instruction);if(it==stores.end()){if(r.origin.evidence_instruction==0x415751DB||r.origin.evidence_instruction==0x41575256){check(r.origin.virtual_instruction==0x71800000+(r.origin.evidence_instruction==0x415751DB?0u:0x20u),"direction source keeps its distinct supplied origins");continue;}if(r.origin.evidence_instruction==0x41573CAF||r.origin.evidence_instruction==0x41573D5D||r.origin.evidence_instruction==0x41573E0C){const U index=r.origin.evidence_instruction==0x41573CAF?0u:r.origin.evidence_instruction==0x41573D5D?1u:2u;check(r.origin.virtual_instruction==0x71A00000+index*0x20,"difference source keeps distinct supplied FSTP origins");continue;}if(r.origin.evidence_instruction==0x415737A7||r.origin.evidence_instruction==0x41573859){check(r.origin.virtual_instruction==0x71700000+(r.origin.evidence_instruction==0x415737A7?0u:0x20u),"both normalization CALLs consume only their own actual result-store metadata");++normalized_count;}else{check(r.origin.virtual_instruction&&*r.origin.virtual_instruction>=0x71600000&&*r.origin.virtual_instruction<0x71600100,"real angle source consumes only its own six supplied origins");++child_count;}continue;}const U n=U(it-stores.begin());seen.insert(n);check(r.origin.virtual_instruction==0x71500000+n*0x20&&r.origin.memory_token==c.frame+offsets[n],"source replaces only actual evidence site/current physical destination");check(r.origin.code_selector==std::uint16_t(0x33+n)&&r.origin.data_selector==std::uint16_t(0x2B+n)&&r.origin.x87_opcode==std::uint16_t(0x15D+n),"six actual FSTP sites preserve independent selector/opcode metadata");}
  check(seen.size()==6&&child_count==6&&normalized_count==4,"six parent/six angle/four normalization stores remain separately attributed");
 }
 {Case c(trace);c.m.failed_address=c.frame+0xC8;c.m.prefix=2;rejected([&]{c.run();},"FSTP checked write prefix fails before shared FP commit");check(c.m.writes[c.frame+0xC8]==1&&c.backend.requests.back().origin.evidence_instruction==stores[0],"actual first result store is reached once before failure");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);const U status=U(sw.bytes[0])|(U(sw.bytes[1])<<8);const auto tags=c.fp.read_field({Field::X87TagWord,0},0,2);const U tag=U(tags.bytes[0])|(U(tags.bytes[1])<<8);check(((tag>>(((status>>11)&7)*2))&3)!=3,"failed FSTP preserves unpopped returned ST0");check(c.m.cells.at(c.frame+0xCA)==0xA5&&c.m.cells.at(c.frame+0xCB)==0xA5,"failed scalar result store exposes exactly written low bytes");}
 {Case c(trace);c.m.before_read=[&](U a,U n){if(a==0x1E0048&&n==4)c.m.put(a,0x1E1048);};c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase&){if(p==Primitive::ViewAngles)c.m.put(0x1E0048,0x1234);};check(c.result()==1,"engine target is captured at actual CALL before callee mutates its source cell");check(c.m.peek(0x1E0048)==0x1234,"actual target-cell mutation remains visible after source return");}
 for(U stack:{0x6004u,0x6008u,0x600Cu}){Case c(trace,stack);check(c.result()==1,"actual incoming alignment selects native frame and plainRET");check((c.frame&15)==0,"source frame is derived from actual masked ESP");}
}
}
int main(){using namespace selection_native_fixture;try{for(bool trace:{false,true}){warm(trace);cold(trace);property_domains(trace);failures_and_aliases(trace);numerical_edges(trace);origins_and_current_state(trace);}check(coverage.size()==852,"all852 selected native rows reached by authored public entry cases");std::ofstream out("feedback-selection-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"feedback selection native: "<<checks<<" checks passed; "<<coverage.size()<<" of852 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"selection after "<<checks<<": "<<e.what()<<'\n';return 1;}}
