#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "native_scalar_min_max_fixture.hpp"
#include "native_cmple_fixture.hpp"
#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include "candidate_entry_state_native_constant_seeds.hpp"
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
namespace matrix_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
std::size_t checks{};std::set<U> coverage,index_coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored matrix input failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped matrix address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short matrix region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;std::optional<U> missing_stack;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual matrix GP");return *phases.at(p.ordinal).gp[U(r)];}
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
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpLeFixture compare;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::CmpLePs||r.opcode==Op::CmpLeSs)return compare.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
struct Operands final:fc::WrapperInstructionOperands {std::vector<U> sites;bool missing{};std::function<void(U)> before;U instruction_operand_word(U cell)override{sites.push_back(cell);check(cell==0x41B6DBE5||cell==0x41B6DC3D,"only surviving client signature cells are acquired");if(before)before(cell);if(missing)throw Failure{};return 0xD00001;}};
enum class Primitive{Actor,Formatter,Client,Header,Footer,Atexit,Error,Suppression,Sin,Cos};
struct Case;
struct Effects final:fc::CandidateMatrixProcessorSharedNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::CandidateHistorySuppressionNativeEffects,fc::CandidateAngleVectorsNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){};void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void actor_index_virtual28_from_target(const Entry& e,const View& v,U table,U target)override{method(Primitive::Actor,e,v,table,target);}
 void client_adjustment_from_target(const Entry& e,const View& v,U target)override{method(Primitive::Client,e,v,0,target);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void index_error_41da8d0d(const Entry& e,const View& v)override{method(Primitive::Error,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
 void virtual34_from_target(const Entry& e,const View& v,U table,U target)override{method(Primitive::Suppression,e,v,table,target);}
 void sin_420338d0(const Entry& e,const View& v)override{method(Primitive::Sin,e,v);}
 void cos_42030390(const Entry& e,const View& v)override{method(Primitive::Cos,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateMatrixProcessorSharedNativeComponents&);
struct Case {
 static constexpr U actor=0x100000,matrices=0x200000,state=0x300000,outer=0x400000,model=0x410000,masks=0x420000,fs=0x12349876;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Data data;Operands operands;Effects effects;Backend numeric;fc::CandidateAngleVectorsNativeComponents angles;fc::CandidateMatrixProcessorSharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U actor_table=0x830000,actor_target=0xA028;U q,bp,frame,index{},suppression{},throw_site{},property=0x178,last_phase{};bool trace,skip_header{},repopulate=true,error_returns=true;std::set<U> skip_headers;std::vector<U> calls;std::vector<std::array<U,7>> clients;std::vector<std::string> strings;std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 Case(bool t,U count=3,U top=0x6000):cpu(m,{0x1000,0x10000,"authored matrix processor frames"},inputs,746),fp(fpin,746),flags(746),effects(*this),angles{effects,numeric,{}},components{data,effects,effects,effects,angles,operands,numeric},q(top),bp(top-8),frame(((top-20)&~15u)-0x140),trace(t){
  m.map(0x1000,0xF000,0xA5);m.map(actor,0x1000);m.map(matrices,0x4000);m.map(state,0x100);m.map(outer,0x100);m.map(model,0x400);m.map(masks,0x400);m.map(0x42230000,0x300000);m.map(0x44000,0x100);m.map(0x45000,0x100);m.map(0x80000,0x100);m.map(0x81000,0x100);m.map(0x830000,0x100);m.map(0x90000,0x100);m.map(0x91000,0x100);m.map(0x92000,0x100);
  seed_native_constants(m);for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,actor);cpu.define_register(R::Esp,q+12);cpu.define_exception_chain_head(fs);cpu.push_word(state);cpu.push_word(0x7FF00);cpu.push_word(matrices);parent=cpu.begin_call(0x41400892,5);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B03A8,0);m.put(0x424B1C50,0);m.put(0x424F4AE8,0x180);m.put(actor+0x180,outer);m.put(outer,model);m.put(outer+0x30,masks);m.put(actor+8,0x830000);m.put(0x830028,0xA028);
  m.put(model+0x9C,count);m.raw(0x424B34C8,1)[0]=1;m.put(0x424B34CC,0);m.put(0x424B34D4,0);m.put(0x424B34D8,1);m.put(state+4,bits(1));for(U n=0;n<256;++n){matrix(n,0,0,float(10+n*10));m.put(masks+n*4,0x7FF00);}seed();
  constexpr std::array<U,6> sites{0x415740B4,0x415740D3,0x41574103,0x41574122,0x41574152,0x41574171};constexpr std::array<U,6> offsets{0x18,0x1C,8,0xC,0x10,0x14};
  for(U n=0;n<6;++n){auto& o=angles.origins.result_stores[n];o.virtual_instruction=0x71746000+n*4;o.code_selector=std::uint16_t(0x31+n);o.data_selector=std::uint16_t(0x41+n);o.x87_opcode=std::uint16_t(0x150+n);}
  numeric.observer=[this,sites,offsets](const Request& r){if(r.opcode!=Op::Fstp32)return;const auto i=std::find(sites.begin(),sites.end(),r.origin.evidence_instruction);check(i!=sites.end(),"direct angle child owns each of its genuine six FSTP instructions");const U n=U(i-sites.begin());check(r.origin.virtual_instruction==0x71746000+n*4&&r.origin.code_selector==std::uint16_t(0x31+n)&&r.origin.data_selector==std::uint16_t(0x41+n)&&r.origin.x87_opcode==std::uint16_t(0x150+n),"required angle components retain six separate actual PC/selector/opcode origins");check(r.origin.memory_token==cpu.reg(R::Esp).read()+offsets[n],"angle child origin follows its current returned physical ESP destination");};
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void seed(){m.put(0x424F4B04,0x90000);m.put(0x424F4B08,0x9002C);m.put(0x424F4B0C,0x9002C);for(U n=0;n<44;++n)m.raw(0x90000+n,1)[0]=0;m.put(0x90000,0xBF9A8BCF);m.put(0x90010,0x91000);m.put(0x90014,0x91008);m.put(0x91000,0xB8BC46D7);m.put(0x91004,0x92000);m.put(0x9202C,property);}
 void matrix(U i,float x,float y,float z){const U a=matrices+i*48;for(U n=0;n<48;++n)m.raw(a+n,1)[0]=0;m.put(a,bits(1));m.put(a+0x14,bits(1));m.put(a+0x28,bits(1));m.put(a+0xC,bits(x));m.put(a+0x1C,bits(y));m.put(a+0x2C,bits(z));}
 void setup_client(bool second=false){matrix(0,0,0,0);matrix(1,1,1,0);matrix(2,2,0,0);m.put(state+0x20,bits(3));m.raw(state,1)[0]=1;m.put(0x424B34D4,second?3u:2u);m.put(0x424B34D8,second?2u:3u);m.put(model+0x11C,1);m.put(model+0x120,0x200);m.put(model+0x20C,0x40);m.put(model+0x240,0);m.put(model+0x25C,1);m.put(model+0x278,2);}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::process_candidate_entry_matrices_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q+12&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"matrix source restores four physical saves and RET12");check(cpu.exception_chain_head()==fs,"matrix source restores the actual saved FS0 word");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::method(Primitive kind,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"every exact primitive has the physical source CALL continuation");if(c.throw_site==call.instruction){store(e,Case::actor+0xBC,0x76543210);throw Failure{};}
 U eax=0xDEAD0000u|U(call.phase.ordinal);std::optional<U> result;
 switch(kind){
 case Primitive::Actor:check(e.reg(R::Ecx).read()==Case::actor+8&&table==c.actor_table&&target==c.actor_target&&call.return_eip==0x41B6D543,"actor index uses the actual captured table, target and two-byte CALL");eax=c.index;break;
 case Primitive::Suppression:check(e.reg(R::Ecx).read()==0x80000&&table==0x81000&&target==0xA034,"suppression uses its actual captured virtual34 target");eax=c.suppression;break;
 case Primitive::Client:c.clients.push_back({call.instruction,target,e.reg(R::Ecx).read(),e.reg(R::Edx).read(),arg(e,0),arg(e,1),arg(e,2)});check(target==0xD00001&&arg(e,2)==Case::matrices,"remaining native client boundary receives current target and physical matrix formal");break;
 case Primitive::Formatter:{for(U n=0;n<4;++n){std::string text;for(U i=0;i<128;++i){const auto b=e.native().storage.read_bytes(arg(e,n)+i,1)[0];if(!b)break;text.push_back(char(b));}c.strings.push_back(text);}store(e,0x424F4AE8,0x180);break;}
 case Primitive::Header:store(e,arg(e,0),c.skip_header||c.skip_headers.contains(arg(e,0))?0:0xFFFFFFFF);break;
 case Primitive::Footer:store(e,arg(e,0),0);if(arg(e,0)==0x424B1C50&&c.repopulate)c.seed();break;
 case Primitive::Atexit:check(arg(e,0)==0x412E8B30,"shared property initialization pushes actual destructor");break;
 case Primitive::Error:check(arg(e,0)==0x42178811&&call.instruction==0x41346895,"index terminal owns actual pushed message and exact nested call");if(!c.error_returns)throw Failure{};break;
 case Primitive::Sin:case Primitive::Cos:{const auto b=e.stack_bytes(call.entry_esp+4,8);W raw=0;for(U n=0;n<8;++n)raw|=W(b[n])<<(n*8);const auto a=std::bit_cast<double>(raw);result=bits(float(kind==Primitive::Sin?std::sin(a):std::cos(a)));break;}
 }
 Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4;returned.gp[U(R::Eax)]=eax;returned.fs=0xF0000000u+U(call.phase.ordinal);
 FpPhase numerical=c.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));if(result)return_float(numerical,*result);if(c.on_return)c.on_return(kind,e,returned,numerical);returned.stack=c.m.regions.at(0x1000);returned.site=call.instruction;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
}
#define FC_MATRIX_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((va)<0x41B6D170?::matrix_shared_fixture::index_coverage.insert(va) : ::matrix_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define process_candidate_entry_matrices_with_abi_ordinary matrix_shared_trace_entry
#include "../src/candidate_matrix_processor_shared_native.cpp"
#undef process_candidate_entry_matrices_with_abi_ordinary
#undef FC_MATRIX_SHARED_NATIVE_TRACE
namespace matrix_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateMatrixProcessorSharedNativeComponents& c){fc::matrix_shared_trace_entry(call,cpu,fp,flags,c);}
void warm(bool trace){Case c(trace);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==1,"ordinary correction returns the actual raw native EBX result");for(U n=0;n<3;++n)check(c.m.peek(Case::matrices+n*48+0x2C)==bits(float(10+n*10)-14),"literal independent fourteen-unit correction");check(c.clients.empty()&&c.operands.sites.empty(),"ordinary unflagged correction does not acquire client dependencies");}
void cold(bool trace){
 for(bool shared:{false,true})for(bool skip_shared:{false,true}){Case c(trace);c.m.put(0x424B03A8,1);c.m.put(0x424B1C50,shared?1:0);if(skip_shared)c.skip_headers.insert(0x424B1C50);c.run();c.normal();check(c.m.peek(0x424F4AE8)==0x180,"cold source property publishes its actual offset plus eight");check(c.data.sites.size()==2,"cold metadata path consumes its two literal FS2C loads");}
 {Case c(trace);c.m.put(0x424B03A8,1);c.skip_header=true;c.run();c.normal();check(c.calls.front()==0x41B6DC8D,"outer CRT header skip rejoins source metadata use");}
 {Case c(trace);c.m.put(0x424F4AE8,0);c.run();c.normal();check(c.strings==std::vector<std::string>{"%s %s %s is 0\n","m_pStudioHdr","DT_BaseAnimating","m_hLightingOrigin"},"four complete diagnostic strings are decoded by source in actual PUSH order");}
}
void domains(bool trace){
 for(U count:{0u,0xFFFFFFFFu,0x80000000u,1u,3u,64u,129u,256u}){Case c(trace,count);c.run();c.normal();check((c.cpu.reg(R::Eax).read()&0xFF)==1,"signed metadata count below257 includes nonpositive native success");if(count==0||count>=0x80000000)check(c.m.peek(Case::matrices+0x2C)==bits(10),"nonpositive count retains every matrix translation");}
 {Case c(trace);c.m.put(Case::masks+4,0);c.run();c.normal();check(c.m.peek(Case::matrices+48+0x2C)==bits(20)&&c.m.peek(Case::matrices+0x2C)==bits(-4),"live per-record mask skips exactly its selected matrix");}
 for(U n=0;n<6;++n){Case c(trace);if(n==0){c.m.put(0x42508430,0x80000);c.m.put(0x80000,0x81000);c.m.put(0x81034,0xA034);c.suppression=0xFF000000;}if(n==1)c.m.put(Case::actor+0x180,0);if(n==2)c.m.put(Case::outer,0);if(n==3)c.m.raw(0x424B34C8,1)[0]=0;if(n==4)c.m.put(0x424B34CC,0xFFFFFFFF);if(n==5)c.matrix(0,0,0,26);c.run();c.normal();check(c.cpu.reg(R::Eax).read()==0,"actual early corridors define complete zero and preserve physical return");}
 for(bool second:{false,true}){Case c(trace);c.setup_client(second);c.run();c.normal();check(c.clients.size()==1&&c.clients[0][0]==(second?0x41B6DC7Cu:0x41B6DC24u),"each special metadata record enters only its own exact native client boundary");check(c.operands.sites==std::vector<U>{second?0x41B6DC3Du:0x41B6DBE5u},"only the reached runtime signature operand is acquired");check(c.clients[0][4]==2u&&c.clients[0][5]==c.frame+(second?0x50u:0x30u),"client physical index and target vector retain actual source formals");}
 {Case c(trace,129);c.m.raw(Case::state,1)[0]=1;c.m.put(Case::masks+128*4,0);c.run();c.normal();check(c.m.peek(Case::matrices+128*48+0x2C)==bits(1290),"masked bank index128 does not reach the selected terminal");}
 {Case c(trace);c.m.raw(Case::state,1)[0]=1;c.m.put(0x424B34D4,1);c.m.put(0x424B34D8,2);c.m.put(0x424B34E0,7);c.run();c.normal();check(c.m.peek(Case::matrices+96+0x2C)==0x41C33333,"flagged matrix interpolation preserves independently fixed binary32 result");}
}
void guards_and_failures(bool trace){
 {Case c(trace);c.index=65;rejected([&]{c.run();},"actor index65 enters explicit unsupported successor");check(c.calls==std::vector<U>{0x41B6D541}&&c.m.peek(Case::matrices+0x2C)==bits(10),"index guard retains only its real call and no matrix stores");}
 {Case c(trace,257);rejected([&]{c.run();},"signed metadata count257 enters explicit unsupported successor");check(c.calls.size()==7&&c.m.peek(Case::matrices+0x2C)==bits(10),"count guard retains angle source prefix before any matrix stores");}
 for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);c.m.put(0x424B03A8,1);c.property=raw;c.seed();c.throw_site=0x41B6DD14;rejected([&]{c.run();},"offset guard or precise footer failure");const bool valid=raw<=0x12000||raw>=0xFFFFFF00;check(c.m.peek(0x424F4AE8)==(valid?raw+8:0x180),"unsigned wrapped offset domain precedes cache publication");check(c.m.peek(Case::actor+0xBC)==(valid?0x76543210u:0u),"only supported property offsets reach the actual footer call");}
 for(bool returns:{false,true}){Case c(trace,129);c.m.raw(Case::state,1)[0]=1;c.error_returns=returns;rejected([&]{c.run();},"flagged index128 reaches its exact nonreturning terminal");check(c.calls.back()==0x41346895&&c.m.peek(Case::matrices+127*48+0x2C)==bits(1266)&&c.m.peek(Case::matrices+128*48+0x2C)==bits(1290),"index leaf runs after128 completed source translations");if(!returns){rejected([&]{(void)c.cpu.reg(R::Esp).read();},"throwing index joint invalidates remaining GP state");rejected([&]{(void)c.fp.read_field({Field::XmmRegister,0},0,4);},"throwing index joint invalidates remaining FP state");}}
 for(U site:{0x41B6D541u,0x415740AFu,0x415740FEu,0x41B6D50Au,0x41B6DC8Du,0x41B6DD14u,0x41B6DD3Bu,0x41B6DD73u,0x41B6DD80u,0x41B6DC24u,0x41B6DC7Cu}){Case c(trace);if(site==0x41B6D50A)c.m.put(0x424F4AE8,0);if(site>=0x41B6DC88){c.m.put(0x424B03A8,1);if(site>=0x41B6DD36)c.m.put(0x424B1C50,1);}if(site==0x41B6DC24||site==0x41B6DC7C)c.setup_client(site==0x41B6DC7C);c.throw_site=site;rejected([&]{c.run();},"reached named primitive failure retains actual prefix");check(c.calls.back()==site&&c.m.peek(Case::actor+0xBC)==0x76543210,"failed child effect remains without invented cleanup");}
}

