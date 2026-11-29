#include "runtime_math_context_record_observer.hpp"
#include <tuple>
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

// Bounded caller tests with explicit per-site joint return packets. No callee
// algorithm, calling convention, host procedure pointer or FP numerical
// adapter is inferred or invoked. Callee effects use supplied phase captures.
namespace record_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;
using Context=CandidateNativeMathReporterContext;using Direct=RuntimeMathContextRecordNativeEvidenceCallee;
using Bytes=std::vector<std::uint8_t>;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0};
constexpr U G=0x424AE0D0u,T0=0x421B8DE8u,T1=0x421B8F50u,Handle=0x12345678u,Alloc=0x30000000u,AfterAF=0x30000080u,SavedSI=0x55667788u;
constexpr U SavedBX=0x11223344u,SavedDI=0x8899AABBu,All=0x8D5u,Logical=0x8C5u;
std::size_t checks{};const char* stage="not executed";bool constructed=false;
std::set<U> positive_rows,constructed_rows;std::function<void(U)> active_trace;
U normal_actual{},normal_observer{};
struct AssertionFailure:std::runtime_error {using std::runtime_error::runtime_error;};
struct Stop{};
void check(bool yes,const char* why){++checks;if(!yes)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct FlagBits {U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& state){(void)state.read(0);FlagBits b{};for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{b.value|=state.read(bit);b.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return b;}
Bytes bytes(U value,U count=4){Bytes b;for(U n=0;n<count;++n)b.push_back(std::uint8_t(value>>(n*8)));return b;}
U field_id(K key){return U(key.field)*8+key.index;}
U number(const CandidateNativeFpBytes& b){U v=0;for(U n=0;n<b.size;++n)v|=U(b.bytes[n])<<(8*n);return v;}
struct Event {U pc,token,count;bool write;Bytes data;};
enum class Bad {None,Short,Long,Throw};
struct Memory final:CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;
    std::vector<U> globals;U global_count{},site{},targets[2]{0x71001000u,0x72002000u};
    U bad_token{},bad_global_occurrence{},fail_site{},prefix{};Bad bad=Bad::None;bool fail_zero_only=false;
    std::function<void(U)> before_read,before_write;
    void put(U at,U value){for(U n=0;n<4;++n)cells[at+n]=std::uint8_t(value>>(n*8));}
    U peek(U at)const{U v=0;for(U n=0;n<4;++n)v|=U(cells.at(at+n))<<(8*n);return v;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no unchecked getter memory");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        if(at==G){++global_count;if(global_count>globals.size())throw UnsupportedCandidateNativeAbiPath("unplanned current global read");put(at,globals[global_count-1]);}
        if(at==T0)put(at,targets[0]);if(at==T1)put(at,targets[1]);if(before_read)before_read(at);
        const bool bad_here=at==bad_token&&(!bad_global_occurrence||global_count==bad_global_occurrence);
        if(bad_here&&bad==Bad::Throw)throw UnsupportedCandidateNativeAbiPath("authored checked input failure");
        buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing caller byte");buffer.push_back(cells.at(at+n));}
        events.push_back({site,at,count,false,buffer});if(bad_here&&bad==Bad::Short)buffer.pop_back();if(bad_here&&bad==Bad::Long)buffer.push_back(0xEE);return buffer;
    }
    void write_bytes(U at,std::span<const std::uint8_t> b)override{
        if(before_write)before_write(at);events.push_back({site,at,U(b.size()),true,{b.begin(),b.end()}});
        for(U n=0;n<b.size();++n){if(fail_site&&site==fail_site&&n==prefix&&(!fail_zero_only||std::all_of(b.begin(),b.end(),[](std::uint8_t v){return v==0;})))throw UnsupportedCandidateNativeAbiPath("authored caller byte prefix");cells[at+n]=b[n];}
    }
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator algorithm");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy algorithm");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Phase {CandidateNativeCallPhase identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;std::map<U,Bytes> fp;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
    std::map<W,Phase> phases;std::vector<std::pair<W,R>> gp_queries;std::vector<std::array<W,3>> stack_queries;
    std::vector<std::array<W,4>> fp_queries;U entry_fp{},fs{},short_token{};W short_phase{};Bytes buffer;
    std::function<void(CandidateNativeCallPhase,R)> gp_action;
    Phase& phase(CandidateNativeCallPhase p){if(!phases.contains(p.ordinal)||phases.at(p.ordinal).identity!=p)throw UnsupportedCandidateNativeAbiPath("wrong captured phase");return phases.at(p.ordinal);}
    U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p.ordinal,r});auto& values=phase(p).gp;if(gp_action)gp_action(p,r);if(!values.contains(r))throw UnsupportedCandidateNativeAbiPath("unavailable returned GP");return values.at(r);}
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
        stack_queries.push_back({p.ordinal,at,count});const auto& values=phase(p).cells;buffer.clear();for(U n=0;n<count;++n){if(!values.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing returned stack byte");buffer.push_back(values.at(at+n));}if(p.ordinal==short_phase&&at==short_token)buffer.pop_back();return buffer;
    }
    U exception_chain_head_at_entry()override{++fs;throw UnsupportedCandidateNativeAbiPath("unused FS");}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{++fs;throw UnsupportedCandidateNativeAbiPath("unused FS");}
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("no entry FP capture needed");}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K key,U offset,U count)override{
        fp_queries.push_back({p.ordinal,field_id(key),offset,count});const auto& values=phase(p).fp;
        if(!values.contains(field_id(key))||offset+count>values.at(field_id(key)).size())throw UnsupportedCandidateNativeAbiPath("unavailable returned FP");
        const auto& b=values.at(field_id(key));buffer.assign(b.begin()+offset,b.begin()+offset+count);return buffer;
    }
};



