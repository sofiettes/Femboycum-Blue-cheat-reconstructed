#include "runtime_math_context_link_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// Selected caller source only. Lower effects are sparse explicit packets;
// independent literal paths/flags and ordered publications are not a lower algorithm.
namespace link_test {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using PhaseId=CandidateNativeCallPhase;using Call=CandidateNativeCallBoundary;
using Context=CandidateNativeMathReporterContext;using Evidence=RuntimeMathContextLinkNativeEvidenceCallee;
using Field=CandidateNativeFpField;using Bytes=std::vector<std::uint8_t>;
constexpr U Return=0x4203DFE7u,BP=0x11223344u,SI=0x55667788u,DI=0xF00DCAFEu;
constexpr U G=0x4252870Cu,Sentinel=0x424AE0D8u,All=0x8D5u,Logical=0x8C5u,New0=0x00325678u;
constexpr U First=0x4203DDC8u,Middle=0x4203DDE7u,Last=0x4203DDF9u;
std::size_t checks{};U ordinary_anchors{},observer_anchors{};bool constructed{};
const char* stage="not executed";using Edge=std::pair<U,U>;
std::set<U> positive_rows,constructed_rows;std::set<Edge> positive_edges,constructed_edges;
std::function<void(U)> active_trace;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct LowerFailure{};struct Stop{};
void check(bool v,const char* why){++checks;if(!v)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct Flags{U known{},value{};bool operator==(const Flags&)const=default;};
Flags flags_of(CandidateNativeConditionState& state){(void)state.read(0);Flags out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=state.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
U parity(U v){U ones=0;for(U i=0;i<8;++i)ones+=(v>>i)&1;return ones%2==0?4u:0u;}
Flags subtraction(U left,U right){const U result=left-right;const W exact=W(left)+W(0xFFFFFFFFu-right)+1;
 const U overflow=(((left>>31)!=(right>>31))&&((result>>31)!=(left>>31)))?0x800u:0u;
 return {All,((exact>>32)?0u:1u)|overflow|((left%16<right%16)?0x10u:0u)|parity(result)|(result==0?0x40u:0u)|((result>>31)?0x80u:0u)};}
Flags logical(U value){return {Logical,parity(value)|(value==0?0x40u:0u)|((value>>31)?0x80u:0u)};}
Bytes bytes(U v){return {std::uint8_t(v),std::uint8_t(v>>8),std::uint8_t(v>>16),std::uint8_t(v>>24)};}
struct Event{U pc,token;bool write,inspection,materialization,external;Bytes data;U completed;};
struct Write{U token,value;};
struct Memory final:CandidateStorageEffects{
 std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;
 std::map<U,U> source_reads;U site{},short_token{},short_site{},fail_site{},fail_token{},prefix{};
 bool inspecting{};std::optional<std::pair<U,Bytes>> pending_import;
 std::vector<std::pair<U,Bytes>> import_events;
 std::function<void(U)> after_read;
 void seed(U at,U value){const auto b=bytes(value);for(U i=0;i<4;++i)cells[at+i]=b[i];}
 void effect(U at,U value){const auto b=bytes(value);events.push_back({site,at,true,false,false,true,b,4});for(U i=0;i<4;++i)cells[at+i]=b[i];}
 void erase(U at){for(U i=0;i<4;++i)cells.erase(at+i);}
 bool absent(U at)const{for(U i=0;i<4;++i)if(cells.contains(at+i))return false;return true;}
 U peek(U at)const{U v=0;for(U i=0;i<4;++i)v|=U(cells.at(at+i))<<(8*i);return v;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional link fixture only");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(!inspecting)++source_reads[at];buffer.clear();for(U i=0;i<count;++i){if(!cells.contains(at+i))throw UnsupportedCandidateNativeAbiPath("genuinely absent link byte");buffer.push_back(cells.at(at+i));}
  if(!inspecting&&at==short_token&&(!short_site||site==short_site))buffer.pop_back();
  events.push_back({site,at,false,inspecting,false,false,buffer,U(buffer.size())});if(!inspecting&&after_read)after_read(at);return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> input)override{
  const Bytes captured(input.begin(),input.end());const bool mat=bool(pending_import);
  if(mat){check(pending_import->first==at&&pending_import->second==captured,"phase import is exactly its independently supplied span");pending_import.reset();import_events.push_back({at,captured});}
  events.push_back({site,at,true,inspecting,mat,false,captured,0});const auto index=events.size()-1;
  for(U i=0;i<captured.size();++i){if(!mat&&fail_site&&site==fail_site&&(!fail_token||at==fail_token)&&i==prefix)throw UnsupportedCandidateNativeAbiPath("authored exact link write prefix");cells[at+i]=captured[i];++events[index].completed;}
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Phase{PhaseId identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;};
void phase_word(Phase& p,U at,U v){const auto b=bytes(v);for(U i=0;i<4;++i)p.cells[at+i]=b[i];}
void erase_phase_word(Phase& p,U at){for(U i=0;i<4;++i)p.cells.erase(at+i);}
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs{
 Memory& memory;explicit Inputs(Memory& m):memory(m){};
 std::map<W,Phase> phases;Bytes buffer;std::vector<std::pair<PhaseId,R>> gp_queries;
 std::vector<std::array<W,4>> stack_queries,timeline;U entry_fp{},phase_fp{},entry_fs{},phase_fs{};
 std::function<void(PhaseId,R)> on_register;
 const Phase& phase(PhaseId p)const{const auto i=phases.find(p.ordinal);if(i==phases.end()||i->second.identity!=p)throw UnsupportedCandidateNativeAbiPath("unavailable actual link child phase");return i->second;}
 U register_after_call(PhaseId p,R r)override{gp_queries.push_back({p,r});timeline.push_back({0,p.ordinal,static_cast<W>(r),0});const auto& gp=phase(p).gp;if(!gp.contains(r))throw UnsupportedCandidateNativeAbiPath("genuine missing returned link register");const U v=gp.at(r);if(on_register)on_register(p,r);return v;}
 std::span<const std::uint8_t> stack_bytes_after_call(PhaseId p,U at,U count)override{
  stack_queries.push_back({p.invocation,p.ordinal,at,count});timeline.push_back({1,p.ordinal,at,count});const auto& cells=phase(p).cells;buffer.clear();for(U i=0;i<count;++i){if(!cells.contains(at+i))throw UnsupportedCandidateNativeAbiPath("genuine missing returned link stack byte");buffer.push_back(cells.at(at+i));}
  check(!memory.pending_import,"one returned span materializes before another is requested");memory.pending_import=std::pair<U,Bytes>{at,buffer};return buffer;
 }
 U exception_chain_head_at_entry()override{++entry_fs;throw UnsupportedCandidateNativeAbiPath("FS0 unused");}
 U exception_chain_head_after_call(PhaseId)override{++phase_fs;throw UnsupportedCandidateNativeAbiPath("FS0 unused");}
 std::span<const std::uint8_t> bytes_at_entry(CandidateNativeFpFieldKey,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("entry FP unavailable");}
 std::span<const std::uint8_t> bytes_after_call(PhaseId,CandidateNativeFpFieldKey,U,U)override{++phase_fp;throw UnsupportedCandidateNativeAbiPath("returned FP unavailable");}
};
struct Profile{const char* name;U old,reload,global,count,new_value;bool first,ca,last,has_count,redirect;std::vector<U> path;};
const std::array<Profile,8> profiles{{
 {"P0_full",0x00301234u,0x00312345u,0x003F0000u,0x00000000u,0x00325678u,true,true,true,true,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDE0u,0x4203DDE4u,0x4203DDE6u,0x4203DDE7u,0x4203DDECu,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}},
 {"P1_old_zero_new_zero",0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,false,false,false,false,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDFFu,0x4203DE00u}},
 {"P2_old_zero_new_nonzero",0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00325678u,false,false,true,false,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}},
 {"P3_global_equal",0x00301234u,0x00312345u,0x00312345u,0x00000000u,0x00325678u,true,false,true,false,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}},
 {"P4_static_equal",0x00301234u,0x424AE0D8u,0x003F0000u,0x00000000u,0x00325678u,true,false,true,false,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}},
 {"P5_nonzero_count_high_bit",0x00301234u,0x80000000u,0x003F0000u,0x80000000u,0x00325678u,true,false,true,true,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDE0u,0x4203DDE4u,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}},
 {"P6_full_new_zero",0x00301234u,0x00312345u,0x003F0000u,0x00000000u,0x00000000u,true,true,false,true,false,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDE0u,0x4203DDE4u,0x4203DDE6u,0x4203DDE7u,0x4203DDECu,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDFFu,0x4203DE00u}},
 {"P7_redirected_full",0x00301234u,0x00312345u,0x003F0000u,0x00000000u,0x00336789u,true,true,true,true,true,{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDE0u,0x4203DDE4u,0x4203DDE6u,0x4203DDE7u,0x4203DDECu,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u}}
}};

