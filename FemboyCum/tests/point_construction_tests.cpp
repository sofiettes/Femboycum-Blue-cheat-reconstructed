#include "fc/point_construction.hpp"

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
unsigned checks{};
void check(bool condition,const char* message) { ++checks;if(!condition)throw std::runtime_error(message); }
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
float number(std::uint32_t value) { return std::bit_cast<float>(value); }
using Vector=fc::PointScalarBits3;using Pair=fc::PointScalarBits2;
Vector xyz(float x,float y,float z) { return {bits(x),bits(y),bits(z)}; }
template<class T> std::uint32_t word(const T& a,std::size_t o) {
    return static_cast<std::uint32_t>(a[o])|(static_cast<std::uint32_t>(a[o+1])<<8)|
        (static_cast<std::uint32_t>(a[o+2])<<16)|(static_cast<std::uint32_t>(a[o+3])<<24);
}
template<class T> void store(T& a,std::size_t o,std::uint32_t v) {
    for(unsigned i=0;i!=4;++i)a[o+i]=static_cast<std::uint8_t>(v>>(i*8));
}
template<class T> void put(T& a,std::size_t o,const Vector& v) {
    for(unsigned i=0;i!=3;++i)store(a,o+i*4,v[i]);
}
Vector get(const fc::CandidatePointResult& p) { return {word(p,0),word(p,4),word(p,8)}; }
struct Failure {};
struct Effects final:fc::PointConstructionEffects {
    static constexpr std::uint32_t profile=0x1000,nested=0x2000,adjustment=0x3000,entry=0x4000;
    fc::PointRayPrimitive primitive{};
    fc::CandidateResultRecord candidate{};
    std::vector<std::uint8_t> reference=std::vector<std::uint8_t>(12);
    fc::PointConstructionVector vector{0x10000,0x10000,0x10000+80*10};
    std::map<std::uint32_t,fc::CandidatePointResult> slots;
    std::map<std::uint32_t,std::uint32_t> regions{{0x10000,80*10}};
    std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t> fields;
    std::vector<std::string> events;
    std::vector<std::pair<fc::PointConstructionVector,std::map<std::uint32_t,fc::CandidatePointResult>>> snapshots;
    std::function<void(const std::string&)> action;
    std::vector<std::uint32_t> allocation_sizes,disposal_sizes,disposal_tokens;
    std::vector<std::array<std::uint32_t,3>> copies,writes;
    std::vector<double> math_arguments;
    std::vector<std::uint32_t> math_values;
    std::uint32_t next_allocation=0x200000,control_count{},alternate=bits(0.25f),fallback=0;
    std::uint8_t force_base{};
    unsigned fallback_calls{},trace_calls{};
    bool use_real_trace{};
    std::vector<Vector> trace_starts,trace_deltas,trace_outputs;
    std::vector<std::array<std::uint32_t,6>> trace_endpoints;
    Effects() {
        store(primitive,0,bits(1));store(primitive,0x14,bits(1));store(primitive,0x28,bits(1));
        put(primitive,0x30,xyz(0,0,-2));put(primitive,0x3C,xyz(0,0,2));store(primitive,0x48,bits(1));
        put(reference,0,xyz(-10,0,0));store(candidate,4,entry);
        fields[{profile,0x5D64}]=nested;fields[{nested,0x2CC}]=0;
        fields[{profile,0x6064}]=0;fields[{profile,0x605C}]=0x3F;
        fields[{profile,0x616C}]=0;fields[{profile,0x6164}]=0;
        fields[{profile,0x6284}]=0;fields[{profile,0x627C}]=0;
        fields[{adjustment,0xE4}]=0;fields[{adjustment,0xE8}]=0;
        fields[{entry,0xA5}]=1;fields[{entry,0x80}]=0;fields[{entry,0x5C}]=0;
    }
    void event(const std::string& e) {
        events.push_back(e);snapshots.push_back({vector,slots});if(action)action(e);
    }
    unsigned occurrences(const std::string& e) const { return static_cast<unsigned>(std::count(events.begin(),events.end(),e)); }
    fc::CandidatePointResult& point_slot(std::uint32_t address) override {
        bool valid=false;
        for(const auto& [start,size]:regions)
            if(address>=start&&address-start<=size&&size-(address-start)>=80)valid=true;
        if(!valid)throw fc::UnsupportedPointConstructionPath("fixture slot is unavailable");
        auto [found,created]=slots.try_emplace(address);if(created)found->second.fill(0xA5);
        return found->second;
    }
    std::uint32_t read_word(std::uint32_t object,std::uint32_t offset) override {
        event("word:"+std::to_string(object)+":"+std::to_string(offset));
        const auto found=fields.find({object,offset});
        if(found==fields.end())throw fc::UnsupportedPointConstructionPath("fixture word unavailable");
        return found->second;
    }
    Pair read_pair(std::uint32_t object,std::uint32_t offset) override {
        event("pair:"+std::to_string(object)+":"+std::to_string(offset));
        return {fields.at({object,offset}),fields.at({object,offset+4})};
    }
    std::uint8_t read_byte(std::uint32_t object,std::uint32_t offset) override {
        event("byte:"+std::to_string(object)+":"+std::to_string(offset));
        const auto found=fields.find({object,offset});
        if(found==fields.end())throw fc::UnsupportedPointConstructionPath("fixture byte unavailable");
        return static_cast<std::uint8_t>(found->second);
    }
    void write_word(std::uint32_t object,std::uint32_t offset,std::uint32_t value) override {
        event("write");writes.push_back({object,offset,value});fields[{object,offset}]=value;
    }
    std::uint32_t allocate_41da7b7c(std::uint32_t bytes) override {
        event("allocate");allocation_sizes.push_back(bytes);
        const auto address=next_allocation;next_allocation+=bytes+0x100;
        regions[address]=bytes;return address;
    }
    void copy_4200c9a0(std::uint32_t destination,std::uint32_t source,std::uint32_t bytes) override {
        event("copy");copies.push_back({destination,source,bytes});
        check(bytes%80==0,"copy fixture received a non-point byte count");
        for(std::uint32_t i=0;i!=bytes;i+=80)point_slot(destination+i)=slots.at(source+i);
    }
    void dispose_41da7be5(std::uint32_t allocation,std::uint32_t bytes) override {
        event("dispose");disposal_tokens.push_back(allocation);disposal_sizes.push_back(bytes);
    }
    std::uint32_t profile_object() override { event("profile");return profile; }
    std::uint32_t adjustment_object() override { event("adjustment");return adjustment; }
    std::uint32_t angular_control_count() override { event("count");return control_count; }
    std::uint32_t alternate_angular_bits() override { event("alternate");return alternate; }
    std::uint8_t force_base_angular_byte() override { event("force");return force_base; }
    std::uint32_t current_scalar_identifier() override { event("identifier");return 0x1234; }
    std::uint32_t parameter_object() override { event("parameters");return 0x5678; }
    std::uint32_t math_420338d0_return_bits(double argument) override {
        math_arguments.push_back(argument);event("math");
        const auto i=math_arguments.size()-1;return i<math_values.size()?math_values[i]:(i%2==0?bits(1):0u);
    }
    std::uint32_t fallback_412c0bf0_return_bits(std::uint32_t id,std::uint32_t parameters) override {
        check(id==0x1234&&parameters==0x5678,"fallback argument order differs");
        ++fallback_calls;event("fallback");return fallback;
    }
    void trace_client_capsule(fc::PointConstructionTracePrefix& output,const Vector& start,const Vector& delta,
        const std::array<std::uint32_t,6>& endpoints,std::uint32_t radius) override {
        ++trace_calls;event("trace");
        check(word(output,0)==bits(1),"outside trace fraction seed differs");
        for(std::size_t i=4;i!=output.size();++i)check(output[i]==0,"outside trace prefix not freshly zeroed");
        check(radius==word(primitive,0x48),"outside trace radius argument differs");
        trace_starts.push_back(start);trace_deltas.push_back(delta);trace_endpoints.push_back(endpoints);
        if(use_real_trace)fc::PointConstructionEffects::trace_client_capsule(output,start,delta,endpoints,radius);
        else {
            Vector point;
            for(unsigned i=0;i!=3;++i)point[i]=bits(number(start[i])+number(delta[i])*0.5f);
            put(output,4,point);
        }
        trace_outputs.push_back({word(output,4),word(output,8),word(output,0xC)});
    }
    std::uint32_t size() const { return (vector.end-vector.begin)/80; }
    fc::CandidatePointResult& point(std::uint32_t index) { return point_slot(vector.begin+index*80); }
    void capsule(std::uint8_t option=0) { fc::construct_capsule_points_ordinary(primitive,candidate,vector,reference,option,*this); }
    void box() { fc::construct_box_points_ordinary(primitive,vector,reference,*this); }
    void endpoints() { fc::construct_endpoint_points_ordinary(primitive,vector,*this); }
    void reference_points() { fc::construct_reference_points_ordinary(primitive,candidate,vector,reference,*this); }
    std::uint32_t scale(std::uint32_t cap=bits(0.8f)) {
        return fc::calculate_point_construction_scale_ordinary(primitive,reference,cap,*this);
    }
};
template<class F> void unsupported(F&& f,const char* reason) {
    bool threw=false;try{f();}catch(const fc::UnsupportedPointConstructionPath&){threw=true;}check(threw,reason);
}
void check_generated_defaults(Effects& e) {
    for(std::uint32_t i=0;i!=e.size();++i) {
        const auto& point=e.point(i);fc::CandidatePointResult expected{};
        put(expected,0,get(point));store(expected,0x18,word(point,0x18));expected[0x21]=static_cast<std::uint8_t>(i==0);
        store(expected,0x2C,0xFFFFFFFFu);store(expected,0x30,0x7FFFFFFFu);
        for(std::size_t o=0x34;o!=0x40;o+=4)store(expected,o,bits(-1));
        check(point==expected,"generator changed a default/unrelated point byte");
    }
}
void default_and_growth() {
    Effects e;const auto first=fc::append_point_default_ordinary(e.vector,e);
    fc::CandidatePointResult expected{};store(expected,0x2C,0xFFFFFFFFu);store(expected,0x30,0x7FFFFFFFu);
    for(std::size_t o=0x34;o!=0x40;o+=4)store(expected,o,bits(-1));
    check(first==0x10000&&e.vector.end==0x10050&&e.point(0)==expected,"default0x50-byte construction or end publication differs");
    check(e.events.empty(),"capacity fast path called a native allocator/effect");
    Effects empty;empty.vector={};empty.regions.clear();
    const auto address=fc::append_point_default_ordinary(empty.vector,empty);
    check(address==0x200000&&empty.vector.begin==address&&empty.vector.end==address+80&&empty.vector.capacity==address+80,
        "empty vector growth descriptors differ");
    check(empty.point(0)==expected&&empty.allocation_sizes==std::vector<std::uint32_t>{80}&&empty.copies.size()==1,
        "empty growth failed construction/copy policy");
    Effects grow;grow.vector={0x10000,0x10000+160,0x10000+160};grow.point_slot(0x10000).fill(0x11);
    grow.point_slot(0x10050).fill(0x22);
    const auto appended=fc::append_point_default_ordinary(grow.vector,grow);
    check(grow.allocation_sizes==std::vector<std::uint32_t>{240}&&appended==grow.vector.begin+160,
        "three-halves capacity growth differs");
    check(grow.point(0)[0]==0x11&&grow.point(1)[0]==0x22&&grow.point(2)==expected,
        "growth did not preserve old points/default new slot");
    check(grow.disposal_tokens==std::vector<std::uint32_t>{0x10000}&&grow.disposal_sizes==std::vector<std::uint32_t>{160},
        "growth disposal token/byte count differs");
    Effects aligned;aligned.vector={0x10000,0x10000+80*40,0x10000+80*40};
    aligned.regions[0x10000]=80*40;
    for(std::uint32_t i=0;i!=40;++i)aligned.point_slot(0x10000+i*80).fill(static_cast<std::uint8_t>(i));
    fc::append_point_default_ordinary(aligned.vector,aligned);
    check(aligned.allocation_sizes==std::vector<std::uint32_t>{80*60+0x23}&&aligned.vector.begin%32==0,
        "large allocation size/alignment differs");
    check(aligned.writes.size()==1&&aligned.writes[0][1]==0xFFFFFFFCu&&aligned.size()==41,
        "aligned allocation header/default append differs");
    Effects large_free;large_free.vector={0x10020,0x10020+80*52,0x10020+80*52};
    large_free.regions[0x10000]=80*52+0x23;large_free.fields[{0x10020,0xFFFFFFFCu}]=0x10000;
    for(std::uint32_t i=0;i!=52;++i)large_free.point_slot(0x10020+i*80).fill(0x33);
    fc::append_point_default_ordinary(large_free.vector,large_free);
    check(large_free.disposal_tokens.back()==0x10000&&large_free.disposal_sizes.back()==80*52+0x23,
        "large disposal did not unwrap checked native header");
}
void scale_policy() {
    for(const auto radius:{0u,0x80000000u,bits(-1)}) {
        Effects e;store(e.primitive,0x48,radius);e.reference.clear();
        check(e.scale()==bits(0.5f)&&e.events.empty(),"nonpositive radius did not return.5 before all dependencies");
    }
    Effects simple;check(simple.scale()==bits(0.8f)&&simple.math_arguments.size()==2&&simple.fallback_calls==0,
        "nonpositive scale setting clamp/call count differs");
    check(simple.math_arguments[0]==static_cast<double>(std::bit_cast<float>(0xBFC90FDBu))&&simple.math_arguments[1]==0,
        "scale trig arguments were not binary32-then-binary64");
    Effects positive;positive.fields[{Effects::profile,0x6164}]=50;
    check(positive.scale()==bits(0.7f),"positive setting lower/cap subtraction clamp differs");
    check(positive.occurrences("count")==1&&positive.occurrences("force")==1&&positive.occurrences("alternate")==0,
        "positive setting angular selection read order/laziness differs");
    Effects alternate;alternate.fields[{Effects::profile,0x6164}]=50;alternate.control_count=1;alternate.scale();
    check(alternate.occurrences("alternate")==1,"positive count failed alternate angular acquisition");
    Effects forced;forced.fields[{Effects::profile,0x6164}]=50;forced.control_count=1;forced.force_base=255;forced.scale();
    check(forced.occurrences("alternate")==0,"forced base angle still acquired alternate global");
    Effects fallback;fallback.math_values={bits(1),bits(-2),bits(1),0};
    check(fallback.scale()==bits(0.8f)&&fallback.fallback_calls==1&&fallback.math_arguments.size()==4,
        "negative scale expression failed actual fallback/recalculation");
    const auto param=std::find(fallback.events.begin(),fallback.events.end(),"parameters");
    check(param!=fallback.events.end()&&*(param+1)=="identifier","fallback globals were read in wrong order");
    Effects nan;nan.math_values={bits(1),0x7FC01234u,bits(1),0x7FC01234u};
    check(std::isnan(number(nan.scale()))&&nan.fallback_calls==1,"unordered scale expression skipped fallback or was clamped finite");
    Effects positive_nan;positive_nan.fields[{Effects::profile,0x6164}]=50;
    positive_nan.math_values={bits(1),0x7FC01234u};
    check(positive_nan.scale()==bits(0.5f),"final MAXSS unordered second lower bound differs");
    Effects signaling_cap;signaling_cap.fields[{Effects::profile,0x6164}]=50;
    check(signaling_cap.scale(0x7F801234u)==0x7FC01234u,"scale FLD32/FSTP32 return failed to quiet retained signaling cap");
}
void endpoint_and_box_generation() {
    for(std::uint32_t selector=0;selector!=20;++selector) {
        Effects e;store(e.primitive,0x4C,selector);put(e.primitive,0x30,xyz(-1,-2,-3));put(e.primitive,0x3C,xyz(1,2,3));
        e.endpoints();const bool disabled=selector==1||selector==2||selector==13||selector==14||selector==19;
        const auto expected=disabled?1u:(selector==9||selector==10||selector==16||selector==18)?2u:3u;
        check(e.size()==expected&&get(e.point(0))==xyz(0,0,0),"endpoint switch/count/center differs");
        for(std::uint32_t i=0;i!=e.size();++i)check(e.point(i)[0x21]==(i==0?1:0)&&e.point(i)[0x22]==0,
            "endpoint generator21/22 provenance differs");
        if(!disabled)check(get(e.point(1))==xyz(1,2,3),"first extra endpoint is not live maximum");
        if(expected==3)check(get(e.point(2))==xyz(-1,-2,-3),"second extra endpoint is not live minimum");
        check_generated_defaults(e);
    }
    Effects box;store(box.primitive,0x48,0);put(box.primitive,0x30,xyz(-2,-4,-6));put(box.primitive,0x3C,xyz(2,4,6));
    store(box.primitive,0xC,bits(5));store(box.primitive,0x1C,bits(6));store(box.primitive,0x2C,bits(7));box.box();
    check(box.size()==3&&get(box.point(0))==xyz(5,6,7)&&get(box.point(1))==xyz(6,6,7)&&get(box.point(2))==xyz(4,6,7),
        "box center/ordered X-side transforms differ");
    check(box.math_arguments.empty(),"nonpositive-radius box entered scale math");
    check_generated_defaults(box);
    Effects cancellation;store(cancellation.primitive,0x48,0);
    put(cancellation.primitive,0x30,xyz(1,0,0));put(cancellation.primitive,0x3C,xyz(1,2,2));
    store(cancellation.primitive,0,bits(1e20f));store(cancellation.primitive,4,bits(-1e20f));
    store(cancellation.primitive,8,bits(3.14f));store(cancellation.primitive,0xC,bits(1));cancellation.box();
    check(word(cancellation.point(0),0)==bits(3.14f+1.0f)&&word(cancellation.point(1),0)==0&&word(cancellation.point(2),0)==0,
        "box packed extras were reassociated through the center's scalar matrix order");
}
void capsule_and_reference_generation() {
    for(const auto option:{0u,1u,255u}) {
        Effects e;e.capsule(static_cast<std::uint8_t>(option));
        check(e.size()==(option==0?7u:5u),"capsule four/six candidate count differs");
        check(get(e.point(0))==xyz(0,0,0)&&e.trace_calls==0,"capsule center or real-core capsule delegation differs");
        for(std::uint32_t i=0;i!=e.size();++i) {
            check(e.point(i)[0x21]==(i==0?1:0)&&e.point(i)[0x22]==0,"capsule21/22 flags differ");
            const auto p=get(e.point(i));
            check(std::isfinite(number(p[0]))&&std::isfinite(number(p[1]))&&std::isfinite(number(p[2])),
                "ordinary capsule candidate became nonfinite");
            const auto z=std::fabs(number(p[2]));
            const auto radial=number(p[0])*number(p[0])+number(p[1])*number(p[1]);
            check(z<=2.401f&&radial<=0.641f,"capsule search/interpolation escaped the independently bounded surface");
        }
        check(get(e.point(1))==xyz(0,0.8f,0)&&get(e.point(2))==xyz(0,-0.8f,0),
            "capsule opposite radial boundary searches collapsed or changed axes");
        check(std::fabs(number(word(e.point(3),8))-2.4f)<0.000002f&&
            std::fabs(number(word(e.point(4),8))+2.4f)<0.000002f,
            "capsule endpoint-cap boundary searches differ from independent capsule surface");
        if(option==0)check(get(e.point(5))==xyz(0,0.8f,0.8f)&&get(e.point(6))==xyz(0,-0.8f,0.8f),
            "capsule optional pair boundary search differs");
        check_generated_defaults(e);
    }
    for(const auto selector:{0u,6u}) {
        Effects e;store(e.primitive,0x4C,selector);e.reference_points();
        check(e.trace_calls==(selector==6?3u:2u)&&e.size()==e.trace_calls+1,"reference generator fresh selector6 branch differs");
        for(unsigned i=0;i!=e.trace_calls;++i) {
            const auto p=get(e.point(i+1));
            for(unsigned j=0;j!=3;++j)check(p[j]==bits(number(e.trace_outputs[i][j])*0.8f),
                "outside trace endpoint assembly/interpolation differs");
            check(e.point(i+1)[0x21]==0&&e.point(i+1)[0x22]==0,"reference extra point flags differ");
        }
        check(number(e.trace_starts[0][1])< -6&&number(e.trace_deltas[0][1])>6&&
            number(e.trace_starts[1][1])>6&&number(e.trace_deltas[1][1])< -6,
            "reference first two perpendicular ray directions differ");
        check_generated_defaults(e);
    }
}

