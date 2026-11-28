#include "fc/candidate_feedback_native.hpp"
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_context_generator.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_fld32_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace feedback_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
using Bytes=fc::CandidateNativeFpBytes;using Request=fc::CandidateNativeFpInstruction;
using Op=fc::CandidateNativeFpOpcode;using Entry=fc::CandidateNativePrimitiveEntry;
using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> reached;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure:std::runtime_error{Failure():std::runtime_error("authored Feedback boundary failure") {}};
template<class F>void rejected(F&& action,const char* reason){bool caught=false;try{action();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}catch(const fc::UnsupportedCandidateEntryStatePath&){caught=true;}catch(const fc::UnsupportedCandidateContextGeneratorPath&){caught=true;}check(caught,reason);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> value){if(value.size()!=4)throw Failure{};U out=0;for(U n=0;n<4;++n)out|=U(value[n])<<(n*8u);return out;}
struct Memory final:fc::CandidateStorageEffects {
 struct Region{U base;std::vector<std::uint8_t> bytes;};
 std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000u,0xA5u)},{0x30000u,std::vector<std::uint8_t>(0x70000u,0xA5u)},{0x42060000u,std::vector<std::uint8_t>(0x20000u,0xA5u)},{0x42262700u,std::vector<std::uint8_t>(0x100u,0xA5u)},{0x4223F000u,std::vector<std::uint8_t>(0x1000u,0xA5u)},{0x424A0000u,std::vector<std::uint8_t>(0xC0000u,0xA5u)}};
 std::map<U,U> read_count,write_count;std::optional<U> short_address,failed_address;U write_prefix{};std::function<void(U,U)> before_read;
 std::span<std::uint8_t> bind_bytes(U address,U count)override{for(auto& r:regions)if(W(address)>=r.base&&W(address)+count<=W(r.base)+r.bytes.size())return {r.bytes.data()+(address-r.base),count};throw std::runtime_error("unbound authored memory at "+std::to_string(address));}
 std::span<const std::uint8_t> read_bytes(U address,U count)override{++read_count[address];if(before_read)before_read(address,count);const auto b=bind_bytes(address,count);return short_address==address?b.first(count-1):b;}
 void write_bytes(U address,std::span<const std::uint8_t> value)override{++write_count[address];auto b=bind_bytes(address,U(value.size()));for(U n=0;n<value.size();++n){if(failed_address==address&&n==write_prefix)throw Failure{};b[n]=value[n];}}
 U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
 void put(U address,U value){const auto b=bytes(value);std::copy(b.begin(),b.end(),bind_bytes(address,4).begin());}
 U peek(U address){return word(bind_bytes(address,4));}
};
struct Phase{std::array<U,8> gp{};std::vector<std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
 std::map<W,Phase> phases;
 U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).gp[U(r)];}
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U address,U count)override{if(!phases.contains(p.ordinal)||W(address)+count>0x10000u)throw Failure{};return {phases.at(p.ordinal).stack.data()+address,count};}
 U exception_chain_head_at_entry()override{throw Failure{};}
 U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
