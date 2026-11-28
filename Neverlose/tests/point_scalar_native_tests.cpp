#include "fc/point_scalar_native.hpp"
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
namespace scalar_native_fixture {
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
struct Operands final:fc::WrapperInstructionOperands {
 std::vector<U> sites;bool missing{};
 U instruction_operand_word(U a)override{sites.push_back(a);check(a==0x4136E2F3||a==0x4136EC55,"only two reached scalar wrapper operands");if(missing)throw Failure{};return a==0x4136E2F3?0x210000:0x220000;}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
enum class Primitive{Primary,Without,Gate,Loss,Factor,Pow,Actor,Surface,Trace,Formatter,Header,Footer,Atexit,Armor};
struct Case;
struct Effects final:fc::PointScalarNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}
 void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void trace_primary_4136ffa0(const Entry& e,const View& v)override{method(Primitive::Primary,e,v);}
 void trace_without_target_4136f1d0(const Entry& e,const View& v)override{method(Primitive::Without,e,v);}
 void target_gate_413724b0(const Entry& e,const View& v)override{method(Primitive::Gate,e,v);}
 void loss_41371d00(const Entry& e,const View& v)override{method(Primitive::Loss,e,v);}
 void factor_41370710(const Entry& e,const View& v)override{method(Primitive::Factor,e,v);}
 void pow_42032780(const Entry& e,const View& v)override{method(Primitive::Pow,e,v);}
 void actor_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Actor,e,v,t,p);}
 void surface_virtual14_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Surface,e,v,t,p);}
 void trace_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Trace,e,v,t,p);}
 void diagnostic_formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
 void actor_virtual24_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Armor,e,v,t,p);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::PointScalarNativeComponents&,fc::PointScalarNativeOrigins);
