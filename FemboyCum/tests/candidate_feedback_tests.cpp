#include "fc/candidate_feedback.hpp"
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
using U=std::uint32_t;unsigned checks{};
void check(bool x,const char* m){++checks;if(!x)throw std::runtime_error(m);}
U bits(float x){return std::bit_cast<U>(x);}
template<class T>U word(const T& a,std::size_t o){return static_cast<U>(a[o])|(static_cast<U>(a[o+1])<<8)|(static_cast<U>(a[o+2])<<16)|(static_cast<U>(a[o+3])<<24);}
template<class T>void store(T& a,std::size_t o,U x){for(unsigned i=0;i<4;++i)a[o+i]=static_cast<std::uint8_t>(x>>(8*i));}
struct Failure{};
struct Effects final:fc::CandidateFeedbackEffects,fc::TargetFeedbackCollectionEffects{
    static constexpr U entry=0x10000,object=0x20000,context=0x30000,owner=0x40000,actor=0x50000,
        actor_cell=0x60000,profile=0x70000,peb=0x80000,cell=0x90000,descriptor=0xA0000,array=0xB0000,
        a=0xC0000,b=0xD0000,clock=0xE0000,reference_token=0xF0000;
    fc::CandidateResultRecord candidate{};
    std::map<U,std::uint8_t> memory;
    std::vector<std::string> events;
    std::vector<U> kinds;
    std::vector<std::array<U,2>> writes,releases;
    std::vector<std::array<U,3>> collections;
    std::function<void(const std::string&)> hook;
    std::uint8_t bypass{0x80},gate{};
    U kind3{bits(200)},kind2{bits(200)},target{3},next_allocation{0x200000};
    fc::TargetFeedbackQueryResult reader_query{};
    unsigned queries{},reader_queries{},updates{};
    Effects(){
        candidate.fill(0xA5);store(candidate,0,object);store(candidate,4,entry);store(candidate,0x4C,target);
        store(candidate,0x50,100);store(candidate,0x54,10);candidate[0x58]=0;
        fill(entry,0x100);fill(context,0x1100);fill(profile,0x1000);fill(owner,0x1200);fill(peb,0x100);fill(a,0x50);fill(b,0x50);fill(actor+0x2000,8);fill(clock,4);
        put(peb+0xA8,0x20);put(0x424F639C,profile);put(0x424AFD68,actor_cell);put(actor_cell,actor);put(0x424FD7A8,0);put(0x424FD7AC,0);
        put(0x424B0020,0x1000);put(0x424F4B24,0x2000);put(0x424F4B18,1000);put(0x424F4B7C,100);put(0x4223DC24,10);put(0x4223CA04,clock);put(clock,bits(100));
        put(entry,bits(10));put(entry+0x60,bits(180));put(entry+0x68,bits(180));
        const auto slot=owner+target*68u;put(slot+0x20,cell);put(slot+0x2C,7);put(slot+0x30,2);put(cell,descriptor);put(descriptor+4,array);put(descriptor+8,8);put(array+28,a);put(array,b);
        memory[profile+0x5EC]=1;
        for(U s:{a,b}){memory[s+0x1B]=1;memory[s+0x19]=1;memory[s+0x34]=1;}
        put(a+0x14,0);put(b+0x14,4);memory[b+0x28]=1;put(b+0x2C,17);put(b+0x30,0xDEADBEEF);
    }
    void fill(U address,U size){for(U i=0;i<size;++i)memory[address+i]=0;}
    void put(U address,U x){for(unsigned i=0;i<4;++i)memory[address+i]=static_cast<std::uint8_t>(x>>(8*i));}
    U get(U address)const{U x=0;for(unsigned i=0;i<4;++i){auto p=memory.find(address+i);if(p==memory.end())throw std::runtime_error("undefined fixture DWORD");x|=static_cast<U>(p->second)<<(8*i);}return x;}
    void event(std::string s){events.push_back(s);if(hook)hook(s);}
    U read_word(U address)override{event("r"+std::to_string(address));return get(address);}
    std::uint8_t read_byte(U address)override{event("b"+std::to_string(address));auto p=memory.find(address);if(p==memory.end())throw std::runtime_error("undefined fixture byte");return p->second;}
    void write_word(U address,U x)override{event("w"+std::to_string(address));writes.push_back({address,x});put(address,x);}
    std::uint8_t query_41b72a10_byte_13c(U o)override{check(o==word(candidate,0),"query object was not captured from candidate0");++queries;event("query-stage");return bypass;}
    U prescreen_414793d0_return_bits(fc::CandidateResultRecord& c,U kind)override{check(&c==&candidate&&(kind==3||kind==2),"scalar helper candidate/kind differs");kinds.push_back(kind);event("scalar"+std::to_string(kind));return kind==3?kind3:kind2;}
    U owner_base()override{event("owner");return owner;}
    U local_actor()override{return get(get(0x424AFD68));}
    U origin_offset()override{return get(0x424F4B24);}
    U peb_object()override{event("peb");return peb;}
    std::int32_t tls_epoch()override{return 0;}
    fc::TargetFeedbackQueryResult query_virtual20(U receiver,U index)override{check(receiver==0x5325D3E8u&&index==target,"reader query target/receiver differs");++reader_queries;event("query-reader");return reader_query;}
    std::uint8_t gate_41b71c70()override{event("gate");return gate;}
    U selection_41348a60(U,U,U)override{throw std::logic_error("unused selection helper");}
    U context_41343b20(U index)override{check(index==target,"context target differs");return context;}
    std::uint8_t predicate_413353e0(U c,U o)override{check(c==context&&o==object,"predicate args differ");return 0;}
    U entity_413130e0(U property)override{check(property==actor+0x1000,"entity property differs");return 0x12340000;}
    void update_413fd8f0(U e,U o,U entity,U worker)override{check(e==entry&&o==object&&entity==0x12340000&&worker==reference_token,"native reference-pointer token was not forwarded");++updates;event("update");}
    std::uint16_t classify_float_bits(U value)override{if((value&0x7F800000u)!=0x7F800000u)return 0;return(value&0x7FFFFFu)?2:1;}
    U fmod_return_bits(double value,double modulus)override{return bits(static_cast<float>(std::fmod(value,modulus)));}
    U atan2_return_bits(double y,double x)override{return bits(static_cast<float>(std::atan2(y,x)));}
    void grow_pointer_vector_412f0f50(fc::TargetFeedbackPointerVector& out,U position,U& token)override{check(position==out.end&&out.end==out.capacity&&out.begin==0,"real collector growth differs");const auto base=next_allocation;next_allocation+=0x1000;fill(base,0x100);put(base,token);out={base,base+4,base+0x100};}
    void collect_414c3840(U slot,fc::TargetFeedbackPointerVector& out,U e,U optional)override{check(slot==owner+(target<<6)+(target<<2)&&e==entry,"actual collector slot/entry identity differs");collections.push_back({slot,e,optional});event("collect");fc::collect_target_feedback_ordinary(slot,out,e,optional,*this);}
    void release_41da7be5(U allocation,U size)override{event("release");releases.push_back({allocation,size});}
    void grow_insert_412f0f50(fc::TargetFeedbackPointerVector&,U,U)override{throw std::logic_error("unused option growth");}
    void append_41335240(fc::TargetFeedbackPointerVector&,fc::TargetFeedbackWordSource)override{throw std::logic_error("unused option append");}
    void destroy_412a25c0(fc::TargetFeedbackPointerVector&)override{throw std::logic_error("unused option destructor");}
    void run(){fc::prepare_candidate_feedback_ordinary(candidate,reference_token,*this);}
    unsigned count(const std::string& s)const{return static_cast<unsigned>(std::count(events.begin(),events.end(),s));}
};
void scalar_gates_and_raw_bits(){
    struct Case{U flags,result3,result2,minimum,health;bool qualified;std::vector<U> calls;};
    const std::vector<Case> cases={
        {0,bits(200),bits(200),10,100,false,{}},{6,bits(200),bits(300),10,100,true,{3}},
        {6,bits(9),bits(200),10,100,true,{3,2}},{6,0x7FC12345u,bits(9),10,100,false,{3,2}},
        {2,0,bits(100),100,100,true,{2}},{4,bits(99.9f),0,10,100,false,{3}},
        {4,bits(100.9f),0,10,100,true,{3}},{4,0x7F800000u,0,10,0x80000000u,true,{3}},
        {4,0x7F800000u,0,10,0,false,{3}},{4,0x4F000000u,0,10,0x80000000u,true,{3}},
        {4,0xCF000000u,0,0x80000000u,0x80000000u,true,{3}},
        {4,0x7F812345u,0,0x80000000u,0x80000000u,false,{3}},
    };
    for(const auto& c:cases){Effects e;e.candidate[0x58]=static_cast<std::uint8_t>(c.flags);e.kind3=c.result3;e.kind2=c.result2;store(e.candidate,0x54,c.minimum);store(e.candidate,0x50,c.health);e.put(Effects::entry+0xB0,0xFA55F3A5u);
        const auto before=e.candidate;e.run();
        check(e.candidate[0x19]==static_cast<std::uint8_t>(c.qualified)&&e.kinds==c.calls,"kind3/kind2 scalar gate order/threshold/CVTT/signed health differs");
        check(e.get(Effects::entry+0xB0)==(c.qualified?0xFA55F7A5u:0xFA55F3A5u&0xFFFFFBFFu),"entryB0 did not preserve every bit except400");
        check(word(e.candidate,0xE0)==0&&word(e.candidate,0xDC)==0&&word(e.candidate,0xE4)==0&&e.reader_queries==0&&e.collections.empty(),"raw nonzero query byte bypassed initial fields or entered feedback");
        for(std::size_t i=0;i<e.candidate.size();++i)if(i!=0x19&&(i<0xDC||i>=0xE8))check(e.candidate[i]==before[i],"candidate stage wrote unrelated byte");
    }
}
void actual_call_mutations_and_partial_writes(){
    Effects e;e.candidate[0x58]=4;e.kind3=bits(200);e.kind2=bits(200);
    e.hook=[&](const std::string& s){if(s=="query-stage"){check(word(e.candidate,0xE0)==0xA5A5A5A5u,"query occurred after resets");}
        if(s=="scalar3"){check(word(e.candidate,0xE0)==0&&word(e.candidate,0xDC)==0&&word(e.candidate,0xE4)==0,"resets did not precede scalar helper");store(e.candidate,0x54,201);e.candidate[0x58]=2;}
        if(s=="scalar2"){store(e.candidate,0x54,1);store(e.candidate,0x50,200);store(e.candidate,0xE0,11);store(e.candidate,0xDC,12);store(e.candidate,0xE4,13);}};
    e.run();check(e.kinds==std::vector<U>{3,2}&&e.candidate[0x19]==1&&word(e.candidate,0xE0)==11&&word(e.candidate,0xDC)==12&&word(e.candidate,0xE4)==13,"fresh flags/threshold/health or post-reset actual helper mutations were lost");
    Effects redirected;redirected.candidate[0x58]=4;const U alternate=0x110000;redirected.fill(alternate,0x100);redirected.put(alternate+0xB0,0x12340000);
    redirected.hook=[&](const std::string& s){if(s=="scalar3")store(redirected.candidate,4,alternate);};redirected.run();
    check(redirected.get(alternate+0xB0)==0x12340400&&redirected.get(Effects::entry+0xB0)==0,"entry flags used candidate4 cached before scalar helper");
    for(const auto& failure:std::array<std::string,4>{"query-stage","scalar3","r"+std::to_string(Effects::entry+0xB0),"w"+std::to_string(Effects::entry+0xB0)}){
        Effects f;f.candidate[0x58]=4;const auto before=f.candidate;f.hook=[&](const std::string& s){if(s==failure)throw Failure{};};bool failed=false;try{f.run();}catch(const Failure&){failed=true;}
        check(failed&&f.events.back()==failure,"candidate dependency failure was swallowed or execution continued");
        if(failure=="query-stage")check(f.candidate==before,"failed initial query changed candidate before returning output byte");
        else check(word(f.candidate,0xE0)==0&&word(f.candidate,0xDC)==0&&word(f.candidate,0xE4)==0,"later failure rolled back initial resets");
    }
}
void compact_cache_full_wrapper(){
    for(U selector:{0u,1u,2u,255u}){
        Effects e;e.put(Effects::entry+0xB0,0x40);e.memory[Effects::profile+0x5EE]=static_cast<std::uint8_t>(selector);e.memory[Effects::profile+(selector==0?0x5EC:0x5ED)]=1;e.put(Effects::entry+0x50,0x89ABCDEF);e.put(Effects::entry+0x54,1000);
        check(fc::read_candidate_feedback_compact_cached_ordinary(Effects::entry,0xFFFFFFFFu,e.target,e)==0x89ABCDEFu&&e.collections.empty(),"compact cache raw hit/selector/unused argument differs");
    }
    Effects off;off.put(Effects::entry+0x50,7);off.put(Effects::entry+0x54,8);
    check(fc::read_candidate_feedback_compact_cached_ordinary(Effects::entry,0,off.target,off)==0&&off.count("gate")==0&&off.writes==std::vector<std::array<U,2>>{{Effects::entry+0x50,0},{Effects::entry+0x54,0}},"compact disabled clear/gate laziness differs");
    Effects real;real.put(Effects::entry+0xB0,0x60);real.memory[Effects::a+0x1C]=real.memory[Effects::b+0x1C]=1;
    real.hook=[&](const std::string& s){if(s=="release")real.put(0x424F4B18,1234);};
    check(fc::read_candidate_feedback_compact_cached_ordinary(Effects::entry,0,real.target,real)==0xDEADBEEFu&&real.get(Effects::entry+0x50)==0xDEADBEEFu&&real.get(Effects::entry+0x54)==1234,"real collector/compact wrapper raw miss/fresh publication differs");
    check(real.collections.size()==1&&real.releases.size()==1,"compact wrapper substituted a completed policy result");
}
void real_candidate_feedback_pipeline(){
    for(bool qualified:{false,true}){
        Effects e;e.bypass=0;e.candidate[0x58]=4;e.kind3=bits(qualified?200.0f:9.0f);e.put(Effects::entry+0xB0,0x20);e.put(Effects::entry+0x48,9);e.memory[Effects::entry+0x44]=1;
        e.put(Effects::a+0x14,4);e.put(Effects::a+0xC,3);e.memory[Effects::a+0x19]=0;e.memory[Effects::a+0x34]=1;
        e.memory[Effects::b+0x19]=1;e.memory[Effects::b+0x34]=0;e.run();
        check(e.candidate[0x19]==static_cast<std::uint8_t>(qualified)&&word(e.candidate,0xE0)==0,"real candidate flag/compact initial stage differs");
        check(word(e.candidate,0xDC)==(qualified?9u:17u)&&word(e.candidate,0xE4)==(qualified?5u:6u),"actualB0bit400 did not join large-reader stale-preservation/fallback reason policy");
        check(e.collections.size()==(qualified?1u:2u)&&e.collections[0][2]==Effects::entry+0x48&&e.releases.size()==e.collections.size()&&e.updates==1,"real candidate→cachedreader→collector chain bypassed controller or lost optional pointer/cleanup");
    }
    Effects raw;raw.bypass=0;raw.put(Effects::entry+0xB0,0x60);raw.memory[Effects::a+0x1C]=raw.memory[Effects::b+0x1C]=1;raw.run();
    check(word(raw.candidate,0xE0)==0xDEADBEEFu&&word(raw.candidate,0xDC)==17&&word(raw.candidate,0xE4)==6,"noncanonical compact E0 did not pass through actual large/cache controller");
    Effects reason;reason.bypass=0;reason.put(Effects::entry+0xB0,0x20);reason.reader_query={1,std::uint8_t{1}};const U alternate=0x110000;reason.fill(alternate,0x100);reason.put(alternate+0x58,77);
    reason.hook=[&](const std::string& s){if(s=="query-reader")store(reason.candidate,4,alternate);};reason.run();
    check(word(reason.candidate,0xDC)==0&&word(reason.candidate,0xE4)==77,"post-reader E4 reason copy used entry pointer cached before actual call");
}
}
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
    scalar_gates_and_raw_bits();actual_call_mutations_and_partial_writes();compact_cache_full_wrapper();real_candidate_feedback_pipeline();
    std::cout<<"candidate feedback: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate feedback failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