bool same(const fc::PointConstructionVector& a,const fc::PointConstructionVector& b) {
    return a.begin==b.begin&&a.end==b.end&&a.capacity==b.capacity;
}
void mutation_and_partial_failure() {
    Effects middle;middle.vector={0x10000,0x10000+320,0x10000+320};
    for(std::uint32_t i=0;i!=5;++i)middle.point_slot(0x10000+i*80).fill(static_cast<std::uint8_t>(0x10+i));
    middle.action=[&](const std::string& e) { if(e=="allocate") {middle.vector.end+=80;middle.vector.capacity+=80;} };
    const auto address=fc::append_point_default_ordinary(middle.vector,middle);
    check(middle.copies.size()==2&&middle.copies[0][2]==320&&middle.copies[1][2]==80,
        "growth failed to reread live end for native insertion copy branch");
    check(middle.size()==5&&address==middle.vector.begin+320&&middle.point_slot(middle.vector.begin+400)[0]==0x14,
        "growth lost cached new size or native suffix copy writes");
    check(middle.disposal_sizes.back()==400,"growth disposal used stale pre-allocation capacity");
    Effects length;length.vector={0,0xFFFFFFF0u,0xFFFFFFF0u};
    unsupported([&] { fc::append_point_default_ordinary(length.vector,length); },"native aligned length failure omitted");
    check(length.allocation_sizes.empty(),"length terminal was moved after allocation");
    Effects header;header.vector={0x10020,0x10020+80*52,0x10020+80*52};
    header.regions[0x10000]=80*52+0x23;header.fields[{0x10020,0xFFFFFFFCu}]=0xFFE0;
    for(std::uint32_t i=0;i!=52;++i)header.point_slot(0x10020+i*80).fill(0x44);
    const auto old=header.vector;
    unsupported([&] { fc::append_point_default_ordinary(header.vector,header); },"invalid large-allocation header accepted");
    check(same(old,header.vector)&&header.copies.size()==1&&header.disposal_tokens.empty(),
        "header failure rolled back prior copies or published new vector fields");
    for(unsigned kind=0;kind!=4;++kind) {
        Effects e;e.fields[{Effects::nested,0x2CC}]=16;
        if(kind==0)unsupported([&] {e.capsule();},"capsule profile bound omitted");
        if(kind==1)unsupported([&] {e.endpoints();},"endpoint profile bound omitted");
        if(kind==2)unsupported([&] {e.reference_points();},"reference profile bound omitted");
        if(kind==3)unsupported([&] {e.box();},"box scale profile bound omitted");
        check(e.size()==(kind==3?0u:1u),"profile failure occurred at wrong side of center append");
        if(kind!=3)check(e.point(0)[0x21]==1,"profile failure erased prior center flag");
    }
    Effects box_nonpositive;store(box_nonpositive.primitive,0x48,0);
    box_nonpositive.fields[{Effects::nested,0x2CC}]=16;
    unsupported([&] {box_nonpositive.box();},"nonpositive box post-center profile guard omitted");
    check(box_nonpositive.size()==1,"nonpositive box profile failure moved before center");
    for(unsigned kind=0;kind!=4;++kind) {
        Effects e;e.reference.clear();e.fields[{Effects::profile,0x605C}]=0;
        if(kind==0)e.capsule();if(kind==1)e.endpoints();if(kind==2)e.reference_points();
        if(kind==3) {store(e.primitive,0x48,0);e.box();}
        check(e.size()==1&&e.math_arguments.empty()&&e.trace_calls==0,"disabled generator consumed unused reference/math");
    }
    Effects live_selector;live_selector.action=[&](const std::string& e) {
        if(e=="trace"&&live_selector.trace_calls==1)store(live_selector.primitive,0x4C,6);
    };
    live_selector.reference_points();
    check(live_selector.trace_calls==3&&live_selector.size()==4&&word(live_selector.point(0),0x18)==0&&
        word(live_selector.point(1),0x18)==6,"trace mutation did not preserve fresh selector/center provenance");
    Effects live_matrix;live_matrix.action=[&](const std::string& e) {
        if(e=="math")store(live_matrix.primitive,0xC,bits(50));
    };
    live_matrix.box();check(word(live_matrix.point(0),0)==bits(50),"box matrix was snapshotted before actual scale math");

    for(unsigned kind=0;kind!=3;++kind) {
        Effects baseline;baseline.vector={};baseline.regions.clear();
        auto run=[&](Effects& e) { if(kind==0)e.capsule();else if(kind==1)e.box();else e.reference_points(); };
        run(baseline);
        for(std::size_t failure=0;failure!=baseline.events.size();++failure) {
            Effects e;e.vector={};e.regions.clear();
            e.action=[&](const std::string&) {if(e.events.size()-1==failure)throw Failure{};};
            bool threw=false;try{run(e);}catch(const Failure&){threw=true;}
            check(threw&&e.events.size()==failure+1,"effect failure did not stop at exact selected access/call");
            check(same(e.vector,baseline.snapshots[failure].first)&&e.slots==baseline.snapshots[failure].second,
                "effect failure rolled back or invented slot/vector writes");
        }
    }
}
void real_client_geometry_connection() {
    for(const auto selector:{0u,6u}) {
        Effects e;e.use_real_trace=true;store(e.primitive,0x4C,selector);e.reference_points();
        check(e.size()==(selector==6?4u:3u)&&e.trace_calls==e.size()-1,
            "reference generator did not delegate complete client geometry");
        check(std::fabs(number(word(e.point(1),4))+0.8f)<0.000002f&&
            std::fabs(number(word(e.point(2),4))-0.8f)<0.000002f,
            "real client radial intersections did not feed reference point interpolation");
        if(selector==6)check(std::fabs(number(word(e.point(3),8))-2.4f)<0.000003f,
            "real client endpoint-cap intersection did not feed third reference point");
        for(const auto& endpoint:e.trace_outputs)check(std::fabs(number(endpoint[0]))<0.000001f,
            "real connected client endpoint escaped reference plane");
        check_generated_defaults(e);
    }
}

} // namespace
int main() {
    try {
        std::fesetround(FE_TONEAREST);_mm_setcsr(0x1F80);
        default_and_growth();scale_policy();endpoint_and_box_generation();capsule_and_reference_generation();
        mutation_and_partial_failure();
        real_client_geometry_connection();
        std::cout<<"point-construction checks: "<<checks<<'\n';return 0;
    } catch(const std::exception& e) { std::cerr<<"point-construction failure after "<<checks<<" checks: "<<e.what()<<'\n';return 1; }
}
