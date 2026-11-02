#include "fc/candidate_population.hpp"
#include <algorithm>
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
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
U bits(float value){return std::bit_cast<U>(value);}
template<class T>U word(const T& a,std::size_t o){return static_cast<U>(a[o])|static_cast<U>(a[o+1])<<8|static_cast<U>(a[o+2])<<16|static_cast<U>(a[o+3])<<24;}
template<class T>void store(T& a,std::size_t o,U value){for(unsigned i=0;i<4;++i)a[o+i]=static_cast<std::uint8_t>(value>>(8*i));}
float mul(float a,float b){volatile float value=a*b;return value;}
float add(float a,float b){volatile float value=a+b;return value;}
float sub(float a,float b){volatile float value=a-b;return value;}
struct Failure{};
struct Math final:fc::CandidateGeometryMath{
    std::function<void()> first_atan;bool used{};
    double atan2_value(double y,double x)noexcept override{if(!used&&first_atan){used=true;first_atan();}return std::atan2(y,x);}
    double fmod_value(double a,double b)noexcept override{return std::fmod(a,b);}
    float sqrt_value(float a)noexcept override{return std::sqrt(a);}
};
struct Fixture final:fc::CandidatePopulationEffects{
    static constexpr U entry=0x10000,alternate=0x20000,owner=0x30000,clock=0x40000,shared=0x50000,peb=0x60000,convar=0x70000,lookup_context=0x80000;
    fc::CandidateResultRecord record;
    std::array<std::uint8_t,12> reference{};
    std::map<U,U> memory;
    std::map<U,U> bytes;
    std::vector<std::string> events;
    std::vector<U> quads;
    std::function<void(const std::string&)> hook;
    U integer_value{},float_bits{bits(.05f)},fallback{64},context{},lookup_index{};
    U expected_float_receiver{0x2E18D9F8u};
    std::uint8_t condition{};
    std::array<U,2> view{};
    Math math;
    Fixture(){
        record.fill(0xA5);store(record,0x4C,3);
        memory={{0x42501CA4u,0},{0x42241C4Cu,0},{0x424B004Cu,owner},{0x4223CA04u,clock},
            {clock+0x20,bits(.015625f)},{entry+0xB0,0},{entry+0x38,bits(6)},{entry+0x2C,bits(-6)},{entry+8,bits(30)},
            {entry,bits(10)},{entry+4,bits(20)},{entry+0x24,bits(-2)},{entry+0x28,bits(-4)},
            {entry+0x30,bits(2)},{entry+0x34,bits(4)},{entry+0x94,bits(1)},
            {0x4223E328u,3},{0x42241A3Cu,0},{0x42504F3Cu,2},{0x42504F1Cu,0},{0x4223F428u,shared},
            {shared+0x4D3C,0},{0x425007F8u,0},{0x4223FE28u,0},
            {peb+0xA8,0x20},{peb+0xA4,0},{peb+0xB8,0},{peb+0xBC,0},{peb+0x64,0},
            {owner+0x435944,bits(.1f)},{owner+0x435940,bits(.02f)},
            {0x424F4B7Cu,64},{0x4250097Cu,128},{0x424B1C74u,0},
            {lookup_context+0x2C,7},{lookup_context+0x4C,7}};
        bytes={{0x425009DCu,0},{0x425009E9u,0},{0x425009BCu,0},{entry+0xA5,0},{alternate+0xA5,1}};
        for(U i=0;i<24;++i)memory[0x42504EDCu+i*4]=5;
    }
    void event(std::string name){events.push_back(name);if(hook)hook(name);}
    U get(U address){auto it=memory.find(address);if(it==memory.end())throw fc::UnsupportedCandidatePopulationPath("missing fixture word");return it->second;}
    U global_word(U address)override{event("g"+std::to_string(address));return get(address);}
    std::uint8_t global_byte(U address)override{event("b"+std::to_string(address));auto it=bytes.find(address);if(it==bytes.end())throw fc::UnsupportedCandidatePopulationPath("missing fixture byte");return static_cast<std::uint8_t>(it->second);}
    U read_word(U object,U offset)override{event("r"+std::to_string(object+offset));return get(object+offset);}
    std::array<U,2> read_pair(U object,U offset)override{event("p"+std::to_string(object+offset));return{get(object+offset),get(object+offset+4)};}
    std::uint8_t read_byte(U object,U offset)override{
        event("e"+std::to_string(object+offset));const auto address=object+offset;auto it=bytes.find(address);
        if(it!=bytes.end())return static_cast<std::uint8_t>(it->second);return static_cast<std::uint8_t>(get(address));
    }
    std::array<U,4> read_history_quad4(U index)override{quads.push_back(index);event("quad"+std::to_string(index));return{get(0x42504EDCu+index*4),get(0x42504EDCu+(index+1)*4),get(0x42504EDCu+(index+2)*4),get(0x42504EDCu+(index+3)*4)};}
    std::array<U,2> view_angles_xy()override{event("view");return view;}
    U peb_object()override{event("peb");return peb;}
    U integer_virtual34(U receiver)override{check(receiver==convar,"integer receiver differs");event("integer");return integer_value;}
    U float_virtual30_return_bits(U receiver)override{check(receiver==expected_float_receiver,"float receiver differs");event("float");return float_bits;}
    std::uint8_t condition_414f21d0_al()override{event("condition");return condition;}
    U fallback_414f2d80_eax()override{event("fallback");return fallback;}
    U context_41343b20(U index)override{lookup_index=index;event("lookup");return context;}
    void direction_angles_41575170(const fc::PointScalarBits3&,fc::PointScalarBits3& out)override{
        check(out==fc::PointScalarBits3{},"exceptional direction output did not start zero");event("direction-exceptional");out={bits(90),0,0};
    }
    U angle_metric_41573e80_return_bits(const std::array<U,2>&,const fc::PointScalarBits3&)override{event("metric-exceptional");return bits(123);}
    void run(U a=64,U b=200){fc::populate_candidate_ordinary(record,entry,reference,a,b,math,*this);}
    void main_path(){memory[0x42241C4Cu]=1;}
    unsigned count(const std::string& name)const{return static_cast<unsigned>(std::count(events.begin(),events.end(),name));}
};
struct RawWindow final:fc::CandidatePopulationWindowBindings{
    static constexpr U base=0x1000000u;
    Fixture& effects;
    std::array<std::uint8_t,0x80> memory;
    U captured_output{};
    explicit RawWindow(Fixture& fixture):effects(fixture){
        memory.fill(0xA5);store(memory,0x24,bits(1));store(memory,0x28,bits(.2f));
        store(memory,0x2C,base+0x48);store(memory,0x30,base+0x44);store(memory,0x34,base+0x40);
        store(memory,0x40,64);store(memory,0x44,200);
    }
    U read_token(U token){const auto offset=token-base;if(offset>memory.size()||memory.size()-offset<4)
        throw fc::UnsupportedCandidatePopulationPath("undefined raw window DWORD");return word(memory,offset);}
    bool has_byte_output()override{effects.event("w:output-presence");captured_output=word(memory,0x2C);return captured_output!=0;}
    std::optional<U> read_local_a()override{effects.event("w:a");const auto pointer=word(memory,0x34);return pointer?std::optional<U>{read_token(pointer)}:std::nullopt;}
    std::optional<U> read_local_b()override{effects.event("w:b");const auto pointer=word(memory,0x30);return pointer?std::optional<U>{read_token(pointer)}:std::nullopt;}
    U input_time_bits()override{effects.event("w:time");return word(memory,0x24);}
    U window_bits()override{effects.event("w:window");return word(memory,0x28);}
    void write_byte_output(std::uint8_t value)override{effects.event("w:output");const auto offset=captured_output-base;
        if(offset>=memory.size())throw fc::UnsupportedCandidatePopulationPath("undefined raw window output");memory[offset]=value;}
    void write_scratch(U offset,U value)override{effects.event("w:write"+std::to_string(offset));
        if(offset>12||offset%4!=0)throw Failure{};store(memory,offset,value);}
    U read_scratch(U offset)override{effects.event("w:read"+std::to_string(offset));
        if(offset>12||offset%4!=0)throw Failure{};return word(memory,offset);}
    bool run(){return fc::candidate_population_window_live_ordinary(Fixture::owner,*this,effects);}
};
void geometry_and_retained_fields(){
    for(U flags:{0u,0x80u,0x81u,0x10u,0x90u,0xFFFFFFFFu}){
        Fixture f;f.memory[Fixture::entry+0xB0]=flags;const auto before=f.record;f.run();
        fc::CandidateGeometryRecord expected=before;Math math;
        fc::populate_candidate_geometry_prefix(expected,{Fixture::entry,{10,20,30},{-2,-4,-6},{2,4,6},flags},{},{},math);
        for(std::size_t i=0;i<f.record.size();++i){
            if(i>=0x14&&i<=0x16)continue;
            check(f.record[i]==expected[i],"full population geometry/retained byte differs from existing real geometry component");
        }
        check(f.record[0x14]==1&&f.record[0x15]==1&&f.record[0x16]==0&&f.record[0x17]==0xA5,"fast flag writes or retained17 differ");
        check(f.count("condition")==0&&f.count("float")==0&&f.lookup_index==3,"fast flag path consumed slow helper or skipped lookup");
    }
    Fixture zero;for(U o:{0u,4u,8u,0x24u,0x28u,0x2Cu,0x30u,0x34u,0x38u})zero.memory[Fixture::entry+o]=0;
    zero.run();check(word(zero.record,0xD0)==0&&word(zero.record,0xD4)==bits(89),"zero direction native pitch90/metric89 quirk differs");
    Fixture fresh;fresh.math.first_atan=[&]{fresh.view={bits(20),bits(30)};};fresh.run();
    Math math;const auto angles=fc::candidate_direction_angles({10,20,30},math);
    const auto expected=fc::candidate_angle_metric({20,30,0},angles,math);
    check(word(fresh.record,0xD4)==bits(expected),"view was acquired before actual direction math completed");
}
void direct_fast_and_window_math(){
    for(U convar:{0u,Fixture::convar})for(U integer:{0u,1u,0xFFFFFFFFu})for(U global:{0u,1u,0x80000000u}){
        Fixture f;f.memory[0x42501CA4u]=convar;f.integer_value=integer;f.memory[0x42241C4Cu]=global;
        const bool expected=(convar==0||integer==0)&&global==0;
        check(fc::candidate_population_fast_gate_ordinary(f)==expected,"real fast helper Boolean policy differs");
        check(f.count("integer")==static_cast<unsigned>(convar!=0),"fast convar call lazy branch differs");
        check(f.count("g"+std::to_string(0x42241C4Cu))==static_cast<unsigned>(convar==0||integer==0),"fast helper eagerly read final global");
    }
    const std::array<U,7> values{bits(-1),0u,bits(.05f),bits(.2f),0x7F800000u,0x7FC12345u,0x7F812345u};
    for(U v:values)for(U combined:values)for(U window:{0u,bits(.2f),0x7FC54321u}){
        Fixture f;f.main_path();f.float_bits=v;f.memory[Fixture::owner+0x435944]=combined;f.memory[Fixture::owner+0x435940]=0;
        const U a=64,b=200;std::uint8_t out=0xA5;
        const bool result=fc::candidate_population_window_ordinary(Fixture::owner,bits(1),window,&out,&b,&a,f);
        const auto cv=std::bit_cast<float>(v),sum=add(std::bit_cast<float>(combined),0);
        const auto maximum=0.0f>sum?0.0f:sum;const auto selected=cv<sum?cv:maximum;
        const auto difference=std::fabs(add(sub(1.0f,mul(.015625f,64.0f)),selected));
        const auto w=std::bit_cast<float>(window);
        check(result==(std::isnan(difference)||std::isnan(w)||difference<=w),"window MAXSS/bitselect/abs/SETBE NaN math differs");
        const auto elapsed=sub(mul(200.0f,.015625f),cv);
        const auto truncated=_mm_cvttss_si32(_mm_set_ss(elapsed));
        check(out==static_cast<std::uint8_t>(static_cast<float>(truncated)<1.0f),"byte output CVTT/CVTDQ/SETB policy differs");
    }
    Fixture refresh;refresh.main_path();const U a=64,b=64;std::uint8_t out=9;
    refresh.hook=[&](const std::string& e){if(e=="float")refresh.memory[Fixture::clock+0x20]=bits(.03125f);};
    check(fc::candidate_population_window_ordinary(Fixture::owner,bits(1),bits(.2f),&out,&b,&a,refresh)&&out==0,
        "saved versus fresh interval or localA/B load order differs");
    Fixture pointees;pointees.main_path();U mutable_a=64,mutable_b=64;out=9;
    pointees.hook=[&](const std::string& e){if(e=="float"){mutable_a=0;mutable_b=200;}};
    check(fc::candidate_population_window_ordinary(Fixture::owner,bits(1),bits(.2f),&out,&mutable_b,&mutable_a,pointees)&&out==0,
        "localA was not captured before virtual30 or localB was not read after it");
    check(mutable_a==0&&mutable_b==200,"direct localA/B mutation fixture did not reach actual helper boundary");
    Fixture nulls;nulls.main_path();check(fc::candidate_population_window_ordinary(Fixture::owner,bits(1),bits(.2f),nullptr,nullptr,nullptr,nulls),"null localA fallback ordinary helper failed");
    check(nulls.count("fallback")==1&&nulls.count("b"+std::to_string(0x425009E9u))==0,"null byte output consumed localB fallback inputs");
    U alias_a=64;Fixture alias;alias.main_path();
    check(fc::candidate_population_window_ordinary(Fixture::owner,bits(1),bits(.2f),reinterpret_cast<std::uint8_t*>(&alias_a),&b,&alias_a,alias),
        "byte output alias invalidated already captured localA");
}
void real_history_reduction_and_outer_join(){
    for(U n:{0u,1u,2u,3u,7u,8u,9u,15u,16u,17u,0x80000000u,0xFFFFFFFFu})for(U value:{0u,0x80000000u,0x7FFFFFFFu,0xFFFFFFFFu})for(bool uniform:{false,true}){
        Fixture f;f.main_path();f.condition=0xFF;f.memory[Fixture::clock+0x20]=bits(.05f);f.memory[Fixture::entry+0x94]=bits(.125f);
        f.float_bits=0;f.memory[Fixture::owner+0x435944]=0;f.memory[Fixture::owner+0x435940]=0;f.memory[0x42504F3Cu]=n;
        for(U i=0;i<24;++i)f.memory[0x42504EDCu+i*4]=value;
        if(!uniform&&n>=2&&n<24)f.memory[0x42504EDCu+4]=value^1u;
        // The actual threshold global is also history DWORD16. Preserve that
        // shared address rather than supplying contradictory independent cells.
        f.memory[0x42504F1Cu]=0;
        f.run(0,0);
        const bool selected=std::bit_cast<std::int32_t>(n)>=2&&uniform&&(n<=16||value==0);
        check(f.record[0x14]==static_cast<std::uint8_t>(selected),"signed history min/max/outer interval policy differs");
        const auto groups=std::bit_cast<std::int32_t>(n)>=2?n/8:0u;
        check(f.quads.size()==groups*2u,"native history load grouping differs");
        for(U i=0;i<f.quads.size();++i)check(f.quads[i]==i*4u,"history quad raw index order differs");
    }
    Fixture joined;joined.main_path();joined.memory[Fixture::entry+0xB0]=0x10;joined.context=Fixture::lookup_context;
    joined.hook=[&](const std::string& e){if(e=="float"){store(joined.record,4,Fixture::alternate);store(joined.record,0x4C,0xFFFFFFFFu);}};
    joined.run(64,200);check(joined.record[0x14]==1&&joined.record[0x15]==0&&joined.record[0x16]==1&&joined.record[0x17]==1,
        "real helper B-before-A ABI, captured entry16 or fresh final entry4/lookup join differs");
    check(joined.lookup_index==0xFFFFFFFFu,"lookup raw index was clamped or captured before helper mutation");
}
void failures_and_exceptional_geometry(){
    const std::vector<std::string> failpoints={"r"+std::to_string(Fixture::entry+0x38),"view","g"+std::to_string(0x424B004Cu),"condition","peb","float","e"+std::to_string(Fixture::entry+0xB0),"lookup"};
    for(const auto& point:failpoints){Fixture f;f.main_path();f.hook=[&](const std::string& e){if(e==point)throw Failure{};};bool caught=false;try{f.run();}catch(const Failure&){caught=true;}
        check(caught&&f.events.back()==point,"dependency throw was swallowed or followed by additional stores/calls");
        check(word(f.record,4)==Fixture::entry&&word(f.record,0xD8)==3,"partial failure lost initial entry/D8 writes");
        if(point=="e"+std::to_string(Fixture::entry+0xB0))check(f.record[0x14]==1&&f.record[0x15]==0&&f.record[0x16]==0xA5,"failed final entry flag read rolled back earlier helper outputs");
    }
    Fixture missing;missing.main_path();missing.memory[Fixture::peb+0xA8]=0x21;bool caught=false;
    try{missing.run();}catch(const fc::UnsupportedCandidatePopulationPath&){caught=true;}
    check(caught&&missing.count("float")==0&&missing.record[0x14]==0xA5&&word(missing.record,0xD4)!=0xA5A5A5A5u,"bad PEB branch fabricated ordinary output or lost geometry prefix");
    Fixture exceptional;exceptional.memory[Fixture::entry]=0x7FC12345u;exceptional.view={0x7FC54321u,0};exceptional.run();
    check(exceptional.count("direction-exceptional")==1&&exceptional.count("metric-exceptional")==1&&word(exceptional.record,0xD4)==bits(123),
        "exceptional native geometry boundary was silently replaced with finite math");
    Fixture short_reference;bool short_caught=false;try{fc::populate_candidate_ordinary(short_reference.record,Fixture::entry,
        std::span<const std::uint8_t>{short_reference.reference.data(),8},0,0,short_reference.math,short_reference);}catch(const fc::UnsupportedCandidatePopulationPath&){short_caught=true;}
    check(short_caught&&word(short_reference.record,8)==bits(10)&&word(short_reference.record,0xD0)==0xA5A5A5A5u,"missing referenceZ was eagerly read or lost center prefix");
}
void complete_window_dispatch_and_aliases(){
    const std::array<std::array<U,2>,6> deltas{{{3,0},{2,0},{0x80000000u,1},{0x7FFFFFFFu,0xFFFFFFFFu},{0,0xFFFFFFFFu},{0xFFFFFFFFu,0}}};
    for(bool override:{false,true})for(bool condition:{false,true})for(const auto delta:deltas)
    for(U threshold:{0u,3u,0x80000000u})for(U gate:{0u,3u,0xFFFFFFFFu})for(bool uniform:{false,true}){
        Fixture f;f.main_path();f.bytes[0x425009DCu]=static_cast<U>(override);f.condition=static_cast<std::uint8_t>(condition?0xFF:0);
        f.memory[Fixture::clock+0x20]=bits(.05f);f.memory[Fixture::entry+0x94]=bits(.125f);f.float_bits=0;
        f.memory[Fixture::owner+0x435944]=0;f.memory[Fixture::owner+0x435940]=0;
        f.memory[0x4223E328u]=delta[0];f.memory[0x42241A3Cu]=delta[1];f.memory[0x42504F1Cu]=threshold;
        f.memory[Fixture::shared+0x4D3C]=2;f.memory[0x425007F8u]=gate;
        if(!uniform)f.memory[0x42504EDCu+4]=6;
        f.run(0,0);
        const bool range=(condition&&!override)||std::bit_cast<std::int32_t>(delta[0]-delta[1])>=3;
        const bool scanned=range&&std::bit_cast<std::int32_t>(threshold)<=2&&std::bit_cast<std::int32_t>(gate)<=2;
        const bool expected=override||!condition||(scanned&&uniform);
        check(f.record[0x14]==static_cast<std::uint8_t>(expected),"override/condition/wrapped interval/history threshold dispatch differs");
        check(f.count("condition")==static_cast<unsigned>(!override),"override branch consumed condition helper");
        check(f.count("g"+std::to_string(0x42504EDCu))==static_cast<unsigned>(scanned),"history data was acquired eagerly or skipped");
    }
    for(U a:{0u,64u,0x80000000u,0x7FFFFFFFu})for(U interval:{0u,bits(-.015625f),bits(.015625f),0x00000001u,0x7F800000u,0x7FC12345u})for(U time:{0u,bits(1),0x7FC45678u}){
        Fixture f;f.main_path();f.memory[Fixture::clock+0x20]=interval;U b=a;std::uint8_t out=9;
        const bool result=fc::candidate_population_window_ordinary(Fixture::owner,time,bits(.2f),&out,&b,&a,f);
        const auto av=static_cast<float>(std::bit_cast<std::int32_t>(a)),iv=std::bit_cast<float>(interval),tv=std::bit_cast<float>(time);
        const auto difference=std::fabs(add(sub(tv,mul(iv,av)),.05f));
        check(result==(std::isnan(difference)||difference<=.2f),"window signed conversion/interval exceptional arithmetic differs");
        const auto elapsed=sub(mul(av,iv),.05f);const auto q=_mm_cvttss_si32(_mm_set_ss(elapsed));
        check(out==static_cast<std::uint8_t>(std::isnan(tv)||static_cast<float>(q)<tv),"window byte output unordered/signed-CVTT conversion differs");
    }
    for(U first:{0u,255u})for(U second:{0u,255u}){
        Fixture f;f.main_path();f.bytes[0x425009E9u]=first;f.bytes[0x425009BCu]=second;
        const U a=64;std::uint8_t out=9;
        fc::candidate_population_window_ordinary(Fixture::owner,bits(1),bits(.2f),&out,nullptr,&a,f);
        check(out==static_cast<std::uint8_t>((first|second)==0),"null localB actual count selector/addition differs");
        check(f.count("b"+std::to_string(0x425009E9u))==1&&f.count("b"+std::to_string(0x425009BCu))==1,
            "localB fallback skipped one of the two raw byte reads");
    }
    Fixture alias;fc::populate_candidate_ordinary(alias.record,Fixture::entry,
        std::span<const std::uint8_t>{alias.record.data()+8,12},64,200,alias.math,alias);
    check(word(alias.record,0xD0)==0&&word(alias.record,0xD4)==bits(89),"reference aliased to center was captured before native center publication");
    Fixture fresh;fresh.main_path();fresh.memory[Fixture::entry+0xB0]=0x80;
    fresh.hook=[&](const std::string& e){if(e=="float")fresh.memory[Fixture::entry+0xB0]=0x10;};fresh.run();
    check(word(fresh.record,0xD8)==4&&fresh.record[0x16]==1,"flag16 reused geometry's initial entry flags instead of a fresh post-helper byte");
    Fixture toggled;toggled.memory[0x42501CA4u]=Fixture::convar;
    toggled.hook=[&](const std::string& e){if(e=="integer")toggled.integer_value=toggled.count("integer")==1?1u:0u;};toggled.run();
    check(toggled.count("integer")==2&&toggled.count("float")==0&&toggled.count("peb")==0&&toggled.record[0x14]==1&&toggled.record[0x15]==1,
        "real window helper did not reevaluate its own fast gate after outer helper call");
    for(unsigned retained=0;retained<256;++retained){Fixture f;f.record[0x17]=static_cast<std::uint8_t>(retained);f.run();
        check(f.record[0x17]==retained,"false final lookup cleared a noncanonical incoming flag17");}
}
void live_window_storage_and_laziness(){
    Fixture f;f.main_path();RawWindow raw(f);const auto incoming=raw.memory;
    check(raw.run()&&raw.memory[0x48]==0,"raw window normal result/byte output differs");
    check(word(raw.memory,0)==bits(64)&&word(raw.memory,4)==bits(.015625f)&&word(raw.memory,8)==bits(.05f)&&word(raw.memory,12)==0x2E18D9F8u,
        "raw native scratch0/4/8/C publication differs");
    for(unsigned i=0x10;i<raw.memory.size();++i)if(i!=0x48)check(raw.memory[i]==incoming[i],"raw window wrote outside native scratch/output cells");
    std::vector<std::string> storage_events;for(const auto& e:f.events)if(e.starts_with("w:"))storage_events.push_back(e);
    const std::vector<std::string> expected_events={"w:output-presence","w:a","w:write4","w:write12","w:read12","w:write0",
        "w:write12","w:read12","w:write8","w:read8","w:time","w:b","w:output","w:read4","w:read0","w:window"};
    check(storage_events==expected_events,"raw window native projection/write/read order differs");

    Fixture fast;RawWindow quick(fast);store(quick.memory,0x30,0xDEADBEEFu);store(quick.memory,0x34,0xDEADBEEFu);const auto fast_before=quick.memory;
    check(quick.run()&&quick.memory[0x48]==1,"raw fast window did not publish output1");
    for(unsigned i=0;i<0x10;++i)check(quick.memory[i]==fast_before[i],"fast window fabricated initialized scratch");
    check(fast.count("w:a")==0&&fast.count("w:b")==0&&fast.count("w:time")==0&&fast.count("w:window")==0,"fast window eagerly read unused argument inputs");
    for(bool initially_present:{false,true}){
        Fixture capture;capture.memory[0x42501CA4u]=Fixture::convar;RawWindow captured(capture);
        store(captured.memory,0x2C,initially_present?RawWindow::base+0x48:0);
        capture.hook=[&](const std::string& e){if(e=="integer")store(captured.memory,0x2C,initially_present?0:RawWindow::base+0x49);};
        check(captured.run(),"captured-output fast path failed");
        check(captured.memory[0x48]==(initially_present?1:0xA5)&&captured.memory[0x49]==0xA5,"byte output identity/presence was reread after actual integer call");
        check(capture.count("w:output-presence")==1&&capture.count("w:output")==static_cast<unsigned>(initially_present),"output EDI was not captured exactly once");
    }
    Fixture null;null.main_path();RawWindow nulls(null);store(nulls.memory,0x2C,0);store(nulls.memory,0x30,0xDEADBEEFu);store(nulls.memory,0x34,0);
    check(nulls.run()&&null.count("fallback")==1&&null.count("w:b")==0,"null output/A failed lazy B domain or actual A fallback");

    Fixture shared;shared.main_path();RawWindow both(shared);store(both.memory,0x30,RawWindow::base+0x40);
    shared.hook=[&](const std::string& e){if(e=="float")store(both.memory,0x40,200);};
    check(both.run()&&both.memory[0x48]==0,"shared A/B pointee failed savedA-before-call/freshB-after-call semantics");
    Fixture args;args.main_path();RawWindow lazy(args);store(lazy.memory,0x40,0);store(lazy.memory,0x28,bits(.1f));
    args.hook=[&](const std::string& e){if(e=="float"){store(lazy.memory,0x24,bits(.125f));store(lazy.memory,0x28,bits(.2f));}};
    check(lazy.run()&&lazy.memory[0x48]==0,"live time/window cells were captured before actual virtual30");

    Fixture converted;converted.main_path();RawWindow same(converted);store(same.memory,0x34,RawWindow::base);store(same.memory,0x30,RawWindow::base);store(same.memory,0,64);
    check(same.run()&&same.memory[0x48]==0&&word(same.memory,0)==bits(64),"converted-A scratch store did not alter a shared later B pointee");
}
void live_window_output_aliases(){
    for(U offset:{0u,4u}){
        Fixture f;f.main_path();f.float_bits=0;f.memory[Fixture::owner+0x435944]=0;f.memory[Fixture::owner+0x435940]=0;
        RawWindow raw(f);store(raw.memory,0x28,0);store(raw.memory,0x44,0);store(raw.memory,0x2C,RawWindow::base+offset);
        check(!raw.run(),"final calculation failed to reread saved A/interval after aliased output1 store");
        check(word(raw.memory,offset)==(offset==0?bits(64)+1u:bits(.015625f)+1u),"output did not mutate actual native saved float bytes");
    }
    Fixture window;window.main_path();window.float_bits=0;window.memory[Fixture::owner+0x435944]=0;window.memory[Fixture::owner+0x435940]=0;
    RawWindow limit(window);store(limit.memory,0x40,0);store(limit.memory,0x24,bits(.2f));store(limit.memory,0x2C,RawWindow::base+0x28);
    check(!limit.run()&&word(limit.memory,0x28)==(bits(.2f)&0xFFFFFF00u),"window compare did not use post-output raw argument bytes");
    Fixture time;time.main_path();time.float_bits=0;time.memory[Fixture::owner+0x435944]=0;time.memory[Fixture::owner+0x435940]=0;
    RawWindow captured(time);store(captured.memory,0x28,0);store(captured.memory,0x44,0);store(captured.memory,0x2C,RawWindow::base+0x24);
    check(captured.run()&&word(captured.memory,0x24)==bits(1)+1u,"time register was reread after aliased output instead of retaining earlier MOVSS value");
}
void live_window_failure_prefixes(){
    Fixture bad;bad.main_path();bad.memory[Fixture::peb+0xA8]=0x21;RawWindow opaque(bad);bool unsupported=false;
    try{opaque.run();}catch(const fc::UnsupportedCandidatePopulationPath&){unsupported=true;}
    check(unsupported&&word(opaque.memory,4)==bits(.015625f)&&word(opaque.memory,12)==0x20&&word(opaque.memory,0)==0xA5A5A5A5u&&word(opaque.memory,8)==0xA5A5A5A5u,
        "failed PEB guard lost exact interval/C prefix or initialized later locals");
    check(bad.count("float")==0&&opaque.memory[0x48]==0xA5,"failed PEB guard called virtual30 or published output");
    Fixture baseline;baseline.main_path();RawWindow reference(baseline);
    std::vector<std::array<std::uint8_t,0x80>> prefixes;
    baseline.hook=[&](const std::string&){prefixes.push_back(reference.memory);};reference.run();
    for(std::size_t boundary=0;boundary<prefixes.size();++boundary){Fixture f;f.main_path();RawWindow raw(f);std::size_t seen=0;bool thrown=false;
        f.hook=[&](const std::string&){if(seen++==boundary)throw Failure{};};
        try{raw.run();}catch(const Failure&){thrown=true;}
        check(thrown&&seen==boundary+1&&raw.memory==prefixes[boundary],"live window dependency failure changed native scratch/output prefix");
    }
    Fixture missing;missing.main_path();RawWindow pointer(missing);store(pointer.memory,0x34,0xDEADBEEFu);bool absent=false;
    try{pointer.run();}catch(const fc::UnsupportedCandidatePopulationPath&){absent=true;}
    check(absent&&word(pointer.memory,4)==0xA5A5A5A5u&&missing.count("peb")==0,"undefined A pointee fabricated failure Boolean or published later scratch");
}

