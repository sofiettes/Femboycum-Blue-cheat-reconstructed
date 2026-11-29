#include "fc/runtime_math_context_getter_native.hpp"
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
namespace getter_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using K=CandidateNativeFpFieldKey;using F=CandidateNativeFpField;
using Context=CandidateNativeMathReporterContext;using Direct=RuntimeMathContextGetterNativeEvidenceCallee;
using Bytes=std::vector<std::uint8_t>;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0};
constexpr U G=0x424AE0D0u,T0=0x421B8DE8u,T1=0x421B8F50u,Handle=0x12345678u,Alloc=0x30000000u,AfterAF=0x30000080u,SavedSI=0x55667788u;
constexpr U SavedBX=0x11223344u,SavedDI=0x8899AABBu,All=0x8D5u,Logical=0x8C5u;
std::size_t checks{};const char* stage="not executed";bool constructed=false;
std::set<U> positive_rows,constructed_rows;std::function<void(U)> active_trace;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct FlagBits {U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& state){FlagBits b{};for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{b.value|=state.read(bit);b.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return b;}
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
    std::function<void(R)> gp_action;
    Phase& phase(CandidateNativeCallPhase p){if(!phases.contains(p.ordinal)||phases.at(p.ordinal).identity!=p)throw UnsupportedCandidateNativeAbiPath("wrong captured phase");return phases.at(p.ordinal);}
    U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p.ordinal,r});auto& values=phase(p).gp;if(gp_action)gp_action(r);if(!values.contains(r))throw UnsupportedCandidateNativeAbiPath("unavailable returned GP");return values.at(r);}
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

