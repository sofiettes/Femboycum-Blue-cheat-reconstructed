#include "runtime_math_record_frame_adoption_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

// Literal original-row oracles. Lower returns are sparse authored evidence;
// the first real frame child has no callback or post-return packet.
namespace frame_join_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;using Bytes=std::vector<std::uint8_t>;
using Boundary=CandidateNativeCallBoundary;using PhaseId=CandidateNativeCallPhase;
using Context=CandidateNativeMathReporterContext;using Direct=RuntimeMathContextRecordNativeEvidenceCallee;
constexpr U Cookie=0xA5A55A5Au,Scope=0x422381E0u,OldFS=0x1234ABCDu,DriverReturn=0x69000A05u;
constexpr U SavedBP=0x11223344u,BX=0x55667788u,SI=0x99AABBCCu,DI=0xDDEEFF00u,Q=0x200100u;
constexpr U All=0x8D5u,Logical=0x8C5u;constexpr K cw{F::X87ControlWord,0};
std::size_t checks{};U ordinary_anchors{},observer_anchors{};bool constructed{};const char* stage="unrun";
std::set<U> parent_positive,child_positive,parent_constructed,child_constructed;
std::function<void(bool,U,const Boundary&)> active_trace;
struct AssertionFailure:std::runtime_error {using std::runtime_error::runtime_error;};
struct LowerFailure:std::runtime_error {using std::runtime_error::runtime_error;};struct Stop{};
void check(bool ok,const char* why){++checks;if(!ok)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
struct Flags{U known{},value{};bool operator==(const Flags&)const=default;};
Flags flags_of(CandidateNativeConditionState& state){(void)state.read(0);Flags out;for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=state.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Flags logical(U value){U ones=0;for(U n=0;n<8;++n)ones+=(value>>n)&1;return {Logical,(ones%2==0?4u:0u)|(value==0?0x40u:0u)|(value>=0x80000000u?0x80u:0u)};}
Bytes bytes(U value){Bytes out;for(U n=0;n<4;++n)out.push_back(std::uint8_t(value>>(8*n)));return out;}
U decode(std::span<const std::uint8_t> b){check(b.size()==4,"checked packet DWORD has exact extent");U out=0;for(U n=0;n<4;++n)out|=U(b[n])<<(8*n);return out;}
enum class Kind {Source,Import,Lower,Erase};
struct Event{Kind kind;U at;Bytes data;U completed;};
struct Expected{Kind kind;U at,value;};
struct Memory final:CandidateStorageEffects {
 std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;
 std::vector<std::tuple<U,U,U>> reads;std::vector<std::pair<U,Bytes>> imports;
 U site{},source_attempts{},fail_index=0xFFFFFFFFu,fail_pc{},prefix{};bool armed{},inspection{},lower{};
 std::function<void(U)> before_read;
 void put(U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[at+n]=b[n];}
 void erase(U at){for(U n=0;n<4;++n)cells.erase(at+n);events.push_back({Kind::Erase,at,{},4});}
 bool absent(U at)const{for(U n=0;n<4;++n)if(cells.contains(at+n))return false;return true;}
 U peek(U at)const{U value=0;for(U n=0;n<4;++n)value|=U(cells.at(at+n))<<(8*n);return value;}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("directional storage only");}
 std::span<const std::uint8_t> read_bytes(U at,U count)override{
  if(before_read)before_read(at);buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("genuinely missing backing byte");buffer.push_back(cells.at(at+n));}
  if(!inspection)reads.push_back({site,at,count});return buffer;
 }
 void write_bytes(U at,std::span<const std::uint8_t> value)override{
  const Bytes captured(value.begin(),value.end());Kind kind=lower?Kind::Lower:Kind::Source;
  if(!imports.empty()){check(imports.front().first==at&&imports.front().second==captured,"actual phase import publishes its captured exact bytes");kind=Kind::Import;imports.erase(imports.begin());}
  const U attempt=source_attempts;if(kind==Kind::Source)++source_attempts;
  events.push_back({kind,at,captured,0});const auto index=events.size()-1;
  for(U n=0;n<captured.size();++n){if(kind==Kind::Source&&armed&&(attempt==fail_index||(fail_pc&&site==fail_pc))&&n==prefix)throw UnsupportedCandidateNativeAbiPath("bounded exact source write prefix");cells[at+n]=captured[n];++events[index].completed;}
 }
 U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator");}
 void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy");}
 void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
 void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Packet{PhaseId identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;};
void word(Packet& p,U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)p.cells[at+n]=b[n];}
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
 Memory& memory;explicit Inputs(Memory& m):memory(m){};std::map<W,Packet> packets;
 std::vector<std::pair<W,R>> gp_queries;std::vector<std::array<W,3>> stack_queries;U entry_fp{},post_fp{},entry_fs{},post_fs{};Bytes buffer;
 std::function<U()> old_fs;
 Packet& packet(PhaseId p){if(!packets.contains(p.ordinal)||packets.at(p.ordinal).identity!=p)throw UnsupportedCandidateNativeAbiPath("no exact captured post-call packet");return packets.at(p.ordinal);}
 U register_after_call(PhaseId p,R r)override{gp_queries.push_back({p.ordinal,r});const auto& gp=packet(p).gp;if(!gp.contains(r))throw UnsupportedCandidateNativeAbiPath("genuinely missing returned GP");return gp.at(r);}
 std::span<const std::uint8_t> stack_bytes_after_call(PhaseId p,U at,U count)override{
  stack_queries.push_back({p.ordinal,at,count});const auto& cells=packet(p).cells;buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("genuinely missing returned stack byte");buffer.push_back(cells.at(at+n));}
  memory.imports.push_back({at,buffer});return buffer;
 }
 U exception_chain_head_at_entry()override{++entry_fs;if(old_fs)return old_fs();return OldFS;}
 U exception_chain_head_after_call(PhaseId)override{++post_fs;throw UnsupportedCandidateNativeAbiPath("no returned FS input");}
 std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("no entry FP input");}
 std::span<const std::uint8_t> bytes_after_call(PhaseId,K,U,U)override{++post_fp;throw UnsupportedCandidateNativeAbiPath("no returned FP input");}
};
struct Case;
struct Lower final:RuntimeMathContextRecordNativeUnresolvedCallBindings{Case& c;explicit Lower(Case& v):c(v){};void unresolved_direct_call(Direct,const Context&)override;};
struct Case {
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 U S;std::array<U,3>B,T;bool redirected{},sentinel{},child_seen{};U next{},last_pc{},copied_return=0x4203DFC5u;bool last_child{};
 Boundary entered{},captured_child{};std::array<PhaseId,3> phases{};std::map<U,std::uint8_t> seed;
 std::function<void(bool,U)> on_row;std::function<void(U,const Context&,Packet&)> on_lower;
 Case(U residue=0,bool moved=false):inputs(memory),cpu(memory,{0xF0000,0x130000,"explicit shared parent/frame stack and returned frames"},inputs,9831),fp(inputs,9831),flags(9831),lower(*this),S(0x100000u+residue),
 B(moved?std::array<U,3>{0x110080,0x1101C0,0x110300}:std::array<U,3>{S-4,S-4,S-4}),
 T(moved?std::array<U,3>{0x112020,0x112100,0x112280}:std::array<U,3>{S-0x30,S-0x34,S-0x2C}),redirected(moved){
  cpu.define_register(R::Esp,S+4);cpu.define_register(R::Ebp,SavedBP);cpu.define_register(R::Ebx,BX);cpu.define_register(R::Esi,SI);cpu.define_register(R::Edi,DI);
  memory.put(S+4,0x200000);memory.put(S+8,Q);memory.put(0x42262700,Cookie);
  memory.put(0x200000,4);memory.put(Q+4,0x200200);memory.put(0x200200,0x200300);memory.put(0x200300,0x30405060);memory.put(Q,0x200400);memory.put(0x200400,0x708090A0);
 }
 void enter(){entered=cpu.begin_call(0x69000A00,5);check(entered.entry_esp==S&&entered.return_eip==DriverReturn&&memory.peek(S)==DriverReturn,"actual driver CALL5 establishes parent entry and return");memory.events.clear();memory.reads.clear();memory.source_attempts=0;memory.armed=true;seed=memory.cells;}
 U frame_B()const{return S-4;}U frame_SP()const{return S-0x2C;}
 std::vector<Expected> first_prefix(U copied=0x4203DFC5)const{
  const U H=S-0xC,N=8,b=H+8;return {{Kind::Source,S-4,8},{Kind::Source,S-8,Scope},{Kind::Source,H,0x4203DFC5},
   {Kind::Source,H-4,0x4200B030},{Kind::Source,H-8,OldFS},{Kind::Source,H+8,SavedBP},
   {Kind::Source,H-0xC-N,BX},{Kind::Source,H-0x10-N,SI},{Kind::Source,H-0x14-N,DI},{Kind::Source,b-4,Scope^Cookie},
   {Kind::Source,H-0x18-N,Cookie^b},{Kind::Source,b-0x18,H-0x18-N},{Kind::Source,H-0x1C-N,copied},
   {Kind::Source,b-4,0xFFFFFFFE},{Kind::Source,b-8,Scope^Cookie},{Kind::Source,S-0x30,4},{Kind::Source,S-0x34,0x4203DFCF}};
 }
 void prefix(U complete,bool failed=false,U copied=0x4203DFC5,bool backing=true){const auto expected=first_prefix(copied);std::vector<const Event*> source;
  for(const auto& e:memory.events)if(e.kind==Kind::Source)source.push_back(&e);
  check(source.size()==complete+(failed?1u:0u),"exact source prefix contains no invented later write");
  std::map<U,std::uint8_t> changed;
  for(U i=0;i<complete+(failed?1u:0u);++i){const auto& e=*source.at(i);const auto b=bytes(expected.at(i).value);const U done=i<complete?4u:2u;
   check(e.at==expected[i].at&&e.data==b&&e.completed==done,"each preceding or failed source publication has exact bytes and completed extent");for(U n=0;n<done;++n)changed[e.at+n]=b[n];}
  if(backing)for(const auto& [at,value]:changed)check(memory.cells.contains(at)&&memory.cells.at(at)==value,"ordered alias overlay retains every current committed source byte");
 }
 void live(const Boundary& actual){check(cpu.primitive_context(actual).call.phase==actual.phase,"own source failure retains its actual issued current call");check(flags.read(0)==0,"own source failure conditions remain live");auto view=fp.snapshot_view();check(bool(view),"own source failure FP stays live without field acquisition");check(inputs.entry_fp==0&&inputs.post_fp==0&&inputs.post_fs==0,"own prefix acquires no unavailable FP or returned FS fields");}
 void run(bool observed);
 std::vector<Expected> traffic()const;
 void final();
};

