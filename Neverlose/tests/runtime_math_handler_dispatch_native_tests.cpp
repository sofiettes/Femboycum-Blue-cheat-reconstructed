#include "fc/runtime_math_handler_dispatch_native.hpp"
#include <array>
#include <cstdlib>
#include <new>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

// Constructed captures at the two unresolved actual call boundaries. None of
// the checker/handler algorithms, host function pointers or ABIs is supplied.
// No FP instruction backend, native fixture, asm or original image is used.
namespace allocation_fault {bool armed=false;std::size_t wanted{},hits{};}
void* operator new(std::size_t size){
    if(allocation_fault::armed&&size==allocation_fault::wanted){allocation_fault::armed=false;++allocation_fault::hits;throw std::bad_alloc{};}
    if(void* result=std::malloc(size?size:1))return result;throw std::bad_alloc{};
}
void operator delete(void* value)noexcept{std::free(value);}
void operator delete(void* value,std::size_t)noexcept{std::free(value);}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete[](void* value)noexcept{::operator delete(value);}
void operator delete[](void* value,std::size_t)noexcept{::operator delete(value);}
namespace dispatch_test {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using Context=CandidateNativeMathReporterContext;using Bytes=std::vector<std::uint8_t>;
constexpr U Cookie=0x42262700u,Encoded=0x42528B00u,Checker=0x42529000u,All=0x8D5u,Logical=0x8C5u;
constexpr K cw{F::X87ControlWord,0},mxcsr{F::Mxcsr,0};
std::size_t checks{};const char* stage="not executed";bool constructed=false;
std::set<U> ordinary_rows,constructed_rows;
std::function<void(U)> active_trace;
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
struct Stop final:std::exception {const char* what()const noexcept override{return "authored isolated row boundary";}};
struct FlagBits {U known{},value{};bool operator==(const FlagBits&)const=default;};
FlagBits flags_of(CandidateNativeConditionState& flags){FlagBits out{};for(U bit:{1u,4u,0x10u,0x40u,0x80u,0x800u})try{out.value|=flags.read(bit);out.known|=bit;}catch(const UnsupportedCandidateNativeAbiPath&){}return out;}
Bytes bytes(U value,U count=4){Bytes out;for(U n=0;n<count;++n)out.push_back(std::uint8_t(value>>(n*8)));return out;}
U number(const CandidateNativeFpBytes& b){U n=0;for(U k=0;k<b.size;++k)n|=U(b.bytes[k])<<(8*k);return n;}
U field_id(K key){return U(key.field)*8+key.index;}
struct Event {U pc,at,count;bool write;Bytes bytes;};
enum class Bad {None,Short,Long,Throw};
struct Memory final:CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;Bytes buffer;std::vector<Event> events;
    U site{},cookie_reads{},first{},second{},encoded{},checker=0x70112233u;
    std::optional<U> bad_at,fail_store_site;Bad bad=Bad::None;U prefix{};
    bool refresh_checker=true;std::function<void(U,U)> before_read,before_write,after_read;
    void put(U at,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[at+n]=b[n];}
    U peek(U at)const{U value=0;for(U n=0;n<4;++n)value|=U(cells.at(at+n))<<(n*8);return value;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no unchecked dispatch binding");}
    std::span<const std::uint8_t> read_bytes(U at,U count)override{
        if(at==Cookie){++cookie_reads;put(at,cookie_reads==1?first:second);}if(at==Encoded)put(at,encoded);if(at==Checker&&refresh_checker)put(at,checker);
        if(before_read)before_read(at,count);
        if(bad_at==at&&bad==Bad::Throw)throw UnsupportedCandidateNativeAbiPath("authored read failure");
        buffer.clear();for(U n=0;n<count;++n){if(!cells.contains(at+n))throw UnsupportedCandidateNativeAbiPath("missing actual dispatch byte");buffer.push_back(cells.at(at+n));}
        events.push_back({site,at,count,false,buffer});
        if(bad_at==at){if(bad==Bad::Short)buffer.pop_back();if(bad==Bad::Long)buffer.push_back(0xEE);}if(after_read)after_read(at,count);return buffer;
    }
    void write_bytes(U at,std::span<const std::uint8_t> b)override{
        if(before_write)before_write(at,U(b.size()));events.push_back({site,at,U(b.size()),true,{b.begin(),b.end()}});
        for(U n=0;n<b.size();++n){if(fail_store_site==site&&n==prefix)throw UnsupportedCandidateNativeAbiPath("authored checked store prefix");cells[at+n]=b[n];}
    }
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("no allocation");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("no copy primitive");}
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
struct Anchor {U first,encoded,second,count,result,ror_known,ror_value,test_flags;};
// Independent bit literals, not a duplicate rotate/decoder implementation.
constexpr std::array<Anchor,4> anchors{{
    {0,0x12345678,0x12345678,0,0,0x8C5,0x44,0x44},
    {1,0,1,1,0x80000000,0x8C5,0x801,0x84},
    {0x1F,0x8000001E,0x1F,31,3,0x0C5,0x80,4},
    {1,0x80000000,3,1,0xC0000001,0x8C5,0x85,0x80}
}};
struct Case;
struct Bindings final:RuntimeMathHandlerDispatchNativeBindings {
    Case& c;explicit Bindings(Case& c):c(c){}
    void call_42041d6c(U,const Context&)override;
    void call_42041d72(U,const Context&)override;
};
struct Case {
    Memory memory;Inputs inputs;CandidateNativeAbiState cpu;CandidateNativeFpState fp;CandidateNativeConditionState flags;Bindings bindings;
    Anchor a;U handler_entry_si{};U pre,S,formal=0x11223344u,saved_bp=0x44556677u,saved_si=0x8899AABBu;
    U handler_target=0x70223344u,handler_eax=0xA1B2C3D4u;
    CandidateNativeCallBoundary call{},checker_call{},handler_call{};U calls{};std::vector<U> targets;
    std::function<void(U)> on_row;std::function<void(const Context&,Phase&)> on_checker,on_handler;
    std::unique_ptr<CandidateNativeDeferredWord> pending_count,pending_destination,unbound;
    explicit Case(Anchor value=anchors[3],U residue=0,bool full_flat=false):cpu(memory,full_flat?CandidateNativeStackBounds{0,0x100000000ull,"authored single-row target alias envelope"}:CandidateNativeStackBounds{0xE0000,0x130000,"authored dispatch stack including returned relocation"},inputs,9142),fp(inputs,9142),flags(9142),bindings(*this),a(value),pre(0x100004+residue),S(pre-4){
        memory.first=a.first;memory.second=a.second;memory.encoded=a.encoded;
        for(U at=S-32;at<pre+16;++at)memory.cells[at]=0xA5;
        memory.put(pre,formal);unbound=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Esi));
        cpu.define_register(R::Esp,pre);cpu.define_register(R::Ebp,saved_bp);cpu.define_register(R::Esi,saved_si);
    }
    std::unique_ptr<CandidateNativeDeferredWord> pending_sp;
    void seed_pending(){
        // Earlier authored phase exists only for isolated operand metadata;
        // it is not an extra CALL or ordinary coverage in the selected body.
        const auto old=cpu.begin_call(0x69001000,5);Phase p{};p.identity=old.phase;p.gp={{R::Ecx,2},{R::Esi,0x80000001u},{R::Esp,S}};inputs.phases.emplace(old.phase.ordinal,std::move(p));cpu.complete_opaque_call(old);
        pending_count=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Ecx));pending_destination=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Esi));pending_sp=std::make_unique<CandidateNativeDeferredWord>(cpu.reg(R::Esp));
        cpu.define_register(R::Esp,pre);cpu.define_register(R::Ebp,saved_bp);cpu.define_register(R::Esi,saved_si);
    }
    void enter(){call=cpu.begin_call(0x4205150E,5);memory.events.clear();}
    void run(bool traced);
    void no_unused(){check(inputs.fs==0&&inputs.entry_fp==0,"no FS or entry FP acquisition");}
    void final_zero(){
        check(calls==0&&targets.empty(),"decoded zero calls neither unresolved binding");check(cpu.reg(R::Eax).read()==0,"zero branch defines full EAX0 with unavailable entry EAX");
        check(cpu.reg(R::Esp).read()==pre&&cpu.reg(R::Ebp).read()==saved_bp&&cpu.reg(R::Esi).read()==saved_si,"zero branch executes physical saved POPs and RET0");
        check(cpu.reg(R::Ecx).read()==a.count&&flags_of(flags)==FlagBits{Logical,0x44},"zero branch retains count and XOR-EAX logical conditions");
        check(inputs.gp_queries.empty()&&inputs.stack_queries.empty()&&inputs.fp_queries.empty(),"zero branch has no opaque GP/stack/FP capture");
        for(const auto& e:memory.events){check(e.count==4,"all actual source stack/global accesses are DWORD");check(e.at!=pre&&e.at!=Checker,"zero branch reads no formal or checker target");}
        check(memory.cookie_reads==2,"zero branch still acquires both distinct cookie values");no_unused();
    }
    void final_nonzero(U result_stack=0,U expected_ecx=0,U expected_si=0,U expected_bp=0){
        check(calls==2&&targets==std::vector<U>{0x70112233u,handler_target},"two distinct actual binding targets use captured checker and current returned ESI");
        check(cpu.reg(R::Eax).read()==handler_eax,"handler full EAX result is retained through caller POPs");
        check(cpu.reg(R::Esp).read()==(result_stack?result_stack:pre),"plainRET consumes current returned physical stack");
        check(cpu.reg(R::Ecx).read()==(expected_ecx?expected_ecx:formal),"POP ECX consumes actual outgoing cell, not a guessed ADD ESP");
        check(cpu.reg(R::Esi).read()==(expected_si?expected_si:saved_si)&&cpu.reg(R::Ebp).read()==(expected_bp?expected_bp:saved_bp),"saved GP values come from current physical POP cells");
        check(flags_of(flags)==FlagBits{},"opaque return leaves unknown conditions; POP/RET invent no flags");
        check(memory.cookie_reads==2,"normal nonzero caller retains separate cookie reads");
        std::vector<U> globals;for(const auto& e:memory.events)if(!e.write&&(e.at==Cookie||e.at==Encoded||e.at==Checker))globals.push_back(e.at);
        check(globals==std::vector<U>{Cookie,Encoded,Cookie,Checker},"actual four current DS acquisition order including distinct second cookie");for(const auto& e:memory.events)check(e.count==4,"source integer and phase stack extents remain exact DWORD");no_unused();
    }
};
U context_word(const Context& context,U token){const auto b=context.native.storage.read_bytes(token,4);check(b.size()==4,"binding checked context exactDWORD");U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(8*n);return value;}
void Bindings::call_42041d6c(U target,const Context& context){
    ++c.calls;c.targets.push_back(target);c.checker_call=context.native.call;
    check(context.native.call.instruction==0x42041D6C&&context.native.call.return_eip==0x42041D72&&context.native.call.entry_esp==context.native.call.pre_call_esp-4,"first joint has actual CALL6 identity and physical return slot");
    check(context_word(context,context.native.call.entry_esp)==0x42041D72&&context_word(context,context.native.call.entry_esp+4)==c.formal,"checker sees actual return word and source-pushed physical formal");
    check(context.entry_gp.read_register(R::Ecx)==c.a.result,"source MOV ECX,ESI is present at first joint entry");
    std::vector<Event> writes;for(const auto& e:c.memory.events)if(e.write)writes.push_back(e);
    check(writes.size()==4&&writes[0].at==c.S-4&&writes[1].at==c.S-8&&writes[2].at==c.S-12&&writes[3].at==context.native.call.entry_esp,"source saves, formal PUSH and CALL store keep physical order before first binding");
    Phase p{};p.identity=context.native.call.phase;p.gp={{R::Esp,context.native.call.pre_call_esp},{R::Esi,c.handler_target},{R::Ecx,0xCAFEBABEu},{R::Ebp,0x76543210u},{R::Eax,0xDEAD0001u}};
    p.fp[field_id(cw)]=bytes(0x027F,2);if(c.on_checker)c.on_checker(context,p);p.cells=c.memory.cells;c.inputs.phases.emplace(p.identity.ordinal,std::move(p));
}
void Bindings::call_42041d72(U target,const Context& context){
    ++c.calls;c.targets.push_back(target);c.handler_call=context.native.call;
    check(context.native.call.instruction==0x42041D72&&context.native.call.return_eip==0x42041D74&&context.native.call.entry_esp==context.native.call.pre_call_esp-4,"second joint has actual CALL2 identity and fresh physical return slot");
    check(context_word(context,context.native.call.entry_esp)==0x42041D74,"second call writes actual two-byte continuation");
    check(target==c.handler_target&&context.entry_gp.read_register(R::Esi)==(c.handler_entry_si?c.handler_entry_si:c.handler_target),"second CALL uses returned current ESI, not original decoded target");
    check(context.entry_gp.read_register(R::Ecx)==0xCAFEBABEu,"second CALL does not recreate first-call ECX after checker effects");
    Phase p{};p.identity=context.native.call.phase;p.gp={{R::Esp,context.native.call.pre_call_esp},{R::Eax,c.handler_eax},{R::Edx,0xDDEE0011u}};
    p.fp[field_id(cw)]=bytes(0x0B7F,2);p.fp[field_id(mxcsr)]=bytes(0x5F80,4);
    if(c.on_handler)c.on_handler(context,p);p.cells=c.memory.cells;c.inputs.phases.emplace(p.identity.ordinal,std::move(p));
}
void trace(U pc){(constructed?constructed_rows:ordinary_rows).insert(pc);if(active_trace)active_trace(pc);}
}
namespace fc {void dispatch_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,CandidateNativeConditionState&,RuntimeMathHandlerDispatchNativeBindings&);}
#define FC_RUNTIME_MATH_HANDLER_DISPATCH_TRACE(pc,cpu,fp,flags) (::dispatch_test::trace(pc))
#define dispatch_runtime_math_handler_42041d42_ordinary dispatch_traced
#include "runtime_math_handler_dispatch_native.cpp"
#undef dispatch_runtime_math_handler_42041d42_ordinary
#undef FC_RUNTIME_MATH_HANDLER_DISPATCH_TRACE
namespace dispatch_test {
void Case::run(bool traced){active_trace=[&](U pc){memory.site=pc;if(on_row)on_row(pc);};
    try{if(traced)fc::dispatch_traced(call,cpu,fp,flags,bindings);else fc::dispatch_runtime_math_handler_42041d42_ordinary(call,cpu,fp,flags,bindings);}catch(...){active_trace={};throw;}active_trace={};}
void literals(){
    for(U n=0;n<anchors.size();++n)for(bool traced:{false,true}){Case c(anchors[n]);c.enter();
        if(n==0)for(U k=0;k<4;++k)c.memory.cells.erase(c.pre+k); // absent unused formal
        if(traced)c.on_row=[&](U pc){if(pc==0x42041D5F){check(c.cpu.reg(R::Esi).read()==c.a.result,"independent literal decoded ESI before TEST");check(flags_of(c.flags)==FlagBits{c.a.ror_known,c.a.ror_value},"independent transient ROR condition literals");}if(pc==0x42041D61)check(flags_of(c.flags)==FlagBits{Logical,c.a.test_flags},"literal actual TEST before source JNE");};
        c.run(traced);if(n==0)c.final_zero();else c.final_nonzero();
    }
    for(U residue:{7u,15u}){Case c(anchors[0],residue);c.enter();c.run(true);c.final_zero();}
    // Metadata identity: MOV EDI,EDI never forces unavailable incoming EDI.
    {Case c(anchors[0]);c.enter();c.run(false);rejected([&]{(void)c.cpu.reg(R::Edi).read();},"identity EDI remains unavailable without invented read/write");c.no_unused();}
}
void target_and_current_phase(){constructed=true;
    {Case c;c.memory.before_write=[&](U,U){if(c.memory.site==0x42041D6C)c.memory.checker=0xBAD0BAD0u;};c.enter();c.run(true);c.final_nonzero();check(c.targets.front()==0x70112233u&&c.memory.checker==0xBAD0BAD0u,"checker target is captured before callback during actual CALL return-slot store");}
    {Case c;c.memory.before_read=[&](U at,U){if(at==Cookie&&c.memory.cookie_reads==2)c.cpu.define_register(R::Esi,0xDEADBEEF);};c.enter();c.run(true);c.final_nonzero();check(c.targets.front()==0x70112233u,"XOR uses retained old ESI across second-cookie callback");}
    {Case c;const U relocated=c.S+0x1000u,newformal=0x55667788u,newsi=0x12344321u,newbp=0x10203040u;
        c.on_checker=[&](const Context&,Phase& p){c.handler_target=0x70334455u;p.gp[R::Esi]=c.handler_target;p.gp[R::Esp]=relocated;p.gp[R::Ebp]=relocated+0x80;
            c.memory.put(c.pre,0xDEAD1234u);c.memory.put(c.S-12,0xBADC0DEu);c.memory.put(relocated,newformal);c.memory.put(relocated+4,newsi);c.memory.put(relocated+8,newbp);c.memory.put(relocated+12,c.call.return_eip);};
        c.on_handler=[&](const Context& context,Phase&){check(context_word(context,context.native.call.entry_esp+4)==newformal,"handler sees current relocated formal after checker modifies stack");};
        c.enter();c.run(true);c.final_nonzero(relocated+16,newformal,newsi,newbp);check(c.handler_call.pre_call_esp==relocated&&c.memory.peek(c.pre)==0xDEAD1234u,"checker changes physical stack and original formal without rollback");
    }
    {Case c;c.on_handler=[&](const Context& context,Phase&){check(number(context.entry_fp.read_field(cw,0,2))==0x027F,"handler entry FP view binds checker-return phase only");c.flags.apply({All,0x895,0});c.cpu.define_register(R::Eax,0xBAD0BAD0u);const auto b=bytes(0x037F,2);c.fp.write_field(cw,0,b);};
        c.enter();c.run(true);c.final_nonzero();check(number(c.fp.read_field(cw,0,2))==0x0B7F&&number(c.fp.read_field(mxcsr,0,4))==0x5F80,"retained FP data comes from exact handler returned phase without numeric execution");
        check(c.inputs.fp_queries.size()==3&&c.inputs.fp_queries[0][0]==c.checker_call.phase.ordinal&&c.inputs.fp_queries[1][0]==c.handler_call.phase.ordinal,"current FP fields distinguish checker and handler identities");check(c.cpu.reg(R::Edx).read()==0xDDEE0011u,"unmodified caller EDX remains actual handler return GP");}
    constructed=false;
}
void input_and_store_prefixes(){constructed=true;
    for(auto spec:std::array<std::pair<U,Bad>,4>{{{Cookie,Bad::Short},{Encoded,Bad::Long},{Checker,Bad::Short},{Checker,Bad::Throw}}}){
        Case c;c.memory.bad_at=spec.first;c.memory.bad=spec.second;c.enter();rejected([&]{c.run(true);},"exact checked DWORD global rejects short/oversized/throw capture");check(c.calls==0,"failed pre-call input invokes neither external binding");
        check(c.cpu.reg(R::Esp).read()==(spec.first==Cookie?c.S-4:spec.first==Encoded?c.S-8:c.S-12),"failed acquisition retains exact completed source stack prefix");c.no_unused();}
    {Case c;c.memory.bad_at=c.pre;c.memory.bad=Bad::Long;c.enter();rejected([&]{c.run(true);},"physical formal requires exactly four bytes");check(c.calls==0&&c.cpu.reg(R::Esp).read()==c.S-8,"bad formal has not PUSHed or called");}
    for(U site:{0x42041D67u,0x42041D6Cu})for(U prefix=0;prefix<4;++prefix){Case c;c.enter();c.memory.fail_store_site=site;c.memory.prefix=prefix;
        rejected([&]{c.run(true);},"representative source PUSH and CALL retain every checked byte-failure prefix");
        const U at=site==0x42041D67u?c.S-12:c.S-16;const auto expected=bytes(site==0x42041D67u?c.formal:0x42041D72u);
        for(U n=0;n<4;++n)check(c.memory.cells.at(at+n)==(n<prefix?expected[n]:0xA5u),"failed DWORD store has only completed byte prefix");
        check(c.cpu.reg(R::Esp).read()==at+4&&c.calls==0,"failed PUSH/CALL publishes no ESP advance or joint binding");check(flags_of(c.flags)==FlagBits{Logical,c.a.test_flags},"failed stack publication retains completed TEST conditions");check(c.inputs.fp_queries.empty()&&c.inputs.gp_queries.empty(),"pre-call store failure requests no joint FP/GP effects");c.no_unused();}
    {Case c;c.enter();c.memory.fail_store_site=0x42041D44u;c.memory.prefix=2;rejected([&]{c.run(true);},"initial savedEBP checked store can fail partially");check(c.cpu.reg(R::Esp).read()==c.S&&c.cpu.reg(R::Ebp).read()==c.saved_bp&&c.memory.cookie_reads==0,"initial PUSH failure precedes frame setup/cookie acquisition");}
    constructed=false;
}
void operand_snapshots(){constructed=true;
    for(bool change_destination:{true,false}){Case c;c.seed_pending();c.inputs.gp_action=[&](R r){if(change_destination&&r==R::Ecx)c.cpu.define_register(R::Esi,0xDEADBEEF);if(!change_destination&&r==R::Esi)c.cpu.define_register(R::Ecx,31);};
        c.on_row=[&](U pc){if(pc==0x42041D5D){c.cpu.reg(R::Ecx)=*c.pending_count;c.cpu.reg(R::Esi)=*c.pending_destination;}if(pc==0x42041D5F){check(c.cpu.reg(R::Esi).read()==0x60000000u,"ROR captures both operand descriptors before callback acquisition");check(c.cpu.reg(R::Ecx).read()==(change_destination?2u:31u),"ROR does not roll back unrelated returned count mutation");check(flags_of(c.flags)==FlagBits{0x0C5,0x84},"constructed count2 retains source SF/PF/ZF and unknown OF");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==0,"isolated ROR boundary stops before external calls");}
    {Case c;c.seed_pending();c.inputs.phases.begin()->second.gp[R::Ecx]=32;c.inputs.gp_action=[&](R r){if(r==R::Ecx){c.cpu.define_register(R::Esi,0x55667788u);c.flags.apply({All,0x895,0});}};
        c.on_row=[&](U pc){if(pc==0x42041D5D){c.cpu.reg(R::Ecx)=*c.pending_count;c.cpu.reg(R::Esi)=*c.pending_destination;}if(pc==0x42041D5F){check(c.cpu.reg(R::Esi).read()==0x55667788u&&flags_of(c.flags)==FlagBits{All,0x895},"masked count0 has no destination/condition copyback after count callback");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.inputs.gp_queries.size()==1&&c.inputs.gp_queries.front().second==R::Ecx,"zero rotate does not acquire old destination");}
    constructed=false;
}
void joint_failures_and_returns(){constructed=true;
    for(bool second:{false,true}){Case c;auto fail=[&](const Context&,Phase&){c.memory.put(0x120000,0xBADDCAFEu);throw UnsupportedCandidateNativeAbiPath("authored unresolved callee throw");};if(second)c.on_handler=fail;else c.on_checker=fail;c.enter();rejected([&]{c.run(true);},"unresolved callee throw leaves no guessed caller continuation");
        check(c.calls==(second?2u:1u)&&c.memory.peek(0x120000)==0xBADDCAFEu,"callee throw retains completed external writes and exact call prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"opaque throw poisons CPU");rejected([&]{(void)c.fp.read_field(cw,0,2);},"opaque throw poisons FP");rejected([&]{(void)c.flags.read(0);},"opaque throw poisons conditions");}
    {Case c;c.on_checker=[&](const Context& context,Phase&){auto foreign=context.native.call;foreign.phase.invocation^=0x100;CandidateNativeOpaqueFpCall invalid(foreign,c.cpu,c.fp,c.flags);};c.enter();rejected([&]{c.run(true);},"foreign joint identity is rejected without second CALL");check(c.calls==1,"foreign joint does not continue to handler");rejected([&]{(void)c.flags.read(0);},"foreign joint failure poisons coordinated conditions");}
    {Case c;c.on_checker=[&](const Context& context,Phase&){c.cpu.complete_opaque_call(context.native.call);};c.enter();rejected([&]{c.run(true);},"premature CPU-only completion makes outer joint stale and rejects continuation");check(c.calls==1,"stale joint has no second CALL");rejected([&]{(void)c.fp.read_field(cw,0,2);},"stale joint failure poisons FP");rejected([&]{(void)c.flags.read(0);},"stale joint failure poisons conditions");}
    {Case c(anchors[0]);c.enter();auto foreign=c.call;foreign.phase.invocation^=1;rejected([&]{fc::dispatch_runtime_math_handler_42041d42_ordinary(foreign,c.cpu,c.fp,c.flags,c.bindings);},"foreign ordinary CALL rejects before prologue");check(c.memory.events.empty(),"foreign source entry has no memory effects");}
    {Case c(anchors[0]);c.enter();c.on_row=[&](U pc){if(pc==0x42041D77)c.memory.put(c.S,0xBAD0BAD0u);};rejected([&]{c.run(true);},"RET validates current physical return word");check(c.cpu.reg(R::Esp).read()==c.S,"failed RET has not popped unexpected continuation");}
    constructed=false;
}
void captured_esp_operand_boundaries(){constructed=true;
    // Source R2 supplies row-entry SP explicitly to additive checked ABI
    // primitives. Callback mutations are preserved until a completed native
    // PUSH/CALL publishes its architectural SP result; failed writes do not
    // temporarily restore or roll back current SP.
    {Case c;const U alternate=c.S+0x200;c.memory.before_read=[&](U at,U){if(at==c.pre)c.cpu.define_register(R::Esp,alternate);};
        c.on_row=[&](U pc){if(pc==0x42041D6A){check(c.cpu.reg(R::Esp).read()==c.S-12&&c.memory.peek(c.S-12)==c.formal,"PUSH formal uses captured row-entry SP across checked-read callback");check(!c.memory.cells.contains(alternate-4),"PUSH does not follow callback-substituted SP destination");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==0,"formal callback case stops before either unresolved callee");}
    {Case c;const U alternate=c.S+0x200;c.memory.before_read=[&](U at,U){if(at==Checker)c.cpu.define_register(R::Esp,alternate);};
        c.on_checker=[&](const Context& context,Phase&){check(context.native.call.pre_call_esp==c.S-12&&context.native.call.entry_esp==c.S-16,"CALL uses captured row-entry SP across checked target acquisition");throw Stop{};};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==1&&c.memory.peek(c.S-16)==0x42041D72,"captured CALL writes original return slot before unresolved boundary stop");}
    for(bool mutate_target:{false,true}){Case c;const U alternate=c.S+0x200;
        c.inputs.gp_action=[&](R r){if(!mutate_target&&r==R::Esi)c.cpu.define_register(R::Esp,alternate);if(mutate_target&&r==R::Esp){c.cpu.define_register(R::Esi,0xDEADBEEF);c.handler_entry_si=0xDEADBEEF;}};
        c.on_handler=[&](const Context& context,Phase&){check(context.native.call.pre_call_esp==c.S-12,"CALL ESI retains SP descriptor before returned-target callback");};
        c.enter();c.run(true);c.final_nonzero();check(!c.memory.cells.contains(alternate-4),"deferred target cannot redirect CALL return slot");}
    {Case c;c.seed_pending();const U alternate=c.S+0x200;c.inputs.gp_action=[&](R r){if(r==R::Esi)c.cpu.define_register(R::Esp,alternate);};
        c.on_row=[&](U pc){if(pc==0x42041D4D)c.cpu.reg(R::Esi)=*c.pending_destination;if(pc==0x42041D4E){check(c.cpu.reg(R::Esp).read()==c.S-8&&c.memory.peek(c.S-8)==0x80000001u,"PUSH ESI retains SP before deferred GP-source acquisition");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==0,"deferred PUSH case stops at exact following row");}
    {Case c;c.seed_pending();c.inputs.gp_action=[&](R r){if(r==R::Esp)c.cpu.define_register(R::Ebp,0xDEADBEEF);};
        c.on_row=[&](U pc){if(pc==0x42041D44)c.cpu.reg(R::Esp)=*c.pending_sp;if(pc==0x42041D45){check(c.memory.peek(c.S-4)==c.saved_bp&&c.cpu.reg(R::Ebp).read()==0xDEADBEEF,"PUSH EBP captures source descriptor before resolving deferred SP without rollback");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==0,"SP callback PUSH case stops before MOV frame setup");}
    {Case c;const U source_and_destination=c.S-12;c.memory.put(source_and_destination,c.formal);
        c.on_row=[&](U pc){if(pc==0x42041D67)c.cpu.define_register(R::Ebp,source_and_destination-8);if(pc==0x42041D6A){check(c.memory.peek(source_and_destination)==c.formal&&c.cpu.reg(R::Esp).read()==source_and_destination,"PUSH captures source before its aliased destination publication");throw Stop{};}};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.calls==0,"aliased source PUSH stops at next row without inferred child behavior");}
    {Case c(anchors[3],0,true);c.memory.refresh_checker=false;c.memory.put(Checker,0x70112233u);c.memory.put(Checker+4,c.formal);
        c.on_row=[&](U pc){if(pc==0x42041D6C)c.cpu.define_register(R::Esp,Checker+4);};
        c.on_checker=[&](const Context& context,Phase&){check(context.native.call.entry_esp==Checker&&c.targets.front()==0x70112233u,"CALL captures target before return word overwrites the same address");throw Stop{};};
        c.enter();bool stopped=false;try{c.run(true);}catch(const Stop&){stopped=true;}check(stopped&&c.memory.peek(Checker)==0x42041D72,"target-slot alias retains actual CALL return word, no target reread");}
    {Case c;const U alternate=c.S+0x200;bool entered=false;
        c.memory.before_write=[&](U,U){if(c.memory.site==0x42041D6C&&!entered){entered=true;c.cpu.define_register(R::Esp,alternate);(void)c.cpu.begin_call(0x69002000,5);}};
        c.enter();rejected([&]{c.run(true);},"captured CALL rejects reentrant structural call-registry mutation");
        check(c.calls==0&&c.cpu.reg(R::Esp).read()==alternate-4,"rejected call ticket does not roll back callback-created current CALL");
        check(c.memory.peek(alternate-4)==0x69002005&&c.memory.peek(c.S-16)==0x42041D72,"structural rejection retains completed callback and outer checked byte writes");}
    for(U site:{0x42041D67u,0x42041D6Cu}){Case c;const U alternate=c.S+0x200;
        c.memory.before_read=[&](U at,U){if(at==(site==0x42041D67u?c.pre:Checker))c.cpu.define_register(R::Esp,alternate);};
        c.enter();c.memory.fail_store_site=site;c.memory.prefix=2;rejected([&]{c.run(true);},"captured-SP publication can fail after read callback mutates current SP");
        const U at=site==0x42041D67u?c.S-12:c.S-16;const auto expected=bytes(site==0x42041D67u?c.formal:0x42041D72u);
        for(U n=0;n<4;++n)check(c.memory.cells.at(at+n)==(n<2?expected[n]:0xA5u),"callback failure retains exact original-address checked store prefix");
        check(c.cpu.reg(R::Esp).read()==alternate&&c.calls==0,"failed captured-SP store preserves callback live SP and issues no joint call");}
    constructed=false;
}
void call_record_preflight_allocation(){constructed=true;
    // The private Win32 MSVC build's single outer record has vector capacity1.
    // Arm after the CALL6 target read and all test bookkeeping, not before any
    // observer/vector allocation. The next source allocation is reserve(2).
    Case c;c.memory.events.reserve(64);c.memory.buffer.reserve(8);
    allocation_fault::wanted=2*sizeof(CandidateNativeCallBoundary);allocation_fault::hits=0;
    c.memory.after_read=[&](U at,U){if(at==Checker)allocation_fault::armed=true;};
    c.enter();bool caught=false;try{c.run(true);}catch(const std::bad_alloc&){caught=true;}catch(...){allocation_fault::armed=false;throw;}allocation_fault::armed=false;c.memory.after_read={};
    check(caught&&allocation_fault::hits==1,"new CALL reserves its record before checked external write");
    std::vector<U> globals,writes;for(const auto& e:c.memory.events){if(e.write)writes.push_back(e.at);else if(e.at==Cookie||e.at==Encoded||e.at==Checker)globals.push_back(e.at);}
    check(globals==std::vector<U>{Cookie,Encoded,Cookie,Checker},"allocation failure follows complete current target-read prefix");
    check(writes==std::vector<U>{c.S-4,c.S-8,c.S-12}&&c.calls==0,"preflight allocation failure writes no CALL return slot and invokes no binding");
    check(c.cpu.reg(R::Esp).read()==c.S-12&&c.cpu.primitive_context(c.call).call.phase==c.call.phase,"allocation failure leaves physical SP/current issued ticket intact");
    const auto next=c.cpu.begin_call_with_captured_esp(0x69003000,6,c.S-12);
    check(next.phase.ordinal==c.call.phase.ordinal+1,"failed record allocation has not consumed the next CALL ordinal");c.no_unused();constructed=false;
}
void coverage(){const std::set<U> expected{0x42041D42,0x42041D44,0x42041D45,0x42041D47,0x42041D4D,0x42041D4E,0x42041D54,0x42041D57,0x42041D5D,0x42041D5F,0x42041D61,0x42041D63,0x42041D65,0x42041D67,0x42041D6A,0x42041D6C,0x42041D72,0x42041D74,0x42041D75,0x42041D76,0x42041D77};check(ordinary_rows==expected,"ordinary selected caller with constructed normal callee captures covers exact21 rows");for(U pc:constructed_rows)check(expected.contains(pc),"adversarial cases add no unselected row");}
}
int main(){using namespace dispatch_test;try{stage="literal caller anchors";literals();stage="current joint effects";target_and_current_phase();stage="checked input/store prefixes";input_and_store_prefixes();stage="operand metadata snapshots";operand_snapshots();stage="joint failures/current returns";joint_failures_and_returns();stage="captured ESP operand boundaries";captured_esp_operand_boundaries();stage="CALL record preflight allocation";call_record_preflight_allocation();stage="coverage";coverage();std::cout<<"Handler dispatch: "<<checks<<" authored checks passed; conditional caller rows "<<ordinary_rows.size()<<"; constructed row subset "<<constructed_rows.size()<<"; native kernels0\n";return 0;}catch(const std::exception& e){std::cerr<<"Dispatch "<<stage<<" after "<<checks<<": "<<e.what()<<'\n';return 1;}}
