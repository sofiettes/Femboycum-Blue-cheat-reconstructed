#include "runtime_math_record_value_observer.hpp"
#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// Literal physical packets and independently derived ordered overlays only.
// No lower algorithm, source-as-oracle, host target pointer or native kernel.
namespace value_test {
using namespace fc;
using U=std::uint32_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;
using Bytes=std::vector<std::uint8_t>;using Context=CandidateNativeMathReporterContext;
using Evidence=RuntimeMathRecordValueNativeEvidenceCallee;
constexpr U CallerBP=0x00110080u,Pointee=0x00200040u,Payload=0xDEADC0DEu;
constexpr U Incoming=0x4203DFF5u,ChildReturn=0x4203E011u,PopWord=0xC01DF00Du;
constexpr U All=0x8D5u,KnownFlags=0x845u;
constexpr K cw{F::X87ControlWord,0};
std::size_t checks{};U ordinary_anchors{},observer_anchors{},constructed_cases{};
bool constructed{};const char* stage="unrun";
std::set<U> positive_rows,constructed_rows;std::function<void(U)> active_trace;
struct AssertionFailure:std::runtime_error{using std::runtime_error::runtime_error;};
struct LowerFailure{};struct Stop{};
void check(bool value,const char* why){++checks;if(!value)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct Flags{U known{},value{};bool operator==(const Flags&)const=default;};
Flags flags_of(CandidateNativeConditionState& flags){(void)flags.read(0);Flags out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=flags.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes bytes(U v){return {std::uint8_t(v),std::uint8_t(v>>8),std::uint8_t(v>>16),std::uint8_t(v>>24)};}
U decode(std::span<const std::uint8_t> data){check(data.size()==4,"fixture decodes an exact physical DWORD");U v=0;for(U n=0;n<4;++n)v|=U(data[n])<<(8*n);return v;}
enum class Kind{Source,Inspection,Import,Lower,Callback,Driver};
struct Event{Kind kind;bool write;U site,at;Bytes data;std::size_t completed;};
struct ExpectedWrite{Kind kind;U at,value;std::size_t complete=4;};
struct Memory final:CandidateStorageEffects{
 std::map<U,std::uint8_t> cells,initial;Bytes buffer;std::vector<Event> events;
 Kind kind=Kind::Source;U site{};std::optional<U> short_token;
 std::optional<std::pair<U,Bytes>> pending_import;
 std::optional<U> fail_token;U fail_site{};std::size_t prefix=2;
 std::function<void(U)> after_read,after_write;
 void put(U at,U value){const auto data=bytes(value);for(U n=0;n<4;++n)cells[at+n]=data[n];}
 void erase(U at){for(U n=0;n<4;++n)cells.erase(at+n);}
 bool absent(U at)const{for(U n=0;n<4;++n)if(cells.contains(at+n))return false;return true;}
 U peek(U at)const{U v=0;for(U n=0;n<4;++n)v|=U(cells.at(at+n))<<(8*n);return v;}
 void callback_word(U at,U value){const auto data=bytes(value);events.push_back({Kind::Callback,true,site,at,data,4});put(at,value);}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional checked storage required");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  buffer.clear();for(U n=0;n<count;++n){const auto it=cells.find(at+n);if(it==cells.end())throw UnsupportedCandidateNativeAbiPath("genuinely missing backing byte");buffer.push_back(it->second);}
  if(kind==Kind::Source&&short_token&&at==*short_token)buffer.pop_back();
  events.push_back({kind,false,site,at,buffer,buffer.size()});
  if(kind==Kind::Source&&after_read)after_read(at);return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> value)override{
  const Bytes capture(value.begin(),value.end());Kind actual=kind;
  if(pending_import){check(pending_import->first==at&&pending_import->second==capture,"core imports exactly the captured actual returned span");actual=Kind::Import;pending_import.reset();}
  events.push_back({actual,true,site,at,capture,0});const auto index=events.size()-1;
  for(std::size_t n=0;n<capture.size();++n){if(actual==Kind::Source&&fail_token&&at==*fail_token&&(!fail_site||site==fail_site)&&n==prefix)throw UnsupportedCandidateNativeAbiPath("exact source write prefix failure");cells[at+U(n)]=capture[n];++events[index].completed;}
  if(actual==Kind::Source&&after_write)after_write(at);
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy helper");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal helper");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal helper");}
};
struct KindScope{Memory& mem;Kind old;KindScope(Memory& m,Kind k):mem(m),old(m.kind){mem.kind=k;}~KindScope(){mem.kind=old;}};
struct GPQuery{CandidateNativeCallPhase phase;R reg;};
struct StackQuery{CandidateNativeCallPhase phase;U at,count;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs{
 Memory& mem;std::optional<CandidateNativeCallPhase> phase;std::map<R,U> gp;std::map<U,Bytes> spans;
 std::vector<GPQuery> gp_queries;std::vector<StackQuery> stack_queries;
 U entry_fp{},phase_fp{},entry_fs{},phase_fs{};
 explicit Inputs(Memory& m):mem(m){}
 U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p,r});if(!phase||p!=*phase||!gp.contains(r))throw UnsupportedCandidateNativeAbiPath("genuinely absent returned register");return gp.at(r);}
 std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
  stack_queries.push_back({p,at,count});if(!phase||p!=*phase||!spans.contains(at))throw UnsupportedCandidateNativeAbiPath("genuinely absent returned span");
  const auto& data=spans.at(at);if(data.size()==count){check(!mem.pending_import,"one actual pending import only");mem.pending_import=std::pair{at,data};}return data;
 }
 U exception_chain_head_at_entry()override{++entry_fs;throw UnsupportedCandidateNativeAbiPath("entry FS0 unavailable");}
 U exception_chain_head_after_call(CandidateNativeCallPhase)override{++phase_fs;throw UnsupportedCandidateNativeAbiPath("returned FS0 unavailable");}
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("all entry FP fields unavailable");}
 std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{++phase_fp;throw UnsupportedCandidateNativeAbiPath("all returned FP fields unavailable");}
};
U checked_word(CandidateStorageEffects& storage,U at){return decode(storage.read_bytes(at,4));}

