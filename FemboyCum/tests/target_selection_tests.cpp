#include "fc/target_selection.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
unsigned checks{};
void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
template<class Storage> U word(const Storage& bytes, std::size_t offset) {
    U result=0; for(unsigned i=0;i<4;++i) result|=static_cast<U>(bytes[offset+i])<<(8*i); return result;
}
template<class Storage> void put(Storage& bytes, std::size_t offset, U value) {
    for(unsigned i=0;i<4;++i) bytes[offset+i]=static_cast<std::uint8_t>(value>>(8*i));
}
U bits(float value) { return std::bit_cast<U>(value); }
struct Failure : std::runtime_error { Failure():std::runtime_error("fixture missing input/failure"){} };
struct Event { char kind; U a{},b{},c{}; };

struct Fixture final : fc::TargetSelectionEffects {
    static constexpr U base=0x100000, receiver=0x700000, shared=0x710000;
    fc::TargetSelectionDescriptor descriptor{};
    std::map<U,fc::CandidateResultRecord> records;
    std::map<U,std::uint8_t> memory;
    std::vector<Event> events;
    std::vector<std::uint8_t> qualified, gated;
    std::function<void(Fixture&,unsigned)> on_qualify, on_gate;
    unsigned qualify_calls{},gate_calls{};
    bool recovered_helpers{};
    U epoch{};
    explicit Fixture(unsigned size=2) {
        put(descriptor,0,base); put(descriptor,4,base+size*0x170u);
        set_global(0x42501CB4,0); set_global(0x42505854,0); set_global(0x4223F428,shared);
        set_global(0x424B1C98,receiver); set_global(0x424F4B18,77);
        set_global(0x42500990,0); set_global(0x42518540,5); set_global(0x425009D0,0x10);
        set_global(0x4223DC24,20); set_global(0x424F4B7C,100);
        set_global(shared+0x4D34,0);
        for(unsigned i=0;i<size;++i) {
            auto& r=records[base+i*0x170u]; r[0xC0]=1;
            put(r,0,actor(i)); put(r,4,entry(i)); put(r,0x4C,i+1); put(r,0x50,100+i);
            set_global(entry(i)+0xA8,1); set_global(entry(i)+0xAC,0);
            memory[entry(i)+0xA6]=0; memory[entry(i)+0xA5]=0;
            memory[entry(i)+0xB0]=0; memory[entry(i)+0xB1]=0; memory[actor(i)+0x10]=0;
        }
    }
    static U token(unsigned i) { return base+i*0x170u; }
    static U entry(unsigned i) { return 0x200000+i*0x1000u; }
    static U actor(unsigned i) { return 0x400000+i*0x1000u; }
    fc::CandidateResultRecord& record(unsigned i) { return records.at(token(i)); }
    void set_global(U address,U value) { for(unsigned i=0;i<4;++i)memory[address+i]=static_cast<std::uint8_t>(value>>(8*i)); }
    std::uint8_t& cell(U address) {
        for(auto& [token_value,record_value]:records) {
            const auto delta=address-token_value;
            if(delta<record_value.size())return record_value[delta];
        }
        const auto found=memory.find(address); if(found==memory.end())throw Failure{}; return found->second;
    }
    U load(U address) { U result=0;for(unsigned i=0;i<4;++i)result|=static_cast<U>(cell(address+i))<<(8*i);return result; }
    unsigned reads(char kind,U address) const {
        return static_cast<unsigned>(std::count_if(events.begin(),events.end(),[&](const Event& e){return e.kind==kind&&e.a==address;}));
    }
    fc::CandidateResultRecord& candidate_for_token(U value) override {
        events.push_back({'c',value}); const auto found=records.find(value);if(found==records.end())throw Failure{};return found->second;
    }
    U global_word(U address) override { events.push_back({'g',address});return load(address); }
    std::uint8_t global_byte(U address) override { events.push_back({'b',address});return cell(address); }
    U read_word(U object,U offset) override { events.push_back({'w',object,offset});return load(object+offset); }
    std::uint8_t read_byte(U object,U offset) override { events.push_back({'r',object,offset});return cell(object+offset); }
    U thread_epoch(U index) override { events.push_back({'t',index});return epoch; }
    std::uint8_t qualify_414b4d50(U object,U index,U scalar) override {
        events.push_back({'q',object,index,scalar}); const auto ordinal=qualify_calls++;
        if(on_qualify)on_qualify(*this,ordinal);
        if(recovered_helpers)return fc::TargetSelectionEffects::qualify_414b4d50(object,index,scalar);
        return ordinal<qualified.size()?qualified[ordinal]:0;
    }
    std::uint8_t entry_gate_413f6d50(U object) override {
        events.push_back({'e',object}); const auto ordinal=gate_calls++;
        if(on_gate)on_gate(*this,ordinal);
        if(recovered_helpers)return fc::TargetSelectionEffects::entry_gate_413f6d50(object);
        return ordinal<gated.size()?gated[ordinal]:0;
    }
    U run() { return fc::select_target_ordinary(descriptor,*this); }
    void recent() { memory[0x42501CB4]=1; }
    void stamp(unsigned i,U value) { set_global(0x425056E8+(i+1u)*4u,value); }
};

