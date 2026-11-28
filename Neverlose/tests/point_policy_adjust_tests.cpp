#include "fc/point_policy_adjust.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* reason) { ++checks; if (!value) throw std::runtime_error(reason); }
using Candidate = fc::CandidateResultRecord;
using Point = fc::CandidatePointResult;
using Bits3 = fc::PointScalarBits3;
using Primitive = fc::PointRayPrimitive;
using Entry = fc::PointRayEntry;
std::uint32_t bits(float x) { return std::bit_cast<std::uint32_t>(x); }
Bits3 xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
template<class Storage> std::uint32_t word(const Storage& v, std::size_t o) {
    return static_cast<std::uint32_t>(v[o]) | (static_cast<std::uint32_t>(v[o+1]) << 8) |
        (static_cast<std::uint32_t>(v[o+2]) << 16) | (static_cast<std::uint32_t>(v[o+3]) << 24);
}
template<class Storage> void store(Storage& v, std::size_t o, std::uint32_t w) {
    for (unsigned i=0;i<4;++i) v[o+i]=static_cast<std::uint8_t>(w >> (8*i));
}
Primitive box(float low, float high) {
    Primitive v{}; store(v,0,bits(1));store(v,0x14,bits(1));store(v,0x28,bits(1));
    const auto lo=xyz(low,-10,-10), hi=xyz(high,10,10);
    for(unsigned i=0;i<3;++i){store(v,0x30+4*i,lo[i]);store(v,0x3C+4*i,hi[i]);}
    return v;
}
struct Failure {};
struct Fixture;
struct Effects final : fc::PointPolicyAdjustEffects {
    Fixture* fixture{};
    std::uint32_t enabled{}, object_time{}, interval{bits(1)}, frame_time{bits(1)}, range{bits(10)};
    std::optional<std::int32_t> control;
    fc::PointScalarBits2 sample{};
    std::vector<std::string> events;
    std::vector<std::uint32_t> samples, bank_calls, indices;
    std::vector<Entry> entries{{0,0x12345678u,0}};
    std::array<std::vector<Primitive>,4> primitives{{{box(2,3)},{box(2,3)},{box(2,3)},{box(2,3)}}};
    std::vector<fc::PointScalarActorRay> observed_rays;
    std::string failing_event;
    void event(std::string name) { events.push_back(name); if(name==failing_event) throw Failure{}; }
    fc::PointScalarToken adjustment_object() override { event("adjustment");return 11; }
    fc::PointScalarToken timing_object() override { event("timing");return 22; }
    fc::PointScalarToken sample_object() override { event("sample-object");return 33; }
    std::uint32_t read_word(fc::PointScalarToken token,std::uint32_t offset) override {
        event(std::to_string(token)+":"+std::to_string(offset));
        if(token==11 && offset==0xE8)return enabled;
        if(token==11 && offset==8)return object_time;
        if(token==22 && offset==0x20)return interval;
        if(token==22 && offset==0xC)return frame_time;
        if(token==33 && offset==0x10C)return range;
        throw std::runtime_error("unexpected object read");
    }
    std::optional<std::int32_t> control_count() override { event("control");return control; }
    fc::PointScalarBits2 sample_pair(std::uint32_t index) override {
        event("sample"+std::to_string(index));samples.push_back(index);return sample;
    }
    std::span<const Entry> ray_entries(std::uint32_t index) override {
        event("entries");indices.push_back(index);return entries;
    }
    std::span<const Primitive> pose_primitives(const Candidate&,std::uint32_t) override {
        throw std::runtime_error("fixed policy bank was confused with F8 pose descriptor");
    }
    std::span<const Primitive> policy_primitives(const Candidate&,std::uint32_t) override;
};
struct Fixture {
    Candidate candidate{};
    Candidate* current{&candidate};
    Point point{};
    fc::PointRayResult result{};
    fc::PointScalarActorRay ray;
    Bits3 origin{},direction{xyz(1,0,0)};
    std::uint32_t scale{bits(1)},index{64};
    std::array<std::uint8_t,12> reference{};
    Effects effects;
    Fixture() {
        effects.fixture=this; point.fill(0xA5);result.fill(0xA5);
        store(point,0x1C,0);store(point,0x28,0);store(candidate,0x68,1);
        for(std::size_t o=0x20;o<=0x48;o+=4)store(candidate,o,bits(100));
        ray.start={};ray.delta=xyz(10,0,0);ray.start_offset=xyz(8,9,10);ray.extents=xyz(11,12,13);
        ray.transform_token=0x11223344;ray.is_ray=0xCC;ray.swept=0xDD;
    }
    void nonempty(unsigned bank) {store(candidate,0x13C+bank*12,0x1000+bank*0x100);store(candidate,0x140+bank*12,0x1050+bank*0x100);}
    void all_nonempty(){for(unsigned i=0;i<4;++i)nonempty(i);}
    void use_samples(std::uint32_t required=1){effects.enabled=bits(1);effects.control=2;store(point,0x1C,1);store(candidate,0x68,required);}
    fc::PointPolicyAdjustState state(std::size_t reference_size=12){return {point,current,result,index,ray,origin,scale,direction,std::span<const std::uint8_t>(reference).first(reference_size)};}
    void run(){fc::adjust_point_policy_ordinary(state(),effects);}
};
std::span<const Primitive> Effects::policy_primitives(const Candidate& c,std::uint32_t bank) {
    event("bank"+std::to_string(bank));
    check(&c==fixture->current,"policy primitives did not receive actual descriptor owner");
    check(bank<4,"fixed bank out of bounds");bank_calls.push_back(bank);observed_rays.push_back(fixture->ray);return primitives[bank];
}
void only_count_changed(const Point& before,const Point& after) {
    for(std::size_t i=0;i<before.size();++i) if(i<0x28||i>=0x2C)
        check(before[i]==after[i],"policy modified point bytes outside DWORD28, including flags21/22");
}

