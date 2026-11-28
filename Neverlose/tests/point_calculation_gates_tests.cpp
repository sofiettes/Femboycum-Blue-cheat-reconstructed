#include "fc/point_calculation_gates.hpp"

#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
using Word=fc::PointCalculationGateGlobalWord;
using Byte=fc::PointCalculationGateGlobalByte;
using Bits3=fc::PointScalarBits3;
std::uint32_t bits(float x){return std::bit_cast<std::uint32_t>(x);}
template<class S>void store(S& v,std::size_t o,std::uint32_t x){for(unsigned i=0;i<4;++i)v[o+i]=static_cast<std::uint8_t>(x>>(8*i));}
struct Failure{};
struct Effects final:fc::PointCalculationGateEffects{
    std::uint8_t selector{},enabled{1},selected_enabled{1},flag{};
    std::uint32_t setting{89},count_a{},count_b{},value{},shared_value{};
    fc::PointScalarBits2 view{};
    Bits3 exceptional_angles{};
    std::uint32_t exceptional_metric{};
    std::vector<std::string> events;
    std::vector<std::uint32_t> offsets;
    std::string fail;
    std::function<void(const std::string&)> hook;
    Bits3 observed_normalized{},observed_angle_seed{};
    fc::PointScalarBits2 observed_view{};
    unsigned direction_calls{},metric_calls{},journal{};
    void event(std::string e){events.push_back(e);++journal;if(hook)hook(e);if(e==fail)throw Failure{};}
    std::uint32_t global_word(Word f)override{
        event("word"+std::to_string(static_cast<unsigned>(f)));
        switch(f){case Word::ProfileObject:return 100;case Word::SecondaryCountA:return count_a;
        case Word::SecondaryCountB:return count_b;case Word::SecondaryValue:return value;case Word::SharedObject:return 200;}
        throw std::runtime_error("unexpected global word");
    }
    std::uint8_t global_byte(Byte f)override{
        event("byte"+std::to_string(static_cast<unsigned>(f)));return f==Byte::SecondaryEnabled?enabled:flag;
    }
    std::uint32_t read_word(fc::PointScalarToken object,std::uint32_t offset)override{
        event("read"+std::to_string(offset));offsets.push_back(offset);
        if(object==100&&offset==0x1064u+4u*selector)return setting;
        if(object==200&&offset==0x4D34)return shared_value;
        throw std::runtime_error("unexpected object word");
    }
    std::uint8_t read_byte(fc::PointScalarToken object,std::uint32_t offset)override{
        event("read-byte"+std::to_string(offset));offsets.push_back(offset);
        check(object==100,"profile pointer was not preserved");
        if(offset==0x106C||offset==0xC7E)return selector;
        if(offset==(selector==0?0xC7Cu:0xC7Du))return selected_enabled;
        throw std::runtime_error("unexpected object byte");
    }
    fc::PointScalarBits2 view_angles_xy()override{event("view");return view;}
    void direction_angles_41575170(const Bits3& direction,Bits3& output)override{
        event("41575170");++direction_calls;observed_normalized=direction;observed_angle_seed=output;output=exceptional_angles;
    }
    std::uint32_t angle_metric_41573e80_return_bits(const fc::PointScalarBits2& v,const Bits3& a)override{
        event("41573E80");++metric_calls;observed_view=v;check(a==exceptional_angles,"metric provider lost first helper output");return exceptional_metric;
    }
};
// Authored ordinary-data fixture only. Production has no standard-library
// fallback for the historical atan2/fmod or their narrowing behavior.
struct Math final:fc::CandidateGeometryMath{
    struct Call{std::string name;double first,second;};
    std::vector<Call> calls;
    std::function<void(const std::string&)> hook;
    void note(const char* name,double first,double second)noexcept{calls.push_back({name,first,second});if(hook)hook(name);}
    double atan2_value(double y,double x)noexcept override{note("atan2",y,x);return std::atan2(y,x);}
    double fmod_value(double x,double y)noexcept override{note("fmod",x,y);return std::fmod(x,y);}
    float sqrt_value(float x)noexcept override{note("sqrt",x,0);return std::sqrt(x);}
};
struct Fixture{
    fc::CandidatePointResult point{};
    std::array<std::uint8_t,12> reference{};
    Effects effects;Math math;
    void xyz(std::uint32_t x,std::uint32_t y,std::uint32_t z){store(point,0,x);store(point,4,y);store(point,8,z);}
    bool angular(std::size_t count=12){return fc::point_initial_gate_ordinary(point,std::span<const std::uint8_t>(reference).first(count),math,effects);}
    bool secondary(){return fc::point_secondary_gate_ordinary(effects);}
};
void early_setting_and_raw_bank(){
    for(auto selector:{0u,1u,127u,255u})for(auto setting:{180u,0x7FFFFFFFu}){
        Fixture f;f.effects.selector=static_cast<std::uint8_t>(selector);f.effects.setting=setting;
        f.xyz(0x7F812345u,0x7F800000u,0xFFFFFFFFu);const auto before=f.point;
        check(f.angular(0),"signed setting>179 did not return before missing reference");
        check(f.effects.events==std::vector<std::string>{"word0","read-byte4204","read"+std::to_string(0x1064u+4u*selector)},"raw selector bank was clamped or early path consumed helper/view");
        check(f.math.calls.empty()&&f.point==before,"early angular gate changed point or called math");
    }
    Fixture overlapping;overlapping.effects.selector=2;overlapping.effects.setting=2;
    check(!overlapping.angular()&&overlapping.effects.offsets==std::vector<std::uint32_t>{0x106C,0x106C},"selector2 did not read its own containing DWORD as the setting");
    for(auto setting:{0u,88u,89u,179u,0x80000000u,0xFFFFFFFFu}){
        Fixture f;f.effects.setting=setting;const auto before=f.point;
        check(f.angular()==(std::bit_cast<std::int32_t>(setting)>=89),"zero-vector metric89 or signed threshold changed");
        check(f.math.calls.size()==3&&f.math.calls[0].name=="fmod"&&f.math.calls[0].first==0&&f.math.calls[1].first==90&&f.math.calls[2].first==7921,"zero vector bypassed real recovered angle/metric quirks");
        check(f.effects.direction_calls==0&&f.effects.metric_calls==0&&f.point==before,"finite zero-vector path used exceptional helpers or mutated point");
    }
    Fixture edge;edge.xyz(bits(1),0,0);edge.effects.setting=179;edge.effects.view={0,bits(180)};
    check(!edge.angular(),"ordered metric180 did not exceed setting179");
}
void normalization_and_actual_helpers(){
    Fixture unit;unit.xyz(bits(1),0,0);unit.effects.setting=0;
    check(unit.angular(),"horizontal zero-angle direction rejected threshold0");
    check(unit.math.calls.size()==6&&unit.math.calls[0].name=="atan2"&&unit.math.calls[0].first==0&&bits(static_cast<float>(unit.math.calls[0].second))==0x3F7FFFFEu,"length+2^-23 normalization boundary changed");
    check(unit.math.calls[1].name=="sqrt"&&unit.math.calls[2].name=="atan2"&&std::signbit(unit.math.calls[2].first),"actual direction helper order or sign-bit negation changed");
    Fixture grouped;grouped.xyz(0x425D9277u,0xC1A083A9u,0x42A5A5E2u);grouped.effects.setting=179;
    check(grouped.angular(),"authored finite vector unexpectedly failed");
    check(bits(static_cast<float>(grouped.math.calls[0].first))==0xBE4A246Fu&&bits(static_cast<float>(grouped.math.calls[0].second))==0x3F0B847Au&&bits(static_cast<float>(grouped.math.calls[2].first))==0xBF509B7Du,"normalization y²+(z²+x²) grouping or binary32 divisions changed");
    Fixture tiny;tiny.xyz(1,0,0);tiny.effects.setting=0;
    check(tiny.angular()&&bits(static_cast<float>(tiny.math.calls[0].second))==0x00800000u,"subnormal normalized direction was flushed or epsilon changed");
    Fixture overflow;overflow.xyz(0x7F7FFFFFu,0,0);overflow.effects.setting=89;
    check(overflow.angular()&&overflow.math.calls.size()==3&&overflow.effects.direction_calls==0,"finite squared overflow did not reach actual zero-vector angle89 path");
    Fixture vertical;vertical.xyz(0,0,bits(1));vertical.effects.setting=89;
    check(vertical.angular()&&vertical.math.calls.size()==3&&vertical.math.calls[1].first==270,"vertical normalization did not reuse actual270-pitch helper path");
    Fixture live;live.xyz(bits(1),0,0);live.effects.setting=0;
    live.math.hook=[&](const std::string& event){if(event=="atan2"){live.effects.view={0,bits(90)};live.effects.setting=179;store(live.point,0,bits(999));}};
    check(!live.angular()&&live.effects.events.back()=="view","setting/normalized input was reread or view was cached before first helper");
    check(live.math.calls[0].second<1&&live.math.calls[2].name=="atan2","helper callback replaced cached normalized vector");
}
void exceptional_boundaries_and_throws(){
    Fixture mixed;mixed.xyz(0x7F800000u,0,0);mixed.effects.exceptional_angles={bits(90),0,0};mixed.effects.setting=89;
    check(mixed.angular()&&mixed.effects.direction_calls==1&&mixed.effects.metric_calls==0&&mixed.math.calls.size()==3,"exceptional first helper did not reconnect to recovered finite metric");
    check((mixed.effects.observed_normalized[0]&0x7F800000u)==0x7F800000u&&(mixed.effects.observed_normalized[0]&0x7FFFFFu)!=0&&mixed.effects.observed_angle_seed==Bits3{},"exceptional helper input normalization/zero output seed changed");
    for(auto metric:{0x7FC12345u,0x7F812345u,0x7F800000u,0xFF800000u,bits(89),bits(90)}){
        Fixture f;f.xyz(0x7FC12345u,0,0);f.effects.exceptional_angles={0x7FC54321u,0,0};f.effects.exceptional_metric=metric;f.effects.setting=89;
        check(f.angular()==!(metric==0x7F800000u||metric==bits(90)),"exceptional narrowed metric ordered/NaN comparison changed");
        check(f.effects.direction_calls==1&&f.effects.metric_calls==1&&f.math.calls.empty(),"exceptional CRT path invented finite helper arithmetic");
        check(f.effects.events==std::vector<std::string>{"word0","read-byte4204","read4196","41575170","view","41573E80"},"exceptional helper/view acquisition order changed");
    }
    Fixture nonfinite_view;nonfinite_view.effects.view={0x7FC12345u,0};nonfinite_view.effects.exceptional_angles={bits(90),0,0};nonfinite_view.effects.exceptional_metric=0x7FC12345u;
    check(nonfinite_view.angular()&&nonfinite_view.effects.direction_calls==0&&nonfinite_view.effects.metric_calls==1&&nonfinite_view.math.calls.empty(),"nonfinite view did not preserve first-helper/metric boundary");
    Fixture short_ref;bool unsupported=false;
    try{(void)short_ref.angular(8);}catch(const fc::UnsupportedPointCalculationGatePath&){unsupported=true;}
    check(unsupported&&short_ref.effects.events.size()==3&&short_ref.math.calls.empty(),"missing referenceZ became a fabricated direction/gate result");
    for(const auto failure:{"word0","read-byte4204","read4196","view","41575170","41573E80"}){
        Fixture f;f.xyz(0x7FC12345u,0,0);f.effects.exceptional_angles={0x7FC12345u,0,0};f.effects.fail=failure;const auto before=f.point;bool failed=false;
        try{(void)f.angular();}catch(const Failure&){failed=true;}
        check(failed&&f.point==before&&f.effects.journal!=0,"angular acquisition/helper exception was swallowed or fabricated writes");
        check(f.effects.events.back()==failure,"angular work continued after first failed dependency");
    }
}
void secondary_raw_selector_and_lazy_control(){
    for(unsigned selector=0;selector<256;++selector){
        Fixture f;f.effects.selector=static_cast<std::uint8_t>(selector);f.effects.count_a=f.effects.count_b=1;
        check(f.secondary(),"raw profile selector changed enabled secondary gate");
        check(f.effects.offsets==std::vector<std::uint32_t>{0xC7E,selector==0?0xC7Cu:0xC7Du},"native CMP/SBB selector offset was normalized/indexed incorrectly");
        check(f.effects.events.size()==6&&f.effects.events[4]=="word1"&&f.effects.events[5]=="word2","both count reads were not preserved before positive-count short circuit");
    }
    Fixture disabled;disabled.effects.enabled=0;
    check(!disabled.secondary()&&disabled.effects.events==std::vector<std::string>{"byte0"},"disabled secondary gate queried profile");
    Fixture profile;profile.effects.selected_enabled=0;
    check(!profile.secondary()&&profile.effects.events.size()==4,"disabled profile queried global counts");
    for(auto a:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(auto b:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(auto flag:{0u,0x80u}){
        Fixture f;f.effects.count_a=a;f.effects.count_b=b;f.effects.flag=static_cast<std::uint8_t>(flag);f.effects.value=0x80000000u;f.effects.shared_value=0x7FFFFFFFu;
        const bool positive=std::bit_cast<std::int32_t>(a)>0&&std::bit_cast<std::int32_t>(b)>0;
        check(f.secondary()==(positive||flag!=0),"signed count/OR/flag decision changed");
        check(f.effects.events[4]=="word1"&&f.effects.events[5]=="word2","first nonpositive count incorrectly skipped second read");
        check(f.effects.events.size()==(positive?6u:flag?7u:10u),"secondary flag/value/shared reads were not lazy");
    }
    for(auto value:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(auto shared:{0u,1u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}){
        Fixture f;f.effects.value=value;f.effects.shared_value=shared;
        check(f.secondary()==(std::bit_cast<std::int32_t>(value)>std::bit_cast<std::int32_t>(shared)),"final secondary comparison lost signedness/strictness");
        check(f.effects.events==std::vector<std::string>{"byte0","word0","read-byte3198","read-byte3196","word1","word2","byte1","word3","word4","read19764"},"secondary lazy-tail acquisition order changed");
    }
    for(const auto failure:{"byte0","word0","read-byte3198","read-byte3196","word1","word2","byte1","word3","word4","read19764"}){
        Fixture f;f.effects.fail=failure;bool failed=false;
        try{(void)f.secondary();}catch(const Failure&){failed=true;}
        check(failed&&f.effects.events.back()==failure,"secondary dependency failure was hidden or execution continued");
    }
}
}
int main(){
    try{
        check(std::fegetround()==FE_TONEAREST,"nearest/even is required");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE exceptions and gradual underflow are required");
        early_setting_and_raw_bank();normalization_and_actual_helpers();exceptional_boundaries_and_throws();secondary_raw_selector_and_lazy_control();
        std::cout<<"point calculation gates: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"point calculation gates failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
}
