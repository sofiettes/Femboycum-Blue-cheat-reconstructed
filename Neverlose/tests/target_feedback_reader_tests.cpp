#include "fc/target_feedback_reader.hpp"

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
using U=std::uint32_t;using V=fc::TargetFeedbackPointerVector;
unsigned checks{};
void check(bool x,const char* m){++checks;if(!x)throw std::runtime_error(m);}
U bits(float x){return std::bit_cast<U>(x);}
float number(U x){return std::bit_cast<float>(x);}
struct Failure{};
struct Effects final:fc::TargetFeedbackReaderEffects{
    static constexpr U entry=0x10000,object=0x20000,context=0x30000,owner=0x40000,
        actor=0x50000,actor_cell=0x60000,profile=0x70000,time=0x90000,peb=0xA0000,reason=0xB0000;
    std::map<U,std::uint8_t> memory;
    std::vector<std::string> events;
    std::vector<std::map<U,std::uint8_t>> before;
    std::vector<std::array<U,2>> writes,releases,destructions;
    std::vector<std::array<U,3>> collections;
    std::vector<std::vector<U>> plans;
    std::vector<std::array<double,2>> mods,atans;
    std::vector<U> classifications;
    std::vector<std::uint16_t> classify_results;
    std::vector<U> mod_results;
    std::function<void(const std::string&)> hook;
    fc::TargetFeedbackQueryResult query{};
    std::int32_t epoch{};
    U target{3},worker{0x11112222},predicate{},entity{0xC0000},selection{0xDEADBEEFu};
    U next_sequence{0xD0000},next_pairs{0xE0000},next_heap{0x100000},collection_capacity{};
    std::size_t collection_count{},fail_index{static_cast<std::size_t>(-1)};
    unsigned growth_calls{},append_calls{};
    bool snapshots{};
    Effects(){
        fill(entry,0x100);fill(context,0x1100);fill(profile,0x1100);fill(owner,0x1200);fill(peb,0x100);
        fill(reason,4);fill(actor+0x1000,4);fill(actor+0x2000,8);fill(actor_cell,4);fill(time,4);
        put(0x424F639C,profile);put(0x424AFD68,actor_cell);put(actor_cell,actor);
        put(0x424FD7A8,0);put(0x424B0020,0x1000);put(0x424FD7AC,0);put(0x424F4B24,0x2000);
        put(0x4223DC24,10);put(0x424F4B7C,100);put(0x424F4B18,1000);put(0x4223CA04,time);put(time,bits(100));
        put(peb+0xA8,0x20);put(owner+0x1144,target+1);put(entry,bits(10));
        put(entry+0x74,bits(90));put(entry+0x78,bits(-90));put(entry+0x84,100);
    }
    void fill(U a,U size){for(U i=0;i<size;++i)memory[a+i]=0;}
    void put(U a,U x){for(unsigned i=0;i<4;++i)memory[a+i]=static_cast<std::uint8_t>(x>>(i*8));}
    U get(U a)const{U x=0;for(unsigned i=0;i<4;++i){auto p=memory.find(a+i);if(p==memory.end())throw fc::UnsupportedTargetFeedbackReaderPath("fixture DWORD unavailable");x|=static_cast<U>(p->second)<<(8*i);}return x;}
    std::uint8_t getb(U a)const{auto p=memory.find(a);if(p==memory.end())throw fc::UnsupportedTargetFeedbackReaderPath("fixture byte unavailable");return p->second;}
    void event(std::string s){if(snapshots)before.push_back(memory);events.push_back(s);if(hook)hook(s);if(events.size()-1==fail_index)throw Failure{};}
    U read_word(U a)override{event("r"+std::to_string(a));return get(a);}
    std::uint8_t read_byte(U a)override{event("b"+std::to_string(a));return getb(a);}
    void write_word(U a,U x)override{event("w"+std::to_string(a));writes.push_back({a,x});put(a,x);}
    U owner_base()override{event("owner");return owner;}
    U peb_object()override{event("peb");return peb;}
    std::int32_t tls_epoch()override{event("tls");return epoch;}
    fc::TargetFeedbackQueryResult query_virtual20(U receiver,U t)override{event("query");check(receiver==0x5325D3E8u&&t==target,"query receiver/target differs");return query;}
    std::uint8_t gate_41b71c70()override{event("gate");return 0;}
    U selection_41348a60(U o,U a,U b)override{event("selection");check(o==object&&a==get(entry+0x74)&&b==get(entry+0x78),"selection inputs differ");return selection;}
    U context_41343b20(U t)override{event("context");check(t==target,"context target differs");return context;}
    std::uint8_t predicate_413353e0(U c,U o)override{event("predicate");check(c==context&&o==object,"predicate inputs differ");return static_cast<std::uint8_t>(predicate);}
    U entity_413130e0(U address)override{event("entity");check(address==get(0x424B0020)+get(actor_cell),"entity property address differs");return entity;}
    void update_413fd8f0(U e,U o,U ent,U w)override{event("update");check(e==entry&&o==object&&ent==entity&&w==worker,"update inputs differ");}
    std::uint16_t classify_float_bits(U x)override{event("classify");const auto index=classifications.size();classifications.push_back(x);return index<classify_results.size()?classify_results[index]:0;}
    U fmod_return_bits(double v,double m)override{event("fmod");const auto index=mods.size();mods.push_back({v,m});check(m==360,"fmod modulus differs");return index<mod_results.size()?mod_results[index]:bits(static_cast<float>(std::fmod(v,m)));}
    U atan2_return_bits(double y,double x)override{event("atan2");atans.push_back({y,x});return bits(static_cast<float>(std::atan2(y,x)));}
    void collect_414c3840(U slot,V& out,U c,U optional)override{
        check(out.begin==0&&out.end==0&&out.capacity==0,"collection output not initially zero");
        check(slot==owner+(target<<6)+(target<<2)&&c==entry,"same-ring68-decimal slot/context differs");
        collections.push_back({slot,c,optional});event("collect");
        const auto plan=collection_count<plans.size()?plans[collection_count]:std::vector<U>{};++collection_count;
        if(plan.empty()&&collection_capacity==0){out={};return;}
        out.begin=next_heap;out.end=out.begin+static_cast<U>(plan.size())*4;out.capacity=out.begin+(collection_capacity?collection_capacity:0x100);
        next_heap+=0x10000;for(std::size_t i=0;i<plan.size();++i)put(out.begin+static_cast<U>(i)*4,plan[i]);
    }
    void release_41da7be5(U allocation,U size)override{event("release");releases.push_back({allocation,size});}
    void ensure(V& v){if(v.begin==0){v.begin=v.end=next_heap;v.capacity=v.begin+0x100;next_heap+=0x10000;fill(v.begin,0x100);}if(v.end==v.capacity)throw std::logic_error("fixture vector capacity exhausted");}
    void grow_insert_412f0f50(V& v,U insertion,U source)override{event("grow");check(insertion==v.end,"growth insertion differs");++growth_calls;ensure(v);put(v.end,get(source));v.end+=4;}
    void append_41335240(V& v,fc::TargetFeedbackWordSource source)override{event(source.from_address?"append-address":"append-local");++append_calls;ensure(v);put(v.end,source.from_address?get(source.value):source.value);v.end+=4;}
    void destroy_412a25c0(V& v)override{event("destroy");destructions.push_back({v.begin,v.end-v.begin});v={};}
    U sequence(U state=1,U previous=0,std::uint8_t marked=1,U chosen=7){
        const auto token=next_sequence;next_sequence+=0x100;fill(token,0x50);put(token+0x14,state);put(token+0xC,previous);memory[token+0x1C]=1;memory[token+0x28]=marked;put(token+0x2C,chosen);put(token+0x30,chosen);return token;
    }
    void pairs(U token,std::initializer_list<std::array<U,2>> values){
        const auto start=next_pairs;next_pairs+=0x100;U cursor=start;for(auto v:values){put(cursor,v[0]);put(cursor+4,v[1]);cursor+=8;}put(token+0x3C,start);put(token+0x40,cursor);
    }
    unsigned count(const std::string& s)const{return static_cast<unsigned>(std::count(events.begin(),events.end(),s));}
    U run(){return fc::read_target_feedback_reader_ordinary(entry,object,target,worker,reason,*this);}
    U cached(){return fc::read_target_feedback_cached_ordinary(entry,object,target,worker,*this);}
    void marker_plan(U value=7){plans={{sequence(1,0,1,value)}};}
    void enable_history(U count=1,U position=1){predicate=1;put(entry+0x18,bits(3));put(entry+0x1C,0);memory[entry+0x80]=1;put(context+0x100C,count);put(context+0x1008,position);}
    U history_cell(U index,U angle,U selected,U stamp=100){const auto cell=context+0xF68+(index&7)*20;put(cell,angle);put(cell+4,stamp);put(cell+8,selected);return cell;}
};
template<class F>void unsupported(F&& f,const char* m){bool yes=false;try{f();}catch(const fc::UnsupportedTargetFeedbackReaderPath&){yes=true;}check(yes,m);}