struct Case;
struct Lower final:RuntimeMathContextLinkNativeUnresolvedCallBindings{Case& c;explicit Lower(Case& value):c(value){};void unresolved_direct_call(Evidence,const Context&)override;};
struct Case{
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 const Profile& profile;U S,R0,R1,R2,B1,B2,T1,T2,T3,restored_si,restored_bp;
 U new_value,test_value,old_push,reload,count,last_pc{},throw_site{};bool expect_first,expect_ca,expect_last,alias;
 Call entered{};std::vector<Call> children;std::vector<U> path;
 std::map<U,std::uint8_t> initial_cells;std::vector<std::pair<U,Bytes>> effects;
 std::function<void(U)> on_row;std::function<void(U,Phase&)> on_phase;
 Case(const Profile& p=profiles[0],U residue=0,bool alias_field=false)
 :inputs(memory),cpu(memory,{0xF0000,0x160000,"explicit selected context-link stack coverage"},inputs,9259),fp(inputs,9259),flags(9259),lower(*this),profile(p),
 S(0x100000u+residue),R0(alias_field?S-0x58:0x200000u),R1(p.redirect?0x210000u:R0),R2(p.redirect?0x220000u:R0),B1(S-4),B2(p.redirect?0x130040u:S-4),
 T1(p.redirect?0x110080u:S-0xC),T2(p.redirect?0x120080u:S-0xC),T3(p.redirect?0x140080u:S-8),restored_si(p.redirect?0x778899AAu:SI),restored_bp(p.redirect?0xB1B2B3B4u:BP),
 new_value(p.new_value),test_value(p.new_value),old_push(p.old),reload(p.reload),count(p.count),expect_first(p.first),expect_ca(p.ca),expect_last(p.last),alias(alias_field){
  cpu.define_register(R::Esp,S+4);cpu.define_register(R::Ebp,BP);cpu.define_register(R::Esi,SI);cpu.define_register(R::Edi,DI);
  memory.seed(S+4,R0);memory.seed(S+8,p.redirect?New0:p.new_value);memory.seed(R0+0x4C,p.old);
  if(p.first)memory.seed(G,p.global);if(p.has_count)memory.seed(p.reload+0xC,p.count);
 }
 U record_store()const{return expect_ca?R2:(expect_first?R1:R0);}
 U before_pop_esi()const{return expect_ca?T2+4:(expect_first?T1+4:S-8);}
 U end_sp()const{return expect_last?T3+0xC:(expect_ca?T2+0x10:(expect_first?T1+0x10:S+4));}
 std::vector<U> expected_sites()const{std::vector<U> v;if(expect_first)v.push_back(First);if(expect_ca)v.push_back(Middle);if(expect_last)v.push_back(Last);return v;}
 void effect(U at,U value){effects.push_back({at,bytes(value)});memory.effect(at,value);}
 void enter(){entered=cpu.begin_call(0x4203DFE2,5);memory.events.clear();memory.import_events.clear();memory.source_reads.clear();effects.clear();initial_cells=memory.cells;
  check(entered.entry_esp==S&&memory.peek(S)==Return,"genuine incoming CALL5 writes its original physical return");}
 void checkpoint(U pc){
  if(pc==0x4203DDC3)check(flags_of(flags)==subtraction(profile.old,0),"initial CMP flags have an independent actual field oracle");
  if(pc==0x4203DDD7)check(flags_of(flags)==subtraction(reload,profile.global),"fresh global CMP defines all six independently derived flags");
  if(pc==0x4203DDDE)check(flags_of(flags)==subtraction(reload,Sentinel),"separate immediate CMP retains its exact independent flags");
  if(pc==0x4203DDE4)check(flags_of(flags)==subtraction(count,0),"reached count CMP defines full independent flags");
  if(pc==0x4203DDF6)check(flags_of(flags)==logical(test_value),"TEST has current-value flags and genuinely unknown AF");
  if(pc==0x4203DDCD||pc==0x4203DDEC||pc==0x4203DDFE)check(flags_of(flags)==Flags{},"actual normal opaque completion leaves all six conditions live unknown");
  if(pc==0x4203DDF0&&profile.redirect)check(memory.absent(record_store()+0x4C),"redirected store destination has genuinely absent old bytes");
  if(pc==0x4203DDF4)check(cpu.reg(R::Esi).read()==restored_si,"actual POP ESI precedes current TEST without a preservation guess");
 }
 void run(bool observed,bool positive_checkpoints=false){path.clear();memory.site=0;
  active_trace=[&](U pc){auto& rows=constructed?constructed_rows:positive_rows;auto& edges=constructed?constructed_edges:positive_edges;rows.insert(pc);if(!path.empty())edges.insert({path.back(),pc});path.push_back(pc);last_pc=memory.site=pc;if(positive_checkpoints)checkpoint(pc);if(on_row)on_row(pc);};
  try{if(observed)fc::observed_context_link(entered,cpu,fp,flags,lower);else apply_runtime_math_context_link_4203ddb6_ordinary(entered,cpu,fp,flags,lower);}catch(...){active_trace={};throw;}active_trace={};
 }
 void no_unused(){check(inputs.entry_fp==0&&inputs.phase_fp==0&&inputs.entry_fs==0&&inputs.phase_fs==0,"all entry/returned FP and old FS providers remain untouched");}
 void live(){check(flags.read(0)==0,"own-body state retains live zero-mask conditions");auto view=fp.snapshot_view();check(bool(view),"FP stays live without consuming an unavailable field");no_unused();}
 void open(){check(cpu.primitive_context(entered).call.phase==entered.phase,"actual incoming call survives its source rejection");live();}
 std::vector<Write> source_oracle()const{
  std::vector<Write> v{{S-4,BP},{S-8,SI}};
  if(expect_first){v.push_back({S-0xC,old_push});v.push_back({S-0x10,0x4203DDCD});}
  if(expect_ca){v.push_back({T1,reload});v.push_back({T1-4,0x4203DDEC});}
  v.push_back({record_store()+0x4C,new_value});
  if(expect_last){v.push_back({before_pop_esi(),test_value});v.push_back({before_pop_esi()-4,0x4203DDFE});}
  return v;
 }
 void source_prefix(std::size_t complete,bool failed=false){
  const auto oracle=source_oracle();std::vector<const Event*> writes;for(const auto& e:memory.events)if(e.write&&!e.inspection&&!e.materialization&&!e.external)writes.push_back(&e);
  check(writes.size()==complete+(failed?1u:0u),"source publication count contains no invented later effects");
  for(std::size_t i=0;i<complete;++i)check(writes[i]->token==oracle.at(i).token&&writes[i]->data==bytes(oracle.at(i).value)&&writes[i]->completed==4,"every preceding source publication has its full independently expected DWORD");
  if(failed)check(writes.back()->token==oracle.at(complete).token&&writes.back()->data==bytes(oracle.at(complete).value)&&writes.back()->completed==2,"failed directional source write retains exactly two bytes of its intended DWORD");
  auto expected=initial_cells;std::size_t source=0,import=0,external=0;
  for(const auto& e:memory.events){if(!e.write)continue;Bytes value;U amount{};
   if(e.materialization){check(import<memory.import_events.size()&&memory.import_events[import].first==e.token&&memory.import_events[import].second==e.data&&e.completed==e.data.size(),"materialization journal equals the explicit actual-phase span");value=memory.import_events[import++].second;amount=U(value.size());}
   else if(e.external){check(external<effects.size()&&effects[external].first==e.token&&effects[external].second==e.data&&e.completed==4,"lower/callback effects have their separate explicit literal journal");value=effects[external++].second;amount=4;}
   else {value=bytes(oracle.at(source).value);amount=(source<complete)?4u:2u;++source;}
   for(U n=0;n<amount;++n)expected[e.token+n]=value[n];
  }
  check(source==writes.size()&&import==memory.import_events.size()&&external==effects.size(),"all three publication journals are consumed exactly");
  check(expected==memory.cells,"all prior bytes and genuine old suffixes survive the complete independent ordered snapshot");
 }
 std::vector<std::pair<PhaseId,R>> expected_gp()const{std::vector<std::pair<PhaseId,R>> v;for(const auto& c:children){if(c.instruction==First){v.push_back({c.phase,R::Esi});v.push_back({c.phase,R::Esp});if(!expect_ca)v.push_back({c.phase,R::Ebp});}else if(c.instruction==Middle){v.push_back({c.phase,R::Esp});v.push_back({c.phase,R::Ebp});v.push_back({c.phase,R::Esi});}else v.push_back({c.phase,R::Esp});}return v;}
 std::vector<std::array<W,4>> expected_stack()const{std::vector<std::array<W,4>> v;auto add=[&](PhaseId p,U at){v.push_back({p.invocation,p.ordinal,at,4});};
  for(const auto& c:children){if(c.instruction==First){add(c.phase,T1);if(!expect_ca){add(c.phase,B1+0xC);add(c.phase,T1+4);if(!expect_last){add(c.phase,T1+8);add(c.phase,T1+0xC);}}}
   else if(c.instruction==Middle){add(c.phase,T2);add(c.phase,B2+0xC);add(c.phase,T2+4);if(!expect_last){add(c.phase,T2+8);add(c.phase,T2+0xC);}}
   else {add(c.phase,T3);add(c.phase,T3+4);add(c.phase,T3+8);}}
  return v;
 }
 void final(bool observed=false){source_prefix(source_oracle().size());check(children.size()==expected_sites().size(),"only reached unresolved sites receive actual callbacks");
  check(cpu.reg(R::Ebp).read()==(expect_first?restored_bp:BP)&&cpu.reg(R::Esp).read()==end_sp(),"actual current POP EBP and RET0 determine exit without canonical normalization");
  if(!expect_last)check(cpu.reg(R::Esi).read()==(expect_first?restored_si:SI)&&cpu.reg(R::Eax).read()==new_value,"no-last-call exit retains only own source-defined ESI/EAX");
  check(memory.peek(record_store()+0x4C)==(alias&&expect_last?0x4203DDFEu:new_value),"final field follows actual ordered source writes including a CALL-return alias");
  check(flags_of(flags)==(expect_last?Flags{}:logical(test_value)),"normal final conditions follow the last actual TEST or opaque completion");live();
  check(inputs.gp_queries==expected_gp(),"only exact reached actual-phase GP registers are acquired");check(inputs.stack_queries==expected_stack(),"only exact sparse current post-call stack DWORDs are imported");
  check(inputs.phases.size()==children.size(),"skipped calls have no manufactured return phase");
  for(const auto& child:children){const auto& p=inputs.phases.at(child.phase.ordinal);const auto gp=child.instruction==First?(expect_ca?2u:3u):(child.instruction==Middle?3u:1u);const auto words=child.instruction==First?(expect_ca?1u:(expect_last?3u:5u)):(child.instruction==Middle?(expect_last?3u:5u):3u);check(p.gp.size()==gp&&p.cells.size()==words*4,"actual phase maps contain only the independently prescribed sparse inputs");}
  if(profile.redirect){check(memory.peek(R0+0x4C)==profile.old&&memory.peek(R1+0x4C)==reload,"redirected later records cannot replace the genuine earlier backing effects");check(memory.source_reads[R2+0x4C]==0,"write-only redirected destination has no source old-byte read");}
  if(observed)check(path==profile.path,"observer follows the literal independently selected positive row path");
  rejected([&]{(void)cpu.primitive_context(entered);},"real RET0 closes the actual incoming call");
 }
};
U context_word(const Context& context,U at){const auto b=context.native.storage.read_bytes(at,4);check(b.size()==4,"actual packet is a checked DWORD");U v=0;for(U n=0;n<4;++n)v|=U(b[n])<<(8*n);return v;}
void Lower::unresolved_direct_call(Evidence evidence,const Context& context){
 const auto sites=c.expected_sites();const auto index=c.children.size();check(index<sites.size(),"no unexpected lower callback or fabricated skipped call");const U site=sites[index];const auto call=context.native.call;
 const Evidence expected=site==First?Evidence::Direct4204c998:(site==Middle?Evidence::Direct4204ca19:Evidence::Direct4204c91b);
 const U pre=site==First?c.S-0xC:(site==Middle?c.T1:c.before_pop_esi());const U ret=site==First?0x4203DDCDu:(site==Middle?0x4203DDECu:0x4203DDFEu);const U arg=site==First?c.old_push:(site==Middle?c.reload:c.test_value);
 check(evidence==expected&&call.instruction==site&&call.return_eip==ret&&call.pre_call_esp==pre&&call.entry_esp==pre-4,"typed direct evidence and genuine CALL5 geometry match independent literal packet");
 check(call.phase.invocation==c.entered.phase.invocation&&call.phase.ordinal==c.entered.phase.ordinal+index+1,"actual child ordinal advances only for real reached calls");
 check(c.cpu.primitive_context(call).call.phase==call.phase,"callback receives the actual issued current child");
 c.memory.inspecting=true;try{check(context_word(context,call.entry_esp)==ret&&context_word(context,call.entry_esp+4)==arg,"physical return and sole adjacent pushed word are genuine current stack bytes");}catch(...){c.memory.inspecting=false;throw;}c.memory.inspecting=false;
 const Flags expected_flags=site==First?subtraction(c.profile.old,0):(site==Middle?subtraction(c.count,0):logical(c.test_value));check(flags_of(c.flags)==expected_flags,"ordinary callback observes preceding source flags before opaque completion");
 c.children.push_back(call);if(site==First)c.effect(c.R1+0x4C,c.reload);
 if(c.throw_site==site){c.effect(0x30000040u+U(index)*4,0xBADC0FFEu);throw LowerFailure{};}
 Phase p;p.identity=call.phase;
 if(site==First){p.gp={{R::Esi,c.R1},{R::Esp,c.T1}};phase_word(p,c.T1,c.alias?c.reload:0xA1A1A1A1u);if(!c.expect_ca){p.gp[R::Ebp]=c.B1;phase_word(p,c.B1+0xC,c.new_value);phase_word(p,c.T1+4,c.restored_si);if(!c.expect_last){phase_word(p,c.T1+8,c.restored_bp);phase_word(p,c.T1+0xC,Return);}}}
 else if(site==Middle){p.gp={{R::Esp,c.T2},{R::Ebp,c.B2},{R::Esi,c.R2}};phase_word(p,c.T2,0xB2B2B2B2);phase_word(p,c.B2+0xC,c.new_value);phase_word(p,c.T2+4,c.restored_si);if(!c.expect_last){phase_word(p,c.T2+8,c.restored_bp);phase_word(p,c.T2+0xC,Return);}}
 else {p.gp={{R::Esp,c.T3}};phase_word(p,c.T3,0xC3C3C3C3);phase_word(p,c.T3+4,c.restored_bp);phase_word(p,c.T3+8,Return);}
 if(c.on_phase)c.on_phase(site,p);check(c.inputs.phases.emplace(call.phase.ordinal,std::move(p)).second,"one actual return packet is registered per observed child");
}
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){check(bool(active_trace),"separate observer has an actual active fixture invocation");active_trace(pc);}
void normal_cases(){for(U residue=0;residue<16;++residue){Case c(profiles[0],residue);c.enter();check(flags_of(c.flags)==Flags{},"initial flag bits are live unknown and unnecessary inputs");c.run(false);c.final();++ordinary_anchors;}
 for(std::size_t i=1;i<profiles.size();++i){Case c(profiles[i]);c.enter();c.run(false);c.final();++ordinary_anchors;}
 for(const auto& p:profiles){Case c(p);c.enter();c.run(true,true);c.final(true);++observer_anchors;}
}