constexpr U P0=0x30001000u,Q=0x30002000u,Aptr=0x30003000u,Bptr=0x30004000u,Cptr=0x30005000u;
constexpr U L=0x30006000u,Right=0x424AE510u,FsValue=0x1234ABCDu,FinalBP=0xCAFEBABEu;
constexpr U PopFinalCX=0x55667788u,PopFinalDI=0x8899AABBu,PopFinalSI=0x11223344u,PopFinalBX=0xAABBCCDDu;
constexpr U Pop3First=0x11112222u,Pop3Second=0x33334444u;
struct Case;
struct Lower final:RuntimeMathContextRecordNativeUnresolvedCallBindings {Case& c;explicit Lower(Case& v):c(v){};void unresolved_direct_call(Direct,const Context&)override;};
void phase_word(Phase& out,U at,U value){for(U n=0;n<4;++n)out.cells[at+n]=std::uint8_t(value>>(8*n));}
struct Case {
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
 U S;std::array<U,4> B,T;bool redirect,alias,traced{};U next{},last_pc{};CandidateNativeCallBoundary entered{};std::array<CandidateNativeCallPhase,4> phases{};
 std::function<void(U)> on_row;std::function<void(U,const Context&,Phase&)> on_lower;
 Case(U residue=0,bool moved=false,bool local_alias=false)
 :cpu(memory,{0xE0000,0x130000,"explicit record caller current stack frames"},inputs,9781),fp(inputs,9781),flags(9781),lower(*this),S(0x100000u+residue),
 B(moved?std::array<U,4>{0x110040,0x112040,0x114080,0x118080}:std::array<U,4>{S-4,S-4,S-4,S-4}),
 T(moved?std::array<U,4>{0x10FFE0,0x111000,0x114000,0x118000}:std::array<U,4>{S-0x24,S-0x28,S-0x2C,S-0x24}),redirect(moved),alias(local_alias){
  if(alias)T[1]=B[1]-4;
  cpu.define_register(R::Esp,S+4);
  memory.put(P0,4);memory.put(Q+4,Aptr);memory.put(Aptr,Bptr);memory.put(Bptr,Right);memory.put(Q,Cptr);memory.put(Cptr,L);
 }
 void enter(){entered=cpu.begin_call(0x69002700,5);memory.events.clear();}
 void run(bool observed){traced=observed;active_trace=[&](U pc){last_pc=memory.site=pc;
  if(pc==0x4203DFD4)check(flags_of(flags)==FlagBits{Logical,0x44},"completed local AND defines logical flags only after its write");
  if(pc==0x4203DFE7||pc==0x4203DFF5)check(flags_of(flags)==FlagBits{},"actual third/fourth opaque returns invalidate all six conditions");
  if(pc==0x4203DFFF)check(cpu.exception_chain_head()==FsValue&&inputs.fs==0,"source FS0 write is known and queries no old FS data");
  if(on_row)on_row(pc);
 };try{if(observed)fc::observed_context_record(entered,cpu,fp,flags,lower);else apply_runtime_math_context_record_4203dfb9_ordinary(entered,cpu,fp,flags,lower);}catch(...){active_trace={};throw;}active_trace={};}
 void final(){
  check(next==4,"only four individual unresolved lower calls complete");
  check(cpu.reg(R::Esp).read()==B[3]+0x14&&cpu.reg(R::Ebp).read()==FinalBP,"LEAVE and RET12 use final current B4 and its actual saved cells");
  check(cpu.reg(R::Ecx).read()==PopFinalCX&&cpu.reg(R::Edi).read()==PopFinalDI&&cpu.reg(R::Esi).read()==PopFinalSI&&cpu.reg(R::Ebx).read()==PopFinalBX,"four source POPs use current returned T4 in order");
  check(cpu.exception_chain_head()==FsValue&&inputs.fs==0,"FS0 assignment survives the later ECX POP without any old-FS query");
  check(flags_of(flags)==FlagBits{},"own epilogue preserves live unknown conditions");
  std::set<std::pair<W,R>> expected;for(const auto& phase:phases){expected.insert({phase.ordinal,R::Ebp});expected.insert({phase.ordinal,R::Esp});}
  check(std::set<std::pair<W,R>>(inputs.gp_queries.begin(),inputs.gp_queries.end())==expected&&inputs.gp_queries.size()==8,"source consumes only current EBP/ESP for each actual phase; final EAX stays absent");
  check(inputs.entry_fp==0&&inputs.fp_queries.empty(),"no eager FP fields or numerical backend");
  check(!memory.cells.contains(S+0xC),"RET12 skips the third incoming formal without reading its value");
  if(traced){U old_reads=0,zero_writes=0,fe_reads=0,fe_writes=0;for(const auto& e:memory.events){if(e.pc==0x4203DFD0&&e.token==B[1]-4){if(!e.write&&e.count==4)++old_reads;if(e.write&&e.data==bytes(0))++zero_writes;}if(e.pc==0x4203DFE9&&e.token==B[2]-4){if(!e.write)++fe_reads;else if(e.data==bytes(0xFFFFFFFE))++fe_writes;}}check(old_reads==1&&zero_writes==1&&fe_reads==0&&fe_writes==1,"observer retains checked AND read/write and one write-only FE publication");}
  check(std::none_of(inputs.stack_queries.begin(),inputs.stack_queries.end(),[&](const auto& e){return e[0]==phases[2].ordinal&&e[1]<=B[2]-4&&e[1]+e[2]>B[2]-4;}),"FE local write acquires no old third-phase destination bytes");
 }
};
U context_word(const Context& context,U at){const auto data=context.native.storage.read_bytes(at,4);U result=0;for(U n=0;n<4;++n)result|=U(data[n])<<(8*n);return result;}