struct FpPhase{std::array<Bytes,25> fields{};};
std::vector<Key> keys(){std::vector<Key> out{{Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0}};for(U n=0;n<8;++n)out.push_back({Field::X87PhysicalRegister,std::uint8_t(n)});for(U n=0;n<8;++n)out.push_back({Field::XmmRegister,std::uint8_t(n)});out.push_back({Field::Mxcsr,0});for(auto f:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})out.push_back({f,0});return out;}
U width(Key k){if(k.field==Field::X87PhysicalRegister)return 10;if(k.field==Field::XmmRegister)return 16;if(k.field==Field::Mxcsr||k.field==Field::X87InstructionPointer||k.field==Field::X87DataPointer)return 4;return 2;}
U slot(Key k){const auto all=keys();const auto it=std::find(all.begin(),all.end(),k);if(it==all.end())throw Failure{};return U(it-all.begin());}
void set_word(FpPhase& p,Key k,U value){auto& b=p.fields[slot(k)];b.size=std::uint8_t(width(k));for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(value>>(n*8u));}
struct FpInputs final:fc::CandidateNativeFpInputs {
 FpPhase initial;std::map<W,FpPhase> phases;
 FpInputs(){for(auto k:keys())initial.fields[slot(k)].size=std::uint8_t(width(k));set_word(initial,{Field::X87ControlWord,0},0x37Fu);set_word(initial,{Field::X87TagWord,0},0xFFFFu);set_word(initial,{Field::Mxcsr,0},0x1F80u);}
 std::span<const std::uint8_t> read(const FpPhase& p,Key k,U offset,U count){const auto& b=p.fields[slot(k)];if(offset+count>b.size)throw Failure{};return {b.bytes.data()+offset,count};}
 std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{return read(initial,k,o,n);}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{if(!phases.contains(p.ordinal))throw Failure{};return read(phases.at(p.ordinal),k,o,n);}
};
struct Data final:fc::CandidateEntryStateNativeData {U tls_array_word_for_fs2c_load(U)override{return 0x44000u;}};
struct Operands final:fc::WrapperInstructionOperands {std::vector<U> calls;U instruction_operand_word(U site)override{calls.push_back(site);if(site==0x41B72A98u||site==0x413FEA3Cu)return 0x68000;throw Failure{};}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeFld32Fixture fld;fc::fixtures::UcomissFixtureFp comparison;std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::Ucomiss)return comparison.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Common final:fc::CandidateEntryCollectionEffects {
 U page=0x80000;
 fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}
 U thread_epoch(U)override{throw Failure{};}U peb_object()override{return page;}
 U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}
 U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}
 U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}
 U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}
 void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Config{U q=0x6000,mask=0,threshold=50,minimum=50,bypass=1,entry_flags=0;};
