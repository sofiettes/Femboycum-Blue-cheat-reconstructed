#include "fc/candidate_context_lookup_native.hpp"
#include "fc/candidate_context_generator.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <vector>

namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Phase=fc::CandidateNativeCallPhase;using Call=fc::CandidateNativeCallBoundary;
using Context=fc::CandidateNativePrimitiveCallContext;
std::size_t checks{}; const char* stage="initial";
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
struct Missing final:std::runtime_error{Missing():std::runtime_error("missing authored native lookup input") {}};
using Blocks=std::map<U,std::vector<std::uint8_t>>;
std::span<std::uint8_t> raw(Blocks& blocks,U token,U count) {
    for(auto& [base,bytes]:blocks)
        if(token>=base&&W(token)-base+count<=bytes.size())return {bytes.data()+token-base,count};
    throw Missing();
}
std::span<const std::uint8_t> raw(const Blocks& blocks,U token,U count) {
    for(const auto& [base,bytes]:blocks)
        if(token>=base&&W(token)-base+count<=bytes.size())return {bytes.data()+token-base,count};
    throw Missing();
}
U decode(std::span<const std::uint8_t> bytes){U word;std::memcpy(&word,bytes.data(),4);return word;}
std::array<std::uint8_t,4> encode(U word){return {static_cast<std::uint8_t>(word),static_cast<std::uint8_t>(word>>8),static_cast<std::uint8_t>(word>>16),static_cast<std::uint8_t>(word>>24)};}
void put(fc::CandidateStorageEffects& memory,U token,U word){const auto bytes=encode(word);memory.write_bytes(token,bytes);}
U word(fc::CandidateStorageEffects& memory,U token){return decode(memory.read_bytes(token,4));}
using Key=std::pair<W,W>;
Key key(Phase phase){return {phase.invocation,phase.ordinal};}
struct Snapshot{Blocks blocks;std::array<U,8> registers;};
struct Fixture final:fc::CandidateStorageEffects,fc::CandidateEntryCollectionEffects,
    fc::CandidateContextLookupNativeEffects,fc::CandidateContextGeneratorCalls,
    fc::CandidateEntryStateEffects,fc::CandidateNativeAbiInputs {
    static constexpr U parent_sp=0x100000,context=0x200000,other_context=0x202000;
    static constexpr U peb=0x400000,entity=0x520000,entity_table=0x530000;
    static constexpr U actor=0x540000,actor_table=0x550000,network_table=0x560000;
    static constexpr U clock=0x570000,records=0x580000,cookie=0xC37A519D;
    static constexpr U original_bp=0xB1B10001,original_bx=0xB2B20002;
    static constexpr U original_di=0xB3B30003,original_si=0xB4B40004;
    Blocks blocks;
    std::map<Key,Snapshot> snapshots;
    std::vector<std::pair<U,U>> reads,writes;
    std::vector<std::pair<Phase,R>> register_queries;
    std::vector<std::array<U,4>> byte_queries;
    std::vector<U> calls,operand_reads;
    std::array<U,4> captured_entity{};
    std::array<U,3> captured_actor{},captured_network{};
    std::function<void(Fixture&,const Context&)> entity_hook,actor_hook,network_hook;
    std::optional<U> missing_read,short_read;
    std::optional<R> missing_register;
    U body_sp{},returned_sp{},returned_context=context,returned_limit{};
    U entity_result=actor,network_result=3,operand=entity,returned_actor=actor;
    std::uint8_t actor_result=0x80;
    Call entry{};
    U pebs{},frames{};
    std::array<U,3> reached_frame{};
    bool reject_pre_call_argument_read{},entity_argument_pushed{},throw_entity{};

    void map(U token,U count,std::uint8_t value=0){check(blocks.emplace(token,std::vector<std::uint8_t>(count,value)).second,"unique fixture block");}
    U at(U token)const{return decode(raw(blocks,token,4));}
    void set(U token,U value){const auto bytes=encode(value);auto out=raw(blocks,token,4);std::copy(bytes.begin(),bytes.end(),out.begin());}
    void set_byte(U token,std::uint8_t value){raw(blocks,token,1)[0]=value;}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw std::runtime_error("legacy mutable binding is forbidden in native lookup fixture");}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        reads.emplace_back(token,count);
        if(missing_read&&token==*missing_read)throw Missing();
        if(reject_pre_call_argument_read&&entity_argument_pushed&&calls.empty()&&token==body_sp-4)throw Missing();
        const auto bytes=raw(static_cast<const Blocks&>(blocks),token,count);
        return short_read&&token==*short_read?bytes.first(count-1):bytes;
    }
    void write_bytes(U token,std::span<const std::uint8_t> bytes)override{
        writes.emplace_back(token,static_cast<U>(bytes.size()));
        if(token==body_sp-4&&bytes.size()==4)entity_argument_pushed=true;
        auto out=raw(blocks,token,static_cast<U>(bytes.size()));
        std::copy(bytes.begin(),bytes.end(),out.begin());
    }
    U allocate_41da7b7c(U)override{throw Missing();}
    void copy_4200c9a0(U,U,U)override{throw Missing();}
    void dispose_41da7be5(U,U)override{throw Missing();}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Missing();}
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent)override{++frames;reached_frame={callee,site,parent};throw Missing();}
    U thread_epoch(U)override{throw Missing();}
    U peb_object()override{++pebs;return peb;}
    U actor_index_virtual28(U)override{throw Missing();}
    U integer_virtual34(U)override{throw Missing();}
    U float_virtual30_return_bits(U)override{throw Missing();}
    U context_41343b20(U)override{throw Missing();}
    U history_index_413341e0(U,U)override{throw Missing();}
    U history_4135f0e0(U,U)override{throw Missing();}
    U fallback_414f2d80_eax()override{throw Missing();}
    void format_41bc0660(U,U,U,U)override{throw Missing();}
    void fill_4200cf20(U,std::uint8_t,U)override{throw Missing();}
    U instruction_operand_word(U cell)override{operand_reads.push_back(cell);if(cell!=0x4135F366)throw Missing();return operand;}
    U entity_list_virtual0c_from_target(U,U,U,U)override{throw Missing();}
    U entity_list_virtual10_from_target(U,U,U,U)override{throw Missing();}
    std::uint8_t actor_virtual278_al_from_target(U,U,U)override{throw Missing();}
    U actor_index_virtual28_from_target(U,U,U)override{throw Missing();}
    U resource_virtual08_from_target(U,U,U,U)override{throw Missing();}
    void surface_virtual10_from_target(U,U,U,U,U,U,U,U)override{throw Missing();}
    void trace_virtual14_from_target(U,U,U,U,U,U,U)override{throw Missing();}
    U fmod_42031040_binary32(double,double)override{throw Missing();}
    U convar_integer_virtual34_from_target(U,U,U)override{throw Missing();}
    std::uint8_t engine_virtual174_al_from_target(U,U,U)override{throw Missing();}
    U sin_420338d0_binary32(double)override{throw Missing();}
    U cos_42030390_binary32(double)override{throw Missing();}
    void capture(const Context& call){
        snapshots[key(call.call.phase)]={blocks,{0xC1C10001,returned_context,returned_actor,returned_limit,returned_sp,0xEAEAEAEA,0xECECECEC,0xEDEDEDED}};
    }
    void redirect_frame(const Context& call,U stack){
        returned_sp=stack;
        put(call.storage,stack+0xC,cookie^stack);
        put(call.storage,stack+0x10,original_si);put(call.storage,stack+0x14,original_di);
        put(call.storage,stack+0x18,original_bx);put(call.storage,stack+0x1C,original_bp);
        put(call.storage,stack+0x20,entry.return_eip);
    }
    U entity_virtual0c_from_target(U receiver,U table,U target,U index,const Context& call)override{
        calls.push_back(call.call.instruction);captured_entity={receiver,table,target,index};
        check(word(call.storage,call.call.entry_esp)==0x4135F396,"entity backend sees own actual CALL word");
        if(entity_hook)entity_hook(*this,call);
        if(throw_entity)throw Missing();
        capture(call);return entity_result;
    }
    std::uint8_t actor_virtual278_al_from_target(U receiver,U table,U target,const Context& call)override{
        calls.push_back(call.call.instruction);captured_actor={receiver,table,target};
        check(word(call.storage,call.call.entry_esp)==0x4135F3D4,"actor backend sees own actual CALL word");
        if(actor_hook)actor_hook(*this,call);
        capture(call);return actor_result;
    }
    U actor_network_virtual28_from_target(U receiver,U table,U target,const Context& call)override{
        calls.push_back(call.call.instruction);captured_network={receiver,table,target};
        check(word(call.storage,call.call.entry_esp)==0x4135F3E8,"network backend sees own actual CALL word");
        if(network_hook)network_hook(*this,call);
        capture(call);return network_result;
    }
    std::span<const std::uint8_t> stack_bytes_after_call(Phase phase,U token,U count)override{
        byte_queries.push_back({static_cast<U>(phase.ordinal),token,count,0});
        return raw(static_cast<const Blocks&>(snapshots.at(key(phase)).blocks),token,count);
    }
    U register_after_call(Phase phase,R reg)override{
        register_queries.emplace_back(phase,reg);
        if(missing_register&&reg==*missing_register)throw Missing();
        return snapshots.at(key(phase)).registers[static_cast<std::size_t>(reg)];
    }
    U exception_chain_head_at_entry()override{throw Missing();}
    U exception_chain_head_after_call(Phase)override{throw Missing();}
    Fixture(){
        map(parent_sp-0x4000,0x8000,0xA5);map(context,0x4000,0xD3);
        map(peb,0x100);map(entity,0x10);map(entity_table,0x20);map(actor,0x1000);
        map(actor_table,0x300);map(network_table,0x40);map(clock,0x100);map(records,0x1000);
        map(0x7FFE0000,0x400,0x7D);map(0x42262700,4);map(0x4223CA04,4);
        set(0x42262700,cookie);set(0x4223CA04,clock);set(clock+0x18,64);set(peb+0xA8,0x20);
        set(entity,entity_table);set(entity_table+0xC,0xCAFE000C);
        set(actor,actor_table);set(actor+8,network_table);set(actor_table+0x278,0xCAFE0278);set(network_table+0x28,0xCAFE0028);
        seed_context(context,5);seed_context(other_context,5);
        set_byte(records+1,1);set_byte(records+2*56+1,0x80);set_byte(records+4*56+1,0xFF);
    }
    void seed_context(U token,U count){
        set(token+4,3);set(token+0xD0C,3);set(token+0xEE4,0xD3D3D3D3);
        set(token+0xCE0,3);set(token+0xCE4,2);set(token+0xCE8,1);
        set(token+0xF3C,records);set(token+0xF40,records+count*56);
    }
    Call begin(fc::CandidateNativeAbiState& abi,U requested){
        returned_limit=requested;
        abi.define_register(R::Esp,parent_sp);abi.define_register(R::Ebp,original_bp);
        abi.define_register(R::Ebx,original_bx);abi.define_register(R::Edi,original_di);
        abi.define_register(R::Esi,original_si);abi.define_register(R::Ecx,context);
        abi.push_word(requested);entry=abi.begin_call(0x41478619,5);
        body_sp=entry.entry_esp-0x20;returned_sp=body_sp;return entry;
    }
    void run(fc::CandidateNativeAbiState& abi){
        fc::CandidateContextGeneratorComponents components{*this,*this};
        fc::find_candidate_history_with_abi_baseline_ordinary(entry,abi,*this,*this,components,*this);
    }
};
fc::CandidateNativeStackBounds bounds(){return {Fixture::parent_sp-0x4000,Fixture::parent_sp+0x4000,"authored complete redirected CPU-stack-address envelope"};}
template<class F>void missing(F&& f){bool caught{};try{f();}catch(const Missing&){caught=true;}check(caught,"expected actual missing input failure");}
template<class F>void unsupported(F&& f){bool caught{};try{f();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,"expected explicit native unsupported boundary");}