void cache_and_entry_boundaries(){
    for(U selector:{0u,1u,2u,255u}){
        Effects e;e.memory[Effects::entry+0xB0]=0x20;e.memory[Effects::profile+0x5EE]=static_cast<std::uint8_t>(selector);
        e.memory[Effects::profile+(selector==0?0x5EC:0x5ED)]=0x80;e.put(Effects::entry+0x4C,1000);e.put(Effects::entry+0x8C,0xDEADBEEF);e.put(Effects::entry+0x58,0xAABBCCDD);
        check(e.cached()==0xDEADBEEFu&&e.count("peb")==0&&e.get(Effects::entry+0x58)==0xAABBCCDD,"cache hit consumed main inputs/cleared reason/changed raw result");
    }
    Effects disabled;disabled.put(Effects::entry+0x8C,99);disabled.put(Effects::entry+0x58,88);disabled.put(Effects::entry+0x4C,77);
    check(disabled.cached()==0&&disabled.writes==std::vector<std::array<U,2>>{{Effects::entry+0x8C,0},{Effects::entry+0x58,0}}&&disabled.get(Effects::entry+0x4C)==77,"disabled cache writes/order differ");
    Effects miss;miss.memory[Effects::entry+0xB0]=0x20;miss.memory[Effects::profile+0x5EC]=1;miss.query={0x80,std::uint8_t{1}};
    miss.hook=[&](const std::string& s){if(s=="query")miss.put(0x424F4B18,1234);};
    check(miss.cached()==0&&miss.get(Effects::entry+0x58)==0&&miss.get(Effects::entry+0x4C)==1234,"cache miss did not call real reader/use fresh stamp");
    check(miss.writes==std::vector<std::array<U,2>>{{Effects::entry+0x58,0},{Effects::entry+0x8C,0},{Effects::entry+0x4C,1234}},"reader/wrapper publication order differs");
    Effects bad;bad.put(Effects::peb+0xA8,0);bad.put(Effects::reason,99);unsupported([&]{bad.run();},"bad PEB sum became ordinary result");
    check(bad.get(Effects::reason)==0&&bad.count("query")==0,"reason0/entry guard order differs");
    Effects unknown;unknown.query={1,std::nullopt};unsupported([&]{unknown.run();},"consumed missing query flag fabricated false");
    Effects ignored;ignored.query={0,std::nullopt};ignored.marker_plan();check(ignored.run()==7,"AL0 incorrectly consumed query output scratch");
    for(U pointer:{1u,0x3FFFFu}){Effects e;e.put(Effects::actor_cell,pointer);unsupported([&]{e.run();},"low pointer entered ordinary reader");check(e.count("entity")==0&&e.get(Effects::entry+0x50)==0,"low pointer failed at wrong boundary");}
    Effects cold;cold.put(0x424FD7A8,1);unsupported([&]{cold.run();},"cold TLS became normal output");check(cold.count("entity")==0,"cold TLS progressed to entity");
}
void early_named_paths_and_real_compact(){
    Effects direct;direct.memory[Effects::profile+0x8BC]=1;direct.put(Effects::owner+0x1144,direct.target);
    check(direct.run()==0xDEADBEEFu&&direct.count("context")==0&&direct.writes==std::vector<std::array<U,2>>{{Effects::reason,0},{Effects::entry+0x50,0},{Effects::entry+0x54,0}},"profile selection/reset/raw return path differs");
    Effects predicate;predicate.predicate=0x80;predicate.memory[Effects::entry+0xB0]=4;predicate.put(Effects::entry+0x90,0x87654321);
    check(predicate.run()==0x87654321u&&predicate.get(Effects::reason)==1&&predicate.count("entity")==0,"reason1 predicate early path differs");
    Effects none;none.entity=0;check(none.run()==0&&none.count("collect")==0,"missing local entity did not return before collection");
    Effects cached;cached.memory[Effects::entry+0xB0]=0x40;cached.memory[Effects::profile+0x5EC]=1;cached.put(Effects::entry+0x54,1000);cached.put(Effects::entry+0x50,1);
    check(cached.run()==0&&cached.count("collect")==0&&cached.get(Effects::entry+0x50)==1,"compact cache result1 was bypassed/normalized/reset");
    Effects joined;joined.memory[Effects::entry+0xB0]=0x40;joined.memory[Effects::profile+0x5EC]=1;
    const auto compact=joined.sequence(2,0,1,2),large=joined.sequence(2,0,1,17);joined.plans={{compact},{large}};
    joined.hook=[&](const std::string& s){if(s=="release"&&joined.releases.empty())joined.put(0x424F4B18,1234);};
    check(joined.run()==17&&joined.get(Effects::entry+0x50)==2&&joined.get(Effects::entry+0x54)==1234,"real compact/raw cache/fresh stamp did not join large reader");
    check(joined.collections.size()==2&&joined.releases.size()==2&&joined.collections[0][2]==0&&joined.collections[1][2]==0,"compact/large source delegated fabricated result or wrong collection arguments");
}
void current_selection_and_keep_joins(){
    Effects no_state;no_state.put(Effects::entry+0x48,9);no_state.plans={{no_state.sequence(0)}};
    no_state.hook=[&](const std::string& s){if(s=="collect")no_state.put(Effects::entry+0x48,11);};
    check(no_state.run()==11&&no_state.get(Effects::reason)==5&&no_state.collections[0][2]==Effects::entry+0x48,"no-state preservation failed current pointer/optional argument join");
    Effects marked;marked.put(Effects::entry+0x48,9);marked.plans={{marked.sequence(2,0,1,9)}};
    marked.hook=[&](const std::string& s){if(s=="release")marked.put(Effects::entry+0x48,13);};
    check(marked.run()==9&&marked.count("r"+std::to_string(Effects::entry+0x48))==2,"marked equality did not retain cached current48");
    Effects alias;alias.put(Effects::entry+0x48,99);alias.plans={{alias.sequence(2,5,0)}};
    alias.hook=[&](const std::string& s){if(s=="update")alias.put(Effects::entry+0x48,9);};
    check(fc::read_target_feedback_reader_ordinary(Effects::entry,Effects::object,alias.target,alias.worker,Effects::entry+0x48,alias)==7,"reason7/current48 alias did not observe native reason5/7 writes and reload");
    Effects paired;paired.put(Effects::entry+0x48,9);const auto p=paired.sequence(4,0,0);paired.pairs(p,{{0,9}});paired.plans={{p}};
    check(paired.run()==9&&paired.get(Effects::reason)==8,"exact pair second-word preservation/reason8 differs");
    for(U a5:{0u,1u})for(U b1:{0u,4u})for(U time:{bits(0),bits(90),0x7FC12345u}){
        Effects e;e.put(Effects::entry+0x48,9);e.memory[Effects::entry+0x44]=1;e.memory[Effects::entry+0xA5]=static_cast<std::uint8_t>(a5);e.memory[Effects::entry+0xB1]=static_cast<std::uint8_t>(b1);e.put(Effects::context+0xF60,time);
        e.plans={{e.sequence(4,3,0)},{e.sequence(2,0,1,17)}};
        const bool keep=time==bits(0)&&(a5!=0||b1!=0);
        check(e.run()==(keep?9u:17u)&&e.releases.size()==(keep?1u:2u),"current preserve/continuation flags, JBE timing or release-before-recollect differs");
    }
}