void geometry(bool trace){
 for(float side:{-20.f,0.f,20.f})for(float yaw:{0.f,45.f,90.f})for(float elapsed:{0.f,1.f}){Case c(trace);c.m.put(Case::state+4,bits(elapsed));c.m.put(Case::state+0xC,bits(2));c.m.put(Case::state+0x28,bits(yaw));for(U n=0;n<3;++n)c.matrix(n,0,side,float(10+n*10));c.run();c.normal();const std::array<float,3> delta{std::bit_cast<float>(c.m.peek(Case::matrices+0xC)),std::bit_cast<float>(c.m.peek(Case::matrices+0x1C))-side,std::bit_cast<float>(c.m.peek(Case::matrices+0x2C))-10};for(U n=0;n<3;++n){check(c.m.peek(Case::matrices+n*48)==bits(1)&&c.m.peek(Case::matrices+n*48+0x14)==bits(1)&&c.m.peek(Case::matrices+n*48+0x28)==bits(1),"geometric correction preserves each authored matrix basis");const std::array<float,3> before{0,side,float(10+n*10)};for(U axis=0;axis<3;++axis){const float actual=std::bit_cast<float>(c.m.peek(Case::matrices+n*48+0xC+axis*16));check(std::isfinite(actual)&&std::abs(actual-(before[axis]+delta[axis]))<0.0001f,"unflagged geometric corridor applies one finite common translation to every selected record");}}}
 {Case c(trace);c.m.raw(Case::state,1)[0]=1;c.m.put(0x424B34D4,1);c.m.put(0x424B34D8,2);c.m.put(0x424B34E0,7);c.matrix(1,0,0,10);c.matrix(2,0,0,10);c.run();c.normal();check(std::any_of(c.numeric.requests.begin(),c.numeric.requests.end(),[](const Request& r){return r.opcode==Op::CmpLeSs&&r.origin.evidence_instruction==0x41B6DB5F;}),"equal interpolation heights reach the actual shared CMPLESS transaction");check(c.m.peek(Case::matrices+0x2C)==bits(10),"equal-height step selects zero interpolation and retains the original selected translation");}
}

