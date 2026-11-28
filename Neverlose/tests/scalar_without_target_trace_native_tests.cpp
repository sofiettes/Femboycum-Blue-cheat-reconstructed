#include "fc/scalar_without_target_trace_native.hpp"
#include "native_cmple_fixture.hpp"
#include "native_rsqrtps_fixture.hpp"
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
namespace without_native_fixture {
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
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;NativeScalarMinMaxFixture clamps;NativeCmpEqPsFixture equality;NativeCmpNeqSsFixture inequality;NativeRsqrtssFixture reciprocal;NativeRsqrtpsFixture packed_reciprocal;NativeCmpLeFixture ordered_compare;NativeFld32Fixture fld;fc::fixtures::UcomissMemoryFixtureFp memory_compare;fc::fixtures::UcomissFixtureFp register_compare;
 std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Rsqrtps)return packed_reciprocal.prepare_instruction(r,v);if(r.opcode==Op::CmpLePs||r.opcode==Op::CmpLeSs)return ordered_compare.prepare_instruction(r,v);if(r.opcode==Op::CmpNeqSs)return inequality.prepare_instruction(r,v);if(r.opcode==Op::Rsqrtss)return reciprocal.prepare_instruction(r,v);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::CmpEqPs)return equality.prepare_instruction(r,v);if(r.opcode==Op::Mulps)return mul.prepare_instruction(r,v);if(r.opcode==Op::Maxss||r.opcode==Op::Minss)return clamps.prepare_instruction(r,v);if(r.opcode==Op::Addps||r.opcode==Op::Subps)return packed.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return r.operand_kind==fc::CandidateNativeFpOperandKind::CapturedMemory?memory_compare.prepare_instruction(r,v):register_compare.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;std::optional<U> missing;
 U instruction_operand_word(U a)override{sites.push_back(a);check(a==0x4136F566||a==0x4136FC30,"two actual without-target interface operands");if(missing==a)throw Failure("missing actual without-target interface");return a==0x4136F566?0x260000:0x2A0000;}
};
struct Data final:fc::CandidateEntryStateNativeData {std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
enum class Primitive{List,Class,Index,Network,Body,Filter,Clip,Formatter,Header,Footer,Atexit};
struct Case;
struct Effects final:fc::ScalarWithoutTargetTraceNativeEffects,fc::CandidateResourceCrtNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){}void method(Primitive,const Entry&,const View&,U table=0,U target=0);
 void entity_list_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::List,e,v,t,p);}
 void entity_virtual278_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Class,e,v,t,p);}
 void entity_index_virtual28_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Index,e,v,t,p);}
 void entity_network_virtual24_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Network,e,v,t,p);}
 void body_check_41b6ff10(const Entry& e,const View& v)override{method(Primitive::Body,e,v);}
 void filter_virtual00_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Filter,e,v,t,p);}
 void engine_virtual0c_from_target(const Entry& e,const View& v,U t,U p)override{method(Primitive::Clip,e,v,t,p);}
 void diagnostic_formatter_41bc0660(const Entry& e,const View& v)override{method(Primitive::Formatter,e,v);}
 void register_atexit_41da7e9b(const Entry& e,const View& v)override{method(Primitive::Atexit,e,v);}
 void thread_header_41da7c6a(const Entry& e,const View& v)override{method(Primitive::Header,e,v);}
 void thread_footer_41da7ce4(const Entry& e,const View& v)override{method(Primitive::Footer,e,v);}
};
std::function<void(U,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&)> row_hook;
void row(U a,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags){coverage.insert(a);if(row_hook)row_hook(a,c,fp,flags);}
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::ScalarWithoutTargetTraceNativeComponents&);
struct Case {
 static constexpr U start=0x80000,end=0x81000,output=0x82000,filter=0x83000,entity=0x90000,limit=0x250000,entry_fs=0x12349876,mask=0x0600400B;
 Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
 Common common;Bindings bindings;Data data;Backend backend;Effects effects;fc::ScalarWithoutTargetTraceNativeComponents components;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame,lists{},clips{},formatters{},index_value=1,class_value=0xCAFE0001,network_value=0xCAFE0000,body_value=0xBEEF0001,filter_value=0xFEED0001,throw_site{},raw_bounds=0x200,raw_origin=0x300,list_table=0x261000,list_target=0x26110C,ray_delta=0x42C80000;bool trace,capture_x87=true;
 std::vector<U> calls,indices,lookup_results{entity},fractions{0x3E800000};std::set<U> skip_headers;
 std::function<void(Primitive,const Entry&,Phase&,FpPhase&)> on_return;
 std::function<void(const Entry&,U,U)> write_clip;
 Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored without-target frame and physical formals"},input,768),fp(fpin,768),flags(768),effects(*this),components{common,data,effects,effects,bindings,backend},q(top),bp(top-8),frame(((top-20)&~15u)-0x170),trace(t){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(0x4136EA87,5);
  for(U a=q-0x1800;a<q-4;++a)m.byte(a,0xA5);m.put(q,start);m.put(q+4,end);m.put(q+8,mask);m.put(q+12,filter);m.put(q+16,output);
  for(U n=0;n<3;++n){m.put(start+n*4,0);m.put(end+n*4,n?0:bits(100));}for(U n=0;n<0x54;++n)m.byte(output+n,0xCC);m.put(output+0xC,bits(100));m.put(output+0x10,0);m.put(output+0x14,0);m.put(output+0x2C,bits(1));
  for(U n=0;n<0x500;++n)m.byte(entity+n,0);m.put(entity,0x270000);m.put(0x270278,0x270378);m.put(entity+8,0x280000);m.put(0x280028,0x280128);m.put(0x280024,0x280124);m.put(filter,0x290000);m.put(0x290000,0x290100);
  m.put(0x260000,list_table);m.put(list_table+0xC,list_target);m.put(0x2A0000,0x2A1000);m.put(0x2A100C,0x2A110C);m.put(0x4223CA04,limit);m.put(limit+0x18,1);
  common.page=0x200000;m.put(common.page+0xA8,0x20);for(U d:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+d,0);for(U n=0;n<0x300;++n)m.byte(0x7FFE0000+n,0);
  m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424FDDA0,0);m.put(0x425006E8,raw_bounds);m.put(0x424FD7AC,0);m.put(0x424F4B24,raw_origin);m.put(0x424B1C50,0);seed();box(50,0,0);
  for(const auto& pair:std::array<std::pair<U,U>,5>{{{0x4205A518,0x3F000000},{0x4205A554,0x3F800000},{0x4205A5C4,0},{0x4205ABC0,0xBF800000},{0x4206CDF8,0x42700000}}})m.put(pair.first,pair.second);
  for(U n=0;n<4;++n){m.put(0x4205A520+n*4,n<2?0x3F000000:0);m.put(0x4205A540+n*4,0x7FFFFFFF);m.put(0x4205A560+n*4,0x80000000);m.put(0x4205A5D0+n*4,n==0?0x3F800000:0);m.put(0x4206CE60+n*4,0xBF000000);m.put(0x4206CE70+n*4,0xC0400000);m.put(0x4206CE80+n*4,0x00800000);}
  flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void seed(){m.put(0x424F4B04,0xD0000);m.put(0x424F4B08,0xD002C);m.put(0x424F4B0C,0xD002C);for(U n=0;n<44;++n)m.byte(0xD0000+n,0);m.put(0xD0000,0x66A47C54);m.put(0xD0010,0xD1000);m.put(0xD0014,0xD1010);m.put(0xD001C,0xD9000);m.put(0xD0020,0xD9000);m.put(0xD1000,0x9E175FDD);m.put(0xD1004,0xD2000);m.put(0xD202C,raw_bounds);m.put(0xD1008,0xA07B2CB7);m.put(0xD100C,0xD2100);m.put(0xD212C,raw_origin);}
 void box(float x,float y,float z){for(U n=0;n<3;++n){m.put(entity+raw_bounds+8+n*4,0);m.put(entity+raw_bounds+0x14+n*4,0);}m.put(entity+raw_origin,bits(x));m.put(entity+raw_origin+4,bits(y));m.put(entity+raw_origin+8,bits(z));}
 U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
 void store(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
 std::string string(const Entry& e,U a){std::string result;for(U n=0;n<128;++n){const auto b=e.native().storage.read_bytes(a+n,1);if(!b[0])return result;result.push_back(char(b[0]));}throw Failure("unterminated actual diagnostic argument");}
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::trace_scalar_without_target_4136f1d0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 void normal(){check(cpu.reg(R::Esp).read()==q,"without-target plainRET leaves five actual cdecl formals for caller");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"four physical source saves are restored");check(cpu.exception_chain_head()==entry_fs&&cpu.reg(R::Eax).read()==entry_fs,"current physical FS0 save controls restored chain and residual EAX");}
};
void Effects::method(Primitive p,const Entry& e,const View& before,U table,U target){
 const auto call=e.native().call;c.calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"without-target primitive receives its exact physical CALL word");U cleanup=0;std::optional<U> eax;
 switch(p){
  case Primitive::List:{check(call.instruction==0x4136F591&&call.return_eip==0x4136F594&&e.reg(R::Ecx).read()==0x260000&&table==c.list_table&&target==c.list_target,"actual entity-list receiver and three-byte captured target");const U index=c.arg(e,0);c.indices.push_back(index);check(index==++c.lists,"source increments physical enumeration index before lookup");eax=c.lookup_results[std::min<std::size_t>(index-1,c.lookup_results.size()-1)];cleanup=4;break;}
  case Primitive::Class:check(call.instruction==0x4136F5CC&&call.return_eip==0x4136F5D2&&e.reg(R::Ecx).read()==Case::entity&&table==0x270000&&target==0x270378,"actual six-byte entity virtual278 CALL");eax=c.class_value;break;
  case Primitive::Index:check(e.reg(R::Ecx).read()==Case::entity+8&&table==0x280000&&target==0x280128,"actual separate entity-index virtual28 CALL");eax=c.index_value;break;
  case Primitive::Network:check(e.reg(R::Ecx).read()==Case::entity+8&&table==0x280000&&target==0x280124,"actual entity-network virtual24 CALL");eax=c.network_value;break;
  case Primitive::Body:check(e.reg(R::Ecx).read()==Case::entity,"body-check receives actual current entity ECX");eax=c.body_value;break;
  case Primitive::Filter:check(e.reg(R::Ecx).read()==Case::filter&&table==0x290000&&target==0x290100&&c.arg(e,0)==Case::entity&&c.arg(e,1)==Case::mask&&call.return_eip==0x4136F641,"filter owns two physical formals and its two-byte CALL");eax=c.filter_value;cleanup=8;break;
  case Primitive::Clip:{const U ray=c.arg(e,0),out=c.arg(e,3);check(e.reg(R::Ecx).read()==0x2A0000&&table==0x2A1000&&target==0x2A110C&&call.return_eip==0x4136FC72,"actual engine clip captured target and physical three-byte CALL");check(ray==c.frame+0xF0&&c.arg(e,1)==Case::mask&&c.arg(e,2)==Case::entity&&out==c.frame+0x10,"engine receives exact Ray/mask/entity/reused scratch pointers");check(e.native().storage.read_bytes(ray+0x44,1)[0]==1&&e.native().storage.read_bytes(ray+0x45,1)[0]==1,"source constructs current nonzero point Ray flags");check(word(e.native().storage.read_bytes(ray+0x10,4))==c.ray_delta,"point Ray consumes the actual current endpoint rather than a cached first-iteration vector");const U iteration=c.clips++;if(c.write_clip)c.write_clip(e,out,iteration);else{for(U n=0;n<0x54;++n){const std::array<std::uint8_t,1> b{std::uint8_t(17+n+iteration)};e.native().storage.write_bytes(out+n,b);}c.store(e,out+0x2C,c.fractions[std::min<std::size_t>(iteration,c.fractions.size()-1)]);}cleanup=16;break;}
  case Primitive::Formatter:{++c.formatters;std::array<std::string,4> args;for(U n=0;n<4;++n)args[n]=c.string(e,c.arg(e,n));check(args==std::array<std::string,4>{"%s %s %s is 0\n","m_Collision","DT_BaseEntity","m_Collision"},"source constructs actual four diagnostic strings in physical PUSH order");eax=0;break;}
  case Primitive::Header:c.store(e,c.arg(e,0),c.skip_headers.contains(c.arg(e,0))?0:0xFFFFFFFF);break;
  case Primitive::Footer:c.store(e,c.arg(e,0),0);if(c.arg(e,0)==0x424B1C50)c.seed();break;
  case Primitive::Atexit:check(c.arg(e,0)==0x412E8B30,"actual property-table cleanup registration");break;
 }
 if(call.instruction==c.throw_site){c.store(e,Case::entity+0x480,0x76543210);throw Failure("authored without-target primitive failure");}
 Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.fs=0xABCD0000+U(call.phase.ordinal);if(eax)phase.gp[U(R::Eax)]=*eax;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20&&(c.capture_x87||index(key)>=11))numeric.fields[index(key)]=before.read_field(key,0,width(key));if(c.on_return)c.on_return(p,e,phase,numeric);phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
} // namespace without_native_fixture
#define FC_SCALAR_WITHOUT_NATIVE_TRACE(va,cpu,fp,flags) (::without_native_fixture::row(va,cpu,fp,flags))
#define trace_scalar_without_target_4136f1d0_with_abi_ordinary fixture_without_native
#include "../src/scalar_without_target_trace_native.cpp"
#undef trace_scalar_without_target_4136f1d0_with_abi_ordinary
#undef FC_SCALAR_WITHOUT_NATIVE_TRACE
namespace without_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& flags,fc::ScalarWithoutTargetTraceNativeComponents& components){fc::fixture_without_native(p,c,f,flags,components);}
void warm(bool trace){
 {Case c(trace);c.run();c.normal();check(c.lists==1&&c.clips==1&&c.m.peek(Case::output+0x2C)==c.fractions[0],"source clips one entity and publishes an ordered fraction improvement");for(U n=0;n<0x54;++n)if(n<0x2C||n>=0x30)check(c.m.cells.at(Case::output+n)==std::uint8_t(n+17),"source copies every exact0x54 trace byte");}
 for(U maximum:{0u,0xFFFFFFFFu,0x80000000u}){Case c(trace);c.m.put(Case::limit+0x18,maximum);c.m.missing=c.q+16;c.run();c.normal();check(c.calls.empty()&&c.backend.requests.empty()&&c.bindings.sites.empty(),"signed nonpositive maximum returns before any formal/FP/interface consumption");}
 for(U skip=0;skip<5;++skip){Case c(trace);if(skip==0)c.lookup_results={0};if(skip==1)c.class_value=0xCAFE0000;if(skip==2)c.network_value=0xCAFE0001;if(skip==3)c.body_value=0xBEEF0000;if(skip==4)c.filter_value=0xFEED0000;c.run();c.normal();check(c.clips==0&&c.m.peek(Case::output+0x2C)==bits(1),"each actual nullable/AL gate skips publication without a completed controller result");}
 {Case c(trace);c.m.put(c.q+12,0);c.run();c.normal();check(std::count(c.calls.begin(),c.calls.end(),0x4136F63Fu)==0&&c.clips==1,"null actual filter skips its optional virtual call");}
 for(const auto center:std::array<std::array<float,3>,5>{{{-10,0,0},{200,0,0},{50,0,0},{50,70,0},{50,0,20}}}){Case c(trace);c.box(center[0],center[1],center[2]);c.run();c.normal();}
 for(U raw:{0x42700000u,0x42700001u}){Case c(trace);c.box(50,std::bit_cast<float>(raw),0);c.run();c.normal();check(c.clips==(raw==0x42700000u?1u:0u),"literal distance60 boundary admits equality and rejects the next binary32 value");}
 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();check((c.frame&15u)==0&&c.clips==1,"all sixteen physical caller residues enter the source-aligned frame");}
 for(bool shared:{false,true})for(bool origin:{false,true}){Case c(trace);c.m.put(0x424FDDA0,1);if(origin)c.m.put(0x424FD7AC,1);if(shared)c.m.put(0x424B1C50,1);c.run();c.normal();check(c.m.peek(0x424FDDA0)==0&&c.m.peek(0x425006E8)==c.raw_bounds,"real cold property source publishes bounds offset");}
 {Case c(trace);c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);c.run();c.normal();check(c.m.peek(0x424FD7AC)==0&&c.m.peek(0x424F4B24)==c.raw_origin,"origin cold path owns independent shared initializer");}
 {Case c(trace);c.m.put(0x425006E8,0);c.run();c.normal();check(c.formatters==1&&c.m.peek(0x425006E8)==0,"zero bounds cache reports through real constructed strings without inventing an offset");}
}
void current_and_failures(bool trace){
 {Case c(trace);c.m.put(Case::limit+0x18,3);c.fractions={bits(0.5f),bits(0.25f),bits(0.75f)};c.run();c.normal();check(c.indices==std::vector<U>{1,2,3}&&c.clips==3&&c.m.peek(Case::output+0x2C)==bits(0.25f)&&c.m.cells.at(Case::output)==18,"three actual iterations retain only the best ordered trace including its complete metadata");}
 {Case c(trace);c.m.put(Case::limit+0x18,3);c.lookup_results={0,Case::entity,Case::entity};c.fractions={bits(0.5f),bits(0.75f)};c.run();c.normal();check(c.lists==3&&c.clips==2&&c.m.peek(Case::output+0x2C)==bits(0.5f),"null first lookup advances actual enumeration without inventing a trace");}
 for(U fraction:{bits(1),bits(2),0x7FC12345u,0x7F812345u}){Case c(trace);c.fractions={fraction};c.run();c.normal();check(c.m.peek(Case::output)==0xCCCCCCCC&&c.m.peek(Case::output+0x2C)==bits(1),"equal/worse/unordered raw fractions preserve caller output bytes");}
 {Case c(trace);c.m.put(Case::limit+0x18,2);c.write_clip=[&](const Entry& e,U out,U n){if(n==0){for(U j=0;j<0x54;++j){const std::array<std::uint8_t,1> b{std::uint8_t(j+17)};e.native().storage.write_bytes(out+j,b);}c.store(e,out+0x24,0x11223344);c.store(e,out+0x28,0x55667788);c.store(e,out+0x3C,0x99AABBCC);c.store(e,out+0x40,0xDDEEFF00);}c.store(e,out+0x2C,n?bits(0.125f):bits(0.5f));};c.run();c.normal();check(c.clips==2&&c.m.peek(Case::output+0x24)==0x11223344&&c.m.peek(Case::output+0x28)==0x55667788&&c.m.peek(Case::output+0x3C)==0x99AABBCC&&c.m.peek(Case::output+0x40)==0xDDEEFF00,"unwritten scratch words persist across source reinitialization and a later improved trace");}
 {Case c(trace);for(U a=c.frame+0x34;a<c.frame+0x3C;++a)c.m.cells.erase(a);c.write_clip=[&](const Entry& e,U out,U){c.store(e,out+0x2C,bits(0.25f));};rejected([&]{c.run();},"first uninitialized scratch pair is not fabricated as zero");check(c.m.peek(Case::output)==0&&c.m.peek(Case::output+0x20)==0&&c.m.peek(Case::output+0x24)==0xCCCCCCCC,"missing scratch failure retains earlier initialized output chunks");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Filter){c.store(e,Case::end,bits(200));c.ray_delta=bits(200);}};c.run();c.normal();check(c.clips==1,"live endpoint mutation reaches both source Ray construction and geometry");}
 {Case c(trace);c.m.put(Case::limit+0x18,2);c.fractions={bits(0.5f),bits(0.25f)};c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase&){if(p==Primitive::Clip)c.m.missing=Case::output+0xC;};c.run();c.normal();check(c.clips==2&&c.m.reads[Case::output+0xC]==1,"initial caller-hit length ratio is captured once across later output publication");}
 {Case c(trace);c.m.put(0x424FDDA0,1);c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase& numeric){if(p==Primitive::Header)for(U n=0;n<8;++n){auto& b=numeric.fields[index({Field::XmmRegister,std::uint8_t(n)})];b.size=16;std::fill(b.bytes.begin(),b.bytes.end(),std::uint8_t{0xAA});}};c.run();c.normal();check(c.clips==1,"cold property source restores the actual saved SSE values across volatile header clobbers");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Clip){c.store(e,c.bp,0x10203040);c.store(e,c.bp-4,0x11223344);c.store(e,c.bp-8,0x55667788);c.store(e,c.bp-12,0x99AABBCC);c.store(e,c.frame+0x160,0xABCDEF12);}};c.run();check(c.cpu.reg(R::Ebp).read()==0x10203040&&c.cpu.reg(R::Ebx).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x55667788&&c.cpu.reg(R::Esi).read()==0x99AABBCC&&c.cpu.exception_chain_head()==0xABCDEF12&&c.cpu.reg(R::Eax).read()==0xABCDEF12,"current physical save cells control all four POPs, FS0 and residual EAX");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase& phase,FpPhase&){if(p!=Primitive::Clip)return;const auto old=e.native().storage.read_bytes(c.frame,0x170);const std::vector<std::uint8_t> bytes(old.begin(),old.end());c.frame=0x7000;e.native().storage.write_bytes(c.frame,bytes);phase.gp[U(R::Esi)]=c.frame;};c.run();c.normal();check(c.m.peek(Case::output+0x2C)==bits(0.25f),"actual returned ESI redirects scratch/frame reads without replacing BP-based epilogue");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Clip)for(R r:{R::Eax,R::Ecx,R::Edx,R::Esp})phase.gp[U(r)].reset();};c.run();c.normal();check(c.clips==1,"unconsumed volatile values and returned ESP stay lazy until real source writes replace them");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry&,Phase& phase,FpPhase&){if(p==Primitive::Clip)phase.gp[U(R::Edi)].reset();};rejected([&]{c.run();},"current loop EDI is consumed after publication without an ABI-preservation fallback");check(c.m.peek(Case::output+0x2C)==bits(0.25f),"missing later counter retains the complete earlier trace publication");}
 {Case c(trace);c.list_table=c.frame-0x14;c.list_target=0xABCDEF12;c.m.put(0x260000,c.list_table);c.m.put(c.list_table+0xC,c.list_target);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::List)check(word(e.stack_bytes(c.list_table+0xC,4))==0x4136F594,"actual entity-list target slot is overwritten by CALL only after source captures target");};c.run();c.normal();check(c.clips==1,"target-slot/CALL alias does not change captured lookup dispatch");}
 {Case c(trace);c.m.put(0x424FDDA0,1);c.on_return=[&](Primitive p,const Entry&,Phase&,FpPhase& numeric){if(p==Primitive::Header)put(numeric,{Field::Mxcsr,0},(get(numeric,{Field::Mxcsr,0})&~0x6000u)|0x4000u);};c.run();c.normal();const auto value=c.fp.read_field({Field::Mxcsr,0},0,4);check((word({value.bytes.data(),4})&0x6000u)==0x4000u&&c.clips==1,"arithmetic consumes actual returned rounding controls rather than host defaults");}
 {Case c(trace);c.capture_x87=false;for(auto k:keys())if(index(k)<11)c.fpin.initial.fields[index(k)].size=0;c.run();c.normal();check(c.clips==1,"all unconsumed x87 fields may remain genuinely unavailable throughout SSE-only source");}
 for(U raw:{0u,0xFFFFFFFFu,0x80000000u,2u}){Case c(trace);c.index_value=raw;rejected([&]{c.run();},"invalid signed native entity index reaches explicit unsupported guard");check(c.calls.back()==0x4136F5E7&&c.clips==0,"index guards do not clamp or report an ordinary miss");}
 {Case c(trace);c.index_value=0x7FFFFFFF;c.m.put(Case::limit+0x18,0x7FFFFFFF);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Network)c.store(e,Case::limit+0x18,1);};c.run();c.normal();check(c.clips==1,"signed maximum index is accepted before a later live maximum mutation");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Index)c.store(e,Case::limit+0x18,0x80000000);};rejected([&]{c.run();},"current signed maximum comparison preserves overflow semantics");check(c.calls.back()==0x4136F5E7,"maximum is reread after the actual index return");}
 {Case c(trace);c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::List)c.store(e,Case::entity,0);};rejected([&]{c.run();},"current null entity vtable enters explicit opaque alternative");check(c.calls.size()==1,"vtable rejection precedes any fabricated class callback");}
 for(bool second:{false,true}){Case c(trace);if(second)c.on_return=[&](Primitive p,const Entry& e,Phase&,FpPhase&){if(p==Primitive::Filter)c.store(e,c.common.page+0xA8,0x21);};else c.m.put(c.common.page+0xA8,0x21);rejected([&]{c.run();},"actual PEB guard rejects only after its source prefix");check(c.bindings.sites==(second?std::vector<U>{0x4136F566}:std::vector<U>{})&&c.m.peek(c.frame+(second?0xA0u:0x10u))==0x20,"both PEB alternatives retain decoded20 and have no interface fallback");}
 for(U site:{0x4136F566u,0x4136FC30u}){Case c(trace);c.bindings.missing=site;rejected([&]{c.run();},"actual reached interface operand has no raw-image fallback");check(c.clips==0&&c.bindings.sites.back()==site,"binding failure precedes its actual virtual call");}
 for(bool origin:{false,true})for(U raw:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu,0x12001u,0xFFFFFEFFu}){Case c(trace);if(origin){c.raw_origin=raw;c.m.put(0x424FD7AC,1);c.throw_site=0x4136FE5F;}else{c.raw_bounds=raw;c.m.put(0x424FDDA0,1);c.throw_site=0x4136FDA5;}c.seed();const U cache=origin?0x424F4B24u:0x425006E8u,old=c.m.peek(cache);rejected([&]{c.run();},"property offset guard or exact footer failure remains explicit");const bool supported=raw<=0x12000u||raw>=0xFFFFFF00u;check(c.m.peek(cache)==(supported?raw:old),"only exact supported raw offset domains publish their cache DWORD");check(c.m.cells.at(Case::entity+0x480)==(supported?0x10u:0u),"only supported offset reaches actual footer mutation");}
 for(U guard:{0x424FDDA0u,0x424FD7ACu,0x424B1C50u}){Case c(trace);c.m.put(0x424FDDA0,1);c.m.put(0x424FD7AC,1);c.m.put(0x424B1C50,1);c.skip_headers.insert(guard);c.run();c.normal();check(c.m.peek(guard)==0&&c.clips==1,"current header may skip only its own initializer using existing property data");}
 for(bool overflow:{false,true}){Case c(trace);c.m.put(0x424FDDA0,overflow?0x7FFFFFFF:0x80000000);c.m.put(0x45008,overflow?0x80000000:0x7FFFFFFF);c.run();c.normal();check((std::count(c.calls.begin(),c.calls.end(),0x4136FD0Du)!=0)==overflow,"signed epoch comparison handles opposite-sign overflow correctly");}
 for(U site:{0x4136F591u,0x4136F5CCu,0x4136F5E7u,0x4136F615u,0x4136F622u,0x4136F63Fu,0x4136FC6Fu,0x4136F9A4u,0x4136FD0Du,0x4136FDA5u,0x4136FDCCu,0x4136FE5Fu,0x4136FE86u,0x4136FEBEu,0x4136FECBu,0x4136FEDDu,0x4136FF15u,0x4136FF22u}){Case c(trace);c.throw_site=site;if(site==0x4136F9A4)c.m.put(0x425006E8,0);if(site==0x4136FD0D||site==0x4136FDA5||site==0x4136FE86||site==0x4136FEBE||site==0x4136FECB)c.m.put(0x424FDDA0,1);if(site==0x4136FDCC||site==0x4136FE5F||site==0x4136FEDD||site==0x4136FF15||site==0x4136FF22)c.m.put(0x424FD7AC,1);if(site==0x4136FE86||site==0x4136FEBE||site==0x4136FECB||site==0x4136FEDD||site==0x4136FF15||site==0x4136FF22)c.m.put(0x424B1C50,1);rejected([&]{c.run();},"actual named primitive failure propagates without guessed unwind");check(c.calls.back()==site&&c.m.peek(Case::entity+0x480)==0x76543210,"actual primitive failure preserves exact checked prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed joint poisons shared CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"failed joint poisons shared FP");}
 for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed_address=Case::output+0x24;c.m.prefix=prefix;rejected([&]{c.run();},"partial publication failure remains visible after preceding output stores");check(c.m.peek(Case::output)==0x14131211&&c.m.peek(Case::output+0x28)==0x3C3B3A39,"source publishes word28 before word24 and retains earlier chunks");}
 {Case c(trace);c.m.short_address=Case::end+8;rejected([&]{c.run();},"short reached endpoint input is explicit");check(c.calls.empty()&&c.cpu.exception_chain_head()==c.frame+0x160,"short input retains physical source FS0 prefix only");}
 {Case c(trace);auto invalid=c.parent;++invalid.phase.ordinal;rejected([&]{fc::trace_scalar_without_target_4136f1d0_with_abi_ordinary(invalid,c.cpu,c.fp,c.flags,c.components);},"forged entry rejected before prologue");check(c.m.writes.empty(),"invalid source entry has no writes");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed source CALL cannot be reused");}
 if(trace){Case c(true);c.m.put(0x7FFE0270,0xFFFFFFFF);c.m.put(0x7FFE026C,1);c.m.put(0x7FFE0274,0x01020304);c.m.put(0x7FFE0278,0x8000FF7F);U csr=0;row_hook=[&](U a,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState& numeric,fc::CandidateNativeConditionState& conditions){if(a==0x4136F2EE)csr=word(std::span<const std::uint8_t>(numeric.read_field({Field::Mxcsr,0},0,4).bytes.data(),4));if(a==0x4136F4AE){check(c.cpu.reg(R::Ecx).read()==520&&c.m.peek(c.frame+0x10)==0x79A719&&conditions.read(0x40)==0,"real integer checksum folds current DWORD bytes despite the wrapper-forced unequal continuation");const auto b=numeric.read_field({Field::Mxcsr,0},0,4);check(word({b.bytes.data(),4})==csr,"integer XMM unpack/add/shuffle block has no floating-point status effect");}};try{c.run();}catch(...){row_hook={};throw;}row_hook={};c.normal();check(c.clips==1,"forced wrapper JMP continues after the actual unequal checksum CMP");}
}
}
int main(){using namespace without_native_fixture;try{for(bool trace:{false,true}){warm(trace);current_and_failures(trace);}check(coverage.size()==768,"all768 selected without-target source instructions reached");std::ofstream out("scalar-without-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"without-target trace native: "<<checks<<" checks passed; "<<coverage.size()<<" of768 rows reached\n";return 0;}catch(const std::exception& e){std::cerr<<"without-target after "<<checks<<": "<<e.what()<<'\n';return 1;}}