template<class Error,class Fn> bool throws(Fn&& fn) {
    try { fn(); } catch(const Error&) { return true; } return false;
}

void fast_count_and_inactive_paths() {
    Fixture single(1); single.records.clear(); single.memory.clear();
    check(single.run()==Fixture::base&&single.events.empty(),"single record acquired unused globals or storage");
    for(U start:{0u,0xFFFFF000u,0xFFFFFFF0u}) {
        Fixture raw(0); put(raw.descriptor,0,start);put(raw.descriptor,4,start+0x170u);
        raw.memory.clear();check(raw.run()==start&&raw.events.empty(),"single-record token/wrapped descriptor return differs");
    }
    for(U bytes:{0u,1u,15u}) {
        Fixture bad(0);put(bad.descriptor,4,Fixture::base+bytes);
        check(throws<fc::UnsupportedTargetSelectionPath>([&]{bad.run();})&&bad.events.empty(),"terminal initial count became winner or consumed inputs");
    }
    Fixture inactive(3);for(unsigned i=0;i<3;++i)inactive.record(i)[0xC0]=0;
    check(inactive.run()==Fixture::base&&inactive.qualify_calls==0&&inactive.gate_calls==0,
          "inactive candidates invoked actual helpers or replaced the initial token");
    Fixture first_inactive;first_inactive.record(0)[0xC0]=0;
    check(first_inactive.run()==Fixture::base&&first_inactive.qualify_calls==1,
          "equal active challenger fabricated a first-active incumbent");
    Fixture wins;wins.record(0)[0xC0]=0;wins.record(1)[0x14]=1;
    check(wins.run()==Fixture::token(1),"active challenger was not compared with inactive initial incumbent");
}

