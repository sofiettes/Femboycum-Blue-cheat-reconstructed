#include "fc/candidate_feedback_bounds_native.hpp"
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
namespace bounds_native_fixture {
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
float number(U raw){return std::bit_cast<float>(raw);}
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
struct Operands final:fc::WrapperInstructionOperands {bool missing{};std::vector<U> sites;U instruction_operand_word(U a)override{sites.push_back(a);check(a==0x412F701E,"only actual VModelInfoClient004 wrapper operand");if(missing)throw Failure{};return 0x1D0000;}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;fc::fixtures::UcomissMemoryFixtureFp compare;fc::fixtures::UcomissFixtureFp register_compare;std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Case;enum class Primitive{Object,Model,ModelInfo,Header,Footer,Atexit,Formatter,Sin,Cos};
struct Effects final:fc::CandidateFeedbackBoundsNativeEffects,fc::CandidateVectorRotationNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void object_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Object,e,v,t,p);}void model_virtual20_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Model,e,v,t,p);}void model_info_virtual80_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::ModelInfo,e,v,t,p);}
 void sin_420338d0(const Entry& e,const View& v)override{method(Primitive::Sin,e,v);}void cos_42030390(const Entry& e,const View& v)override{method(Primitive::Cos,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}void diagnostic_formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateFeedbackBoundsNativeComponents&);
