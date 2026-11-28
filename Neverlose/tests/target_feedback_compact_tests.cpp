#include "fc/target_feedback_compact.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
unsigned checks{};
void check(bool v,const char* m){++checks;if(!v)throw std::runtime_error(m);}
struct Failure{};
struct Effects final:fc::TargetFeedbackCompactEffects{
    std::uint32_t owner{0x100000},context{0x200000},target{3};
    fc::TargetFeedbackPointerVector supplied{0x800,0x800,0x880};
    std::map<std::uint32_t,std::uint32_t> words;
    std::map<std::uint32_t,std::uint8_t> bytes;
    std::vector<std::string> events;
    std::vector<std::array<std::uint32_t,2>> released;
    std::vector<std::uint32_t> entry_tokens;
    std::uint32_t observed_slot{};
    std::size_t fail_index{static_cast<std::size_t>(-1)};
    std::function<void(const std::string&)> hook;
    void event(std::string e){events.push_back(e);if(hook)hook(e);if(events.size()-1==fail_index)throw Failure{};}
    std::uint32_t owner_base()override{event("owner");return owner;}
    void collect_414c3840(std::uint32_t slot,fc::TargetFeedbackPointerVector& out,std::uint32_t c,std::uint32_t option)override{
        check(out.begin==0&&out.end==0&&out.capacity==0,"collector output was not three initial zero DWORDs");
        // Independent native SHL6 + scaled-index4 oracle, not the controller's
        // multiplication constant. The stride is68 decimal, not0x68.
        check(slot==owner+(target<<6)+(target<<2)&&c==context&&option==0,"collector lost wrapped same-target slot/context/zero option");
        observed_slot=slot;
        out=supplied;event("collect");
    }
    std::uint32_t read_word(std::uint32_t address)override{
        event("w"+std::to_string(address));const auto i=words.find(address);
        if(i==words.end())throw fc::UnsupportedTargetFeedbackCompactPath("fixture word unavailable");return i->second;
    }
    std::uint8_t read_byte(std::uint32_t address)override{
        event("b"+std::to_string(address));const auto i=bytes.find(address);
        if(i==bytes.end())throw fc::UnsupportedTargetFeedbackCompactPath("fixture byte unavailable");return i->second;
    }
    void release_41da7be5(std::uint32_t allocation,std::uint32_t size)override{
        released.push_back({allocation,size});event("release");
    }
    std::uint32_t entry(std::uint32_t state=2,std::uint32_t mode=0,std::uint8_t enabled=1,
                        std::uint8_t filter=0,std::uint32_t selection=0){
        const auto token=0x10000u+static_cast<std::uint32_t>(entry_tokens.size())*0x100u;
        words[supplied.end]=token;supplied.end+=4;entry_tokens.push_back(token);
        words[token+0x14]=state;words[token+0x10]=mode;words[token+0xC]=selection;
        bytes[token+0x1C]=enabled;bytes[token+0x1B]=filter;bytes[token+0x28]=0;
        words[token+0x3C]=words[token+0x40]=0;return token;
    }
    bool saw(char prefix,std::uint32_t address)const{
        return std::find(events.begin(),events.end(),prefix+std::to_string(address))!=events.end();
    }
    std::uint32_t run(){return fc::read_target_feedback_compact_ordinary(context,target,*this);}
};
template<class F>void unsupported(F&& f,const char* m){bool yes=false;try{f();}catch(const fc::UnsupportedTargetFeedbackCompactPath&){yes=true;}check(yes,m);}
void empty_and_wrapped_identity(){
    Effects representative;representative.supplied={};representative.run();
    check(representative.observed_slot==0x1000CCu,"target3 did not use literal68-byte stride");
    Effects wrapped;wrapped.owner=0xFFFFFFF0u;wrapped.target=0x80000001u;wrapped.supplied={};wrapped.run();
    check(wrapped.observed_slot==0x34u,"target stride/address wrap did not match literal native result");
    for(auto owner:{0u,0xFFFFFFF0u,0x7FFFFFFFu})for(auto target:{0u,1u,0x80000001u,0xFFFFFFFFu}){
        Effects e;e.owner=owner;e.target=target;e.supplied={};
        check(e.run()==0&&e.events==std::vector<std::string>{"owner","collect"}&&e.released.empty(),"empty null vector fabricated a result or release");
    }
    Effects allocated;check(allocated.run()==0&&allocated.released==std::vector<std::array<std::uint32_t,2>>{{0x800,0x80}},"allocated empty vector skipped capacity-sized normal release");
    Effects no_match;const auto zero=no_match.entry(0,1,0x80);const auto disabled=no_match.entry(2,1,0);
    no_match.bytes.erase(zero+0x1C);
    check(no_match.run()==0&&!no_match.saw('b',zero+0x1C)&&!no_match.saw('b',disabled+0x28),"first relevant scan lost state/enable short circuit");
}
void raw_override_and_first_relevant(){
    for(auto value:{0u,1u,2u,0x80000000u,0xFFFFFFFFu,0xDEADBEEFu}){
        Effects e;e.entry(2,0,0);e.entry(0,0,0x80);const auto chosen=e.entry(3,0,0x80);e.entry();
        e.bytes[chosen+0x28]=0x80;e.words[chosen+0x30]=value;
        check(e.run()==value,"marked entry30 raw DWORD was normalized to Boolean");
        check(!e.saw('w',chosen+0x3C)&&!e.saw('w',e.entry_tokens.back()+0x14),"raw override did not stop before pairs/later entries");
        check(e.released.size()==1,"raw override skipped normal release");
    }
    Effects selected;const auto first_enabled=selected.entry(0,1);selected.entry(4,1);
    check(selected.run()==1&&selected.saw('w',first_enabled+0x14),"second scan incorrectly reused first nonzero-state entry instead of first enabled entry");
}
void exact_pair_special_case(){
    for(auto size:{0u,4u,7u,8u,9u,0xFFFFFFF8u})for(auto first:{0u,1u,2u}){
        Effects e;const auto token=e.entry();e.words[token+0x3C]=0xB000;e.words[token+0x40]=0xB000+size;e.words[0xB000]=first;
        check(e.run()==static_cast<std::uint32_t>(size==8&&first==1),"pair special case did not require wrapped byte-size8 and raw first DWORD1");
        check(e.saw('w',0xB000)==(size==8),"pair first word was read for a non-eight-byte vector");
    }
    Effects wrapped;const auto token=wrapped.entry();wrapped.words[token+0x3C]=0xFFFFFFFCu;wrapped.words[token+0x40]=4;wrapped.words[0xFFFFFFFCu]=1;
    check(wrapped.run()==1,"pair byte-length subtraction was not modulo32");
}
void prefix_stop_and_signed_count(){
    for(unsigned special=0;special<=4;++special){
        Effects e;
        for(unsigned i=0;i<special;++i){e.entry(4+(i&1u),1);e.entry(4,0,0);}
        e.entry();e.entry();e.entry();
        check(e.run()==static_cast<std::uint32_t>(special<=2),"enabled state4/5 prefix count or signed>2 cutoff changed");
    }
    Effects stop;stop.entry(4,1);stop.entry(2,0);stop.entry(4,1);stop.entry(5,1);stop.entry(4,1);stop.entry();stop.entry();
    check(stop.run()==1,"initial count continued after first enabled entry10!=1");
    Effects full_prefix;for(unsigned i=0;i<4;++i)full_prefix.entry(4,1);
    check(full_prefix.run()==0&&full_prefix.saw('w',full_prefix.entry_tokens[3]+0x14),"prefix returned after third count instead of consuming remaining enabled prefix");
    Effects first_enabled;first_enabled.entry(2,1);const auto later=first_enabled.entry(4,1);
    check(first_enabled.run()==1&&!first_enabled.saw('w',later+0x14),"first-enabled mode1/non4state early result scanned later prefix");
}
void final_predicates_and_third_match(){
    for(auto enabled:{0u,1u,0x80u})for(auto state:{0u,1u,2u,4u,5u,6u,0xFFFFFFFFu})
    for(auto mode:{0u,1u,2u,0xFFFFFFFFu})for(auto filter:{0u,1u,0x80u})for(auto selection:{0u,1u,2u,3u,0xFFFFFFFFu}){
        Effects e;e.entry();e.entry();const auto token=e.entry(state,mode,static_cast<std::uint8_t>(enabled),static_cast<std::uint8_t>(filter),selection);
        const bool qualifies=enabled!=0&&(state&0xFFFFFFFEu)!=4u&&mode!=1&&(filter==0||selection-1u<=1u);
        check(e.run()==static_cast<std::uint32_t>(qualifies),"final enabled/state/mode/byte1B/unsigned(C-1) predicate changed");
        if(enabled&&((state&0xFFFFFFFEu)!=4u)&&mode!=1)
            check(e.saw('w',token+0xC)==(filter!=0),"selectionC read was not lazy behind byte1B");
    }
    Effects third;third.entry();third.entry();third.entry();const auto unread=third.entry();third.words.erase(unread+0x14);
    check(third.run()==1&&!third.saw('w',third.supplied.begin+12),"third qualifying entry did not return before fourth pointer read");
}
void release_metadata_boundaries(){
    for(auto size:{0u,0xFFFu,0x1000u,0x1001u,0xFFFFFFFFu})for(auto slack:{0u,1u,0x1Fu}){
        Effects e;const auto token=e.entry();e.bytes[token+0x28]=1;e.words[token+0x30]=0xDEADBEEFu;
        e.supplied.capacity=e.supplied.begin+size;const auto allocation=(e.supplied.begin-4u)-slack;e.words[e.supplied.begin-4u]=allocation;
        check(e.run()==0xDEADBEEFu,"normal release corrupted raw saved result");
        check(e.released==std::vector<std::array<std::uint32_t,2>>{{size>=0x1000u?allocation:e.supplied.begin,size>=0x1000u?size+0x23u:size}},"release used end instead of capacity or changed header/slack/size arithmetic");
        check(e.saw('w',e.supplied.begin-4u)==(size>=0x1000u),"small allocation read large allocation header");
    }
    for(auto slack:{0x20u,0xFFFFFFFFu}){
        Effects e;const auto token=e.entry();e.bytes[token+0x28]=1;e.words[token+0x30]=7;e.supplied.capacity=e.supplied.begin+0x1000;
        e.words[e.supplied.begin-4u]=(e.supplied.begin-4u)-slack;
        unsupported([&]{(void)e.run();},"invalid allocation slack did not surface terminal42028CEF");
        check(e.released.empty()&&e.saw('w',token+0x30),"terminal boundary released allocation or ran before decision read");
    }
    Effects wrap;wrap.supplied={0xFFFFFFF8u,0xFFFFFFF8u,0x1008u};wrap.words[0xFFFFFFF4u]=0xFFFFFFF0u;
    check(wrap.run()==0&&wrap.released==std::vector<std::array<std::uint32_t,2>>{{0xFFFFFFF0u,0x1033u}},"release address/capacity subtraction wrap changed");
}
void dependency_failures_stop_without_guessed_cleanup(){
    Effects baseline;baseline.entry(4,1);baseline.entry();baseline.entry();baseline.entry();check(baseline.run()==1,"failure fixture baseline");
    for(std::size_t failure=0;failure<baseline.events.size();++failure){
        Effects e;e.entry(4,1);e.entry();e.entry();e.entry();e.fail_index=failure;bool failed=false;
        try{(void)e.run();}catch(const Failure&){failed=true;}
        check(failed&&e.events.size()==failure+1,"dependency exception was swallowed or work continued");
        check(e.released.size()==static_cast<std::size_t>(baseline.events[failure]=="release"),"exception path invented cleanup/native unwind");
    }
    Effects absent;const auto token=absent.entry();absent.words.erase(token+0x14);
    unsupported([&]{(void)absent.run();},"undefined sequence word became ordinary false");
    check(absent.released.empty(),"missing input invented exception cleanup");
}
}
int main(){
    try{empty_and_wrapped_identity();raw_override_and_first_relevant();exact_pair_special_case();prefix_stop_and_signed_count();
        final_predicates_and_third_match();release_metadata_boundaries();dependency_failures_stop_without_guessed_cleanup();
        std::cout<<"target compact feedback: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"target compact feedback failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
}