void source_bound_baseline_window(){
    struct Operands final:fc::WrapperInstructionOperands{
        Fixture& effects;U value=0x180000u;unsigned calls{};bool present=true;
        explicit Operands(Fixture& fixture):effects(fixture){}
        U instruction_operand_word(U cell)override{
            check(cell==0x41400CDEu,"baseline queried the wrong native immediate cell");
            ++calls;effects.event("operand");
            if(!present)throw fc::UnsupportedCandidatePopulationPath("missing source-bound sv_maxunlag operand");
            return value;
        }
    };
    Fixture f;f.main_path();RawWindow frame(f);Operands operands(f);f.expected_float_receiver=operands.value;
    bool observed_operand=false,observed_call=false;
    f.hook=[&](const std::string& event){
        if(event=="operand"){
            observed_operand=true;
            check(word(frame.memory,0)==bits(64)&&word(frame.memory,4)==bits(.015625f)&&word(frame.memory,12)==0x20,
                "baseline operand was acquired before native converted-A/interval/guard stores");
            check(word(frame.memory,8)==0xA5A5A5A5u,"baseline operand lookup published a float return early");
        }
        if(event=="float"){
            observed_call=true;check(word(frame.memory,12)==operands.value,"surviving MOV/store did not publish actual runtime operand");
            operands.value=0x190000u;store(frame.memory,12,0x1A0000u);
        }
    };
    check(fc::candidate_population_window_live_baseline_ordinary(Fixture::owner,frame,f,operands),
        "source-bound baseline window ordinary result differs");
    check(observed_operand&&observed_call&&operands.calls==1,"baseline did not consume exactly one actual immediate binding");
    check(word(frame.memory,12)==0x1A0000u&&frame.memory[0x48]==0,
        "baseline reread the changed code operand or lost actual-call scratch writes");

    Fixture missing;missing.main_path();RawWindow unavailable(missing);Operands absent(missing);absent.present=false;
    bool unsupported=false;
    try{fc::candidate_population_window_live_baseline_ordinary(Fixture::owner,unavailable,missing,absent);}
    catch(const fc::UnsupportedCandidatePopulationPath&){unsupported=true;}
    check(unsupported&&absent.calls==1&&missing.count("float")==0,"missing baseline operand fell back to a captured literal");
    check(word(unavailable.memory,0)==bits(64)&&word(unavailable.memory,4)==bits(.015625f)&&
        word(unavailable.memory,12)==0x20&&word(unavailable.memory,8)==0xA5A5A5A5u&&unavailable.memory[0x48]==0xA5,
        "missing baseline operand lost the exact native publication prefix");

    Fixture fast;RawWindow short_path(fast);Operands lazy(fast);lazy.present=false;const auto seed=short_path.memory;
    check(fc::candidate_population_window_live_baseline_ordinary(Fixture::owner,short_path,fast,lazy)&&lazy.calls==0,
        "baseline fast path acquired an unused runtime operand");
    check(std::equal(seed.begin(),seed.begin()+0x10,short_path.memory.begin())&&short_path.memory[0x48]==1,
        "baseline fast path initialized native scratch or missed output1");
    Fixture guard;guard.main_path();guard.memory[Fixture::peb+0xA8]=0x21;RawWindow failed(guard);Operands later(guard);
    unsupported=false;
    try{fc::candidate_population_window_live_baseline_ordinary(Fixture::owner,failed,guard,later);}
    catch(const fc::UnsupportedCandidatePopulationPath&){unsupported=true;}
    check(unsupported&&later.calls==0&&word(failed.memory,12)==0x20&&word(failed.memory,0)==0xA5A5A5A5u,
        "baseline discarded the retained PEB guard or reached a later operand after failure");

    Fixture raw;raw.main_path();raw.run();Fixture population;population.main_path();Operands bound(population);
    population.expected_float_receiver=bound.value;
    fc::populate_candidate_baseline_ordinary(population.record,Fixture::entry,population.reference,64,200,
        population.math,population,bound);
    check(bound.calls==1&&population.count("float")==1&&population.record==raw.record,
        "baseline population failed to connect the same recovered window/flag policy to its runtime operand");
    Fixture direct;Operands unused(direct);unused.present=false;
    fc::populate_candidate_baseline_ordinary(direct.record,Fixture::entry,direct.reference,64,200,direct.math,direct,unused);
    check(unused.calls==0&&direct.record[0x14]==1&&direct.record[0x15]==1&&direct.record[0x16]==0,
        "baseline population fast path consumed unneeded wrapper inputs");
}
}
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
    geometry_and_retained_fields();direct_fast_and_window_math();real_history_reduction_and_outer_join();failures_and_exceptional_geometry();
    complete_window_dispatch_and_aliases();
    live_window_storage_and_laziness();live_window_output_aliases();live_window_failure_prefixes();
    source_bound_baseline_window();
    std::cout<<"candidate population: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate population failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