struct Inspection {Memory& m;explicit Inspection(Memory& v):m(v){m.inspection=true;}~Inspection(){m.inspection=false;}};
U packet_word(Case& c,const Context& context,U at){Inspection inspection(c.memory);return decode(context.native.storage.read_bytes(at,4));}
void Lower::unresolved_direct_call(Direct id,const Context& context){
 const U i=c.next++;check(i<3,"only three remaining opaque callbacks; frame child is source-owned");const auto& actual=context.native.call;
 const std::array<U,3> sites{0x4203DFCA,0x4203DFE2,0x4203DFF0},targets{0x4202A185,0x4203DDB6,0x4203E007};
 const std::array<U,3> pre{c.S-0x30,c.T[0]-4,c.T[1]+8};
 check(U(id)==targets[i]&&actual.instruction==sites[i]&&actual.return_eip==sites[i]+5,"remaining evidence target, real CALL5 site and physical return are independent");
 check(actual.pre_call_esp==pre[i]&&actual.entry_esp==pre[i]-4&&packet_word(c,context,actual.entry_esp)==actual.return_eip,"remaining callback sees actual source-written return and current ESP geometry");
 check(actual.phase.invocation==c.entered.phase.invocation&&actual.phase.ordinal==c.entered.phase.ordinal+i+2,"remaining identities derive from actual entered ordinal including real first child");
 check(!c.inputs.packets.contains(c.entered.phase.ordinal+1)&&c.inputs.packets.size()==i,"first source child has no returned packet or opaque fallback");
 c.phases[i]=actual.phase;
 if(i==0){
  c.prefix(17);check(packet_word(c,context,actual.entry_esp+4)==4,"parent pointee PUSH legitimately replaces consumed copied frame return");
  check(context.entry_gp.read_register(R::Ebp)==c.frame_B()&&context.entry_gp.read_register(R::Eax)==0x200000,"actual frame source supplies current EBP before parent first formal load");
  check(c.cpu.exception_chain_head()==c.S-0x14&&c.inputs.entry_fs==1&&c.inputs.post_fs==0,"real frame defines known virtual FS0 from actual frame");
  check(flags_of(c.flags)==logical(Cookie^c.frame_B()),"frame XOR flags survive into first remaining callback with independent residue oracle");
  check(c.inputs.gp_queries.empty()&&c.inputs.stack_queries.empty(),"no post-frame GP or stack return packet is acquired");
  if(c.sentinel){const auto value=context.entry_fp.read_field(cw,0,2);check(value.size==2&&value.bytes[0]==0x7F&&value.bytes[1]==3,"actual first callback retains known entry CW across call-free source child");}
 }else if(i==1){
  check(packet_word(c,context,actual.entry_esp+4)==0x708090A0&&packet_word(c,context,actual.entry_esp+8)==0x30405060,"second remaining packet retains independent left/right source order");
  check(context.entry_gp.read_register(R::Eax)==0x200400&&context.entry_gp.read_register(R::Ecx)==Q,"current object chain reaches both independently supplied pointees");
  check(flags_of(c.flags)==Flags{Logical,0x44},"completed AND defines logical zero flags before next opaque call");
 }else{
  check(context.entry_gp.read_register(R::Ecx)==0x30405060,"last remaining call follows both current returned-stack POPs without new argument PUSH");
  check(flags_of(c.flags)==Flags{},"MOV and POP after prior opaque return preserve live unknown flags");
 }
 Packet out{};out.identity=actual.phase;out.gp={{R::Esp,c.T[i]},{R::Ebp,c.B[i]}};
 if(i==0){word(out,c.T[0],4);word(out,c.B[0]-4,c.redirected?0xFEEDC0DEu:0xFFFFFFFEu);word(out,c.B[0]+0xC,Q);}
 if(i==1){word(out,c.T[1],0x708090A0);word(out,c.T[1]+4,0x30405060);c.memory.erase(c.B[1]-4);check(c.memory.absent(c.B[1]-4),"later FE destination genuinely lacks all old backing bytes and phase span");}
 if(i==2){const U savedfs=c.redirected?0x55667799u:OldFS;word(out,c.B[2]-0x10,savedfs);
  const std::array<U,4> pops=c.redirected?std::array<U,4>{0x11000011,0x22000022,0x33000033,0x44000044}:std::array<U,4>{Cookie^c.frame_B(),DI,SI,BX};
  for(U n=0;n<4;++n)word(out,c.T[2]+4*n,pops[n]);word(out,c.B[2],c.redirected?0x87654321u:SavedBP);word(out,c.B[2]+4,c.entered.return_eip);
 }
 if(c.on_lower)c.on_lower(i,context,out);
 check(c.inputs.packets.emplace(actual.phase.ordinal,std::move(out)).second,"one sparse return packet is registered for this actual captured callback only");
}
void Case::run(bool observed){
 active_trace=[&](bool child,U pc,const Boundary& actual){last_pc=memory.site=pc;last_child=child;
  if(child){captured_child=actual;child_seen=true;check(actual.phase.invocation==entered.phase.invocation&&actual.phase.ordinal==entered.phase.ordinal+1&&actual.instruction==0x4203DFC0&&actual.entry_esp==S-0xC,"frame observer copies actual lexical entered boundary without synthetic CALL");
   if(pc==0x41E02A54)check(memory.peek(S-0x30)==copied_return,"child RET sees its actual copied return word before legitimate parent reuse");
  }else check(actual.phase==entered.phase&&actual.instruction==entered.instruction,"parent observer carries its actual issued entered boundary");
  if(!child&&pc==0x4203DFD4)check(flags_of(flags)==Flags{Logical,0x44},"AND flags advance only after complete source write");
  if(!child&&(pc==0x4203DFE7||pc==0x4203DFF5))check(flags_of(flags)==Flags{},"actual remaining normal opaque return invalidates all six flags");
  if(!child&&pc==0x4203DFE9)check(memory.absent(B[1]-4),"write-only FE row has no old destination in actual backing");
  if(on_row)on_row(child,pc);
 };
 const RuntimeMathContextRecordFrameSourceNativeComponents components{lower};
 try{if(observed)fc::observed_record_frame_parent(entered,cpu,fp,flags,components);else apply_runtime_math_context_record_4203dfb9_ordinary(entered,cpu,fp,flags,components);}catch(...){active_trace={};throw;}active_trace={};
}
std::vector<Expected> Case::traffic()const{
 auto result=first_prefix();auto add=[&](Kind kind,U at,U value){result.push_back({kind,at,value});};
 add(Kind::Import,T[0],4);add(Kind::Import,B[0]-4,redirected?0xFEEDC0DEu:0xFFFFFFFEu);add(Kind::Source,B[0]-4,0);add(Kind::Import,B[0]+0xC,Q);
 add(Kind::Source,T[0],0x30405060);add(Kind::Source,T[0]-4,0x708090A0);add(Kind::Source,T[0]-8,0x4203DFE7);add(Kind::Erase,B[1]-4,0);
 add(Kind::Import,T[1],0x708090A0);add(Kind::Import,T[1]+4,0x30405060);add(Kind::Source,B[1]-4,0xFFFFFFFE);add(Kind::Source,T[1]+4,0x4203DFF5);
 add(Kind::Import,B[2]-0x10,redirected?0x55667799u:OldFS);
 const std::array<U,4> pops=redirected?std::array<U,4>{0x11000011,0x22000022,0x33000033,0x44000044}:std::array<U,4>{Cookie^frame_B(),DI,SI,BX};
 for(U n=0;n<4;++n)add(Kind::Import,T[2]+n*4,pops[n]);add(Kind::Import,B[2],redirected?0x87654321u:SavedBP);add(Kind::Import,B[2]+4,entered.return_eip);return result;
}
void Case::final(){
 check(next==3,"required route executes actual first frame source and precisely three opaque children");
 check(cpu.reg(R::Esp).read()==B[2]+0x14&&cpu.reg(R::Ebp).read()==(redirected?0x87654321u:SavedBP),"current LEAVE and RET12 consume actual last frame and return");
 const std::array<U,4> pops=redirected?std::array<U,4>{0x11000011,0x22000022,0x33000033,0x44000044}:std::array<U,4>{Cookie^frame_B(),DI,SI,BX};
 check(cpu.reg(R::Ecx).read()==pops[0]&&cpu.reg(R::Edi).read()==pops[1]&&cpu.reg(R::Esi).read()==pops[2]&&cpu.reg(R::Ebx).read()==pops[3],"four final POPs consume actual current last returned stack in order");
 check(cpu.exception_chain_head()==(redirected?0x55667799u:OldFS)&&inputs.entry_fs==1&&inputs.post_fs==0,"final known saved-FS restoration performs no old returned-FS query");
 check(flags_of(flags)==Flags{},"own epilogue keeps live unknown flags from actual last opaque completion");
 const std::vector<std::pair<W,R>> gp{{phases[0].ordinal,R::Esp},{phases[0].ordinal,R::Ebp},{phases[1].ordinal,R::Esp},{phases[1].ordinal,R::Ebp},{phases[2].ordinal,R::Ebp},{phases[2].ordinal,R::Esp}};
 check(inputs.gp_queries==gp,"source acquires exactly six reached GP values in actual issued phase/order, never final EAX");
 const std::vector<std::array<W,3>> stack{{phases[0].ordinal,T[0],4},{phases[0].ordinal,B[0]-4,4},{phases[0].ordinal,B[0]+0xC,4},
  {phases[1].ordinal,T[1],4},{phases[1].ordinal,T[1]+4,4},{phases[2].ordinal,B[2]-0x10,4},{phases[2].ordinal,T[2],4},{phases[2].ordinal,T[2]+4,4},{phases[2].ordinal,T[2]+8,4},{phases[2].ordinal,T[2]+0xC,4},{phases[2].ordinal,B[2],4},{phases[2].ordinal,B[2]+4,4}};
 check(inputs.stack_queries==stack,"three actual normal packets supply precisely3+2+7 independently derived DWORD requests");
 check(inputs.entry_fp==0&&inputs.post_fp==0&&inputs.packets.size()==3&&!inputs.packets.contains(entered.phase.ordinal+1),"no initial/final FP or fabricated first-child return data is queried");
 check(memory.absent(S+0xC)&&memory.imports.empty(),"RET12 skips genuinely absent third formal and every real import completed");
 const auto expected=traffic();check(memory.events.size()==expected.size(),"exact combined source/lower/import journal has no extra writes");auto overlay=seed;
 for(std::size_t i=0;i<expected.size();++i){const auto& x=expected[i];const auto& e=memory.events[i];check(e.kind==x.kind&&e.at==x.at&&e.completed==4,"ordered journal separates source publications, phase materialization and explicit lower erasure");
  if(x.kind==Kind::Erase){check(e.data.empty(),"explicit lower erasure has no fabricated word value");for(U n=0;n<4;++n)overlay.erase(x.at+n);}else{const auto b=bytes(x.value);check(e.data==b,"all four journal bytes match independent literal source or sparse-input oracle");for(U n=0;n<4;++n)overlay[x.at+n]=b[n];}}
 check(memory.cells==overlay,"final backing follows all ordered aliases and input overlays, not historical source words");
 rejected([&]{(void)cpu.primitive_context(entered);},"actual RET12 closes the actual parent call without a fabricated return");
}