void callback_and_alias_cases(){constructed=true;
 {Case c;c.old_push=0x00305678;bool changed=false;c.memory.after_read=[&](U at){if(at==c.R0+0x4C&&c.memory.source_reads[at]==1){changed=true;c.effect(at,c.old_push);}};
  c.enter();c.run(false);c.final();check(changed&&c.memory.source_reads[c.R0+0x4C]==3,"CMP, memory PUSH and post-C998 reload are three separate ordinary checked field acquisitions");}
 {Case c;constexpr U marker_record=0x2F0000,marker_sp=0x150080;c.memory.seed(marker_record+0x4C,0xCAFEBABE);bool changed=false;
  c.memory.after_read=[&](U at){if(c.memory.site==0x4203DDC5&&at==c.R0+0x4C){changed=true;c.cpu.define_register(R::Esp,marker_sp);c.cpu.define_register(R::Esi,marker_record);}};
  c.on_row=[&](U pc){if(pc==First)throw Stop{};};c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}
  c.source_prefix(3);check(stopped&&changed&&c.children.empty()&&c.memory.peek(c.S-0xC)==c.old_push,"captured PUSH commits actual row-entry data before any lower call");
  check(c.cpu.reg(R::Esp).read()==c.S-0xC&&c.cpu.reg(R::Esi).read()==marker_record&&c.memory.absent(marker_sp-4)&&c.memory.peek(marker_record+0x4C)==0xCAFEBABE,"memory PUSH retains captured SP/base and independent live-register callback effects");
  check(flags_of(c.flags)==Flags{All,0},"PUSH and stopped CALL preserve original CMP flags");c.open();}
 {Case c;c.expect_ca=false;c.memory.erase(c.reload+0xC);bool changed=false,saw_immediate=false;
  c.memory.after_read=[&](U at){if(c.memory.site==0x4203DDD1&&at==G){changed=true;c.cpu.define_register(R::Eax,Sentinel);c.effect(G,c.reload);}};
  c.on_row=[&](U pc){if(pc==0x4203DDD7)check(flags_of(c.flags)==Flags{All,0x081},"global CMP uses captured left/global despite backing and live EAX mutation");if(pc==0x4203DDD9){saw_immediate=true;check(c.cpu.reg(R::Eax).read()==Sentinel,"next row uses genuinely fresh callback EAX");}if(pc==0x4203DDDE)check(flags_of(c.flags)==Flags{All,0x044},"following immediate CMP uses current EAX and takes its own bypass");};
  c.enter();c.run(true);c.final();check(changed&&saw_immediate&&c.children.size()==2&&c.memory.peek(G)==c.reload&&c.memory.source_reads[G]==1,"global is acquired once and current subsequent comparison skips only CA19");}
 {Case c;c.R2=0x220000;constexpr U marker_record=0x2F0000;c.memory.seed(marker_record+0x4C,0xCAFEBABE);check(c.memory.absent(c.R2+0x4C),"latched store has no old target bytes");bool changed=false;
  c.inputs.on_register=[&](PhaseId p,R r){if(c.children.size()==2&&p==c.children[1].phase&&r==R::Esi){changed=true;c.cpu.define_register(R::Esi,marker_record);c.cpu.define_register(R::Eax,0x00AABBCC);}};
  c.on_row=[&](U pc){if(pc==0x4203DDF3)throw Stop{};};c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}
  c.source_prefix(7);check(stopped&&changed&&c.children.size()==2&&c.memory.peek(c.R2+0x4C)==New0&&c.memory.peek(marker_record+0x4C)==0xCAFEBABE,"store latches actual ESI address and row-entry EAX before its provider callback");
  check(c.cpu.reg(R::Esi).read()==marker_record&&c.cpu.reg(R::Eax).read()==0x00AABBCC&&flags_of(c.flags)==Flags{},"write-only MOV retains independent live markers and opaque unknown flags");c.open();}
 {Case c(profiles[1]);c.expect_last=true;c.test_value=0x00340000;bool changed=false;
  c.memory.after_read=[&](U at){if(at==c.S-8&&!changed){changed=true;c.cpu.define_register(R::Eax,c.test_value);}};
  c.enter();c.run(false);c.final();check(changed&&c.children.size()==1&&c.children[0].instruction==Last&&c.memory.peek(c.R0+0x4C)==0,"ordinary POP ESI callback changes later TEST/PUSH without changing already stored formal");}
 {Case c(profiles[0],0,true);c.enter();c.run(false);c.final();check(c.R0+0x4C==c.S-0xC&&c.memory.peek(c.R0+0x4C)==0x4203DDFE,"real final CALL return overwrites the aliased earlier field assignment");
  const auto phase=c.children[0].phase.ordinal;check(c.inputs.timeline.size()>=3&&c.inputs.timeline[0]==std::array<W,4>{0,phase,static_cast<W>(R::Esi),0}&&c.inputs.timeline[1]==std::array<W,4>{1,phase,c.T1,4}&&c.inputs.timeline[2]==std::array<W,4>{0,phase,static_cast<W>(R::Esp),0},"data-alias reload imports the actual lower stack DWORD before POP consumes cached bytes");}
 constructed=false;
}

