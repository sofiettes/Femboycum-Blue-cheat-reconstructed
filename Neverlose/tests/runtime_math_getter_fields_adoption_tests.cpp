#include "runtime_math_getter_fields_adoption_observer.hpp"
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
namespace adoption_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;
using Context=CandidateNativeMathReporterContext;using Direct=RuntimeMathContextGetterNativeEvidenceCallee;
using Bytes=std::vector<std::uint8_t>;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0};
constexpr U G=0x424AE0D0u,T0=0x421B8DE8u,T1=0x421B8F50u,Handle=0x12345678u,Alloc=0x30000000u,AfterAF=0x30000080u,SavedSI=0x55667788u;
constexpr U SavedBX=0x11223344u,SavedDI=0x8899AABBu,All=0x8D5u,Logical=0x8C5u;
std::size_t checks{};const char* stage="not executed";bool constructed=false;
std::array<std::set<U>,3> positive_rows,constructed_rows;std::function<void(U,U)> active_trace;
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
    U bad_token{},bad_global_occurrence{},fail_site{},prefix{};Bad bad=Bad::None;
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
        for(U n=0;n<b.size();++n){if(fail_site&&site==fail_site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("authored caller byte prefix");cells[at+n]=b[n];}
    }
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocator algorithm");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy algorithm");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal");}
};
struct Phase {CandidateNativeCallPhase identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;std::map<U,Bytes> fp;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
    std::map<W,Phase> phases;std::vector<std::pair<W,R>> gp_queries;std::vector<std::array<W,3>> stack_queries;
    std::vector<std::array<W,4>> fp_queries;U entry_fp{},fs{};Bytes buffer;
    std::function<void(CandidateNativeCallPhase,R)> gp_action;
    Phase& phase(CandidateNativeCallPhase p){if(!phases.contains(p.ordinal)||phases.at(p.ordinal).identity!=p)throw UnsupportedCandidateNativeAbiPath("wrong captured phase");return phases.at(p.ordinal);}
    U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p.ordinal,r});auto& values=phase(p).gp;if(gp_action)gp_action(p,r);if(!values.contains(r))throw UnsupportedCandidateNativeAbiPath("unavailable returned GP");return values.at(r);}
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
        stack_queries.push_back({p.ordinal,at,count});const auto& values=phase(p).cells;buffer.clear();for(U n=0;n<count;++n){if(!values.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing returned stack byte");buffer.push_back(values.at(at+n));}return buffer;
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


using FieldsDirect=RuntimeMathContextFieldsNativeEvidenceCallee;
constexpr U Obj=0x30000100u,Raw=0x31000000u,OldBP=0x10202020u,ReachedBP=0x11223344u;
enum class Entry {Getter,Resolver,Setter};
struct Case;
struct Remaining final:RuntimeMathContextGetterNativeUnresolvedCallBindings {Case& c;explicit Remaining(Case& v):c(v){};void unresolved_direct_call(Direct,const Context&)override;void unresolved_indirect_call(U,const Context&)override;void call(U,const Context&);};
struct Fields final:RuntimeMathContextFieldsNativeUnresolvedCallBindings {Case& c;explicit Fields(Case& v):c(v){};void unresolved_direct_call(FieldsDirect,const Context&)override;};
struct Case {
 Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Remaining remaining;Fields fields;
 RuntimeMathContextGetterSourceNativeComponents getter_components;RuntimeMathErrorSlotContextFieldsSourceNativeComponents upper_components;
 Entry entry;U type,raw,slot,pre,A,S,F,B2,SP2,B3,remaining_next{},field_next{},last_body{},last_pc{};bool bypass,redirect,traced{};
 CandidateNativeCallBoundary entered{},getter_call{},fields_call{};CandidateNativeCallPhase field_phases[2]{};std::vector<U> actual_sites;std::set<W> actual_ordinals;
 std::function<void(U,U)> on_row;std::function<void(U,const Context&,Phase&)> on_remaining,on_fields;
 Case(Entry e=Entry::Getter,U t=1,U result=Raw,U residue=0,bool skip=false,bool moved=false)
 :cpu(memory,{0xE0000,0x130000,"explicit integrated current source frames"},inputs,9673),fp(inputs,9673),flags(9673),remaining(*this),fields(*this),getter_components{remaining,fields},upper_components{getter_components},entry(e),type(t),raw(result),slot(result?result+0x10u:0x424ADF20u),pre(0x100004u+residue),A(pre-4),S(A-(e==Entry::Getter?0u:e==Entry::Resolver?4u:12u)),F(S-0x1Cu),B2(moved?0x110040u:F),SP2(moved?0x10FFF0u:F-0x14u),B3(moved?0x118080u:F),bypass(skip),redirect(moved){
 memory.globals=skip?std::vector<U>{0xFFFFFFFF}:std::vector<U>{0xFFFFFFFF,0x12340004};
 if(e==Entry::Setter)memory.put(A+4,t);
 if(!skip&&!(e==Entry::Setter&&t>3)){for(U offset:{0u,0x18u,0x350u,0x48u,0x6Cu,0x172u})memory.put(Obj+offset,0xAABBCCDD);memory.put(Obj+0x34C,0x89ABCDEF);}memory.put(slot,0xAABBCCDD);
 cpu.define_register(R::Esp,pre);cpu.define_register(R::Ebx,SavedBX);cpu.define_register(R::Edi,SavedDI);if(e==Entry::Setter)cpu.define_register(R::Ebp,OldBP);
 }

 void enter(){entered=cpu.begin_call(0x69014600,5);getter_call=entered;if(entry!=Entry::Getter){getter_call.phase.ordinal+=entry==Entry::Setter?2u:1u;getter_call.instruction=0x42026FB4;getter_call.return_eip=0x42026FB9;getter_call.pre_call_esp=S+4;getter_call.entry_esp=S;}memory.events.clear();}
 void run(bool observed){traced=observed;active_trace=[&](U body,U pc){last_body=body;last_pc=memory.site=pc;
  if(body==2&&pc==0x4203DE01){check(cpu.primitive_context(fields_call).call.phase==fields_call.phase,"actual field child owns already-issued DCA8 before prologue");check(memory.peek(fields_call.entry_esp)==0x4203DCAD&&memory.peek(fields_call.entry_esp+4)==Obj&&memory.peek(fields_call.entry_esp+8)==0x4252870C,"integrated field entry has both real physical formal cells");}
  if(body==1&&pc==0x4203DCAD){check(cpu.primitive_context(getter_call).call.phase==getter_call.phase,"field RET closes only its source child");check(cpu.reg(R::Esp).read()==B3+8,"parent PUSH starts from actual field RET stack");}if(on_row)on_row(body,pc);};
 try{if(entry==Entry::Getter){if(observed)fc::observed_adoption_getter(entered,cpu,fp,flags,getter_components);else resolve_runtime_math_context_4203dc15_ordinary(entered,cpu,fp,flags,getter_components);}
 else if(entry==Entry::Resolver){if(observed)fc::observed_adoption_resolver(entered,cpu,fp,flags,upper_components);else resolve_runtime_math_error_slot_42026fb4_ordinary(entered,cpu,fp,flags,upper_components);}
 else{if(observed)fc::observed_adoption_setter(entered,cpu,fp,flags,upper_components);else set_runtime_math_error_code_42027255_ordinary(entered,cpu,fp,flags,upper_components);}}
 catch(...){active_trace={};throw;}active_trace={};}
 void absent_fields(){for(U offset:{0u,0x18u,0x350u,0x48u,0x6Cu,0x172u,0x34Cu})for(U n=0;n<4;++n)check(!memory.cells.contains(Obj+offset+n),"unreached field data stays genuinely absent");}
 void final(){
 if(entry==Entry::Setter&&type>3){absent_fields();check(inputs.gp_queries.empty(),"lazy selector acquires no lower GP data");check(remaining_next==0&&field_next==0&&memory.global_count==0,"other selector stays lazy for both required bundles");check(cpu.reg(R::Eax).read()==type-3&&cpu.reg(R::Esp).read()==pre&&cpu.reg(R::Ebp).read()==OldBP,"lazy selector retains source result and physical return");return;}
 check(remaining_next==(bypass?3u:6u)&&field_next==(bypass?0u:2u),"individual actual calls only; no whole-helper callback");check(actual_ordinals.size()==actual_sites.size(),"actual lower calls own distinct issued phases");
 check(cpu.reg(R::Eax).read()==(entry==Entry::Getter?raw:slot),"current final EBX flows through getter MOV and resolver TEST/ADD");
 const U sp=redirect?(entry==Entry::Getter?0x11C00Cu:entry==Entry::Resolver?0x11C010u:0x11C018u):pre;
 check(cpu.reg(R::Esp).read()==sp&&cpu.reg(R::Ebx).read()==SavedBX&&cpu.reg(R::Edi).read()==SavedDI,"source POPs and RETs use actual current frames with one closure each");
 if(entry==Entry::Setter){check(cpu.reg(R::Ebp).read()==OldBP,"setter restores actual saved EBP");check(memory.peek(slot)==(type==1?0x21u:0x22u),"upper literal DWORD publication follows real source returns");}
 const FlagBits wanted=entry==Entry::Getter?FlagBits{}:raw==0?FlagBits{Logical,0x44}:raw==0xFFFFFFF0?FlagBits{All,0x45}:FlagBits{All,0};check(flags_of(flags)==wanted,"resolver produces its source flags after actual opaque invalidation");
 check(inputs.entry_fp==0&&inputs.fp_queries.empty()&&inputs.fs==0,"no unused entry FP or FS acquisition");

 if(!bypass){check(memory.peek(Obj+0x18)==1&&memory.peek(Obj+0x350)==1&&memory.peek(Obj)==0x421655B8&&memory.peek(Obj+0x48)==0x424AE380&&memory.peek(Obj+0x6C)==0xAABB0043&&memory.peek(Obj+0x172)==0xAABB0043&&memory.peek(Obj+0x34C)==0,"all seven real field writes retain literals and narrow widths");
 U loads=0;std::vector<U> pointer_sites;const std::set<U> own_loads{0x4203DE09,0x4203DE14,0x4203DE1D,0x4203DE26,0x4203DE33,0x4203DE3A,0x4203DE47};for(const auto& e:memory.events)if(!e.write&&e.token==F+8&&e.count==4){++loads;if(own_loads.contains(e.pc))pointer_sites.push_back(e.pc);}check(loads>=7,"integrated formal0 is physically reloaded");if(traced)check(pointer_sites==std::vector<U>{0x4203DE09,0x4203DE14,0x4203DE1D,0x4203DE26,0x4203DE33,0x4203DE3A,0x4203DE47},"all seven own field-load rows acquire their exact physical DWORD");check(!memory.cells.contains(0x4252870C)&&!memory.cells.contains(F-1),"locale pointee and field guard remain genuinely absent");
 if(redirect)check(!memory.cells.contains(B2+8)&&!memory.cells.contains(B2+12)&&!memory.cells.contains(B2-1),"redirected field frame inputs remain address-only and sparse");
 check(std::count(inputs.gp_queries.begin(),inputs.gp_queries.end(),std::pair<W,R>{fields_call.phase.ordinal-1,R::Ebp})==1,"field saved EBP is acquired from genuine preceding D82 phase exactly once");
 for(const auto& q:inputs.gp_queries)if(q.first==field_phases[1].ordinal)check(q.second!=R::Eax&&q.second!=R::Esp,"field final EAX and last ESP are unavailable and unconsumed");}
 if(bypass){absent_fields();for(const auto& q:inputs.gp_queries)check(q.second!=R::Ebp,"bypassed field route requires no returned EBP");}
 check(memory.global_count==memory.globals.size(),"current global is acquired separately at each reached selected site");
 check(number(fp.read_field(cw,0,2))==0x0B7F,"explicit caller FP read uses final getter phase");
 }
};
U context_word(const Context& c,U at){const auto b=c.native.storage.read_bytes(at,4);U v=0;for(U n=0;n<4;++n)v|=U(b[n])<<(8*n);return v;}
void Remaining::unresolved_direct_call(Direct id,const Context& context){check(id!=Direct::Direct4203de01,"required route never queries a whole-field callback");call(U(id),context);}
void Remaining::unresolved_indirect_call(U target,const Context& context){call(target,context);}
void Remaining::call(U target,const Context& context){
 const U i=c.remaining_next++;const auto& call=context.native.call;const U final_index=c.bypass?2u:5u;
 const std::array<U,6> sites{0x4203DC19,0x4203DC48,0x4203DC5D,0x4203DC82,0x4203DCAF,0x4203DCBB};
 const U site=c.bypass?(i==2?0x4203DCBBu:sites.at(i)):sites.at(i);
 const U wanted=i==0?0x71001000u:i==final_index?0x72002000u:(i==1||i==3)?0x4203FA8Fu:i==2?0x42040C56u:0x4203D838u;
 check(call.instruction==site&&target==wanted,"remaining direct IDs or current indirect values match literal selected-route sites");
 const U size=(i==0||i==final_index)?6u:5u;
 U pre=i==0?c.S-8:i==1?c.S-16:(i==2||i==3)?c.S-20:i==4?c.B3+4:c.redirect?0x11A00Cu:c.S-12;
 if(c.bypass&&i==2)pre=c.S-12;
 check(call.pre_call_esp==pre&&call.entry_esp==pre-4&&call.return_eip==site+size&&context_word(context,call.entry_esp)==site+size,"remaining CALL exact geometry and return word");
 const W ordinal=c.getter_call.phase.ordinal+(c.bypass?i+1:i<4?i+1:i+4);check(call.phase.ordinal==ordinal,"selected route retains source-only gap and two actual field lower phases");
 c.actual_sites.push_back(site);c.actual_ordinals.insert(call.phase.ordinal);
 if(i==1)check(context_word(context,call.entry_esp+4)==0xFFFFFFFF&&context_word(context,call.entry_esp+8)==0xFFFFFFFF,"first current-global outgoing packet");
 if(!c.bypass&&i==2)check(context_word(context,call.entry_esp+4)==1&&context_word(context,call.entry_esp+8)==0x364,"physical allocation words are literal1/364");
 if(!c.bypass&&i==3)check(context_word(context,call.entry_esp+4)==0x12340004&&context_word(context,call.entry_esp+8)==Alloc,"actual D82 sees allocation value before replacing current ESI");
 if(!c.bypass&&i==4){check(context_word(context,call.entry_esp+4)==0,"DCAF packet starts with actual newly pushed zero");if(!c.redirect)check(context_word(context,call.entry_esp+8)==Obj&&context_word(context,call.entry_esp+12)==0x4252870C,"older field arguments survive until later parent ADDC");}
 if(i==final_index){check(context_word(context,call.entry_esp+4)==Handle&&context.entry_gp.read_register(R::Esi)==SavedSI,"final actual indirect packet has source-restored ESI and saved token");check(context.entry_gp.read_register(R::Ebx)==(c.bypass?0u:AfterAF),"parent MOV samples current D838-return ESI before independent final EBX overwrite");}
 Phase out{};out.identity=call.phase;out.gp={{R::Edi,Handle}};

 if(i==0)out.gp.insert({{R::Esp,c.S-8},{R::Eax,Handle},{R::Esi,SavedSI},{R::Ebx,0xBAD00001}});
 else if(i==1)out.gp.insert({{R::Esp,c.S-8},{R::Eax,c.bypass?0u:1u},{R::Esi,SavedSI},{R::Ebx,0xBAD00003}});
 else if(!c.bypass&&i==2)out.gp.insert({{R::Esp,c.S-20},{R::Eax,Alloc},{R::Esi,SavedSI},{R::Ebx,0xBAD00004}});
 else if(!c.bypass&&i==3){out.gp.insert({{R::Esp,c.S-12},{R::Eax,1},{R::Esi,Obj},{R::Ebx,Obj},{R::Ebp,ReachedBP},{R::Edx,c.S-16}});c.fields_call={{call.phase.invocation,call.phase.ordinal+1},0x4203DCA8,0x4203DCAD,c.S-20,c.S-24};}
 else if(!c.bypass&&i==4){out.gp.insert({{R::Esp,c.redirect?0x11A000u:c.S-24},{R::Eax,0},{R::Esi,AfterAF},{R::Ebx,0xBAD00007}});if(c.redirect)c.memory.put(0x11A00C,SavedSI);}
 else if(i==final_index){out.gp.insert({{R::Esp,c.redirect?0x11C000u:c.S-8},{R::Eax,0xDEAD1234},{R::Esi,0xEEEE1111},{R::Ebx,c.raw}});
 if(c.redirect){c.memory.put(0x11C000,SavedDI);c.memory.put(0x11C004,SavedBX);c.memory.put(0x11C008,c.getter_call.return_eip);
 if(c.entry!=Entry::Getter){const U ret=c.entry==Entry::Setter?(c.type==1?0x4202727Eu:0x42027271u):c.entered.return_eip;c.memory.put(0x11C00C,ret);}
 if(c.entry==Entry::Setter){c.memory.put(0x11C010,OldBP);c.memory.put(0x11C014,c.entered.return_eip);}}}
 out.fp[field_id(cw)]=bytes(i==final_index?0x0B7Fu:0x027Fu,2);
 if(c.on_remaining)c.on_remaining(i,context,out);out.cells=c.memory.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(out));
}
void Fields::unresolved_direct_call(FieldsDirect id,const Context& context){
 const U i=c.field_next++;check(!c.bypass&&i<2,"unreached field route is binding-lazy");const auto& call=context.native.call;const U site=i?0x4203DE93u:0x4203DE6Au;
 check(U(id)==(i?0x4203DFB9u:0x4203DF67u)&&call.instruction==site&&call.return_eip==site+5,"two actual field lower identities remain distinct");
 const U pre=i?c.SP2-12:c.F-0x20;check(call.pre_call_esp==pre&&call.entry_esp==pre-4&&context_word(context,call.entry_esp)==site+5,"field CALL geometry and actual return publication");
 check(call.phase.ordinal==c.fields_call.phase.ordinal+i+1,"actual field lower phases skip source-only child registration");
 c.actual_sites.push_back(site);c.actual_ordinals.insert(call.phase.ordinal);c.field_phases[i]=call.phase;
 const U frame=i?c.B2:c.F;const std::array<U,3> ptr=i?std::array<U,3>{frame-0x10,frame-0xC,frame-0x14}:std::array<U,3>{frame-0x14,frame-0x10,frame-8};
 for(U n=0;n<3;++n)check(context_word(context,call.entry_esp+4+4*n)==ptr[n],"physical field pointer cells preserve literal order");
 check(context.entry_gp.read_register(R::Eax)==ptr[0]&&context.entry_gp.read_register(R::Ecx)==frame-1,"field lower EAX/ECX point to actual record and sparse guard");
 if(i==0)check(context_word(context,frame-0x14)==5&&context_word(context,frame-0x10)==frame+8&&context_word(context,frame-8)==5,"first field record values are5/formal0-address/5");
 else check(context_word(context,frame-0x14)==4&&context_word(context,frame-0x10)==4&&context_word(context,frame-0xC)==frame+8&&context_word(context,frame-8)==frame+12,"second record uses current B2 and both formal-cell addresses");
 Phase out{};out.identity=call.phase;if(i==0)out.gp={{R::Ebp,c.B2},{R::Esp,c.SP2}};else{out.gp={{R::Ebp,c.B3}};if(c.redirect){c.memory.put(c.B3,ReachedBP);c.memory.put(c.B3+4,0x4203DCAD);}}
 out.fp[field_id(cw)]=bytes(0x027F,2);if(c.on_fields)c.on_fields(i,context,out);out.cells=c.memory.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(out));
}
void observe(U body,U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).at(body).insert(pc);if(active_trace)active_trace(body,pc);}