// Every row below is a literal captured call record, not a generic callee ABI.
// pre/after are signed offsets from this authored entry's S=entryESP. words
// means source-written adjacent stack data, not an asserted callee signature.
struct Call {U site,target,size;int pre,after;U eax,esi,ebx;std::vector<U> words;};
struct Plan {std::vector<U> globals;std::vector<Call> calls;U before_final,final_result;FlagBits before_flags;};
Call I(U site,U target,int pre,int after,U eax,U esi,U ebx,std::vector<U> words={}){return {site,target,6,pre,after,eax,esi,ebx,std::move(words)};}
Call D(U site,U target,int pre,int after,U eax,U esi,U ebx,std::vector<U> words={}){return {site,target,5,pre,after,eax,esi,ebx,std::move(words)};}
Plan plan(U mode){
    Plan p{};p.calls.push_back(I(0x4203DC19,0x71001000,-8,-8,Handle,SavedSI,0xBAD00001));
    switch(mode){
    case 0:p.globals={5};p.calls.push_back(D(0x4203DC2C,0x4203FA50,-12,-8,0xFFFFFFFF,SavedSI,0xBAD00002,{5}));p.before_final=0;p.before_flags={Logical,0x44};break;
    case 1:p.globals={5};p.calls.push_back(D(0x4203DC2C,0x4203FA50,-12,-8,0x80000000,SavedSI,0xBAD00002,{5}));p.before_final=0x80000000;p.before_flags={Logical,0x84};break;
    case 2:p.globals={0xFFFFFFFF};p.calls.push_back(D(0x4203DC48,0x4203FA8F,-16,-8,0,SavedSI,0xBAD00003,{0xFFFFFFFF,0xFFFFFFFF}));p.before_final=0;p.before_flags={Logical,0x44};break;
    case 3:p.globals={5,6,7};
        p.calls.push_back(D(0x4203DC2C,0x4203FA50,-12,-8,0,SavedSI,0xBAD00002,{5}));
        p.calls.push_back(D(0x4203DC48,0x4203FA8F,-16,-8,1,SavedSI,0xBAD00003,{6,0xFFFFFFFF}));
        p.calls.push_back(D(0x4203DC5D,0x42040C56,-20,-20,0,SavedSI,0xBAD00004,{1,0x364}));
        p.calls.push_back(D(0x4203DC73,0x4203FA8F,-20,-12,0,0,0,{7,0}));
        p.calls.push_back(D(0x4203DC9A,0x4203D838,-16,-16,0,0,0,{0}));p.before_final=0;p.before_flags={};break;
    case 4:p.globals={0xFFFFFFFF,0x12340002,0x12340003};
        p.calls.push_back(D(0x4203DC48,0x4203FA8F,-16,-8,1,SavedSI,0xBAD00003,{0xFFFFFFFF,0xFFFFFFFF}));
        p.calls.push_back(D(0x4203DC5D,0x42040C56,-20,-20,Alloc,SavedSI,0xBAD00004,{1,0x364}));
        p.calls.push_back(D(0x4203DC82,0x4203FA8F,-20,-12,0,Alloc,0xBAD00005,{0x12340002,Alloc}));
        p.calls.push_back(D(0x4203DC94,0x4203FA8F,-20,-12,0,Alloc,0,{0x12340003,0}));
        p.calls.push_back(D(0x4203DC9A,0x4203D838,-16,-16,0,Alloc,0,{Alloc}));p.before_final=0;p.before_flags={};break;
    case 5:p.globals={0xFFFFFFFF,0x12340004};
        p.calls.push_back(D(0x4203DC48,0x4203FA8F,-16,-8,1,SavedSI,0xBAD00003,{0xFFFFFFFF,0xFFFFFFFF}));
        p.calls.push_back(D(0x4203DC5D,0x42040C56,-20,-20,Alloc,SavedSI,0xBAD00004,{1,0x364}));
        p.calls.push_back(D(0x4203DC82,0x4203FA8F,-20,-12,1,Alloc,0xBAD00005,{0x12340004,Alloc}));
        p.calls.push_back(D(0x4203DCA8,0x4203DE01,-20,-20,0,Alloc,0xBAD00006,{Alloc,0x4252870C}));
        p.calls.push_back(D(0x4203DCAF,0x4203D838,-24,-24,0,AfterAF,0xBAD00007,{0,Alloc,0x4252870C}));p.before_final=AfterAF;p.before_flags={All,0x10};break;
    default:throw std::runtime_error("invalid authored plan");
    }
    p.final_result=0xF0000001u+mode;
    p.calls.push_back(I(0x4203DCBB,0x72002000,-12,-8,0xDEAD1234,0xEEEE1111,p.final_result,{Handle}));return p;
}
struct Case;
struct Bindings final:RuntimeMathContextGetterNativeUnresolvedCallBindings {
    Case& c;explicit Bindings(Case& c):c(c){};
    void unresolved_direct_call(Direct,const Context&)override;
    void unresolved_indirect_call(U,const Context&)override;
    void capture(U,bool,const Context&);
};
struct Case {
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Bindings bindings;
    U mode,pre,S,next{},last_pc{},expected_stack,expected_bx=SavedBX,expected_di=SavedDI;Plan p;CandidateNativeCallBoundary entered{};
    std::function<void(U)> on_row;std::function<void(const Call&,const Context&,Phase&)> on_call;
    Case(U which=0,U residue=0):cpu(memory,{0xE0000,0x130000,"authored complete current caller frames"},inputs,9315),fp(inputs,9315),flags(9315),bindings(*this),mode(which),pre(0x100004+residue),S(pre-4),expected_stack(pre),p(plan(which)){
        memory.globals=p.globals;for(U at=S-64;at<pre;++at)memory.cells[at]=0xA5;
        cpu.define_register(R::Esp,pre);cpu.define_register(R::Ebx,SavedBX);cpu.define_register(R::Edi,SavedDI);
    }
    void enter(){entered=cpu.begin_call(0x42026FB4,5);memory.events.clear();}
    void run(bool traced);
    void final(){
        check(next==p.calls.size(),"exact literal unresolved call sequence completed");
        check(cpu.reg(R::Esp).read()==expected_stack&&cpu.reg(R::Ebx).read()==expected_bx&&cpu.reg(R::Edi).read()==expected_di,"caller physical POP EDI/EBX and plainRET use supplied current stack");
        check(cpu.reg(R::Eax).read()==p.final_result,"MOV EAX uses current EBX supplied after final opaque call, not earlier result");
        check(cpu.reg(R::Esi).read()==0xEEEE1111,"last unresolved call's actual ESI effects survive no invented ABI preservation");
        check(flags_of(flags)==FlagBits{},"last opaque conditions remain unknown through MOV/POP/RET");
        check(memory.global_count==p.globals.size(),"current global is freshly acquired at every reached selected site");
        check(inputs.entry_fp==0&&inputs.fp_queries.empty()&&inputs.fs==0,"caller marshaling performs no unused FP/FS queries");
        for(const auto& e:memory.events)check(e.count==4,"all source/phase stack and data accesses have exact DWORD width");
    }
};
U context_word(const Context& c,U at){const auto b=c.native.storage.read_bytes(at,4);U v=0;for(U n=0;n<4;++n)v|=U(b[n])<<(8*n);return v;}
void Bindings::unresolved_direct_call(Direct id,const Context& context){capture(U(id),true,context);}
void Bindings::unresolved_indirect_call(U target,const Context& context){capture(target,false,context);}
void Bindings::capture(U target,bool direct,const Context& context){
    check(c.next<c.p.calls.size(),"no unplanned unresolved call");const auto row=c.p.calls.at(c.next++);const auto& call=context.native.call;
    check(target==row.target&&direct==(row.size==5),"direct evidence IDs stay distinct from current indirect target data");
    check(call.instruction==row.site&&call.return_eip==row.site+row.size&&call.pre_call_esp==c.S+U(row.pre)&&call.entry_esp==call.pre_call_esp-4,"each exact CALL size and physical frame matches literal packet");
    check(context_word(context,call.entry_esp)==row.site+row.size,"actual return word precedes unresolved capture");
    for(U n=0;n<row.words.size();++n)check(context_word(context,call.entry_esp+4+4*n)==row.words[n],"adjacent source-written outgoing words match literal records without ABI inference");
    if(row.site!=0x4203DC19)check(context.entry_gp.read_register(R::Edi)==Handle,"own MOV EDI,EAX and supplied intermediate current EDI reach later call entries");
    if(row.site==0x4203DCBB){check(context.entry_gp.read_register(R::Ebx)==c.p.before_final,"source computed/filter/current ESI result precedes final unresolved EBX overwrite");check(context.entry_gp.read_register(R::Esi)==SavedSI,"selected earlier saved-ESI restoration reaches final call entry");}
    Phase result{};result.identity=call.phase;result.gp={{R::Esp,c.S+U(row.after)},{R::Eax,row.eax},{R::Esi,row.esi},{R::Ebx,row.ebx},{R::Edi,row.site==0x4203DC19?0xDEAD0001u:Handle}};
    result.fp[field_id(cw)]=bytes(row.site==0x4203DCBB?0x0B7Fu:0x027Fu,2);result.fp[field_id(sw)]=bytes(0x2800,2);
    if(c.on_call)c.on_call(row,context,result);result.cells=c.memory.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(result));
}
void trace(U pc){(constructed?constructed_rows:positive_rows).insert(pc);if(active_trace)active_trace(pc);}
}
namespace fc {void getter_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathContextGetterNativeUnresolvedCallBindings&);}
#define FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE(pc,cpu,fp,flags) (::getter_test::trace(pc))
#define resolve_runtime_math_context_4203dc15_ordinary getter_traced
#include "runtime_math_context_getter_native.cpp"
#undef resolve_runtime_math_context_4203dc15_ordinary
#undef FC_RUNTIME_MATH_CONTEXT_GETTER_TRACE
namespace getter_test {
void Case::run(bool traced){active_trace=[&](U pc){last_pc=memory.site=pc;if(on_row)on_row(pc);};try{if(traced)fc::getter_traced(entered,cpu,fp,flags,bindings);else fc::resolve_runtime_math_context_4203dc15_ordinary(entered,cpu,fp,flags,bindings);}catch(...){active_trace={};throw;}active_trace={};}
void literal_branches(){
    for(U mode=0;mode<6;++mode)for(bool observed:{false,true}){Case c(mode);c.on_row=[&](U pc){
        if(pc==0x4203DC3A)check(flags_of(c.flags)==(mode==0?FlagBits{All,0x44}:FlagBits{All,0x15}),"NEG flag literals for wrappedzero/80000001 input");
        if(pc==0x4203DC3C)check(flags_of(c.flags)==(mode==0?FlagBits{All,0x44}:FlagBits{All,0x95}),"SBB-self uses source NEG carry, no opaque EFLAGS input");
        if(pc==0x4203DCBA)check(flags_of(c.flags)==c.p.before_flags,"local flags before final call: TEST/logical, opaque unknown or exact ADD-ESP flags");
        if(pc==0x4203DCB7)check(flags_of(c.flags)==FlagBits{All,0x10},"ordinary ADD ESP,C sets literal AF for authored current stack");};
        c.enter();c.run(observed);c.final();}
    {Case c(2,7);c.enter();c.run(false);c.final();}
}
void targets_current_fp_and_frames(){constructed=true;
    for(U which=0;which<2;++which){Case c(0);const U slot=which?T1:T0,site=which?0x4203DCBBu:0x4203DC19u;
        c.memory.before_read=[&](U at){if(at==slot)c.cpu.define_register(R::Esp,c.S+0x200);};
        c.memory.before_write=[&](U){if(c.memory.site==site)c.memory.targets[which]=0xBAD0BAD0;};
        c.enter();c.run(true);c.final();check(c.memory.targets[which]==0xBAD0BAD0,"both checked indirect targets are captured before CALL return store callback");}
    {Case c(3);c.memory.before_read=[&](U at){if(at==G&&c.memory.global_count==3)c.cpu.define_register(R::Esp,c.S+0x200);};c.enter();c.run(true);c.final();}
    {Case c(5);const U relocated=c.S+0x1000;c.expected_stack=relocated+12;c.expected_bx=0xFEED0200;c.expected_di=0xFEED0100;
        c.on_call=[&](const Call& row,const Context&,Phase& out){if(row.site==0x4203DCBB){out.gp[R::Esp]=relocated;c.memory.put(relocated,c.expected_di);c.memory.put(relocated+4,c.expected_bx);c.memory.put(relocated+8,c.entered.return_eip);}};
        c.enter();c.run(true);c.final();check(c.memory.peek(c.S)==c.entered.return_eip,"redirected return uses actual supplied alternate frame without consuming old physical cell");}
    {Case c(5);c.on_call=[&](const Call& row,const Context& context,Phase&){if(row.site==0x4203DCBB){check(number(context.entry_fp.read_field(cw,0,2))==0x027F,"final entry FP resolves exact immediately previous call packet");c.flags.apply({All,0x895,0});}};
        c.enter();c.run(true);check(c.inputs.fp_queries.size()==1,"only explicitly requested final entry field was acquired");check(number(c.fp.read_field(cw,0,2))==0x0B7F&&number(c.fp.read_field(sw,0,2))==0x2800,"final FP controls/status remain supplied last-phase data, no numeric backend");check(flags_of(c.flags)==FlagBits{},"opaque completion discards callback-local conditions as declared");}
    constructed=false;
}
void bounded_failures(){constructed=true;
    for(Bad kind:{Bad::Short,Bad::Long}){Case c;c.memory.bad_token=T0;c.memory.bad=kind;c.enter();rejected([&]{c.run(true);},"initial indirect target requires exact checked DWORD");check(c.next==0&&c.cpu.reg(R::Esp).read()==c.S-8,"bad target has only two saved-register PUSHes, no CALL store/joint");}
    {Case c(3);c.memory.bad_token=G;c.memory.bad_global_occurrence=2;c.memory.bad=Bad::Throw;c.enter();rejected([&]{c.run(true);},"fresh later global reload is not satisfied from old captured index");check(c.next==2&&c.last_pc==0x4203DC40&&c.cpu.reg(R::Esp).read()==c.S-8,"failed global reload retains exact first-two-call prefix and returned current stack");}
    for(U site:{0x4203DC19u,0x4203DC6Du})for(U prefix=0;prefix<4;++prefix){Case c(site==0x4203DC6D?3u:0u);c.enter();c.memory.fail_site=site;c.memory.prefix=prefix;
        rejected([&]{c.run(true);},"representative CALL/global-PUSH checked store retains each byte prefix");
        const U at=site==0x4203DC19?c.S-12:c.S-20,value=site==0x4203DC19?0x4203DC1Fu:7u;
        // The later outgoing cell previously held literal1 at the allocation
        // call; preserve that genuine old suffix rather than zero padding.
        const auto expected=bytes(value),old=bytes(site==0x4203DC19?0xA5A5A5A5u:1u);
        for(U n=0;n<4;++n)check(c.memory.cells.at(at+n)==(n<prefix?expected[n]:old[n]),"completed prefix and prior real suffix are preserved");
        check(c.cpu.reg(R::Esp).read()==at+4&&c.next==(site==0x4203DC19?0u:4u),"failed publication advances neither SP nor next unresolved call");}
    for(U failed_site:{0x4203DC19u,0x4203DCBBu}){Case c;c.on_call=[&](const Call& row,const Context&,Phase&){if(row.site==failed_site){c.memory.put(0x120000,0xBADC0FFE);throw UnsupportedCandidateNativeAbiPath("authored unresolved callee failure");}};c.enter();rejected([&]{c.run(true);},"unresolved callee failure does not guess continuation");check(c.memory.peek(0x120000)==0xBADC0FFE,"callee failure retains completed backing write");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"callee failure poisons CPU");rejected([&]{(void)c.fp.read_field(cw,0,2);},"callee failure poisons FP");rejected([&]{(void)c.flags.read(0);},"callee failure poisons conditions");}
    {Case c;c.on_call=[&](const Call& row,const Context&,Phase& out){if(row.site==0x4203DCBB)out.gp.erase(R::Ebx);};c.enter();c.run(true);check(c.cpu.reg(R::Esp).read()==c.pre,"metadata-only MOV EAX,EBX and realRET do not force unavailable returned EBX");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"returned EAX requires genuine late captured EBX when consumed");}
    {Case c;c.enter();auto foreign=c.entered;foreign.phase.invocation^=1;rejected([&]{fc::resolve_runtime_math_context_4203dc15_ordinary(foreign,c.cpu,c.fp,c.flags,c.bindings);},"foreign source entry rejects before initial saves");check(c.memory.events.empty(),"foreign entry consumes no data");}
    constructed=false;
}
void coverage(){const std::set<U> expected{
0x4203DC15u,0x4203DC17u,0x4203DC18u,0x4203DC19u,0x4203DC1Fu,0x4203DC21u,0x4203DC26u,0x4203DC29u,0x4203DC2Bu,0x4203DC2Cu,0x4203DC31u,0x4203DC33u,0x4203DC35u,0x4203DC38u,0x4203DC3Au,0x4203DC3Cu,0x4203DC3Eu,0x4203DC40u,0x4203DC45u,0x4203DC47u,0x4203DC48u,0x4203DC4Du,0x4203DC4Fu,0x4203DC51u,0x4203DC53u,0x4203DC55u,0x4203DC56u,0x4203DC5Bu,0x4203DC5Du,0x4203DC62u,0x4203DC64u,0x4203DC65u,0x4203DC66u,0x4203DC68u,0x4203DC6Au,0x4203DC6Cu,0x4203DC6Du,0x4203DC73u,0x4203DC78u,0x4203DC79u,0x4203DC7Bu,0x4203DC7Cu,0x4203DC82u,0x4203DC87u,0x4203DC89u,0x4203DC8Bu,0x4203DC8Du,0x4203DC8Eu,0x4203DC94u,0x4203DC99u,0x4203DC9Au,0x4203DC9Fu,0x4203DCA0u,0x4203DCA2u,0x4203DCA7u,0x4203DCA8u,0x4203DCADu,0x4203DCAFu,0x4203DCB4u,0x4203DCB7u,0x4203DCB9u,0x4203DCBAu,0x4203DCBBu,0x4203DCC1u,0x4203DCC2u,0x4203DCC4u,0x4203DCC5u};check(positive_rows==expected,"conditional caller scenarios cover exact67 selected row IDs");check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed boundaries add no unselected source row");
    std::ofstream a("context-getter-positive-coverage.txt"),b("context-getter-constructed-coverage.txt");check(bool(a)&&bool(b),"coverage export streams opened");for(U pc:positive_rows)a<<std::hex<<pc<<'\n';for(U pc:constructed_rows)b<<std::hex<<pc<<'\n';a.flush();b.flush();check(bool(a)&&bool(b),"both coverage exports written successfully");}
}
int main(){using namespace getter_test;try{stage="literal conditional caller routes";literal_branches();stage="current targets/frames/FP";targets_current_fp_and_frames();stage="bounded failure prefixes";bounded_failures();stage="coverage";coverage();std::cout<<"Context-getter caller: "<<checks<<" checks passed; conditional rows "<<positive_rows.size()<<" / constructed "<<constructed_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Context-getter "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