void missing_inputs(){constructed=true;
 for(R missing:{R::Ebp,R::Esi}){Case c;c.cpu.reg(missing)=c.cpu.reg(R::Eax);c.enter();rejected([&]{c.run(true);},"genuine initial saved register is required when reached");
  const U pc=missing==R::Ebp?0x4203DDB8u:0x4203DDBBu;const std::size_t writes=missing==R::Esi?1u:0u;c.source_prefix(writes);
  check(c.last_pc==pc&&c.children.empty()&&c.cpu.reg(R::Esp).read()==c.S-U(writes)*4&&flags_of(c.flags)==Flags{},"initial missing register stops exactly before its own uncommitted PUSH");if(missing==R::Esi)check(c.cpu.reg(R::Ebp).read()==c.S-4,"missing saved ESI retains the completed current EBP assignment");c.open();}
 {Case c;c.memory.erase(c.S+4);c.enter();rejected([&]{c.run(true);},"first physical formal has genuinely absent bytes");c.source_prefix(2);check(c.last_pc==0x4203DDBC&&c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Esi).read()==SI&&c.cpu.reg(R::Ebp).read()==c.S-4&&flags_of(c.flags)==Flags{},"missing first formal retains two prologue PUSHes and original ESI");c.open();}
 {Case c;c.memory.short_token=c.R0+0x4C;c.memory.short_site=0x4203DDBF;c.enter();rejected([&]{c.run(true);},"initial CMP field requires the full checked DWORD");c.source_prefix(2);check(c.last_pc==0x4203DDBF&&c.children.empty()&&flags_of(c.flags)==Flags{},"short initial field changes no CMP flags or later source packet");c.open();}
 for(bool short_span:{false,true}){Case c;if(short_span){c.memory.short_token=G;c.memory.short_site=0x4203DDD1;}else c.memory.erase(G);c.enter();rejected([&]{c.run(true);},"fresh reached global has missing or short actual bytes");c.source_prefix(4);
  check(c.last_pc==0x4203DDD1&&c.children.size()==1&&c.cpu.reg(R::Eax).read()==c.reload&&c.cpu.reg(R::Esp).read()==c.T1+4&&flags_of(c.flags)==Flags{},"failed global CMP retains completed current reload/POP and live unknown opaque flags");c.open();}
 {Case c;c.memory.short_token=c.reload+0xC;c.memory.short_site=0x4203DDE0;c.enter();rejected([&]{c.run(true);},"count CMP requires the genuine full current pointee DWORD");c.source_prefix(4);check(c.last_pc==0x4203DDE0&&c.children.size()==1&&flags_of(c.flags)==Flags{All,0x091},"short count retains the prior immediate CMP flags without CA19 or store");c.open();}
 {Case c;c.on_phase=[&](U site,Phase& p){if(site==First)p.gp.erase(R::Esi);};c.enter();rejected([&]{c.run(true);},"post-C998 ESI is actual required current record input");c.source_prefix(4);
  check(c.last_pc==0x4203DDCD&&c.inputs.gp_queries==std::vector<std::pair<PhaseId,R>>{{c.children[0].phase,R::Esi}}&&c.inputs.stack_queries.empty()&&flags_of(c.flags)==Flags{},"missing current ESI precedes ESP/POP and cannot use entry record fallback");c.open();}
 {Case c;c.on_phase=[&](U site,Phase& p){if(site==First)p.gp.erase(R::Esp);};c.enter();rejected([&]{c.run(true);},"post-C998 ESP is required for actual POP");c.source_prefix(4);
  check(c.last_pc==0x4203DDD0&&c.cpu.reg(R::Eax).read()==c.reload&&c.inputs.stack_queries.empty()&&c.inputs.gp_queries==std::vector<std::pair<PhaseId,R>>{{c.children[0].phase,R::Esi},{c.children[0].phase,R::Esp}}&&flags_of(c.flags)==Flags{},"missing ESP follows real field reload and precedes returned stack read");c.open();}
 {Case c;c.on_phase=[&](U site,Phase& p){if(site==Middle)p.gp.erase(R::Ebp);};c.enter();rejected([&]{c.run(true);},"post-CA19 EBP is required for current replacement formal");c.source_prefix(6);
  check(c.last_pc==0x4203DDED&&c.cpu.reg(R::Esp).read()==c.T2+4&&flags_of(c.flags)==Flags{},"missing EBP retains preceding argument POP and no store");
  check(std::find(c.inputs.gp_queries.begin(),c.inputs.gp_queries.end(),std::pair<PhaseId,R>{c.children[1].phase,R::Esi})==c.inputs.gp_queries.end(),"later store ESI stays unqueried before failed frame input");check(c.inputs.gp_queries==std::vector<std::pair<PhaseId,R>>{{c.children[0].phase,R::Esi},{c.children[0].phase,R::Esp},{c.children[1].phase,R::Esp},{c.children[1].phase,R::Ebp}},"actual missing EBP query is the sole reached post-POP failure input");c.open();}
 {Case c(profiles[1]);c.memory.erase(c.S+8);c.enter();rejected([&]{c.run(true);},"old-zero route still requires its reached second formal");c.source_prefix(2);check(c.last_pc==0x4203DDED&&c.children.empty()&&c.memory.source_reads[c.S+8]==1&&flags_of(c.flags)==Flags{All,0x044},"missing second formal has no implicit zero or eager lower phase");c.open();}
 {Case c(profiles[7]);c.on_phase=[&](U site,Phase& p){if(site==Middle)erase_phase_word(p,c.B2+0xC);};c.enter();rejected([&]{c.run(true);},"redirected current second formal must be supplied by the actual phase");c.source_prefix(6);check(c.last_pc==0x4203DDED&&c.cpu.reg(R::Esp).read()==c.T2+4&&c.memory.absent(c.R2+0x4C)&&!c.inputs.stack_queries.empty()&&c.inputs.stack_queries.back()==std::array<W,4>{c.children[1].phase.invocation,c.children[1].phase.ordinal,c.B2+0xC,4}&&flags_of(c.flags)==Flags{},"missing actual frame cell preserves redirected prefix and absent destination");c.open();}
 {Case c(profiles[2]);c.memory.short_token=c.S-8;c.memory.short_site=0x4203DDF3;c.enter();rejected([&]{c.run(true);},"saved-ESI POP requires full current stack bytes");c.source_prefix(3);
  check(c.last_pc==0x4203DDF3&&c.memory.peek(c.R0+0x4C)==New0&&c.cpu.reg(R::Eax).read()==New0&&c.cpu.reg(R::Esi).read()==c.R0&&c.cpu.reg(R::Esp).read()==c.S-8&&flags_of(c.flags)==Flags{All,0x044},"short POP preserves completed store and precedes TEST and final CALL");c.open();}
 {Case c(profiles[7]);c.on_phase=[&](U site,Phase& p){if(site==Last)phase_word(p,c.T3+8,0xBAD0BAD0);};c.enter();rejected([&]{c.run(true);},"actual current RET rejects bad returned stack word");c.source_prefix(9);
  check(c.last_pc==0x4203DE00&&c.cpu.reg(R::Esp).read()==c.T3+8&&c.cpu.reg(R::Ebp).read()==c.restored_bp&&c.inputs.gp_queries==c.expected_gp()&&!c.inputs.stack_queries.empty()&&c.inputs.stack_queries.back()==std::array<W,4>{c.children.back().phase.invocation,c.children.back().phase.ordinal,c.T3+8,4}&&flags_of(c.flags)==Flags{},"bad RET preserves both actual POPs with no increment or canonical unwind");c.open();}
 constructed=false;
}