void positive(){
 const std::array<std::tuple<Entry,U,U,bool>,7> anchors{{{Entry::Getter,1,Raw,false},{Entry::Resolver,1,0,false},{Entry::Setter,1,Raw,false},{Entry::Setter,2,Raw,false},{Entry::Setter,3,0xFFFFFFF0,false},{Entry::Setter,4,Raw,false},{Entry::Getter,1,Raw,true}}};
 for(const auto& [entry,type,result,bypass]:anchors)for(bool observed:{false,true}){Case c(entry,type,result,0,bypass);c.enter();c.run(observed);c.final();if(observed)++normal_observer;else ++normal_actual;}
 std::set<U> residues;for(U n=0;n<16;++n){Case c(Entry::Setter,1,Raw,n);c.enter();residues.insert(c.entered.entry_esp&15);c.run(false);c.final();++normal_actual;}
 check(residues==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"one positive source chain covers all16 actual entry residues");
 for(bool observed:{false,true}){Case c(Entry::Setter,2,Raw,0,false,true);c.enter();c.run(observed);c.final();if(observed)++normal_observer;else ++normal_actual;}
}
void failures_and_captures(){constructed=true;
 {Case c(Entry::Setter);c.on_remaining=[&](U i,const Context&,Phase& out){if(i==3)out.gp.erase(R::Ebp);};c.enter();rejected([&]{c.run(true);},"missing current D82 EBP fails at actual field PUSH without retry");check(c.remaining_next==4&&c.field_next==0&&c.last_pc==0x4203DE03&&c.memory.peek(c.slot)==0xAABBCCDD,"missing field input stops at reached prefix without publication");check(c.cpu.primitive_context(c.fields_call).call.phase==c.fields_call.phase&&c.flags.read(0)==0,"source failure keeps actual child current and conditions live");}
 for(U failed:{0u,1u}){Case c(Entry::Setter,2);c.on_fields=[&](U i,const Context&,Phase&){if(i==failed){c.memory.put(0x120000,0xBADC0FFE);throw UnsupportedCandidateNativeAbiPath("explicit lower failure");}};c.enter();rejected([&]{c.run(true);},"actual early/late field lower failure propagates through source parents");check(c.remaining_next==4&&c.field_next==failed+1&&c.memory.peek(c.slot)==0xAABBCCDD&&c.memory.peek(0x120000)==0xBADC0FFE,"lower failure retains backing prefix and performs no getter retry/store");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"lower throw poisons CPU");rejected([&]{(void)c.fp.read_field(cw,0,2);},"lower throw poisons FP");rejected([&]{(void)c.flags.read(0);},"lower throw poisons conditions");}
 {Case c(Entry::Setter);c.memory.fail_site=0x4203DE11;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"field DWORD write prefix fails before its lower joints");check(c.remaining_next==4&&c.field_next==0&&c.memory.peek(Obj+0x18)==0xAABB0001&&c.memory.peek(c.slot)==0xAABBCCDD,"field write retains completed bytes and genuine suffix without upper publication");check(c.cpu.primitive_context(c.fields_call).call.phase==c.fields_call.phase&&c.flags.read(0)==0,"outside-joint field failure stays live with no wrapper poison");}

 {Case c;c.inputs.gp_action=[&](CandidateNativeCallPhase phase,R reg){if(phase.ordinal==c.getter_call.phase.ordinal+4&&reg==R::Edx){c.cpu.define_register(R::Esp,0x120040);c.cpu.define_register(R::Esi,0xBAD01234);}};
 c.on_row=[&](U body,U pc){if(body==1&&pc==0x4203DCA7){c.cpu.reg(R::Esp)=c.cpu.reg(R::Edx);c.cpu.reg(R::Esi)=c.cpu.reg(R::Ebx);}if(body==1&&pc==0x4203DCA8)throw Stop{};};c.enter();bool hit=false;try{c.run(true);}catch(const Stop&){hit=true;}
 check(hit&&c.remaining_next==4&&c.field_next==0,"captured PUSH anchor stops before actual child CALL");check(c.memory.peek(c.S-20)==Obj&&c.cpu.reg(R::Esp).read()==c.S-20&&c.cpu.reg(R::Esi).read()==0xBAD01234&&!c.memory.cells.contains(0x12003C),"integrated PUSH uses row-entry SP/value descriptors and preserves callback mutation");}
 constructed=false;
}
void coverage(){
 const std::set<U> upper{0x42026FB4,0x42026FB9,0x42026FBB,0x42026FBD,0x42026FC2,0x42026FC3,0x42026FC6,0x42027255,0x42027257,0x42027258,0x4202725A,0x4202725D,0x42027260,0x42027262,0x42027265,0x42027267,0x4202726A,0x4202726C,0x42027271,0x42027277,0x42027278,0x42027279,0x4202727E,0x42027284,0x42027285};
 const std::set<U> getter{0x4203DC15,0x4203DC17,0x4203DC18,0x4203DC19,0x4203DC1F,0x4203DC21,0x4203DC26,0x4203DC29,0x4203DC45,0x4203DC47,0x4203DC48,0x4203DC4D,0x4203DC4F,0x4203DC51,0x4203DC53,0x4203DC55,0x4203DC56,0x4203DC5B,0x4203DC5D,0x4203DC62,0x4203DC64,0x4203DC65,0x4203DC66,0x4203DC68,0x4203DC7B,0x4203DC7C,0x4203DC82,0x4203DC87,0x4203DC89,0x4203DCA2,0x4203DCA7,0x4203DCA8,0x4203DCAD,0x4203DCAF,0x4203DCB4,0x4203DCB7,0x4203DCB9,0x4203DCBA,0x4203DCBB,0x4203DCC1,0x4203DCC2,0x4203DCC4,0x4203DCC5};
 const std::set<U> fields{
    0x4203DE01,0x4203DE03,0x4203DE04,0x4203DE06,0x4203DE09,0x4203DE0C,0x4203DE0E,0x4203DE0F,0x4203DE11,0x4203DE14,0x4203DE17,0x4203DE1D,0x4203DE20,0x4203DE26,0x4203DE29,0x4203DE2A,0x4203DE2C,0x4203DE33,0x4203DE36,0x4203DE3A,0x4203DE3D,0x4203DE44,0x4203DE47,0x4203DE4A,0x4203DE51,0x4203DE54,0x4203DE57,0x4203DE58,0x4203DE5B,0x4203DE5E,0x4203DE61,0x4203DE62,0x4203DE65,0x4203DE66,0x4203DE69,0x4203DE6A,0x4203DE6F,0x4203DE72,0x4203DE75,0x4203DE78,0x4203DE7A,0x4203DE7D,0x4203DE80,0x4203DE81,0x4203DE84,0x4203DE87,0x4203DE8A,0x4203DE8B,0x4203DE8E,0x4203DE8F,0x4203DE92,0x4203DE93,0x4203DE98,0x4203DE99};

 const std::array<std::set<U>,3> expected{upper,getter,fields};const std::array<const char*,3> names{"upper","getter","fields"};
 for(U body=0;body<3;++body){check(positive_rows[body]==expected[body],"separate positive observer set matches literal selected paths");check(std::includes(expected[body].begin(),expected[body].end(),constructed_rows[body].begin(),constructed_rows[body].end()),"constructed prefixes remain overlapping selected source rows");
 std::ofstream a(std::string("adoption-")+names[body]+"-positive-coverage.txt"),b(std::string("adoption-")+names[body]+"-constructed-coverage.txt");check(bool(a)&&bool(b),"both per-body row streams open");for(U pc:positive_rows[body])a<<std::hex<<pc<<'\n';for(U pc:constructed_rows[body])b<<std::hex<<pc<<'\n';a.flush();b.flush();check(bool(a)&&bool(b),"both per-body row streams flush");}
}
} // namespace adoption_test
int main(){using namespace adoption_test;try{stage="positive source chain";positive();stage="failures and captured operands";failures_and_captures();stage="separate observer sets";coverage();std::cout<<"Getter-fields adoption: "<<checks<<" checks passed; actual anchors "<<normal_actual<<" / observer anchors "<<normal_observer<<"; upper"<<positive_rows[0].size()<<" getter"<<positive_rows[1].size()<<" fields"<<positive_rows[2].size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Adoption "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
