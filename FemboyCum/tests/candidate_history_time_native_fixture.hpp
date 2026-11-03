#pragma once
#include "fc/candidate_history_time_native.hpp"
#include "candidate_context_generator_native_fixture.hpp"
#include <set>
namespace fc::history_time_test {
void run(unsigned,const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
 CandidateEntryCollectionEffects&,CandidateHistoryTimeNativeComponents&,WrapperInstructionOperands&,std::vector<std::uint32_t>&);
}
namespace {
std::set<U> all_time_rows;
unsigned public_time_invocations{},public_time_successes{},traced_time_invocations{},helper_invocations{};
struct TimeFixture:NativeFixture,fc::CandidateEntryStateNativeData,fc::CandidateHistoryTimeNativeEffects {
 static constexpr U P=S+0x800u,CONFIG=0x620000u,NETWORK=0x630000u,ENGINE=0x640000u,TABLE=0x641000u;
 fc::CandidateHistoryTimeNativeComponents time{components,*this,*this};
 U auxiliary=bits(250.0f),last_eax{},last_esp{},last_fs{},last_bp{},last_si{},last_di{},last_bx{};
 std::vector<U> time_rows;std::vector<std::pair<U,U>> directional_reads,directional_writes;
 std::function<void(U,U)> before_read,after_write;
 std::function<void(const Entry&)> on_float;
 std::function<void(Abi&,Boundary&)> before_entry;
 std::function<void(Abi&)> after_entry,on_failure;
 std::optional<U> short_read,failed_write,missing_phase_stack,missing_tls;
 std::optional<Reg> unbound;
 bool deny_reads{};unsigned float_calls{};U expected_float_table=TABLE,expected_float_target=0x5030u;
 TimeFixture(){
  region(CONFIG,0x1000u);region(NETWORK,0x5000u);region(ENGINE,0x100u);region(TABLE,0x100u);
  put(0x424AFD68u,G+0x700u);put(G+0x700u,0);put(0x424B03D4u,G+0x720u);put(G+0x720u,321u);
  put(0x424B0020u,G+0x710u);put(G+0x710u,123u);
  put(0x424F639Cu,CONFIG);put(0x4223F428u,NETWORK);put(CONFIG+0xB48u,MODEL);
  byte(MODEL+0x18Cu,0);put(MODEL+0x184u,1);put(MODEL+0xC8u,8);
  put(0x424B0028u,0x20u);byte(ACTOR+0x20u,2);byte(ACTOR+0x21u,0);put(0x425009A8u,0x24u);byte(ACTOR+0x24u,0);
  put(0x42506CC4u,ENGINE);put(ENGINE,TABLE);put(TABLE+0x30u,expected_float_target);
  put(0x4205AA00u,0x3A83126Fu);put(0x424B1C74u,100);put(0x424F4B7Cu,10);
  put(NETWORK+0x4D2Cu,10);put(NETWORK+0x4D30u,2);put(0x424F7E98u+10u*0x98u,0xFFFFFFFFu);
 }
 void enabled(){byte(0x42500974u,1);put(0x42500660u,5);}
 U tls_array_word_for_fs2c_load(U site) override {
  if(missing_tls==site)throw fc::UnsupportedCandidateNativeAbiPath("missing reached Time TLS input");
  return NativeFixture::tls_array_word_for_fs2c_load(site);
 }
 std::span<const std::uint8_t> read_bytes(U a,U n)override{
  directional_reads.emplace_back(a,n);if(before_read)before_read(a,n);
  if(deny_reads)throw fc::UnsupportedCandidateNativeAbiPath("write-only source prefix");
  auto out=NativeFixture::read_bytes(a,n);if(short_read&&a<=*short_read&&std::uint64_t(*short_read)<std::uint64_t(a)+n)return out.first(n-1);return out;
 }
 void write_bytes(U a,std::span<const std::uint8_t> v)override{
  directional_writes.emplace_back(a,static_cast<U>(v.size()));if(failed_write&&a<=*failed_write&&std::uint64_t(*failed_write)<std::uint64_t(a)+v.size())throw fc::UnsupportedCandidateNativeAbiPath("rejected source write");
  NativeFixture::write_bytes(a,v);if(after_write)after_write(a,static_cast<U>(v.size()));
 }
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count)override{
  if(missing_phase_stack&&token<=*missing_phase_stack&&std::uint64_t(*missing_phase_stack)<std::uint64_t(token)+count)throw fc::UnsupportedCandidateNativeAbiPath("missing actual phase stack bytes");
  return NativeFixture::stack_bytes_after_call(phase,token,count);
 }
 U float_virtual30_binary32_from_target(const Entry& entry,U table,U target)override{
  ++float_calls;check(table==expected_float_table&&target==expected_float_target,"Time virtual30 captured exact table and target");
  check(receiver(entry)==ENGINE,"Time virtual30 actual receiver");const auto call=entry.native().call;
  check(call.return_eip-call.instruction==2&&read_word(entry,call.entry_esp)==call.return_eip,"Time actual two-byte CALL-EAX writes return word");
  if(on_float)on_float(entry);primitive_sites.push_back(call.instruction);
  auto phase=std::make_unique<Phase>(entry,active->exception_chain_head(),regions.at(STACK_BEGIN));
  if(after_phase)after_phase(*phase);phases.emplace(call.phase.ordinal,std::move(phase));return auxiliary;
 }
 void run(unsigned route,U argument=ACTOR,bool public_entry=true){
  Abi abi(*this,{STACK_BEGIN,std::uint64_t(STACK_BEGIN)+STACK_SIZE,"complete authored Time CPU stack"},*this,0xABC0u);active=&abi;
  for(Reg reg:{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp})if(unbound!=reg)abi.define_register(reg,0xA0A00000u+static_cast<U>(reg));
  abi.define_register(Reg::Esp,P);if(route)abi.push_word(argument);auto call=abi.begin_call(0x41001000u,5);if(before_entry)before_entry(abi,call);
  try{
   if(public_entry&&route==0){++public_time_invocations;fc::candidate_history_time_with_abi_baseline_ordinary(call,abi,*this,time,*this);++public_time_successes;}
   else {if(route==0)++traced_time_invocations;else ++helper_invocations;fc::history_time_test::run(route,call,abi,*this,time,*this,time_rows);}
   last_eax=abi.reg(Reg::Eax).read();last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();
   last_bp=abi.reg(Reg::Ebp).read();last_si=abi.reg(Reg::Esi).read();last_di=abi.reg(Reg::Edi).read();last_bx=abi.reg(Reg::Ebx).read();
   if(after_entry)after_entry(abi);
  }catch(...){all_time_rows.insert(time_rows.begin(),time_rows.end());if(on_failure)on_failure(abi);active=nullptr;throw;}
  all_time_rows.insert(time_rows.begin(),time_rows.end());active=nullptr;
 }
 bool reached(U va)const{return std::find(time_rows.begin(),time_rows.end(),va)!=time_rows.end();}
 void preserved(unsigned route){check(last_esp==P-(route?4u:0u),"Time plain RET leaves real argument for caller cleanup");check(last_fs==entry_fs,"Time graph restores virtual FS0");
  check(last_bp==0xA0A00003u&&last_si==0xA0A00001u&&last_di==0xA0A00002u&&last_bx==0xA0A00000u,"Time graph consumes actual saved GP cells");}
 static U tick_frame(){return ((P-0x18u)&~15u)-0x90u;}
};
template<class F>void expect_failure(F&& f){bool failed{};try{f();}catch(const std::exception&){failed=true;}check(failed,"required native Time failure");}
}
