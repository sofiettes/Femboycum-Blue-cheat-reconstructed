#include "fc/point_scalar_loss_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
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
namespace loss_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
std::size_t checks{};std::set<U> coverage;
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
 std::vector<U> sites;std::optional<U> missing;std::function<void(U)> before;
 U instruction_operand_word(U a)override{sites.push_back(a);if(before)before(a);if(missing==a)throw Failure("missing reached loss interface/convar operand");switch(a){case 0x41371E9C:case 0x41372313:return 0x50000;case 0x413720BD:return 0x60000;case 0x413721AD:return 0x62000;default:throw Failure("unexpected loss wrapper operand");}}
};
enum class Primitive{Relation,Exit,Float,Trace,Surface};
struct Case;
struct Effects final:fc::PointScalarLossSharedNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&,U=0,U=0);
 void relation_41b70a30(const Entry& e,const View& v)override{method(Primitive::Relation,e,v);}
 void find_exit_413715b0(const Entry& e,const View& v)override{method(Primitive::Exit,e,v);}
 void float_virtual30_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Float,e,v,t,p);}
 void trace_virtual00_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Trace,e,v,t,p);}
 void surface_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Surface,e,v,t,p);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::PointScalarLossSharedNativeComponents&,fc::PointScalarLossSharedNativeOrigins);
struct Case {
 static constexpr U context=0x100000,weapon=0x110000,surface=0x120000,exit_surface=0x130000,actor=0x140000,traced_actor=0x150000,cookie=0xC37A519D,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Effects effects;Backend numeric;fc::PointScalarLossSharedNativeComponents components;fc::PointScalarLossSharedNativeOrigins origins;fc::CandidateNativeCallBoundary parent;
 U q,frame,throw_site{},last_phase{},relation_result=1,exit_result=1,surface_result=exit_surface,contents=0x0600400B,reduction=0,late_reduction=0,secondary=0x40000000,exit_index=0xFFF9;
 U reduction_table=0x52000,reduction_target=0xA030,trace_table=0x61000,trace_target=0xA000,surface_table=0x63000,surface_target=0xA014;bool trace,write_endpoint=true,write_index=true;
 std::array<U,3> endpoint{0x3F800000,0x40000000,0x40400000};std::vector<U> calls,bounds,indices;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 explicit Case(bool t=false,U top=0x6000):cpu(m,{0x1000,0x10000,"authored loss physical and redirected frames"},inputs,505),fp(fpin,505),flags(505),effects(*this),components{common,effects,operands,numeric},q(top),frame(top-0x8C),trace(t){
  m.map(0x1000,0xF000,0xA5);for(U a:{context,weapon,surface,exit_surface,actor,traced_actor})m.map(a,0x1000);m.map(0x20000,0x1000);for(U a:{0x50000u,0x51000u,0x52000u,0x53000u,0x60000u,0x61000u,0x62000u,0x63000u})m.map(a,0x1000);m.map(0x42050000,0x30000);m.map(0x42230000,0x300000);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,context);cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);m.put(q,surface);parent=cpu.begin_call(0x4136E156,5);
  m.put(0x42262700,cookie);m.put(0x200A8,0x20);m.put(context,actor);m.put(context+8,weapon);m.put(context+0x10,4);m.put(context+0x20,bits(100));m.put(context+0x90,traced_actor);m.put(context+0x38,bits(1));for(U n=0;n<3;++n)m.put(context+0x2C+n*4,bits(float(99-n)));m.put(weapon+0x100,bits(3));m.put(surface+0x58,bits(1));m.put(exit_surface+0x58,bits(1));
  m.put(0x50000,0x52000);m.put(0x52030,0xA030);m.put(0x51000,0x53000);m.put(0x53030,0xB030);m.put(0x42500A1C,0x51000);m.put(0x60000,0x61000);m.put(0x61000,0xA000);m.put(0x62000,0x63000);m.put(0x63014,0xA014);
  m.put(0x4205A518,0x3F000000);
  m.put(0x4205A534,0xC0400000);
  m.put(0x4205A554,0x3F800000);
  m.put(0x4205A5D0,0x3F800000);
  m.put(0x4205A5D4,0x00000000);
  m.put(0x4205A5D8,0x00000000);
  m.put(0x4205A5DC,0x00000000);
  m.put(0x4205A9F8,0x40000000);
  m.put(0x4205AEB0,0x40400000);
  m.put(0x4206CF04,0x42B40000);
  m.put(0x4206DB90,0x3D4CCCCD);
  m.put(0x4206DB94,0x3E23D70A);
  m.put(0x4206DB98,0x40700000);
  m.put(0x4206DB9C,0x41C00000);
  m.put(0x4206DBA0,0x3D2AAAAB);
  for(U n=0;n<4;++n){auto& o=origins.result_stores[n];o.virtual_instruction=0x71505000+n*16;o.code_selector=std::uint16_t(0x31+n);o.data_selector=std::uint16_t(0x41+n);o.x87_opcode=std::uint16_t(0x150+n);}
  numeric.observer=[this](const Request& r){if(r.opcode!=Op::Fstp32)return;constexpr std::array<U,4> sites{0x41371ECB,0x41371EFE,0x41372342,0x41372392},offsets{0x18,0x14,0x10,0xC};const auto it=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);check(it!=sites.end(),"loss FSTP belongs to one of its four native result stores");const U n=U(it-sites.begin());check(r.origin.virtual_instruction==0x71505000+n*16&&r.origin.code_selector==std::uint16_t(0x31+n)&&r.origin.data_selector==std::uint16_t(0x41+n)&&r.origin.x87_opcode==std::uint16_t(0x150+n),"four distinct genuine x87 PC/selector/opcode origins survive source preparation");check(r.origin.memory_token==cpu.reg(R::Esp).read()+offsets[n],"loss FSTP origin consumes current returned physical ESP");};flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,components,origins);else fc::apply_point_scalar_loss_41371d00_with_abi_ordinary(parent,cpu,fp,flags,components,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==q+4&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"loss restores four physical saves and RET4");check(cpu.exception_chain_head()==(last_phase?0xF0000000u+last_phase:fs),"loss has no invented FS0 frame and preserves actual returned chain head");}
 void special(bool fallback=false){m.put(surface+0x60,70);m.put(exit_surface+0x60,70);reduction=late_reduction=bits(1);if(fallback){exit_result=0;m.put(context+0x20,bits(10000));}}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);}