void qualification_marks_and_cached_walk() {
    Fixture f;f.qualified={0x80,0};f.record(0)[0xC8]=7;f.record(1)[0xC8]=0x55;
    f.record(0)[0xC9]=2;f.record(1)[0xC9]=3;
    f.on_qualify=[](Fixture& x,unsigned i){if(i==0){put(x.record(0),0x4C,64);put(x.record(0),0x50,999);x.record(0)[0xC8]=0xAA;}};
    (void)f.run();
    check(f.record(0)[0xC8]==1&&f.record(1)[0xC8]==0x55&&f.record(0)[0xC9]==2&&f.record(1)[0xC9]==3,
          "qualification rawAL mark overwrote unrelated flags or cleared retained marks");
    const auto q=std::find_if(f.events.begin(),f.events.end(),[](const Event& e){return e.kind=='q';});
    check(q!=f.events.end()&&q->a==Fixture::receiver&&q->b==1&&q->c==100,
          "qualification receiver/index/scalar argument snapshots differ");
    check(f.gate_calls==0,"disabled recent path or qualified path called entry gate");
    Fixture moved(3);moved.qualified={1,1,1};moved.on_qualify=[](Fixture& x,unsigned i){if(i==0){put(x.descriptor,0,Fixture::token(1));put(x.descriptor,4,Fixture::token(2));}};
    check(moved.run()==Fixture::token(1)&&moved.qualify_calls==3,
          "first walk used changed descriptor or second pass retained stale descriptor");
    for(unsigned i=0;i<3;++i)check(moved.record(i)[0xC8]==1,"cached first traversal skipped original record mark");
    Fixture alias;alias.qualified={1,1};
    auto view=fc::TargetSelectionDescriptorView{alias.record(0).data()+0x100,8};
    put(view,0,Fixture::base);put(view,4,Fixture::token(2));
    alias.on_qualify=[](Fixture& x,unsigned i){if(i==0){put(x.record(0),0x100,Fixture::token(1));put(x.record(0),0x104,Fixture::token(2));}};
    check(fc::select_target_ordinary(view,alias)==Fixture::token(1)&&alias.qualify_calls==2,
          "descriptor alias with actual record bytes was copied or cached for both traversals");
}

void recent_timestamp_arithmetic() {
    Fixture f(3);f.recent();f.gated={1,1,1};f.stamp(0,80);f.stamp(1,95);f.stamp(2,90);
    check(f.run()==Fixture::token(1)&&f.record(0)[0xC9]==0&&f.record(1)[0xC9]==1&&f.record(2)[0xC9]==0,
          "greatest accepted positive recent stamp or C9 ranking differs");
    check(f.reads('g',0x4223DC24)==2&&f.reads('g',0x424F4B7C)==2&&f.reads('g',0x42505854)==0,
          "stale/lower timestamp or forced recent path consumed nonnative globals");
    Fixture tied;tied.recent();tied.gated={1,1};tied.stamp(0,95);tied.stamp(1,95);tied.run();
    check(tied.record(0)[0xC9]==1&&tied.record(1)[0xC9]==0&&tied.reads('g',0x4223DC24)==1,
          "equal timestamp replaced its first accepted candidate or reread stale-window inputs");
    for(const auto c:{std::pair<U,U>{1,0},{0,0},{0x7FFFFFFFu,0x80000000u},{0x80000000u,0x7FFFFFFFu}}) {
        Fixture x;x.record(1)[0xC0]=0;x.gated={1};x.stamp(0,95);
        x.set_global(0x42505854,c.first);x.set_global(Fixture::shared+0x4D34,c.second);x.run();
        const bool enabled=std::bit_cast<std::int32_t>(c.first)>std::bit_cast<std::int32_t>(c.second);
        check(x.gate_calls==static_cast<unsigned>(enabled)&&(x.record(0)[0xC9]!=0)==enabled,
              "initial signed global/shared recent predicate differs");
    }
    for(U stamp:{0u,0xFFFFFFFFu,0x80000000u}) {
        Fixture x;x.recent();x.record(1)[0xC0]=0;x.gated={1};x.stamp(0,stamp);
        x.run();check(x.record(0)[0xC9]==0&&x.reads('g',0x4223DC24)==0,"nonpositive signed stamp displaced initial zero maximum");
    }
    struct Case{U scale,now,stamp;bool accepted;};
    for(const auto c:{Case{0xFFFFFFFDu,99,100,true},Case{0xFFFFFFFDu,100,100,false},
                      Case{3,99,100,true},Case{3,102,100,false},Case{20,0,0x7FFFFFFFu,true},
                      Case{0x80000000u,0,0x7FFFFFFFu,true}}) {
        Fixture x;x.recent();x.record(1)[0xC0]=0;x.gated={1};x.stamp(0,c.stamp);
        x.set_global(0x4223DC24,c.scale);x.set_global(0x424F4B7C,c.now);x.run();
        check((x.record(0)[0xC9]!=0)==c.accepted,"signed truncating half-window or wrapped elapsed comparison differs");
    }
}