void normal_cases(){
 for(U residue=0;residue<16;++residue){Case c(residue);c.enter();check(flags_of(c.flags)==Flags{},"ordinary initial conditions genuinely unknown");c.run(false);c.final();++ordinary_anchors;}
 for(bool observed:{false,true}){Case c(0,true);c.enter();c.run(observed);c.final();if(observed)++observer_anchors;else ++ordinary_anchors;}
 {Case c;c.enter();c.run(true);c.final();++observer_anchors;}
}
void known_FP_sentinel(){constructed=true;Case c;c.sentinel=true;const std::array<std::uint8_t,2> known{0x7F,3};c.fp.write_field(cw,0,known);c.enter();c.run(false);c.final();check(c.inputs.entry_fp==0&&c.inputs.post_fp==0,"entry-known FP sentinel proves source-child preservation without any unavailable phase input");constructed=false;}
void source_prefix_and_child_failures(){constructed=true;
 {Case c;c.memory.put(c.S-0xC,0xAABBCCDD);c.enter();c.memory.fail_index=2;c.memory.prefix=2;rejected([&]{c.run(false);},"first parent CALL can retain a real return-word prefix2 before child registration");c.prefix(2,true);
  check(c.memory.peek(c.S-0xC)==0xAABBDFC5&&c.cpu.reg(R::Esp).read()==c.S-8&&c.next==0&&c.inputs.entry_fs==0,"failed parent CALL retains genuine suffix, prior PUSHes and actual parent ESP");check(flags_of(c.flags)==Flags{},"failed first CALL leaves incoming flags unknown");c.live(c.entered);}
 {Case c;c.cpu.reg(R::Ebx)=c.cpu.reg(R::Ecx);c.enter();rejected([&]{c.run(true);},"real frame EBX PUSH requires genuine old EBX");c.prefix(6);
  check(c.child_seen&&c.last_child&&c.last_pc==0x41E02A2A&&c.cpu.reg(R::Esp).read()==c.S-0x1C&&c.cpu.reg(R::Ebp).read()==c.S-4&&c.cpu.reg(R::Eax).read()==8,"missing EBX retains actual established frame/SUB and no invented child return");check(flags_of(c.flags)==Flags{All,4},"residue-zero SUB has independently derived full arithmetic flags");check(c.next==0&&c.inputs.packets.empty(),"source child failure never enters a remaining callback or supplies a first-child phase");c.live(c.captured_child);}
 {Case c;c.inputs.old_fs=[]()->U{throw UnsupportedCandidateNativeAbiPath("genuinely unavailable old FS0");};c.enter();rejected([&]{c.run(true);},"frame old-FS provider throw retains live source prefix");c.prefix(4);
  check(c.child_seen&&c.last_child&&c.last_pc==0x41E02A15&&c.cpu.reg(R::Esp).read()==c.S-0x10&&c.cpu.reg(R::Ebp).read()==SavedBP&&c.inputs.entry_fs==1&&c.next==0,"old FS throw follows parent CALL plus child literal PUSH only");check(flags_of(c.flags)==Flags{},"old FS throw precedes any source arithmetic flags");c.live(c.captured_child);}
 {Case c;c.enter();c.memory.fail_pc=0x41E02A20;c.memory.prefix=2;rejected([&]{c.run(true);},"child saved-EBP write retains actual N-word suffix after prefix2");c.prefix(5,true);
  check(c.memory.peek(c.S-4)==0x3344&&c.cpu.reg(R::Esp).read()==c.S-0x14&&c.cpu.reg(R::Ebp).read()==SavedBP&&c.cpu.reg(R::Eax).read()==8,"failed child saved-EBP store advances neither frame LEA nor SP");check(c.child_seen&&c.last_pc==0x41E02A20&&flags_of(c.flags)==Flags{},"saved-EBP prefix retains live unknown flags and actual child identity");c.live(c.captured_child);}
 {Case c;c.copied_return=0xBAD0BAD0;c.on_row=[&](bool child,U pc){if(child&&pc==0x41E02A3B)c.memory.put(c.S-0xC,c.copied_return);};c.enter();rejected([&]{c.run(true);},"actual child RET rejects genuinely copied corrupt return");c.prefix(15,false,c.copied_return);
  check(c.child_seen&&c.last_child&&c.last_pc==0x41E02A54&&c.memory.peek(c.S-0x30)==c.copied_return&&c.memory.peek(c.S-0xC)==(Scope^Cookie),"real copied return remains corrupt while later payload store still completes");
  check(c.cpu.reg(R::Esp).read()==c.S-0x30&&c.cpu.reg(R::Ebp).read()==c.S-4&&c.cpu.reg(R::Eax).read()==c.S-0x14&&c.cpu.exception_chain_head()==c.S-0x14&&c.next==0,"rejected child RET applies no increment, parent restoration or remaining callback");check(flags_of(c.flags)==logical(Cookie^c.frame_B()),"bad child RET retains actual logical flags and reached state");c.live(c.captured_child);}
 {Case c;c.memory.cells.erase(c.S+4);c.memory.cells.erase(c.S+5);c.memory.cells.erase(c.S+6);c.memory.cells.erase(c.S+7);c.enter();rejected([&]{c.run(true);},"parent first formal genuinely absent after actual source child returns");c.prefix(15);
  check(c.child_seen&&!c.last_child&&c.last_pc==0x4203DFC5&&c.cpu.reg(R::Esp).read()==c.frame_SP()&&c.cpu.reg(R::Ebp).read()==c.frame_B()&&c.cpu.reg(R::Eax).read()==c.S-0x14&&c.cpu.exception_chain_head()==c.S-0x14,"missing formal observes real child result without a fabricated return packet");
  check(c.memory.peek(c.S-0x30)==0x4203DFC5&&c.next==0&&c.inputs.gp_queries.empty()&&c.inputs.stack_queries.empty(),"copied child RET precedes unavailable formal and its cell is not yet reused");c.live(c.entered);}
 constructed=false;
}
void all_source_writes(Case& c){const auto expected=c.traffic();std::vector<Expected> wanted;std::vector<const Event*> actual;for(const auto& e:expected)if(e.kind==Kind::Source)wanted.push_back(e);for(const auto& e:c.memory.events)if(e.kind==Kind::Source)actual.push_back(&e);
 check(actual.size()==wanted.size(),"all completed source writes are retained without invented later writes");for(std::size_t i=0;i<wanted.size();++i)check(actual[i]->at==wanted[i].at&&actual[i]->data==bytes(wanted[i].value)&&actual[i]->completed==4,"all source write-event DWORDs retain their literal values despite later backing overlays");}