void history_ring_angles_and_filters(){
    for(U selected:{0u,1u,2u,3u,0xDEADBEEFu}){
        Effects direct;direct.enable_history();direct.history_cell(0,bits(35),selected);
        check(direct.run()==selected&&direct.get(Effects::reason)==2&&direct.collections.empty(),"history35-degree direct boundary/raw return differs");
        Effects reverse;reverse.enable_history();reverse.history_cell(0,bits(180),selected);
        const auto expected=selected==1?2u:selected==2||selected==3?1u:selected;
        check(reverse.run()==expected&&reverse.get(Effects::reason)==3&&reverse.mods.size()==3&&reverse.classifications.size()==6,"opposite history angle/remapping or classifier call order differs");
        check(reverse.mods[0][0]==180&&reverse.mods[1][0]==0&&reverse.mods[2][0]==0,"opposite wrap/subtract stages were combined or reordered");
    }
    for(U count:{0u,0xFFFFFFFFu,0x80000000u}){Effects e;e.enable_history(count);e.marker_plan(17);check(e.run()==17&&e.get(Effects::reason)==6&&e.mods.empty(),"nonpositive signed history count entered ring");}
    for(U speed:{bits(2),0x7FC12345u}){Effects e;e.enable_history();e.put(Effects::entry+0x18,speed);e.marker_plan(17);check(e.run()==17&&e.get(Effects::reason)==6,"speed equality/unordered entered history");}
    Effects masked;masked.enable_history(1,9);masked.history_cell(0,0,0x12345678);
    check(masked.run()==0x12345678u,"eight-cell history index failed modulo mask");
    Effects future;future.enable_history();future.history_cell(0,0,9,101);future.marker_plan(17);
    check(future.run()==17&&future.mods.empty(),"history timestamp beyond entry84 was consumed");
    Effects integer_overflow;integer_overflow.enable_history();integer_overflow.history_cell(0,0,9,100);integer_overflow.put(0x424F4B7C,0x80000064u);integer_overflow.put(0x4223DC24,0);
    check(integer_overflow.run()==9&&integer_overflow.get(Effects::reason)==2,"NEG/CMOVS INT_MIN quirk changed to a mathematical absolute value");
    Effects reload;reload.enable_history(2,2);reload.history_cell(1,bits(90),9);reload.history_cell(0,0,19);reload.marker_plan(17);
    reload.hook=[&](const std::string& s){if(s=="fmod"&&reload.mods.size()==2)reload.put(Effects::context+0x100C,1);};
    check(reload.run()==17&&reload.mods.size()==3,"history count was not reread after all angular tests failed");
    Effects classified;classified.enable_history();classified.history_cell(0,0x7FC12345u,91);classified.classify_results={2};
    check(classified.run()==91&&classified.classifications.size()==1&&classified.mods[0][0]==0,"AX2 classification did not skip second call/reset angle tozero");
    Effects second;second.enable_history();second.history_cell(0,bits(90),92);second.classify_results={0,1};
    check(second.run()==92&&second.classifications==std::vector<U>{bits(90),bits(90)}&&second.mods[0][0]==0,"second classification did not get restored original angle or AX1 reset");
    Effects unordered;unordered.enable_history();unordered.history_cell(0,bits(90),93);unordered.mod_results={0x7FC12345u};
    check(unordered.run()==93&&unordered.get(Effects::reason)==2,"history JBE treated unordered wrapped metric as failure");
}
void empty_geometry_and_no_state_policy(){
    Effects preference;preference.memory[Effects::entry+0xB0]=1;preference.put(Effects::entry+0x74,bits(30));preference.put(Effects::entry+0x78,bits(50));
    check(preference.run()==2&&preference.atans.empty()&&preference.get(Effects::reason)==4,"empty flag1 preference did not precede origin geometry");
    for(const auto c: {std::array<U,3>{bits(5),bits(90),2},std::array<U,3>{bits(10),bits(5),1},std::array<U,3>{bits(10),bits(10),0}}){
        Effects e;e.put(Effects::entry+0x78,c[0]);e.put(Effects::entry+0x74,c[1]);
        check(e.run()==c[2]&&e.atans==std::vector<std::array<double,2>>{{0,10}},"atan2 widened origin delta or strict10-degree geometry boundary differs");
    }
    Effects nan;nan.mod_results={0x7FC12345u};check(nan.run()==2,"geometric JB did not select2 for unordered metric");
    for(U flag:{0u,0x80u})for(U first:{0u,1u,2u,3u,0xFFFFFFFFu})for(U second:{0u,1u,2u,3u,0xFFFFFFFFu}){
        Effects e;e.memory[Effects::entry+0xB0]=static_cast<std::uint8_t>(flag);e.plans={{e.sequence(0,first),e.sequence(0,second)}};
        U expected;
        if(flag&&(first!=1&&first!=2))expected=first==0?3u:first==3?2u:0u;
        else if(first==second||(second!=1&&second!=2))expected=first==1?2u:1u;
        else expected=0;
        check(e.run()==expected&&e.get(Effects::reason)==6,"all-zero-state first/two-prior-value policy differs");
    }
}
void option_generation_ranking_and_pair_exclusion(){
    Effects prior;const auto sequence=prior.sequence(2,7,0);prior.pairs(sequence,{{0,9},{1,99},{0,7}});prior.plans={{sequence}};
    check(prior.run()==7&&prior.growth_calls==1&&prior.destructions.size()==1,"pair option filtering/inline append/prior membership preservation differs");
    check(prior.destructions[0][1]==8,"nonzero pair marker was incorrectly appended");
    for(bool first_has:{false,true})for(bool second_has:{false,true}){
        Effects e;const auto first=e.sequence(4,1,0),second=e.sequence(5,2,0);e.put(first+4,100);e.put(second+4,100);
        if(first_has)e.pairs(first,{{1,2}});if(second_has)e.pairs(second,{{1,1}});e.plans={{first,second}};
        check(e.run()==(first_has&&second_has?1u:0u),"recent first/second pair exclusion cross-match policy differs");
        check(e.destructions.size()==2&&e.destructions[0][1]==8&&e.destructions[1][1]==12,"recent/option destructor order or default0,2,1 vector differs");
    }
    Effects ranking;const auto initial=ranking.sequence(6,0,0);ranking.pairs(initial,{{0,2},{0,1},{0,3}});
    ranking.plans={{initial,ranking.sequence(6,2,0),ranking.sequence(6,1,0)}};
    check(ranking.run()==3&&ranking.get(Effects::reason)==6,"option not present in sequence order did not win and stop ranking");
    Effects optional;optional.memory[Effects::entry+0xB0]=0x80;optional.plans={{optional.sequence(6,0,0)}};
    check(optional.run()==3&&optional.append_calls==4&&optional.destructions.back()[1]==16,"entry flag80 did not add default option3 in native order");
    Effects stale;const auto top=stale.sequence(6,0,0),old=stale.sequence(4,1,0),newer=stale.sequence(4,2,0);
    stale.pairs(top,{{0,1},{0,2}});stale.put(old+4,0);stale.put(newer+4,100);stale.plans={{top,old,newer}};
    check(stale.run()==2&&stale.count("append-address")==0,"recent-history stale entry did not stop traversal");
    check(stale.count("r"+std::to_string(newer+4))==0,"stale-history break consumed a later stamp");
    Effects refresh;const auto head=refresh.sequence(6,0,0),accepted=refresh.sequence(4,1,0),
        skipped=refresh.sequence(6,99,0),after=refresh.sequence(4,2,0);
    refresh.pairs(head,{{0,1},{0,2}});refresh.pairs(accepted,{{1,2}});refresh.pairs(after,{{1,1}});
    refresh.put(accepted+4,100);refresh.put(after+4,100);refresh.plans={{head,accepted,skipped,after}};
    refresh.hook=[&](const std::string& event){if(event=="append-address"){refresh.put(0x424F4B7C,1000);refresh.put(0x4223DC24,1);}};
    check(refresh.run()==2&&refresh.count("append-address")==1,"recent append did not refresh NOW/SCALE before second candidate's stale decision");
    const auto now_event="r"+std::to_string(0x424F4B7Cu),scale_event="r"+std::to_string(0x4223DC24u);
    check(refresh.count(now_event)==2&&refresh.count(scale_event)==2,"recent globals were cached past append or reloaded for skipped entries");
    const auto append=std::find(refresh.events.begin(),refresh.events.end(),"append-address");
    const auto now=std::find(append+1,refresh.events.end(),now_event);
    check(now!=refresh.events.end()&&now+1!=refresh.events.end()&&*(now+1)==scale_event&&
        std::find(now+2,refresh.events.end(),"r"+std::to_string(after+4))!=refresh.events.end(),"post-append NOW/SCALE load order did not precede later stamp read");
}
void normal_release_and_exception_prefixes(){
    for(U size:{0xFFFu,0x1000u,0xFFFFFFFFu})for(U slack:{0u,0x1Fu,0x20u}){
        Effects e;e.marker_plan(0xDEADBEEF);e.collection_capacity=size;
        e.hook=[&](const std::string& event){if(event=="r"+std::to_string(0x100000u-4u))e.put(0x100000u-4u,(0x100000u-4u)-slack);};
        if(size>=0x1000u&&slack==0x20u){unsupported([&]{e.run();},"invalid metadata did not enter terminal413FFC2A");check(e.get(Effects::reason)==6&&e.releases.empty(),"terminal metadata path rolled back reason or released");}
        else{check(e.run()==0xDEADBEEFu,"normal release changed raw result");check(e.releases==std::vector<std::array<U,2>>{{size>=0x1000u?(0x100000u-4u)-slack:0x100000u,size>=0x1000u?size+0x23u:size}},"native capacity/header/slack/size arithmetic differs");}
    }
    Effects baseline;baseline.marker_plan();baseline.run();
    for(std::size_t failure=0;failure<baseline.events.size();++failure){
        Effects e;e.marker_plan();e.fail_index=failure;bool failed=false;try{e.run();}catch(const Failure&){failed=true;}
        check(failed&&e.events.size()==failure+1,"reader continued after dependency failure");
        check(e.releases.empty(),"exception path invented normal cleanup/native unwind");
        const auto first_write=std::find(e.events.begin(),e.events.end(),"w"+std::to_string(Effects::reason));
        if(first_write!=e.events.end()&&failure!=0)check(e.get(Effects::reason)==0||e.get(Effects::reason)==6,"exception invented reason value");
    }
    Effects missing;missing.marker_plan();missing.memory.erase(Effects::entry+0xB0);
    unsupported([&]{missing.run();},"missing actual property produced invented reader miss");
    check(missing.get(Effects::reason)==0&&missing.releases.empty(),"missing property rolled back reason or guessed cleanup");
}
}

int main(){
    try{
        check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked exceptions/gradual underflow required");
        cache_and_entry_boundaries();early_named_paths_and_real_compact();current_selection_and_keep_joins();
        history_ring_angles_and_filters();empty_geometry_and_no_state_policy();option_generation_ranking_and_pair_exclusion();normal_release_and_exception_prefixes();
        std::cout<<"target feedback reader: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"target feedback reader failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
}
