#include "fc/point_prescreen_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_fld32_fixture.hpp"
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

namespace prescreen_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
using Bytes=fc::CandidateNativeFpBytes;using Request=fc::CandidateNativeFpInstruction;
using Op=fc::CandidateNativeFpOpcode;using Entry=fc::CandidateNativePrimitiveEntry;
using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> reached;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure:std::runtime_error{Failure():std::runtime_error("authored prescreen boundary failure") {}};
template<class F>void rejected(F&& action,const char* reason){bool caught=false;try{action();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,reason);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> value){if(value.size()!=4)throw Failure{};U out=0;for(U n=0;n<4;++n)out|=U(value[n])<<(n*8u);return out;}
struct Memory final:fc::CandidateStorageEffects {
 struct Region{U base;std::vector<std::uint8_t> bytes;};
 std::vector<Region> regions{{0,std::vector<std::uint8_t>(0x10000u,0xA5u)},{0x30000u,std::vector<std::uint8_t>(0x70000u,0xA5u)},{0x42060000u,std::vector<std::uint8_t>(0x20000u,0xA5u)},{0x424A0000u,std::vector<std::uint8_t>(0xC0000u,0xA5u)}};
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
struct Operands final:fc::WrapperInstructionOperands {U instruction_operand_word(U)override{throw Failure{};}};
struct Backend final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeFld32Fixture fld;std::vector<Request> requests;std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Fld32)return fld.prepare_instruction(r,v);if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::Sqrtss||r.opcode==Op::Divss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);return ordinary.prepare_instruction(r,v);}
};
struct Config{bool direct=true,position_cold{},weapon_cold{},shared_cold{},skip_header{},throw_pow{};U entry_offset=0x40000u,kind=0,position_offset=0x600u,weapon_offset=0x700u,q=0x6000u,damage=100,weapon_word=31;};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects,fc::PointPrescreenNativeEffects {
 Case& c;explicit Effects(Case& value):c(value){}
 void thread_header_41da7c6a(const Entry&,const View&)override;void thread_footer_41da7ce4(const Entry&,const View&)override;void register_atexit_41da7e9b(const Entry&,const View&)override;void runtime_pow_42032780(const Entry&,const View&)override;
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override;void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,Data&,Effects&,Operands&,Backend&,fc::PointPrescreenNativeOrigins);
struct Case {
 static constexpr U point=0x58000u,actor=0x50000u,weapon=0x5A000u,entry_fs=0x12349876u;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Data data;Operands operands;Backend backend;Effects effects;Config config;fc::CandidateNativeCallBoundary parent;U bp;bool trace;std::vector<U> calls;fc::PointPrescreenNativeOrigins origins{};std::function<void(const Entry&)> at_pow;
 Case(bool traced_entry,Config c={}):cpu(m,{0x1000u,0x10000u,"authored prescreen and recovered adjustment frame envelope"},inputs,185),fp(fpin,185),flags(185),effects(*this),config(c),bp(c.q-8),trace(traced_entry){
  for(U r=0;r<8;++r)cpu.define_register(R(r),0x11111111u*(r+1));cpu.define_register(R::Esp,c.q);cpu.define_register(R::Ecx,point);cpu.define_exception_chain_head(entry_fs);parent=cpu.begin_call(0x41400000u,5);m.put(c.q,c.kind);
  m.put(0x424AFD68u,0x43000u);m.put(0x43000u,c.entry_offset);m.put(0x42518540u,3);m.put(0x4400Cu,0x45000u);m.put(0x45008u,0);
  m.put(0x424FD7ACu,c.position_cold?1u:0u);m.put(0x424B03B4u,c.weapon_cold?1u:0u);m.put(0x424B1C50u,c.shared_cold?1u:0u);m.put(0x424F4B24u,c.position_offset);m.put(0x424B0028u,c.weapon_offset);m.put(0x425051E0u,0x40000u);
  for(U offset:{0u,c.position_offset}){m.put(c.entry_offset+offset,0x40400000u);m.put(c.entry_offset+offset+4,0x40800000u);m.put(c.entry_offset+offset+8,0);}
  m.put(0x40000u+c.weapon_offset,c.direct?c.weapon_word:0);m.put(point,actor);m.put(point+8,0);m.put(point+12,0);m.put(point+16,0);m.put(point+0x20u+c.kind*4,0x40000000u);
  m.put(0x42505204u,weapon);m.put(weapon+0xF0u,c.damage);m.put(weapon+0x110u,0x3F000000u);m.put(weapon+0xF8u,0x3F000000u);m.put(0x4206DB50u,0x3F000000u);m.put(0x42077FB0u,0x3F800000u);
  m.put(actor+8,0x70000u);m.put(0x70024u,0x71000u);m.put(0x42500A0Cu,0);m.put(0x42500A14u,0x100u);m.put(0x42500A24u,0);m.put(0x42500A20u,0x200u);m.put(actor+0x100u,0);m.put(actor+0x200u,0);
  seed_properties();
 }
 void seed_properties(){m.put(0x424F4B04u,0x90000u);m.put(0x424F4B08u,0x90058u);m.put(0x424F4B0Cu,0x90058u);for(U n=0;n<2;++n){const U record=0x90000u+n*44,list=0x91000u+n*0x100u,p=0x95000u+n*0x100u;m.put(record,n?0xA6703EE9u:0x66A47C54u);m.put(record+0xCu,0);m.put(record+0x10u,list);m.put(record+0x14u,list+8);m.put(record+0x1Cu,0x94000u);m.put(record+0x20u,0x94000u);m.put(list,n?0xE443550Au:0xA07B2CB7u);m.put(list+4,p);m.put(p+0x2Cu,n?config.weapon_offset:config.position_offset);}}
 void opaque(U kind,const Entry& e,const View& before){
  const auto call=e.native().call;calls.push_back(call.instruction);check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"actual CALL continuation occupies physical stack");
  Phase phase;for(U n=0;n<8;++n)phase.gp[n]=e.reg(R(n)).read();phase.gp[U(R::Esp)]=call.entry_esp+4;phase.fs=0xE0000000u+U(call.phase.ordinal);
  FpPhase numeric=fpin.initial;for(auto key:keys())if(slot(key)<20)numeric.fields[slot(key)]=before.read_field(key,0,width(key));
  if(kind==0||kind==1){const U address=word(e.stack_bytes(call.entry_esp+4,4));m.put(address,kind==0&&!config.skip_header?0xFFFFFFFFu:0u);}
  if(kind==2)check(word(e.stack_bytes(call.entry_esp+4,4))==0x412E8B30u,"actual shared-table destructor pointer");
  if(kind==3){
   check(call.instruction==0x414794E1u,"only named pow source call");const auto first=e.stack_bytes(call.entry_esp+4,8),second=e.stack_bytes(call.entry_esp+12,8);check(word(first.first(4))==0&&word(first.subspan(4))==0x3FE00000u,"pow first physical argument is exact binary64 base");check(word(second.first(4))==0&&word(second.subspan(4))==0x400C0000u,"pow second physical argument follows actual grouped distance and affine exponent");
   set_word(numeric,{Field::X87StatusWord,0},0x3800u);set_word(numeric,{Field::X87TagWord,0},0x3FFFu);auto& raw=numeric.fields[slot({Field::X87PhysicalRegister,7})];raw.bytes[7]=0x80u;raw.bytes[8]=0xFEu;raw.bytes[9]=0x3Fu;
   if(at_pow)at_pow(e);if(config.throw_pow){m.put(0x425051E0u,0xDEADBEEFu);throw Failure{};}
  }
  if(kind==4){check(call.instruction==0x4136CC75u,"real armor source enters exact virtual24");phase.gp[U(R::Eax)]=0;}
  phase.stack=m.regions.front().bytes;inputs.phases.emplace(call.phase.ordinal,std::move(phase));fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,data,effects,operands,backend,origins);else fc::prescreen_point_414793d0_with_abi_ordinary(parent,cpu,fp,flags,data,effects,effects,effects,operands,backend,origins);}
 void normal(){check(cpu.reg(R::Esp).read()==config.q+4,"RET4 consumes its one physical formal");check(cpu.reg(R::Ebp).read()==0x44444444u&&cpu.reg(R::Ebx).read()==0x11111111u&&cpu.reg(R::Edi).read()==0x33333333u&&cpu.reg(R::Esi).read()==0x22222222u,"all four physical native saves are restored");check(cpu.exception_chain_head()==entry_fs,"actual saved FS0 is restored");const auto out=fp.read_field({Field::X87PhysicalRegister,7},0,10);check(out.bytes[7]==0xC8u&&out.bytes[8]==(config.direct?0x04u:0x05u)&&out.bytes[9]==0x40u,"independent finite raw80 direct50 or adjusted100 result");}
};
void Effects::thread_header_41da7c6a(const Entry& e,const View& v){c.opaque(0,e,v);}void Effects::thread_footer_41da7ce4(const Entry& e,const View& v){c.opaque(1,e,v);}void Effects::register_atexit_41da7e9b(const Entry& e,const View& v){c.opaque(2,e,v);}void Effects::runtime_pow_42032780(const Entry& e,const View& v){c.opaque(3,e,v);}void Effects::actor_virtual24_from_target(const Entry& e,const View& v,U table,U target){check(table==0x70000u&&target==0x71000u,"real armor captures vtable and target");c.opaque(4,e,v);}
}