void inline_entry_gates_and_fresh_calls() {
    struct GateCase{U b1,p17,a6,a5,ac,p15,a8,p14;bool accepted;};
    const GateCase cases[]={
        {8,0,0,1,0,0,0,0,false},{0,1,0,1,0,0,0,0,false},{0,0,1,1,0,0,0,0,false},
        {0,0,0,2,0,0,0,0,true},{0,0,0,0,77,0,0,0,true},{0,0,0,0,0,0,0,1,false},
        {0,0,0,0,0,1,77,1,false},{0,0,0,0,0,1,1,0,false},{0,0,0,0,0,2,1,2,true}};
    for(const auto& c:cases) {
        Fixture x;x.recent();x.record(1)[0xC0]=0;x.stamp(0,95);
        x.memory[Fixture::entry(0)+0xB1]=static_cast<std::uint8_t>(c.b1);x.record(0)[0x17]=static_cast<std::uint8_t>(c.p17);
        x.memory[Fixture::entry(0)+0xA6]=static_cast<std::uint8_t>(c.a6);x.memory[Fixture::entry(0)+0xA5]=static_cast<std::uint8_t>(c.a5);
        x.set_global(Fixture::entry(0)+0xAC,c.ac);x.record(0)[0x15]=static_cast<std::uint8_t>(c.p15);
        x.set_global(Fixture::entry(0)+0xA8,c.a8);x.record(0)[0x14]=static_cast<std::uint8_t>(c.p14);
        x.run();check((x.record(0)[0xC9]!=0)==c.accepted,"inline entry/candidate gate conjunction differs");
    }
    Fixture bypass;bypass.recent();bypass.record(1)[0xC0]=0;bypass.gated={0xFF};bypass.stamp(0,95);
    put(bypass.record(0),4,0xBAD);bypass.run();
    check(bypass.record(0)[0xC9]==1,"nonzero raw entry gate failed to bypass inline entry reads");
    Fixture fresh;fresh.recent();fresh.record(1)[0xC0]=0;fresh.gated={1};fresh.set_global(0x425056E8+64*4,95);
    fresh.on_qualify=[](Fixture& x,unsigned){put(x.record(0),4,0xABCD);};
    fresh.on_gate=[](Fixture& x,unsigned){put(x.record(0),0x4C,64);};
    fresh.run();
    check(fresh.record(0)[0xC9]==1&&fresh.reads('g',0x425056E8+64*4)==1,
          "fresh candidate index after entry helper was replaced by qualification argument snapshot");
    const auto gate=std::find_if(fresh.events.begin(),fresh.events.end(),[](const Event& e){return e.kind=='e';});
    check(gate!=fresh.events.end()&&gate->a==0xABCD,"entry gate retained entry pointer from before qualification effect");
}