void prefixes_and_lower_throws(){constructed=true;
 {Case c;c.memory.seed(c.S-4,0xAABBCCDD);c.memory.fail_site=0x4203DDB8;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"first saved EBP PUSH retains exact checked prefix");c.source_prefix(0,true);
  check(c.memory.peek(c.S-4)==0xAABB3344&&c.cpu.reg(R::Esp).read()==c.S&&c.cpu.reg(R::Ebp).read()==BP&&flags_of(c.flags)==Flags{},"saved EBP prefix has real old suffix and no SP or flag advance");c.open();}
 {Case c;c.memory.seed(c.S-0xC,0xAABBCCDD);c.memory.fail_site=0x4203DDC5;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"memory field PUSH retains full prior and failed DWORD evidence");c.source_prefix(2,true);
  check(c.memory.peek(c.S-0xC)==0xAABB1234&&c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Esi).read()==c.R0&&flags_of(c.flags)==Flags{All,0},"field PUSH prefix retains genuine suffix and preceding CMP state");c.open();}
 {Case c;c.memory.seed(c.S-0x10,0xAABBCCDD);c.memory.fail_site=First;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"actual CALL return publication retains exact checked prefix");c.source_prefix(3,true);
  check(c.memory.peek(c.S-0x10)==0xAABBDDCD&&c.cpu.reg(R::Esp).read()==c.S-0xC&&c.children.empty()&&flags_of(c.flags)==Flags{All,0},"failed CALL registers no child and applies no opaque poison or SP commit");c.open();}
 {Case c(profiles[2]);bool changed=false;c.memory.after_read=[&](U at){if(c.memory.site==0x4203DDED&&at==c.S+8){changed=true;c.effect(c.R0+0x4C,0xAABBCCDD);}};c.memory.fail_site=0x4203DDF0;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"write-only field store retains genuine late old suffix");c.source_prefix(2,true);
  check(changed&&c.memory.peek(c.R0+0x4C)==0xAABB5678&&c.memory.source_reads[c.R0+0x4C]==1&&c.cpu.reg(R::Eax).read()==New0&&c.cpu.reg(R::Esi).read()==c.R0&&c.cpu.reg(R::Ebp).read()==c.S-4&&c.cpu.reg(R::Esp).read()==c.S-8&&flags_of(c.flags)==Flags{All,0x044},"failed MOV store reads no old bytes and precedes POP ESI/TEST/final CALL");c.open();}
 for(U site:{First,Middle,Last}){Case c;c.throw_site=site;c.enter();bool threw=false;try{c.run(true);}catch(const LowerFailure&){threw=true;}
  const std::size_t own=site==First?4u:(site==Middle?6u:9u);const U calls=site==First?1u:(site==Middle?2u:3u);c.source_prefix(own);
  check(threw&&c.children.size()==calls&&c.last_pc==site&&c.memory.peek(0x30000040u+(calls-1)*4)==0xBADC0FFE&&c.memory.peek(c.R0+0x4C)==(site==Last?New0:c.reload),"dedicated lower exception retains complete preceding source and explicit backing effects without source cleanup");
  const auto gp=c.inputs.gp_queries.size();rejected([&]{(void)c.cpu.reg(R::Esp).read();},"lower exception poisons CPU");check(c.inputs.gp_queries.size()==gp,"CPU poison rejects before unavailable provider phase input");
  const auto entry=c.inputs.entry_fp,phase=c.inputs.phase_fp;rejected([&]{(void)c.fp.read_field({Field::X87ControlWord,0},0,2);},"lower exception poisons FP");check(c.inputs.entry_fp==entry&&c.inputs.phase_fp==phase,"FP poison rejects before entry or phase provider input");
  rejected([&]{(void)c.flags.read(0);},"lower exception poisons zero-mask condition liveness itself");c.no_unused();
 }
 constructed=false;
}

