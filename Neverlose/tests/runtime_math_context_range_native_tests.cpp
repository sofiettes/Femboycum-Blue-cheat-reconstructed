#include "runtime_math_context_range_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// Distinct range harness authored from the accepted finite plan and common API.
// No earlier fixture helper is copied or changed. All lower effects are authored inputs.
namespace range_fixture {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using Reg=CandidateNativeRegister;
using Bytes=std::vector<std::uint8_t>;using Call=CandidateNativeCallBoundary;using Phase=CandidateNativeCallPhase;
using Key=CandidateNativeFpFieldKey;using Field=CandidateNativeFpField;
constexpr U S=0x110000,P=0x2000000,Q=0x3000000,T=0x118000,BP0=0xB0B0B0B0,SI0=0xE510E510,DI0=0xE1D1E1D1;
constexpr U Incoming=0x69000B05,LowerReturn=0x4204D78E,Payload=0xDEADC0DE,SecondPayload=0x12345678,All=0x8D5;
constexpr U PopWord=0xC01DF00D,RestoredDI=0xA1A2A3A4,RestoredSI=0xB1B2B3B4,RestoredBP=0xC1C2C3C4;
constexpr Key cw{Field::X87ControlWord,0};
struct Answer{U sp,si,di,add_result,add_flags,cmp_flags;};
struct Profile{U begin,count,calls,initial_cmp,entry_known,entry_value;std::array<Answer,2> answers;};
const std::array<Profile,12> profiles{{
 {0x02000000u,0x00000000u,0x00000000u,0x00000044u,0x000008D5u,0x000008D5u,{{{},{}}}},
 {0x02000000u,0x00000001u,0x00000001u,0x00000095u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x02000000u,0x02000004u,0x02000004u,0x00000000u,0x00000044u},{}}}},
 {0x02000000u,0x00000002u,0x00000002u,0x00000091u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x02000000u,0x02000008u,0x02000004u,0x00000000u,0x00000095u},{0x0010FFF0u,0x02000004u,0x02000008u,0x02000008u,0x00000000u,0x00000044u}}}},
 {0x02000000u,0x40000000u,0x00000000u,0x00000044u,0x00000801u,0x00000801u,{{{},{}}}},
 {0x02000000u,0x00000001u,0x00000001u,0x00000095u,0x000008D5u,0x000008D5u,{{{0x00118000u,0x030000FCu,0x03000100u,0x03000100u,0x00000014u,0x00000044u},{}}}},
 {0x02000000u,0x00000002u,0x00000002u,0x00000091u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x02FFFFFCu,0x03000004u,0x03000000u,0x00000014u,0x00000095u},{0x00118000u,0x03000000u,0x03000004u,0x03000004u,0x00000000u,0x00000044u}}}},
 {0x02000000u,0x00000001u,0x00000001u,0x00000095u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0xFFFFFFFCu,0x00000000u,0x00000000u,0x00000055u,0x00000044u},{}}}},
 {0x02000000u,0x00000001u,0x00000001u,0x00000095u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x7FFFFFFCu,0x80000000u,0x80000000u,0x00000894u,0x00000044u},{}}}},
 {0x02000000u,0x00000002u,0x00000002u,0x00000091u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x7FFFFFFBu,0xFFFFFFFFu,0x7FFFFFFFu,0x00000004u,0x00000885u},{0x0010FFF0u,0x030000FCu,0x03000100u,0x03000100u,0x00000014u,0x00000044u}}}},
 {0x02000000u,0x00000002u,0x00000002u,0x00000091u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x7FFFFFFCu,0x00000001u,0x80000000u,0x00000894u,0x00000814u},{0x0010FFF0u,0x80000000u,0x80000004u,0x80000004u,0x00000080u,0x00000044u}}}},
 {0x02000000u,0x00000001u,0x00000001u,0x00000095u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0x0000000Cu,0x00000010u,0x00000010u,0x00000010u,0x00000044u},{}}}},
 {0xFFFFFFFCu,0x00000001u,0x00000001u,0x00000084u,0x000008D5u,0x000008D5u,{{{0x0010FFF0u,0xFFFFFFFCu,0x00000000u,0x00000000u,0x00000055u,0x00000044u},{}}}},
}};
const std::array<std::vector<U>,3> traces{{
 {0x4204D775u,0x4204D777u,0x4204D778u,0x4204D77Au,0x4204D77Du,0x4204D77Eu,0x4204D781u,0x4204D782u,0x4204D785u,0x4204D792u,0x4204D794u,0x4204D796u,0x4204D797u,0x4204D798u,0x4204D799u},
 {0x4204D775u,0x4204D777u,0x4204D778u,0x4204D77Au,0x4204D77Du,0x4204D77Eu,0x4204D781u,0x4204D782u,0x4204D785u,0x4204D792u,0x4204D794u,0x4204D787u,0x4204D789u,0x4204D78Eu,0x4204D78Fu,0x4204D792u,0x4204D794u,0x4204D796u,0x4204D797u,0x4204D798u,0x4204D799u},
 {0x4204D775u,0x4204D777u,0x4204D778u,0x4204D77Au,0x4204D77Du,0x4204D77Eu,0x4204D781u,0x4204D782u,0x4204D785u,0x4204D792u,0x4204D794u,0x4204D787u,0x4204D789u,0x4204D78Eu,0x4204D78Fu,0x4204D792u,0x4204D794u,0x4204D787u,0x4204D789u,0x4204D78Eu,0x4204D78Fu,0x4204D792u,0x4204D794u,0x4204D796u,0x4204D797u,0x4204D798u,0x4204D799u},
}};
std::size_t checks{};U ordinary_anchors{},observer_anchors{},ordinary_cases{},observer_cases{};bool construction{};
const char* stage="unrun";
std::set<U> positive_rows,constructed_rows;std::set<std::pair<U,U>> positive_edges,constructed_edges;
std::function<void(U,const Call&)> observer_callback;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct WriteFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct LowerFailure:std::runtime_error{using std::runtime_error::runtime_error;};
void require(bool ok,const char* why){++checks;if(!ok)throw AssertionFailure(why);}
template<class Fn>void missing(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}require(hit,why);}
struct Status{U known{},value{};bool operator==(const Status&)const=default;};
Status status(CandidateNativeConditionState& s){(void)s.read(0);Status out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=s.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes encoded(U x){Bytes out;for(U n=0;n<4;++n)out.push_back(std::uint8_t(x>>(8*n)));return out;}
U decoded(std::span<const std::uint8_t> raw){require(raw.size()==4,"checked callback packet DWORD");U x=0;for(U n=0;n<4;++n)x|=U(raw[n])<<(8*n);return x;}
enum class Role{Driver,Setup,Source,Import,Lower};
struct Write{Role role;Phase phase;U token;Bytes data;U done;};
struct Import{Phase phase;U token;Bytes data;};
struct RangeStore final:CandidateStorageEffects {
 std::map<U,std::uint8_t> data;Bytes window;std::vector<Write> writes;std::vector<Import> imports;std::vector<std::pair<U,U>> reads;
 Role role=Role::Driver;bool inspection{};U source_ordinal{};std::optional<U> fail_ordinal,short_address;
 std::function<void(U)> after_read;
 void seed(U at,U value){const auto raw=encoded(value);for(U n=0;n<4;++n)data[at+n]=raw[n];}
 void omit(U at){for(U n=0;n<4;++n)data.erase(at+n);}
 bool absent(U at)const{for(U n=0;n<4;++n)if(data.contains(at+n))return false;return true;}
 U raw_word(U at)const{U x=0;for(U n=0;n<4;++n)x|=U(data.at(at+n))<<(8*n);return x;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("range harness uses directional storage");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(!inspection)reads.push_back({at,count});window.clear();for(U n=0;n<count;++n){if(!data.contains(at+n))throw UnsupportedCandidateNativeAbiPath("unavailable authored current byte");window.push_back(data.at(at+n));}
  if(!inspection&&short_address&&at==*short_address)window.pop_back();if(!inspection&&after_read)after_read(at);return window;
 }
 void write_bytes(U at,std::span<const std::uint8_t> raw)override{
  const Bytes copy(raw.begin(),raw.end());Role tag=role;Phase phase{};const U ordinal=source_ordinal;
  if(!imports.empty()){const auto job=imports.front();require(job.token==at&&job.data==copy,"current phase materialization writes its captured bytes");tag=Role::Import;phase=job.phase;imports.erase(imports.begin());}
  if(tag==Role::Source)++source_ordinal;
  writes.push_back({tag,phase,at,copy,0});const auto slot=writes.size()-1;
  for(U n=0;n<copy.size();++n){if(tag==Role::Source&&fail_ordinal&&ordinal==*fail_ordinal&&n==2)throw WriteFailure("deliberate two-byte source store");data[at+n]=copy[n];++writes[slot].done;}
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no dispose");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no dispose");}
};
struct Reply{Phase phase{};std::map<Reg,U> gp;std::map<U,std::uint8_t> stack;};
void bind_word(Reply& r,U at,U value){const auto raw=encoded(value);for(U n=0;n<4;++n)r.stack[at+n]=raw[n];}
struct Query{Phase phase;bool stack;U token,count;bool operator==(const Query&)const=default;};
struct PhaseInputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
 RangeStore& store;explicit PhaseInputs(RangeStore& s):store(s){};std::map<W,Reply> replies;std::vector<Query> queries;Bytes window;
 U initial_fp{},returned_fp{},initial_fs{},returned_fs{};bool short_pop{};std::optional<Phase> setup_phase;
 std::function<void(Phase,Reg)> gp_hook;
 const Reply& reply(Phase p){if(!replies.contains(p.ordinal)||replies.at(p.ordinal).phase!=p)throw UnsupportedCandidateNativeAbiPath("absent exact actual phase");return replies.at(p.ordinal);}
 U register_after_call(Phase p,Reg reg)override{queries.push_back({p,false,U(reg),0});const auto& gp=reply(p).gp;if(!gp.contains(reg))throw UnsupportedCandidateNativeAbiPath("specific returned GP absent");const U captured=gp.at(reg);if(gp_hook)gp_hook(p,reg);return captured;}
 std::span<const std::uint8_t> stack_bytes_after_call(Phase p,U at,U count)override{
  queries.push_back({p,true,at,count});const auto& cells=reply(p).stack;window.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("specific current returned span absent");window.push_back(cells.at(at+n));}
  if(short_pop&&(!setup_phase||p!=*setup_phase))window.pop_back();
  if(window.size()==count)store.imports.push_back({p,at,window});return window;
 }
 U exception_chain_head_at_entry()override{++initial_fs;throw UnsupportedCandidateNativeAbiPath("FS initial absent");}
 U exception_chain_head_after_call(Phase)override{++returned_fs;throw UnsupportedCandidateNativeAbiPath("FS returned absent");}
 std::span<const std::uint8_t> bytes_at_entry(Key,U,U)override{++initial_fp;throw UnsupportedCandidateNativeAbiPath("FP initial absent");}
 std::span<const std::uint8_t> bytes_after_call(Phase,Key,U,U)override{++returned_fp;throw UnsupportedCandidateNativeAbiPath("FP returned absent");}
};
struct Scenario;
struct RangeLower final:RuntimeMathContextRangeNativeUnresolvedCallBindings{Scenario& owner;explicit RangeLower(Scenario& s):owner(s){};void unresolved_direct_call(RuntimeMathContextRangeNativeEvidenceCallee,const CandidateNativeMathReporterContext&)override;};
struct Scenario {
 RangeStore store;PhaseInputs input;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;RangeLower lower;
 Profile profile;std::array<U,2> addresses{};std::vector<Call> actual_calls;Call entered{},setup{};
 std::optional<CandidateNativeDeferredWord> held_si,held_ax;std::unique_ptr<CandidateNativeFpReadView> fp_view;
 std::map<U,std::uint8_t> initial_bytes;std::vector<U> visits;std::optional<U> previous;
 U mode{},reject_id{},last_pc{},completed_cmps{},current_ordinal{};bool observed{},gp_changed{};U first_callback_si{};
 std::function<void(Reply&)> alter_reply;
 Scenario(U positive=1,std::optional<Reg> absent={})
 :input(store),cpu(store,{0x100000,0x140000,"constructed context-range source stack envelope"},input,6819),fp(input,6819),flags(6819),lower(*this),profile(profiles[positive]){
  addresses[0]=profile.begin;addresses[1]=positive==5?Q:positive==8?0x7FFFFFFF:positive==9?0x80000000:profile.begin+4;
  cpu.define_register(Reg::Esp,S+4);if(absent!=Reg::Ebp)cpu.define_register(Reg::Ebp,BP0);if(absent!=Reg::Esi)cpu.define_register(Reg::Esi,SI0);if(absent!=Reg::Edi)cpu.define_register(Reg::Edi,DI0);
  flags.apply({profile.entry_known,profile.entry_value,All&~profile.entry_known});store.seed(S+4,profile.begin);store.seed(S+8,profile.count);
  if(profile.calls){store.seed(addresses[0],Payload);if(profile.calls==2)store.seed(addresses[1],SecondPayload);}
  first_callback_si=profile.begin;
 }
 void enter(bool with_setup=false){
  initial_bytes=store.data;
  if(with_setup){
   store.role=Role::Setup;cpu.define_register(Reg::Esp,S+0x104);setup=cpu.begin_call(0x69000A00,5);input.setup_phase=setup.phase;
   Reply r;r.phase=setup.phase;r.gp={{Reg::Esp,S+4},{Reg::Esi,P},{Reg::Eax,1}};bind_word(r,S+4,P);bind_word(r,S+8,1);require(input.replies.emplace(setup.phase.ordinal,std::move(r)).second,"genuine setup phase inputs registered");
   CandidateNativeOpaqueFpCall setup_joint(setup,cpu,fp,flags);setup_joint.complete();
   held_si.emplace(cpu.reg(Reg::Esi));held_ax.emplace(cpu.reg(Reg::Eax));
   cpu.define_register(Reg::Ebp,BP0);cpu.define_register(Reg::Esi,SI0);cpu.define_register(Reg::Edi,DI0);flags.apply({All,All,0});
  }
  store.role=Role::Driver;entered=cpu.begin_call(0x69000B00,5);require(entered.entry_esp==S&&entered.return_eip==Incoming&&store.raw_word(S)==Incoming,"actual driver supplies source entry and physical return");
  fp_view=fp.snapshot_view();
 }
 void install_hooks(){
  input.gp_hook=[&](Phase phase,Reg reg){
   if(mode==2&&!actual_calls.empty()&&phase==actual_calls.front().phase&&reg==Reg::Edi){require(!gp_changed,"C02 single actual EDI acquisition");gp_changed=true;cpu.define_register(Reg::Esi,Q);}
   if(mode==4&&phase==setup.phase&&reg==Reg::Esi){require(!gp_changed&&last_pc==0x4204D782,"C04 actual setup ESI read during captured LEA");gp_changed=true;cpu.define_register(Reg::Eax,0x40000000);}
  };
 }
 void run(bool watch){
  observed=watch;if(construction){if(watch)++observer_cases;else ++ordinary_cases;}visits.clear();previous.reset();completed_cmps=0;store.role=Role::Source;install_hooks();
  observer_callback=[&](U pc,const Call& actual){
   require(actual.phase==entered.phase&&actual.instruction==entered.instruction,"observer uses actual lexical range entry");
   const auto& expected=traces[profile.calls];require(visits.size()<expected.size()&&visits.size()<27&&pc==expected[visits.size()],"exact finite own-PC order and maximum bound");visits.push_back(pc);last_pc=pc;
   (construction?constructed_rows:positive_rows).insert(pc);if(previous)(construction?constructed_edges:positive_edges).insert({*previous,pc});previous=pc;
   if(mode==4&&pc==0x4204D782){require(held_si&&held_ax,"actual setup metadata holders exist");cpu.reg(Reg::Esi)=*held_si;cpu.reg(Reg::Eax)=*held_ax;}
   if(pc==0x4204D785)require(status(flags)==Status{profile.entry_known,profile.entry_value}&&cpu.reg(Reg::Edi).read()==profile.begin+profile.count*4,"LEA leaves flags unchanged and uses captured operands");
   if(pc==0x4204D792&&!actual_calls.empty()){const auto& a=profile.answers[actual_calls.size()-1];require(cpu.reg(Reg::Esi).read()==a.add_result&&status(flags)==Status{All,a.add_flags},"actual post-iteration ADD flags before pending EDI acquisition");}
   if(pc==0x4204D794){const U expected_flags=actual_calls.empty()?profile.initial_cmp:profile.answers[actual_calls.size()-1].cmp_flags;require(status(flags)==Status{All,expected_flags},"independent literal all-six CMP flags");++completed_cmps;}
  };
  try{if(watch)fc::observed_context_range(entered,cpu,fp,flags,lower);else apply_runtime_math_context_range_4204d775_ordinary(entered,cpu,fp,flags,lower);}
  catch(...){observer_callback={};previous.reset();throw;}observer_callback={};previous.reset();
  if(watch)require(visits==traces[profile.calls],"complete finite observer trace length");
 }
 void at(U pc){if(observed)require(last_pc==pc,"exact observed rejection PC");}
 void unused(){require(input.initial_fp==0&&input.returned_fp==0&&input.initial_fs==0&&input.returned_fs==0,"unused FP/FS remain absent without queries");}
 void live(){require(cpu.reg(Reg::Esp).read_masked(0)==0&&flags.read(0)==0,"source-local CPU/conditions stay live");auto empty=fp_view->read_field(cw,0,0);require(empty.size==0,"zero-extent FP view liveness without bytes");require(cpu.primitive_context(entered).call.phase==entered.phase,"actual incoming call stays current");unused();}
 std::vector<Query> expected_queries()const{
  std::vector<Query> q;if(mode==4){q.push_back({setup.phase,false,U(Reg::Esp),0});q.push_back({setup.phase,true,S+8,4});q.push_back({setup.phase,true,S+4,4});q.push_back({setup.phase,false,U(Reg::Esi),0});q.push_back({setup.phase,false,U(Reg::Eax),0});}
  for(std::size_t i=0;i<actual_calls.size();++i){const auto phase=actual_calls[i].phase;const auto& a=profile.answers[i];q.push_back({phase,false,U(Reg::Esp),0});q.push_back({phase,true,a.sp,4});q.push_back({phase,false,U(Reg::Esi),0});q.push_back({phase,false,U(Reg::Edi),0});if(i+1==profile.calls)for(U n=1;n<5;++n)q.push_back({phase,true,a.sp+4*n,4});}return q;
 }
 void exact_queries(std::optional<std::size_t> prefix={}){auto expected=expected_queries();if(prefix){require(*prefix<=expected.size(),"authored query prefix within finite trail");expected.resize(*prefix);}require(input.queries==expected,"exact actual-phase GP/stack query ordering and no later or unused acquisition");}
 std::vector<std::pair<U,U>> source_words()const{
  std::vector<std::pair<U,U>> words{{S-4,BP0},{S-8,SI0},{S-12,DI0}};
  for(U i=0;i<profile.calls;++i){const U old_sp=i?profile.answers[i-1].sp+4:S-12;words.push_back({old_sp-4,i?SecondPayload:Payload});words.push_back({old_sp-8,LowerReturn});}return words;
 }
 void source_prefix(std::size_t full,bool partial=false){
  const auto expected=source_words();std::vector<const Write*> source;for(const auto& w:store.writes)if(w.role==Role::Source)source.push_back(&w);
  require(source.size()==full+(partial?1u:0u),"exact source store prefix, no later publication");
  for(std::size_t i=0;i<source.size();++i)require(source[i]->token==expected[i].first&&source[i]->data==encoded(expected[i].second)&&source[i]->done==(i<full?4u:2u),"all captured DWORD bytes and exact committed extent");
 }
 void backing(){
  auto overlay=initial_bytes;for(const auto& w:store.writes){require(w.data.size()==4&&w.done<=4,"tagged journal full DWORD and completed prefix");for(U n=0;n<w.done;++n)overlay[w.token+n]=w.data[n];}
  require(store.data==overlay,"complete current backing follows ordered driver/setup/source/import/lower effects");
 }
 std::vector<Write> traffic()const{
  std::vector<Write> out;auto add=[&](Role role,U at,U value,Phase phase=Phase{}){out.push_back({role,phase,at,encoded(value),4});};
  if(mode==4)add(Role::Setup,S+0x100,setup.return_eip);
  add(Role::Driver,S,entered.return_eip);add(Role::Source,S-4,BP0);
  if(mode==4)add(Role::Import,S+8,profile.count,setup.phase);
  add(Role::Source,S-8,SI0);if(mode==4)add(Role::Import,S+4,profile.begin,setup.phase);add(Role::Source,S-12,DI0);
  for(U i=0;i<profile.calls;++i){const U old_sp=i?profile.answers[i-1].sp+4:S-12;add(Role::Source,old_sp-4,i?SecondPayload:Payload);add(Role::Source,old_sp-8,LowerReturn);const auto& a=profile.answers[i];const auto phase=actual_calls[i].phase;
   add(Role::Import,a.sp,PopWord+i,phase);if(i+1==profile.calls){add(Role::Import,a.sp+4,RestoredDI,phase);add(Role::Import,a.sp+8,RestoredSI,phase);add(Role::Import,a.sp+12,RestoredBP,phase);add(Role::Import,a.sp+16,entered.return_eip,phase);}}
  return out;
 }
 void final(){
  require(actual_calls.size()==profile.calls,"finite actual lower calls exactly match authored profile");source_prefix(3+2*profile.calls);exact_queries();unused();
  if(profile.calls){const auto& a=profile.answers[profile.calls-1];require(cpu.reg(Reg::Esp).read()==a.sp+20&&cpu.reg(Reg::Edi).read()==RestoredDI&&cpu.reg(Reg::Esi).read()==RestoredSI&&cpu.reg(Reg::Ebp).read()==RestoredBP&&cpu.reg(Reg::Ecx).read()==PopWord+profile.calls-1,"five actual final words drive current epilogue");
   for(U i=0;i<profile.calls;++i){const auto& r=input.replies.at(actual_calls[i].phase.ordinal);require(r.gp.size()==3&&r.stack.size()==(i+1==profile.calls?20u:4u),"only three GP and reached sparse final/nonfinal stack inputs");}}
  else require(cpu.reg(Reg::Esp).read()==S+4&&cpu.reg(Reg::Edi).read()==DI0&&cpu.reg(Reg::Esi).read()==SI0&&cpu.reg(Reg::Ebp).read()==BP0,"zero-iteration source consumes actual saved words without a lower phase");
  require(status(flags)==Status{All,0x44},"last reached equality CMP flags persist through epilogue");
  const auto expected=traffic();require(store.writes.size()==expected.size()&&store.imports.empty(),"exact traffic size and completed materializations");for(std::size_t i=0;i<expected.size();++i){const auto& w=store.writes[i];const auto& x=expected[i];require(w.role==x.role&&w.phase==x.phase&&w.token==x.token&&w.data==x.data&&w.done==x.done,"independent ordered source and actual-phase traffic");}
  backing();missing([&]{(void)cpu.primitive_context(entered);},"real RET closes actual range call");
 }
};
struct InspectScope{RangeStore& store;explicit InspectScope(RangeStore& s):store(s){store.inspection=true;}~InspectScope(){store.inspection=false;}};
void RangeLower::unresolved_direct_call(RuntimeMathContextRangeNativeEvidenceCallee evidence,const CandidateNativeMathReporterContext& context){
 auto& c=owner;const std::size_t i=c.actual_calls.size();require(i<c.profile.calls&&i<2,"unexpected loop visit is assertion failure, never another supplied packet");const Call call=context.native.call;c.actual_calls.push_back(call);InspectScope inspect(c.store);
 const U old_sp=i?c.profile.answers[i-1].sp:S-16;
 require(evidence==RuntimeMathContextRangeNativeEvidenceCallee::Direct4203d838&&U(evidence)==0x4203D838,"explicit unresolved direct evidence only");
 require(call.instruction==0x4204D789&&call.return_eip==LowerReturn&&call.pre_call_esp==old_sp&&call.entry_esp==old_sp-4,"actual CALL5 and current physical argument/return geometry");
 require(call.phase.invocation==c.entered.phase.invocation&&call.phase.ordinal==c.entered.phase.ordinal+i+1,"each loop issues a fresh actual phase relative to incoming call");
 require(decoded(context.native.storage.read_bytes(call.entry_esp,4))==LowerReturn&&decoded(context.native.storage.read_bytes(call.entry_esp+4,4))==(i?SecondPayload:Payload),"checked context sees physical CALL return and captured payload");
 const U expected_si=i?c.addresses[i]:c.first_callback_si;const U expected_di=i?c.profile.answers[i-1].di:c.profile.begin+c.profile.count*4;
 require(context.entry_gp.read_register(Reg::Esi)==expected_si&&context.entry_gp.read_register(Reg::Edi)==expected_di,"callback sees actual current iterator/end, no guessed preservation");
 const U cmp=i?c.profile.answers[i-1].cmp_flags:c.profile.initial_cmp;require(status(c.flags)==Status{All,cmp},"ordinary callback independently checks preceding literal CMP flags");
 const auto& a=c.profile.answers[i];Reply r;r.phase=call.phase;r.gp={{Reg::Esp,a.sp},{Reg::Esi,a.si},{Reg::Edi,a.di}};bind_word(r,a.sp,PopWord+U(i));
 if(i+1==c.profile.calls){bind_word(r,a.sp+4,RestoredDI);bind_word(r,a.sp+8,RestoredSI);bind_word(r,a.sp+12,RestoredBP);bind_word(r,a.sp+16,c.entered.return_eip);}
 if(c.alter_reply)c.alter_reply(r);require(c.input.replies.emplace(call.phase.ordinal,std::move(r)).second,"only this actual phase receives its immutable sparse input packet");
}
void positive_catalog(){
 for(bool watch:{false,true})for(U i=0;i<12;++i){Scenario c(i);c.enter();c.run(watch);c.final();if(watch)++observer_anchors;else ++ordinary_anchors;
  if(c.profile.calls==0)require(c.store.absent(c.profile.begin),"zero-call profile has no bound pointee or implicit access");}
}
void callback_catalog(){construction=true;
 for(bool watch:{false,true}){
  {Scenario c;c.mode=1;c.first_callback_si=Q;bool changed=false;c.store.after_read=[&](U at){if(at==P&&!changed){changed=true;require(c.store.window==encoded(Payload),"C01 current pointee owned buffer captured");c.cpu.define_register(Reg::Esp,0x130080);c.cpu.define_register(Reg::Esi,Q);}};
   c.enter();c.run(watch);c.final();require(changed&&c.store.absent(0x13007C)&&c.store.absent(Q),"C01 captured PUSH publishes at old SP from old pointee without alternate reads");
  }
  {Scenario c(2);c.mode=2;c.addresses[1]=Q;c.store.omit(P+4);c.store.seed(Q,SecondPayload);c.profile.answers[1]={S-16,Q,Q+4,Q+4,0,0x44};
   c.enter();c.run(watch);c.final();require(c.gp_changed&&c.actual_calls.size()==2,"C02 EDI query mutation affects next genuine pointee, not captured CMP operands");
  }
  {Scenario c;c.mode=3;c.profile.begin=S-20;c.profile.initial_cmp=0x85;c.profile.answers[0]={S-16,S-20,S-16,S-16,0x14,0x44};c.addresses[0]=S-20;c.first_callback_si=S-20;c.store.omit(P);c.store.seed(S+4,S-20);c.store.seed(S-20,Payload);
   c.enter();c.run(watch);c.final();require(c.store.raw_word(S-20)==LowerReturn,"C03 genuine source CALL overwrites prior stack-known pointee only after payload capture");
  }
 }
 {Scenario c;c.mode=4;c.enter(true);c.run(true);c.final();require(c.gp_changed&&c.setup.phase.ordinal<c.entered.phase.ordinal,"C04 real setup metadata acquired with both original LEA descriptors");}
 construction=false;
}
void rejection_catalog(){construction=true;
 for(bool watch:{false,true})for(U id=1;id<=27;++id){
  const auto absent=id==1?std::optional<Reg>{Reg::Edi}:id==2?std::optional<Reg>{Reg::Ebp}:id==3?std::optional<Reg>{Reg::Esi}:std::optional<Reg>{};
  Scenario c(1,absent);c.reject_id=id;
  if(id==6)c.store.omit(S+8);if(id==7)c.store.short_address=S+8;
  if(id==8)c.store.omit(S+4);if(id==9)c.store.short_address=S+4;
  if(id==10)c.store.omit(P);if(id==11)c.store.short_address=P;
  if(id>=12&&id<=21){
   c.profile.answers[0].sp=T;for(U n=0;n<4;++n)c.store.seed(T+4*n,0xDDDD0000+n);c.store.seed(T+16,Incoming);
   c.alter_reply=[&,id](Reply& r){
    if(id==12)r.gp.erase(Reg::Esp);if(id==13)r.gp.erase(Reg::Esi);if(id==14)r.gp.erase(Reg::Edi);
    if(id==15||(id>=17&&id<=20)){const U offset=id==15?0:4*(id-16);for(U n=0;n<4;++n)r.stack.erase(T+offset+n);}
    if(id==21)bind_word(r,T+16,0xBAD0BAD0);
   };if(id==16)c.input.short_pop=true;
  }
  if(id>=22&&id<=26){const U ordinal=id-22;c.store.fail_ordinal=ordinal;c.store.seed(S-4*(ordinal+1),0xAABBCCDD);}
  if(id==27)c.alter_reply=[&](Reply&){c.store.role=Role::Lower;try{const auto marker=encoded(0xFACEB00C);c.cpu.primitive_context(c.actual_calls.back()).storage.write_bytes(0x40000000,marker);}catch(...){c.store.role=Role::Source;throw;}c.store.role=Role::Source;throw LowerFailure("dedicated reached lower failure");};
  c.enter();if(id==4)c.cpu.reg(Reg::Esp)=c.cpu.reg(Reg::Ebx);if(id==5)c.cpu.define_register(Reg::Esp,S+4);
  if(id==27){
   bool caught=false;try{c.run(watch);}catch(const LowerFailure&){caught=true;}require(caught&&c.actual_calls.size()==1,"R27 actual lower throw propagates only its dedicated type");c.at(0x4204D789);c.source_prefix(5);require(c.store.raw_word(0x40000000)==0xFACEB00C&&c.store.raw_word(S)==Incoming,"R27 full prefix and lower marker survive");
   const auto before=c.input.queries.size();const U fp0=c.input.initial_fp,fp1=c.input.returned_fp;
   missing([&]{(void)c.cpu.reg(Reg::Esp).read();},"R27 CPU poison");require(c.input.queries.size()==before,"CPU poison precedes provider query");
   missing([&]{(void)c.fp_view->read_field(cw,0,0);},"R27 zero-extent FP view poison");require(c.input.initial_fp==fp0&&c.input.returned_fp==fp1,"FP poison precedes bytes provider");
   missing([&]{(void)c.flags.read(0);},"R27 condition poison at mask0");c.exact_queries(0);c.unused();c.backing();continue;
  }
  if(id>=22&&id<=26){bool caught=false;try{c.run(watch);}catch(const WriteFailure&){caught=true;}require(caught,"exact injected source write failure type");}
  else missing([&]{c.run(watch);},"specific authored unavailable source operand");
  const U reached[]={0,0x4204D781,0x4204D777,0x4204D77D,0,0,0x4204D77A,0x4204D77A,0x4204D77E,0x4204D77E,0x4204D787,0x4204D787,0x4204D78E,0x4204D78F,0x4204D792,0x4204D78E,0x4204D78E,0x4204D796,0x4204D797,0x4204D798,0x4204D799,0x4204D799,0x4204D777,0x4204D77D,0x4204D781,0x4204D787,0x4204D789};
  if(reached[id])c.at(reached[id]);else require(c.last_pc==0&&c.visits.empty(),"constructor rejection has no own row");
  require(c.actual_calls.size()==((id>=12&&id<=21)?1u:0u),"only reached normal return profiles have one lower callback");
  if(id<=11){
   const U complete=id==1?2:id==3||id==6||id==7?1:id==8||id==9?2:id==10||id==11?3:0;c.source_prefix(complete);c.exact_queries(0);
   const Status expected=id==10||id==11?Status{All,c.profile.initial_cmp}:Status{c.profile.entry_known,c.profile.entry_value};require(status(c.flags)==expected,"source-local missing input retains exact preceding flags");
   if(id!=4)require(c.cpu.reg(Reg::Esp).read()==(id==5?S+4:S-4*complete),"no unperformed source stack effect");
   if(id==1){require(c.cpu.reg(Reg::Ebp).read()==S-4&&c.cpu.reg(Reg::Esi).read()==P&&c.cpu.reg(Reg::Eax).read()==1,"R01 retains the completed frame and both formal loads before the real PUSH EDI guard");missing([&]{(void)c.cpu.reg(Reg::Edi).read();},"R01 unavailable EDI remains unavailable after metadata self-MOV");}
   if(id==3)require(c.cpu.reg(Reg::Ebp).read()==S-4&&c.cpu.reg(Reg::Eax).read()==1,"R03 completed frame/count before missing initial ESI");
   if(id>=6&&id<=9)require(c.cpu.reg(Reg::Ebp).read()==S-4,"formal failure retains real source frame");
   if(id>=8&&id<=9)require(c.cpu.reg(Reg::Esi).read()==SI0&&c.cpu.reg(Reg::Eax).read()==1,"begin read failure does not replace initial ESI");
   if(id>=10)require(c.cpu.reg(Reg::Esi).read()==P&&c.cpu.reg(Reg::Edi).read()==P+4,"pointee failure follows genuine LEA/CMP");
  }else if(id>=12&&id<=21){
   c.source_prefix(5);const std::size_t query_count=id==12?1:id==13?3:id==14?4:id==15||id==16?2:id==21?8:id-12;c.exact_queries(query_count);
   const Status expected=id<=13||id==15||id==16?Status{}:id==14?Status{All,c.profile.answers[0].add_flags}:Status{All,0x44};require(status(c.flags)==expected,"returned-input rejection preserves reached ADD/CMP or live unknown flags");
   if(id==13||id==14)require(c.cpu.reg(Reg::Ecx).read()==PopWord&&c.cpu.reg(Reg::Esp).read()==T+4&&c.store.raw_word(T)==PopWord,"POPECX current materialization and SP/ECX update retained");
   if(id==14)require(c.cpu.reg(Reg::Esi).read()==P+4,"missing current EDI retains completed ADD result without stale end");
   if(id==15||id==16)require(c.cpu.reg(Reg::Esp).read()==T&&c.store.raw_word(T)==0xDDDD0000,"missing/short POPECX rejects stale backing without increment");
   if(id>=17){require(c.cpu.reg(Reg::Esp).read()==T+4*(id==21?4:id-16)&&c.cpu.reg(Reg::Ecx).read()==PopWord,"exact preceding current epilogue span count and POP ECX");
    if(id>=18)require(c.cpu.reg(Reg::Edi).read()==RestoredDI,"completed current POP EDI retained");
    if(id>=19)require(c.cpu.reg(Reg::Esi).read()==RestoredSI,"completed current POP ESI retained");
    if(id>=20)require(c.cpu.reg(Reg::Ebp).read()==RestoredBP,"completed current POP EBP retained");
    const U failed_offset=id==21?16:4*(id-16);require(c.store.raw_word(T+failed_offset)==(id==21?0xBAD0BAD0u:id==20?Incoming:0xDDDD0000u+failed_offset/4),"failed current word preserves stale or actual contradictory import exactly");
   }
  }else if(id>=22){
   const U ordinal=id-22;const std::array<U,5> expected{0xAABBB0B0,0xAABBE510,0xAABBE1D1,0xAABBC0DE,0xAABBD78E};c.source_prefix(ordinal,true);c.exact_queries(0);
   require(c.store.raw_word(S-4*(ordinal+1))==expected[ordinal]&&c.cpu.reg(Reg::Esp).read()==S-4*ordinal,"entire failed DWORD suffix and captured precommit ESP");
   require(c.cpu.reg(Reg::Ebp).read()==(ordinal?S-4:BP0),"frame MOV occurs only after completed first PUSH");
   require(status(c.flags)==(ordinal<3?Status{All,All}:Status{All,c.profile.initial_cmp}),"partial store retains exact flags before/after initial CMP");
  }
  require(c.store.raw_word(S)==Incoming,"source failure preserves actual original incoming return");c.live();c.backing();
 }
 construction=false;
}
const std::set<U> selected_rows{0x4204D775u,0x4204D777u,0x4204D778u,0x4204D77Au,0x4204D77Du,0x4204D77Eu,0x4204D781u,0x4204D782u,0x4204D785u,0x4204D787u,0x4204D789u,0x4204D78Eu,0x4204D78Fu,0x4204D792u,0x4204D794u,0x4204D796u,0x4204D797u,0x4204D798u,0x4204D799u};
const std::set<std::pair<U,U>> selected_edges{{0x4204D775u,0x4204D777u},{0x4204D777u,0x4204D778u},{0x4204D778u,0x4204D77Au},{0x4204D77Au,0x4204D77Du},{0x4204D77Du,0x4204D77Eu},{0x4204D77Eu,0x4204D781u},{0x4204D781u,0x4204D782u},{0x4204D782u,0x4204D785u},{0x4204D785u,0x4204D792u},{0x4204D787u,0x4204D789u},{0x4204D789u,0x4204D78Eu},{0x4204D78Eu,0x4204D78Fu},{0x4204D78Fu,0x4204D792u},{0x4204D792u,0x4204D794u},{0x4204D794u,0x4204D787u},{0x4204D794u,0x4204D796u},{0x4204D796u,0x4204D797u},{0x4204D797u,0x4204D798u},{0x4204D798u,0x4204D799u}};
void row_file(const char* name,const std::set<U>& rows){std::ofstream f(name);require(bool(f),"row export opens");for(U pc:rows)f<<std::hex<<pc<<'\n';f.flush();require(bool(f),"row export flushes");}
void edge_file(const char* name,const std::set<std::pair<U,U>>& edges){std::ofstream f(name);require(bool(f),"edge export opens");for(const auto& e:edges)f<<std::hex<<e.first<<"->"<<e.second<<'\n';f.flush();require(bool(f),"edge export flushes");}
void coverage(){
 require(positive_rows==selected_rows&&positive_edges==selected_edges,"positive own row and internal edge sets are exactly19 each");
 require(std::includes(selected_rows.begin(),selected_rows.end(),constructed_rows.begin(),constructed_rows.end())&&std::includes(selected_edges.begin(),selected_edges.end(),constructed_edges.begin(),constructed_edges.end()),"constructed own rows/edges add zero selections");
 require(ordinary_anchors==12&&observer_anchors==12&&ordinary_cases==30&&observer_cases==31,"exact finite positive and constructed source invocation counts");
 row_file("context-range-positive-coverage.txt",positive_rows);row_file("context-range-constructed-coverage.txt",constructed_rows);edge_file("context-range-positive-edges.txt",positive_edges);edge_file("context-range-constructed-edges.txt",constructed_edges);
}
void trace(std::uint32_t pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const Call& actual){require(bool(observer_callback),"trace belongs to an active isolated source invocation");observer_callback(pc,actual);}
} // namespace range_fixture
int main(){using namespace range_fixture;try{stage="twelve finite positive profiles";positive_catalog();stage="four callback and alias profiles";callback_catalog();stage="twenty-seven bounded rejection profiles";rejection_catalog();stage="four independent row and edge exports";coverage();std::cout<<"Context range: "<<checks<<" checks passed; ordinary anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; constructed ordinary "<<ordinary_cases<<" / observer "<<observer_cases<<"; positive rows "<<positive_rows.size()<<" / edges "<<positive_edges.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Context range "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