void ranking_raw_bytes_signed_fields_and_precedence() {
    for(U offset:{0x17u,0xC8u})for(const auto pair:{std::pair<U,U>{0,1},{1,0},{2,1},{1,2},{0xFF,0}}) {
        Fixture x;x.record(1)[offset]=static_cast<std::uint8_t>(pair.first);x.record(0)[offset]=static_cast<std::uint8_t>(pair.second);
        const auto expected=pair.second!=0?Fixture::token(1):Fixture::base;
        check(x.run()==expected,"raw old-byte preference17/C8 was normalized or reversed");
    }
    for(const auto pair:{std::pair<U,U>{0,1},{1,0},{2,1},{1,2}}) {
        Fixture x;x.memory[Fixture::entry(1)+0xA6]=static_cast<std::uint8_t>(pair.first);
        x.memory[Fixture::entry(0)+0xA6]=static_cast<std::uint8_t>(pair.second);
        check(x.run()==(pair.second!=0?Fixture::token(1):Fixture::base),"raw old-entryA6 preference differs");
    }
    for(U offset:{0x14u,0x15u,0xC9u,0x19u})for(const auto pair:{std::pair<U,U>{0,1},{1,0},{2,1},{1,2}}) {
        Fixture x;x.record(1)[offset]=static_cast<std::uint8_t>(pair.first);x.record(0)[offset]=static_cast<std::uint8_t>(pair.second);
        check(x.run()==(pair.first!=0?Fixture::token(1):Fixture::base),"raw new-byte preference14/15/C9/19 differs");
    }
    for(bool new_current:{false,true}) {
        Fixture x;x.set_global(Fixture::entry(1)+0xA8,new_current?77:1);x.set_global(Fixture::entry(0)+0xA8,new_current?1:77);
        check(x.run()==(new_current?Fixture::base:Fixture::token(1)),"entryA8 current/noncurrent precedence differs");
    }
    for(U offset:{0xECu,0xE8u,0x98u,0xF0u,0xF4u})for(const auto pair:{std::pair<U,U>{0xFFFFFFFFu,0},{1,0},{0x80000000u,0x7FFFFFFFu},{0x7FFFFFFFu,0x80000000u}}) {
        Fixture x;put(x.record(1),offset,pair.first);put(x.record(0),offset,pair.second);
        const auto n=std::bit_cast<std::int32_t>(pair.first),o=std::bit_cast<std::int32_t>(pair.second);
        const bool chosen=offset==0xEC?n<o:n>o;
        check(x.run()==(chosen?Fixture::token(1):Fixture::base),"signed ranking field direction or overflow handling differs");
    }
    Fixture precedence;precedence.record(1)[0x14]=1;put(precedence.record(1),0xEC,0x7FFFFFFF);
    precedence.set_global(0x42500990,1);
    check(precedence.run()==Fixture::token(1)&&precedence.reads('g',0x42500990)==0,
          "later ranking stage overrode earlier byte or cold property input was eagerly consumed");
}

void property_reads_and_float_tail() {
    for(const auto pair:{std::pair<U,U>{0,1},{1,0},{2,1},{1,2},{0,0},{2,2}}) {
        Fixture x;x.memory[Fixture::actor(1)+0x10]=static_cast<std::uint8_t>(pair.first);
        x.memory[Fixture::actor(0)+0x10]=static_cast<std::uint8_t>(pair.second);
        const bool different=pair.first!=pair.second;
        check(x.run()==(different&&pair.first!=0?Fixture::token(1):Fixture::base),"actor property mismatch did not reread next byte/nonzero");
        check(x.reads('g',0x42500990)==(different?2u:1u)&&x.reads('g',0x42518540)==(different?2u:1u)&&
              x.reads('g',0x425009D0)==(different?3u:2u)&&x.reads('t',5)==(different?2u:1u),
              "shared first two property epochs or third fresh property/TLS reads differ");
    }
    for(bool next_bit:{false,true}) {
        Fixture x;x.memory[Fixture::entry(1)+0xB0]=next_bit?0xFF:2;x.memory[Fixture::entry(0)+0xB0]=next_bit?2:0xFF;
        check(x.run()==(next_bit?Fixture::token(1):Fixture::base),"entryB0 isolated bit4 ranking differs");
    }
    struct FloatCase{U old4,new4,old0,new0;bool next;};
    const FloatCase cases[]={
        {bits(100),bits(80),bits(0),bits(100),true},{bits(80),bits(100),bits(100),bits(0),false},
        {bits(15),bits(0),bits(0),bits(1),false},{bits(15),bits(0),bits(2),bits(1),true},
        {bits(16),0x3F7FFFFFu,bits(0),bits(1),false},
        {bits(0),bits(0),0x80000000u,0,false},{0x7FC12345u,bits(0),bits(2),bits(1),true},
        {0x7F801234u,bits(0),bits(2),bits(1),true},{1u,0u,1u,0u,true},
        {bits(0),0x7FC12345u,bits(0),bits(1),false},{0x7F800000u,bits(0),bits(0),bits(1),true},
        {0x7F800000u,0x7F800000u,bits(2),bits(1),true},
        {bits(0),bits(0),0x7FC12345u,bits(1),false},{bits(0),bits(0),bits(1),0x7FC12345u,false}};
    for(const auto c:cases) {
        Fixture x;put(x.record(0),0xD4,c.old4);put(x.record(1),0xD4,c.new4);
        put(x.record(0),0xD0,c.old0);put(x.record(1),0xD0,c.new0);
        check(x.run()==(c.next?Fixture::token(1):Fixture::base),"D4 strict15/NaN gate or ordered D0 fallback differs");
    }
}

