#include "fc/runtime_math_error_slot_native.hpp"
#include "fc/runtime_math_context_getter_native.hpp"
#include "runtime_math_error_slot_context_join_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <vector>

// Required-source join only. There is no constructed legacy whole-getter
// callback object. Lower callee packets are data at their actual joints;
// algorithms, SDK identities and cleanup ABIs remain unresolved.
namespace join_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using Context=CandidateNativeMathReporterContext;using Bytes=std::vector<std::uint8_t>;
constexpr U All=0x8D5,Logical=0x8C5,G=0x424AE0D0,T0=0x421B8DE8,T1=0x421B8F50;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0};
std::size_t checks{},normal_actual{},normal_observer{};const char* stage="unexecuted";bool constructed=false;
std::set<U> positive_slot,positive_getter,constructed_slot,constructed_getter;
std::function<void(bool,U)> active_observer;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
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


struct Case;
struct Lower final:RuntimeMathContextGetterNativeUnresolvedCallBindings {
    Case& c;explicit Lower(Case& value):c(value){}
    void unresolved_direct_call(RuntimeMathContextGetterNativeEvidenceCallee,const Context&)override;
    void unresolved_indirect_call(U,const Context&)override;
    void capture(U,bool,const Context&);
};
struct Case {
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
    RuntimeMathErrorSlotSourceNativeComponents components;
    bool setter;U type,raw,slot,pre=0x100004,S=0x100000,resolver_entry,getter_entry,current_resolver_sp,next{},last_slot{},last_getter{};
    U expected_sp=0x100004,expected_bx=0x11112222,expected_di=0x33334444,expected_bp=0x55556666;
    FlagBits expected_flags;CandidateNativeCallBoundary entered{};
    std::function<void(bool,U)> on_row;std::function<void(U,const Context&,Phase&)> on_lower;
    Case(bool parent=false,U value=0,U final_bx=0,U expected_slot=0x424ADF20,bool bx=true,bool di=true,U residue=0)
        :cpu(memory,{0xE0000,0x130000,"authored joined current physical frames"},inputs,9425),fp(inputs,9425),flags(9425),lower(*this),components{lower},setter(parent),type(value),raw(final_bx),slot(expected_slot),pre(0x100004u+residue),S(pre-4),resolver_entry(parent?S-8:S),getter_entry(resolver_entry-4),current_resolver_sp(resolver_entry),expected_sp(pre){
        memory.globals={0xFFFFFFFF};for(U at=S-128;at<pre;++at)memory.cells[at]=0xA5;
        if(setter)memory.put(pre,type);if(setter&&type>=1&&type<=3)memory.put(slot,0xAABBCCDD);
        cpu.define_register(R::Esp,pre);if(bx)cpu.define_register(R::Ebx,expected_bx);if(di)cpu.define_register(R::Edi,expected_di);if(setter)cpu.define_register(R::Ebp,expected_bp);
        expected_flags=setter&&(type<1||type>3)?FlagBits{All,0}:raw==0?FlagBits{Logical,0x44}:raw==0xFFFFFFF0u?FlagBits{All,0x45}:FlagBits{All,0};
    }
    bool joined()const{return !setter||(type>=1&&type<=3);}
    CandidateNativeCallBoundary resolver_call()const{
        if(!setter)return entered;const U site=type==1?0x42027279u:0x4202726Cu;
        return {{entered.phase.invocation,entered.phase.ordinal+1},site,site+5,S-4,S-8};
    }
    CandidateNativeCallBoundary getter_call()const{return {{entered.phase.invocation,entered.phase.ordinal+(setter?2u:1u)},0x42026FB4,0x42026FB9,resolver_entry,getter_entry};}
    void enter(){entered=cpu.begin_call(setter?0x4205151Au:0x69002500u,5);memory.events.clear();}
    void run(bool observer);
    void final(){
        check(cpu.reg(R::Esp).read()==expected_sp,"actual outer RET0 consumes current frame and leaves setter formal owned by parent");
        check(cpu.reg(R::Eax).read()==(joined()?slot:1u),"required source returns literal fallback/add10 pointer, or other-type SUB result");
        check(flags_of(flags)==(joined()?expected_flags:FlagBits{All,0}),"resolver TEST/ADD or lazy setter SUB owns final conditions");
        check(next==(joined()?3u:0u),"only three lower unresolved calls on selected joined path; no higher callback");
        if(joined()){check(cpu.reg(R::Ebx).read()==expected_bx&&cpu.reg(R::Edi).read()==expected_di,"getter closes using actual saved register cells");if(setter)check(cpu.reg(R::Ebp).read()==expected_bp,"setter restores actual current saved EBP cell");}
        if(setter&&joined())check(memory.peek(slot)==(type==1?0x21u:0x22u),"both setter source paths publish their actual literal DWORD at resolver EAX");
        if(!joined())check(memory.global_count==0,"nonmatching type does not enter or acquire any lower getter global");
        check(inputs.entry_fp==0&&inputs.fp_queries.empty()&&inputs.fs==0,"source join adds no FP/FS acquisition or fake outer opaque phase");
        for(const auto& e:memory.events)check(e.count==4,"joined CPU/data publications have exactDWORD width");
    }
};
U context_word(const Context& context,U at){const auto b=context.native.storage.read_bytes(at,4);U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(8*n);return value;}
void Lower::unresolved_direct_call(RuntimeMathContextGetterNativeEvidenceCallee target,const Context& context){capture(U(target),true,context);}
void Lower::unresolved_indirect_call(U target,const Context& context){capture(target,false,context);}
void Lower::capture(U target,bool direct,const Context& context){
    constexpr std::array<U,3> sites{0x4203DC19,0x4203DC48,0x4203DCBB};constexpr std::array<U,3> targets{0x71001000,0x4203FA8F,0x72002000};constexpr std::array<U,3> sizes{6,5,6};
    const U index=c.next++;check(index<3,"no unplanned lower call");const auto& call=context.native.call;const U base=c.getter_entry;
    check(call.instruction==sites[index]&&target==targets[index]&&direct==(index==1)&&call.return_eip==sites[index]+sizes[index],"only actual lower callsites/directIDs/current indirect values are supplied");
    const U pre=base-(index==1?16u:index==2?12u:8u);
    check(call.pre_call_esp==pre&&call.entry_esp==pre-4&&call.phase.ordinal==c.entered.phase.ordinal+(c.setter?3u:2u)+index,"nested source-only CALLs leave exact ordinal gaps before real joint phases");
    check(context_word(context,call.entry_esp)==call.return_eip,"lower boundary sees real exact-size CALL return word");
    check(c.memory.peek(base)==0x42026FB9&&c.memory.peek(c.resolver_entry)==(c.setter?(c.type==1?0x4202727Eu:0x42027271u):c.entered.return_eip),"getter and resolver source-owned return words retain actual parent continuations");
    if(index==0)check(context_word(context,base-4)==0x11112222&&context_word(context,base-8)==0x33334444,"lower prologue uses genuine incoming EBX and EDI, with no defaults");
    if(index==1)check(context_word(context,call.entry_esp+4)==0xFFFFFFFF&&context_word(context,call.entry_esp+8)==0xFFFFFFFF,"selected lower branch source-writes its two adjacent words");
    if(index==2)check(context_word(context,call.entry_esp+4)==0x12345678&&context.entry_gp.read_register(R::Ebx)==0,"last lower call sees source localzero before authored EBX replacement");
    Phase out{};out.identity=call.phase;out.gp={{R::Esp,base-8},{R::Eax,index==0?0x12345678u:index==2?0xDEAD1234u:0u},{R::Edi,index==0?0xBAD00001u:0x12345678u},{R::Ebx,index==2?c.raw:0xBAD00002u}};
    out.fp[field_id(cw)]=bytes(0x027F,2);out.fp[field_id(sw)]=bytes(0x2800,2);if(c.on_lower)c.on_lower(index,context,out);out.cells=c.memory.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(out));
}
void observe(bool getter,U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){
    (getter?(constructed?constructed_getter:positive_getter):(constructed?constructed_slot:positive_slot)).insert(pc);if(active_observer)active_observer(getter,pc);
}
void missing_inputs_and_failures(){constructed=true;
    for(bool absent_bx:{true,false}){Case c(true,1,0x30000000,0x30000010,!absent_bx,absent_bx);c.enter();rejected([&]{c.run(true);},"required lower prologue rejects missing EBX/EDI at actual PUSH without default or fallback");
        check(c.next==0&&c.last_getter==(absent_bx?0x4203DC17u:0x4203DC18u),"missing GP fails before first unresolved lower boundary");check(c.cpu.reg(R::Esp).read()==c.getter_entry-(absent_bx?0u:4u),"missing register retains exact completed source stack prefix");check(c.memory.peek(c.slot)==0xAABBCCDD,"missing lower input performs no setter store");}
    for(U failed:{0u,2u}){Case c(true,2,0x30000000,0x30000010);c.on_lower=[&](U index,const Context&,Phase&){if(index==failed){c.memory.put(0x120000,0xBADF00D);throw UnsupportedCandidateNativeAbiPath("authored lower unresolved call failure");}};c.enter();rejected([&]{c.run(true);},"lower failure propagates through both source calls with no legacy retry");check(c.next==failed+1&&c.memory.peek(c.slot)==0xAABBCCDD&&c.memory.peek(0x120000)==0xBADF00D,"lower failure preserves backing prefix and publishes no error code");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"lower throw coordinates CPU poison");rejected([&]{(void)c.fp.read_field(cw,0,2);},"lower throw coordinates FP poison");rejected([&]{(void)c.flags.read(0);},"lower throw coordinates condition poison");}
    {Case c(true,1,0,0x424ADF20);c.on_lower=[&](U index,const Context&,Phase& out){if(index==2)out.gp.erase(R::Ebx);};c.enter();rejected([&]{c.run(true);},"missing final-current EBX does not become zero or literal fallback");check(c.next==3&&c.last_slot==0x42026FB9&&c.cpu.reg(R::Esp).read()==c.resolver_entry,"missing returned data reaches actual resolver TEST after child owns RET");check(c.memory.peek(c.slot)==0xAABBCCDD,"missing last-phase input publishes no setter value");}
    for(U type:{1u,2u})for(U prefix=0;prefix<4;++prefix){Case c(true,type,0,0x424ADF20);c.enter();c.memory.fail_site=type==1?0x4202727Eu:0x42027271u;c.memory.prefix=prefix;
        rejected([&]{c.run(true);},"both joined setter stores reject at every checked byte prefix");
        const auto value=bytes(type==1?0x21u:0x22u),prior=bytes(0xAABBCCDDu);
        for(U n=0;n<4;++n)check(c.memory.cells.at(c.slot+n)==(n<prefix?value[n]:prior[n]),"failed setter store retains exact completed prefix and genuine old suffix");
        check(c.next==3&&c.cpu.reg(R::Esp).read()==c.S-4,"failed setter publication has no POP/RET after completed child source returns");
        check(flags_of(c.flags)==FlagBits{Logical,0x44},"failed source store retains resolver-owned conditions");
        check(number(c.fp.read_field(cw,0,2))==0x027F,"checked source failure outside joint keeps latest valid lower FP state");}
    constructed=false;
}
void aliases_and_current_frames(){constructed=true;
    {Case c(true,1,0x000FFFEC,0x000FFFFC);c.expected_bp=0x21;c.expected_flags={All,4};c.enter();c.run(true);c.final();check(c.memory.peek(c.S-4)==0x21,"error pointer may alias genuine saved EBP cell and actual POP observes store");}
    {Case c(true,2,0x000FFFF0,0x00100000);c.enter();rejected([&]{c.run(true);},"error store to actual parent return cell rejects changed RET continuation");check(c.memory.peek(c.S)==0x22&&c.cpu.reg(R::Esp).read()==c.S,"bad RET has completed caller store and POP but no guessed return close");}
    {Case c(true,3,0x30000000,0x30000010);const U relocated=0x110000;c.expected_sp=relocated+24;c.expected_di=0xAAAA0001;c.expected_bx=0xBBBB0002;c.expected_bp=0xCCCC0003;
        c.on_lower=[&](U index,const Context&,Phase& out){if(index==2){out.gp[R::Esp]=relocated;c.memory.put(relocated,c.expected_di);c.memory.put(relocated+4,c.expected_bx);c.memory.put(relocated+8,0x42026FB9);c.memory.put(relocated+12,0x42027271);c.memory.put(relocated+16,c.expected_bp);c.memory.put(relocated+20,c.entered.return_eip);}};
        // The alias case still enters with genuine original saved registers.
        c.cpu.define_register(R::Ebx,0x11112222);c.cpu.define_register(R::Edi,0x33334444);c.cpu.define_register(R::Ebp,0x55556666);
        c.on_row=[&](bool getter,U pc){if(!getter&&pc==0x42026FB9){c.current_resolver_sp=relocated+12;}};
        c.enter();c.run(true);c.final();check(c.memory.peek(c.slot)==0x22,"current nested return relocation still reaches actual required setter store");}
    {Case c(false,0,0x30000000,0x30000010);c.enter();c.run(true);check(number(c.fp.read_field(cw,0,2))==0x027F&&c.inputs.fp_queries.size()==1&&c.inputs.fp_queries[0][0]==c.entered.phase.ordinal+4,"joined FP remains last lower phase, with no synthesized context/resolver opaque phase");}
    constructed=false;
}
void Case::run(bool observed){
    active_observer=[&](bool getter,U pc){memory.site=pc;if(getter)last_getter=pc;else last_slot=pc;if(on_row)on_row(getter,pc);
        if(getter&&pc==0x4203DC15)check(cpu.primitive_context(getter_call()).call.phase==getter_call().phase,"getter source entered with its own exact issued CALL, no whole-getter joint");
        if(!getter&&pc==0x42026FB9){check(cpu.reg(R::Esp).read()==current_resolver_sp,"getter realRET leaves actual current resolver stack");check(cpu.primitive_context(resolver_call()).call.phase==resolver_call().phase,"getter child owns RET before resolver continues under its own issued CALL");}
        if(!getter&&(pc==0x42027271||pc==0x4202727E))check(cpu.primitive_context(entered).call.phase==entered.phase,"resolver ownRET has closed its call before parent error store");
    };
    try{if(setter){if(observed)fc::observed_setter(entered,cpu,fp,flags,components);else fc::set_runtime_math_error_code_42027255_ordinary(entered,cpu,fp,flags,components);}
        else{if(observed)fc::observed_slot(entered,cpu,fp,flags,components);else fc::resolve_runtime_math_error_slot_42026fb4_ordinary(entered,cpu,fp,flags,components);}}
    catch(...){active_observer={};throw;}active_observer={};
}
void positive_routes(){
    struct Scenario{bool setter;U type,raw,slot;};
    constexpr std::array<Scenario,7> scenarios{{{false,0,0,0x424ADF20},{false,0,0x30000000,0x30000010},{false,0,0xFFFFFFF0,0},{true,1,0x30000000,0x30000010},{true,2,0,0x424ADF20},{true,3,0x30000100,0x30000110},{true,4,0,0}}};
    for(const auto item:scenarios)for(bool observed:{false,true}){const bool needed=!item.setter||item.type<=3;Case c(item.setter,item.type,item.raw,item.slot,needed,needed);c.enter();c.run(observed);c.final();if(observed)++normal_observer;else ++normal_actual;if(item.setter&&item.type==4){rejected([&]{(void)c.cpu.reg(R::Ebx).read();},"other type leaves missing EBX unused");rejected([&]{(void)c.cpu.reg(R::Edi).read();},"other type preserves unavailable EDI metadata without consuming it");}}
}
void one_route_stack_residues(){
    std::set<U> reached;
    for(U residue=0;residue<16;++residue){Case c(true,1,0x30000000,0x30000010,true,true,residue);c.enter();reached.insert(c.entered.entry_esp&15u);c.run(false);c.final();++normal_actual;}
    check(reached==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"one required setter route closes physical CALL/RET at all16 entry residues");
}
void integrated_operand_boundaries(){constructed=true;
    {Case c(true,1,0x30000000,0x30000010);const U alternate=c.S+0x200;
        c.memory.before_read=[&](U token){if(token==T0)c.cpu.define_register(R::Esp,alternate);};
        c.enter();c.run(true);c.final();
        check(!c.memory.cells.contains(alternate-4),"joined lower CALL retains captured SP across checked target-read mutation");
        check(std::count_if(c.memory.events.begin(),c.memory.events.end(),[&](const Event& e){return e.write&&e.pc==0x4203DC19&&e.token==c.getter_entry-12;})==1,"integrated CALL publishes its actual original captured return slot exactly once");}
    {Case c(true,1,0x30000000,0x30000010);c.memory.bad_token=T0;c.memory.bad=Bad::Short;c.enter();
        rejected([&]{c.run(true);},"checked lower indirect target capture fails before issuing its joint");
        check(c.next==0&&c.last_getter==0x4203DC19&&c.cpu.reg(R::Esp).read()==c.getter_entry-8,"bad indirect target retains only actual lower prologue PUSH prefix");
        check(c.cpu.primitive_context(c.getter_call()).call.phase==c.getter_call().phase&&c.memory.peek(c.getter_entry-12)==0xA5A5A5A5u,"target-read failure creates no lower CALL record or return-slot write");
        check(c.memory.peek(c.slot)==0xAABBCCDD&&c.inputs.entry_fp==0&&c.inputs.fp_queries.empty(),"checked target failure invokes no lower capture, FP input or setter fallback");
        check(flags_of(c.flags)==FlagBits{All,0x44},"pre-joint target-read failure preserves setter SUB conditions without fabricated opaque poison");}
    constructed=false;
}
void coverage(){const std::set<U> expected_slot{0x42026FB4,0x42026FB9,0x42026FBB,0x42026FBD,0x42026FC2,0x42026FC3,0x42026FC6,0x42027255,0x42027257,0x42027258,0x4202725A,0x4202725D,0x42027260,0x42027262,0x42027265,0x42027267,0x4202726A,0x4202726C,0x42027271,0x42027277,0x42027278,0x42027279,0x4202727E,0x42027284,0x42027285};
    const std::set<U> expected_getter{0x4203DC15,0x4203DC17,0x4203DC18,0x4203DC19,0x4203DC1F,0x4203DC21,0x4203DC26,0x4203DC29,0x4203DC45,0x4203DC47,0x4203DC48,0x4203DC4D,0x4203DC4F,0x4203DC51,0x4203DC53,0x4203DCBA,0x4203DCBB,0x4203DCC1,0x4203DCC2,0x4203DCC4,0x4203DCC5};
    check(positive_slot==expected_slot&&positive_getter==expected_getter,"separate-TU observers assert joined upper25 and lower21, not entire92-row static union");
    check(std::includes(expected_slot.begin(),expected_slot.end(),constructed_slot.begin(),constructed_slot.end())&&std::includes(expected_getter.begin(),expected_getter.end(),constructed_getter.begin(),constructed_getter.end()),"constructed join cases add no unselected branch rows");
    std::ofstream a("join-slot-positive-coverage.txt"),b("join-getter-positive-coverage.txt");check(bool(a)&&bool(b),"both join coverage streams opened");for(U pc:positive_slot)a<<std::hex<<pc<<'\n';for(U pc:positive_getter)b<<std::hex<<pc<<'\n';a.flush();b.flush();check(bool(a)&&bool(b),"both join row exports successfully flushed");
}
}
int main(){using namespace join_test;try{stage="required resolver/setter routes";positive_routes();stage="one-route stack residues";one_route_stack_residues();stage="missing lower inputs/failures";missing_inputs_and_failures();stage="current aliases/frames";aliases_and_current_frames();stage="integrated operand boundaries";integrated_operand_boundaries();stage="observer scope";coverage();std::cout<<"Error-slot context join: "<<checks<<" checks passed; untraced normal "<<normal_actual<<" / observer normal "<<normal_observer<<"; observer upper"<<positive_slot.size()<<" lower"<<positive_getter.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Join "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