void literal_oracle_checks(){
 const std::array<std::array<U,4>,10> cmp{{
  {0x00301234u,0x00000000u,0x00301234u,0x000u},
  {0x00000000u,0x00000000u,0x00000000u,0x044u},
  {0x00312345u,0x003F0000u,0xFFF22345u,0x081u},
  {0x00312345u,0x424AE0D8u,0xBDE6426Du,0x091u},
  {0x00312345u,0x00312345u,0x00000000u,0x044u},
  {0x424AE0D8u,0x003F0000u,0x420BE0D8u,0x004u},
  {0x424AE0D8u,0x424AE0D8u,0x00000000u,0x044u},
  {0x80000000u,0x003F0000u,0x7FC10000u,0x804u},
  {0x80000000u,0x424AE0D8u,0x3DB51F28u,0x814u},
  {0x80000000u,0x00000000u,0x80000000u,0x084u},
 }};
 for(const auto& row:cmp){check(row[0]-row[1]==row[2],"literal independent CMP low-word arithmetic is exact");check(subtraction(row[0],row[1])==Flags{All,row[3]},"mathematical borrow/overflow/parity oracle matches independent literal CMP table");}
 check(logical(0x00325678u)==Flags{0x8C5u,0x004u},"independent literal TEST mask/value includes unknown AF");
 check(logical(0x00336789u)==Flags{0x8C5u,0x000u},"independent literal TEST mask/value includes unknown AF");
 check(logical(0x00000000u)==Flags{0x8C5u,0x044u},"independent literal TEST mask/value includes unknown AF");
}