void failure_prefixes() {
    Fixture q(3);q.qualified={1};q.on_qualify=[](Fixture&,unsigned i){if(i==1)throw Failure{};};
    check(throws<Failure>([&]{q.run();})&&q.record(0)[0xC8]==1&&q.record(1)[0xC8]==0&&q.qualify_calls==2,
          "actual qualification exception rolled back prior mark or continued traversal");
    Fixture empty(3);empty.qualified={1,1,1};empty.on_qualify=[](Fixture& x,unsigned i){if(i==0)put(x.descriptor,4,Fixture::base);};
    check(throws<fc::UnsupportedTargetSelectionPath>([&]{empty.run();})&&empty.qualify_calls==3,
          "fresh empty descriptor fabricated a winner or stopped cached first walk");
    for(unsigned i=0;i<3;++i)check(empty.record(i)[0xC8]==1,"fresh count failure lost earlier candidate mark");
    Fixture index;index.recent();index.qualified={1,0};index.gated={1};put(index.record(1),0x4C,65);index.record(1)[0xC9]=7;
    check(throws<fc::UnsupportedTargetSelectionPath>([&]{index.run();})&&index.record(0)[0xC8]==1&&index.record(1)[0xC9]==7&&
          index.reads('g',0x425056E8+65*4)==0,"invalid index consumed outside bank, invented C9 or lost prior mark");
    Fixture cold;cold.qualified={1,0};cold.record(1)[0xC8]=1;cold.record(0)[0xC8]=9;cold.set_global(0x42500990,1);
    check(throws<fc::UnsupportedTargetSelectionPath>([&]{cold.run();})&&cold.record(0)[0xC8]==1&&cold.reads('g',0x425009D0)==0,
          "cold property TLS fabricated a winner/property value or lost first-pass mark");
    Fixture entry;entry.recent();entry.qualified={1,0};entry.on_gate=[](Fixture&,unsigned){throw Failure{};};
    check(throws<Failure>([&]{entry.run();})&&entry.record(0)[0xC8]==1&&entry.gate_calls==1,
          "entry helper failure invented cleanup or rolled back earlier mark");
}