void Effects::method(Primitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"loss exact native boundary owns physical CALL continuation");if(c.throw_site==call.instruction){store(e,Case::context+0xF0,0x76543210);throw Failure{};}
 U eax=0xDEAD0000u|U(call.phase.ordinal),cleanup=0;std::optional<U> result;
 switch(kind){
 case Primitive::Relation:check(e.reg(R::Ecx).read()==Case::actor&&arg(e,0)==Case::traced_actor,"relation receives current native actor and traced-entity formal");eax=c.relation_result;cleanup=4;break;
 case Primitive::Exit:{check(e.reg(R::Ecx).read()==Case::context&&arg(e,0)==Case::context+0x50&&arg(e,1)==Case::context+0x38&&arg(e,2)==c.frame+0x20,"exit finder receives current context, start/direction and actual local trace pointer");c.bounds.push_back(arg(e,3));for(U n=0;n<3;++n){check(word(e.stack_bytes(arg(e,2)+0xC+n*4,4))==0,"loss zeroes exactly its local exit endpoint before native call");if(c.write_endpoint)store(e,arg(e,2)+0xC+n*4,c.endpoint[n]);}if(c.write_index){const std::array<std::uint8_t,2> b{std::uint8_t(c.exit_index),std::uint8_t(c.exit_index>>8)};e.native().storage.write_bytes(arg(e,2)+0x40,b);}eax=c.exit_result;cleanup=16;break;}
 case Primitive::Float:{const bool secondary=e.reg(R::Ecx).read()==0x51000;check(e.reg(R::Ecx).read()==(secondary?0x51000u:0x50000u)&&table==(secondary?0x53000u:c.reduction_table)&&target==(secondary?0xB030u:c.reduction_target),"convar call keeps actual selected receiver/table/target");result=secondary?c.secondary:call.instruction==0x41371EC8?c.reduction:c.late_reduction;break;}
 case Primitive::Trace:check(e.reg(R::Ecx).read()==0x60000&&table==c.trace_table&&target==c.trace_target&&arg(e,0)==Case::context+0x50&&arg(e,1)==0x0600400B&&arg(e,2)==0&&call.return_eip==0x41372113,"contents fallback owns two-byte captured virtual0 and all three physical formals");eax=c.contents;cleanup=12;break;
 case Primitive::Surface:check(e.reg(R::Ecx).read()==0x62000&&table==c.surface_table&&target==c.surface_target&&arg(e,0)==std::bit_cast<U>(std::int32_t(std::bit_cast<std::int16_t>(std::uint16_t(c.exit_index))))&&call.return_eip==0x413721E2,"surface call sign-extends the actual supplied WORD and retains three-byte CALL");c.indices.push_back(arg(e,0));eax=c.surface_result;cleanup=4;break;
 }
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4+cleanup;returned.gp[U(R::Eax)]=eax;returned.fs=0xF0000000u+U(call.phase.ordinal);returned.site=call.instruction;
 FpPhase numerical=c.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numerical,*result);if(c.on_return)c.on_return(kind,e,returned,numerical);returned.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));c.last_phase=U(call.phase.ordinal);
}
}
#define FC_SCALAR_LOSS_SHARED_NATIVE_TRACE(va,cpu,fp,flags) do{::loss_shared_fixture::coverage.insert(va);if(::loss_shared_fixture::observer)::loss_shared_fixture::observer(va,cpu,fp,flags);}while(false)
#define apply_point_scalar_loss_41371d00_with_abi_ordinary loss_shared_trace_entry
#include "../src/point_scalar_loss_shared_native.cpp"
#undef apply_point_scalar_loss_41371d00_with_abi_ordinary
#undef FC_SCALAR_LOSS_SHARED_NATIVE_TRACE
namespace loss_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::PointScalarLossSharedNativeComponents& c,fc::PointScalarLossSharedNativeOrigins origins){fc::loss_shared_trace_entry(call,cpu,fp,flags,c,origins);}
void warm(bool trace){Case c(trace);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==1&&c.m.peek(Case::context+0x20)==0x429F5555,"source loss produces literal native success and independent binary32 result");check(c.m.peek(Case::context+0x10)==3&&c.m.peek(Case::context+0x2C)==bits(1)&&c.m.peek(Case::context+0x30)==bits(2)&&c.m.peek(Case::context+0x34)==bits(3),"successful source publishes endpoint and decrements native pass count");}
void materials_and_limits(bool trace){
 for(U material=70;material<90;++material){Case c(trace);c.m.put(Case::surface+0x60,material);c.m.put(Case::exit_surface+0x60,material);c.run();c.normal();const U expected=material==71||material==89?0x42BB1C72u:material==85||material==87?0x42A51C72u:material==76?0x42A3AAABu:0x429F5555u;check(c.m.peek(Case::context+0x20)==expected&&c.cpu.reg(R::Eax).read()==1,"all twenty actual jump-table slots retain independent material-specific binary32 results");}
 for(U material:{0u,69u,90u,0xFFFFu}){Case c(trace);c.m.put(Case::surface+0x60,material);c.m.put(Case::exit_surface+0x60,material);c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x429F5555&&c.cpu.reg(R::Eax).read()==(material==0xFFFF?0xFF01u:1u),"unsigned table guard and full native result retain high material byte");}
 {Case c(trace);c.special();c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x42A3AAAB&&c.bounds==std::vector<U>{0x427CAA71},"both real relation/convar stages select the actual secondary-material result");check(c.operands.sites==std::vector<U>{0x41371E9C,0x413721AD,0x41372313},"surviving convar/surface operands are acquired lazily in source order");}
 for(U flags:{8u,0xFFFFFFFFu}){Case c(trace);c.m.put(Case::context+0x74,flags);c.m.put(Case::surface+0x58,bits(1000));c.m.put(Case::exit_surface+0x58,bits(1000));c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x429F5555,"actual contents mask bypasses the supplied surface modifiers");}
 {Case c(trace);c.m.put(Case::context+0x86,0xABCD0080);c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x429F5555,"native WORD86 mask consumes only its actual low sixteen bits");}
 for(U penetration:{0u,0x80000000u,0xBF800000u,0xFF800000u}){Case c(trace);c.m.put(Case::weapon+0x100,penetration);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.calls.empty()&&c.m.peek(Case::context+0x20)==bits(100),"ordered nonpositive penetration takes the actual source false corridor");check(c.flags.read(0x8D5)==0,"physical ADD ESP78 after the cookie owns final integer conditions");}
 for(U count:{0u,0x80000000u,0xFFFFFFFFu}){Case c(trace);c.m.put(Case::context+0x10,count);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.calls.empty(),"signed nonpositive pass count returns before all native algorithms");}
 {Case c(trace);c.m.put(c.q,0);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.calls.empty(),"actual initial-surface formal zero follows the native early return");}
 for(U requested:{0x42A93FFFu,0x42A94000u,0x42A94001u}){Case c(trace);c.m.put(Case::weapon+0x100,0x7F800000);c.m.put(Case::context+0x24,requested);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==U(requested!=0x42A94001)&&c.bounds.size()==U(requested!=0x42A94001),"native derived bound uses the inclusive binary32 three-unit threshold");if(requested==0x42A94000)check(c.bounds[0]==bits(3),"exact bound3 reaches the actual exit formal");}
 {Case c(trace);c.exit_result=0;c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.calls==std::vector<U>{0x41372029},"false exit below90 does not acquire contents or surface dependencies");}
 for(U contents:{0u,0x0600400Bu}){Case c(trace);c.exit_result=0;c.contents=contents;c.m.put(Case::context+0x20,bits(10000));c.run();c.normal();check((c.cpu.reg(R::Eax).read()&255)==U(contents!=0)&&c.bounds==std::vector<U>{bits(90)},"false exit with capped90 bound enters only its actual contents fallback");check(c.operands.sites==(contents?std::vector<U>{0x413720BD,0x413721AD}:std::vector<U>{0x413720BD}),"contents result controls lazy surface-interface acquisition");}
 for(U value:{0u,0x80000000u,0x7FC12345u}){Case c(trace);c.special();c.reduction=c.late_reduction=value;c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x429F5555&&c.calls.size()==6,"zero or unordered convar ST0 follows generic material source without secondary calls");}
 for(bool late:{false,true})for(U value:{0u,0x7FC12345u}){Case c(trace);c.special();if(late)c.reduction=0;c.secondary=value;c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.m.peek(Case::context+0x20)==bits(100),"zero or unordered secondary convar rejects at the reached initial/late stage");}
 for(bool late:{false,true}){Case c(trace);c.special();if(late)c.reduction=0;c.m.put(0x42500A1C,0);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0,"actual null secondary convar is rejected without a guessed result");}
 {Case c(trace);c.m.put(Case::context,0);c.m.put(Case::surface+0x60,70);c.run();c.normal();check(c.calls==std::vector<U>{0x41372029,0x413721DF},"null source actor skips both relation and convar algorithms");}
 {Case c(trace);c.m.put(Case::surface+0x60,70);c.relation_result=0xFFFF0000;c.run();c.normal();check(c.common.count==1&&c.calls.size()==4,"false relation AL skips initial convar even with nonzero returned high bits");}
 {Case c(trace);c.surface_result=0;c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.m.peek(Case::context+0x20)==bits(100),"null current surface result rejects before final scalar stores");}
 for(U damage:{0x3F800000u,0x7FC12345u}){Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Surface)store(e,Case::context+0x20,damage);};c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0&&c.m.peek(Case::context+0x10)==4&&c.m.peek(Case::context+0x2C)==bits(99),"ordered-below-one or unordered final value rejects before endpoint/pass publication");check(c.m.peek(Case::context+0x20)!=bits(100),"source final scalar store occurs before its actual rejection branch");}
}
void current_state_and_aliases(bool trace){
 for(U index:{0xFFF9u,0xA5A5u}){Case c(trace);c.write_index=false;c.exit_index=index;if(index==0xFFF9)c.m.put(c.frame+0x60,0xABCDFFF9);c.inputs.missing_stack=c.frame+0x62;c.run();c.normal();check(c.indices==std::vector<U>{std::bit_cast<U>(std::int32_t(std::bit_cast<std::int16_t>(std::uint16_t(index))))},"otherwise uninitialized exit-index WORD consumes only supplied actual bytes and sign-extends them");}
 {Case c(trace);c.write_index=false;c.m.missing=c.frame+0x60;rejected([&]{c.run();},"unavailable native exit-index WORD fails at its actual MOVSX");check(c.calls==std::vector<U>{0x41372029}&&c.m.peek(Case::context+0x20)==bits(100),"missing index retains only the actual exit prefix before surface entry");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Exit)return;const auto b=e.native().storage.read_bytes(Case::context,0x100);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(Case::context+0x400,image);phase.gp[U(R::Esi)]=Case::context+0x400;};c.run();c.normal();check(c.m.peek(Case::context+0x20)==bits(100)&&c.m.peek(Case::context+0x420)==0x429F5555&&c.m.peek(Case::context+0x410)==3,"actual returned ESI redirects all current-context scalar/endpoint/pass stores");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Exit)return;const auto b=e.native().storage.read_bytes(c.frame,0x90);const std::vector<std::uint8_t> image(b.begin(),b.end());e.native().storage.write_bytes(0x7000,image);store(e,0x7074,Case::cookie^0x7000);c.frame=0x7000;phase.gp[U(R::Esp)]=c.frame;};c.run();check(c.cpu.reg(R::Esp).read()==0x7090&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Eax).read()==1,"actual exit-returned ESP owns every later local, saved cookie, physical POP and RET4");check(c.m.peek(Case::context+0x20)==0x429F5555,"redirected physical frame retains source-established endpoint and numerical inputs");}
 {Case c(trace);c.special();c.on_return=[](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Float){phase.gp[U(R::Ebx)]=0xABCDEF80;}};c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0xABCDEF01,"success writes only native BL before copying the full current EBX result into EAX");}
 {Case c(trace);c.on_return=[](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Surface)phase.gp[U(R::Ebx)].reset();};c.run();c.normal();check(c.cpu.reg(R::Eax).read()==1,"native MOVZX defines its whole destination before consuming unavailable returned EBX");}
 {Case c(trace);c.special();c.on_return=[](Primitive p,const Entry&,Phase&,FpPhase& phase){if(p==Primitive::Float)put(phase,{Field::Mxcsr,0},0x3F80);};c.run();c.normal();const auto csr=c.fp.read_field({Field::Mxcsr,0},0,4);check((word({csr.bytes.data(),4})&0x6000)==0x2000,"source arithmetic preserves actual returned FP controls through subsequent native calls");}
 {Case c(trace);c.special(true);c.trace_table=c.frame-16;c.trace_target=0x11223344;c.m.put(0x60000,c.trace_table);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Exit)store(e,c.frame-16,c.trace_target);if(p==Primitive::Trace)check(c.m.peek(c.frame-16)==0x41372113,"two-byte contents CALL overwrites its aliased target only after capture");};c.run();c.normal();}
 {Case c(trace);c.surface_table=c.frame-8-0x14;c.surface_target=0x22334455;c.m.put(0x62000,c.surface_table);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Exit)store(e,c.frame-8,c.surface_target);if(p==Primitive::Surface)check(c.m.peek(c.frame-8)==0x413721E2,"surface CALL captures target before overwriting the same physical cell");};c.run();c.normal();}
 {Case c(trace);c.special();c.reduction_table=c.frame-4-0x30;c.reduction_target=0x33445566;c.m.put(0x50000,c.reduction_table);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Relation)store(e,c.frame-4,c.reduction_target);if(p==Primitive::Float&&e.reg(R::Ecx).read()==0x50000)check(c.m.peek(c.frame-4)==e.native().call.return_eip,"convar target is captured before its own physical return-word overwrite");};c.run();c.normal();}
 for(bool matching:{false,true}){Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p!=Primitive::Surface)return;store(e,0x42262700,Case::cookie^1);if(matching)store(e,c.frame+0x74,(Case::cookie^1)^c.frame);};if(matching){c.run();c.normal();}else{rejected([&]{c.run();},"source cookie consumes the current global after native mutation");check(c.cpu.reg(R::Esp).read()==c.frame-4&&c.m.peek(c.frame-4)==0x41371FEC&&c.m.peek(Case::context+0x10)==3,"cookie failure retains its real nested CALL and all completed loss publications before POPs");}}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();check(c.m.peek(Case::context+0x20)==0x429F5555,"unaligned native0x78 frame works at all sixteen physical caller residues");}
}
void word_conditions_and_origins(){
 {Case c(true);c.m.put(Case::surface+0x60,0xFF55);c.m.put(Case::exit_surface+0x60,0x55);bool seen{};observer=[&](U site,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState& flags){if(site==0x413723B9){seen=true;check(flags.read(0x8D5)==0x84,"native CMP DI,BX uses sixteen-bit sign/parity rather than a widened DWORD comparison");}if(site==0x41371FEC)check(flags.read(0x8D5)==0x44,"real cookie CMP/JNE/RET establishes flags before the loss epilogue ADD");};c.run();observer={};c.normal();check(seen&&c.m.peek(Case::context+0x20)==0x429F5555,"word material condition follows its actual nonmatching branch");}
 {Case c(true);c.m.put(Case::surface+0x60,85);c.m.put(Case::exit_surface+0x60,85);c.on_return=[](Primitive p,const Entry&,Phase& out,FpPhase&){if(p==Primitive::Surface)out.gp[U(R::Edi)]=0x12340055;};bool seen{};observer=[&](U site,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState& flags){if(site==0x413723CA){seen=true;check(flags.read(0x8D5)==0x44,"CMP AX55 consumes only the low actual WORD even when returned EDI carries upper bits");}};c.run();observer={};c.normal();check(seen&&c.m.peek(Case::context+0x20)==0x42A51C72,"partial-width material comparisons preserve the literal special-material result");}
 {Case c;c.special();c.run();c.normal();check(std::count_if(c.numeric.requests.begin(),c.numeric.requests.end(),[](const Request& r){return r.opcode==Op::Fstp32;})==4,"all four actual FSTP requests carry their independently checked genuine origins");for(auto field:{Field::X87InstructionPointer,Field::X87DataPointer,Field::X87InstructionSelector,Field::X87DataSelector,Field::X87Opcode})rejected([&]{(void)c.fp.read_field({field,0},0,width({field,0}));},"unproved native x87 environment policy stays unbound despite supplied instruction metadata");}
 {Case c;c.m.put(Case::weapon+0x100,0x7FC12345);c.endpoint={0,0,0};c.run();c.normal();check(c.cpu.reg(R::Eax).read()==1&&c.m.peek(Case::context+0x20)==bits(84),"unordered penetration passes actual JAE and later native MAXSS selects literal zero");}
}
void guards_and_failures(bool trace){
 for(U stage=1;stage<=4;++stage){Case c(trace);c.special(true);c.common.before=[&](U n){if(n==stage)c.m.put(0x200A8,0x21);};rejected([&]{c.run();},"reached loss PEB guard rejects only its actual unsupported successor");check(c.common.count==stage&&c.m.peek(c.frame+0x1C)==0x20&&c.flags.read(0x8D5)==0x95&&c.cpu.reg(R::Esp).read()==c.frame,"PEB rejection retains completed checksum storage, current frame and comparison flags");check(c.operands.sites.size()==stage-1,"failed PEB prefix acquires no later convar/interface operand");}
 for(U cell:{0x41371E9Cu,0x413720BDu,0x413721ADu,0x41372313u}){Case c(trace);c.special(true);c.operands.missing=cell;rejected([&]{c.run();},"unavailable reached loss operand has no static-image fallback");check(c.operands.sites.back()==cell&&c.m.peek(Case::context+0x20)==bits(10000),"missing wrapper operand retains prior native effects and precedes final scalar publication");}
 for(U site:{0x41371DFDu,0x41371EC8u,0x41371EFBu,0x41372029u,0x41372111u,0x413721DFu,0x41372272u,0x4137233Fu,0x4137237Fu}){Case c(trace);c.special(true);c.throw_site=site;rejected([&]{c.run();},"exact native loss dependency failure propagates at its real boundary");check(c.calls.back()==site&&c.m.peek(Case::context+0xF0)==0x76543210&&c.m.peek(Case::context+0x10)==4,"failed native dependency exposes only its completed mutation/prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed native loss joint poisons unresolved GP");rejected([&]{(void)c.fp.read_field({Field::XmmRegister,0},0,4);},"failed native loss joint poisons matching FP");rejected([&]{(void)c.flags.read(1);},"failed native loss joint poisons matching conditions");}
 constexpr std::array<U,4> offsets{0x18,0x14,0x10,0xC},sites{0x41371EC8,0x41371EFB,0x4137233F,0x4137237F};
 for(U which=0;which<4;++which)for(U prefix=0;prefix<4;++prefix){Case c(trace);c.special();c.m.failed=c.frame+offsets[which];c.m.prefix=prefix;rejected([&]{c.run();},"partial loss FSTP write fails before numerical transaction commit");const auto expected=bytes(bits(which%2?2.f:1.f));for(U n=0;n<4;++n)check(c.m.raw(c.frame+offsets[which]+n,1)[0]==(n<prefix?expected[n]:0xA5),"each genuine FSTP exposes exactly its directional write prefix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800&&c.calls.back()==sites[which],"failed store retains actual returned ST0/TOP and its exact native phase");check(c.m.peek(Case::context+0x20)==bits(100),"FSTP failure precedes final loss publication");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=Case::context+0x20;c.m.prefix=prefix;rejected([&]{c.run();},"partial final scalar store retains its committed native prefix");const auto wanted=bytes(0x429F5555),old=bytes(bits(100));for(U n=0;n<4;++n)check(c.m.raw(Case::context+0x20+n,1)[0]==(n<prefix?wanted[n]:old[n]),"scalar result exposes only bytes written before failure");check(c.m.peek(Case::context+0x2C)==bits(99)&&c.m.peek(Case::context+0x10)==4,"partial scalar store precedes endpoint and pass-count publication");}
 {Case c(trace);c.m.failed=Case::context+0x2C;c.m.prefix=7;rejected([&]{c.run();},"partial endpoint pair store fails before native pass decrement");check(c.m.peek(Case::context+0x20)==0x429F5555&&c.m.peek(Case::context+0x2C)==bits(1)&&c.m.peek(Case::context+0x30)==bits(32)&&c.m.peek(Case::context+0x34)==bits(97)&&c.m.peek(Case::context+0x10)==4,"endpoint publication retains scalar plus its exact seven-byte pair prefix");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0x74;c.m.prefix=prefix;rejected([&]{c.run();},"partial cookie initialization retains its physical store prefix");const auto wanted=bytes(Case::cookie^c.frame);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0x74+n,1)[0]==(n<prefix?wanted[n]:0xA5),"saved cookie exposes exactly its committed bytes");check(c.calls.empty()&&c.m.peek(Case::context+0x20)==bits(100),"cookie-store failure precedes numerical/context work and native effects");}
 {Case c(trace);c.m.put(c.q-4,0xBADD0000);rejected([&]{c.run();},"physical RET mismatch fails only after native publications and POPs");check(c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.m.peek(Case::context+0x10)==3,"closed return mismatch preserves completed loss and restored physical saves");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::apply_point_scalar_loss_41371d00_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components,c.origins);},"forged loss boundary rejects before prologue");check(c.m.writes.empty(),"invalid source boundary writes no native frame prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed loss boundary cannot be reused");}
}
}
int main(){try{for(bool trace:{false,true}){loss_shared_fixture::warm(trace);loss_shared_fixture::materials_and_limits(trace);loss_shared_fixture::current_state_and_aliases(trace);loss_shared_fixture::guards_and_failures(trace);}loss_shared_fixture::word_conditions_and_origins();loss_shared_fixture::check(loss_shared_fixture::coverage.size()==505,"all505 selected loss rows execute through the actual public entry");std::ofstream receipt("scalar-loss-shared-coverage.txt");for(auto a:loss_shared_fixture::coverage)receipt<<std::hex<<a<<'\n';std::cout<<"shared loss: "<<loss_shared_fixture::checks<<" checks passed; "<<loss_shared_fixture::coverage.size()<<" of505 rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared loss: "<<e.what()<<" after "<<loss_shared_fixture::checks<<" checks\n";return 1;}}