struct Case;
struct Effects final:fc::CandidateFeedbackQueryNativeEffects,fc::CandidateResourceCrtNativeEffects,
 fc::PointScalarArmorNativeEffects,fc::PointPrescreenNativeEffects,
 fc::TargetFeedbackCompactNativeEffects,fc::CandidateFeedbackCachedReaderNativeEffects,
 fc::TargetFeedbackReaderNativeEffects,fc::CandidateEntityHandleNativeEffects,fc::TargetFeedbackCollectionNativeEffects,
 fc::CandidatePointerInsertNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){}
 void finish(const Entry&,const View&,U extra=0,std::optional<U> eax={});
 void virtual28_from_target(const Entry&,const View&,U,U)override;
 void virtual20_from_target(const Entry&,const View&,U,U)override;
 void thread_header_41da7c6a(const Entry&,const View&)override{throw Failure{};}
 void thread_footer_41da7ce4(const Entry&,const View&)override{throw Failure{};}
 void register_atexit_41da7e9b(const Entry&,const View&)override{throw Failure{};}
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
 void runtime_pow_42032780(const Entry&,const View&)override;
 void collect_414c3840(const Entry&,const View&)override;
 void release_41da7be5(const Entry&,const View&)override;
 void terminal_42028cef(const Entry&,const View&)override{throw Failure{};}
 void reader_413fe970(const Entry&,const View&)override;
 void virtual10_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
 void selection_41348a60(const Entry&,const View&)override{throw Failure{};}
 void predicate_413353e0(const Entry&,const View&)override{throw Failure{};}
 void update_413fd8f0(const Entry&,const View&)override{throw Failure{};}
 void grow_insert_412f0f50(const Entry&,const View&)override{throw Failure{};}
 void append_41335240(const Entry&,const View&)override{throw Failure{};}
 void destroy_412a25c0(const Entry&,const View&)override{throw Failure{};}
 void runtime_fmod_42031040(const Entry&,const View&)override{throw Failure{};}
 void runtime_atan2_4202f7d0(const Entry&,const View&)override{throw Failure{};}
 void atan2_4202f7d0(const Entry&,const View&)override{throw Failure{};}
 void fmod_42031040(const Entry&,const View&)override{throw Failure{};}
 void grow_412f0f50(const Entry&,const View&)override{throw Failure{};}
 void allocate_41da7b7c(const Entry&,const View&)override{throw Failure{};}
 void copy_4200c9a0(const Entry&,const View&)override{throw Failure{};}
 void length_failure_412a24c0(const Entry&,const View&)override{throw Failure{};}
 void invalid_header_42028cef(const Entry&,const View&)override{throw Failure{};}
};
struct Case {
 static constexpr U candidate=0x58000,actor=0x50000,entry=0x78000,descriptor=0x5A000;
 static constexpr U engine=0x68000,actor_table=0x70000,engine_table=0x69000,cookie=0xC39A6271;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
 fc::CandidateNativeConditionState flags;Common common;Data data;Operands operands;Backend backend;Effects effects;
 fc::CandidateFeedbackCacheNativeComponents caches;
 std::optional<fc::CandidatePointerInsertNativeComponents> source_growth;
 std::optional<fc::TargetFeedbackCollectionNativeComponents> source_collection;
 std::optional<fc::TargetFeedbackCompactNativeComponents> source_compact;
 std::optional<fc::TargetFeedbackReaderNativeComponents> source_reader;
 std::optional<fc::CandidateFeedbackCacheBaselineNativeComponents> source_caches;
 Config config;fc::CandidateNativeCallBoundary parent;
 fc::CandidateFeedbackNativeOrigins origins{};U bp,frame;bool trace;std::vector<U> calls;
 std::function<void(const Entry&)> at_query,at_pow,at_reader;
 U throw_site=0,pow_kind=0;bool corrupt_cookie=false;std::optional<U> pow_status;
 Case(bool tracing,Config cfg={}):cpu(m,{0x1000,0x10000,"authored Feedback/query/prescreen/cache frames"},inputs,8300),
  fp(fpin,8300),flags(8300),effects(*this),caches{data,effects,effects,effects,effects},config(cfg),
  bp(cfg.q-8),frame(((cfg.q-20)&~7u)-0x168),trace(tracing){
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));
  cpu.define_register(R::Esp,cfg.q);cpu.define_register(R::Ecx,candidate);cpu.define_exception_chain_head(0x12349876);
  parent=cpu.begin_call(0x41400000,5);m.put(cfg.q,0x93000);m.put(0x42262700,cookie);
  m.put(common.page+0xA8,0x20);for(U offset:{0xA4u,0xB8u,0xBCu,0x64u})m.put(common.page+offset,0);
  m.put(candidate,actor);m.put(candidate+4,entry);m.put(candidate+0x4C,7);
  m.put(candidate+0x50,cfg.minimum);m.put(candidate+0x54,cfg.threshold);m.put(candidate+0x58,cfg.mask);
  m.put(candidate+8,0);m.put(candidate+12,0);m.put(candidate+16,0);
  m.put(candidate+0x28,0x3F800000);m.put(candidate+0x2C,0x3F800000);
  m.put(candidate+0xE0,0xA1A2A3A4);m.put(candidate+0xDC,0xB1B2B3B4);m.put(candidate+0xE4,0xC1C2C3C4);
  m.put(actor+8,actor_table);m.put(actor_table+0x28,0x71000);m.put(engine,engine_table);m.put(engine_table+0x20,0x72000);
  m.put(0x424AFD68,0x43000);m.put(0x43000,0x40000);m.put(0x42518540,3);
  m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424FD7AC,0);m.put(0x424F4B24,0x600);
  m.put(0x40600,0x40400000);m.put(0x40604,0x40800000);m.put(0x40608,0);
  m.put(0x42505204,descriptor);m.put(descriptor+0xF0,100);m.put(descriptor+0x110,0x3F000000);
  m.put(0x4206DB50,0x3F000000);m.put(0x42077FB0,0x3F800000);
  m.put(0x425051E0,0x40000);m.put(0x424B03B4,0);m.put(0x424B0028,0x700);m.put(0x40700,31);
  m.put(entry+0xB0,cfg.entry_flags);m.put(entry+0x50,0x12345678);m.put(entry+0x54,23);
  m.put(entry+0x8C,0x87654321);m.put(entry+0x58,5);m.put(entry+0x4C,23);m.put(0x424F4B18,23);
  m.put(0x424F639C,0x70000);m.put(0x705EC,0x01010101);m.put(0x996D4,0);m.put(0x4223FE60,0);m.put(0x424B1C98,0x88000);
 }
 void enable_source_caches(){
  source_growth.emplace(fc::CandidatePointerInsertNativeComponents{effects});
  source_collection.emplace(fc::TargetFeedbackCollectionNativeComponents{data,effects,effects,effects,backend});
  source_compact.emplace(fc::TargetFeedbackCompactNativeComponents{*source_collection,effects,*source_growth});
  source_reader.emplace(fc::TargetFeedbackReaderNativeComponents{common,data,effects,effects,effects,effects,effects,effects,operands,backend});
  source_caches.emplace(fc::CandidateFeedbackCacheBaselineNativeComponents{caches,*source_compact,*source_reader});
 }
 void run();
 void normal(bool qualified){
  check(cpu.reg(R::Esp).read()==config.q+4,"Feedback physical RET4 and stack balance");
  check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"Feedback restores real saved registers");
  check(m.bind_bytes(candidate+0x19,1)[0]==U(qualified),"literal qualification byte");
  check(m.peek(entry+0xB0)==(qualified?config.entry_flags|0x400u:config.entry_flags&~0x400u),"entry qualification bit preserves unrelated flags");
 }
};
void Effects::finish(const Entry& e,const View& before,U extra,std::optional<U> eax){
 const auto call=e.native().call;Phase returned;
 for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();
 returned.gp[U(R::Esp)]=call.entry_esp+4+extra;if(eax)returned.gp[U(R::Eax)]=*eax;
 returned.fs=c.cpu.exception_chain_head();returned.stack=c.m.regions.front().bytes;
 FpPhase numeric=c.fpin.initial;for(auto key:keys())if(slot(key)<20)numeric.fields[slot(key)]=before.read_field(key,0,width(key));
 if(call.instruction==0x414794E1){set_word(numeric,{Field::X87StatusWord,0},c.pow_status.value_or(0x3800));set_word(numeric,{Field::X87TagWord,0},0x3FFF);auto& raw=numeric.fields[slot({Field::X87PhysicalRegister,7})];raw.bytes[7]=0x80;raw.bytes[8]=0xFE;raw.bytes[9]=0x3F;if(c.pow_kind){raw.bytes[7]=c.pow_kind==1?0xC0:0x80;raw.bytes[8]=0xFF;raw.bytes[9]=0x7F;set_word(numeric,{Field::X87TagWord,0},0xBFFF);}}
 c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
void Effects::virtual28_from_target(const Entry& e,const View& before,U table,U target){
 check(table==Case::actor_table&&target==0x71000&&e.reg(R::Ecx).read()==Case::actor+8,"real query virtual28 captures table/target/receiver");
 c.calls.push_back(e.native().call.instruction);if(c.throw_site==e.native().call.instruction)throw Failure{};finish(e,before,0,0x12345678);
}
void Effects::virtual20_from_target(const Entry& e,const View& before,U table,U target){
 if(e.native().call.instruction==0x413FEA7Cu){
  check(table==Case::engine_table&&target==0x72000&&e.reg(R::Ecx).read()==Case::engine,"real larger reader captures runtime-bound engine and target");
  check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==7,"actual larger reader target argument");
  const U out=word(e.stack_bytes(e.native().call.entry_esp+8,4));const std::array<std::uint8_t,1> value{1};e.native().storage.write_bytes(out+0x13C,value);
  c.calls.push_back(e.native().call.instruction);finish(e,before,8,1);return;
 }
 check(table==Case::engine_table&&target==0x72000&&e.reg(R::Ecx).read()==Case::engine,"real query virtual20 captures table/target/receiver");
 check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0x12345678,"query forwards actual virtual28 EAX");
 const U out=word(e.stack_bytes(e.native().call.entry_esp+8,4));check(out==c.frame+8,"query receives actual Feedback output scratch");
 const std::array<std::uint8_t,1> bypass{static_cast<std::uint8_t>(c.config.bypass)};e.native().storage.write_bytes(out+0x13C,bypass);
 c.calls.push_back(e.native().call.instruction);if(c.at_query)c.at_query(e);if(c.corrupt_cookie)c.m.put(c.frame+0x160,0);
 if(c.throw_site==e.native().call.instruction)throw Failure{};finish(e,before,8);
}
void Effects::runtime_pow_42032780(const Entry& e,const View& before){
 c.calls.push_back(e.native().call.instruction);
 check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0&&word(e.stack_bytes(e.native().call.entry_esp+8,4))==0x3FE00000,"prescreen owns actual binary64 power base");
 if(c.at_pow)c.at_pow(e);if(c.throw_site==e.native().call.instruction)throw Failure{};finish(e,before);
}
void Effects::collect_414c3840(const Entry& e,const View& before){
 const auto call=e.native().call;c.calls.push_back(call.instruction);
 check(call.instruction==0x413FE7D4u&&e.reg(R::Ecx).read()==0x88000u+7u*68u,"actual compact collector receives current target slot");
 const U descriptor=word(e.stack_bytes(call.entry_esp+4,4));
 check(word(e.stack_bytes(call.entry_esp+8,4))==Case::entry&&word(e.stack_bytes(call.entry_esp+12,4))==0,"collector context and optional argument are real physical words");
 const auto put=[&](U address,U value){const auto b=bytes(value);e.native().storage.write_bytes(address,b);};
 put(descriptor,0x90000);put(descriptor+4,0x90004);put(descriptor+8,0x90004);put(0x90000,0x91000);put(0x91014,1);put(0x9101C,1);put(0x91028,1);put(0x91030,0xCAFEBABE);
 finish(e,before,12,0x88776655);
}
void Effects::release_41da7be5(const Entry& e,const View& before){
 c.calls.push_back(e.native().call.instruction);
 check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0x90000&&word(e.stack_bytes(e.native().call.entry_esp+8,4))==4,"real compact release has current allocation and size");finish(e,before,0,0xDDEEFFAA);
}
void Effects::reader_413fe970(const Entry& e,const View& before){
 if(c.source_caches)throw Failure{};
 c.calls.push_back(e.native().call.instruction);const U address=word(e.stack_bytes(e.native().call.entry_esp+16,4));
 const auto value=bytes(0x55AA);e.native().storage.write_bytes(address,value);if(c.at_reader)c.at_reader(e);
 if(c.throw_site==e.native().call.instruction)throw Failure{};finish(e,before,16,0x55667788);
}
}