struct Case final:RuntimeMathRecordValueNativeUnresolvedCallBindings{
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;
 U S,B=CallerBP,P=Pointee,T,popped,expected_push,expected_eax=Pointee,expected_bp=CallerBP;
 bool known{};U calls{},last_pc{};CandidateNativeCallBoundary entered{},child{};
 std::function<void(U)> on_row;std::function<void(const Context&)> on_lower;
 explicit Case(U s=0x100000u,bool redirected=false,bool with_bp=true)
  :inputs(memory),cpu(memory,{0xE0000,0x140000,"explicit sparse caller/return fixture stack"},inputs,9477),fp(inputs,9477),flags(9477),
   S(s),T(redirected?0x1200A0u:s-4),popped(redirected?0xA1B2C3D4u:PopWord),expected_push(s-4){
  cpu.define_register(R::Esp,S+4);if(with_bp)cpu.define_register(R::Ebp,B);
  memory.put(B+0x10,P);memory.put(P,Payload);
 }
 void seed_known(){known=true;flags.apply({All,KnownFlags,0});}
 Flags entry_flags()const{return known?Flags{All,KnownFlags}:Flags{};}
 void enter(){KindScope driver(memory,Kind::Driver);entered=cpu.begin_call(0x4203DFF0,5);check(entered.entry_esp==S&&entered.return_eip==Incoming&&memory.peek(S)==Incoming,"driver issues actual enclosing CALL5 and physical incoming return");memory.events.clear();memory.initial=memory.cells;}
 void unresolved_direct_call(Evidence evidence,const Context& context)override{
  ++calls;check(calls==1,"exactly one lower evidence callback");child=context.native.call;const auto& call=child;
  {KindScope inspection(memory,Kind::Inspection);
   check(evidence==Evidence::Direct4202a19c&&U(evidence)==0x4202A19Cu,"actual direct evidence target is separate from lower algorithm");
   check(call.instruction==0x4203E00C&&call.return_eip==ChildReturn&&call.pre_call_esp==expected_push&&call.entry_esp==expected_push-4,"real CALL5 physical return and captured pre/entry stack geometry");
   check(call.phase.invocation==entered.phase.invocation&&call.phase.ordinal==entered.phase.ordinal+1,"child phase is actual next issued identity relative to actual enclosing call");
   check(checked_word(context.native.storage,call.entry_esp)==ChildReturn&&checked_word(context.native.storage,call.entry_esp+4)==Payload,"genuine current child return and one adjacent pushed argument");
   check(context.entry_gp.read_register(R::Eax)==expected_eax&&context.entry_gp.read_register(R::Ebp)==expected_bp&&context.entry_gp.read_register(R::Esp)==call.entry_esp,"callback acquires only source-known actual entry GP packet");
   check(flags_of(flags)==entry_flags(),"own MOV/PUSH/CALL preserve exact initial knownness through lower callback");
  }
  inputs.phase=call.phase;inputs.gp={{R::Esp,T}};inputs.spans={{T,bytes(popped)},{T+4,bytes(Incoming)}};
  if(on_lower)on_lower(context);
 }
 void run(bool observed){active_trace=[&](U pc){last_pc=memory.site=pc;
   if(pc==0x4203E007||pc==0x4203E00A||pc==0x4203E00C)check(flags_of(flags)==entry_flags(),"observer source prefix preserves initial flags");
   else check(flags_of(flags)==Flags{},"observer post-normal source POP/RET preserves live unknown flags");
   if(pc==0x4203E012)check(cpu.reg(R::Ecx).read()==popped&&cpu.reg(R::Esp).read()==T+4,"pre-RET reads only already source-defined ECX and ESP");
   if(on_row)on_row(pc);
  };
  try{if(observed)fc::observed_record_value(entered,cpu,fp,flags,*this);else apply_runtime_math_record_value_4203e007_ordinary(entered,cpu,fp,flags,*this);}catch(...){active_trace={};throw;}active_trace={};
 }
 void no_unused_inputs(){check(inputs.entry_fp==0&&inputs.phase_fp==0&&inputs.entry_fs==0&&inputs.phase_fs==0,"entry/returned FP and FS fields genuinely stay unavailable and unqueried");}
 void live(){check(flags.read(0)==0,"live condition state has valid zero-mask read");auto view=fp.snapshot_view();check(bool(view),"FP snapshot proves liveness without a field input");no_unused_inputs();}
 void open(){check(cpu.primitive_context(entered).call.phase==entered.phase,"own rejection retains actual incoming call identity");live();}
 void queries(std::size_t gp_count,std::size_t spans){
  check(inputs.gp_queries.size()==gp_count&&inputs.stack_queries.size()==spans,"exact sparse source query counts");
  for(const auto& q:inputs.gp_queries)check(inputs.phase&&q.phase==*inputs.phase&&q.reg==R::Esp,"only actual captured returned ESP can be consumed");
  for(std::size_t n=0;n<inputs.stack_queries.size();++n){const auto& q=inputs.stack_queries[n];check(inputs.phase&&q.phase==*inputs.phase&&q.at==T+U(n)*4&&q.count==4,"returned spans are exactly current POP then current RET DWORDs");}
  no_unused_inputs();
 }
 void writes(std::initializer_list<ExpectedWrite> expected){
  std::vector<const Event*> actual;for(const auto& e:memory.events)if(e.write)actual.push_back(&e);
  check(actual.size()==expected.size(),"no invented source, callback, lower or input write");std::size_t at=0;auto snapshot=memory.initial;
  for(const auto& e:expected){const auto data=bytes(e.value);const auto& a=*actual.at(at++);check(a.kind==e.kind&&a.at==e.at&&a.data==data&&a.completed==e.complete,"full independent historical publication and exact committed prefix");
   for(std::size_t n=0;n<e.complete;++n)snapshot[e.at+U(n)]=data[n];
  }
  check(memory.cells==snapshot,"current backing follows independent source/callback/lower/import ordering and genuine old suffixes");
 }
 void normal_writes(){writes({{Kind::Source,expected_push,Payload},{Kind::Source,expected_push-4,ChildReturn},{Kind::Import,T,popped},{Kind::Import,T+4,Incoming}});}
 void final(){check(calls==1&&cpu.reg(R::Ecx).read()==popped&&cpu.reg(R::Esp).read()==T+8,"actual returned POP ECX and RET0 govern final registers without guessed frame cleanup");check(flags_of(flags)==Flags{},"actual normal opaque completion leaves all condition bits unknown");
  queries(1,2);normal_writes();check(memory.peek(T)==popped&&memory.peek(T+4)==Incoming,"normal current backing contains actual returned overlays");
  if(T==expected_push)check(memory.peek(expected_push)==PopWord&&memory.peek(expected_push)!=Payload,"legitimate imported POP differs from historical pushed argument");
  live();rejected([&]{(void)cpu.primitive_context(entered);},"actual RET0 closes the incoming call");
 }
};
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).insert(pc);if(active_trace)active_trace(pc);}
void normal_cases(){
 std::set<U> residues;for(U n=0;n<16;++n){Case c(0x100000u+n);c.enter();check(flags_of(c.flags)==Flags{},"ordinary initial flags are live unknown");check(c.memory.absent(c.B+8)&&c.memory.absent(c.B+0xC)&&c.memory.absent(c.S+4)&&c.memory.absent(c.S+8)&&c.memory.absent(c.S+0xC)&&c.memory.absent(c.S+0x10),"earlier and guessed entry-frame formals are genuinely absent");c.run(false);c.final();residues.insert(c.S&15);++ordinary_anchors;}
 check(residues==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"only baseline ordinary case spans all sixteen entry residues");
 {Case c(0x100000,true);c.enter();c.run(false);c.final();check(c.cpu.reg(R::Ecx).read()==0xA1B2C3D4&&c.cpu.reg(R::Esp).read()==0x1200A8,"redirected explicit current stack replaces entry-frame assumptions");++ordinary_anchors;}
 for(bool redirect:{false,true}){Case c(0x100000,redirect);c.seed_known();c.enter();c.run(true);c.final();++observer_anchors;}
}
void callbacks_and_alias(){constructed=true;
 {Case c(0x100000,true);c.seed_known();c.memory.put(0x110110,0x220040);c.memory.put(0x220040,0x11223344);bool hook=false;
  c.memory.after_read=[&](U at){if(at==c.B+0x10&&!hook){hook=true;c.cpu.define_register(R::Ebp,0x110100);c.cpu.define_register(R::Esp,0x130080);c.cpu.define_register(R::Eax,0xA0A0A0A0);}};
  c.expected_push=0x13007C;c.expected_bp=0x110100;c.enter();c.run(true);c.final();check(hook&&c.memory.absent(c.S-4)&&c.memory.absent(c.S-8),"frame read preserves captured original value, then next PUSH samples genuinely new current SP");++constructed_cases;
 }
 {Case c;c.seed_known();c.memory.put(0x220040,0x11223344);bool hook=false;
  c.memory.after_read=[&](U at){if(at==c.P&&!hook){hook=true;c.cpu.define_register(R::Esp,0x130080);c.cpu.define_register(R::Eax,0x220040);c.cpu.define_register(R::Ebp,0x110100);c.memory.callback_word(c.P,0xBADC0FFE);}};
  c.on_row=[](U pc){if(pc==0x4203E00C)throw Stop{};};c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}
  c.writes({{Kind::Callback,c.P,0xBADC0FFE},{Kind::Source,c.S-4,Payload}});check(hook&&stopped&&c.calls==0&&c.last_pc==0x4203E00C,"captured pointee test stops before a child is issued");
  check(c.cpu.reg(R::Esp).read()==c.S-4&&c.cpu.reg(R::Eax).read()==0x220040&&c.cpu.reg(R::Ebp).read()==0x110100&&c.memory.absent(0x13007C),"captured PUSH uses old SP/value while independent GP callback markers survive");check(flags_of(c.flags)==Flags{All,KnownFlags},"captured PUSH retains known flags");c.queries(0,0);c.open();++constructed_cases;
 }
 {Case c;c.seed_known();bool hook=false;c.expected_eax=0x220040;c.expected_bp=0x110100;
  c.memory.after_write=[&](U at){if(at==c.S-8&&!hook){hook=true;c.cpu.define_register(R::Esp,0x130080);c.cpu.define_register(R::Eax,0x220040);c.cpu.define_register(R::Ebp,0x110100);}};
  c.enter();c.run(false);c.final();check(hook&&c.last_pc==0&&c.child.entry_esp==c.S-8&&c.memory.absent(0x13007C),"ordinary CALL commits captured original SP after backing callback without a fake trace or child");++constructed_cases;
 }
 {Case c;c.seed_known();c.memory.erase(c.P);c.P=c.S-8;c.expected_eax=c.P;c.memory.put(c.B+0x10,c.P);c.memory.put(c.P,Payload);c.enter();c.run(false);c.final();
  U acquisition=0,inspection=0;for(const auto& e:c.memory.events)if(!e.write&&e.at==c.P){if(e.kind==Kind::Source){++acquisition;check(e.data==bytes(Payload),"source alias acquisition sees old true pointee bytes");}if(e.kind==Kind::Inspection){++inspection;check(e.data==bytes(ChildReturn),"packet inspection sees actual overwritten CALL return rather than a stale source buffer");}}
  check(acquisition==1&&inspection==1&&c.memory.peek(c.P)==ChildReturn,"real pointee/return-slot alias preserves captured argument and publishes actual return");++constructed_cases;
 }
 constructed=false;
}