// MOV EDI,EDI copies metadata. These four real source invocations must finish
// while the unused EDI input is unavailable at entry or an actual prior phase.
void unused_edi_metadata_regressions(){
 struct NoLower final:RuntimeMathContextLinkNativeUnresolvedCallBindings{
  U calls{};
  void unresolved_direct_call(Evidence,const Context&)override{++calls;throw AssertionFailure("null Link path reached an unexpected lower call");}
 };
 constexpr U Stack=0x1800u,ContextToken=0x200000u;
 const std::vector<U> expected_path{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,
   0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,
   0x4203DDF4u,0x4203DDF6u,0x4203DDFFu,0x4203DE00u};
 U invocations=0;
 for(bool phase_entry:{false,true})for(bool observed:{false,true}){
  Memory memory;Inputs inputs(memory);
  const W identity=9350u+(phase_entry?2u:0u)+(observed?1u:0u);
  CandidateNativeAbiState cpu(memory,{0x1000,0x3000,"explicit null Link regression envelope"},inputs,identity);
  CandidateNativeFpState fp(inputs,identity);CandidateNativeConditionState flags(identity);NoLower lower;
  memory.seed(Stack+4,ContextToken);memory.seed(Stack+8,0);memory.seed(ContextToken+0x4C,0);
  PhaseId prior{};
  if(phase_entry){
   cpu.define_register(R::Esp,Stack+8);
   const auto outside=cpu.begin_call(0x42110000u,5);prior=outside.phase;
   Phase p;p.identity=prior;p.gp={{R::Esp,Stack+4},{R::Ebp,BP},{R::Esi,SI}};
   phase_word(p,Stack+4,ContextToken);phase_word(p,Stack+8,0);
   check(inputs.phases.emplace(prior.ordinal,std::move(p)).second,"explicit predecessor installs one sparse returned packet");
   {CandidateNativeOpaqueFpCall joint(outside,cpu,fp,flags);joint.complete();}
  }else{
   cpu.define_register(R::Esp,Stack+4);cpu.define_register(R::Ebp,BP);cpu.define_register(R::Esi,SI);
  }
  const auto entered=cpu.begin_call(0x4203DFE2u,5);
  check(entered.entry_esp==Stack&&memory.peek(Stack)==Return,"real Link incoming CALL writes its reached return");
  inputs.gp_queries.clear();inputs.stack_queries.clear();inputs.timeline.clear();
  memory.events.clear();memory.import_events.clear();memory.source_reads.clear();
  std::vector<U> path;
  active_trace=[&](U pc){path.push_back(pc);memory.site=pc;
   if(pc==0x4203DDC3u)check(flags_of(flags)==Flags{All,0x44u},"null field CMP has literal flags");
   if(pc==0x4203DDF6u)check(flags_of(flags)==Flags{Logical,0x44u},"null current EAX TEST preserves unknown AF");
  };
  struct ClearTrace{~ClearTrace(){active_trace={};}}clear;
  if(observed)fc::observed_context_link(entered,cpu,fp,flags,lower);
  else apply_runtime_math_context_link_4203ddb6_ordinary(entered,cpu,fp,flags,lower);
  active_trace={};++invocations;
  check(path==(observed?expected_path:std::vector<U>{}),"ordinary/observed null paths retain exactly14 original rows");
  check(lower.calls==0,"null field/new value path has no lower calls");
  check(cpu.reg(R::Eax).read()==0&&cpu.reg(R::Ebp).read()==BP&&cpu.reg(R::Esi).read()==SI&&cpu.reg(R::Esp).read()==Stack+4,"source returns current EAX and physically saved frame");
  check(flags_of(flags)==Flags{Logical,0x44u},"return retains actual TEST flags");
  check(memory.peek(ContextToken+0x4C)==0,"current field receives literal zero");
  const std::vector<U> reads{Stack+4,ContextToken+0x4C,Stack+8,Stack-8,Stack-4,Stack};
  std::vector<U> actual_reads;std::vector<const Event*> writes;
  for(const auto& e:memory.events){if(!e.write)actual_reads.push_back(e.token);else if(!e.inspection&&!e.materialization&&!e.external)writes.push_back(&e);}
  check(actual_reads==reads,"six actual source reads include the real return word");
  const std::array<Write,3> publications{{{Stack-4,BP},{Stack-8,SI},{ContextToken+0x4C,0}}};
  check(writes.size()==publications.size(),"two physical saves and one field publication only");
  for(std::size_t i=0;i<publications.size();++i)check(writes[i]->token==publications[i].token&&writes[i]->data==bytes(publications[i].value)&&writes[i]->completed==4,"exact ordered source publications");
  check(inputs.gp_queries.size()==(phase_entry?2u:0u),"source demands only reached BP/SI inputs");
  if(phase_entry){
   check(inputs.gp_queries[0]==std::pair<PhaseId,R>{prior,R::Ebp}&&inputs.gp_queries[1]==std::pair<PhaseId,R>{prior,R::Esi},"source GP demands retain exact predecessor identity/order");
   check(inputs.stack_queries.size()==2&&inputs.stack_queries[0]==std::array<W,4>{identity,prior.ordinal,Stack+4,4}&&inputs.stack_queries[1]==std::array<W,4>{identity,prior.ordinal,Stack+8,4},"only two current formals are imported");
  }else check(inputs.stack_queries.empty(),"known entry backing needs no phase imports");
  check(inputs.entry_fs==0&&inputs.phase_fs==0&&inputs.entry_fp==0&&inputs.phase_fp==0,"null source never acquires FS0 or FP fields");
  rejected([&]{(void)cpu.primitive_context(entered);},"actual root ticket closes at its physical RET0");
  const auto source_gp=inputs.gp_queries.size(),source_stack=inputs.stack_queries.size(),source_events=memory.events.size();
  // Deliberate inspectors start only after all source observations freeze.
  const CandidateNativeDeferredWord retained_a(cpu.reg(R::Edi)),retained_b(cpu.reg(R::Edi));
  cpu.define_register(R::Edi,0xA1B2C3D4u);
  rejected([&]{(void)retained_a.read();},"retained unavailable EDI is not rebound by a current definition");
  rejected([&]{(void)retained_b.read();},"second retained descriptor keeps its original unavailability");
  check(cpu.reg(R::Edi).read()==0xA1B2C3D4u,"current EDI definition remains independent of old snapshots");
  check(inputs.gp_queries.size()-source_gp==(phase_entry?2u:0u),"missing retained pending queries are separate from source and retry without fake caching");
  if(phase_entry)check(inputs.gp_queries[source_gp]==std::pair<PhaseId,R>{prior,R::Edi}&&inputs.gp_queries[source_gp+1]==std::pair<PhaseId,R>{prior,R::Edi},"post-source inspectors request the original missing EDI identity");
  check(inputs.stack_queries.size()==source_stack&&memory.events.size()==source_events,"inspectors do not alter source storage observations");
  check(inputs.entry_fs==0&&inputs.phase_fs==0&&inputs.entry_fp==0&&inputs.phase_fp==0,"retained inspection acquires no FS0/FP data");
  check(flags.read(0)==0&&bool(fp.snapshot_view()),"source and unavailable inspectors leave coupled state live");
 }
 check(invocations==4,"exact unbound/pending ordinary/observed regression invocations");
}