void current_phases_and_failures(bool trace){
 {Case c(trace);c.on_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Actor)return;const auto b=e.native().storage.read_bytes(c.frame,0x140);const std::vector<std::uint8_t> saved(b.begin(),b.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,saved);store(e,c.frame+0x130,0xCAFEBABE);p.gp[U(R::Esi)]=c.frame;p.gp[U(R::Esp)]=0x6F00;};c.run();check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.exception_chain_head()==0xCAFEBABE&&c.m.peek(Case::matrices+0x2C)==bits(-4),"current returned ESI/ESP own all locals, child origins and saved FS0 without changing the independent return frame");}
 {Case c(trace);c.on_return=[&](Primitive kind,const Entry& e,Phase& p,FpPhase&){if(kind!=Primitive::Actor)return;constexpr U bp=0x7400;store(e,bp-12,0x11223344);store(e,bp-8,0x22334455);store(e,bp-4,0x33445566);store(e,bp,0x44556677);store(e,bp+4,c.parent.return_eip);store(e,bp+8,Case::matrices);store(e,bp+12,0x7FF00);store(e,bp+16,Case::state);p.gp[U(R::Ebp)]=bp;p.gp[U(R::Esp)]=0x7300;};c.run();check(c.cpu.reg(R::Esp).read()==0x7414&&c.cpu.reg(R::Esi).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x22334455&&c.cpu.reg(R::Ebx).read()==0x33445566&&c.cpu.reg(R::Ebp).read()==0x44556677,"actual returned EBP owns all three formals, four aliased POP cells and RET12");}
 {Case c(trace);c.setup_client();c.on_return=[](Primitive kind,const Entry&,Phase& p,FpPhase&){if(kind==Primitive::Client){p.gp[U(R::Ebx)].reset();p.gp[U(R::Eax)].reset();}};c.run();c.normal();check(c.cpu.reg(R::Eax).read_masked(0xFF)==1,"MOV BL1 and EAX copy preserve only the actually defined low byte of an unavailable client result");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"unconsumed native result upper24 remains unavailable after normal return");}
 {Case c(trace);c.m.put(0x424F4AE8,0);c.actor_table=c.frame+0x110;c.actor_target=0x11223344;c.m.put(Case::actor+8,c.actor_table);c.on_return=[&](Primitive kind,const Entry& e,Phase&,FpPhase&){if(kind==Primitive::Formatter)store(e,c.frame+0x138,c.actor_target);if(kind==Primitive::Actor)check(c.m.peek(c.frame+0x138)==0xFFFFFFFF,"actual cookie store overwrites the aliased target cell after capture");};c.run();c.normal();check(c.m.peek(Case::matrices+0x2C)==bits(-4),"actor native boundary retains the pre-store captured table and target");}
 {Case c(trace);c.on_return=[&](Primitive kind,const Entry&,Phase&,FpPhase& phase){if(kind==Primitive::Actor)put(phase,{Field::Mxcsr,0},0x3F80);};c.run();c.normal();check(get(c.fpin.phases.at(c.inputs.phases.begin()->first),{Field::Mxcsr,0})==0x3F80,"authored actor returns a distinct actual FP control phase");const auto csr=c.fp.read_field({Field::Mxcsr,0},0,4);check((word({csr.bytes.data(),4})&0x6000)==0x2000,"source arithmetic and actual angle calls retain returned rounding controls");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0x134;c.m.prefix=prefix;rejected([&]{c.run();},"partial actual handler store rejects at its committed byte prefix");const auto expected=bytes(0x41B74930);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0x134+n,1)[0]==(n<prefix?expected[n]:0xA5),"handler write exposes precisely the accepted directional bytes");check(c.cpu.exception_chain_head()==Case::fs&&c.calls.empty(),"failed handler write precedes installation of FS0 and all native calls");}
 for(U token:{0x4205A9FCu,0x420EF24Cu}){Case c(trace);c.m.missing=token;rejected([&]{c.run();},"missing reached scalar or packed constant fails at its exact instruction");check(c.m.peek(Case::matrices+0x2C)==bits(10),"missing live constant retains all earlier source prefixes without matrix writes");const U start=token==0x4205A9FC?token:0x420EF240;const U width=token==0x4205A9FC?4u:16u;check(c.m.read_runs.back()==std::array<U,2>{start,width},"source captures actual scalar4 or packed16 width before invoking the numerical backend");}
 {Case c(trace);c.operands.missing=true;c.setup_client();rejected([&]{c.run();},"missing surviving client operand rejects at the actual MOV");check(c.clients.empty()&&c.m.peek(Case::matrices+0x2C)==bits(-1),"missing client binding keeps earlier translations and issues no client call");}
 {Case c(trace);c.m.put(c.bp+4,0xBADD0000);rejected([&]{c.run();},"physical closed RET mismatch rejects after the real epilogue");check(c.cpu.exception_chain_head()==Case::fs&&c.cpu.reg(R::Esi).read()==0x22222222&&c.m.peek(Case::matrices+0x2C)==bits(-4),"return-cell failure retains restored FS0, physical POPs and completed corrections");}
 {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::process_candidate_entry_matrices_with_abi_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged source CALL fails before the prologue");check(c.m.writes.empty(),"invalid boundary writes no matrix or frame prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed processor boundary cannot be reused");}
}

}
int main(){using namespace matrix_shared_fixture;try{for(bool trace:{false,true}){warm(trace);cold(trace);domains(trace);guards_and_failures(trace);geometry(trace);current_phases_and_failures(trace);}check(coverage.size()==746,"all746 selected parent rows are reached through actual entry calls");check(index_coverage.size()==3,"all3 source-owned index terminal rows are reached");check(coverage.size()==746,"all 746 selected parent rows are reached from its actual entry");check(index_coverage==std::set<U>{0x41346890,0x41346895,0x4134689A},"all three source-owned index terminal rows retain separate coverage");std::ofstream out("matrix-shared-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"shared matrix: "<<checks<<" checks passed; "<<coverage.size()<<" of746 parent rows, "<<index_coverage.size()<<" of3 index rows\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<" after "<<checks<<" checks\n";return 1;}}