#define FC_PRESCREEN_SOURCE_TRACE(va,cpu,fp,flags) (::prescreen_fixture::reached.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define prescreen_point_414793d0_with_abi_ordinary prescreen_point_414793d0_test_trace
#include "../src/point_prescreen_native.cpp"
#undef prescreen_point_414793d0_with_abi_ordinary
#undef FC_PRESCREEN_SOURCE_TRACE
namespace prescreen_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& flags,Data& data,Effects& effects,Operands& operands,Backend& backend,fc::PointPrescreenNativeOrigins origins){fc::prescreen_point_414793d0_test_trace(p,c,f,flags,data,effects,effects,effects,operands,backend,origins);}
}
int main(){using namespace prescreen_fixture;try{
 for(bool trace:{false,true}){
  for(bool direct:{false,true})for(U residue=0;residue<16;++residue){Config c;c.direct=direct;c.q+=residue;Case f(trace,c);f.run();f.normal();check(f.m.peek(f.bp-0x1Cu)==f.bp-0x30u,"actual 24-byte locals below three saved registers");check(f.m.peek(f.bp-0x14u)==0x414B4950u,"actual native handler word");}
  for(U cold:{1u,2u,3u})for(bool shared:{false,true})for(bool skip:{false,true}){Config c;c.position_cold=(cold&1)!=0;c.weapon_cold=(cold&2)!=0;c.shared_cold=shared;c.skip_header=skip;Case f(trace,c);f.run();check(f.cpu.reg(R::Esp).read()==c.q+4&&f.cpu.exception_chain_head()==Case::entry_fs,"cold source graph completes own frame and real RET4");check(!f.calls.empty(),"cold paths reached actual named primitives");}
  for(U offset:{1u,0x3FFFFu}){Config c;c.entry_offset=offset;Case f(trace,c);rejected([&]{f.run();},"entry opaque low-offset domain is rejected");check(f.backend.requests.empty()&&f.calls.empty(),"entry guard rejects before any FP or primitive");check(f.cpu.exception_chain_head()==f.bp-0x18u,"entry rejection retains installed source FS0 prefix");}
  {Config c;c.entry_offset=0;Case f(trace,c);f.run();f.normal();}
  for(U which:{0u,1u})for(U offset:{0x12001u,0xFFFFFEFFu}){Config c;c.position_cold=which==0;c.weapon_cold=which==1;if(which==0)c.position_offset=offset;else c.weapon_offset=offset;Case f(trace,c);rejected([&]{f.run();},"each property guard rejects exact opaque offset endpoints");check(f.cpu.reg(R::Eax).read()==offset,"rejected guard retains direct source property result");}
  {Config c;c.throw_pow=true;Case f(trace,c);rejected([&]{f.run();},"pow dependency failure retains actual source prefix");check(f.m.peek(0x425051E0u)==0xDEADBEEFu,"opaque algorithm side effect retained on failure");rejected([&]{(void)f.cpu.exception_chain_head();},"failed opaque pow poisons later ABI reads");check(f.m.peek(f.bp-0x18u)==Case::entry_fs,"failed pow retains physical saved FS0 bytes");check(f.m.peek(f.bp-0x20u)==0x42C80000u,"saved converted signed damage precedes pow call");}
  for(U address:{0x424AFD68u,0x43000u,0x42505204u,0x4206DB50u}){Case f(trace);f.m.short_address=address;rejected([&]{f.run();},"reached short native reads reject without zero fill");}
  for(U prefix=0;prefix<4;++prefix){Case f(trace);const U a=f.bp-0x14u;f.m.failed_address=a;f.m.write_prefix=prefix;const auto old=f.m.peek(a);rejected([&]{f.run();},"actual handler publication preserves per-byte failure prefix");auto expected=bytes(old),published=bytes(0x414B4950u);std::copy_n(published.begin(),prefix,expected.begin());check(std::equal(expected.begin(),expected.end(),f.m.bind_bytes(a,4).begin()),"published handler prefix and untouched suffix exact");}
  {Case f(trace);f.at_pow=[&](const Entry&){f.m.put(0x425051E0u,0x41000u);f.m.put(0x41000u+f.config.weapon_offset,31);};f.run();f.normal();check(f.m.read_count[0x41000u+f.config.weapon_offset]>0,"post-pow EBX table index read uses actual current global");}
  {Config c;c.direct=false;c.kind=2;Case f(trace,c);f.run();f.normal();check(std::count(f.calls.begin(),f.calls.end(),0x4136CC75u)==1,"prescreen adjustment directly enters recovered armor source");}
  for(U which:{0u,1u})for(U offset:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}){Config c;c.position_cold=which==0;c.weapon_cold=which==1;if(which==0)c.position_offset=offset;else c.weapon_offset=offset;Case f(trace,c);f.run();check(f.cpu.reg(R::Esp).read()==c.q+4,"both property guards admit unsigned endpoints and return normally");check(f.m.peek(which==0?0x424F4B24u:0x424B0028u)==offset,"property cache preserves full positive or negative offset bits");}
  {Config c;c.damage=0xFFFFFFFFu;Case f(trace,c);f.run();const auto out=f.fp.read_field({Field::X87PhysicalRegister,7},0,10);check(out.bytes[7]==0x80&&out.bytes[8]==0xFE&&out.bytes[9]==0xBF,"signed negative descriptor word returns literal minus one half raw80");const auto it=std::find_if(f.backend.requests.begin(),f.backend.requests.end(),[](const Request& r){return r.opcode==Op::Cvtsi2ss;});check(it!=f.backend.requests.end()&&word({it->captured_operand.bytes.data(),4})==0xFFFFFFFFu,"signed conversion receives all original bits");}
  {Config c;c.weapon_word=0x1001Fu;Case f(trace,c);f.m.short_address=c.q;f.run();f.normal();check(f.m.read_count[c.q]==0,"word-equals31 direct path skips genuinely unavailable formal argument");check(std::find(f.calls.begin(),f.calls.end(),0x4136CC75u)==f.calls.end(),"comparison consumes low16 and skips adjustment");}
  {Case f(trace);f.m.before_read=[&](U address,U width){if(address==f.bp-0x2Cu&&width==4)f.m.put(address,0x3F800000u);};f.run();const auto out=f.fp.read_field({Field::X87PhysicalRegister,7},0,10);check(out.bytes[7]==0x80&&out.bytes[8]==0xFF&&out.bytes[9]==0x3F,"final FLD freshly captures backing rather than reusing previous XMM scalar");}
  {Config c;c.direct=false;Case f(trace,c);f.origins.direct_result_load.virtual_instruction=0x72000001u;f.origins.adjusted_result_load.virtual_instruction=0x72000002u;f.origins.adjusted_result_load.code_selector=std::uint16_t{0x33};f.backend.observer=[&](const Request& r){if(r.opcode==Op::Fld32)check(r.origin.evidence_instruction==0x4137118Cu&&r.origin.virtual_instruction==0x72000002u&&r.origin.code_selector==std::uint16_t{0x33},"adjustment child receives only its distinct genuine origin");};f.run();f.normal();}
  {Case f(trace);f.origins.pow_result_store.virtual_instruction=0x71000001u;f.origins.direct_result_load.virtual_instruction=0x71000002u;f.backend.observer=[&](const Request& r){if(r.opcode==Op::Fstp32){check(r.origin.evidence_instruction==0x414794EEu&&r.origin.memory_token==f.bp-0x30u&&r.origin.virtual_instruction==0x71000001u,"pow FSTP keeps genuine origin and current physical destination");}if(r.opcode==Op::Fld32){check(r.origin.evidence_instruction==0x41479522u&&r.origin.memory_token==f.bp-0x2Cu&&r.origin.virtual_instruction==0x71000002u,"direct FLD keeps separately supplied origin and current source");}};f.run();f.normal();}
 }
 check(reached.size()==185,"all185 selected native source rows reached in authored fixtures");std::ofstream coverage("prescreen-coverage.txt");for(U va:reached)coverage<<std::hex<<va<<'\n';std::cout<<"native prescreen: "<<checks<<" checks passed; "<<reached.size()<<" selected rows\n";return 0;
}catch(const std::exception& e){std::cerr<<"native prescreen after "<<checks<<": "<<e.what()<<'\n';return 1;}}
