#include "fc/candidate_native_abi.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;
using R=CandidateNativeRegister;using Phase=CandidateNativeCallPhase;
constexpr U S=0x1800u,Old=0x11223344u,New=0xA1B2C3D4u;
std::size_t checks{},groups{},all_gp{},all_stack{};const char* stage="not started";
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn&& f){bool failed=false;try{f();}catch(const UnsupportedCandidateNativeAbiPath&){failed=true;}check(failed,"literal provider rejection propagates");}
struct Memory final:CandidateStorageEffects {
    std::array<std::uint8_t,0x1000> cells{};U native_operations{};
    std::span<std::uint8_t> bind_bytes(U address,U count)override{
        if(address<0x1000u||W(address)+count>0x2000u)throw std::runtime_error("unexpected synthetic storage extent");
        return {cells.data()+(address-0x1000u),count};
    }
    U peek(U address)const{U v=0;for(U n=0;n<4;++n)v|=U(cells.at(address-0x1000u+n))<<(8*n);return v;}
    U allocate_41da7b7c(U)override{++native_operations;throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U,U,U)override{++native_operations;throw std::runtime_error("unexpected copy");}
    void dispose_41da7be5(U,U)override{++native_operations;throw std::runtime_error("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{++native_operations;throw std::runtime_error("unexpected aligned disposal");}
};
struct Request{bool entry;std::optional<Phase> phase;U captured;};
struct Inputs final:CandidateNativeAbiInputs {
    U reply=Old;bool throw_after=false;std::function<void()> effect;
    std::vector<Request> requests;std::size_t gp{},stack{};
    U acquire(std::optional<Phase> phase){
        const U captured=reply;const bool fail=throw_after;const auto callback=effect;
        effect={};throw_after=false;requests.push_back({!phase.has_value(),phase,captured});
        if(callback)callback();
        if(fail)throw UnsupportedCandidateNativeAbiPath("literal FS0 provider failure after explicit effects");
        return captured;
    }
    U exception_chain_head_at_entry()override{return acquire(std::nullopt);}
    U exception_chain_head_after_call(Phase p)override{return acquire(p);}
    U register_after_call(Phase,R)override{++gp;throw std::runtime_error("unexpected current-GP acquisition");}
    std::span<const std::uint8_t> stack_bytes_after_call(Phase,U,U)override{++stack;throw std::runtime_error("unexpected current-stack acquisition");}
};
struct Rig {
    Memory memory;Inputs input;CandidateNativeAbiState cpu;W identity;W ordinal{};
    explicit Rig(W id):cpu(memory,{0x1000,0x2000,"explicit software-only FS0 probe stack"},input,id),identity(id){}
    Phase normal(U pc=0x42120000u){
        // This is an explicit fixture-only opaque transition. Its ESP is a
        // chosen literal; no returned register/stack preservation is inferred.
        cpu.define_register(R::Esp,S+4u);const auto call=cpu.begin_call(pc,5);
        check(call.phase.invocation==identity&&call.phase.ordinal==++ordinal,"fresh full opaque phase identity");
        check(call.entry_esp==S&&call.pre_call_esp==S+4u,"literal outside-scope CALL geometry");
        check(memory.peek(S)==pc+5u,"physical outside-scope return word");
        cpu.complete_opaque_call(call);return call.phase;
    }
    void finish(){
        check(input.gp==0&&input.stack==0,"FS0 profile acquires no GP or stack provider");
        check(cpu.reg(R::Eax).read_masked(0)==0,"provider failures do not poison ABI");
        check(memory.native_operations==0,"no native/storage primitive executes");
        all_gp+=input.gp;all_stack+=input.stack;
    }
};

void stable_entry(){
    stage="stable entry";++groups;
    W id=100;for(U value:{0u,0xFFFFFFFFu,Old}){
        Rig r(++id);r.input.reply=value;
        check(r.cpu.exception_chain_head()==value,"entry reply value");
        check(r.cpu.exception_chain_head()==value,"entry cache value including zero");
        check(r.input.requests.size()==1&&r.input.requests[0].entry,"entry provider requested once");r.finish();
    }
}
void known_source(){
    stage="known source";++groups;
    W id=110;for(U value:{0u,0xFFFFFFFFu,New}){
        Rig r(++id);r.cpu.define_exception_chain_head(value);
        check(r.cpu.exception_chain_head()==value,"known source word");
        check(r.cpu.exception_chain_head()==value&&r.input.requests.empty(),"known source never asks provider");r.finish();
    }
}
void stable_normal(){
    stage="stable normal";++groups;
    W id=120;for(U value:{0u,0xFFFFFFFFu,Old}){
        Rig r(++id);const auto p=r.normal();r.input.reply=value;
        check(r.cpu.exception_chain_head()==value,"normal reply value");
        check(r.cpu.exception_chain_head()==value,"normal cache value including zero");
        check(r.input.requests.size()==1&&r.input.requests[0].phase==p,"normal provider uses exact phase");r.finish();
    }
}
void entry_definition(){
    stage="entry definition";++groups;
    W id=130;for(U value:{0u,0xFFFFFFFFu,New}){
        Rig r(++id);r.input.effect=[&]{r.cpu.define_exception_chain_head(value);check(r.cpu.exception_chain_head()==value,"callback-installed source visible inside callback");};
        check(r.cpu.exception_chain_head()==Old,"outer entry read returns its captured reply");
        check(r.cpu.exception_chain_head()==value,"callback-installed current source survives outer read");
        check(r.input.requests.size()==1&&r.input.requests[0].entry,"source definition does not reacquire entry");r.finish();
    }
}
void normal_definition(){
    stage="normal definition";++groups;
    W id=140;for(U value:{0u,0xFFFFFFFFu,New}){
        Rig r(++id);const auto p=r.normal();
        r.input.effect=[&]{r.cpu.define_exception_chain_head(value);check(r.cpu.exception_chain_head()==value,"normal callback source definition visible");};
        check(r.cpu.exception_chain_head()==Old,"outer normal read returns captured reply");
        check(r.cpu.exception_chain_head()==value,"normal callback source word survives");
        check(r.input.requests.size()==1&&r.input.requests[0].phase==p,"old source requested once with old phase");r.finish();
    }
}
void throwing_entry_definition(){
    stage="throwing entry definition";++groups;Rig r(151);
    r.input.effect=[&]{r.cpu.define_exception_chain_head(New);};r.input.throw_after=true;
    rejected([&]{(void)r.cpu.exception_chain_head();});
    check(r.cpu.exception_chain_head()==New,"entry definition survives provider exception");
    check(r.input.requests.size()==1,"no retry after explicit known source");r.finish();
}
void throwing_normal_definition(){
    stage="throwing normal definition";++groups;Rig r(152);const auto p=r.normal();
    r.input.effect=[&]{r.cpu.define_exception_chain_head(New);};r.input.throw_after=true;
    rejected([&]{(void)r.cpu.exception_chain_head();});
    check(r.cpu.exception_chain_head()==New,"normal definition survives provider exception");
    check(r.input.requests.size()==1&&r.input.requests[0].phase==p,"failed normal request exact identity");r.finish();
}
void unavailable_retry(){
    stage="unavailable retry";++groups;Rig r(153);r.input.throw_after=true;
    rejected([&]{(void)r.cpu.exception_chain_head();});r.input.reply=New;
    check(r.cpu.exception_chain_head()==New,"retry has a separate explicit literal outcome");
    check(r.cpu.exception_chain_head()==New&&r.input.requests.size()==2,"successful retry caches without invented fallback");r.finish();
}
void independent_GP_effect(){
    stage="independent GP effect";++groups;Rig r(154);const auto p=r.normal();
    r.input.effect=[&]{r.cpu.define_register(R::Eax,New);};
    check(r.cpu.exception_chain_head()==Old,"GP effect leaves captured FS0 reply");
    check(r.cpu.exception_chain_head()==Old,"GP-only mutation permits unchanged FS source cache");
    check(r.cpu.reg(R::Eax).read()==New,"explicit GP effect survives acquisition");
    check(r.input.requests.size()==1&&r.input.requests[0].phase==p,"GP-only effect makes no extra FS query");r.finish();
}
void bounded_phase_change(){
    stage="bounded new opaque phase";++groups;Rig r(155);const auto old=r.normal();std::optional<Phase> next;
    // Narrow CPU-ABI-only profile: one valid new opaque ticket is issued and
    // completed synchronously. No FP/condition, poison, owner destruction,
    // same-source ABA, concurrency or general reentrant-call claim is made.
    r.input.effect=[&]{next=r.normal(0x42120100u);r.input.reply=New;};
    check(r.cpu.exception_chain_head()==Old,"old read returns old captured phase reply");
    check(r.cpu.exception_chain_head()==New,"new current phase does not reuse old reply");
    check(r.cpu.exception_chain_head()==New,"new phase reply caches normally");
    check(next.has_value()&&*next!=old,"new full phase differs");
    check(r.input.requests.size()==2&&r.input.requests[0].phase==old&&r.input.requests[1].phase==next,"each exact phase queried once");r.finish();
}
void overwrite_cached_source(){
    stage="overwrite cached source";++groups;Rig r(156);const auto p=r.normal();
    check(r.cpu.exception_chain_head()==Old,"original current phase initially caches");r.cpu.define_exception_chain_head(New);
    check(r.cpu.exception_chain_head()==New,"later source definition replaces cached word");
    check(r.input.requests.size()==1&&r.input.requests[0].phase==p,"later source definition causes no new provider query");r.finish();
}
} // namespace
int main(){try{
    stable_entry();known_source();stable_normal();entry_definition();normal_definition();
    throwing_entry_definition();throwing_normal_definition();unavailable_retry();
    independent_GP_effect();bounded_phase_change();overwrite_cached_source();
    check(groups==11&&all_gp==0&&all_stack==0,"exact bounded profile groups and acquisition totals");
    std::cout<<"PASS virtual FS0 capture: "<<checks<<" checks / "<<groups<<" groups / "<<all_gp<<" GP queries / "<<all_stack<<" stack queries\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL virtual FS0 capture at "<<stage<<" after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
