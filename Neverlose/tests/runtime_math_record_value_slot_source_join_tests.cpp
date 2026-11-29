#include "runtime_math_record_value_slot_observer.hpp"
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
namespace value_slot_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;using Bytes=std::vector<std::uint8_t>;
using Context=CandidateNativeMathReporterContext;using Evidence=RuntimeMathRecordSlotNativeEvidenceCallee;
constexpr U IAT=0x421B8EC4,OldIAT=0x421B8D4C,Target=0x72002000,DI=0xF00DCAFE,All=0x8D5;
constexpr U CReturn=0x69000B05,DReturn=0x4203E011,IReturn=0x4202A1B1;constexpr K cw{F::X87ControlWord,0};
struct Vector{U bits,product,result,mul_flags,add_flags;};
constexpr Vector payload{4,0x60,0x425284B0,0,0},minus_one{0xFFFFFFFF,0xFFFFFFE8,0x42528438,0,1};
std::size_t checks{};U ordinary_positive{},observer_positive{},ordinary_constructed{},observer_constructed{};
bool constructed{};const char* stage="unrun";std::set<U> parent_positive,child_positive,parent_constructed,child_constructed;
std::function<void(bool,U,const CandidateNativeCallBoundary&)> active_trace;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct LowerFailure:std::runtime_error{using std::runtime_error::runtime_error;};
void check(bool yes,const char* why){++checks;if(!yes)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
struct FlagBits{U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& s){(void)s.read(0);FlagBits x;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{x.value|=s.read(bit);x.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return x;}
Bytes bytes(U x){return {std::uint8_t(x),std::uint8_t(x>>8),std::uint8_t(x>>16),std::uint8_t(x>>24)};}
U decode(std::span<const std::uint8_t> b){check(b.size()==4,"exact independently inspected DWORD");U x=0;for(U n=0;n<4;++n)x|=U(b[n])<<(8*n);return x;}
enum class Kind{Source,Import,Mutation,Erase,Lower};
struct Event{Kind kind;U at;Bytes data;U done;};
struct Memory final:CandidateStorageEffects {
 std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;std::vector<std::pair<U,Bytes>> imports;
 U site{},formal{},pointee{},index{},target_reads{},old_reads{},formal_reads{},pointee_reads{},index_reads{},fail_token{},prefix{};
 bool executing{},inspection{},lower{},short_formal{},short_pointee{},short_index{},short_target{};
 std::function<void(U)> after_read,after_write;
 void put(U at,U x){const auto b=bytes(x);for(U n=0;n<4;++n)cells[at+n]=b[n];}
 void mutate(U at,U x){events.push_back({Kind::Mutation,at,bytes(x),4});put(at,x);}
 void erase(U at){events.push_back({Kind::Erase,at,{},4});for(U n=0;n<4;++n)cells.erase(at+n);}
 bool absent(U at)const{for(U n=0;n<4;++n)if(cells.contains(at+n))return false;return true;}
 U peek(U at)const{U x=0;for(U n=0;n<4;++n)x|=U(cells.at(at+n))<<(8*n);return x;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional joined storage only");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(count&&at<=OldIAT+3&&W(at)+count>OldIAT){++old_reads;throw UnsupportedCandidateNativeAbiPath("old IAT unavailable");}
  const bool source=!inspection;
  if(source){if(at==IAT)++target_reads;if(at==formal)++formal_reads;if(at==pointee)++pointee_reads;if(at==index)++index_reads;}
  buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("genuinely absent joined byte");buffer.push_back(cells.at(at+n));}
  if(source&&((at==formal&&short_formal)||(at==pointee&&short_pointee)||(at==index&&short_index)||(at==IAT&&short_target)))buffer.pop_back();
  if(source&&after_read)after_read(at);return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> input)override{
  const Bytes capture(input.begin(),input.end());Kind kind=lower?Kind::Lower:Kind::Source;
  if(!imports.empty()){check(imports.front().first==at&&imports.front().second==capture,"actual I import has exact captured bytes");kind=Kind::Import;imports.erase(imports.begin());}
  events.push_back({kind,at,capture,0});const auto e=events.size()-1;
  for(U n=0;n<capture.size();++n){if(kind==Kind::Source&&executing&&fail_token==at&&n==prefix)throw UnsupportedCandidateNativeAbiPath("bounded source prefix2");cells[at+n]=capture[n];++events[e].done;}
  if(kind==Kind::Source&&after_write)after_write(at);
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Packet{CandidateNativeCallPhase phase{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;};
void word(Packet& p,U at,U x){const auto b=bytes(x);for(U n=0;n<4;++n)p.cells[at+n]=b[n];}
struct StackQuery{CandidateNativeCallPhase phase;U at,count;bool operator==(const StackQuery&)const=default;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
 Memory& memory;explicit Inputs(Memory& m):memory(m){};std::optional<Packet> returned;Bytes buffer;
 std::vector<std::pair<CandidateNativeCallPhase,R>> gp_queries;std::vector<StackQuery> stack_queries;U entry_fp{},post_fp{},entry_fs{},post_fs{};
 const Packet& packet(CandidateNativeCallPhase p){if(!returned||returned->phase!=p)throw UnsupportedCandidateNativeAbiPath("no exact actual I packet");return *returned;}
 U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p,r});const auto& gp=packet(p).gp;if(!gp.contains(r))throw UnsupportedCandidateNativeAbiPath("absent returned GP");return gp.at(r);}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
  stack_queries.push_back({p,at,count});const auto& cells=packet(p).cells;buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("absent exact current I span");buffer.push_back(cells.at(at+n));}
  memory.imports.push_back({at,buffer});return buffer;
 }
 U exception_chain_head_at_entry()override{++entry_fs;throw UnsupportedCandidateNativeAbiPath("FS entry unavailable");}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++post_fs;throw UnsupportedCandidateNativeAbiPath("FS return unavailable");}
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("FP entry unavailable");}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{++post_fp;throw UnsupportedCandidateNativeAbiPath("FP return unavailable");}
};
struct Case;
struct Lower final:RuntimeMathRecordSlotNativeUnresolvedCallBindings{Case& c;explicit Lower(Case& x):c(x){};void unresolved_indirect_call(Evidence,U,const Context&)override;};
struct Case {
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 U S,B,P=0x200000,T,restored,final_ecx,expected_target=Target,pushed=4,calls{},last_pc{};
 Vector arithmetic=payload;bool moved{},observed{},saw_D{},last_child{},sentinel{};
 CandidateNativeCallBoundary C{},D{},I{};std::map<U,std::uint8_t> seed;
 std::function<void(bool,U)> on_row;std::function<void(Packet&)> on_lower;
 Case(U residue=0,bool redirect=false,bool alias=false,std::optional<R> missing={})
 :inputs(memory),cpu(memory,alias?CandidateNativeStackBounds{0x421B8E00,0x421B9000,"nested target alias envelope"}:CandidateNativeStackBounds{0xF0000,0x140000,"explicit parent child current frames"},inputs,9741),fp(inputs,9741),flags(9741),lower(*this),
 S(alias?0x421B8ED8u:0x100000u+residue),B(alias?0x421B8F00u:0x108080u),T(redirect?0x120080u:S-12),restored(redirect?0xCAFEBABEu:B),final_ecx(redirect?0x55667788u:0x2468ACE0u),moved(redirect){
  cpu.define_register(R::Esp,S+4);if(missing!=R::Ebp)cpu.define_register(R::Ebp,B);if(missing!=R::Edi)cpu.define_register(R::Edi,DI);
  memory.formal=B+0x10;memory.pointee=P;memory.index=S-4;memory.put(B+0x10,P);memory.put(P,pushed);memory.put(IAT,expected_target);
  if(redirect){memory.put(T,0x0BADF00D);memory.put(T+4,DReturn);memory.put(T+8,0x10203040);memory.put(T+12,CReturn);}
 }
 void enter(){C=cpu.begin_call(0x69000B00,5);check(C.entry_esp==S&&C.return_eip==CReturn&&memory.peek(S)==CReturn,"real enclosing C CALL5 and incoming return");memory.events.clear();seed=memory.cells;}
 void run(bool watch){
  observed=watch;if(constructed){if(watch)++observer_constructed;else ++ordinary_constructed;}
  memory.executing=true;active_trace=[&](bool child,U pc,const CandidateNativeCallBoundary& actual){
   memory.site=last_pc=pc;last_child=child;
   if(child){D=actual;saw_D=true;check(D.instruction==0x4203E00C&&D.return_eip==DReturn&&D.entry_esp==S-8&&D.phase.invocation==C.phase.invocation&&D.phase.ordinal==C.phase.ordinal+1,"lexical D is actual source-issued parent CALL5");}
   else check(actual.phase==C.phase&&actual.instruction==C.instruction,"lexical parent C boundary remains actual");
   if(on_row)on_row(child,pc);
  };
  const RuntimeMathRecordValueSlotSourceNativeComponents components{lower};
  try{if(watch)fc::observed_value_slot_parent(C,cpu,fp,flags,components);else apply_runtime_math_record_value_4203e007_ordinary(C,cpu,fp,flags,components);}
  catch(...){active_trace={};memory.executing=false;throw;}active_trace={};memory.executing=false;
 }
 void reached(bool child,U pc){if(observed)check(last_child==child&&last_pc==pc,"exact observed failure owner and row");}
 void no_unused(){check(memory.old_reads==0,"old IAT never acquired");check(inputs.entry_fp==0&&inputs.post_fp==0&&inputs.entry_fs==0&&inputs.post_fs==0,"unavailable FP/FS inputs stay unused");}
 void queries(U n,bool esp=true){
  const std::vector<std::pair<CandidateNativeCallPhase,R>> gp=esp?std::vector<std::pair<CandidateNativeCallPhase,R>>{{I.phase,R::Esp}}:std::vector<std::pair<CandidateNativeCallPhase,R>>{};
  check(inputs.gp_queries==gp,"exact I ESP request only, no unused GP or D packet");std::vector<StackQuery> q;for(U k=0;k<n;++k)q.push_back({I.phase,T+4*k,4});check(inputs.stack_queries==q,"exact I span trail with no later span");
 }
 void live(bool child){
  check(cpu.reg(R::Esp).read_masked(0)==0&&flags.read(0)==0,"own rejection CPU/conditions live without input");auto view=fp.snapshot_view();check(bool(view),"own rejection FP snapshot live");
  if(child){if(observed)check(saw_D&&cpu.primitive_context(D).call.phase==D.phase,"actual lexical D retained");
   else rejected([&]{(void)cpu.primitive_context(C);},"ordinary child-active state excludes C without synthesizing D");}
  else check(cpu.primitive_context(C).call.phase==C.phase,"actual C retained");no_unused();
 }
 void source_writes(std::size_t complete,bool failed=false){
  const std::array<U,5> at{S-4,S-8,S-12,S-16,S-20},value{pushed,DReturn,B,arithmetic.result,IReturn};std::vector<const Event*> v;
  for(const auto& e:memory.events)if(e.kind==Kind::Source)v.push_back(&e);check(v.size()==complete+(failed?1u:0u),"no invented source publication");
  for(std::size_t k=0;k<v.size();++k)check(v[k]->at==at[k]&&v[k]->data==bytes(value[k])&&v[k]->done==(k<complete?4u:2u),"exact full source DWORD and completed prefix");
 }
 void overlay(){auto expected=seed;for(const auto& e:memory.events){if(e.kind==Kind::Erase){check(e.data.empty()&&e.done==4,"explicit byte erasure");for(U n=0;n<4;++n)expected.erase(e.at+n);}
  else{check(e.data.size()==4&&e.done<=4,"full journal DWORD");for(U n=0;n<e.done;++n)expected[e.at+n]=e.data[n];}}check(memory.cells==expected,"ordered source/import/mutation overlay matches all current backing");}
 void final(U extra=0){
  source_writes(5);check(calls==1&&memory.target_reads==1,"one actual nested I and current target acquisition");
  check(cpu.reg(R::Ebp).read()==restored&&cpu.reg(R::Ecx).read()==final_ecx&&cpu.reg(R::Esp).read()==T+16,"four current words drive both epilogues");
  check(flags_of(flags)==FlagBits{},"normal I leaves live unknown epilogue flags");queries(4);no_unused();
  check(inputs.returned&&inputs.returned->gp.size()==1&&inputs.returned->cells.size()==16&&memory.imports.empty(),"only one GP and four current words, all imports complete");
  const std::array<U,9> at{S-4,S-8,S-12,S-16,S-20,T,T+4,T+8,T+12},values{pushed,DReturn,B,arithmetic.result,IReturn,restored,DReturn,final_ecx,CReturn};std::vector<const Event*> v;
  for(const auto& e:memory.events)if(e.kind==Kind::Source||e.kind==Kind::Import)v.push_back(&e);
  check(v.size()==9&&memory.events.size()==9+extra,"exact journal plus explicit constructed mutations");
  for(std::size_t k=0;k<9;++k)check(v[k]->kind==(k<5?Kind::Source:Kind::Import)&&v[k]->at==at[k]&&v[k]->data==bytes(values[k])&&v[k]->done==4,"independent nine-event source/current-phase journal");
  overlay();rejected([&]{(void)cpu.primitive_context(C);},"real parent RET closes C");rejected([&]{(void)cpu.primitive_context(I);},"real I completed");
  if(observed)rejected([&]{(void)cpu.primitive_context(D);},"source child RET closes D");
 }
};
struct Inspection{Memory& m;explicit Inspection(Memory& x):m(x){m.inspection=true;}~Inspection(){m.inspection=false;}};
void Lower::unresolved_indirect_call(Evidence evidence,U target,const Context& context){
 ++c.calls;check(c.calls==1,"one unresolved nested algorithm");c.I=context.native.call;const auto& call=c.I;Inspection inspection(c.memory);
 check(evidence==Evidence::Indirect421b8ec4&&U(evidence)==IAT&&target==c.expected_target,"current evidence cell and captured guest target distinct");
 check(call.instruction==0x4202A1AB&&call.return_eip==IReturn&&call.pre_call_esp==c.S-16&&call.entry_esp==c.S-20,"actual I CALL6 geometry");
 check(call.phase.invocation==c.C.phase.invocation&&call.phase.ordinal==c.C.phase.ordinal+2,"real I ordinal includes source-owned D");
 check(decode(context.native.storage.read_bytes(call.entry_esp,4))==IReturn&&decode(context.native.storage.read_bytes(call.entry_esp+4,4))==c.arithmetic.result,"genuine physical I return and sole adjacent argument");
 check(context.entry_gp.read_register(R::Edi)==DI&&context.entry_gp.read_register(R::Ebp)==c.S-12&&context.entry_gp.read_register(R::Eax)==c.arithmetic.result,"reached source-known callback GP packet");
 check(flags_of(c.flags)==FlagBits{All,c.arithmetic.add_flags},"ordinary I callback literal ADD flags");
 if(c.sentinel){auto x=context.entry_fp.read_field(cw,0,2);check(x.size==2&&x.bytes[0]==0x7F&&x.bytes[1]==3,"known CW preserved across source bodies without FP input");}
 check(c.inputs.gp_queries.empty()&&c.inputs.stack_queries.empty(),"no D or premature I returned inputs");
 Packet out;out.phase=call.phase;out.gp={{R::Esp,c.T}};word(out,c.T,c.restored);word(out,c.T+4,DReturn);word(out,c.T+8,c.final_ecx);word(out,c.T+12,c.C.return_eip);
 if(c.on_lower)c.on_lower(out);c.inputs.returned=std::move(out);
}
void row_checks(Case& c,bool child,U pc){
 if(child&&pc==0x4202A1A5)check(c.cpu.reg(R::Eax).read()==c.arithmetic.product&&flags_of(c.flags)==FlagBits{0x801,c.arithmetic.mul_flags},"independent IMUL low32 and exact known CF/OF after undefined-bit invalidation");
 if(child&&(pc==0x4202A1AA||pc==0x4202A1AB))check(c.cpu.reg(R::Eax).read()==c.arithmetic.result&&flags_of(c.flags)==FlagBits{All,c.arithmetic.add_flags},"literal full ADD state before argument and actual I");
 if(child&&pc==0x4202A1AB)check(c.memory.peek(c.S-16)==c.arithmetic.result,"physical pre-CALL argument");
 if(child&&pc==0x4202A1B2)check(c.cpu.primitive_context(c.D).call.phase==c.D.phase&&flags_of(c.flags)==FlagBits{},"actual D current at its RET after normal I");
 if(!child&&pc==0x4203E011){check(c.cpu.primitive_context(c.C).call.phase==c.C.phase,"actual C resumes only after child RET");rejected([&]{(void)c.cpu.primitive_context(c.D);},"D already closed before parent POP");c.queries(2);}
 if(!child&&pc==0x4203E012)c.queries(3);
}
void normal_cases(){
 for(U r=0;r<16;++r){Case c(r);c.enter();check(flags_of(c.flags)==FlagBits{},"ordinary initial flags genuinely unknown");c.run(false);c.final();++ordinary_positive;}
 {Case c(0,true);c.enter();c.run(false);c.final();++ordinary_positive;}
 for(bool redirect:{false,true}){Case c(0,redirect);c.flags.apply({All,All,0});c.on_row=[&](bool child,U pc){row_checks(c,child,pc);};c.enter();c.run(true);c.final();++observer_positive;}
}
void constructions(){constructed=true;
 {Case c;c.P=c.S-4;c.memory.pointee=c.P;c.memory.put(c.B+0x10,c.P);c.memory.put(c.P,4);bool used=false;
  c.memory.after_read=[&](U at){if(at==c.P&&!used){used=true;check(c.memory.buffer==bytes(4),"C01 owned pointee buffer before callbacks");c.cpu.define_register(R::Esp,0x130080);c.cpu.define_register(R::Eax,0x200100);c.memory.mutate(c.P,1);}};
  c.enter();c.run(false);c.final(1);check(used&&c.memory.absent(0x13007C),"C01 captured parent PUSH excludes changed live SP and consumes original owned overlapping pointee");
 }
 {Case c;c.arithmetic=minus_one;bool changed=false;c.on_row=[&](bool child,U pc){if(child&&pc==0x4202A1A1){check(!changed,"C02 one actual current index change");changed=true;c.memory.mutate(c.S-4,0xFFFFFFFF);}row_checks(c,child,pc);};
  c.enter();c.run(true);c.final(1);check(changed,"C02 actual child reads changed backing, historical parent publication remains4");
 }
 {Case c;bool used=false;c.memory.after_read=[&](U at){if(at==IAT&&!used){used=true;check(c.memory.buffer==bytes(Target),"C03 owned target buffer precedes mutation");c.cpu.define_register(R::Esp,0x130080);c.memory.mutate(IAT,0x73003000);}};
  c.enter();c.run(false);c.final(1);check(used&&c.memory.peek(IAT)==0x73003000&&c.memory.absent(0x13007C),"C03 genuine changed target backing and captured SP/target remain distinct");
 }
 {Case c(0,false,true);c.expected_target=0x73003000;c.memory.put(IAT,c.expected_target);check(c.S==0x421B8ED8&&c.S-20==IAT,"C04 parent S yields genuine nested return alias");c.enter();c.run(false);c.final();
  check(c.memory.peek(IAT)==IReturn&&c.memory.peek(c.S-16)==payload.result,"C04 actual CALL6 overwrites target after capture; packet reads current return");
 }
 {Case c;c.sentinel=true;const std::array<std::uint8_t,2> known{0x7F,3};c.fp.write_field(cw,0,known);c.enter();c.run(false);c.final();}
 constructed=false;
}
void failures(){constructed=true;
 for(bool watch:{false,true})for(U id=1;id<=25;++id){
  const auto missing=id==2?std::optional<R>{R::Ebp}:id==7?std::optional<R>{R::Edi}:std::optional<R>{};
  Case c(0,id>=10&&id<=16,false,missing);bool mutated=false;
  if(id==3)c.memory.erase(c.B+0x10);if(id==4)c.memory.short_formal=true;
  if(id==5)c.memory.erase(c.P);if(id==6)c.memory.short_pointee=true;
  if(id==7){c.flags.apply({All,0x845,0});const std::array<std::uint8_t,2> known{0x7F,3};c.fp.write_field(cw,0,known);}
  if(id==8)c.memory.erase(IAT);if(id==9)c.memory.short_target=true;
  if(id>=10&&id<=16)c.on_lower=[&,id](Packet& p){
   if(id==10)p.gp.clear();
   if(id==11||id==12||id==14||id==15){const U offset=id==11?0:id==12?4:id==14?8:12;for(U n=0;n<4;++n)p.cells.erase(c.T+offset+n);}
   if(id==13)word(p,c.T+4,0xBAD0BAD0);if(id==16)word(p,c.T+12,0xBAD0BAD0);
  };
  if(id>=17&&id<=21){c.memory.fail_token=c.S-4*(id-16);c.memory.prefix=2;c.memory.put(c.memory.fail_token,0xAABBCCDD);}
  if(id==22)c.on_lower=[&](Packet&){c.memory.lower=true;try{const auto b=bytes(0xBADC0FFE);c.cpu.primitive_context(c.I).storage.write_bytes(0x30000040,b);}catch(...){c.memory.lower=false;throw;}c.memory.lower=false;throw LowerFailure("deliberate actual I lower throw");};
  if(id==23)c.memory.after_write=[&](U at){if(at==c.S-4&&!mutated){mutated=true;c.memory.erase(c.S-4);}};
  if(id==24)c.memory.short_index=true;
  if(id==25)c.memory.after_read=[&](U at){if(at==c.P&&!mutated){mutated=true;c.cpu.reg(R::Ebp)=c.cpu.reg(R::Ebx);}};
  c.enter();if(id==1)c.cpu.define_register(R::Esp,c.S+4);
  if(id==22){
   bool caught=false;try{c.run(watch);}catch(const LowerFailure&){caught=true;}check(caught&&c.calls==1,"F22 dedicated actual I failure propagates");c.reached(true,0x4202A1AB);c.source_writes(5);
   check(c.memory.peek(0x30000040)==0xBADC0FFE&&c.memory.peek(c.S)==CReturn,"F22 marker and incoming return survive");
   const auto gp=c.inputs.gp_queries.size(),sq=c.inputs.stack_queries.size();const U ef=c.inputs.entry_fp,pf=c.inputs.post_fp;
   rejected([&]{(void)c.cpu.reg(R::Esp).read();},"F22 CPU poison");check(c.inputs.gp_queries.size()==gp,"CPU poison before provider");
   rejected([&]{(void)c.fp.read_field(cw,0,2);},"F22 FP poison");check(c.inputs.entry_fp==ef&&c.inputs.post_fp==pf,"FP poison before provider");
   rejected([&]{(void)c.flags.read(0);},"F22 condition zero-mask poison");check(c.inputs.stack_queries.size()==sq&&sq==0&&gp==0,"poison guards make no packet query");
   c.queries(0,false);c.no_unused();c.overlay();continue;
  }
  rejected([&]{c.run(watch);},"exact bounded own-source rejection");
  check(c.calls==((id>=10&&id<=16)?1u:0u),"only normal returned-input cases enter actual I");
  if(id<=6||id==1){c.source_writes(0);c.queries(0,false);c.live(false);check(c.memory.target_reads==0&&c.memory.peek(c.S)==CReturn,"parent rejection precedes target and preserves incoming return");
   check(flags_of(c.flags)==FlagBits{},"parent rejection keeps initial live unknown flags");
   if(id==1){check(c.last_pc==0&&c.cpu.reg(R::Esp).read()==c.S+4,"F01 rejects constructor before trace");}
   else{check(c.cpu.reg(R::Esp).read()==c.S,"F02-F06 no PUSH increment");c.reached(false,id<=4?0x4203E007:0x4203E00A);}
   if(id==5||id==6)check(c.cpu.reg(R::Eax).read()==c.P,"formal MOV precedes failed pointee acquisition");
  }
  else if(id==7){c.reached(true,0x4202A19C);c.source_writes(2);c.queries(0,false);
   check(c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Ebp).read()==c.B&&c.cpu.reg(R::Eax).read()==c.P&&c.memory.target_reads==0&&c.memory.index_reads==0,"F07 only parent payload/CALL and no child work");
   check(flags_of(c.flags)==FlagBits{All,0x845},"F07 known conditions survive source-owned D failure");auto x=c.fp.read_field(cw,0,2);check(x.size==2&&x.bytes[0]==0x7F&&x.bytes[1]==3,"F07 known CW survives live without provider");c.live(true);
  }
  else if(id==8||id==9){c.reached(true,0x4202A1AB);c.source_writes(4);c.queries(0,false);check(c.memory.target_reads==1&&c.cpu.reg(R::Esp).read()==c.S-16&&c.cpu.reg(R::Ebp).read()==c.S-12&&c.cpu.reg(R::Eax).read()==payload.result,"F08/F09 reject target before actual I registration");check(flags_of(c.flags)==FlagBits{All,0},"F08/F09 retain completed ADD flags");c.live(true);}
  else if(id>=10&&id<=16){c.source_writes(5);const U spans=id==10?0:id==11?1:id<=13?2:id==14?3:4;c.queries(spans);
   c.reached(id<=13,id<=11?0x4202A1B1:id<=13?0x4202A1B2:id==14?0x4203E011:0x4203E012);
   check(flags_of(c.flags)==FlagBits{},"normal I completion retains live unknown rejection flags");
   if(id==11)check(c.cpu.reg(R::Esp).read()==c.T&&c.memory.peek(c.T)==0x0BADF00D,"F11 no stale POP fallback or increment");
   if(id==12||id==13)check(c.cpu.reg(R::Ebp).read()==c.restored&&c.cpu.reg(R::Esp).read()==c.T+4&&c.memory.peek(c.T+4)==(id==13?0xBAD0BAD0u:DReturn),"child POP survives missing/wrong current child RET, no parent spans");
   if(id==14)check(c.cpu.reg(R::Ebp).read()==c.restored&&c.cpu.reg(R::Esp).read()==c.T+8&&c.memory.peek(c.T+8)==0x10203040,"F14 D closes but absent current parent POP rejects stale bytes");
   if(id==15||id==16)check(c.cpu.reg(R::Ebp).read()==c.restored&&c.cpu.reg(R::Ecx).read()==c.final_ecx&&c.cpu.reg(R::Esp).read()==c.T+12&&c.memory.peek(c.T+12)==(id==16?0xBAD0BAD0u:CReturn),"parent POP survives missing/wrong current parent RET without increment");
   c.live(id<=13);
  }
  else if(id>=17&&id<=21){const U k=id-17;const std::array<U,5> pc{0x4203E00A,0x4203E00C,0x4202A19E,0x4202A1AA,0x4202A1AB},expected{0xAABB0004,0xAABBE011,0xAABB8080,0xAABB84B0,0xAABBA1B1};
   c.reached(k>=2,pc[k]);c.source_writes(k,true);c.queries(0,false);
   check(c.memory.peek(c.memory.fail_token)==expected[k]&&c.cpu.reg(R::Esp).read()==c.S-4*k,"full failed DWORD retains suffix and exact precommit SP");
   check(c.cpu.reg(R::Ebp).read()==(k<3?c.B:c.S-12)&&c.memory.target_reads==(k==4?1u:0u),"prefix failure leaves reached BP and target acquisition order");
   check(c.cpu.reg(R::Eax).read()==(k<3?c.P:payload.result)&&flags_of(c.flags)==(k<3?FlagBits{}:FlagBits{All,0}),"prefix failure retains exact current EAX and flags");c.live(k>=2);
  }
  else if(id==23||id==24){c.reached(true,0x4202A1A1);c.source_writes(3);c.queries(0,false);
   check(c.cpu.reg(R::Ebp).read()==c.S-12&&c.cpu.reg(R::Esp).read()==c.S-12&&c.cpu.reg(R::Eax).read()==c.P&&c.memory.index_reads==1&&c.memory.target_reads==0,"current child index failure precedes result/argument/target");
   check((id==23?c.memory.absent(c.S-4):c.memory.peek(c.S-4)==4)&&flags_of(c.flags)==FlagBits{},"F23/F24 distinguish erased current bytes from short span with no IMUL flags");c.live(true);
  }
  else if(id==25){c.reached(true,0x4202A19E);c.source_writes(2);c.queries(0,false);check(mutated&&c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.reg(R::Eax).read()==c.P&&c.memory.target_reads==0&&c.memory.index_reads==0,"genuinely changed missing child saved BP follows two real parent writes");check(flags_of(c.flags)==FlagBits{},"F25 live unknown flags");c.live(true);}
  check(c.memory.peek(c.S)==CReturn,"every own rejection retains original incoming return");c.overlay();
 }
 constructed=false;
}
const std::set<U> parent_ids{0x4203E007,0x4203E00A,0x4203E00C,0x4203E011,0x4203E012};
const std::set<U> child_ids{0x4202A19C,0x4202A19E,0x4202A19F,0x4202A1A1,0x4202A1A5,0x4202A1AA,0x4202A1AB,0x4202A1B1,0x4202A1B2};
void export_rows(const char* name,const std::set<U>& rows){std::ofstream f(name);check(bool(f),"raw component export opens");for(U pc:rows)f<<std::hex<<pc<<'\n';f.flush();check(bool(f),"raw component export flushes");}
void coverage(){
 check(parent_positive==parent_ids&&child_positive==child_ids,"positive component sets exactly five parent and nine child rows");
 check(std::includes(parent_ids.begin(),parent_ids.end(),parent_constructed.begin(),parent_constructed.end())&&std::includes(child_ids.begin(),child_ids.end(),child_constructed.begin(),child_constructed.end()),"constructed sets are component subsets adding zero rows");
 auto both=parent_positive;both.insert(child_positive.begin(),child_positive.end());check(both.size()==14,"actual positive union disjoint14");
 check(ordinary_positive==17&&observer_positive==2&&ordinary_constructed==29&&observer_constructed==26,"exact approved finite positive/constructed invocations");
 export_rows("value-slot-parent-positive-coverage.txt",parent_positive);export_rows("value-slot-child-positive-coverage.txt",child_positive);export_rows("value-slot-parent-constructed-coverage.txt",parent_constructed);export_rows("value-slot-child-constructed-coverage.txt",child_constructed);
}
void observe(bool child,U pc,const CandidateNativeCallBoundary& entered){auto& rows=child?(constructed?child_constructed:child_positive):(constructed?parent_constructed:parent_positive);rows.insert(pc);if(active_trace)active_trace(child,pc,entered);}
} // namespace value_slot_test
int main(){using namespace value_slot_test;try{stage="finite positive source ownership";normal_cases();stage="five captured operand constructions";constructions();stage="twenty-five bounded rejection profiles";failures();stage="four component exports";coverage();std::cout<<"Value/slot source join: "<<checks<<" checks passed; ordinary anchors "<<ordinary_positive<<" / observer anchors "<<observer_positive<<"; constructed ordinary "<<ordinary_constructed<<" / observer "<<observer_constructed<<"; parent rows "<<parent_positive.size()<<" / child rows "<<child_positive.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Value/slot "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}

namespace value_slot_test {
void trace(bool child,std::uint32_t pc,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,const fc::CandidateNativeCallBoundary& actual){
 auto& rows=child?(constructed?child_constructed:child_positive):(constructed?parent_constructed:parent_positive);
 rows.insert(pc);if(active_trace)active_trace(child,pc,actual);
}
}