void primitive_and_return_paths(){
    for(U requested:std::array<U,4>{0,0xFFFFFFFFu,1,4})for(U route=0;route<3;++route){
        Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,101+requested+route);
        f.begin(abi,requested);
        if(route==0)f.entity_result=0;
        if(route==1)f.actor_result=0;
        f.run(abi);
        const U expected=static_cast<std::int32_t>(requested)<=0?0:requested==1?Fixture::records:Fixture::records+2*56;
        check(abi.reg(R::Eax).read()==expected,"native reverse scan returns latest flagged candidate within actual limit");
        check(f.at(Fixture::context+0xEE4)==(route==2?Fixture::actor:0),"actor cache is written on each route before limit exits");
        check(f.calls.size()==route+1&&f.frames==0&&f.pebs==1,"only reached actual virtual calls, no invented frame acquisition");
        check(abi.reg(R::Esp).read()==Fixture::parent_sp&&abi.reg(R::Ebp).read()==Fixture::original_bp&&
            abi.reg(R::Ebx).read()==Fixture::original_bx&&abi.reg(R::Edi).read()==Fixture::original_di&&abi.reg(R::Esi).read()==Fixture::original_si,
            "lookup owns exact four POPs and native RET4");
        check(f.captured_entity==std::array<U,4>{Fixture::entity,Fixture::entity_table,0xCAFE000C,3},"entity target and index captured from real source cells");
        check(f.operand_reads==std::vector<U>{0x4135F366},"lookup consumes exact surviving runtime operand");
    }
}
void partial_al_without_unused_eax(){
    for(std::uint8_t result:std::array<std::uint8_t,4>{0,1,0x80,0xFF}){
        Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,201+result);
        f.begin(abi,0);f.actor_result=result;f.missing_register=R::Eax;f.run(abi);
        check(abi.reg(R::Eax).read()==0,"zero requested lookup still completes actual actor path");
        check(std::none_of(f.register_queries.begin(),f.register_queries.end(),[](const auto& item){return item.second==R::Eax;}),
            "TEST AL never requests unused full returned EAX or its upper bits");
        check(f.calls.size()==(result?3u:2u),"raw AL bits govern only the reached network call");
    }
}
void actual_returned_stack_and_context(){
    Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,301);f.begin(abi,4);
    f.entity_hook=[](Fixture& self,const Context& call){self.returned_context=Fixture::other_context;self.returned_limit=1;self.redirect_frame(call,Fixture::parent_sp+0x100);};
    f.run(abi);
    check(f.at(Fixture::context+0xEE4)==0xD3D3D3D3&&f.at(Fixture::other_context+0xEE4)==Fixture::actor,
        "post-call actual ESI redirects cache and record accesses without stale context fallback");
    check(abi.reg(R::Eax).read()==Fixture::records,"post-call actual EBP controls scan instead of original requested argument");
    check(abi.reg(R::Esp).read()==Fixture::parent_sp+0x128,"cookie, POPs and RET4 use shifted actual returned ESP");
    check(f.at(Fixture::parent_sp+0xFC)==0x4135F4ED,"closed cookie CALL uses shifted physical stack");
    check(abi.reg(R::Esi).read()==Fixture::original_si&&abi.reg(R::Ebp).read()==Fixture::original_bp,"redirected saved cells control final GP restoration");
}
void target_and_argument_timing(){
    Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,401);f.begin(abi,0);
    f.set(Fixture::entity,f.body_sp-0x10);f.set(f.body_sp-4,0xDEAD000C);f.entity_result=0;
    f.run(abi);
    check(f.captured_entity[1]==f.body_sp-0x10&&f.captured_entity[2]==3,"implicit target is loaded after preceding PUSH overwrites its aliased cell");
    Fixture before;fc::CandidateNativeAbiState another(before,bounds(),before,403);before.begin(another,0);
    before.operand=before.body_sp-4;before.set(before.operand,Fixture::entity_table);before.entity_result=0;
    before.reject_pre_call_argument_read=true;before.run(another);
    check(before.captured_entity==std::array<U,4>{before.body_sp-4,Fixture::entity_table,0xCAFE000C,3},
        "table is captured before argument PUSH, with no invented pre-CALL argument reload");
}
void returned_actor_registers(){
    Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,451);f.begin(abi,0);
    f.set(Fixture::actor+0x108,Fixture::network_table);
    f.actor_hook=[](Fixture& self,const Context&){self.returned_actor=Fixture::actor+0x100;};
    f.network_hook=[](Fixture& self,const Context&){self.returned_actor=Fixture::actor+0x200;};
    f.run(abi);
    check(f.captured_actor[0]==Fixture::actor&&f.captured_network[0]==Fixture::actor+0x108,
        "network receiver uses current returned EDI after AL predicate rather than captured original actor");
    check(f.at(Fixture::context+0xEE4)==Fixture::actor+0x200,
        "accepted actor cache uses actual network-return EDI at final MOV ECX,EDI");
}
void completed_failure_prefixes(){
    Fixture short_input;fc::CandidateNativeAbiState a(short_input,bounds(),short_input,501);short_input.begin(a,0);
    short_input.short_read=Fixture::context+4;unsupported([&]{short_input.run(a);});
    check(short_input.at(short_input.body_sp+0xC)==(Fixture::cookie^short_input.body_sp)&&short_input.calls.empty(),
        "short actor-index load retains four saved words and cookie prefix before page reads");
    Fixture missing_page;fc::CandidateNativeAbiState b(missing_page,bounds(),missing_page,503);missing_page.begin(b,0);
    missing_page.missing_read=0x7FFE0280;missing([&]{missing_page.run(b);});
    check(missing_page.calls.empty()&&missing_page.pebs==0,"missing packed page load fails before PEB and actual virtual calls");
    Fixture retained;fc::CandidateNativeAbiState retained_abi(retained,bounds(),retained,504);retained.begin(retained_abi,0);
    retained.missing_read=retained.body_sp+8;missing([&]{retained.run(retained_abi);});
    check(retained.at(retained.body_sp+8)==0x79A719&&retained.pebs==0&&retained.operand_reads.empty(),
        "forced checksum edge retains the effective MOV spill and its CMP load before PEB acquisition");
    Fixture thrown;fc::CandidateNativeAbiState c(thrown,bounds(),thrown,505);thrown.begin(c,0);thrown.throw_entity=true;
    missing([&]{thrown.run(c);});
    check(thrown.at(thrown.body_sp-8)==0x4135F396&&thrown.at(Fixture::context+0xEE4)==0xD3D3D3D3,"actual throw retains CALL prefix and leaves later cache store unreached");
    unsupported([&]{(void)c.reg(R::Esp).read();});
    Fixture bad_cookie;fc::CandidateNativeAbiState d(bad_cookie,bounds(),bad_cookie,507);bad_cookie.begin(d,0);
    bad_cookie.entity_result=0;bad_cookie.entity_hook=[](Fixture& self,const Context& call){put(call.storage,self.body_sp+0xC,0);};
    unsupported([&]{bad_cookie.run(d);});
    check(bad_cookie.at(Fixture::context+0xEE4)==0&&bad_cookie.at(bad_cookie.body_sp-4)==0x4135F4ED,
        "cookie mismatch observes fresh runtime value after own CALL and preserves prior cache store");
    Fixture ret;fc::CandidateNativeAbiState e(ret,bounds(),ret,509);ret.begin(e,0);ret.entity_result=0;
    ret.entity_hook=[](Fixture& self,const Context& call){put(call.storage,self.body_sp+0x20,0xDEADBEEF);};
    unsupported([&]{ret.run(e);});
    check(e.reg(R::Esi).read()==Fixture::original_si&&e.reg(R::Ebp).read()==Fixture::original_bp&&e.reg(R::Esp).read()==ret.body_sp+0x20,
        "outer RET corruption fails after all four actual POPs without invented cleanup");
}
void actual_index_domains_and_missing_registers(){
    for(U index:std::array<U,3>{0,0xFFFFFFFFu,65}){
        Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,601+index);f.begin(abi,0);f.network_result=index;
        unsupported([&]{f.run(abi);});
        check(f.at(Fixture::context+0xEE4)==0xD3D3D3D3&&f.calls.size()==3,"opaque index successor stops before actor cache store");
    }
    Fixture absent;fc::CandidateNativeAbiState abi(absent,bounds(),absent,611);absent.begin(abi,0);absent.entity_result=0;absent.missing_register=R::Esi;
    missing([&]{absent.run(abi);});
    check(absent.calls.size()==1&&absent.at(Fixture::context+0xEE4)==0xD3D3D3D3,"missing returned ESI has no entry-context fallback");
}
void required_real_generator_boundary(){
    Fixture f;fc::CandidateNativeAbiState abi(f,bounds(),f,701);f.begin(abi,6);
    f.seed_context(Fixture::context,0);
    missing([&]{f.run(abi);});
    check(f.frames==1&&f.reached_frame==std::array<U,3>{0x41343200,0x4135F495,f.body_sp},
        "real generator requests its pure frame after the native prefix at the exact caller site");
    check(f.at(f.body_sp-4)==6&&f.at(f.body_sp-8)==0x4135F49A,
        "lookup segment total and real generator CALL continuation remain visible");
    check(abi.reg(R::Esp).read()==f.body_sp-0x84&&abi.reg(R::Ecx).read()==Fixture::context+0xCE0&&abi.reg(R::Ebx).read()==0,
        "missing pure frame retains real generator SUB6C and incoming receiver/register prefix");
    check(f.at(f.body_sp-0xC)==6&&f.at(f.body_sp-0x10)==0&&f.at(f.body_sp-0x14)==3&&f.at(f.body_sp-0x18)==6,
        "real generator owns all four saved BP BX DI SI words before missing frame input");
}
} // namespace

int main(){
    static_assert(sizeof(void*)==4,"authored strict x86 lookup tests");
    try{stage="primitive_and_return_paths";primitive_and_return_paths();stage="partial_al_without_unused_eax";partial_al_without_unused_eax();stage="actual_returned_stack_and_context";actual_returned_stack_and_context();
        stage="target_and_argument_timing";target_and_argument_timing();stage="returned_actor_registers";returned_actor_registers();stage="completed_failure_prefixes";completed_failure_prefixes();stage="actual_index_domains_and_missing_registers";actual_index_domains_and_missing_registers();stage="required_real_generator_boundary";required_real_generator_boundary();
        std::cout<<"candidate context lookup native: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<"after "<<checks<<" in "<<stage<<": "<<error.what()<<'\n';return 1;}
}