void direct_empty_and_raw_enable() {
    for(auto enabled:{0u,0x80000000u,0x7FC12345u,0x7F812345u}) {
        Fixture f;f.effects.enabled=enabled;store(f.point,0x28,0xFFFFFFFEu);
        const auto before=f.point;const auto candidate=f.candidate;const auto result=f.result;const auto ray=f.ray;
        f.run();check(word(f.point,0x28)==2,"empty fixed descriptors failed to increment modulo32");
        check(f.effects.events==std::vector<std::string>{"adjustment","11:232"},"zero/unordered E8 eagerly read timing or geometry");
        check(f.candidate==candidate&&f.result==result,"empty direct groups changed candidate or reset scratch fraction");
        check(f.ray.start==ray.start&&f.ray.delta==ray.delta&&f.ray.extents==ray.extents&&f.ray.swept==ray.swept,"direct route altered ray");
        only_count_changed(before,f.point);
    }
}
void direct_real_geometry() {
    Fixture f;for(unsigned i=0;i<3;++i)f.nonempty(i);
    f.effects.primitives[1]={box(20,21)};store(f.point,0x28,7);
    const auto before=f.point;const auto candidate=f.candidate;
    f.run();check(word(f.point,0x28)==10,"real mixed hit/miss/empty banks did not yield three qualifications");
    check(f.effects.bank_calls==std::vector<std::uint32_t>{0,1,2},"fixed bank ordering/empty skipping changed");
    check(f.effects.indices==std::vector<std::uint32_t>(3,64),"saved index was replaced with candidate+4C");
    check(word(f.result,0)==0&&word(f.result,4)==0x12345678u&&word(f.result,0x14)==bits(.2f),"real geometry fraction/index/metadata did not survive");
    check(f.candidate==candidate,"policy wrote candidate");only_count_changed(before,f.point);
    Fixture partial;partial.all_nonempty();store(partial.point,0x1C,1);
    partial.effects.entries={{0,0,0},{1,1,1}};
    for(auto& p:partial.effects.primitives)p={box(4,5),box(2,3)};
    partial.run();check(word(partial.point,0x28)==0,"AL-false geometry with retained writes counted as a success");
    check(word(partial.result,0x14)==bits(.2f),"AL-false geometry scratch writes were discarded");
    Fixture null;null.current=nullptr;bool unsupported=false;
    try{null.run();}catch(const fc::UnsupportedPointPolicyAdjustPath&){unsupported=true;}
    check(unsupported&&null.effects.events==std::vector<std::string>{"adjustment","11:232"},"null candidate fabricated empty descriptor success");
}
void dispatch_and_lazy_reads() {
    struct Case {std::optional<std::int32_t> control;std::uint32_t time,interval,frame,kind;bool sample;std::vector<std::string> suffix;};
    const std::vector<Case> cases={
        {2,0,bits(1),bits(1),0,false,{"control"}},
        {2,0,bits(1),bits(1),1,true,{"control"}},
        {-1,bits(1),bits(1),0,0,false,{"control","11:8","timing","22:32"}},
        {std::nullopt,0,bits(2),0,0,true,{"control","11:8","timing","22:32","22:12"}},
        {1,0,bits(2),bits(1),0,false,{"control","11:8","timing","22:32","22:12"}},
        {1,0,bits(2),0x7FC12345u,0,false,{"control","11:8","timing","22:32","22:12"}},
        {1,0,0x7FC12345u,0,1,true,{"control","11:8","timing","22:32","22:12"}},
        {1,0x7FC12345u,bits(2),0,0,true,{"control","11:8","timing","22:32","22:12"}},
        {1,0,bits(.001f),bits(1),0,false,{"control","11:8","timing","22:32","22:12"}},
    };
    for(const auto& c:cases){
        Fixture f;f.effects.enabled=0x80000001u;f.effects.control=c.control;f.effects.object_time=c.time;
        f.effects.interval=c.interval;f.effects.frame_time=c.frame;store(f.point,0x1C,c.kind);store(f.candidate,0x68,33);
        f.run();check(word(f.point,0x28)==(c.sample?0u:4u),"timing/control/kind dispatch changed unordered or strict comparison");
        auto expected=std::vector<std::string>{"adjustment","11:232"};expected.insert(expected.end(),c.suffix.begin(),c.suffix.end());
        check(f.effects.events==expected,"dispatch read an unconsumed global or reordered captured object/timing fields");
    }
}
void raw_required_and_sample_indices() {
    struct Case{std::uint32_t required,samples,count;};
    for(const auto c: {Case{0,1,4},Case{1,1,4},Case{2,2,4},Case{32,32,4},Case{33,0,0},
                       Case{0x7FFFFFFF,0,0},Case{0x80000000u,0,0},Case{0x80000001u,0,0},Case{0xFFFFFFFFu,1,4}}){
        Fixture f;f.use_samples(c.required);store(f.point,0x28,0xFFFFFFFFu);const auto before=f.point;
        f.run();check(f.effects.samples.size()==c.samples,"raw signed requirement/wrapped failure budget changed sample count");
        check(word(f.point,0x28)==0xFFFFFFFFu+c.count,"sample qualification did not increment once per group modulo32");
        for(std::uint32_t i=0;i<c.samples;++i)check(f.effects.samples[i]==4*i,"sample bank advanced by1 instead of4");
        check(f.effects.bank_calls.empty(),"empty descriptors acquired geometry");only_count_changed(before,f.point);
    }
    Fixture f;f.use_samples(2);f.nonempty(0);f.nonempty(1);f.nonempty(3);f.effects.primitives[1]={box(20,21)};
    f.run();check(word(f.point,0x28)==3&&f.effects.samples.size()==31,"qualified groups or native failure-budget early stop changed");
    check(std::count(f.effects.bank_calls.begin(),f.effects.bank_calls.end(),0u)==2&&
          std::count(f.effects.bank_calls.begin(),f.effects.bank_calls.end(),1u)==31&&
          std::count(f.effects.bank_calls.begin(),f.effects.bank_calls.end(),3u)==2,"qualified groups were retested or misses fabricated as hits");
    check(f.effects.samples.back()==120,"early stop consumed sample124");
    Fixture thirty_two;thirty_two.use_samples(32);thirty_two.all_nonempty();thirty_two.effects.primitives[1]={box(20,21)};
    thirty_two.run();check(thirty_two.effects.samples.size()==32&&word(thirty_two.point,0x28)==3,"possible group was abandoned when another group became impossible");
}
void sample_ray_math_and_retention() {
    for(const auto dz:{2.0f,-2.0f}){
        Fixture f;f.use_samples();f.direction=xyz(0,-0.0f,dz);f.effects.sample={bits(.25f),bits(.5f)};f.effects.range=bits(4);
        store(f.reference,0,bits(3));store(f.reference,4,bits(4));store(f.reference,8,bits(5));
        const auto before=f.point;f.run();
        check(f.ray.delta==xyz(-dz*2,-1,dz*4),"zero-XY basis or sample-pair shuffle changed");
        check(f.ray.start==xyz(3,4,5)&&f.ray.start_offset==Bits3{}&&f.ray.extents==Bits3{}&&f.ray.transform_token==0&&f.ray.is_ray==1&&f.ray.swept==1,"sample ray field writes changed");
        check(word(f.result,0x14)==bits(1),"empty sampled groups lost unconditional fraction reset");only_count_changed(before,f.point);
    }
    Fixture axis;axis.use_samples();axis.direction=xyz(1,0,0);axis.effects.sample={bits(.25f),bits(.5f)};axis.effects.range=bits(4);axis.run();
    // Independent binary32 oracle for two observed processor estimates. With
    // Q=3F7FF800, refined length+epsilon=3F800001 and reciprocal=3F7FFFFD.
    // Q=3F7FF000 instead gives length1 and reciprocal3F7FFFFF. This explicitly
    // keeps the host approximation boundary rather than asserting CPU identity.
    const auto q=bits(_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(1))));
    check(q==0x3F7FF800u||q==0x3F7FF000u,"finite golden fixture needs an oracle for this processor's RSQRT estimate");
    const auto tail=q==0x3F7FF800u?0x7FFFFDu:0x7FFFFFu;
    check(axis.ray.delta==Bits3{0x40800000u,0xBF000000u|tail,0x3F800000u|tail},"finite RSQRTPS/RCPPS normalization was simplified or reassociated");
    Fixture tiny;tiny.use_samples();tiny.direction={1,0,0};tiny.effects.sample=axis.effects.sample;tiny.effects.range=bits(4);tiny.run();
    check(tiny.ray.delta==Bits3{4,0x80800000u,0},"subnormal squared-length mask/epsilon/reciprocal path changed");
    Fixture nan;nan.use_samples();nan.direction={0x7FC12345u,0,0};nan.run();
    check((nan.ray.delta[0]&0x7F800000u)==0x7F800000u&&(nan.ray.delta[0]&0x7FFFFFu)!=0&&nan.ray.swept==0,"unordered direction took zero-XY shortcut or unordered swept became true");
    Fixture zero;zero.use_samples();zero.direction={};zero.run();check(zero.ray.swept==0,"zero sample ray was marked swept");
    Fixture alias;alias.use_samples();auto state=alias.state();
    state.reference_xyz=std::span<const std::uint8_t>(reinterpret_cast<const std::uint8_t*>(alias.ray.extents.data()),12);
    fc::adjust_point_policy_ordinary(state,alias.effects);
    check(alias.ray.start==Bits3{},"reference XYZ alias was snapshotted before native ray extent clears");
}
void exceptions_retain_native_stores() {
    Fixture direct;direct.all_nonempty();direct.effects.failing_event="bank1";const auto before=direct.point;bool failed=false;
    try{direct.run();}catch(const Failure&){failed=true;}
    check(failed&&word(direct.point,0x28)==1&&word(direct.result,0x14)==bits(1),"later acquisition failure rolled back count or preceding fraction reset");
    only_count_changed(before,direct.point);
    for(const auto failure:{"sample-object","sample0","33:268"}){
        Fixture f;f.use_samples();f.effects.failing_event=failure;const auto ray=f.ray;const auto result=f.result;failed=false;
        try{f.run();}catch(const Failure&){failed=true;}
        check(failed&&f.ray.delta==ray.delta&&f.ray.extents==ray.extents&&f.result==result&&word(f.point,0x28)==0,"sample input acquisition failed after invented output writes");
    }
    Fixture short_ref;short_ref.use_samples();short_ref.direction=xyz(0,0,2);short_ref.effects.sample={bits(.25f),bits(.5f)};short_ref.effects.range=bits(4);
    short_ref.ray.start=xyz(8,8,8);const auto result=short_ref.result;bool unsupported=false;
    try{fc::adjust_point_policy_ordinary(short_ref.state(8),short_ref.effects);}catch(const fc::UnsupportedPointPolicyAdjustPath&){unsupported=true;}
    check(unsupported&&short_ref.ray.delta==xyz(-4,-1,8)&&short_ref.ray.start==xyz(8,8,8)&&short_ref.ray.extents==Bits3{}&&short_ref.ray.swept==1&&short_ref.result==result,"missing referenceZ changed store order or discarded earlier ray writes");
    Fixture sampled;sampled.use_samples();sampled.all_nonempty();sampled.effects.failing_event="bank1";failed=false;
    try{sampled.run();}catch(const Failure&){failed=true;}
    check(failed&&word(sampled.point,0x28)==0&&word(sampled.result,0x14)==bits(1)&&sampled.ray.transform_token==0&&sampled.ray.is_ray==1,"sample partial failure published count before four-bank qualification stage");
}
}
int main(){
    try{
        check(std::fegetround()==FE_TONEAREST,"nearest/even rounding is required");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE exceptions and gradual underflow are required");
        direct_empty_and_raw_enable();direct_real_geometry();dispatch_and_lazy_reads();raw_required_and_sample_indices();
        sample_ray_math_and_retention();exceptions_retain_native_stores();
        std::cout<<"point policy adjustment: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"point policy adjustment failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}
}