void input_and_return_failures(){constructed=true;
 {Case c(0x100000,false,false);c.seed_known();c.enter();rejected([&]{c.run(true);},"MOV requires genuine current caller EBP");c.writes({});check(c.last_pc==0x4203E007&&c.calls==0&&c.cpu.reg(R::Esp).read()==c.S&&flags_of(c.flags)==Flags{All,KnownFlags},"missing BP fails before source reads/writes/child with known flags intact");c.queries(0,0);c.open();++constructed_cases;}
 for(bool short_span:{false,true}){Case c;c.seed_known();if(short_span)c.memory.short_token=c.B+0x10;else c.memory.erase(c.B+0x10);c.enter();rejected([&]{c.run(true);},"third formal needs its genuine exact current-frame DWORD");c.writes({});check(c.last_pc==0x4203E007&&c.calls==0&&c.cpu.reg(R::Esp).read()==c.S&&flags_of(c.flags)==Flags{All,KnownFlags},"bad formal has no earlier/entry-frame fallback or EAX/PUSH publication");c.queries(0,0);c.open();++constructed_cases;}
 for(bool short_span:{false,true}){Case c;c.seed_known();if(short_span)c.memory.short_token=c.P;else c.memory.erase(c.P);c.enter();rejected([&]{c.run(true);},"PUSH requires the genuine exact pointee DWORD");c.writes({});check(c.last_pc==0x4203E00A&&c.calls==0&&c.cpu.reg(R::Eax).read()==c.P&&c.cpu.reg(R::Esp).read()==c.S&&flags_of(c.flags)==Flags{All,KnownFlags},"bad pointee retains completed MOV and performs no stack write or child call");c.queries(0,0);c.open();++constructed_cases;}
 {Case c;c.seed_known();c.on_lower=[&](const Context&){c.inputs.gp.clear();};c.enter();rejected([&]{c.run(true);},"post-normal POP requires captured actual returned ESP");
  c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn}});check(c.last_pc==0x4203E011&&c.calls==1&&flags_of(c.flags)==Flags{},"missing returned SP performs no import/POP and preserves live unknown flags");c.queries(1,0);c.open();++constructed_cases;}
 {Case c;c.seed_known();c.on_lower=[&](const Context&){c.inputs.spans[c.T]={0x0D,0xF0,0x1D};};c.enter();rejected([&]{c.run(true);},"short returned POP span cannot use old pushed backing");
  c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn}});check(c.last_pc==0x4203E011&&c.cpu.reg(R::Esp).read()==c.T&&c.memory.peek(c.T)==Payload&&flags_of(c.flags)==Flags{},"short POP imports nothing and applies no SP increment or ECX definition");c.queries(1,1);c.open();++constructed_cases;}
 {Case c;c.seed_known();c.on_lower=[&](const Context&){c.inputs.spans.erase(c.T+4);};c.enter();rejected([&]{c.run(true);},"missing current returned RET span cannot use old incoming return backing");
  c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn},{Kind::Import,c.T,PopWord}});check(c.last_pc==0x4203E012&&c.cpu.reg(R::Ecx).read()==PopWord&&c.cpu.reg(R::Esp).read()==c.T+4&&c.memory.peek(c.S)==Incoming&&c.memory.peek(c.S-4)==PopWord,"missing RET preserves imported POP and refuses genuine stale incoming bytes without increment/closure");check(flags_of(c.flags)==Flags{},"missing current RET retains live unknown conditions");c.queries(1,2);c.open();++constructed_cases;}
 {Case c(0x100000,true);c.seed_known();c.on_lower=[&](const Context&){c.inputs.spans[c.T+4]=bytes(0xBAD0BAD0);};c.enter();rejected([&]{c.run(true);},"RET0 rejects actual wrong redirected return word");
  c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn},{Kind::Import,c.T,0xA1B2C3D4},{Kind::Import,c.T+4,0xBAD0BAD0}});check(c.last_pc==0x4203E012&&c.cpu.reg(R::Ecx).read()==0xA1B2C3D4&&c.cpu.reg(R::Esp).read()==0x1200A4&&flags_of(c.flags)==Flags{},"bad RET retains actual redirected POP and no increment/unwind/cleanup");c.queries(1,2);c.open();++constructed_cases;}
 constructed=false;
}
void prefix_failures(){constructed=true;
 {Case c;c.seed_known();c.memory.put(c.S-4,0xAABBCCDD);c.enter();c.memory.fail_token=c.S-4;rejected([&]{c.run(false);},"ordinary PUSH can retain an exact two-byte checked prefix");
  c.writes({{Kind::Source,c.S-4,Payload,2}});check(c.memory.peek(c.S-4)==0xAABBC0DE&&c.memory.peek(c.S)==Incoming&&c.memory.peek(c.B+0x10)==c.P&&c.memory.peek(c.P)==Payload,"ordinary PUSH prefix preserves the genuine full old suffix and all caller/frame/pointee bytes");
  check(c.calls==0&&c.last_pc==0&&c.cpu.reg(R::Esp).read()==c.S&&c.cpu.reg(R::Eax).read()==c.P&&c.cpu.reg(R::Ebp).read()==c.B&&flags_of(c.flags)==Flags{All,KnownFlags},"ordinary failed PUSH advances no SP/call and makes no fabricated trace-PC claim");c.queries(0,0);c.open();++constructed_cases;}
 {Case c;c.seed_known();c.memory.put(c.S-8,0xAABBCCDD);c.enter();c.memory.fail_token=c.S-8;c.memory.fail_site=0x4203E00C;rejected([&]{c.run(true);},"actual CALL return publication can retain prefix2");
  c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn,2}});check(c.memory.peek(c.S-8)==0xAABBE011&&c.memory.peek(c.S-4)==Payload&&c.memory.peek(c.S)==Incoming,"CALL prefix retains its full genuine old suffix and complete earlier source word");
  check(c.last_pc==0x4203E00C&&c.calls==0&&c.cpu.reg(R::Esp).read()==c.S-4&&c.cpu.reg(R::Eax).read()==c.P&&c.cpu.reg(R::Ebp).read()==c.B&&flags_of(c.flags)==Flags{All,KnownFlags},"failed CALL registers no child/joint and invents no epilogue or opaque poison");c.queries(0,0);c.open();++constructed_cases;}
 constructed=false;
}
void lower_throw(){constructed=true;Case c;c.seed_known();c.on_lower=[&](const Context& context){KindScope lower(c.memory,Kind::Lower);const auto marker=bytes(0xBADC0FFE);context.native.storage.write_bytes(0x30000040,marker);throw LowerFailure{};};
 c.enter();bool hit=false;try{c.run(true);}catch(const LowerFailure&){hit=true;}check(hit&&c.calls==1&&c.last_pc==0x4203E00C,"dedicated actual lower failure propagates without swallowing assertions or inventing source cleanup");
 c.writes({{Kind::Source,c.S-4,Payload},{Kind::Source,c.S-8,ChildReturn},{Kind::Lower,0x30000040,0xBADC0FFE}});check(c.memory.peek(c.S)==Incoming&&c.memory.peek(c.S-4)==Payload&&c.memory.peek(c.S-8)==ChildReturn&&c.memory.peek(0x30000040)==0xBADC0FFE,"lower throw preserves complete source and guest backing effects");
 const auto gp_before=c.inputs.gp_queries.size();rejected([&]{(void)c.cpu.reg(R::Esp).read();},"actual lower throw poisons CPU");check(c.inputs.gp_queries.size()==gp_before,"CPU poison rejects before any deferred register input");
 const U entry_before=c.inputs.entry_fp,phase_before=c.inputs.phase_fp;rejected([&]{(void)c.fp.read_field(cw,0,2);},"actual lower throw poisons FP");check(c.inputs.entry_fp==entry_before&&c.inputs.phase_fp==phase_before,"FP poison rejects before valid unavailable control-word provider acquisition");
 rejected([&]{(void)c.flags.read(0);},"actual lower throw poisons zero-mask condition access itself");c.queries(0,0);++constructed_cases;constructed=false;
}
void coverage(){const std::set<U> expected{0x4203E007,0x4203E00A,0x4203E00C,0x4203E011,0x4203E012};
 check(ordinary_anchors==17&&observer_anchors==2&&constructed_cases==16,"finite approved normal/observer/constructed counts only");check(positive_rows==expected,"positive observer reaches exactly five selected own instructions");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed prefixes and aliases add no row or lower algorithm selections");
 std::ofstream positive("record-value-positive-coverage.txt"),other("record-value-constructed-coverage.txt");check(bool(positive)&&bool(other),"both independent raw row streams open");for(U pc:positive_rows)positive<<std::hex<<pc<<'\n';for(U pc:constructed_rows)other<<std::hex<<pc<<'\n';positive.flush();other.flush();check(bool(positive)&&bool(other),"both unique selected-row streams flush");
}
} // namespace value_test
int main(){using namespace value_test;try{stage="literal caller-frame packets";normal_cases();stage="captured operands and return-slot alias";callbacks_and_alias();stage="genuine missing and returned inputs";input_and_return_failures();stage="whole retained write prefixes";prefix_failures();stage="actual lower throw";lower_throw();stage="coverage exports";coverage();std::cout<<"Record value: "<<checks<<" checks passed; ordinary anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; positive rows "<<positive_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Value "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