void recovered_helpers_and_reducer_pipeline() {
    constexpr U bank=0x800000;
    Fixture marked;marked.recovered_helpers=true;marked.recent();
    marked.set_global(Fixture::receiver+0x1154,bank);
    marked.set_global(Fixture::receiver+0x1158,bank+0xF1A0u);
    marked.set_global(bank+0x1C,77);marked.set_global(bank+0x18,1);
    marked.memory[bank+0xCC]=1;marked.set_global(bank+0xA8,91);
    marked.set_global(bank+0xB0,0x11223345u);
    put(marked.record(0),0x50,0x11223344u);put(marked.record(1),0x50,0x22334455u);
    marked.set_global(0x4223E328,0);marked.set_global(0x424B1C74,0);
    marked.set_global(Fixture::entry(1)+0x40,0x200);marked.set_global(Fixture::entry(1)+0x84,100);
    marked.stamp(1,95);
    check(marked.run()==Fixture::token(1)&&marked.record(0)[0xC8]==1&&marked.record(1)[0xC8]==0&&
          marked.record(1)[0xC9]==0&&marked.qualify_calls==2&&marked.gate_calls==1,
          "real default helpers lost C8/raw ranking or treated nonzero EAX high bits as BooleanAL");
    for(const auto field:{std::pair<char,U>{'w',0x1C},{'w',0x18},{'r',0xCC},{'w',0xA8},{'w',0xB0}}) {
        const auto reads=std::count_if(marked.events.begin(),marked.events.end(),[&](const Event& e){
            return e.kind==field.first&&e.a==bank&&e.b==field.second;
        });
        check(reads==2,"connected qualification skipped a later record read after a failed index test");
    }
    check(fc::target_entry_gate_return_bits_ordinary(Fixture::entry(1),marked)==0x200u,
          "connected entry gate did not retain its raw high24 result bits");

    Fixture recent;recent.recovered_helpers=true;recent.recent();
    recent.set_global(Fixture::receiver+0x1154,bank);recent.set_global(Fixture::receiver+0x1158,bank);
    recent.set_global(0x424B1C74,0);recent.set_global(0x4223E328,1000);
    for(unsigned i=0;i<2;++i){recent.set_global(Fixture::entry(i)+0x40,0);recent.set_global(Fixture::entry(i)+0x84,0);}
    recent.stamp(0,80);recent.stamp(1,95);
    check(recent.run()==Fixture::token(1)&&recent.record(0)[0xC9]==0&&recent.record(1)[0xC9]==1&&
          recent.gate_calls==2&&recent.reads('g',0x424F4B18)==1,
          "empty real qualification/recovered entry gates did not connect to the native recent-record policy");

    Fixture missing;missing.recovered_helpers=true;missing.recent();
    missing.set_global(Fixture::receiver+0x1154,bank);missing.set_global(Fixture::receiver+0x1158,bank+0xF1A0u);
    missing.set_global(bank+0x1C,77);missing.set_global(bank+0x18,1);missing.memory[bank+0xCC]=1;
    missing.set_global(bank+0xA8,91);missing.set_global(bank+0xB0,1000);
    check(throws<Failure>([&]{missing.run();})&&missing.record(0)[0xC8]==1&&
          missing.record(1)[0xC8]==0&&missing.gate_calls==1,
          "missing real entry-gate input rolled back the preceding real qualification mark");

    struct NoProfile final : fc::CandidateResultProfile {
        unsigned reads{};
        U read_index() noexcept override { ++reads;return 0; }
        U read_flags(U) noexcept override { ++reads;return 0; }
    } profile;
    Fixture pipeline;pipeline.recovered_helpers=true;
    pipeline.set_global(Fixture::receiver+0x1154,bank);pipeline.set_global(Fixture::receiver+0x1158,bank);
    std::array<U,2> counters{};
    std::array<fc::CandidateResultAccumulator,2> accumulators{};
    for(unsigned i=0;i<2;++i){
        auto& record=pipeline.record(i);record[0xC0]=0;
        fc::CandidatePointResult point{};put(point,0x1C,2);put(point,0x28,i+1);
        put(point,0x34,bits(100));put(point,0x3C,bits(50));
        check(fc::reduce_candidate_result(counters[i],accumulators[i],record,point,0,profile)==
                  fc::CandidateResultOutcome::FirstSelected&&record[0xC0]==1,
              "real reducer did not publish the selector's two candidate points");
    }
    check(pipeline.run()==Fixture::token(1)&&profile.reads==0&&counters[0]==1&&counters[1]==1&&
          word(pipeline.record(1),0x98)==2&&pipeline.qualify_calls==2&&pipeline.gate_calls==0,
          "real reducer-to-selector/default-helper pipeline did not consume the copied signed point rank");
}
} // namespace

int main() {
    try {
        check(std::fegetround()==FE_TONEAREST,"fixture requires nearest/even rounding");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"fixture requires masked SSE exceptions and gradual underflow");
        fast_count_and_inactive_paths();qualification_marks_and_cached_walk();recent_timestamp_arithmetic();
        inline_entry_gates_and_fresh_calls();ranking_raw_bytes_signed_fields_and_precedence();
        property_reads_and_float_tail();failure_prefixes();recovered_helpers_and_reducer_pipeline();
        std::cout<<"target selection authored checks: "<<checks<<'\n';return 0;
    } catch(const std::exception& failure) { std::cerr<<failure.what()<<'\n';return 1; }
}