void coverage(){
 const std::set<U> expected_rows{0x4203DDB6u,0x4203DDB8u,0x4203DDB9u,0x4203DDBBu,0x4203DDBCu,0x4203DDBFu,0x4203DDC3u,0x4203DDC5u,0x4203DDC8u,0x4203DDCDu,0x4203DDD0u,0x4203DDD1u,0x4203DDD7u,0x4203DDD9u,0x4203DDDEu,0x4203DDE0u,0x4203DDE4u,0x4203DDE6u,0x4203DDE7u,0x4203DDECu,0x4203DDEDu,0x4203DDF0u,0x4203DDF3u,0x4203DDF4u,0x4203DDF6u,0x4203DDF8u,0x4203DDF9u,0x4203DDFEu,0x4203DDFFu,0x4203DE00u};
 const std::set<Edge> expected_edges{
  {0x4203DDB6u,0x4203DDB8u},
  {0x4203DDB8u,0x4203DDB9u},
  {0x4203DDB9u,0x4203DDBBu},
  {0x4203DDBBu,0x4203DDBCu},
  {0x4203DDBCu,0x4203DDBFu},
  {0x4203DDBFu,0x4203DDC3u},
  {0x4203DDC3u,0x4203DDC5u},
  {0x4203DDC3u,0x4203DDEDu},
  {0x4203DDC5u,0x4203DDC8u},
  {0x4203DDC8u,0x4203DDCDu},
  {0x4203DDCDu,0x4203DDD0u},
  {0x4203DDD0u,0x4203DDD1u},
  {0x4203DDD1u,0x4203DDD7u},
  {0x4203DDD7u,0x4203DDD9u},
  {0x4203DDD7u,0x4203DDEDu},
  {0x4203DDD9u,0x4203DDDEu},
  {0x4203DDDEu,0x4203DDE0u},
  {0x4203DDDEu,0x4203DDEDu},
  {0x4203DDE0u,0x4203DDE4u},
  {0x4203DDE4u,0x4203DDE6u},
  {0x4203DDE4u,0x4203DDEDu},
  {0x4203DDE6u,0x4203DDE7u},
  {0x4203DDE7u,0x4203DDECu},
  {0x4203DDECu,0x4203DDEDu},
  {0x4203DDEDu,0x4203DDF0u},
  {0x4203DDF0u,0x4203DDF3u},
  {0x4203DDF3u,0x4203DDF4u},
  {0x4203DDF4u,0x4203DDF6u},
  {0x4203DDF6u,0x4203DDF8u},
  {0x4203DDF6u,0x4203DDFFu},
  {0x4203DDF8u,0x4203DDF9u},
  {0x4203DDF9u,0x4203DDFEu},
  {0x4203DDFEu,0x4203DDFFu},
  {0x4203DDFFu,0x4203DE00u},
 };
 check(ordinary_anchors==23&&observer_anchors==8,"finite positive anchor counts match accepted plan without Cartesian expansion");
 check(positive_rows==expected_rows&&positive_rows.size()==30,"positive row export is the exact selected thirty-row literal set");
 check(positive_edges==expected_edges&&positive_edges.size()==34,"positive own-edge export is the exact thirty-four-edge conditional set");
 check(std::includes(expected_rows.begin(),expected_rows.end(),constructed_rows.begin(),constructed_rows.end()),"constructed reached rows add zero selected instructions");
 check(std::includes(expected_edges.begin(),expected_edges.end(),constructed_edges.begin(),constructed_edges.end()),"constructed actual own edges add zero control-flow edges or lower targets");
 std::ofstream pr("context-link-positive-coverage.txt"),cr("context-link-constructed-coverage.txt"),pe("context-link-positive-own-edges.txt"),ce("context-link-constructed-own-edges.txt");
 check(bool(pr)&&bool(cr)&&bool(pe)&&bool(ce),"all four independent row and own-edge streams open");
 for(U pc:positive_rows)pr<<std::hex<<pc<<'\n';for(U pc:constructed_rows)cr<<std::hex<<pc<<'\n';
 for(const auto& [a,b]:positive_edges)pe<<std::hex<<a<<'>'<<b<<'\n';for(const auto& [a,b]:constructed_edges)ce<<std::hex<<a<<'>'<<b<<'\n';
 pr.flush();cr.flush();pe.flush();ce.flush();check(bool(pr)&&bool(cr)&&bool(pe)&&bool(ce),"four distinct raw row and own-edge streams flush exactly");
}
} // namespace link_test

int main(){using namespace link_test;try{stage="literal flag table";literal_oracle_checks();stage="finite normal call profiles";normal_cases();stage="current operands and aliases";callback_and_alias_cases();stage="actual missing inputs";missing_inputs();stage="retained prefixes and lower failures";prefixes_and_lower_throws();stage="unused EDI metadata";unused_edi_metadata_regressions();stage="four row/edge exports";coverage();std::cout<<"Context link: "<<checks<<" checks passed; actual anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; positive rows "<<positive_rows.size()<<"; own edges "<<positive_edges.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Context link "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"Context link "<<stage<<" after "<<checks<<": unexpected control exception\n";return 1;}}
