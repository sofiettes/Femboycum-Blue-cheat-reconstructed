#include "fc/target_feedback_collection.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value,const char* reason) { ++checks; if(!value) throw std::runtime_error(reason); }
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
struct Failure {};
struct Effects final : fc::TargetFeedbackCollectionEffects,fc::TargetFeedbackCompactEffects {
    static constexpr std::uint32_t current=0x10000,cell=0x21000,descriptor=0x22000,array=0x23000;
    std::uint32_t owner=0xF0000,actor=0x80000,offset=0x2000,atan_result=0;
    const std::uint32_t target=3;
    fc::TargetFeedbackPointerVector output{0x900,0x90C,0x980};
    fc::TargetFeedbackPointerVector* active=&output;
    std::map<std::uint32_t,std::uint8_t> memory;
    std::vector<std::uint32_t> entries,word_reads,byte_reads,classifications;
    std::vector<std::array<std::uint32_t,2>> writes,releases;
    std::vector<std::string> events;
    struct Before { fc::TargetFeedbackPointerVector output; std::vector<std::array<std::uint32_t,2>> writes; };
    std::vector<Before> before;
    std::vector<std::array<double,2>> atan_args,fmod_args;
    std::map<unsigned,std::uint32_t> fmod_results;
    std::function<void(const std::string&)> hook;
    std::size_t fail_at=static_cast<std::size_t>(-1);
    unsigned grows{},fm_calls{};
    std::uint32_t slot() const { return owner+target*68u; }
    void put(std::uint32_t address,std::uint32_t value) {
        for(unsigned i=0;i!=4;++i) memory[address+i]=static_cast<std::uint8_t>(value>>(i*8));
    }
    std::uint32_t get(std::uint32_t address) const {
        std::uint32_t result{};
        for(unsigned i=0;i!=4;++i) {
            const auto it=memory.find(address+i);
            if(it==memory.end()) throw fc::UnsupportedTargetFeedbackCollectionPath("fixture DWORD unavailable");
            result|=static_cast<std::uint32_t>(it->second)<<(i*8);
        }
        return result;
    }
    Effects() {
        put(current,0); put(current+4,0); put(current+0x60,0); put(current+0x68,0);
        put(current+0x80,0); put(current+0xB0,1);
        put(actor+offset,0); put(actor+offset+4,0);
        put(slot()+0x20,cell); put(slot()+0x2C,6); put(slot()+0x30,0);
        put(cell,descriptor); put(descriptor+4,array); put(descriptor+8,8);
    }
    std::uint32_t entry(std::uint8_t first=1,std::uint8_t second=1,std::uint8_t special=1,
        std::uint8_t flag6=0,std::uint8_t flag5=0,float angle=0,float second_angle=0) {
        const auto token=0x40000u+static_cast<std::uint32_t>(entries.size())*0x100u;
        const auto logical=get(slot()+0x2C)+static_cast<std::uint32_t>(entries.size());
        put(array+((logical&7u)*4u),token); entries.push_back(token); put(slot()+0x30,static_cast<std::uint32_t>(entries.size()));
        put(token+0xC,0); put(token+0x10,0); put(token+0x14,2);
        memory[token+0x18]=first; memory[token+0x19]=second;
        memory[token+0x1B]=flag5; memory[token+0x1C]=flag6; memory[token+0x34]=special;
        put(token+0x20,bits(angle)); put(token+0x24,bits(second_angle));
        memory[token+0x28]=0; put(token+0x30,0); put(token+0x3C,0); put(token+0x40,0);
        return token;
    }
    void event(const std::string& value) {
        events.push_back(value); before.push_back({*active,writes});
        if(hook) hook(value);
        if(events.size()-1==fail_at) throw Failure{};
    }
    std::uint32_t local_actor() override { event("actor"); return actor; }
    std::uint32_t origin_offset() override { event("origin"); return offset; }
    std::uint32_t read_word(std::uint32_t address) override {
        word_reads.push_back(address); event("word:"+std::to_string(address)); return get(address);
    }
    std::uint8_t read_byte(std::uint32_t address) override {
        byte_reads.push_back(address); event("byte:"+std::to_string(address));
        const auto it=memory.find(address);
        if(it==memory.end()) throw fc::UnsupportedTargetFeedbackCollectionPath("fixture byte unavailable");
        return it->second;
    }
    void write_word(std::uint32_t address,std::uint32_t value) override {
        event("write"); writes.push_back({address,value}); put(address,value);
    }
    std::uint32_t atan2_return_bits(double y,double x) override {
        atan_args.push_back({y,x}); event("atan2"); return atan_result;
    }
    std::uint16_t classify_float_bits(std::uint32_t value) override {
        classifications.push_back(value); event("classify");
        if((value&0x7F800000u)!=0x7F800000u) return 0;
        return (value&0x7FFFFFu)!=0?2:1;
    }
    std::uint32_t fmod_return_bits(double value,double modulus) override {
        ++fm_calls; fmod_args.push_back({value,modulus}); event("fmod");
        if(const auto found=fmod_results.find(fm_calls);found!=fmod_results.end()) return found->second;
        return bits(static_cast<float>(std::fmod(value,modulus)));
    }
    void grow_pointer_vector_412f0f50(fc::TargetFeedbackPointerVector& out,std::uint32_t position,
        std::uint32_t& value) override {
        check(&out==active&&position==out.end&&position==out.capacity,"growth receiver/position/full-vector gate differs");
        ++grows; event("grow");
        const auto count=(out.end-out.begin)/4;
        const auto next=0x3000u+grows*0x100u;
        for(std::uint32_t i=0;i<count;++i) put(next+i*4,get(out.begin+i*4));
        put(next+count*4,value); out={next,next+(count+1)*4,next+0x80};
    }
    std::uint32_t owner_base() override { event("owner"); return owner; }
    void collect_414c3840(std::uint32_t selected,fc::TargetFeedbackPointerVector& out,
        std::uint32_t context,std::uint32_t option) override {
        active=&out; check(selected==slot()&&context==current&&option==0,"compact-to-real-collector arguments differ");
        fc::collect_target_feedback_ordinary(selected,out,context,option,*this);
    }
    void release_41da7be5(std::uint32_t allocation,std::uint32_t size) override {
        event("release"); releases.push_back({allocation,size});
    }
    std::vector<std::uint32_t> result() const {
        std::vector<std::uint32_t> value;
        for(auto p=output.begin;p!=output.end;p+=4) value.push_back(get(p));
        return value;
    }
    void run(std::uint32_t optional=0) { active=&output; fc::collect_target_feedback_ordinary(slot(),output,current,optional,*this); }
    unsigned reads(std::uint32_t address) const {
        return static_cast<unsigned>(std::count(word_reads.begin(),word_reads.end(),address));
    }
};
bool equal(fc::TargetFeedbackPointerVector a,fc::TargetFeedbackPointerVector b) {
    return a.begin==b.begin&&a.end==b.end&&a.capacity==b.capacity;
}
void ring_order_and_initial_math() {
    Effects e; e.entry(); e.entry(); e.entry(); e.put(Effects::current+0x68,bits(370));
    e.put(Effects::current+0x60,bits(-380)); e.put(e.actor+e.offset,bits(10)); e.put(e.actor+e.offset+4,bits(20));
    e.put(Effects::current,bits(5)); e.put(Effects::current+4,bits(3)); e.run();
    check(e.result()==e.entries&&e.output.begin==0x900&&e.output.capacity==0x980,"collector lost original ring order/wrap or reset whole vector");
    check(e.atan_args==std::vector<std::array<double,2>>{{17,5}},"atan2 source grouping/read arguments differ");
    check(e.fmod_args==std::vector<std::array<double,2>>{{0,360},{370,360},{-380,360}},"initial angle/FSTP/wrapped difference sequence differs");
    check(e.reads(Effects::cell)==3&&e.reads(Effects::descriptor+8)==3,"descriptor/capacity was cached across ring entries");
    check(e.events[0]=="word:"+std::to_string(Effects::current+0x80)&&e.before[0].output.end==0x900,"output reset did not precede source acquisition");
    Effects empty; empty.run(); check(empty.output.end==empty.output.begin&&empty.fm_calls==3&&empty.writes.empty(),"empty ring skipped initial math or changed vector allocation");
}
void raw_flags_and_laziness() {
    for(auto bit6:{0u,1u}) for(auto bit5:{0u,1u}) for(auto a:{0u,1u,2u,255u}) for(auto b:{0u,1u,2u,255u}) {
        Effects e; e.put(Effects::current+0xB0,1u|(bit6<<6)|(bit5<<5));
        const auto token=e.entry(0x80,0,0,static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b));
        e.run(); check(e.result()==(a==bit6&&b==bit5?std::vector<std::uint32_t>{token}:std::vector<std::uint32_t>{}),"raw entry flags were normalized before equality");
        check(e.fm_calls==3,"flag18 branch performed an unused angle filter");
    }
    Effects skipped; const auto token=skipped.entry(0,1); skipped.memory.erase(token+0x1C); skipped.run();
    check(skipped.result().empty()&&skipped.reads(Effects::current+0xB0)==1,"failed first flag consumed later flags");
    Effects live; live.put(Effects::current+0xB0,0); const auto selected=live.entry(0,1,1,1,0);
    live.hook=[&](const std::string& name) { if(name=="fmod"&&live.fm_calls==3) live.put(Effects::current+0xB0,0x41); };
    live.run(); check(live.result()==std::vector<std::uint32_t>{selected},"branch flags were reread or per-entry live flags were cached");
}
void angular_and_optional_paths() {
    for(auto angle:{-350.0f,-35.0f,35.0f,std::nextafter(35.0f,100.0f),180.0f,350.0f}) {
        Effects e; e.put(Effects::current+0xB0,0); const auto token=e.entry(0,1,1,0,0,angle);
        const bool accepted=angle==-350||angle==-35||angle==35||angle==350;
        e.run(); check(e.result()==(accepted?std::vector<std::uint32_t>{token}:std::vector<std::uint32_t>{}),"wrapped35degree gate equality/order differs");
    }
    Effects optional; optional.put(0x7000,1); const auto token=optional.entry(0,0,1,0,0,100);
    optional.run(0x7000); check(optional.result()==std::vector<std::uint32_t>{token}&&optional.reads(optional.slot()+0x30)==2,"special empty result did not retry same ring without angle");
    Effects accepted; accepted.put(0x7000,1); const auto good=accepted.entry(0,0,1);
    accepted.run(0x7000); check(accepted.result()==std::vector<std::uint32_t>{good}&&accepted.reads(accepted.slot()+0x30)==1,"special accepted pass unnecessarily fell back");
    Effects zero; zero.put(0x7000,0); const auto normal=zero.entry(); zero.run(0x7000);
    check(zero.result()==std::vector<std::uint32_t>{normal}&&zero.fm_calls==3,"nonnull zero optional did not use normal flag branch");
}
void dual_angle_fallback_and_nonfinite() {
    Effects retry; retry.put(Effects::current+0xB0,0); retry.put(Effects::current+0x80,1);
    const auto token=retry.entry(0,0,1,0,0,0,100); retry.run();
    check(retry.result()==std::vector<std::uint32_t>{token}&&retry.reads(retry.slot()+0x30)==2&&retry.fm_calls==6,
        "second-angle rejection did not enable less restrictive fallback");
    Effects first; first.put(Effects::current+0xB0,0); first.put(Effects::current+0x80,1); first.entry(0,0,1,0,0,100,0); first.run();
    check(first.result().empty()&&first.reads(first.slot()+0x30)==1&&first.fm_calls==4,"first-angle rejection wrongly enabled fallback");
    Effects both; both.put(Effects::current+0xB0,0); both.put(Effects::current+0x80,1); const auto good=both.entry(0,0);
    both.run(); check(both.result()==std::vector<std::uint32_t>{good}&&both.reads(both.slot()+0x30)==1,"accepted dual-angle pass retraversed ring");
    for(auto raw:{0x7F800000u,0x7FC01234u,0x7F801234u}) {
        Effects e; e.put(Effects::current+0xB0,0); const auto t=e.entry(0,1); e.put(t+0x20,raw); e.run();
        check(e.result()==std::vector<std::uint32_t>{t}&&e.fmod_args.back()[0]==0,"nonfinite difference was not classified to zero");
    }
    Effects nan; nan.put(Effects::current+0xB0,0); const auto t=nan.entry(0,1); nan.fmod_results[4]=0x7FC01234u; nan.run();
    check(nan.result()==std::vector<std::uint32_t>{t},"unordered normalized angle was rejected as ordered above35");
}
void fresh_descriptor_and_pass_snapshots() {
    Effects growing; growing.output.capacity=growing.output.begin;
    const auto first=growing.entry(); growing.entry(); const auto replacement=growing.entry();
    growing.put(growing.slot()+0x30,2);
    growing.hook=[&](const std::string& name) {
        if(name!="grow") return;
        growing.put(Effects::cell,0x24000); growing.put(0x24004,0x25000); growing.put(0x24008,8);
        growing.put(0x25000+7*4,replacement);
        growing.put(growing.slot()+0x20,0xDEAD); growing.put(growing.slot()+0x2C,77); growing.put(growing.slot()+0x30,0);
    };
    growing.run();
    check(growing.result()==std::vector<std::uint32_t>{first,replacement},
        "active pass failed to cache cell/start/count or refresh descriptor/array after actual growth");
    check(growing.reads(Effects::cell)==2&&growing.reads(growing.slot()+0x20)==1&&growing.reads(0x24004)==1,
        "active ring pass snapshot/read timing differs");
    Effects fallback; fallback.put(0x7000,1); fallback.entry(0,0,1,0,0,100); fallback.entry(0,0,1);
    const auto fresh=fallback.entry(0,0,1); fallback.put(fallback.slot()+0x30,1);
    fallback.hook=[&](const std::string& name) {
        if(name!="fmod"||fallback.fm_calls!=4) return;
        fallback.put(fallback.slot()+0x20,0x26000); fallback.put(fallback.slot()+0x2C,7); fallback.put(fallback.slot()+0x30,1);
        fallback.put(0x26000,0x27000); fallback.put(0x27004,0x28000); fallback.put(0x27008,8);
        fallback.put(0x28000+7*4,fresh);
    };
    fallback.run(0x7000);
    check(fallback.result()==std::vector<std::uint32_t>{fresh}&&fallback.fm_calls==4,
        "fallback did not take a fresh slot snapshot before its less restrictive traversal");
    check(fallback.reads(fallback.slot()+0x20)==2&&fallback.reads(0x26000)==1,
        "fallback reused initial descriptor cell instead of fresh slot field");
}
void growth_failures_and_compact_bridge() {
    Effects growth; growth.output.capacity=growth.output.begin; growth.entry(); growth.entry(); growth.run();
    check(growth.grows==1&&growth.result()==growth.entries,"full output did not call actual growth effect and retain entries");
    Effects baseline; baseline.put(Effects::current+0xB0,0); baseline.put(Effects::current+0x80,1); baseline.entry(0,0,1,0,0,0,100); baseline.run();
    for(std::size_t i=0;i<baseline.events.size();++i) {
        Effects e; e.put(Effects::current+0xB0,0); e.put(Effects::current+0x80,1); e.entry(0,0,1,0,0,0,100); e.fail_at=i;
        bool caught{}; try { e.run(); } catch(const Failure&) { caught=true; }
        check(caught&&e.events.size()==i+1&&equal(e.output,baseline.before[i].output)&&e.writes==baseline.before[i].writes,
            "dependency failure lost prefix writes, continued or invented cleanup");
    }
    for(auto actor:{1u,0x3FFFFu}) {
        Effects e; e.actor=actor; bool caught{};
        try { e.run(); } catch(const fc::UnsupportedTargetFeedbackCollectionPath&) { caught=true; }
        check(caught&&e.output.end==e.output.begin&&std::find(e.events.begin(),e.events.end(),"origin")==e.events.end(),
            "low actor boundary did not retain reset or consumed later inputs");
    }
    Effects connected; connected.put(Effects::current+0xB0,0x41); const auto original=connected.entry(1,0,1,1,0);
    connected.memory[original+0x28]=1; connected.put(original+0x30,0xDEADBEEFu);
    const auto result=fc::read_target_feedback_compact_ordinary(Effects::current,connected.target,connected);
    check(result==0xDEADBEEFu&&connected.releases.size()==1&&connected.grows==1,
        "real collector-to-compact chain lost original entry identity/raw override/release");
}
}
int main() {
    std::fesetround(FE_TONEAREST); _mm_setcsr(0x1F80);
    try {
        ring_order_and_initial_math(); raw_flags_and_laziness(); angular_and_optional_paths();
        dual_angle_fallback_and_nonfinite(); fresh_descriptor_and_pass_snapshots(); growth_failures_and_compact_bridge();
        std::cout<<"target feedback collection: "<<checks<<" checks passed\n"; return 0;
    } catch(const std::exception& e) { std::cerr<<"collector failed after "<<checks<<" checks: "<<e.what()<<'\n'; return 1; }
}