void returned_input_failures(){constructed=true;
 {Case c;c.on_lower=[&](U i,const Context&,Packet& out){if(i==0){out.gp.erase(R::Ebp);out.cells.clear();word(out,c.T[0],4);}};c.enter();rejected([&]{c.run(true);},"first remaining returned EBP cannot fall back to source-first frame");c.prefix(17);
  check(!c.last_child&&c.last_pc==0x4203DFD0&&c.next==1&&c.cpu.reg(R::Ecx).read()==4&&c.cpu.reg(R::Esp).read()==c.T[0]+4,"actual normal return POP commits before missing current EBP fails AND");check(flags_of(c.flags)==Flags{},"missing returned EBP leaves live unknown post-opaque conditions");
  // FC_RECORD_FRAME_R2_BP_QUERY_TRAIL_BEGIN
  check(c.inputs.gp_queries==std::vector<std::pair<W,R>>{{c.phases[0].ordinal,R::Esp},{c.phases[0].ordinal,R::Ebp}},"missing returned EBP makes only the exact actual ESP then EBP queries");
  check(c.inputs.stack_queries==std::vector<std::array<W,3>>{{c.phases[0].ordinal,c.T[0],4}},"missing current EBP rejects before any AND span acquisition or stale-frame fallback");
  // FC_RECORD_FRAME_R2_BP_QUERY_TRAIL_END
  c.live(c.entered);}
 {Case c;c.on_lower=[&](U i,const Context&,Packet& out){if(i==2){out.gp.erase(R::Esp);out.cells.clear();word(out,c.B[2]-0x10,OldFS);}};c.enter();rejected([&]{c.run(true);},"last returned ESP is genuinely required for first final POP");all_source_writes(c);
  check(!c.last_child&&c.last_pc==0x4203DFFF&&c.next==3&&c.cpu.exception_chain_head()==OldFS&&c.inputs.post_fs==0,"known saved-FS source write survives unavailable final ESP without old-state query or guessed cleanup");
  check(flags_of(c.flags)==Flags{}&&c.inputs.stack_queries.back()==std::array<W,3>{c.phases[2].ordinal,c.B[2]-0x10,4},"missing final ESP occurs before any last POP stack acquisition");c.live(c.entered);}
 constructed=false;
}
void lower_failures(){constructed=true;
 for(U failed:{0u,2u}){Case c;c.on_lower=[&](U i,const Context& context,Packet&){if(i==failed){c.memory.lower=true;try{const auto b=bytes(0xBADC0FFE);context.native.storage.write_bytes(0x30000040,b);}catch(...){c.memory.lower=false;throw;}c.memory.lower=false;throw LowerFailure("dedicated actual remaining lower failure");}};
  c.enter();bool caught=false;try{c.run(false);}catch(const LowerFailure&){caught=true;}check(caught&&c.next==failed+1&&c.memory.peek(0x30000040)==0xBADC0FFE,"dedicated lower throw propagates with its actual backing marker");
  if(failed==0)c.prefix(17);else all_source_writes(c);
  const auto gp_before=c.inputs.gp_queries.size();rejected([&]{(void)c.cpu.reg(R::Esp).read();},"actual lower throw poisons CPU");check(c.inputs.gp_queries.size()==gp_before,"CPU poison rejects before any unavailable returned-register provider query");
  const U entry_before=c.inputs.entry_fp,post_before=c.inputs.post_fp;rejected([&]{(void)c.fp.read_field(cw,0,2);},"actual lower throw poisons FP");check(c.inputs.entry_fp==entry_before&&c.inputs.post_fp==post_before,"FP poison rejects before unavailable provider input can impersonate failure");
  rejected([&]{(void)c.flags.read(0);},"actual lower throw poisons conditions rather than merely unknown flags");
 }
 constructed=false;
}
const std::set<U> parent_ids{0x4203DFB9,0x4203DFBB,0x4203DFC0,0x4203DFC5,0x4203DFC8,0x4203DFCA,0x4203DFCF,0x4203DFD0,0x4203DFD4,0x4203DFD7,0x4203DFDA,0x4203DFDC,0x4203DFDE,0x4203DFE0,0x4203DFE2,0x4203DFE7,0x4203DFE8,0x4203DFE9,0x4203DFF0,0x4203DFF5,0x4203DFF8,0x4203DFFF,0x4203E000,0x4203E001,0x4203E002,0x4203E003,0x4203E004};
const std::set<U> child_ids{0x41E02A10,0x41E02A15,0x41E02A1C,0x41E02A20,0x41E02A24,0x41E02A28,0x41E02A2A,0x41E02A2B,0x41E02A2C,0x41E02A2D,0x41E02A32,0x41E02A35,0x41E02A37,0x41E02A38,0x41E02A3B,0x41E02A3E,0x41E02A41,0x41E02A48,0x41E02A4B,0x41E02A4E,0x41E02A54};
void export_rows(const char* name,const std::set<U>& rows){std::ofstream f(name);check(bool(f),"raw coverage export opens");for(U pc:rows)f<<std::hex<<pc<<'\n';f.flush();check(bool(f),"raw coverage export flushes");}
void coverage(){check(parent_positive==parent_ids&&child_positive==child_ids,"positive observer sets reach exactly the original27 parent and21 child rows");
 check(std::includes(parent_ids.begin(),parent_ids.end(),parent_constructed.begin(),parent_constructed.end())&&std::includes(child_ids.begin(),child_ids.end(),child_constructed.begin(),child_constructed.end()),"constructed component rows are unique overlapping subsets and add zero selections");
 std::set<U> both=parent_positive;both.insert(child_positive.begin(),child_positive.end());check(both.size()==48,"actual positive component sets have a disjoint48-row union");
 export_rows("record-frame-parent-positive-coverage.txt",parent_positive);export_rows("record-frame-child-positive-coverage.txt",child_positive);export_rows("record-frame-parent-constructed-coverage.txt",parent_constructed);export_rows("record-frame-child-constructed-coverage.txt",child_constructed);
}
} // namespace frame_join_test
namespace fc {
void record_frame_test_trace(bool child,std::uint32_t pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,const CandidateNativeCallBoundary& actual){
 using namespace frame_join_test;auto& rows=child?(constructed?child_constructed:child_positive):(constructed?parent_constructed:parent_positive);rows.insert(pc);if(active_trace)active_trace(child,pc,actual);
}
}
int main(){using namespace frame_join_test;try{stage="literal source ownership";normal_cases();stage="known FP source sentinel";known_FP_sentinel();stage="parent and actual child source failures";source_prefix_and_child_failures();stage="actual sparse returned inputs";returned_input_failures();stage="remaining opaque failure poison";lower_failures();stage="component row exports";coverage();std::cout<<"Record/frame source join: "<<checks<<" checks passed; ordinary anchors "<<ordinary_anchors<<" / observer anchors "<<observer_anchors<<"; parent rows "<<parent_positive.size()<<" / child rows "<<child_positive.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Record/frame "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
