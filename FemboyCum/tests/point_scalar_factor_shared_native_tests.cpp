#include "fc/point_scalar_factor_shared_native.hpp"
#include "fc/candidate_resource_native.hpp"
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
namespace factor_shared_fixture {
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
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound factor byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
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
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;std::optional<U> missing;
 U instruction_operand_word(U a)override{sites.push_back(a);if(missing==a)throw Failure("missing reached factor binding");switch(a){case 0x4137080F:return 0x120000;case 0x413708A9:return 0x130000;case 0x41370991:return 0x140000;case 0x41370A26:return 0x150000;default:throw Failure("unexpected factor operand site");}}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
enum class Primitive{Integer,Float,Header,Footer,Atexit};
struct Case;
struct Effects final:fc::PointScalarFactorSharedNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}
 void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void integer_virtual34_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Integer,e,v,t,p);}
 void float_virtual30_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Float,e,v,t,p);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::PointScalarFactorSharedNativeComponents&,const fc::PointScalarFactorSharedNativeOrigins&);
struct Case {
 static constexpr U actor=0x90000,entry_fs=0x12349876,team_guard=0x424FDD98,heavy_guard=0x42500884,shared_guard=0x424B1C50;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Data data;Bindings bindings;Backend backend;Effects effects;fc::PointScalarFactorSharedNativeComponents components;fc::PointScalarFactorSharedNativeOrigins origins;fc::CandidateNativeCallBoundary parent;
 U q,bp,esp_after,fs_after=entry_fs,kind,team=3,heavy{},raw_team=0x200,raw_heavy=0x300,integer_value{},throw_site{},integer_count{},body_count{},head_count{};bool trace;
 std::vector<U> calls,receivers;std::set<U> skip_headers;
 std::map<U,std::pair<U,U>> targets{{0x110000,{0x111000,0x111134}},{0x120000,{0x121000,0x121130}},{0x130000,{0x131000,0x131130}},{0x140000,{0x141000,0x141130}},{0x150000,{0x151000,0x151130}}};
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U k=1,U top=0x6000):cpu(m,{0x1000,0x10000,"authored factor physical frame"},input,338),fp(fpin,338),flags(338),effects(*this),components{common,data,effects,effects,bindings,backend},q(top),bp(top-8),esp_after(top),kind(k),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(0x4136F0ED,5);
  for(U a=q-0x400;a<q-4;++a)m.byte(a,0xA5);m.put(q,actor);m.put(q+4,kind);m.put(q+8,bits(3));
  for(U a=actor-0x200;a<actor+0x500;++a)m.byte(a,0);m.put(actor+raw_team,team);m.byte(actor+raw_heavy,heavy);m.put(0x42500A10,0);
  for(const auto& [receiver,pair]:targets){m.put(receiver,pair.first);m.put(pair.first+(receiver==0x110000?0x34:0x30),pair.second);}
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(team_guard,0);m.put(heavy_guard,0);m.put(shared_guard,0);m.put(0x424FDDBC,raw_team);m.put(0x42500850,raw_heavy);
  seed();for(const auto& pair:std::array<std::pair<U,U>,4>{{{0x4205A554,bits(1)},{0x4205A518,bits(0.5f)},{0x4206DB58,bits(0.75f)},{0x4206DB5C,bits(1.25f)}}})m.put(pair.first,pair.second);
  std::array<fc::CandidateNativeFpInstructionOrigin*,3> all{&origins.body_result_store,&origins.head_result_store,&origins.result_load};for(U n=0;n<3;++n){all[n]->virtual_instruction=0x75200010+n*0x10;all[n]->code_selector=std::uint16_t(0x43+n*8);all[n]->data_selector=std::uint16_t(0x3B+n*8);all[n]->x87_opcode=std::uint16_t(0x15D+n*0x10);}
  backend.observer=[&](const Request& r){if(r.opcode!=Op::Fld32&&r.opcode!=Op::Fstp32)return;const U n=r.origin.evidence_instruction==0x413708DD?0:r.origin.evidence_instruction==0x41370A53?1:2;check(r.origin.evidence_instruction==(n==0?0x413708DDu:n==1?0x41370A53u:0x41370AA6u),"factor uses only its three actual x87 memory instructions");check(r.origin.virtual_instruction==0x75200010u+n*0x10&&r.origin.memory_token==cpu.reg(R::Ebp).read()-(n==0?0x30u:n==1?0x2Cu:0x28u),"three genuine factor origins retain distinct PC/current EBP token");check(r.origin.code_selector==std::uint16_t(0x43+n*8)&&r.origin.data_selector==std::uint16_t(0x3B+n*8)&&r.origin.x87_opcode==std::uint16_t(0x15D+n*0x10),"body/head/load selectors and opcodes never reuse each other");};
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 void seed(const Entry* e=nullptr){auto put=[&](U a,U value){if(e)store(*e,a,value);else m.put(a,value);};put(0x424F4B04,0xD0000);put(0x424F4B08,0xD0058);put(0x424F4B0C,0xD0058);if(!e)for(U n=0;n<88;++n)m.byte(0xD0000+n,0);
  for(U n=0;n<2;++n){const U root=0xD0000+n*44,child=0xD1000+n*0x100,meta=0xD2000+n*0x100;put(root,n?0x72822E7F:0x66A47C54);put(root+0x10,child);put(root+0x14,child+8);put(root+0x1C,0xD9000);put(root+0x20,0xD9000);put(child,n?0x358EC3AD:0x44294A51);put(child+4,meta);put(meta+0x2C,n?raw_heavy:raw_team);}}
 void set_team(U value){team=value;m.put(actor+raw_team,team);}
 void set_heavy(U value){heavy=value;m.byte(actor+raw_heavy,heavy);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components,origins);else fc::calculate_point_scalar_factor_41370710_with_abi_ordinary(parent,cpu,fp,flags,components,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==esp_after,"factor plainRET leaves its three caller-owned formals");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"factor restores four physical saved registers");check(cpu.exception_chain_head()==fs_after&&cpu.reg(R::Eax).read()==fs_after,"current saved FS0 supplies restored chain and residual EAX");}
 void result(U expected){FpPhase p;put(p,{Field::X87StatusWord,0},0);put(p,{Field::X87TagWord,0},0xFFFF);return_float(p,expected);const auto sw=fp.read_field({Field::X87StatusWord,0},0,2);const U top=((U(sw.bytes[0])|(U(sw.bytes[1])<<8))>>11)&7;const auto actual=fp.read_field({Field::X87PhysicalRegister,std::uint8_t(top)},0,10);const auto& want=p.fields[index({Field::X87PhysicalRegister,7})];check(std::equal(actual.bytes.begin(),actual.bytes.begin()+10,want.bytes.begin()),"actual source FLD returns expected raw extended ST0");}
};
void Effects::method(Primitive which,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"factor named primitive owns exact physical CALL word");std::optional<U> eax,result;
 switch(which){
 case Primitive::Integer:++c.integer_count;check(call.instruction==0x41370751&&call.return_eip==0x41370754&&e.reg(R::Ecx).read()==0x110000&&table==c.targets.at(0x110000).first&&target==c.targets.at(0x110000).second,"integer virtual34 captures actual receiver/table/target before three-byte CALL");eax=c.integer_value;break;
 case Primitive::Float:{const U receiver=e.reg(R::Ecx).read();c.receivers.push_back(receiver);check(c.targets.contains(receiver)&&table==c.targets.at(receiver).first&&target==c.targets.at(receiver).second,"float virtual30 captures current selected convar target");const bool body=call.instruction==0x413708DA;check((body||call.instruction==0x41370A50)&&call.return_eip==call.instruction+3,"float result arrives from its actual three-byte CALL");if(body)++c.body_count;else++c.head_count;result=receiver==0x120000?bits(2):receiver==0x130000?bits(3):receiver==0x140000?bits(4):bits(5);break;}
 case Primitive::Header:c.store(e,c.arg(e,0),c.skip_headers.contains(c.arg(e,0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:c.store(e,c.arg(e,0),0);if(c.arg(e,0)==Case::shared_guard)c.seed(&e);break;
 case Primitive::Atexit:check(c.arg(e,0)==0x412E8B30&&word(e.native().storage.read_bytes(0x424F4B04,4))==0&&word(e.native().storage.read_bytes(0x424F4B08,4))==0&&word(e.native().storage.read_bytes(0x424F4B0C,4))==0,"atexit observes three source-owned zero stores and actual cleanup formal");break;
 }
 if(call.instruction==c.throw_site){c.store(e,Case::actor+0x480,0x76543210);throw Failure("authored factor named primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numeric,*result);
 if(c.on_return)c.on_return(which,e,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace factor_shared_fixture
#define FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::factor_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define calculate_point_scalar_factor_41370710_with_abi_ordinary fixture_factor_shared_native
#include "../src/point_scalar_factor_shared_native.cpp"
#undef calculate_point_scalar_factor_41370710_with_abi_ordinary
#undef FC_SCALAR_FACTOR_SHARED_NATIVE_TRACE
namespace factor_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& a,fc::CandidateNativeAbiState& b,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& d,fc::PointScalarFactorSharedNativeComponents& c,const fc::PointScalarFactorSharedNativeOrigins& o){fc::fixture_factor_shared_native(a,b,f,d,c,o);}
void paths(bool trace){
 for(U team:{3u,2u})for(U kind:{0u,1u,2u,3u,4u,5u,6u,7u,8u,9u,0xFFFFFFFFu}){Case c(trace,kind);c.set_team(team);c.run();c.normal();const float body=team==3?2.0f:3.0f;const float expected=kind==1?(team==3?12.0f:15.0f):kind==3?body*1.25f:kind==6||kind==7?body*0.75f:kind>=2&&kind<=8?body:1.0f;c.result(bits(expected));check(c.receivers==(kind==1?std::vector<U>{team==3?0x120000u:0x130000u,team==3?0x140000u:0x150000u}:std::vector<U>{team==3?0x120000u:0x130000u}),"all eight table slots and unsigned out-of-range retain exact lazy CT/T bindings");}
 {Case c(trace);c.set_heavy(1);c.run();c.normal();c.result(bits(6));}
 for(U guard:{0u,1u,0x80000000u}){Case c(trace,2);c.m.put(0x42500A10,0x110000);c.integer_value=guard;c.run();c.normal();c.result(guard?0:bits(2));check(c.integer_count==1&&c.body_count==U(!guard),"optional non-head integer virtual34 consumes full EAX and can return zero before body");}
 {Case c(trace);c.m.missing=0x42500A10;c.run();c.normal();c.result(bits(12));check(c.integer_count==0,"kind1 never acquires optional non-head global");}
 for(bool heavy:{false,true})for(bool shared:{false,true}){Case c(trace);c.m.put(heavy?Case::heavy_guard:Case::team_guard,1);if(shared)c.m.put(Case::shared_guard,1);c.run();c.normal();c.result(bits(12));check(c.m.peek(heavy?0x42500850:0x424FDDBC)==(heavy?c.raw_heavy:c.raw_team),"cold cache enters real property source and publishes exact offset");}
 for(U skip:{Case::team_guard,Case::heavy_guard,Case::shared_guard}){Case c(trace);c.m.put(skip,1);if(skip==Case::shared_guard)c.m.put(Case::team_guard,1);c.skip_headers.insert(skip);c.run();c.normal();c.result(bits(12));check(std::count(c.calls.begin(),c.calls.end(),skip==Case::team_guard?0x41370B3Bu:skip==Case::heavy_guard?0x41370BEBu:0x41370C4Au)==0,"header-skip follows live guard without inventing footer");}
}
void current_and_failures(bool trace){
 {Case c(trace);c.m.put(Case::heavy_guard,1);c.on_return=[](Primitive p,const Entry&,Phase&,FpPhase& phase){if(p==Primitive::Header)for(U n=0;n<8;++n){auto& b=phase.fields[index({Field::XmmRegister,std::uint8_t(n)})];b.size=16;b.bytes.fill(0xCC);}};c.run();c.normal();c.result(bits(12));check(c.head_count==1,"heavy cold source reloads head factor from spill after volatile FP clobbers");}
 {Case c(trace);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Float&&e.native().call.instruction==0x413708DA)phase.gp[U(R::Esi)]=2;};c.run();c.normal();c.result(bits(15));check(c.receivers==std::vector<U>{0x120000,0x150000},"head selection uses current returned ESI rather than cached typed team");}
 {Case c(trace,0);c.on_return=[](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Float)for(R r:{R::Eax,R::Ecx,R::Edx})phase.gp[U(r)].reset();};c.run();c.normal();c.result(bits(1));}
 {Case c(trace);c.fs_after=0x55667788;c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Float)c.store(e,c.bp-0x18,c.fs_after);};c.run();c.normal();c.result(bits(12));}
 {Case c(trace);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Float&&e.native().call.instruction==0x413708DA)phase.gp[U(R::Ebx)]=3;};c.run();c.normal();c.result(bits(2.5f));check(c.head_count==0,"actual returned EBX selects table slot rather than original typed kind");}
 for(bool cold:{false,true}){Case c(trace);c.m.byte(0x91300,1);if(cold)c.m.put(Case::heavy_guard,1);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Float&&e.native().call.instruction==0x413708DA)phase.gp[U(R::Edi)]=0x91000;};c.run();c.normal();c.result(bits(cold?12.0f:6.0f));check(c.head_count==1,"warm heavy read uses current EDI while real cold footer reloads original actor formal");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Float&&e.native().call.instruction==0x41370A50)c.store(e,c.bp+0x10,bits(5));};c.run();c.normal();c.result(bits(20));}
 for(U residue=0;residue<16;++residue){Case c(trace,1,0x6000+residue);c.run();c.normal();c.result(bits(12));}
 for(U site:{0x413708DAu,0x41370A50u})for(U rc:{0u,2u}){Case c(trace,site==0x413708DA?2:1);c.on_return=[=](Primitive p,const Entry& e,Phase&,FpPhase& phase){if(p!=Primitive::Float||e.native().call.instruction!=site)return;put(phase,{Field::X87ControlWord,0},0x37F|(rc<<10));const U top=(get(phase,{Field::X87StatusWord,0})>>11)&7;auto& raw=phase.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];const W exact=0x8000008000000000ull;for(U n=0;n<8;++n)raw.bytes[n]=std::uint8_t(exact>>(n*8));raw.bytes[8]=0xFF;raw.bytes[9]=0x3F;};c.run();c.normal();c.result(site==0x413708DA?(rc?0x3F800001u:bits(1)):(rc?0x40400002u:bits(3)));}
 for(bool integer:{false,true}){Case c(trace,integer?2:1);const U receiver=integer?0x110000u:0x120000u,offset=integer?0x34u:0x30u,table=c.bp-0x34-offset,target=0xABCDEF12;c.targets[receiver]={table,target};c.m.put(receiver,table);c.m.put(table+offset,target);if(integer)c.m.put(0x42500A10,receiver);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if((integer&&p==Primitive::Integer)||(!integer&&p==Primitive::Float&&e.native().call.instruction==0x413708DA))check(word(e.stack_bytes(table+offset,4))==(integer?0x41370754u:0x413708DDu),"actual CALL word overwrites an aliased target cell only after source capture");};c.run();c.normal();c.result(bits(integer?2.0f:12.0f));}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p!=Primitive::Float)return;const U table=c.bp-0x64,target=0xABCD1234;if(e.native().call.instruction==0x413708DA){c.targets[0x140000]={table,target};c.store(e,0x140000,table);c.store(e,table+0x30,target);}else check(word(e.stack_bytes(table+0x30,4))==0x41370A53,"head target is captured before its actual CALL overwrites the same slot");};c.run();c.normal();c.result(bits(12));}
 {Case c(trace);const U oldbp=c.bp;c.esp_after=0x7008;c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Float||e.native().call.instruction!=0x413708DA)return;const auto old=e.stack_bytes(oldbp-0x30,0x44);const std::vector<std::uint8_t> copy(old.begin(),old.end());e.native().storage.write_bytes(0x6FD0,copy);phase.gp[U(R::Ebp)]=0x7000;phase.gp[U(R::Esp)]=0x6FD0;};c.run();c.normal();c.result(bits(12));check(c.m.writes[0x6FD0]==2&&c.m.writes[0x6FD4]==1&&c.m.writes[0x6FD8]==1,"current returned EBP/ESP redirects both FSTPs, final result store/FLD and physical epilogue");}
 {Case c(trace);c.on_return=[](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p==Primitive::Float&&e.native().call.instruction==0x413708DA)phase.gp[U(R::Ebp)].reset();};rejected([&]{c.run();},"missing returned EBP fails before first FSTP destination acquisition");check(c.body_count==1&&c.head_count==0,"missing frame has no later convar/output completion");}
 {Case c(trace);c.m.failed_address=c.bp-0x30;c.m.prefix=2;rejected([&]{c.run();},"partial body FSTP store fails before FP commit");check(c.m.cells.at(c.bp-0x30)==0&&c.m.cells.at(c.bp-0x2F)==0&&c.m.cells.at(c.bp-0x2E)==0xA5&&c.head_count==0,"FSTP retains exact memory prefix and no later head call");}
 for(U site:{0x4137080Fu,0x413708A9u,0x41370991u,0x41370A26u}){Case c(trace);if(site==0x413708A9||site==0x41370A26)c.set_team(2);c.bindings.missing=site;rejected([&]{c.run();},"required live convar binding has no image-literal fallback");check(c.body_count==U(site==0x41370991||site==0x41370A26)&&c.head_count==0,"missing operand stops at reached source acquisition after exact earlier prefix");}
 for(U guard:{Case::team_guard,Case::heavy_guard}){Case c(trace);c.m.put(guard,0x7FFFFFFF);c.m.put(0x45008,0x80000000);c.skip_headers.insert(guard);c.run();c.normal();c.result(bits(12));check(std::find(c.calls.begin(),c.calls.end(),guard==Case::team_guard?0x41370AB6u:0x41370B55u)!=c.calls.end(),"signed epoch compare retains opposite-sign subtraction overflow");}
 for(bool heavy:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);const bool accepted=raw<=0x12000||raw>=0xFFFFFF00;if(heavy){c.raw_heavy=raw;c.m.put(Case::heavy_guard,1);if(accepted)c.m.byte(Case::actor+raw,1);}else{c.raw_team=raw;c.m.put(Case::team_guard,1);if(accepted)c.m.put(Case::actor+raw,3);}c.seed();if(accepted){c.run();c.normal();c.result(bits(heavy?6.0f:12.0f));}else{rejected([&]{c.run();},"offset outside exact unsigned supported domain rejects");check(c.m.peek(heavy?0x42500850:0x424FDDBC)==(heavy?0x300u:0x200u),"unsupported property result stops before cache publication");}}
 for(U team:{3u,2u})for(bool head:{false,true}){Case c(trace);c.set_team(team);if(head)c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Float)c.store(e,c.common.page+0xA8,0x21);};else c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"PEB mismatch rejects exact reached checksum alternative");check(c.body_count==U(head)&&c.head_count==0,"guard failure keeps only reached convar prefix");}
 for(U site:{0x41370751u,0x413708DAu,0x41370A50u,0x41370AB6u,0x41370B3Bu,0x41370B55u,0x41370BEBu,0x41370C05u,0x41370C4Au,0x41370C3Du,0x41370C5Cu,0x41370CA1u,0x41370C94u}){Case c(trace,site==0x41370751?2:1);c.throw_site=site;if(site==0x41370751)c.m.put(0x42500A10,0x110000);if(site==0x41370AB6||site==0x41370B3B||site==0x41370C05||site==0x41370C4A||site==0x41370C3D)c.m.put(Case::team_guard,1);if(site==0x41370B55||site==0x41370BEB||site==0x41370C5C||site==0x41370CA1||site==0x41370C94)c.m.put(Case::heavy_guard,1);if(site>=0x41370C00)c.m.put(Case::shared_guard,1);rejected([&]{c.run();},"named actual primitive failure propagates");check(c.m.peek(Case::actor+0x480)==0x76543210,"named failure retains its exact mutation prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint poisons CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed joint poisons corresponding FP phase");}
}
}
int main(){using namespace factor_shared_fixture;try{for(bool trace:{false,true}){paths(trace);current_and_failures(trace);}check(coverage.size()==338,"all338 selected factor source rows reached");std::ofstream out("factor-shared-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"factor shared native: "<<checks<<" checks passed; "<<coverage.size()<<" of338 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"factor shared after "<<checks<<": "<<e.what()<<'\n';return 1;}}
