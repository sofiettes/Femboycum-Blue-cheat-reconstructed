#include "fc/target_feedback_collection.hpp"
#include "fc/target_feedback_reader.hpp"

#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <iostream>
#include <map>
#include <vector>
#include <xmmintrin.h>

namespace {
using U=std::uint32_t;
unsigned checks{};
void check(bool value,const char* message) { ++checks; if(!value) throw std::runtime_error(message); }
U bits(float value) { return std::bit_cast<U>(value); }
struct Pipeline final : fc::TargetFeedbackReaderEffects,fc::TargetFeedbackCollectionEffects {
    static constexpr U entry=0x10000,object=0x20000,context=0x30000,owner=0x40000,
        actor=0x50000,actor_cell=0x60000,profile=0x70000,peb=0x80000,
        descriptor_cell=0x90000,descriptor=0xA0000,array=0xB0000,
        sequence_a=0xC0000,sequence_b=0xD0000,reason=0xE0000;
    static constexpr U target=3;
    std::map<U,std::uint8_t> memory;
    U next_allocation=0x200000,gate=1;
    unsigned collector_calls{},query_calls{},updates{},grows{};
    std::vector<std::array<U,3>> collections;
    std::vector<std::array<U,2>> releases;
    void fill(U address,U size) { for(U i=0;i<size;++i) memory[address+i]=0; }
    void put(U address,U value) { for(unsigned i=0;i<4;++i) memory[address+i]=static_cast<std::uint8_t>(value>>(i*8)); }
    U get(U address) const {
        U value{};
        for(unsigned i=0;i<4;++i) {
            const auto found=memory.find(address+i);
            if(found==memory.end()) throw std::runtime_error("undefined connected DWORD");
            value|=static_cast<U>(found->second)<<(i*8);
        }
        return value;
    }
    Pipeline() {
        fill(entry,0x100); fill(context,0x1100); fill(profile,0x1000); fill(owner,0x1200); fill(peb,0x100);
        fill(sequence_a,0x50); fill(sequence_b,0x50); fill(reason,4); fill(actor+0x2000,8);
        put(peb+0xA8,0x20); put(0x424F639C,profile); put(0x424AFD68,actor_cell); put(actor_cell,actor);
        put(0x424FD7A8,0); put(0x424FD7AC,0); put(0x424B0020,0x1000); put(0x424F4B24,0x2000);
        put(0x424F4B18,1000); put(0x424F4B7C,100); put(0x4223DC24,10);
        put(entry,bits(10)); put(entry+0x60,bits(180)); put(entry+0x68,bits(180)); put(entry+0xB0,0x41);
        const auto slot=owner+target*68;
        put(slot+0x20,descriptor_cell); put(slot+0x2C,7); put(slot+0x30,2);
        put(descriptor_cell,descriptor); put(descriptor+4,array); put(descriptor+8,8);
        put(array+7*4,sequence_a); put(array,sequence_b);
        for(const auto token:{sequence_a,sequence_b}) {
            memory[token+0x18]=1; memory[token+0x19]=1; memory[token+0x1C]=1; memory[token+0x34]=1;
        }
        put(sequence_a+0x14,0); put(sequence_b+0x14,4); memory[sequence_b+0x28]=1;
        put(sequence_b+0x2C,0xF1234567u); put(sequence_b+0x30,0x89ABCDEFu);
    }
    U read_word(U address) override { return get(address); }
    std::uint8_t read_byte(U address) override {
        const auto found=memory.find(address); if(found==memory.end()) throw std::runtime_error("undefined connected byte");
        return found->second;
    }
    void write_word(U address,U value) override { put(address,value); }
    U owner_base() override { return owner; }
    U local_actor() override { return get(get(0x424AFD68)); }
    U origin_offset() override { return get(0x424F4B24); }
    U peb_object() override { return peb; }
    std::int32_t tls_epoch() override { return 0; }
    fc::TargetFeedbackQueryResult query_virtual20(U receiver,U index) override {
        check(receiver==0x5325D3E8u&&index==target,"connected reader query arguments differ"); ++query_calls; return {};
    }
    std::uint8_t gate_41b71c70() override { return static_cast<std::uint8_t>(gate); }
    U context_41343b20(U index) override { check(index==target,"connected target context differs"); return context; }
    std::uint8_t predicate_413353e0(U c,U o) override { check(c==context&&o==object,"connected predicate arguments differ"); return 0; }
    U entity_413130e0(U property) override { check(property==actor+0x1000,"connected entity property differs"); return 0xF0000; }
    void update_413fd8f0(U e,U o,U entity,U worker) override {
        check(e==entry&&o==object&&entity==0xF0000&&worker==0x11112222,"connected update arguments differ"); ++updates;
    }
    U selection_41348a60(U,U,U) override { throw std::logic_error("unused connected owner preference"); }
    std::uint16_t classify_float_bits(U value) override {
        if((value&0x7F800000u)!=0x7F800000u) return 0;
        return (value&0x7FFFFFu)!=0?2:1;
    }
    U atan2_return_bits(double y,double x) override { return bits(static_cast<float>(std::atan2(y,x))); }
    U fmod_return_bits(double value,double modulus) override { return bits(static_cast<float>(std::fmod(value,modulus))); }
    void grow_pointer_vector_412f0f50(fc::TargetFeedbackPointerVector& out,U position,U& token) override {
        check(position==out.end&&out.end==out.capacity&&out.begin==0,"connected collector growth seam differs");
        ++grows; const auto allocation=next_allocation; next_allocation+=0x1000; fill(allocation,0x100);
        put(allocation,token); out={allocation,allocation+4,allocation+0x100};
    }
    void collect_414c3840(U slot,fc::TargetFeedbackPointerVector& out,U current,U optional) override {
        check(out.begin==0&&out.end==0&&out.capacity==0,"connected collection descriptor was not initially zero");
        check(slot==owner+target*68&&current==entry,"connected reader lost target ring identity");
        ++collector_calls; collections.push_back({slot,current,optional});
        fc::collect_target_feedback_ordinary(slot,out,current,optional,*this);
    }
    void release_41da7be5(U allocation,U size) override { releases.push_back({allocation,size}); }
    void grow_insert_412f0f50(fc::TargetFeedbackPointerVector&,U,U) override { throw std::logic_error("unused connected option growth"); }
    void append_41335240(fc::TargetFeedbackPointerVector&,fc::TargetFeedbackWordSource) override { throw std::logic_error("unused connected option append"); }
    void destroy_412a25c0(fc::TargetFeedbackPointerVector&) override { throw std::logic_error("unused connected option cleanup"); }
};
void original_entry_identity_and_release() {
    Pipeline compact;
    check(fc::read_target_feedback_compact_ordinary(Pipeline::entry,Pipeline::target,compact)==0x89ABCDEFu,
        "real collector/compact chain did not return original sequence30");
    check(compact.collector_calls==1&&compact.grows==1&&compact.releases==std::vector<std::array<U,2>>{{0x200000,0x100}},
        "real compact chain changed collector allocation/release");
    Pipeline large;
    check(fc::read_target_feedback_reader_ordinary(Pipeline::entry,Pipeline::object,Pipeline::target,0x11112222,
        Pipeline::reason,large)==0xF1234567u&&large.get(Pipeline::reason)==6,
        "real collector/large reader did not select original sequence2C with reason6");
    check(large.collector_calls==1&&large.query_calls==1&&large.updates==0&&large.releases.size()==1,
        "connected large reader bypassed policy or duplicated collection cleanup");
    Pipeline selected; selected.put(Pipeline::entry+0xB0,0x40); selected.put(Pipeline::entry+0x48,9);
    selected.put(Pipeline::sequence_b+0x2C,9);
    check(fc::read_target_feedback_reader_ordinary(Pipeline::entry,Pipeline::object,Pipeline::target,0x11112222,
        Pipeline::reason,selected)==9&&selected.get(Pipeline::reason)==5&&selected.updates==1,
        "real optional collector did not preserve current selection");
    check(selected.collections[0][2]==Pipeline::entry+0x48&&selected.releases.size()==1,
        "selected-current path lost actual optional pointer/release");
}
void cached_wrapper_and_compact_rejection() {
    Pipeline cached; cached.put(Pipeline::entry+0xB0,0x61); cached.memory[Pipeline::profile+0x5EC]=1;
    cached.memory[Pipeline::sequence_a+0x1B]=1; cached.memory[Pipeline::sequence_b+0x1B]=1;
    auto run=[&]{return fc::read_target_feedback_cached_ordinary(Pipeline::entry,Pipeline::object,Pipeline::target,0x11112222,cached);};
    check(run()==0xF1234567u&&cached.get(Pipeline::entry+0x8C)==0xF1234567u&&cached.get(Pipeline::entry+0x58)==6&&
        cached.get(Pipeline::entry+0x4C)==1000,"actual wrapper did not publish reader result/reason/fresh stamp");
    cached.put(Pipeline::sequence_b+0x2C,0x24681357u);
    check(run()==0xF1234567u&&cached.collector_calls==1&&cached.query_calls==1,"cache hit consumed new feedback or reran reader");
    cached.put(0x424F4B18,1001);
    check(run()==0x24681357u&&cached.collector_calls==2&&cached.get(Pipeline::entry+0x4C)==1001,
        "new stamp did not expose updated original feedback selection");
    Pipeline rejected; rejected.gate=0; rejected.put(Pipeline::entry+0xB0,0x60); rejected.memory[Pipeline::profile+0x5EC]=1;
    rejected.memory[Pipeline::sequence_a+0x1B]=1; rejected.memory[Pipeline::sequence_b+0x1B]=1;
    rejected.put(Pipeline::sequence_b+0x30,1);
    check(fc::read_target_feedback_cached_ordinary(Pipeline::entry,Pipeline::object,Pipeline::target,0x11112222,rejected)==0&&
        rejected.get(Pipeline::entry+0x50)==1&&rejected.get(Pipeline::entry+0x54)==1000,
        "real compact decision did not reject larger-reader continuation or publish its cache");
    check(rejected.collector_calls==1&&rejected.updates==0&&rejected.releases.size()==1,
        "compact rejection continued into larger collection/history path");
}
}
int main() {
    std::fesetround(FE_TONEAREST); _mm_setcsr(0x1F80);
    try { original_entry_identity_and_release(); cached_wrapper_and_compact_rejection();
        std::cout<<"target feedback connected pipeline: "<<checks<<" checks passed\n"; return 0;
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
