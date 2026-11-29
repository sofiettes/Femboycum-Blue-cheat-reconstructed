#include "fc/runtime_math_context_fields_native.hpp"
#include "runtime_math_context_fields_observer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <vector>

// Constructed software packets at the two actual lower CALLs. No lower
// algorithm, cleanup ABI, object identity or native execution is inferred.
namespace fields_test {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using Context=CandidateNativeMathReporterContext;using Bytes=std::vector<std::uint8_t>;
constexpr U All=0x8D5,Logical=0x8C5,OldBP=0x76543210,Obj=0x30010000;
constexpr K cw{F::X87ControlWord,0};
std::size_t checks{},normal_actual{},normal_observer{};const char* stage="unexecuted";
bool constructed=false;std::set<U> positive_rows,constructed_rows;
std::function<void(U)> active_observer;
struct AssertionFailure final:std::runtime_error{using std::runtime_error::runtime_error;};
struct Stop final:std::exception{};
void check(bool yes,const char* why){++checks;if(!yes)throw AssertionFailure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
template<class Fn>void stopped(Fn fn,const char* why){bool caught=false;try{fn();}catch(const Stop&){caught=true;}check(caught,why);}
struct FlagBits{U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& state){(void)state.read(0);FlagBits out{};for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=state.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes bytes(U value,U count=4){Bytes out;for(U n=0;n<count;++n)out.push_back(std::uint8_t(value>>(8*n)));return out;}
U word(std::span<const std::uint8_t> b){check(b.size()==4,"literal DWORD oracle requires exact extent");U v=0;for(U n=0;n<4;++n)v|=U(b[n])<<(8*n);return v;}
U number(const CandidateNativeFpBytes& b){U v=0;for(U n=0;n<b.size;++n)v|=U(b.bytes[n])<<(8*n);return v;}
U field_id(K k){return U(k.field)*8+k.index;}
struct Event{U pc,token,count;bool write;Bytes data;};
struct Memory final:CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;
    U site{},fail_site{},prefix{},bad_token{};bool short_read=false;
    std::function<void(U)> before_read;
    void put(U at,U value){for(U n=0;n<4;++n)cells[at+n]=std::uint8_t(value>>(8*n));}
    U peek(U at)const{U v=0;for(U n=0;n<4;++n)v|=U(cells.at(at+n))<<(8*n);return v;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no unchecked field storage");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        if(before_read)before_read(at);buffer.clear();
        for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing required field byte");buffer.push_back(cells.at(at+n));}
        events.push_back({site,at,count,false,buffer});if(short_read&&at==bad_token&&!buffer.empty())buffer.pop_back();return buffer;
    }
    void write_bytes(U at,std::span<const std::uint8_t> b)override{
        events.push_back({site,at,U(b.size()),true,{b.begin(),b.end()}});
        for(U n=0;n<b.size();++n){if(fail_site&&site==fail_site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("constructed checked write prefix");cells[at+n]=b[n];}
    }
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation algorithm");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy algorithm");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("no disposal algorithm");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no aligned disposal algorithm");}
};
struct Phase{CandidateNativeCallPhase identity{};std::map<R,U> gp;std::map<U,std::uint8_t> cells;std::map<U,Bytes> fp;};
struct Inputs final:CandidateNativeAbiInputs,CandidateNativeFpInputs {
    std::map<W,Phase> phases;std::vector<std::pair<W,R>> gp_queries;
    std::vector<std::array<W,3>> stack_queries;std::vector<std::array<W,4>> fp_queries;
    U entry_fp{},fs{},short_token{};W short_phase{};Bytes buffer;
    std::function<void(CandidateNativeCallPhase,R)> gp_action;
    Phase& phase(CandidateNativeCallPhase p){if(!phases.contains(p.ordinal)||phases.at(p.ordinal).identity!=p)throw UnsupportedCandidateNativeAbiPath("wrong constructed returned phase");return phases.at(p.ordinal);}
    U register_after_call(CandidateNativeCallPhase p,R r)override{gp_queries.push_back({p.ordinal,r});auto& values=phase(p).gp;if(gp_action)gp_action(p,r);if(!values.contains(r))throw UnsupportedCandidateNativeAbiPath("unavailable returned GP");return values.at(r);}
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase p,U at,U count)override{
        stack_queries.push_back({p.ordinal,at,count});const auto& values=phase(p).cells;buffer.clear();
        for(U n=0;n<count;++n){if(!values.contains(at+n))throw UnsupportedCandidateNativeAbiPath("unavailable returned stack byte");buffer.push_back(values.at(at+n));}
        if(p.ordinal==short_phase&&at==short_token&&!buffer.empty())buffer.pop_back();return buffer;
    }
    U exception_chain_head_at_entry()override{++fs;throw UnsupportedCandidateNativeAbiPath("unused entry FS0");}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{++fs;throw UnsupportedCandidateNativeAbiPath("unused returned FS0");}
    std::span<const std::uint8_t> bytes_at_entry(K,U,U)override{++entry_fp;throw UnsupportedCandidateNativeAbiPath("unused entry FP");}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K key,U offset,U count)override{
        fp_queries.push_back({p.ordinal,field_id(key),offset,count});const auto& values=phase(p).fp;
        if(!values.contains(field_id(key))||offset+count>values.at(field_id(key)).size())throw UnsupportedCandidateNativeAbiPath("unavailable returned FP field");
        const auto& value=values.at(field_id(key));buffer.assign(value.begin()+offset,value.begin()+offset+count);return buffer;
    }
};
struct Case;
struct Lower final:RuntimeMathContextFieldsNativeUnresolvedCallBindings {
    Case& c;explicit Lower(Case& value):c(value){}
    void unresolved_direct_call(RuntimeMathContextFieldsNativeEvidenceCallee,const Context&)override;
};
struct Case {
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Lower lower;
    U S,B,O,B2,SP2,B3,expected_bp,last_pc{},next{};bool redirected;
    CandidateNativeCallBoundary entered{};std::array<CandidateNativeCallPhase,2> lower_phases{};
    std::function<void(U)> on_row;std::function<void(U,const Context&,Phase&)> on_lower;
    explicit Case(U residue=0,bool redirect=false,bool bp=true,bool formal=true,bool alias=false)
        :cpu(memory,{0xE0000,0x130000,"constructed current frames and source stack"},inputs,9540),fp(inputs,9540),flags(9540),lower(*this),
         S(0x100000u+residue),B(S-4),O(alias?B+8:Obj),B2(redirect?0x110040u:B),SP2(redirect?0x10FFF0u:B-0x14),B3(redirect?0x118080u:B),expected_bp(redirect?0xCAFEBABEu:OldBP),redirected(redirect){
        seed_object(O);if(alias)seed_object(0x421655B8);
        if(formal)memory.put(B+8,O);else for(U n=0;n<4;++n)memory.cells.erase(B+8+n);
        cpu.define_register(R::Esp,S+4);if(bp)cpu.define_register(R::Ebp,OldBP);
    }
    void seed_object(U at){for(U offset:{0u,0x18u,0x350u,0x48u,0x6Cu,0x172u})memory.put(at+offset,0xAABBCCDD);memory.put(at+0x34C,0x89ABCDEF);}
    void enter(){entered=cpu.begin_call(0x69005400,5);memory.events.clear();}
    void run(bool observed){
        active_observer=[&](U pc){last_pc=pc;memory.site=pc;
            if(pc==0x4203DE09&&S==0x100000)check(flags_of(flags)==FlagBits{All,4},"SUB ESP literal flags at canonical entry");
            if(pc==0x4203DE0E)check(flags_of(flags)==FlagBits{Logical,0x44},"XOR-self needs no incoming ECX and leaves AF unknown");
            if(pc==0x4203DE0F)check(flags_of(flags)==FlagBits{All,0},"INC0-to1 keeps CF0 and defines its own arithmetic flags");
            if(pc==0x4203DE51)check(flags_of(flags)==FlagBits{Logical,0x44},"complete AND0 publishes logical flags after its checked write");
            if(pc==0x4203DE6F||pc==0x4203DE98)check(flags_of(flags)==FlagBits{},"actual lower opaque completion invalidates all six conditions");
            if(on_row)on_row(pc);
        };
        try{if(observed)fc::observed_context_fields(entered,cpu,fp,flags,lower);else apply_runtime_math_context_fields_4203de01_ordinary(entered,cpu,fp,flags,lower);}
        catch(...){active_observer={};throw;}active_observer={};
    }
    void final(bool object=true){
        check(next==2,"exactly two lower calls and no whole-body result callback");
        check(cpu.reg(R::Esp).read()==B3+8&&cpu.reg(R::Ebp).read()==expected_bp,"LEAVE uses final current EBP and its real saved cell before RET0");
        check(flags_of(flags)==FlagBits{},"own exit preserves last lower unknown conditions");
        const std::set<std::pair<W,R>> expected{{entered.phase.ordinal+1,R::Ebp},{entered.phase.ordinal+1,R::Esp},{entered.phase.ordinal+2,R::Ebp}};
        check(std::set<std::pair<W,R>>(inputs.gp_queries.begin(),inputs.gp_queries.end())==expected&&inputs.gp_queries.size()==3,"source reads only first returned EBP/ESP and final EBP; EAX/final ESP stay lazy");
        check(inputs.entry_fp==0&&inputs.fp_queries.empty()&&inputs.fs==0,"source has no eager FP/FS0 acquisition");
        check(number(fp.read_field(cw,0,2))==0x027F&&inputs.fp_queries.size()==1&&inputs.fp_queries[0][0]==entered.phase.ordinal+2,"explicit caller FP read belongs only to final lower phase");
        check(!memory.cells.contains(B+0xC)&&!memory.cells.contains(B-1),"ordinary body never requires formal1 value or initializes its guard byte");
        if(redirected){check(!memory.cells.contains(B2+8)&&!memory.cells.contains(B2+0xC)&&!memory.cells.contains(B2-1),"redirected frame addresses remain genuinely sparse and address-only");check(cpu.reg(R::Eax).read()==0xDEADBEEF,"optional caller EAX read uses explicit final-phase value");}
        std::vector<U> pointers;for(const auto& e:memory.events)if(!e.write&&e.token==B+8&&e.count==4)pointers.push_back(word(e.data));
        check(pointers.size()==7,"all seven actual physical formal0 DWORD reads remain observable");
        if(object){check(std::all_of(pointers.begin(),pointers.end(),[&](U value){return value==O;}),"stable ordinary formal0 values use the same explicit pointer");
            const std::array<U,7> offsets{0x18,0,0x350,0x48,0x6C,0x172,0x34C},values{1,0x421655B8,1,0x424AE380,0xAABB0043,0xAABB0043,0};
            for(U n=0;n<offsets.size();++n)check(memory.peek(O+offsets[n])==values[n],"literal seven field outputs retain DWORD/WORD widths and adjacent bytes");
            std::vector<Event> writes;for(const auto& e:memory.events)if(e.write&&std::find(offsets.begin(),offsets.end(),e.token-O)!=offsets.end())writes.push_back(e);
            check(writes.size()==7,"exact seven ordinary object publications");
            for(U n=0;n<7;++n)check(writes[n].token==O+offsets[n]&&writes[n].count==(n==4||n==5?2u:4u),"field publications retain source order and exact width");
        }
    }
};
U context_word(const Context& context,U at){return word(context.native.storage.read_bytes(at,4));}
void Lower::unresolved_direct_call(RuntimeMathContextFieldsNativeEvidenceCallee evidence,const Context& context){
    const U index=c.next++;check(index<2,"no unplanned lower target");const auto& call=context.native.call;
    const U site=index?0x4203DE93u:0x4203DE6Au,target=index?0x4203DFB9u:0x4203DF67u;
    const U pre=index?c.SP2-0xCu:c.B-0x20u;
    check(U(evidence)==target&&call.instruction==site&&call.return_eip==site+5,"direct evidence IDs remain distinct from actual CALL5 sites");
    check(call.pre_call_esp==pre&&call.entry_esp==pre-4&&call.phase.ordinal==c.entered.phase.ordinal+index+1,"exact physical lower CALL geometry and monotonic phases");
    check(context_word(context,call.entry_esp)==site+5,"actual source CALL publishes its own return cell");
    const U frame=index?c.B2:c.B;
    const std::array<U,3> pointers=index?std::array<U,3>{frame-0x10,frame-0xC,frame-0x14}:std::array<U,3>{frame-0x14,frame-0x10,frame-8};
    for(U n=0;n<3;++n)check(context_word(context,call.entry_esp+4+4*n)==pointers[n],"literal outgoing three-pointer record order");
    check(context.entry_gp.read_register(R::Eax)==pointers[0]&&context.entry_gp.read_register(R::Ecx)==frame-1,"actual source EAX/ECX record addresses reach lower entry without typed marshaling");
    if(index==0){check(context_word(context,frame-0x14)==5&&context_word(context,frame-0x10)==frame+8&&context_word(context,frame-8)==5,"first three local values are literal5/formal0-address/5");}
    else{check(context_word(context,frame-0x14)==4&&context_word(context,frame-0x10)==4&&context_word(context,frame-0xC)==frame+8&&context_word(context,frame-8)==frame+0xC,"second local values use current frame, counts4 and both formal-cell addresses");}
    c.lower_phases[index]=call.phase;Phase out{};out.identity=call.phase;
    if(index==0)out.gp={{R::Ebp,c.B2},{R::Esp,c.SP2}};
    else{out.gp={{R::Ebp,c.B3}};if(c.redirected){out.gp[R::Eax]=0xDEADBEEF;out.gp[R::Esp]=0x11F000;c.memory.put(c.B3,c.expected_bp);c.memory.put(c.B3+4,c.entered.return_eip);}}
    out.fp[field_id(cw)]=bytes(index?0x027Fu:0x037Fu,2);if(c.on_lower)c.on_lower(index,context,out);
    out.cells=c.memory.cells;c.inputs.phases.emplace(call.phase.ordinal,std::move(out));
}
void observe(U pc,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&){(constructed?constructed_rows:positive_rows).insert(pc);if(active_observer)active_observer(pc);}
void normal_cases(){
    std::set<U> residues;
    for(U n=0;n<16;++n){Case c(n);c.enter();residues.insert(c.entered.entry_esp&15u);c.run(false);c.final();++normal_actual;}
    check(residues==std::set<U>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15},"one sparse literal route covers all16 actual entry residues");
    {Case c;c.enter();c.run(true);c.final();++normal_observer;}
    for(bool observed:{false,true}){Case c(0,true);c.enter();c.run(observed);c.final();if(observed)++normal_observer;else ++normal_actual;}
}
void alias_and_operands(){constructed=true;
    {Case c(0,false,true,true,true);c.enter();c.run(true);c.final(false);std::vector<U> values;for(const auto& e:c.memory.events)if(!e.write&&e.token==c.B+8&&e.count==4)values.push_back(word(e.data));
        check(values==std::vector<U>{c.O,c.O,0x421655B8,0x421655B8,0x421655B8,0x421655B8,0x421655B8},"formal0 alias reloads follow the pointer overwritten by the second field store");
        check(c.memory.peek(0x421655B8+0x350)==1&&c.memory.peek(0x421655B8+0x48)==0x424AE380&&c.memory.peek(0x421655B8+0x34C)==0,"later field writes use the new aliased pointer");}
    {Case c;const U alternate=Obj+0x1000;c.memory.put(alternate+0x34C,0x11223344);
        c.memory.before_read=[&](U at){if(c.memory.site==0x4203DE4A&&at==Obj+0x34C)c.cpu.define_register(R::Eax,alternate);};
        c.on_row=[&](U pc){if(pc==0x4203DE51)throw Stop{};};c.enter();stopped([&]{c.run(true);},"bounded RMW capture stops before next source LEA");
        check(c.memory.peek(Obj+0x34C)==0&&c.memory.peek(alternate+0x34C)==0x11223344&&c.cpu.reg(R::Eax).read()==alternate,"AND uses one captured effective address and preserves callback GP mutation");
        check(std::count_if(c.memory.events.begin(),c.memory.events.end(),[](const Event& e){return !e.write&&e.token==Obj+0x34C&&e.count==4;})==1,"AND acquires its full checked old DWORD exactly once");}
    {Case c;c.on_row=[&](U pc){if(pc==0x4203DE36){c.cpu.reg(R::Ecx)=c.cpu.reg(R::Edx);c.cpu.reg(R::Ecx).write_masked(0xFFFF,0x43);}if(pc==0x4203DE44)throw Stop{};};c.enter();stopped([&]{c.run(true);},"bounded low-CX case stops before ECX LEA replaces partial metadata");
        check(c.memory.peek(Obj+0x6C)==0xAABB0043&&c.memory.peek(Obj+0x172)==0xAABB0043,"both WORD stores need only known lowCX and retain high neighboring bytes");
        check(c.cpu.reg(R::Ecx).read_masked(0xFFFF)==0x43,"lowCX remains known");rejected([&]{(void)c.cpu.reg(R::Ecx).read_masked(0xFFFF0000);},"unused highCX bits stay genuinely unavailable");}
    {Case c;c.on_lower=[&](U index,const Context&,Phase& out){if(index==0){out.gp[R::Edi]=c.B2-0x14;out.gp[R::Edx]=c.SP2;}};
        c.inputs.gp_action=[&](CandidateNativeCallPhase phase,R reg){if(phase==c.lower_phases[0]&&reg==R::Edx){c.cpu.define_register(R::Esp,0x120040);c.cpu.define_register(R::Eax,0xBAD01234);}};
        c.on_row=[&](U pc){if(pc==0x4203DE8A){c.cpu.reg(R::Esp)=c.cpu.reg(R::Edx);c.cpu.reg(R::Eax)=c.cpu.reg(R::Edi);c.memory.events.clear();}if(pc==0x4203DE8B)throw Stop{};};
        c.enter();stopped([&]{c.run(true);},"constructed PUSH snapshots stop before the next LEA");
        check(c.next==1&&c.memory.peek(c.SP2-4)==c.B2-0x14&&c.cpu.reg(R::Esp).read()==c.SP2-4,"PUSH uses both row-entry descriptors across provider mutation without a synthetic source CALL");
        check(c.cpu.reg(R::Eax).read()==0xBAD01234&&!c.memory.cells.contains(0x12003C),"PUSH preserves callback EAX mutation and never writes through redirected live ESP");
        check(std::count_if(c.memory.events.begin(),c.memory.events.end(),[](const Event& e){return e.write&&e.pc==0x4203DE8A;})==1,"one actual captured PUSH publishes once");}
    constructed=false;
}
void prefix_failures(){constructed=true;
    for(U prefix=0;prefix<4;++prefix){Case c;c.memory.fail_site=0x4203DE11;c.memory.prefix=prefix;c.enter();rejected([&]{c.run(true);},"first DWORD store fails at every incomplete byte prefix");
        const auto old=bytes(0xAABBCCDD),value=bytes(1);for(U n=0;n<4;++n)check(c.memory.cells.at(Obj+0x18+n)==(n<prefix?value[n]:old[n]),"DWORD failure preserves completed prefix and genuine old suffix");
        check(c.last_pc==0x4203DE11&&c.next==0&&c.cpu.reg(R::Esp).read()==c.B-0x18&&flags_of(c.flags)==FlagBits{All,0},"failed field write has no later source effects or opaque poison");}
    for(U prefix=0;prefix<2;++prefix){Case c;c.memory.fail_site=0x4203DE36;c.memory.prefix=prefix;c.enter();rejected([&]{c.run(true);},"first WORD store fails at both incomplete byte prefixes");
        const auto old=bytes(0xAABBCCDD),value=bytes(0x43,2);for(U n=0;n<4;++n)check(c.memory.cells.at(Obj+0x6C+n)==(n<prefix?value[n]:old[n]),"WORD failure preserves suffix and both adjacent high bytes");
        check(c.next==0&&c.last_pc==0x4203DE36&&flags_of(c.flags)==FlagBits{All,0},"failed WORD publication stops before later field effects");}
    {Case c;c.memory.bad_token=Obj+0x34C;c.memory.short_read=true;c.enter();rejected([&]{c.run(true);},"AND0 rejects a short old DWORD before its write");
        check(c.memory.peek(Obj+0x34C)==0x89ABCDEF&&c.memory.peek(Obj+0x6C)==0xAABB0043&&c.memory.peek(Obj+0x172)==0xAABB0043,"all six preceding field publications survive missing RMW input");
        // FC_FIELDS_R2_ALL_PREFIX_FIELDS_BEGIN
        check(c.memory.peek(Obj+0x18)==1&&c.memory.peek(Obj)==0x421655B8&&c.memory.peek(Obj+0x350)==1&&c.memory.peek(Obj+0x48)==0x424AE380,"all four preceding DWORD fields also survive the short AND input");
        // FC_FIELDS_R2_ALL_PREFIX_FIELDS_END
        check(c.last_pc==0x4203DE4A&&c.next==0&&flags_of(c.flags)==FlagBits{All,0},"failed RMW acquisition does not advance logical flags");}
    {Case c;c.memory.fail_site=0x4203DE4A;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"AND0 checked write failure retains partial zero prefix");
        check(c.memory.peek(Obj+0x34C)==0x89AB0000&&flags_of(c.flags)==FlagBits{All,0},"AND failure preserves old suffix and pre-AND flags");}
    {Case c(0,true);c.memory.put(c.B2-0xC,0xAABBCCDD);c.memory.fail_site=0x4203DE72;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"second-frame scratch store keeps its checked write prefix");
        check(c.next==1&&c.last_pc==0x4203DE72&&c.cpu.reg(R::Esp).read()==c.SP2&&c.memory.peek(c.B2-0xC)==0xAABB0048,"scratch failure uses current frame and stops before second lower call");
        // FC_FIELDS_R2_LIVE_SCRATCH_CONDITIONS_BEGIN
        check(c.flags.read(0)==0,"scratch failure preserves a live condition state rather than an indistinguishable poisoned mask");
        // FC_FIELDS_R2_LIVE_SCRATCH_CONDITIONS_END
        check(flags_of(c.flags)==FlagBits{},"scratch failure after lower completion keeps unknown conditions without invented poison");}
    {Case c;c.memory.put(c.B-0x24,0xAABBCCDD);c.memory.fail_site=0x4203DE6A;c.memory.prefix=2;c.enter();rejected([&]{c.run(true);},"first CALL return-store failure precedes lower joint");
        check(c.next==0&&c.last_pc==0x4203DE6A&&c.memory.peek(c.B-0x24)==0xAABBDE6F&&c.cpu.reg(R::Esp).read()==c.B-0x20,"failed return publication creates no SP advance or lower phase");
        check(c.cpu.primitive_context(c.entered).call.phase==c.entered.phase&&flags_of(c.flags)==FlagBits{Logical,0x44},"incoming source call stays current after pre-joint return-store failure");}
    constructed=false;
}
void input_and_joint_failures(){constructed=true;
    {Case c(0,false,false);c.enter();rejected([&]{c.run(true);},"missing initial EBP fails at source PUSH");check(c.last_pc==0x4203DE03&&c.next==0&&c.cpu.reg(R::Esp).read()==c.S&&!c.memory.cells.contains(c.B),"missing saved register preserves only reached entry prefix");}
    {Case c(0,false,true,false);c.enter();rejected([&]{c.run(true);},"missing formal0 fails at its physical source load");check(c.last_pc==0x4203DE09&&c.next==0&&c.cpu.reg(R::Esp).read()==c.B-0x14&&c.memory.peek(c.B)==OldBP,"missing pointer keeps prologue stores and reserve without defaults");}
    for(U missing:{0u,1u}){Case c;c.on_lower=[&](U index,const Context&,Phase& out){if(index==missing)out.gp.erase(R::Ebp);};c.enter();rejected([&]{c.run(true);},"missing current returned EBP fails only at actual consumption");
        // FC_FIELDS_R2_LIVE_CURRENT_CALL_BEGIN
        check(c.flags.read(0)==0&&c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"missing frame input preserves live conditions and the current incoming source call");
        // FC_FIELDS_R2_LIVE_CURRENT_CALL_END
        check(c.next==missing+1&&c.last_pc==(missing==0?0x4203DE6Fu:0x4203DE98u),"current frame never falls back to entry/saved EBP");check(flags_of(c.flags)==FlagBits{},"missing returned frame is outside the completed lower joint and does not fabricate flags");}
    for(U failed:{0u,1u}){Case c;c.on_lower=[&](U index,const Context&,Phase&){if(index==failed){c.memory.put(0x120000,0xBADC0FFE);throw UnsupportedCandidateNativeAbiPath("constructed unresolved lower failure");}};
        c.enter();rejected([&]{c.run(true);},"both actual lower callback failures stop source continuation");check(c.next==failed+1&&c.memory.peek(0x120000)==0xBADC0FFE,"lower throw retains completed backing effects");
        rejected([&]{(void)c.cpu.reg(R::Esp).read();},"lower throw poisons CPU");rejected([&]{(void)c.fp.read_field(cw,0,2);},"lower throw poisons FP");rejected([&]{(void)c.flags.read(0);},"lower throw poisons conditions");}
    {Case c;c.inputs.short_token=c.B;c.inputs.short_phase=3;c.enter();rejected([&]{c.run(true);},"LEAVE rejects short saved-EBP data");
        check(c.next==2&&c.last_pc==0x4203DE98&&c.cpu.reg(R::Esp).read()==c.B&&c.cpu.reg(R::Ebp).read()==c.B,"LEAVE commits ESP from current EBP before failed POP, with no RET");}
    {Case c;c.on_lower=[&](U index,const Context&,Phase&){if(index==1)c.memory.put(c.B+4,0xBAD0BAD0);};c.enter();rejected([&]{c.run(true);},"RET rejects unexpected actual current continuation");
        check(c.next==2&&c.last_pc==0x4203DE99&&c.cpu.reg(R::Esp).read()==c.B+4&&c.cpu.reg(R::Ebp).read()==OldBP,"bad RET preserves completed LEAVE and does not pop or guess continuation");
        check(c.cpu.primitive_context(c.entered).call.phase==c.entered.phase,"bad RET leaves the original source call current");}
    {Case c;c.enter();auto foreign=c.entered;++foreign.phase.ordinal;rejected([&]{fc::observed_context_fields(foreign,c.cpu,c.fp,c.flags,c.lower);},"ordinary entry rejects foreign call identity before source effects");
        check(c.next==0&&c.last_pc==0&&c.cpu.reg(R::Esp).read()==c.S&&!c.memory.cells.contains(c.B),"foreign identity creates no source prologue or lower call");}
    constructed=false;
}
void coverage(){const std::set<U> expected{
    0x4203DE01,0x4203DE03,0x4203DE04,0x4203DE06,0x4203DE09,0x4203DE0C,0x4203DE0E,0x4203DE0F,0x4203DE11,0x4203DE14,0x4203DE17,0x4203DE1D,0x4203DE20,0x4203DE26,0x4203DE29,0x4203DE2A,0x4203DE2C,0x4203DE33,0x4203DE36,0x4203DE3A,0x4203DE3D,0x4203DE44,0x4203DE47,0x4203DE4A,0x4203DE51,0x4203DE54,0x4203DE57,0x4203DE58,0x4203DE5B,0x4203DE5E,0x4203DE61,0x4203DE62,0x4203DE65,0x4203DE66,0x4203DE69,0x4203DE6A,0x4203DE6F,0x4203DE72,0x4203DE75,0x4203DE78,0x4203DE7A,0x4203DE7D,0x4203DE80,0x4203DE81,0x4203DE84,0x4203DE87,0x4203DE8A,0x4203DE8B,0x4203DE8E,0x4203DE8F,0x4203DE92,0x4203DE93,0x4203DE98,0x4203DE99};
    check(positive_rows==expected,"positive ordinary observer reaches exactly all54 selected own rows");
    check(std::includes(expected.begin(),expected.end(),constructed_rows.begin(),constructed_rows.end()),"constructed prefix/metadata cases add no selected rows or callee coverage");
    std::ofstream a("context-fields-positive-coverage.txt"),b("context-fields-constructed-coverage.txt");check(bool(a)&&bool(b),"both own-row coverage streams open");
    for(U pc:positive_rows)a<<std::hex<<pc<<'\n';for(U pc:constructed_rows)b<<std::hex<<pc<<'\n';a.flush();b.flush();check(bool(a)&&bool(b),"both own-row coverage streams flush exact row sets");
}
} // namespace fields_test

int main(){using namespace fields_test;try{stage="literal normal records";normal_cases();stage="aliases and captured operands";alias_and_operands();stage="checked prefixes";prefix_failures();stage="required inputs and joints";input_and_joint_failures();stage="own-row coverage";coverage();std::cout<<"Context fields: "<<checks<<" checks passed; actual normal "<<normal_actual<<" / observer normal "<<normal_observer<<"; positive rows "<<positive_rows.size()<<"; native0\n";return 0;}catch(const std::exception& e){std::cerr<<"Fields "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