#define FC_FEEDBACK_SOURCE_TRACE(va,cpu,fp,flags) (::feedback_fixture::reached.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define prepare_candidate_feedback_with_abi_baseline_ordinary prepare_candidate_feedback_test_trace
#include "../src/candidate_feedback_native.cpp"
#undef prepare_candidate_feedback_with_abi_baseline_ordinary
#undef FC_FEEDBACK_SOURCE_TRACE
namespace feedback_fixture {
void Case::run(){
 if(source_caches){
  if(trace)fc::prepare_candidate_feedback_test_trace(parent,cpu,fp,flags,common,effects,data,effects,effects,effects,*source_caches,operands,backend,origins);
  else fc::prepare_candidate_feedback_with_abi_baseline_ordinary(parent,cpu,fp,flags,common,effects,data,effects,effects,effects,*source_caches,operands,backend,origins);
  return;
 }
 if(trace)fc::prepare_candidate_feedback_test_trace(parent,cpu,fp,flags,common,effects,data,effects,effects,effects,caches,operands,backend,origins);
 else fc::prepare_candidate_feedback_with_abi_baseline_ordinary(parent,cpu,fp,flags,common,effects,data,effects,effects,effects,caches,operands,backend,origins);
}
}
int main(){using namespace feedback_fixture;try{
 for(bool trace:{false,true}){
  for(U mask:{0u,2u,4u,6u})for(U threshold:{49u,50u,51u})for(U minimum:{49u,50u,51u}){
   Config cfg;cfg.mask=mask;cfg.threshold=threshold;cfg.minimum=minimum;Case f(trace,cfg);f.run();
   const bool qualified=mask!=0&&threshold<=50&&minimum<=50;f.normal(qualified);
   check(f.m.peek(Case::candidate+0xE0)==0&&f.m.peek(Case::candidate+0xDC)==0&&f.m.peek(Case::candidate+0xE4)==0,"captured query bypass follows initial clears and qualification");
   const U powers=U(std::count(f.calls.begin(),f.calls.end(),0x414794E1u));
   check(powers==(mask==0?0u:(mask==6&&!qualified?2u:1u)),"actual reached kind3/kind2 source calls");
  }
  for(U residue=0;residue<16;++residue){Config cfg;cfg.q+=residue;cfg.bypass=0;Case f(trace,cfg);f.run();f.normal(false);check(f.m.peek(Case::candidate+0xE0)==0&&f.m.peek(Case::candidate+0xDC)==0&&f.m.peek(Case::candidate+0xE4)==0,"disabled real cache sources publish their actual cleared selections");}
  {Config cfg;cfg.mask=4;cfg.bypass=0;cfg.entry_flags=0x60;Case f(trace,cfg);f.enable_source_caches();f.m.put(Case::entry+0x4C,0);f.run();f.normal(true);check(f.m.peek(Case::candidate+0xE0)==0x12345678&&f.m.peek(Case::candidate+0xDC)==0&&f.m.peek(Case::candidate+0xE4)==0,"new Feedback baseline enters real larger reader and preserves compact cache hit");check(std::count(f.calls.begin(),f.calls.end(),0x413FEA7Cu)==1&&std::count(f.calls.begin(),f.calls.end(),0x413F3AA4u)==0,"real reader source enters only actual engine boundary, never completed reader callback");}
  {Config cfg;cfg.bypass=0;cfg.entry_flags=0x60;Case f(trace,cfg);f.run();f.normal(false);check(f.m.peek(Case::candidate+0xE0)==0x12345678&&f.m.peek(Case::candidate+0xDC)==0x87654321&&f.m.peek(Case::candidate+0xE4)==5,"enabled real cache hits publish distinct raw selections and retained reason");check(f.calls==std::vector<U>({0x41B72AC8u,0x41B72AD1u}),"cache hits skip collection and larger algorithm");}
  {Config cfg;cfg.bypass=0;cfg.entry_flags=0x60;Case f(trace,cfg);f.m.put(Case::entry+0x54,0);f.m.put(Case::entry+0x4C,0);f.run();f.normal(false);check(f.m.peek(Case::candidate+0xE0)==0xCAFEBABE&&f.m.peek(Case::candidate+0xDC)==0x55667788&&f.m.peek(Case::candidate+0xE4)==0x55AA,"connected compact policy and authored native larger boundary publish distinct raw results");check(f.m.peek(Case::entry+0x50)==0xCAFEBABE&&f.m.peek(Case::entry+0x8C)==0x55667788,"both real wrappers publish child results to cache cells");}
  {Case f(trace);f.at_query=[&](const Entry&){f.m.put(Case::candidate+0x58,4);};f.run();f.normal(true);check(std::count(f.calls.begin(),f.calls.end(),0x414794E1u)==1,"query output mutations precede fresh qualification reads");}
  {Config cfg;cfg.mask=6;cfg.minimum=51;Case f(trace,cfg);U called=0;f.at_pow=[&](const Entry&){if(++called==1)f.m.put(Case::candidate+0x58,0);};f.run();f.normal(false);check(called==1,"failed first kind rereads current flag before second kind");}
  {Config cfg;cfg.mask=4;Case f(trace,cfg);f.at_pow=[&](const Entry&){f.m.put(Case::candidate+0xE0,0xCAFEBABE);};f.run();f.normal(true);check(f.m.peek(Case::candidate+0xE0)==0xCAFEBABE,"later native call may change initially cleared output without extra reset");}
  {Config cfg;cfg.mask=6;cfg.threshold=0;cfg.minimum=0;Case f(trace,cfg);f.pow_kind=1;f.run();f.normal(false);check(std::none_of(f.backend.requests.begin(),f.backend.requests.end(),[](const Request& r){return r.opcode==Op::Cvttss2si;}),"unordered real prescreen results skip both truncating conversions");const auto status=f.fp.read_field({Field::Mxcsr,0},0,4);check((word({status.bytes.data(),4})&1u)==0,"quiet NaN comparison path adds no conversion invalid flag");}
  {Config cfg;cfg.mask=4;cfg.threshold=0;cfg.minimum=0x80000000u;Case f(trace,cfg);f.pow_kind=2;f.run();f.normal(true);check(std::count_if(f.backend.requests.begin(),f.backend.requests.end(),[](const Request& r){return r.opcode==Op::Cvttss2si;})==1,"infinite real prescreen result reaches actual integer conversion");const auto status=f.fp.read_field({Field::Mxcsr,0},0,4);check((word({status.bytes.data(),4})&1u)!=0,"conversion indefinite and sticky invalid retained through source signed comparison");}
  for(U site:{0x41B72AC8u,0x41B72AD1u,0x414794E1u}){Config cfg;cfg.mask=4;Case f(trace,cfg);f.throw_site=site;rejected([&]{f.run();},"actual named failure escapes at reached child");rejected([&]{(void)f.cpu.reg(R::Eax).read();},"opaque failure poisons current ABI metadata");}
  {Case f(trace);f.corrupt_cookie=true;rejected([&]{f.run();},"actual Feedback cookie failure retained");check(f.m.bind_bytes(Case::candidate+0x19,1)[0]==0,"cookie failure follows completed qualification publication");}
  {Case f(trace);f.m.short_address=f.frame+0x144;rejected([&]{f.run();},"short physical query output byte rejected");check(f.m.peek(Case::candidate+0xE0)==0xA1A2A3A4,"query output acquisition precedes first clear");}
  for(U prefix=0;prefix<4;++prefix){Case f(trace);f.m.failed_address=Case::candidate+0xE0;f.m.write_prefix=prefix;rejected([&]{f.run();},"partial initial clear keeps exact publication prefix");check(f.m.peek(Case::candidate+0xDC)==0xB1B2B3B4,"failed first clear precedes second clear");}
 }
 check(reached.size()==83,"all83 selected Feedback instructions reached");std::ofstream coverage("feedback-native-coverage.txt");for(U va:reached)coverage<<std::hex<<va<<'\n';
 std::cout<<"Feedback native: "<<checks<<" checks passed; "<<reached.size()<<" selected rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"Feedback native after "<<checks<<": "<<e.what()<<'\n';return 1;}}