void Lower::unresolved_direct_call(Direct id,const Context& context){
 const U index=c.next++;check(index<4,"no unplanned record helper");const auto& call=context.native.call;
 const std::array<U,4> sites{0x4203DFC0,0x4203DFCA,0x4203DFE2,0x4203DFF0},targets{0x41E02A10,0x4202A185,0x4203DDB6,0x4203E007};
 const std::array<U,4> pre{c.S-8,c.T[0]-4,c.T[1]-4,c.T[2]+8};
 check(U(id)==targets[index]&&call.instruction==sites[index]&&call.return_eip==sites[index]+5,"four direct evidence IDs retain actual CALL5 sites and returns");
 check(call.pre_call_esp==pre[index]&&call.entry_esp==pre[index]-4&&context_word(context,call.entry_esp)==call.return_eip,"literal physical call geometry and published return word");
 check(call.phase.invocation==c.entered.phase.invocation&&call.phase.ordinal==c.entered.phase.ordinal+index+1,"four actual opaque calls use their issued sequential identities in this profile");
 if(index==0)check(context_word(context,call.entry_esp+4)==0x422381E0&&context_word(context,call.entry_esp+8)==8,"first source-written packet is handler token then8, no inferred prologue");
 if(index==1)check(context_word(context,call.entry_esp+4)==4&&context.entry_gp.read_register(R::Eax)==P0,"second packet PUSHes the checked current first-formal pointee");
 if(index==2)check(context_word(context,call.entry_esp+4)==L&&context_word(context,call.entry_esp+8)==Right&&context.entry_gp.read_register(R::Eax)==Cptr&&context.entry_gp.read_register(R::Ecx)==Q,"third packet preserves L/R order and current chain descriptors");
 if(index==3)check(context.entry_gp.read_register(R::Ecx)==Pop3Second,"fourth call follows both actual returned-stack POPs without another argument PUSH");
 c.phases[index]=call.phase;Phase out{};out.identity=call.phase;out.gp={{R::Ebp,c.B[index]},{R::Esp,c.T[index]}};
 if(index==0)phase_word(out,c.B[0]+8,P0);
 if(index==1){phase_word(out,c.T[1],c.alias?0x89ABCDEFu:4u);phase_word(out,c.B[1]-4,0x89ABCDEF);phase_word(out,c.B[1]+12,Q);}
 if(index==2){phase_word(out,c.T[2],Pop3First);phase_word(out,c.T[2]+4,Pop3Second);}
 if(index==3){phase_word(out,c.B[3]-0x10,FsValue);phase_word(out,c.T[3],PopFinalCX);phase_word(out,c.T[3]+4,PopFinalDI);phase_word(out,c.T[3]+8,PopFinalSI);phase_word(out,c.T[3]+12,PopFinalBX);phase_word(out,c.B[3],FinalBP);phase_word(out,c.B[3]+4,c.entered.return_eip);}
 if(c.on_lower)c.on_lower(index,context,out);c.inputs.phases.emplace(call.phase.ordinal,std::move(out));
}
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).insert(pc);if(active_trace)active_trace(pc);}
void normal_cases(){std::set<U> residues;
 for(U n=0;n<16;++n){Case c(n);c.enter();residues.insert(c.entered.entry_esp&15);c.run(false);c.final();++normal_actual;}
 check(residues==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"one literal record profile covers all16 actual entry residues");
 {Case c;c.enter();c.run(true);c.final();++normal_observer;}
 for(bool observed:{false,true}){Case c(0,true);c.enter();c.run(observed);c.final();if(observed)++normal_observer;else ++normal_actual;}
}