struct Case {
 static constexpr U context=0x80000,actor=0x90000,data=0xA0000,filter=0xB0000,surface=0xC0000,entry_fs=0x12349876;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Operands operands;Data tls;Backend backend;Effects effects;fc::PointScalarNativeComponents components;fc::PointScalarNativeOrigins origins;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame;bool trace;U gates{},primaries{},surfaces{},losses{},actor_calls{},ray_calls{},formatters{},throw_site{},last_phase{};
 U hit{},gate_result{1},loss_result{},surface_result{surface},pow_result{0x3F800000},factor_result{0x3F000000},actor_index{1},fraction{0x3F000000},ray_fraction{0x3E800000},raw_bounds{0x200},raw_origin{0x300},actor_table{0x240000},actor_target{0x240128};
 std::vector<U> calls;std::set<U> skip_headers;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored scalar physical stack"},input,978),fp(fpin,978),flags(978),effects(*this),components{common,tls,effects,effects,effects,operands,backend},q(top),bp(top-8),frame(((top-20)&~15u)-0x220),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,context);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(0x413FDCD8,5);
  for(U a=q-0x1800;a<q-4;++a)m.byte(a,0xA5);m.put(q,filter);for(U n=1;n<5;++n)m.put(q+n*4,0x3F000000+n);
  for(U a=context-0x100;a<context+0x100;++a)m.byte(a,0);for(U a=actor;a<actor+0x500;++a)m.byte(a,0);for(U a=data;a<data+0x180;++a)m.byte(a,0);for(U a=surface;a<surface+0x80;++a)m.byte(a,0);
  m.put(context+8,data);m.put(context+0x24,bits(1));m.put(context+0x18,0x01000001);m.put(context+0x38,bits(1));m.put(context+0x70,fraction);m.put(context+0x50,bits(10));m.put(context+0x54,0);m.put(context+0x58,0);
  m.put(data+0xF0,100);m.put(data+0xF4,bits(1));m.put(data+0xF8,bits(1));m.put(data+0x10C,bits(100));m.put(data+0x110,bits(1));m.put(data+0x100,bits(1));m.put(surface+0x58,bits(1));
  m.put(actor,0x230000);m.put(0x230024,0x230124);m.put(actor+8,0x240000);m.put(0x240024,0x240124);m.put(0x240028,0x240128);m.put(0x4223CA04,0x250000);m.put(0x250018,64);
  m.put(0x210000,0x211000);m.put(0x211014,0x211114);m.put(0x220000,0x221000);m.put(0x22100C,0x22110C);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424FDDA0,0);m.put(0x425006E8,raw_bounds);m.put(0x424FD7AC,0);m.put(0x424F4B24,raw_origin);m.put(0x424B1C50,0);m.put(0x42500A0C,0);m.put(0x42500A14,0x400);m.put(0x42500A24,0);m.put(0x42500A20,0x404);seed();
  for(const auto row:std::array<std::pair<U,U>,12>{{{0x4205A518,0x3F000000},{0x4205A530,0xBF000000},{0x4205A534,0xC0400000},{0x4205A554,0x3F800000},{0x4205A580,0x40800000},{0x4205A5C4,0},{0x4205ABC0,0xBF800000},{0x4206CDBC,0x3DCCCCCD},{0x4206CDF8,0x42700000},{0x4206DB38,0x42200000},{0x4206DB50,0x3B03126F},{0x4206DB54,0x453B8000}}})m.put(row.first,row.second);
  for(U n=0;n<4;++n){m.put(0x4205A520+n*4,n<2?0x3F000000:0);m.put(0x4205A560+n*4,0x80000000);m.put(0x4205A5D0+n*4,n==0?0x3F800000:0);m.put(0x4206DB40+n*4,n<2?0x42200000:0);}
  for(U n=0;n<5;++n){auto& o=origins.memory_instructions[n];o.virtual_instruction=0x73700000+n*0x20;o.code_selector=std::uint16_t(0x33+n);o.data_selector=std::uint16_t(0x2B+n);o.x87_opcode=std::uint16_t(0x15D+n);}
  origins.adjustment_result_load.virtual_instruction=0x73800000;origins.adjustment_result_load.code_selector=std::uint16_t{0x43};origins.adjustment_result_load.data_selector=std::uint16_t{0x3B};origins.adjustment_result_load.x87_opcode=std::uint16_t{0x16D};
  backend.observer=[&](const Request& r){if(r.opcode!=Op::Fld32&&r.opcode!=Op::Fstp32)return;constexpr std::array<U,5> sites{0x4136E1CC,0x4136F03C,0x4136F0F5,0x4136F131,0x4136F15B},offsets{0x140,0x14C,0x148,0x144,0x13C};const auto it=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);if(it==sites.end()){check(r.origin.evidence_instruction==0x4137118C&&r.origin.virtual_instruction==0x73800000u&&r.origin.memory_token==cpu.reg(R::Esi).read()+0xAC,"real adjustment final FLD keeps distinct child PC/current child frame");check(r.origin.code_selector==std::uint16_t{0x43}&&r.origin.data_selector==std::uint16_t{0x3B}&&r.origin.x87_opcode==std::uint16_t{0x16D},"child adjustment metadata never reuses scalar origins");return;}const U n=U(it-sites.begin());check(r.origin.virtual_instruction==0x73700000+n*0x20&&r.origin.memory_token==cpu.reg(R::Esi).read()+offsets[n],"five scalar FP origins retain unique genuine PC/current ESI destination");check(r.origin.code_selector==std::uint16_t(0x33+n)&&r.origin.data_selector==std::uint16_t(0x2B+n)&&r.origin.x87_opcode==std::uint16_t(0x15D+n),"five source selectors/opcodes remain independent");};
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void seed(){m.put(0x424F4B04,0xD0000);m.put(0x424F4B08,0xD002C);m.put(0x424F4B0C,0xD002C);for(U n=0;n<44;++n)m.byte(0xD0000+n,0);m.put(0xD0000,0x66A47C54);m.put(0xD0010,0xD1000);m.put(0xD0014,0xD1010);m.put(0xD001C,0xD9000);m.put(0xD0020,0xD9000);m.put(0xD1000,0x9E175FDD);m.put(0xD1004,0xD2000);m.put(0xD202C,raw_bounds);m.put(0xD1008,0xA07B2CB7);m.put(0xD100C,0xD2100);m.put(0xD212C,raw_origin);}
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 double arg64(const Entry& e,U n){return std::bit_cast<double>(W(arg(e,n))|(W(arg(e,n+1))<<32));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void alternate(float x=50,float y=0,float z=0){m.byte(context+0x1B,0);m.put(context+4,actor);for(U n=0;n<3;++n){m.put(actor+raw_bounds+8+n*4,0);m.put(actor+raw_bounds+0x14+n*4,0);}m.put(actor+raw_origin,bits(x));m.put(actor+raw_origin+4,bits(y));m.put(actor+raw_origin+8,bits(z));}
 void run(){if(trace)traced(parent,cpu,fp,flags,components,origins);else fc::calculate_point_scalar_4136df20_with_abi_ordinary(parent,cpu,fp,flags,components,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==q+20,"scalar physically owns RET20");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"four physical saved registers restored");check(cpu.exception_chain_head()==entry_fs,"scalar restores actual saved FS0");}
 U result(){const auto sw=fp.read_field({Field::X87StatusWord,0},0,2);const U top=((U(sw.bytes[0])|(U(sw.bytes[1])<<8))>>11)&7;const auto raw=fp.read_field({Field::X87PhysicalRegister,std::uint8_t(top)},0,10);const U exponent=U(raw.bytes[8])|(U(raw.bytes[9]&127)<<8);W sig=0;for(U n=0;n<8;++n)sig|=W(raw.bytes[n])<<(n*8);if(!exponent)return U(raw.bytes[9]&0x80)<<24;return (U(raw.bytes[9]&0x80)<<24)|((exponent-16383+127)<<23)|U((sig>>40)&0x7FFFFF);}
};
void Effects::method(Primitive p,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"scalar primitive receives exact physical CALL word");U cleanup=0;std::optional<U> eax,result;
 switch(p){
  case Primitive::Primary:case Primitive::Without:{const bool primary=p==Primitive::Primary;if(primary)++c.primaries;check(c.arg(e,0)==Case::context+0x2C&&c.arg(e,4)==Case::context+0x44,"five physical trace pointers preserve actual context aliases");check(c.arg(e,2)==(c.m.cells[Case::context+0x1B]?0x0600400Bu:0x4600400Bu)&&c.arg(e,3)==Case::filter,"current exact mask/filter arguments");c.store(e,Case::context+0x90,c.hit);c.store(e,Case::context+0x70,c.fraction);break;}
  case Primitive::Gate:++c.gates;check(e.reg(R::Ecx).read()==Case::context&&c.arg(e,0)==c.frame+0x160&&c.arg(e,1)==c.frame+0x194,"gate actual mutable saved-origin/end pointers");for(U n=0;n<4;++n)check(c.arg(e,4+n)==c.m.peek(c.q+4+n*4),"target four raw formal words copied unchanged");eax=c.gate_result;cleanup=32;break;
  case Primitive::Loss:++c.losses;check(e.reg(R::Ecx).read()==Case::context&&c.arg(e,0)==Case::surface,"loss actual context and surface pointer");eax=c.loss_result;cleanup=4;break;
  case Primitive::Factor:check(c.arg(e,0)==Case::actor&&c.arg(e,1)==c.m.peek(Case::context+0x88)&&c.arg(e,2)==bits(1),"factor receives actual three raw formals");result=c.factor_result;break;
  case Primitive::Pow:check(c.arg64(e,0)==1&&c.arg64(e,2)>=0,"pow reads separately widened physical16 bytes");result=c.pow_result;break;
  case Primitive::Actor:++c.actor_calls;check(e.reg(R::Ecx).read()==Case::actor+8&&table==c.actor_table&&target==c.actor_target&&call.return_eip==0x4136E103,"actor captures actual target before two-byte CALL");eax=c.actor_index;break;
  case Primitive::Surface:++c.surfaces;check(e.reg(R::Ecx).read()==0x210000&&table==0x211000&&target==0x211114&&c.arg(e,0)==0xFFFF8123,"surface source sign-extends current actual index WORD");eax=c.surface_result;cleanup=4;break;
  case Primitive::Trace:{++c.ray_calls;check(e.reg(R::Ecx).read()==0x220000&&table==0x221000&&target==0x22110C,"actual actor trace virtual0C captured target");check(c.arg(e,0)==c.frame+0x1A0&&c.arg(e,1)==0x4600400B&&c.arg(e,2)==Case::actor&&c.arg(e,3)==c.frame+0x10,"actor ray exact four physical formals");for(U n=0;n<0x54;++n){const std::array<std::uint8_t,1> b{std::uint8_t(n+17)};e.native().storage.write_bytes(c.arg(e,3)+n,b);}c.store(e,c.arg(e,3)+0x2C,c.ray_fraction);cleanup=16;break;}
  case Primitive::Formatter:++c.formatters;for(U n=0;n<4;++n)check(c.arg(e,n)>=c.frame+0x90&&c.arg(e,n)<=c.frame+0xD0,"formatter receives actual four distinct constructed stack buffers");c.store(e,0x425006E8,c.raw_bounds);break;
  case Primitive::Header:c.store(e,c.arg(e,0),c.skip_headers.contains(c.arg(e,0))?0:0xFFFFFFFF);break;
  case Primitive::Footer:c.store(e,c.arg(e,0),0);if(c.arg(e,0)==0x424B1C50)c.seed();break;
  case Primitive::Atexit:check(c.arg(e,0)==0x412E8B30,"actual property vector cleanup function");break;
  case Primitive::Armor:check(e.reg(R::Ecx).read()==Case::actor+8&&table==0x240000&&target==0x240124,"direct adjustment enters real armor source and captured virtual24");eax=0;break;
 }
 if(call.instruction==c.throw_site){c.store(e,Case::context+0xD0,0x76543210);throw Failure("authored actual scalar primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numeric,*result);
 if(c.on_return)c.on_return(p,e,phase,numeric);phase.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace scalar_native_fixture
#define FC_SCALAR_NATIVE_TRACE(va,cpu,fp,flags) (::scalar_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define calculate_point_scalar_4136df20_with_abi_ordinary fixture_scalar_native
#define calculate_point_scalar_4136df20_with_abi_baseline_ordinary fixture_scalar_baseline_native
#include "../src/point_scalar_native.cpp"
#undef calculate_point_scalar_4136df20_with_abi_baseline_ordinary
#undef calculate_point_scalar_4136df20_with_abi_ordinary
#undef FC_SCALAR_NATIVE_TRACE
namespace scalar_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& a,fc::CandidateNativeAbiState& b,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& d,fc::PointScalarNativeComponents& e,fc::PointScalarNativeOrigins o){fc::fixture_scalar_native(a,b,f,d,e,o);}
void warm(bool trace){
 {Case c(trace);c.run();c.normal();check(c.result()==bits(100)&&c.gates==1,"gate AL true returns current source scalar100");}
 {Case c(trace);c.m.put(Case::context+0x24,bits(101));c.run();c.normal();check(c.result()==bits(-1)&&c.calls.empty(),"minimum greater than converted scalar returns literal failure lazily");}
 {Case c(trace);c.gate_result=0;c.m.put(Case::context+0x84,0x8123);c.run();c.normal();check(c.result()==bits(-1)&&c.m.peek(Case::context+0x14)==1&&c.surfaces==1&&c.losses==1,"main attenuation appends real ring before failed loss");}
 {Case c(trace);c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.run();c.normal();check(c.result()==bits(100)&&c.actor_calls==1&&c.gates==0&&c.m.peek(Case::context+0x14)==1,"direct actor path owns index/pow/ring and x87 return");}
 {Case c(trace);c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.m.byte(Case::context+0x1A,1);c.m.byte(Case::context+0x1B,0);c.run();c.normal();check(c.result()==bits(50),"direct factor and real adjustment/armor source compute current scalar50");}
 {Case c(trace);c.m.byte(Case::context+0x1B,0);c.run();c.normal();check(std::count(c.calls.begin(),c.calls.end(),0x4136EA87u)==1,"no target alternate executes actual without-target trace source boundary");}
 for(const auto center:std::array<std::array<float,3>,5>{{{-10,0,0},{200,0,0},{50,0,0},{50,70,0},{50,0,20}}}){Case c(trace);c.alternate(center[0],center[1],center[2]);c.m.put(Case::context+0x84,0x8123);c.run();c.normal();}
 for(bool shared:{false,true})for(bool origin:{false,true}){Case c(trace);c.alternate();c.m.put(0x424FDDA0,1);if(origin)c.m.put(0x424FD7AC,1);if(shared)c.m.put(0x424B1C50,1);c.run();c.normal();check(c.m.peek(0x424FDDA0)==0&&c.m.peek(0x425006E8)==c.raw_bounds,"real cold bounds property resolves and publishes");}
 {Case c(trace);c.alternate();c.m.put(0x425006E8,0);c.run();c.normal();check(c.formatters==1,"zero cached bounds constructs full source formatter buffers");}
 for(U limit:{bits(5),bits(100)}){Case c(trace);c.gate_result=0;c.m.put(Case::context+0x28,limit);c.m.put(Case::context+0x84,0x8123);c.run();c.normal();check((c.m.peek(Case::context+0x90)==0),"source range guard consumes original trace and clears current hit on rejection");}
 for(U mode=0;mode<3;++mode){Case c(trace);c.gate_result=0;c.loss_result=1;c.m.put(Case::context+0x84,0x8123);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Loss){if(mode==0)c.store(e,Case::context+0x18,0x01000101);if(mode==1)c.store(e,Case::context+0x20,0);if(mode==2)c.gate_result=1;}};c.run();c.normal();check(c.losses==1&&c.result()==(mode==1?bits(-1):bits(100)),"successful loss chooses current stop flag, low scalar or actual next loop");}
 for(U positive:{0u,bits(1)}){Case c(trace);c.gate_result=0;c.m.put(Case::data+0x10C,bits(10000));c.m.put(Case::data+0x100,positive);c.m.put(Case::context+0x84,0x8123);c.run();c.normal();}
 {Case c(trace);c.alternate();c.ray_fraction=bits(0.01f);c.run();c.normal();for(U n=0;n<0x54;++n){if(n>=0x2C&&n<0x30)continue;check(c.m.cells.at(Case::context+0x44+n)==std::uint8_t(n+17),"actor trace source publishes every exact copied byte");}check(c.m.peek(Case::context+0x70)==c.ray_fraction,"copied actor fraction retains returned raw word");}
 {Case c(trace);c.alternate();c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);c.run();c.normal();check(c.m.peek(0x424FD7AC)==0&&c.m.peek(0x424F4B24)==c.raw_origin,"origin cold route independently enters real shared property initialization");}
}
void current_and_failures(bool trace){
 for(bool direct:{false,true})for(U raw:{0u,4u,5u,0xFFFFFFFFu,0x80000000u,0x7FFFFFFFu}){Case c(trace);c.gate_result=0;c.m.put(Case::context+0x84,0x8123);if(direct){c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);}c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Primary)c.store(e,Case::context+0x14,raw);if(p==Primitive::Pow)c.store(e,Case::context+0x14,99);};c.run();c.normal();const auto remainder=std::bit_cast<std::int32_t>(raw)%5;const U slot=Case::context+0x98+U(remainder*12);check(c.m.peek(Case::context+0x14)==raw+1&&c.m.peek(slot)==bits(10)&&c.m.peek(slot+4)==0&&c.m.peek(slot+8)==0,"signed IMUL reciprocal/mod5 uses cached counter and exact negative ring offsets");}
 for(U value:{0u,0xFFFFFFFFu,65u}){Case c(trace);c.hit=Case::actor;c.actor_index=value;c.m.put(Case::context+4,Case::actor);c.run();c.normal();check(c.gates==1&&c.result()==bits(100),"signed actor index and actual maximum reject direct path");}
 {Case c(trace);c.surface_result=0;c.gate_result=0;c.m.put(Case::context+0x84,0x8123);c.run();c.normal();check(c.losses==0&&c.result()==bits(-1),"null actual surface EAX has no synthesized loss call");}
 {Case c(trace);c.gate_result=0;c.pow_result=bits(0.25f);c.m.put(Case::context+0x24,bits(50));c.run();c.normal();check(c.surfaces==0&&c.result()==bits(-1)&&c.m.peek(Case::context+0x20)==bits(25),"attenuation store25 precedes minimum50 rejection");}
 {Case c(trace);c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.pow_result=bits(0.75f);c.run();c.normal();check(c.result()==bits(75),"direct attenuation multiplies actual narrowed pow result by current scalar");}
 for(U rc:{0u,2u}){Case c(trace);c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase& phase){if(p!=Primitive::Pow)return;put(phase,{Field::X87ControlWord,0},0x37F|(rc<<10));const U top=(get(phase,{Field::X87StatusWord,0})>>11)&7;auto& raw=phase.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];const W exact=0x8000008000000000ull;for(U n=0;n<8;++n)raw.bytes[n]=std::uint8_t(exact>>(n*8));raw.bytes[8]=0xFF;raw.bytes[9]=0x3F;};c.run();c.normal();check(c.result()==(rc?0x42C80002u:bits(100)),"genuine FSTP32 uses current x87 rounding before independent SSE multiplication");}
 {Case c(trace);c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.actor_table=c.frame-0x2C;c.actor_target=0xABCDEF12;c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Primary){c.store(e,Case::actor+8,c.actor_table);c.store(e,c.actor_table+0x28,c.actor_target);}if(p==Primitive::Actor)check(word(e.stack_bytes(c.actor_table+0x28,4))==0x4136E103,"CALL word overwrites the actual target slot after its capture");};c.run();c.normal();}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Gate){c.store(e,c.bp,0x10203040);c.store(e,c.bp-4,0x11223344);c.store(e,c.bp-8,0x55667788);c.store(e,c.bp-12,0x99AABBCC);}};c.run();check(c.cpu.reg(R::Ebp).read()==0x10203040&&c.cpu.reg(R::Ebx).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x55667788&&c.cpu.reg(R::Esi).read()==0x99AABBCC,"final four POPs consume current saved physical cells");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Primary)return;const auto old=e.native().storage.read_bytes(c.frame,0x220);const std::vector<std::uint8_t> copy(old.begin(),old.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,copy);phase.gp[U(R::Esi)]=c.frame;};c.run();c.normal();check(c.result()==bits(100),"current returned ESI redirects all frame operands and genuine x87 memory token");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Gate)for(R r:{R::Ecx,R::Edx,R::Edi})phase.gp[U(r)].reset();};c.run();c.normal();check(c.result()==bits(100),"unused returned registers remain lazy until real saved-cell POP replaces them");rejected([&]{(void)c.cpu.reg(R::Edx).read();},"unconsumed volatile EDX remains unavailable");}
 for(bool origin:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);c.alternate();if(origin){c.raw_origin=raw;c.m.put(0x424FD7AC,1);c.throw_site=0x4136EED4;}else{c.raw_bounds=raw;c.m.put(0x424FDDA0,1);c.throw_site=0x4136EDE2;}c.seed();const U cache=origin?0x424F4B24u:0x425006E8u,old=c.m.peek(cache);rejected([&]{c.run();},"exact property guard or named footer failure remains explicit");const bool accepted=raw<=0x12000u||raw>=0xFFFFFF00u;check(c.m.peek(cache)==(accepted?raw:old),"only supported property offsets publish current raw DWORD");check((c.m.cells.at(Case::context+0xD0)==0x10)==accepted,"only accepted property offset reaches footer mutation");}
 for(U guard:{0x424FDDA0u,0x424FD7ACu,0x424B1C50u}){Case c(trace);c.alternate();c.m.put(0x424FDDA0,1);c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);c.skip_headers.insert(guard);c.run();c.normal();check(c.m.peek(guard)==0,"actual header can suppress only its current cold initializer");}
 for(bool actor_trace:{false,true}){Case c(trace);if(actor_trace)c.alternate();else{c.gate_result=0;c.m.put(Case::context+0x84,0x8123);}c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"actual PEB guard rejects only its opaque continuation");check(c.operands.sites.empty()&&c.m.peek(c.frame+(actor_trace?0xD0u:0x10u))==0x20,"both guard prefixes store actual decoded20 before rejecting without interface fallback");}
 for(bool actor_trace:{false,true}){Case c(trace);if(actor_trace)c.alternate();else{c.gate_result=0;c.m.put(Case::context+0x84,0x8123);}c.operands.missing=true;rejected([&]{c.run();},"reached wrapper operand requires actual supplied runtime token");check(c.operands.sites==std::vector<U>{actor_trace?0x4136EC55u:0x4136E2F3u},"only current exact operand acquisition occurs before failure");}
 for(U site:{0x4136E09Eu,0x4136E154u,0x4136E1ABu,0x4136E325u,0x4136E36Fu,0x4136EC97u,0x4136ED43u,0x4136EDE2u,0x4136F0EDu}){Case c(trace);c.throw_site=site;c.gate_result=0;c.m.put(Case::context+0x84,0x8123);if(site==0x4136EC97||site==0x4136ED43||site==0x4136EDE2){c.alternate();if(site!=0x4136EC97)c.m.put(0x424FDDA0,1);}if(site==0x4136F0ED){c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);c.m.byte(Case::context+0x1A,1);c.m.byte(Case::context+0x1B,0);}rejected([&]{c.run();},"actual named primitive failure propagates");check(c.calls.back()==site&&c.m.peek(Case::context+0xD0)==0x76543210,"primitive failure retains exact prior checked mutation");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed physical boundary poisons uncertain CPU state");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed physical boundary poisons uncertain FP state");}
 for(U n=0;n<4;++n)for(U prefix=0;prefix<4;++prefix){Case c(trace);constexpr std::array<U,4> destinations{0x140,0x14C,0x148,0x144},sites{0x4136E1CC,0x4136F03C,0x4136F0F5,0x4136F131};if(n==0){c.gate_result=0;c.m.put(Case::context+0x84,0x8123);}else{c.hit=Case::actor;c.m.put(Case::context+4,Case::actor);if(n>=2){c.m.byte(Case::context+0x1A,1);c.m.byte(Case::context+0x1B,0);}}c.m.failed_address=c.frame+destinations[n];c.m.prefix=prefix;rejected([&]{c.run();},"partial FSTP destination write fails before x87 pop");check(c.backend.requests.back().origin.evidence_instruction==sites[n],"only reached genuine FSTP request owns partial write");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3800,"failed destination write retains returned ST0/top");}
 {Case c(trace);c.m.short_address=c.frame+0x13C;rejected([&]{c.run();},"final FLD consumes fresh actual backing after store");check(c.cpu.exception_chain_head()==Case::entry_fs&&c.cpu.reg(R::Esp).read()==c.frame,"final short FLD preserves earlier FS0 restore and active real frame");}
 {Case c(trace);c.m.short_address=c.q;rejected([&]{c.run();},"short initial formal rejects before any opaque boundary");check(c.calls.empty()&&c.m.peek(c.frame+0x208)==c.bp,"only completed physical frame prefix remains");}
 {Case c(trace);auto invalid=c.parent;++invalid.phase.ordinal;rejected([&]{fc::calculate_point_scalar_4136df20_with_abi_ordinary(invalid,c.cpu,c.fp,c.flags,c.components,c.origins);},"forged entry rejected before prologue");check(c.m.writes.empty(),"invalid source entry stores nothing");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed source CALL cannot be reused");}
}
}
int main(){using namespace scalar_native_fixture;try{for(bool trace:{false,true}){warm(trace);current_and_failures(trace);}check(coverage.size()==978,"all978 selected scalar source instructions reached");std::ofstream out("scalar-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"scalar native: "<<checks<<" checks passed; "<<coverage.size()<<" of978 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"scalar after "<<checks<<": "<<e.what()<<'\n';return 1;}}