struct Case {
 static constexpr U object=0x80000,object_table=0x90000,receiver=0xA0000,receiver_table=0xA1000,model=0xB0000,header=0xC0000,record=header+0x500,bones=0xE0000,output=0xF0000,entry_fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Data data;Operands operands;Backend backend;Effects effects;fc::CandidateVectorRotationNativeComponents rotation;fc::CandidateFeedbackBoundsNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,s,bp,frame,model_result=model,header_result=header,throw_site{},formatter_count{};bool trace,skip_header{},repopulate=true;std::set<U> skip_headers;std::vector<U> calls;std::vector<std::array<std::string,4>> diagnostics;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U stack=0x6000,U caller=0x413FD9E6):cpu(m,{0x1000,0x10000,"authored bounds aligned/current physical frame"},inputs,527),fp(fpin,527),flags(527),effects(*this),rotation{effects,backend,{}},components{common,data,effects,effects,effects,rotation,operands,backend},q(stack),s(stack-4),bp(stack-8),frame(((stack-20)&~15u)-0xD0),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,output);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(caller,5);for(U a=q-0x800;a<q-4;++a)m.byte(a,0xA5);m.put(s+4,object);m.put(s+8,0);m.put(s+12,0);
  for(U a=object;a<object+0x300;++a)m.byte(a,0);for(U a=output;a<output+0x60;++a)m.byte(a,0xCC);m.put(object,object_table);m.put(object_table+0x14,0x90014);m.put(receiver,receiver_table);m.put(receiver_table+0x20,0xA1020);m.put(0x1D0000,0x1E0000);m.put(0x1E0080,0x1E1080);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424F46DC,0);m.put(0x424B1C8C,0);m.put(0x424F4ABC,0x200);m.put(0x424F4AA8,0x11C);m.put(0x424B1C50,0);m.put(object+0x200,0);m.put(object+0x11C,bones);
  m.put(header+0xAC,1);m.put(header+0xB0,0x400);m.put(header+0x404,1);m.put(header+0x408,0x100);for(U n=0;n<0x44;++n)m.byte(record+n,0);m.put(record+0x30,bits(-1));for(U n=0;n<3;++n){m.put(record+8+n*4,bits(-float(n+1)));m.put(record+0x14+n*4,bits(float(n+1)));}
  for(U row=0;row<3;++row)for(U col=0;col<4;++col)m.put(bones+row*16+col*4,bits(col==3?float((row+1)*10):row==col?1.f:0.f));m.put(0x4205ABC0,bits(-1));m.put(0x4206D040,0x3C8EFA35);seed();m.reads.clear();m.writes.clear();
 }
 void seed(U bone_raw=0x100,U index=0x200){m.put(0x424F4B04,0xD0000);m.put(0x424F4B08,0xD002C);m.put(0x424F4B0C,0xD002C);for(U n=0;n<44;++n)m.byte(0xD0000+n,0);m.put(0xD0000,0xBF9A8BCF);m.put(0xD0010,0xD1000);m.put(0xD0014,0xD1010);m.put(0xD001C,0xD9000);m.put(0xD0020,0xD9000);m.put(0xD1000,0xEA6CE0D2);m.put(0xD1004,0xD2000);m.put(0xD202C,bone_raw);m.put(0xD1008,0xE24C2FB9);m.put(0xD100C,0xD2100);m.put(0xD212C,index);}
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 std::string string(const Entry& e,U a){std::string out;for(U n=0;n<128;++n){const auto b=e.native().storage.read_bytes(a+n,1);if(!b[0])return out;out.push_back(char(b[0]));}throw Failure("unterminated diagnostic argument");}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q+12,"bounds physical RET12 owns three formals");check(cpu.reg(R::Eax).read()==output,"bounds returns current physical output pointer");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"four saved GP words physically restored");check(cpu.exception_chain_head()==entry_fs,"actual saved FS0 restored after nested helpers");}
};
void Effects::method(Primitive p,const Entry& e,const View& view,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"native bounds boundary receives actual CALL return word");U cleanup=0;std::optional<U> eax,result;
 switch(p){
 case Primitive::Object:check(e.reg(R::Ecx).read()==Case::object&&table==Case::object_table&&target==0x90014,"actual object virtual14 target");eax=Case::receiver;break;
 case Primitive::Model:check(e.reg(R::Ecx).read()==Case::receiver&&table==Case::receiver_table&&target==0xA1020,"actual model virtual20 target");eax=c.model_result;break;
 case Primitive::ModelInfo:check(e.reg(R::Ecx).read()==0x1D0000&&table==0x1E0000&&target==0x1E1080&&c.arg(e,0)==c.model_result,"actual modelinfo virtual80 receiver and physical model formal");check(call.return_eip==0x412F704D,"virtual80 actual six-byte CALL continuation");cleanup=4;eax=c.header_result;break;
 case Primitive::Header:c.store(e,c.arg(e,0),c.skip_header||c.skip_headers.contains(c.arg(e,0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:c.store(e,c.arg(e,0),0);if(c.arg(e,0)==0x424B1C50&&c.repopulate)c.seed();break;
 case Primitive::Atexit:check(c.arg(e,0)==0x412E8B30,"actual property-vector cleanup registration");break;
 case Primitive::Formatter:{++c.formatter_count;std::array<std::string,4> a;for(U n=0;n<4;++n)a[n]=c.string(e,c.arg(e,n));check(a[0]=="%s %s %s is 0\n","actual decoded formatter format");c.diagnostics.push_back(a);eax=0;break;}
 case Primitive::Sin:case Primitive::Cos:{const auto b=e.stack_bytes(call.entry_esp+4,8);W raw=0;for(U n=0;n<8;++n)raw|=W(b[n])<<(n*8);const double a=std::bit_cast<double>(raw);result=bits(float(p==Primitive::Sin?std::sin(a):std::cos(a)));break;}
 }
 if(call.instruction==c.throw_site){c.store(e,0x42500800,0x13579BDF);throw Failure("authored actual bounds boundary failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;FpPhase numeric;for(U n=0;n<20;++n)numeric.fields[n]=view.read_field(keys()[n],0,width(keys()[n]));if(result)return_float(numeric,*result);if(c.on_return)c.on_return(p,e,phase,numeric);phase.stack=c.m.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
}
#define FC_BOUNDS_NATIVE_TRACE(va,cpu,fp,flags) (::bounds_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define query_candidate_feedback_bounds_412f6f30_with_abi_ordinary fixture_bounds_native
#include "../src/candidate_feedback_bounds_native.cpp"
#undef query_candidate_feedback_bounds_412f6f30_with_abi_ordinary
#undef FC_BOUNDS_NATIVE_TRACE
namespace bounds_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateFeedbackBoundsNativeComponents& c){fc::fixture_bounds_native(p,cpu,fp,flags,c);}
void warm(bool trace){
 {Case c(trace);c.run();c.normal();check(c.m.cells[Case::output]==1&&c.m.cells[Case::output+0x24]==1&&c.m.peek(Case::output+0x58)==Case::record,"boxed source publishes ready/equal-sentinel flag/actual record");for(U n=0;n<3;++n){check(c.m.peek(Case::output+8+n*4)==bits(-float(n+1))&&c.m.peek(Case::output+0x14+n*4)==bits(float(n+1)),"real two rotation sources preserve identity local bounds");}check(c.calls.size()==15,"three virtuals plus twelve actual rotation math calls");}
 {Case c(trace);c.m.put(Case::record+0x30,bits(.5f));c.run();c.normal();for(U n=0;n<3;++n)check(c.m.peek(Case::output+8+n*4)==bits(float((n+1)*9))&&c.m.peek(Case::output+0x14+n*4)==bits(float((n+1)*11)),"scalar source applies actual twelve-word matrix/translation");check(c.m.cells[Case::output]==1&&c.m.cells[Case::output+0x24]==0&&c.calls.size()==3,"non-sentinel route owns scalar geometry with no rotation callback");}
 for(bool model:{false,true}){Case c(trace);if(model)c.model_result=0;else c.header_result=0;c.run();c.normal();check(c.m.cells[Case::output]==0&&c.m.peek(Case::output+0x58)==0,"actual missing model/header returns initialized unavailable bounds");}
 {Case c(trace);c.m.put(c.s+12,Case::bones);c.run();c.normal();check(c.m.reads[Case::object+0x11C]==0,"nonnull actual bone formal bypasses lazy property pointer read");}
 for(bool index:{false,true}){Case c(trace);if(index)c.m.put(Case::object+0x200,2);else c.m.put(c.s+8,2);c.run();c.normal();check(c.m.cells[Case::output]==0,"each real signed count comparison may return unavailable prefix");}
}
void cold(bool trace){
 for(bool bone:{false,true})for(bool shared:{false,true})for(bool skip_shared:{false,true}){
  Case c(trace);const U guard=bone?0x424B1C8Cu:0x424F46DCu;c.m.put(guard,1);c.m.put(0x424B1C50,shared?1:0);if(!bone)c.m.put(c.s+12,Case::bones);if(skip_shared)c.skip_headers.insert(0x424B1C50);c.run();c.normal();check(c.m.cells[Case::output]==1&&c.m.peek(guard)==0,"cold property source completes actual outer guard publication");check(c.m.peek(bone?0x424F4AA8u:0x424F4ABCu)==(bone?0x11Cu:0x200u),"actual property source publishes correct cache including physical plus1C");check(std::count(c.calls.begin(),c.calls.end(),0x412F77D0u)+std::count(c.calls.begin(),c.calls.end(),0x412F7831u)==(shared&&!skip_shared?1:0),"only actual shared initializer registers property cleanup");
 }
 for(bool bone:{false,true}){Case c(trace);const U guard=bone?0x424B1C8Cu:0x424F46DCu;c.m.put(guard,1);if(!bone)c.m.put(c.s+12,Case::bones);c.skip_headers.insert(guard);c.run();c.normal();check(c.m.peek(guard)==0&&c.m.cells[Case::output]==1,"outer header zero skips initialization using current cache");}
 {Case c(trace);c.m.put(0x424F4AA8,0);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Formatter)c.store(e,0x424F4AA8,0x11C);};c.run();c.normal();check(c.formatter_count==1&&c.m.cells[Case::output]==1,"full diagnostic route reloads cache after actual formatter mutation");check(c.diagnostics==std::vector<std::array<std::string,4>>{{"%s %s %s is 0\n","m_BoneAccessor","DT_BaseAnimating","m_nForceBone"}},"formatter owns four actual full decoded argument strings");}
}
void guards_and_failures(bool trace){
 for(bool bone:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);const U guard=bone?0x424B1C8Cu:0x424F46DCu,cache=bone?0x424F4AA8u:0x424F4ABCu;c.m.put(guard,1);if(!bone)c.m.put(c.s+12,Case::bones);c.seed(bone?raw:0x100,bone?0x200:raw);c.throw_site=bone?0x412F7780u:0x412F76BCu;const U old=c.m.peek(cache);rejected([&]{c.run();},"property ordinary guard or actual footer failure remains explicit");const bool supported=raw<=0x12000u||raw>=0xFFFFFF00u;check(c.m.peek(cache)==(supported?(bone?raw+0x1C:raw):old),"exact supported raw offset domain precedes cache plus1C/publication");check(c.m.cells.contains(0x42500800)==supported,"only supported property offset reaches actual native footer");}
 {Case c(trace);c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"PEB ordinary guard rejects after real virtual prefix");check(c.operands.sites.empty()&&c.calls.size()==2,"PEB failure precedes modelinfo wrapper operand and virtual80");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"reached modelinfo operand is required");check(c.operands.sites==std::vector<U>{0x412F701E}&&c.calls.size()==2,"missing operand retains actual source prefix");}
 {Case c(trace);c.m.failed_address=c.frame+0xC4;c.m.prefix=2;rejected([&]{c.run();},"partial handler store before FS0 exchange");check(c.m.peek(c.frame+0xC4)==0xA5A55A70&&c.cpu.exception_chain_head()==0x12349876,"handler prefix exposes two actual bytes without installed FS0");}
 {Case c(trace);c.throw_site=0x412F7047;rejected([&]{c.run();},"actual modelinfo virtual80 failure");check(c.m.peek(0x42500800)==0x13579BDF,"native callee failure preserves actual side effect");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"failed opaque joint does not retain stale result");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::ModelInfo){c.store(e,c.frame+0xC0,0x24681357);c.store(e,c.bp-4,0x31415926);c.store(e,c.bp-8,0x27182818);c.store(e,c.bp-12,0x16180339);c.store(e,c.bp,0x12345678);}};c.run();check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.reg(R::Ebx).read()==0x31415926&&c.cpu.reg(R::Edi).read()==0x27182818&&c.cpu.reg(R::Esi).read()==0x16180339&&c.cpu.reg(R::Ebp).read()==0x12345678,"native epilogue consumes four mutable saved words and RET12");check(c.cpu.exception_chain_head()==0x24681357,"native FS0 restore consumes current saved frame word");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::ModelInfo){const auto old=e.native().storage.read_bytes(c.frame,0xD0);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,image);phase.gp[U(R::Esi)]=c.frame;phase.gp[U(R::Esp)]=e.native().call.entry_esp+8+0x20;}};c.run();c.normal();check(c.m.cells[Case::output]==1&&c.m.peek(Case::output+0x58)==Case::record,"current returned ESI/ESP independently control locals and physical calls");}
}
void live_data_and_origins(bool trace){
 {Case c(trace);c.header_result=0;c.m.missing=0x42518540;c.run();c.normal();check(c.m.reads[0x42518540]==0,"missing header never acquires unused TLS/property setup");}
 {Case c(trace);c.m.put(c.s+12,Case::bones);c.m.missing=0x424F4AA8;c.run();c.normal();check(c.m.cells[Case::output]==1,"actual nonnull bone formal skips unavailable cached bone lookup");}
 for(U radius:{0x7FC12345u,0x7F800000u}){Case c(trace);c.m.put(Case::record+0x30,radius);c.run();c.normal();check(c.m.cells[Case::output+0x24]==(radius==0x7FC12345?1u:0u),"native unordered/sentinel equality controls boxed flag and exact branch");}
 {Case c(trace);for(U n=0;n<0x60;++n)c.m.byte(0xF1000+n,0xCC);c.on_return=[&](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::ModelInfo)phase.gp[U(R::Ebx)]=0xF1000;};c.run();check(c.cpu.reg(R::Eax).read()==0xF1000&&c.cpu.reg(R::Esp).read()==c.q+12,"current returned EBX controls destination and actual return value");check(c.m.cells[0xF1000]==1&&c.m.cells[Case::output]==0&&c.m.peek(0xF1000+0x58)==Case::record,"new destination receives geometry while old initialized prefix remains");}
 {Case c(trace);c.m.put(Case::record+0x30,bits(.5f));c.m.before_read=[&](U address,U count){if(address==0x4205ABC0&&count==4){c.m.failed_address=Case::output;c.m.prefix=0;}};rejected([&]{c.run();},"final ready-byte store can fail after actual geometry");check(c.m.cells[Case::output]==0&&c.m.peek(Case::output+8)==bits(9)&&c.m.peek(Case::output+0x58)==Case::record,"ready is published last after all retained geometry and record effects");}
 {Case c(trace);for(U n=0;n<6;++n){auto& o=c.rotation.origins.result_stores[n];o.evidence_instruction=0xDEAD0000+n;o.memory_token=0xBAD00000+n;o.virtual_instruction=0x71C00000+n*0x20;o.code_selector=std::uint16_t(0x33+n);o.data_selector=std::uint16_t(0x2B+n);o.x87_opcode=std::uint16_t(0x15C+n);}constexpr std::array<U,6> sites{0x41574FE3,0x41574FF7,0x4157501B,0x4157503A,0x4157506B,0x4157508A},offsets{0x1C,0x20,0x2C,0x30,0x24,0x28};U count=0;c.backend.observer=[&](const Request& r){if(r.opcode!=Op::Fstp32)return;const U n=count++%6;check(r.origin.evidence_instruction==sites[n]&&r.origin.memory_token==c.cpu.reg(R::Esp).read()+offsets[n],"each real child store owns current ESP output cell and actual source site");check(r.origin.virtual_instruction==0x71C00000+n*0x20&&r.origin.code_selector==std::uint16_t(0x33+n)&&r.origin.data_selector==std::uint16_t(0x2B+n)&&r.origin.x87_opcode==std::uint16_t(0x15C+n),"both rotation calls preserve six separately supplied genuine origins");};c.run();c.normal();check(count==12,"both actual rotation calls reached all six child result sites");}
 for(U stack:{0x6004u,0x6008u,0x600Cu}){Case c(trace,stack);c.run();c.normal();check((c.frame&15)==0,"bounds derives actual aligned frame from incoming ESP");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::query_candidate_feedback_bounds_412f6f30_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged source boundary rejected before prologue");check(c.m.writes.empty(),"invalid source boundary has no fabricated prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed native bounds boundary cannot be reused");}
}
}
int main(){using namespace bounds_native_fixture;try{for(bool trace:{false,true}){warm(trace);cold(trace);guards_and_failures(trace);live_data_and_origins(trace);}check(coverage.size()==527,"all527 selected bounds rows reached through actual public entry");std::ofstream out("feedback-bounds-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"feedback bounds native: "<<checks<<" checks passed; "<<coverage.size()<<" of527 rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