void aliases_and_capture(){constructed=true;
 {Case c(0,false,true);c.on_row=[&](U pc){if(pc==0x4203DFD4)check(c.memory.peek(c.B[1]-4)==0,"aliased POP/AND cell is zero before later source PUSH");};c.enter();c.run(true);c.final();
  std::vector<U> publications;for(const auto& e:c.memory.events)if(e.write&&e.token==c.B[1]-4&&(e.pc==0x4203DFD0||e.pc==0x4203DFDC)&&e.data.size()==4)publications.push_back(U(e.data[0])|U(e.data[1])<<8|U(e.data[2])<<16|U(e.data[3])<<24);
  const auto zero=std::find(publications.begin(),publications.end(),0u),right=std::find(publications.begin(),publications.end(),Right);check(zero!=publications.end()&&right!=publications.end()&&zero<right,"same actual stack/local cell receives source zero before the later R argument");}
 {Case c;const U alternate=0x120080;c.memory.put(alternate-4,0xAABBCCDD);
  c.memory.before_read=[&](U at){if(c.memory.site==0x4203DFD0&&at==c.B[1]-4)c.cpu.define_register(R::Ebp,alternate);};
  c.on_row=[&](U pc){if(pc==0x4203DFD4)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  check(hit&&c.next==2&&c.memory.peek(c.B[1]-4)==0&&c.memory.peek(alternate-4)==0xAABBCCDD&&c.cpu.reg(R::Ebp).read()==alternate,"AND retains captured old EA and callback current EBP without an alternate write");
  check(flags_of(c.flags)==FlagBits{Logical,0x44},"latched AND defines flags after the completed original-address write");}
 {Case c;const U alternateQ=0x30007000,alternateC=0x30008000,alternateL=0x30009000;c.memory.put(alternateQ,alternateC);c.memory.put(alternateC,alternateL);
  c.memory.before_read=[&](U at){if(c.memory.site==0x4203DFDC&&at==Bptr){c.cpu.define_register(R::Ecx,alternateQ);c.cpu.define_register(R::Esp,0x120040);c.cpu.define_register(R::Eax,0xBAD01234);}};
  c.on_row=[&](U pc){if(pc==0x4203DFE2)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
  check(hit&&c.next==2&&c.memory.peek(c.T[1])==Right&&c.memory.peek(c.T[1]-4)==alternateL,"first memory PUSH uses captured right operand; next load uses new current ECX");
  check(c.cpu.reg(R::Esp).read()==c.T[1]-4&&c.cpu.reg(R::Ecx).read()==alternateQ&&c.cpu.reg(R::Eax).read()==alternateC&&!c.memory.cells.contains(0x12003C),"captured PUSH ignores redirected live ESP and preserves only its own completed effects");
  check(c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"bounded PUSH anchor issues no synthetic third call");}
 constructed=false;
}
void acquisition_and_prefix_failures(){constructed=true;
 {Case c;c.on_lower=[&](U i,const Context&,Phase& out){if(i==0)out.gp.erase(R::Ebp);};c.enter();rejected([&]{c.run(true);},"missing first returned EBP fails at own formal load");check(c.next==1&&c.last_pc==0x4203DFC5&&c.flags.read(0)==0&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"unrecovered prologue is never replaced by initial EBP or wrapper poison");}
 {Case c;c.memory.bad_token=Aptr;c.memory.bad=Bad::Short;c.enter();rejected([&]{c.run(true);},"intermediate current pointer DWORD must have exact extent");check(c.next==2&&c.last_pc==0x4203DFDA&&c.cpu.reg(R::Esp).read()==c.T[1]+4&&c.memory.peek(c.B[1]-4)==0,"missing pointer retains completed AND and POP, before either argument PUSH");check(c.flags.read(0)==0&&flags_of(c.flags)==FlagBits{Logical,0x44},"checked pointer failure preserves live logical conditions");}
 {Case c;c.on_lower=[&](U i,const Context& call,Phase&){if(i==1){c.memory.put(c.B[1]-4,0x89ABCDEF);c.inputs.short_phase=call.native.call.phase.ordinal;c.inputs.short_token=c.B[1]-4;}};c.enter();rejected([&]{c.run(true);},"AND requires a full old local DWORD");check(c.next==2&&c.last_pc==0x4203DFD0&&c.memory.peek(c.B[1]-4)==0x89ABCDEF&&c.cpu.reg(R::Esp).read()==c.T[1]+4,"short RMW input has no zero publication or later call");check(flags_of(c.flags)==FlagBits{}&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"failed RMW acquisition keeps live returned unknown conditions");}

 {Case c;c.memory.fail_site=0x4203DFD0;c.memory.prefix=2;c.memory.fail_zero_only=true;c.enter();rejected([&]{c.run(true);},"AND checked zero write can fail after its completed byte prefix");check(c.next==2&&c.last_pc==0x4203DFD0&&c.memory.peek(c.B[1]-4)==0x89AB0000,"RMW failure keeps actual completed zero prefix and genuine old suffix");check(flags_of(c.flags)==FlagBits{}&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"failed RMW write does not advance logical flags or poison source");}
 {Case c;c.memory.fail_site=0x4203DFE9;c.memory.prefix=2;c.on_lower=[&](U i,const Context&,Phase&){if(i==2)c.memory.put(c.B[2]-4,0xAABBCCDD);};c.enter();rejected([&]{c.run(true);},"FE write-only local store retains checked byte prefix");check(c.next==3&&c.last_pc==0x4203DFE9&&c.memory.peek(c.B[2]-4)==0xAABBFFFE&&c.cpu.reg(R::Esp).read()==c.T[2]+8,"FE prefix uses current B3 and actual popped T3 without a new call");check(flags_of(c.flags)==FlagBits{}&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"write-only failure preserves live unknown conditions");check(std::none_of(c.inputs.stack_queries.begin(),c.inputs.stack_queries.end(),[&](const auto& q){return q[0]==c.phases[2].ordinal&&q[1]<=c.B[2]-4&&q[1]+q[2]>c.B[2]-4;}),"FE failure never acquires absent old destination data");}
 {Case c;c.memory.put(c.S-12,0xAABBCCDD);c.memory.fail_site=0x4203DFC0;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"first actual CALL return publication fails before its joint");check(c.next==0&&c.last_pc==0x4203DFC0&&c.memory.peek(c.S-12)==0xAABBDFC5&&c.memory.peek(c.S-8)==0x422381E0&&c.memory.peek(c.S-4)==8,"CALL prefix retains two prior PUSHes and real old suffix");check(c.cpu.reg(R::Esp).read()==c.S-8&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase&&c.flags.read(0)==0,"failed return word advances neither SP nor child registration");}
 constructed=false;
}
void lower_and_epilogue_failures(){constructed=true;
 for(U failed:{0u,3u}){Case c;c.on_lower=[&](U i,const Context&,Phase&){if(i==failed){c.memory.put(0x120000,0xBADC0FFE);throw UnsupportedCandidateNativeAbiPath("explicit lower failure");}};c.enter();rejected([&]{c.run(true);},"first/last lower throw propagates without invented source cleanup");check(c.next==failed+1&&c.memory.peek(0x120000)==0xBADC0FFE,"actual lower throw keeps completed backing effects");
 // FC_RECORD_R2_CPU_POISON_QUERY_GUARD_BEGIN
 const auto gp_before=c.inputs.gp_queries.size();
 rejected([&]{(void)c.cpu.reg(R::Esp).read();},"lower throw poisons CPU");
 check(c.inputs.gp_queries.size()==gp_before,"CPU poison rejects before unavailable returned-register acquisition");
 // FC_RECORD_R2_CPU_POISON_QUERY_GUARD_END
 rejected([&]{(void)c.fp.read_field(cw,0,2);},"lower throw poisons FP");
 // FC_RECORD_R2_FP_POISON_QUERY_GUARD_BEGIN
 check(c.inputs.entry_fp==0&&c.inputs.fp_queries.empty(),"FP poison rejects before any unavailable provider input is acquired");
 // FC_RECORD_R2_FP_POISON_QUERY_GUARD_END
 rejected([&]{(void)c.flags.read(0);},"lower throw poisons conditions");}
 {Case c;c.on_lower=[&](U i,const Context& call,Phase&){if(i==3){c.inputs.short_phase=call.native.call.phase.ordinal;c.inputs.short_token=c.B[3]-0x10;}};c.enter();rejected([&]{c.run(true);},"saved FS chain requires exact current-frame DWORD");check(c.next==4&&c.last_pc==0x4203DFF5&&c.inputs.fs==0&&c.flags.read(0)==0,"short chain input precedes source FS assignment and all epilogue POPs");check(c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"failed chain load leaves actual incoming call current");}
 {Case c;c.on_lower=[&](U i,const Context&,Phase& out){if(i==3)out.gp.erase(R::Esp);};c.enter();rejected([&]{c.run(true);},"last returned ESP is required for first epilogue POP");check(c.next==4&&c.last_pc==0x4203DFFF&&c.cpu.exception_chain_head()==FsValue&&c.inputs.fs==0&&c.flags.read(0)==0,"known source FS0 write survives missing actual final ESP without old-state fallback");}
 {Case c;c.on_lower=[&](U i,const Context& call,Phase&){if(i==3){c.inputs.short_phase=call.native.call.phase.ordinal;c.inputs.short_token=c.B[3];}};c.enter();rejected([&]{c.run(true);},"LEAVE needs exact saved EBP from current B4");check(c.next==4&&c.last_pc==0x4203E003&&c.cpu.reg(R::Esp).read()==c.B[3]&&c.cpu.reg(R::Ebp).read()==c.B[3],"LEAVE commits ESP from current EBP before failed POP");check(c.cpu.reg(R::Edi).read()==PopFinalDI&&c.cpu.reg(R::Esi).read()==PopFinalSI&&c.cpu.reg(R::Ebx).read()==PopFinalBX&&c.cpu.exception_chain_head()==FsValue&&c.flags.read(0)==0,"failed LEAVE preserves completed four POPs and FS write");}
 {Case c;c.on_lower=[&](U i,const Context&,Phase& out){if(i==3)phase_word(out,c.B[3]+4,0xBAD0BAD0);};c.enter();rejected([&]{c.run(true);},"RET12 rejects unsupported current return EIP");check(c.next==4&&c.last_pc==0x4203E004&&c.cpu.reg(R::Esp).read()==c.B[3]+4&&c.cpu.reg(R::Ebp).read()==FinalBP,"bad RET preserves LEAVE and applies no return pop or12-byte cleanup");check(c.cpu.primitive_context(c.entered).call.phase==c.entered.phase&&c.cpu.exception_chain_head()==FsValue&&c.flags.read(0)==0,"bad RET keeps actual source call, restored FS0 and live unknown flags");}
 constructed=false;
}

void coverage(){const std::set<U> expected{0x4203DFB9,0x4203DFBB,0x4203DFC0,0x4203DFC5,0x4203DFC8,0x4203DFCA,0x4203DFCF,0x4203DFD0,0x4203DFD4,0x4203DFD7,0x4203DFDA,0x4203DFDC,0x4203DFDE,0x4203DFE0,0x4203DFE2,0x4203DFE7,0x4203DFE8,0x4203DFE9,0x4203DFF0,0x4203DFF5,0x4203DFF8,0x4203DFFF,0x4203E000,0x4203E001,0x4203E002,0x4203E003,0x4203E004};
 check(positive_rows==expected,"positive observer reaches exactly27 selected own rows");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed source prefixes add no selected rows or lower algorithm coverage");
 std::ofstream a("context-record-positive-coverage.txt"),b("context-record-constructed-coverage.txt");check(bool(a)&&bool(b),"both row export streams open");for(U pc:positive_rows)a<<std::hex<<pc<<'\n';for(U pc:constructed_rows)b<<std::hex<<pc<<'\n';a.flush();b.flush();check(bool(a)&&bool(b),"both exact own-row export streams flush");}
} // namespace record_test
int main(){using namespace record_test;try{stage="literal current-frame records";normal_cases();stage="aliases and captured operands";aliases_and_capture();stage="checked acquisitions and prefixes";acquisition_and_prefix_failures();stage="lower throws and current epilogue";lower_and_epilogue_failures();stage="row exports";coverage();std::cout<<"Context record: "<<checks<<" checks passed; actual anchors "<<normal_actual<<" / observer anchors "<<normal_observer<<"; positive rows "<<positive_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Record "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
