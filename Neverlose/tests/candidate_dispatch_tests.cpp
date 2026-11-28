#include "fc/candidate_dispatch.hpp"
#include <memory>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <thread>
#include <set>
#include <optional>
#include "fc/point_calculation_gates.hpp"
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
using U = std::uint32_t;
std::atomic<unsigned> checks{};
void check(bool value, const char* message) { ++checks; if (!value) throw std::runtime_error(message); }
U bits(float value) { return std::bit_cast<U>(value); }
template<class T> U word(const T& value, std::size_t offset) {
    return static_cast<U>(value[offset]) | static_cast<U>(value[offset + 1]) << 8 |
        static_cast<U>(value[offset + 2]) << 16 | static_cast<U>(value[offset + 3]) << 24;
}
template<class T> void store(T& value, std::size_t offset, U data) {
    for (unsigned i = 0; i < 4; ++i) value[offset + i] = static_cast<std::uint8_t>(data >> (8 * i));
}
struct Failure {};
struct Math final : fc::CandidateGeometryMath {
    float sqrt_value(float x) noexcept override { return std::sqrt(x); }
    double atan2_value(double y, double x) noexcept override { return std::atan2(y, x); }
    double fmod_value(double x, double y) noexcept override { return std::fmod(x,y); }
};

// This fixture supplies explicit initialized memory and the actual named
// external effects. Worker, factor, constructors, geometry, calculator, gates,
// pose counter, transform, candidate stage and reducer run their real source.
// The scalar helper is an explicit external return in this worker-level test.
struct WorkerFixture final : fc::PointWorkerEffects, fc::PointScalarTransformEffects,
    fc::PointConstructionEffects, fc::PointCalculatorEffects,
    fc::PointPoseCountEffects, fc::CandidateFeedbackEffects,
    fc::CandidateResultProfile, fc::PointWorkerCalculatorScratch,
    fc::PointCalculationGateEffects {
    static constexpr U actor=0x100000, entry=0x200000, metadata=0x300000,
        metadata_cell_token=0x400000, profile=0x500000, nested=0x600000,
        parameters=0x700000, adjustment=0x800000, clock=0x900000,
        actor_cell=0xA00000, local=0xB00000, context=0xC00000,
        frame_base=0xD00000, peb=0xE00000, candidate_address=0xF00000,
        reference_address=0xF10000, filter_address=0xF20000;
    std::map<U,std::vector<std::uint8_t>> memory;
    std::map<U,fc::CandidatePointResult> slots;
    fc::CandidateResultRecord candidate{};
    fc::PointWorkerIncomingScratch scratch;
    fc::PointCalculatorIncomingScratch calculator_scratch{};
    fc::ProbeRayBytes helper_ray{};
    std::array<std::uint8_t,12> reference{};
    std::array<fc::PointRayPrimitive,19> primitives{};
    std::array<fc::PointRayEntry,1> entries{{{0,1,0}}};
    std::vector<std::string> events;
    std::vector<std::array<U,2>> allocations,disposals;
    std::vector<fc::PointWorkerCalculatorSite> sites;
    std::vector<U> kinds;
    std::vector<fc::CandidatePointResult> observed_points;
    std::function<void(const std::string&)> hook;
    std::span<std::uint8_t> retained_lower{},retained_upper{},retained_counter{},retained_accumulator{};
    std::span<std::uint8_t> retained_trace{};
    std::span<std::uint8_t> retained_probe_fields{},retained_probe_end{};
    fc::CandidateResultRecord alternate_candidate{};
    std::array<std::uint8_t,12> alternate_vector{};
    std::array<std::uint8_t,0x54> alternate_trace{};
    std::array<std::uint8_t,4> alternate_counter{};
    std::array<std::uint8_t,0x1C> alternate_accumulator{};
    U next_allocation{0x1000000}, scalar_bits{bits(50)}, prescreen_bits{bits(1000)}, policy_bits{bits(1)};
    U alternative_prescreen_bits{bits(1000)},integer_value{},last_timing{64};
    U integer_edx{0xA5A5A500u};
    U type_object{},ready_object{},trace_fraction{bits(1)},adjust_option{0xFFFFFFFFu};
    std::uint8_t trace_startsolid{},trace_allsolid{};
    bool history_condition{};
    std::int32_t history_result{-1};
    U history_token{};
    U observed_history_index{},observed_history_context{};
    fc::PointScalarBits3 adjusted_reference{},adjusted_direction{};
    std::array<std::uint8_t,0x48> observed_ray{};
    unsigned scalar_calls{}, trace_calls{}, probe_calls{}, factor_calls{}, scratch_calls{};
    unsigned probe_scratch_calls{};
    bool recovered_probe{}, inside_recovered_probe{}, missing_probe_scratch{};
    fc::PointScalarBits3 probe_endpoint{};
    unsigned epoch_calls{};
    U trace_tail_after_backend{};
    U expected_worker_filter{frame_base+0x1F8};
    U expected_trace_object{0x53267404u};
    bool angular_pass{true};
    bool saw_alternate_candidate{};
    Math math;
    const std::uint8_t* expected_reference{reference.data()};
    U bound_reference_token{reference_address},bound_candidate_token{candidate_address};

    WorkerFixture() {
        scratch.fill(0xA5);
        helper_ray.fill(0x9B);
        calculator_scratch.scalar_context.fill(0x6D);
        calculator_scratch.target_option_word=0xABCDEF00;
        add(0x424A0000u,0x100000); add(0x42230000u,0x10000);
        for (auto [address,size] : std::array<std::array<U,2>,14>{{
            {actor,0x1000},{entry,0x200},{metadata,0x3000},{metadata_cell_token,4},
            {profile,0x12000},{nested,0x400},{parameters,0x200},{adjustment,0x300},
            {clock,0x100},{actor_cell,4},{local,0x1000},{context,0x200},
            {peb,0x100},{filter_address,0x10}}}) add(address,size);
        put(0x424AFD68u,actor_cell); put(actor_cell,local);
        put(0x424F639Cu,profile); put(profile+0x1012C,nested); put(profile+0x5D64,nested);
        put(0x42505204u,parameters); put(0x424B040Cu,adjustment); put(0x4223CA04u,clock);
        put(clock+0x20,bits(0.015625f)); put(parameters+0xF4,bits(4));
        put(parameters+0xF8,bits(1)); put(parameters+0x10C,bits(100)); put(parameters+0xDC,bits(1));
        put(0x424F4AE8u,0x100); put(actor+0x100,metadata_cell_token); put(metadata_cell_token,metadata);
        put(0x424F4ABCu,0x104); put(actor+0x104,0); put(metadata+0xAC,1); put(metadata+0xB0,0x200);
        put(metadata+0x204,19); put(metadata+0x208,0x100);
        for(U selector=0;selector<19;++selector) {
            const auto row=metadata+0x300+selector*68u;
            put(row+4,selector==0?1:selector); put(row+0x30,bits(static_cast<float>(selector+1)));
            auto& p=primitives[selector];
            store(p,0,bits(1)); store(p,0x14,bits(1)); store(p,0x28,bits(1));
            store(p,0x30,bits(10)); store(p,0x34,bits(-2)); store(p,0x38,bits(-2));
            store(p,0x3C,bits(20)); store(p,0x40,bits(2)); store(p,0x44,bits(2));
            store(p,0x4C,selector);
        }
        put(profile+0x1064,180); // Real gate's proved signed >179 early return.
        put(0x42501CB4u,1); put(0x424B0020u,0x100);
        put(peb+0xA8,0x20); put(0x424F4B7Cu,321);
        store(candidate,0,actor); store(candidate,4,entry); store(candidate,0x4C,3);
        store(candidate,0x50,100); store(candidate,0x54,1); store(candidate,0x58,1);
        alternate_candidate=candidate;store(alternate_accumulator,0,candidate_address);
    }
    void add(U address,U size) { memory.emplace(address,std::vector<std::uint8_t>(size)); }
    std::uint8_t& cell(U address) {
        auto it=memory.upper_bound(address);
        if(it==memory.begin()) throw std::runtime_error("undefined fixture byte");
        --it; const auto offset=address-it->first;
        if(offset>=it->second.size()) throw std::runtime_error("undefined fixture byte");
        return it->second[offset];
    }
    U get(U address) { U value=0; for(unsigned i=0;i<4;++i)value|=static_cast<U>(cell(address+i))<<(8*i); return value; }
    void put(U address,U value) { for(unsigned i=0;i<4;++i)cell(address+i)=static_cast<std::uint8_t>(value>>(8*i)); }
    void event(std::string name) { events.push_back(name); if(hook)hook(name); }
    void run(U timing=64) {
        last_timing=timing;
        fc::calculate_candidate_worker_ordinary(candidate,reference,timing,scratch,
            {*this,*this,*this,*this,*this,*this},*this);
    }
    U global_word(U address) override { event("global:"+std::to_string(address)); return get(address); }
    std::uint8_t global_byte(U address) override { event("byte-global:"+std::to_string(address)); return cell(address); }
    U thread_epoch() override { ++epoch_calls;event("epoch");return 0; }
    U process_environment() override { return peb; }
    U candidate_token(const fc::CandidateResultRecord& value) override { check(&value==&candidate,"candidate binding lost identity"); return bound_candidate_token; }
    U frame_token() override { event("frame-binding"); return frame_base; }
    U reference_token(std::span<const std::uint8_t> value) override { check(value.data()==expected_reference,"reference token binding differs"); return bound_reference_token; }
    fc::CandidateResultRecord& redirected_candidate(U token) override {
        event("redirected-candidate");if(token!=0x1200000u)throw fc::UnsupportedPointWorkerPath("missing fixture candidate");return alternate_candidate;
    }
    fc::PointWorkerVectorView redirected_vector(U token) override {
        event("redirected-vector");if(token!=0x1300000u)throw fc::UnsupportedPointWorkerPath("missing fixture vector");return alternate_vector;
    }
    fc::PointWorkerTraceView redirected_trace(U token) override {
        event("redirected-trace");if(token!=0x1400000u)throw fc::UnsupportedPointWorkerPath("missing fixture trace");return alternate_trace;
    }
    std::span<std::uint8_t,4> redirected_counter(U token) override {
        event("redirected-counter");if(token!=0x1500000u)throw fc::UnsupportedPointWorkerPath("missing fixture counter");return alternate_counter;
    }
    std::span<std::uint8_t,0x1C> redirected_accumulator(U token) override {
        event("redirected-accumulator");if(token!=0x1600000u)throw fc::UnsupportedPointWorkerPath("missing fixture accumulator");return alternate_accumulator;
    }
    U read_word(U object,U offset) override { event("read:"+std::to_string(object+offset)); return get(object+offset); }
    fc::PointScalarBits2 read_pair(U object,U offset) override { event("pair:"+std::to_string(object+offset)); return {get(object+offset),get(object+offset+4)}; }
    std::uint8_t read_byte(U object,U offset) override { event("byte:"+std::to_string(object+offset)); return cell(object+offset); }
    void write_word(U object,U offset,U value) override { event("write:"+std::to_string(object+offset)); put(object+offset,value); }
    void observe_prepare_entry(U object,U elapsed,U option) {
        const auto expected=static_cast<float>(std::bit_cast<std::int32_t>(last_timing))*.015625f;
        check(object==entry,"entry call object differs"); check(elapsed==bits(expected),"signed tick*time calculation differs");
        check(option==0xA5A5A501u,"entry option high incoming bytes were replaced"); event("prepare-entry");
    }
    void prepare_entry_413f3ac0(U object,U elapsed,U option) override { observe_prepare_entry(object,elapsed,option); }
    void prepare_entry_baseline_413f3ac0(U object,U elapsed,U option,
        fc::PointWorkerEntryPreparationContext,fc::WrapperInstructionOperands&) override {
        observe_prepare_entry(object,elapsed,option); // Explicit actual-callee fixture scope.
    }
    void prepare_candidate_4148bcf0(fc::CandidateResultRecord&) override { event("prepare-first"); }
    void prepare_candidate_4149dfe0(fc::CandidateResultRecord&) override { event("prepare-second"); }
    void prepare_candidate_41478530(fc::CandidateResultRecord&,U) override { event("prepare-final"); }
    void format_41bc0660(std::span<std::uint8_t> a,std::span<std::uint8_t> b,std::span<std::uint8_t> c,std::span<std::uint8_t> d) override {
        check(std::string(reinterpret_cast<const char*>(a.data()))=="%s %s %s is 0\n","format literal differs");
        check(std::string(reinterpret_cast<const char*>(b.data()))=="m_Collision","member literal differs");
        check(std::string(reinterpret_cast<const char*>(c.data()))=="DT_BaseEntity","table literal differs");
        check(std::string(reinterpret_cast<const char*>(d.data()))=="m_Collision","second member literal differs");
        retained_counter=a;retained_upper=b;retained_lower=c;retained_accumulator=d;
        put(0x425006E8u,0x200); event("format");
    }
    void construct_filter_41b7fca0(std::span<std::uint8_t,0x10>,U object,U mode,U zero) override {
        check(object==local&&mode==8&&zero==0,"worker filter arguments differ");event("filter-worker");
    }
    void probe_414b3fc0(fc::PointWorkerProbeContext ctx,fc::PointWorkerVectorView start,fc::PointWorkerVectorView end,U option) override {
        retained_probe_fields=ctx.pointer_fields;retained_probe_end=end;
        check(word(start,0)==word(std::span<const std::uint8_t>{expected_reference,12},0),"probe baseline differs");
        if(recovered_probe) {
            for(U i=0;i<3;++i)probe_endpoint[i]=word(end,i*4);
            ++probe_calls;event("probe");inside_recovered_probe=true;
            try { fc::PointWorkerEffects::probe_414b3fc0(ctx,start,end,option); }
            catch(...) { inside_recovered_probe=false;throw; }
            inside_recovered_probe=false;return;
        }
        check(option==1&&word(ctx.pointer_fields,8)==expected_worker_filter,"probe arguments differ");
        retained_lower=ctx.bindings.vector_binding(word(ctx.pointer_fields,0));
        retained_upper=ctx.bindings.vector_binding(word(ctx.pointer_fields,4));
        retained_trace=ctx.bindings.trace_binding(word(ctx.pointer_fields,12));
        store(retained_trace,0xC,word(end,0));store(retained_trace,0x10,word(end,4));store(retained_trace,0x14,word(end,8));
        ++probe_calls; event("probe");
    }
    void probe_baseline_414b3fc0(fc::PointWorkerProbeContext ctx,
        fc::PointWorkerVectorView start,fc::PointWorkerVectorView end,U option,
        fc::WrapperInstructionOperands& operands) override {
        retained_probe_fields=ctx.pointer_fields;retained_probe_end=end;
        for(U i=0;i<3;++i)probe_endpoint[i]=word(end,i*4);
        ++probe_calls;event("baseline-probe");inside_recovered_probe=true;
        try {fc::PointWorkerEffects::probe_baseline_414b3fc0(ctx,start,end,option,operands);}
        catch(...) {inside_recovered_probe=false;throw;}
        inside_recovered_probe=false;
    }
    fc::ProbeRayBytes& probe_ray_scratch(U ordinal) override {
        check(ordinal==probe_scratch_calls++,"helper Ray scratch ordinal differs");
        event("probe-ray-scratch");
        if(missing_probe_scratch)throw fc::UnsupportedPointWorkerPath("missing fixture helper Ray seed");
        return helper_ray;
    }
    void trace_virtual14(U object,fc::PointWorkerRayView ray,U mask,U filter,fc::PointWorkerTraceView output) override {
        check(object==expected_trace_object&&filter==expected_worker_filter,"trace object/filter differs");
        check(mask==0x0201400Bu||mask==0x0200400Bu,"trace mask differs");
        check(word(ray,0x40)==0,"trace transform was not cleared");
        std::copy(ray.begin(),ray.end(),observed_ray.begin());
        if(inside_recovered_probe)for(U i=0;i<3;++i)store(output,0xC+i*4,probe_endpoint[i]);
        retained_trace=output; store(output,0x2C,trace_fraction);output[0x36]=trace_startsolid;output[0x37]=trace_allsolid;
        trace_tail_after_backend=word(output,0x50); ++trace_calls; event("trace");
    }
    U object_413130e0(U) override { event("object-local"); return ready_object; }
    U object_41b70940(U) override { event("object-type"); return type_object; }
    U object_41b70930(U) override { throw Failure{}; }
    void prepare_candidate_4148ec00(fc::CandidateResultRecord&) override { event("prepare-movement"); }
    bool condition_414f2240() override { throw Failure{}; }
    fc::PointWorkerIntegerResult integer_virtual34(U) override { event("integer"); return {integer_value,integer_edx}; }
    U index_virtual28(U) override { return 3; }
    U context_41343b20(U) override { event("worker-context");return context; }
    void adjust_reference_41473980(fc::CandidateResultRecord&,std::span<const std::uint8_t>,fc::PointWorkerVectorView adjusted,fc::PointWorkerVectorView direction,U option) override {
        for(U i=0;i<3;++i){adjusted_reference[i]=word(adjusted,i*4);adjusted_direction[i]=word(direction,i*4);}adjust_option=option;event("adjust-reference");
    }
    U policy_4139cbe0_return_bits(U object,U,U param,U zero) override { check(object==adjustment&&param==parameters&&zero==0,"worker policy arguments differ");event("policy");return policy_bits; }
    U prescreen_4148c720_return_bits(fc::CandidateResultRecord&,U kind) override { kinds.push_back(kind);event("prescreen");return prescreen_bits; }
    U prescreen_414793d0_return_bits(fc::CandidateResultRecord&,U) override { event("prescreen-other");return alternative_prescreen_bits; }
    bool condition_41b8ad90() override { event("history-condition");return history_condition; }
    std::int32_t history_413341e0(U,U i) override { observed_history_index=i;event("history-search");return history_result; }
    U history_4135f0e0(U c,U) override { observed_history_context=c;event("history-result");return history_token; }

    U non_head_guard_convar() override { ++factor_calls; return 0; }
    U guard_integer_value(U) override { throw Failure{}; }
    U team_value(U object) override { check(object==actor,"factor actor differs"); return 3; }
    bool environment_matches(fc::PointScalarFactorConvar) override { return true; }
    U factor_convar_bits(fc::PointScalarFactorConvar slot) override { return bits(slot==fc::PointScalarFactorConvar::CtHead?2.0f:1.0f); }
    std::uint8_t heavy_armor_byte(U) override { return 0; }
    std::uint8_t helmet_byte(U) override { return 0; }
    U local_armor_value(U) override { return 0; }
    std::uint8_t network_state_byte(U) override { return 0; }
    U resource_object() override { return 0; }
    U entity_index(U) override { return 3; }
    std::uint8_t resource_helmet_byte(U,U) override { throw Failure{}; }
    U resource_armor_value(U,U) override { throw Failure{}; }

    fc::CandidatePointResult& point_slot(U token) override {
        auto it=slots.find(token);if(it==slots.end())throw std::runtime_error("undefined point allocation slot");return it->second;
    }
    U allocate_41da7b7c(U size) override {
        const auto result=next_allocation;next_allocation+=0x10000;
        for(U offset=0;offset<size;offset+=80)slots.emplace(result+offset,fc::CandidatePointResult{});
        allocations.push_back({result,size});event("allocate");return result;
    }
    void copy_4200c9a0(U destination,U source,U size) override {
        for(U offset=0;offset<size;offset+=80)point_slot(destination+offset)=point_slot(source+offset);event("copy");
    }
    void dispose_41da7be5(U allocation,U size) override { disposals.push_back({allocation,size});event("dispose"); }
    U profile_object() override { return profile; }
    U adjustment_object() override { return adjustment; }
    U angular_control_count() override { return 0; }
    U alternate_angular_bits() override { return 0; }
    std::uint8_t force_base_angular_byte() override { return 0; }
    U current_scalar_identifier() override { return 0; }
    U parameter_object() override { return parameters; }
    U math_420338d0_return_bits(double x) override { return bits(static_cast<float>(std::sin(x))); }
    U fallback_412c0bf0_return_bits(U,U) override { return 0; }

    bool angular_gate(const fc::CandidatePointResult& p,std::span<const std::uint8_t> r) override { return angular_gate_view(p,r); }
    bool angular_gate_view(fc::CandidatePointConstView p,std::span<const std::uint8_t> r) override {
        fc::CandidatePointResult observed;std::copy(p.begin(),p.end(),observed.begin());observed_points.push_back(observed);
        if(p[0x22]!=0&&!retained_trace.empty())check(retained_trace.data()==p.data(),"centroid copied rather than sharing actual trace bytes");
        event("angular"); return angular_pass&&fc::point_initial_gate_ordinary(p,r,math,*this);
    }
    std::int32_t pose_count(const fc::CandidatePointResult& p,const fc::CandidateResultRecord& c,const fc::PointRayInput& r) override { return pose_count_view(p,c,r); }
    std::int32_t pose_count_view(fc::CandidatePointConstView p,const fc::CandidateResultRecord& c,const fc::PointRayInput& r) override {
        return fc::count_point_poses_ordinary(p,c,r,*this);
    }
    U entry_flags(U e) override { return get(e+0xB0); }
    fc::PointScalarBits3 scale_origin(U e) override { return {get(e),get(e+4),get(e+8)}; }
    U scale_bits(U) override { return bits(1); }
    U scale_return_bits(U) override { return bits(1); }
    U transform_return_bits(U object,U input,U ratio,U scale,U kind) override {
        return fc::transform_point_scalar_ordinary(object,input,ratio,scale,kind,*this);
    }
    U construct_filter(U,U a,U b) override { check(a==0&&b==0,"calculator filter args differ");return filter_address; }
    U scalar_return_bits(fc::PointScalarContext& c,U filter,const fc::PointScalarTarget& target) override {
        check(filter==filter_address&&target[3]==0xABCDEF01u,"nested scalar seed/target option differs");
        check(c[0x1D]==0x6D&&c[0x68]==0x6D&&c[0x80]==0x6D,"nested scalar scratch was not supplied");
        ++scalar_calls;event("scalar");return scalar_bits;
    }
    bool secondary_gate() override { return fc::point_secondary_gate_ordinary(*this); }
    void adjust_policy(fc::PointPolicyAdjustState) override { throw Failure{}; }
    void adjust_policy_view(fc::PointPolicyAdjustViewState) override { throw Failure{}; }
    U context_for_index(U i) override { check(i==3,"context index differs");return context; }
    U metadata_cell(U) override { return metadata_cell_token; }
    U metadata_selector(U) override { return 0; }
    U condition_object() override { return 0; }
    U condition_value(U) override { return 0; }
    U local_actor() override { return local; }
    std::int16_t current_word() override { return 31; }
    U current_counter() override { return 321; }
    std::span<const fc::PointRayEntry> ray_entries(U i) override { check(i==3,"ray descriptor index differs");return entries; }
    std::span<const fc::PointRayPrimitive> pose_primitives(const fc::CandidateResultRecord& c,U) override {
        if(&c==&alternate_candidate)saw_alternate_candidate=true;return primitives;
    }
    U sample_group_word(U,U) override { throw Failure{}; }
    fc::PointScalarBits2 sample_pair(U) override { throw Failure{}; }

    const fc::PointCalculatorIncomingScratch& incoming(fc::PointWorkerCalculatorSite site,U ordinal) override {
        check(ordinal==scratch_calls++,"nested scratch invocation ordinal differs");sites.push_back(site);event("scratch");return calculator_scratch;
    }
    U read_index() noexcept override { return 0; }
    U read_flags(U) noexcept override { return 0; }
    U global_word(fc::PointCalculationGateGlobalWord slot) override {
        switch(slot){case fc::PointCalculationGateGlobalWord::ProfileObject:return profile;
        case fc::PointCalculationGateGlobalWord::SecondaryCountA:return get(0x425057F4u);
        case fc::PointCalculationGateGlobalWord::SecondaryCountB:return get(0x42500660u);
        case fc::PointCalculationGateGlobalWord::SecondaryValue:return get(0x42505854u);
        case fc::PointCalculationGateGlobalWord::SharedObject:return get(0x4223F428u);}throw Failure{};
    }
    std::uint8_t global_byte(fc::PointCalculationGateGlobalByte slot) override { return slot==fc::PointCalculationGateGlobalByte::SecondaryEnabled?cell(0x42500974u):cell(0x42501CB4u); }
    fc::PointScalarBits2 view_angles_xy() override { return {}; }
    void direction_angles_41575170(const fc::PointScalarBits3&,fc::PointScalarBits3&) override { throw Failure{}; }
    U angle_metric_41573e80_return_bits(const fc::PointScalarBits2&,const fc::PointScalarBits3&) override { throw Failure{}; }

    // Candidate feedback takes the proved nonzero query branch in this fixture.
    std::uint8_t query_41b72a10_byte_13c(U) override {event("feedback-query");return 1;}
    U owner_base() override { throw Failure{}; }
    void collect_414c3840(U,fc::TargetFeedbackPointerVector&,U,U) override { throw Failure{}; }
    U read_word(U address) override {return get(address);}
    std::uint8_t read_byte(U address) override {return cell(address);}
    void write_word(U address,U value) override {put(address,value);}
    void release_41da7be5(U,U) override {throw Failure{};}
    U peb_object() override {return peb;}
    std::int32_t tls_epoch() override {return 0;}
    fc::TargetFeedbackQueryResult query_virtual20(U,U) override {throw Failure{};}
    std::uint8_t gate_41b71c70() override {throw Failure{};}
    U selection_41348a60(U,U,U) override {throw Failure{};}
    std::uint8_t predicate_413353e0(U,U) override {throw Failure{};}
    U entity_413130e0(U) override {throw Failure{};}
    void update_413fd8f0(U,U,U,U) override {throw Failure{};}
    std::uint16_t classify_float_bits(U) override {throw Failure{};}
    U fmod_return_bits(double,double) override {throw Failure{};}
    U atan2_return_bits(double,double) override {throw Failure{};}
    void grow_insert_412f0f50(fc::TargetFeedbackPointerVector&,U,U) override {throw Failure{};}
    void append_41335240(fc::TargetFeedbackPointerVector&,fc::TargetFeedbackWordSource) override {throw Failure{};}
    void destroy_412a25c0(fc::TargetFeedbackPointerVector&) override {throw Failure{};}
};

// The worker backend above is the existing authored worker fixture, reused here
// with native token/reference bindings. Every dispatch callback executes the
// real worker setup/factor/feedback path and its proved early ordinary return.
struct DispatchFixture final : fc::CandidateDispatchBindings, fc::CandidateDispatchEffects,
    fc::WrapperInstructionOperands {
    static constexpr U begin=0x10000000,context_token=0x20000000,second_context_token=0x20000100,
        descriptor_address=0x30000000,pool=0x40000000,stack=0x50000000;
    fc::CandidateDispatchDescriptor descriptor{0x414A2500,context_token,0xDEADBEEF,0xDEADBEEF};
    std::array<std::uint8_t,16> context{},second_context{};
    std::map<U,std::unique_ptr<WorkerFixture>> workers;
    std::map<U,std::array<std::uint8_t,24>> tasks;
    std::map<U,std::array<std::uint8_t,4>> handle_cells;
    std::map<U,U> handle_vtables;
    std::map<U,std::thread> threads;
    std::map<U,std::function<void()>> pending;
    std::mutex mutex;
    std::condition_variable claim_ready;
    const std::thread::id main_thread{std::this_thread::get_id()};
    U helper_claims{};
    std::exception_ptr thread_error;
    std::vector<std::string> events;
    std::vector<U> submitted_positions,submissions,joins,releases,callback_contexts,claimed;
    std::set<U> visited;
    std::vector<U> operand_calls;
    std::function<void(const std::string&)> hook;
    U query{},pool_vtable{0x41000000},next_task{0x60000000},next_handle{0x70000000},requested_bytes{},handle_count{};
    enum class Scheduling { Queued, DuringSubmit, Concurrent } scheduling{Scheduling::Queued};
    bool fail_candidate{},fail_inputs{},leave_handle_unwritten{},operative{},missing_baseline_submit{},wait_for_first_helper{};
    U missing_operand_cell{},actual_trace_object{0x6C000000u},raw_submits{},baseline_submits{};
    explicit DispatchFixture(U count=3){
        store(context,0,bits(1));store(context,4,bits(2));store(context,8,bits(3));store(context,12,64);
        second_context=context;store(second_context,12,128);
        for(U i=0;i<count;++i){
            auto worker=std::make_unique<WorkerFixture>();worker->candidate[0x1D]=1;worker->candidate[0x1E]=1;
            worker->put(0x424B1C9Cu,1);worker->expected_reference=context.data();worker->bound_reference_token=context_token;
            worker->bound_candidate_token=begin+i*0x170u;workers.emplace(begin+i*0x170u,std::move(worker));
        }
    }
    ~DispatchFixture(){for(auto& [handle,thread]:threads){(void)handle;if(thread.joinable())thread.join();}}
    void event(std::string value){events.push_back(value);if(hook)hook(value);}
    void run(U count){fc::dispatch_candidates_ordinary(descriptor,begin,count,*this,*this);}
    void run_baseline(U count){operative=true;fc::dispatch_candidates_baseline_ordinary(descriptor,begin,count,*this,*this,*this);}
    U instruction_operand_word(U cell)override {
        std::lock_guard lock(mutex);operand_calls.push_back(cell);
        check(cell==0x414B418D||cell==0x414A6B12||cell==0x414A7D78,"operative dispatch requested unproved operand");
        if(cell==missing_operand_cell)throw fc::UnsupportedCandidateDispatchPath("missing fixture operative operand");
        return actual_trace_object;
    }
    void enable_actual_probe(){for(auto& [token,worker]:workers){(void)token;worker->put(0x424B1C9Cu,0);worker->expected_trace_object=actual_trace_object;}}
    std::span<const std::uint8_t,16> context_bytes(U token)override{
        std::lock_guard lock(mutex);callback_contexts.push_back(token);
        if(token==context_token)return context;
        if(token==second_context_token)return second_context;
        throw fc::UnsupportedCandidateDispatchPath("missing fixture dispatch context");
    }
    fc::CandidateResultRecord& candidate_record(U token)override{
        std::lock_guard lock(mutex);
        if(fail_candidate)throw Failure{};
        check(visited.insert(token).second,"atomic candidate claim was duplicated");claimed.push_back(token);
        if(std::this_thread::get_id()!=main_thread){++helper_claims;claim_ready.notify_all();}
        auto it=workers.find(token);if(it==workers.end())throw fc::UnsupportedCandidateDispatchPath("missing fixture dispatch candidate");
        return it->second->candidate;
    }
    fc::CandidateDispatchWorkerInputs worker_inputs(U token,U context_value)override{
        if(fail_inputs)throw Failure{};
        auto& worker=*workers.at(token);check(worker.bound_reference_token==context_value,"worker context/native token binding differs");
        return{worker.scratch,{worker,worker,worker,worker,worker,worker},worker};
    }
    U descriptor_token(fc::CandidateDispatchDescriptor& value)override{check(&value==&descriptor,"task descriptor binding lost identity");event("descriptor-binding");return descriptor_address;}
    U stack_handle_base(U bytes,U count)override{
        requested_bytes=bytes;handle_count=count;event("stack-binding");
        for(U i=0;i<count;++i){std::array<std::uint8_t,4> incoming;incoming.fill(0xA5);handle_cells.emplace(stack+i*4u,incoming);}
        return stack;
    }
    std::span<std::uint8_t,4> handle_slot(U token)override{
        event("handle-binding:"+std::to_string(token));auto it=handle_cells.find(token);
        if(it==handle_cells.end())throw fc::UnsupportedCandidateDispatchPath("missing fixture handle slot");return it->second;
    }
    U pool_global_425008fc()override{event("pool");return pool;}
    U read_word(U object,U offset)override{
        event("read:"+std::to_string(object+offset));
        if(object==pool&&offset==0)return pool_vtable;
        if(offset==0){auto it=handle_vtables.find(object);if(it!=handle_vtables.end())return it->second;}
        throw fc::UnsupportedCandidateDispatchPath("missing fixture vtable");
    }
    void write_word(U object,U offset,U value)override{
        event("task-write:"+std::to_string(offset));store(tasks.at(object),offset,value);
    }
    U pool_query_virtual1c(U receiver,U vtable)override{
        check(receiver==pool&&vtable==pool_vtable,"pool query receiver/vtable differs");event("query");return query;
    }
    void stack_probe_41da7e70(U bytes)override{requested_bytes=bytes;event("stack-probe");}
    U allocate_41da7b7c(U bytes)override{
        check(bytes==24,"task allocation size differs");const auto result=next_task;next_task+=0x100;
        std::array<std::uint8_t,24> incoming;incoming.fill(0x6D);tasks.emplace(result,incoming);event("allocate");return result;
    }
    void submit(U receiver,U vtable,U task,std::span<std::uint8_t,4> output,U zero,U eight,
        std::optional<fc::CandidateDispatchBaselineClaim> route){
        check(receiver==pool&&vtable==pool_vtable&&zero==0&&eight==8,"submission receiver/arguments differ");
        const auto& value=tasks.at(task);
        check(word(value,0)==0x42078214&&word(value,4)==0x6D6D6D6D&&word(value,8)==0x42078118&&
            word(value,12)==1&&word(value,16)==0x41496170&&word(value,20)==descriptor_address,"task stores/defaulted DWORD4 differ");
        U position=0;for(const auto& [token,cell]:handle_cells)if(cell.data()==output.data())position=token;
        check(position!=0&&word(output,0)==0xA5A5A5A5u,"submission output did not retain explicit incoming handle seed");
        submitted_positions.push_back(position);submissions.push_back(task);const auto handle=next_handle;next_handle+=0x100;
        handle_vtables[handle]=0x71000000u+handle; if(!leave_handle_unwritten)store(output,0,handle);
        std::function<void()> job;
        if(route){auto* actual=&tasks.at(task);job=[route=*route,actual]{route.claim(word(*actual,0x10),word(*actual,0x14));};}
        else job=[this]{fc::claim_candidate_dispatch_ordinary(descriptor,*this);};
        pending.emplace(handle,job);event("submit");
        if(scheduling==Scheduling::DuringSubmit)job();
        if(scheduling==Scheduling::Concurrent)threads.emplace(handle,std::thread([this,job]{try{
            job();
        }catch(...){std::lock_guard lock(mutex);if(!thread_error)thread_error=std::current_exception();claim_ready.notify_all();}}));
        if(scheduling==Scheduling::Concurrent&&wait_for_first_helper&&submissions.size()==1){
            std::unique_lock lock(mutex);
            check(claim_ready.wait_for(lock,std::chrono::seconds(10),[&]{return helper_claims!=0||thread_error!=nullptr;}),"concurrent fixture helper did not reach an actual claim");
            if(thread_error)std::rethrow_exception(thread_error);
        }
    }
    void pool_submit_virtual50(U receiver,U vtable,U task,std::span<std::uint8_t,4> output,U zero,U eight)override{
        ++raw_submits;check(!operative,"operative dispatch silently submitted raw helper");submit(receiver,vtable,task,output,zero,eight,std::nullopt);
    }
    void pool_submit_baseline_virtual50(U receiver,U vtable,U task,std::span<std::uint8_t,4> output,U zero,U eight,
        fc::CandidateDispatchBaselineClaim route)override{
        ++baseline_submits;
        if(missing_baseline_submit){fc::CandidateDispatchEffects::pool_submit_baseline_virtual50(receiver,vtable,task,output,zero,eight,route);return;}
        check(operative,"baseline submission unexpectedly used by raw route");submit(receiver,vtable,task,output,zero,eight,route);
    }
    void join_414ac330(U handle)override{
        joins.push_back(handle);event("join");auto it=threads.find(handle);if(it!=threads.end()&&it->second.joinable())it->second.join();
        std::exception_ptr error;{std::lock_guard lock(mutex);error=thread_error;}
        if(error)std::rethrow_exception(error);
        if(scheduling==Scheduling::Queued){auto job=pending.find(handle);if(job!=pending.end())job->second();}
    }
    void release_virtual4(U handle,U vtable)override{
        check(handle_vtables.at(handle)==vtable,"release ignored live post-join handle/vtable");releases.push_back(handle);event("release");
    }
};

void ordinary_jobs_and_real_worker(){
    for(U count:{0u,1u,2u,3u,5u})for(U query:{0u,1u,4u,0xFFFFFFFFu,0x80000000u}){
        DispatchFixture f(count);f.query=query;f.run(count);
        const auto a=std::bit_cast<std::int32_t>(count-1u),b=std::bit_cast<std::int32_t>(query);
        const auto minimum=std::min(a,b);const U jobs=minimum>0?static_cast<U>(minimum):0u;
        check(f.submissions.size()==jobs&&f.joins.size()==jobs&&f.releases.size()==jobs,"signed helper-count policy or normal cleanup count differs");
        check(f.claimed.size()==count&&std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin+count*0x170u,"main/helper atomic claims lost ordinary records");
        check(f.events.front()=="pool"&&f.descriptor.end==DispatchFixture::begin+count*0x170u,"pool acquisition/end publication differs");
        for(U i=0;i<jobs;++i)check(f.submitted_positions[i]==DispatchFixture::stack+(jobs-i-1u)*4u,"submissions were not backward through actual handle slots");
        for(U i=0;i<jobs;++i)check(f.joins[i]==0x70000000u+(jobs-i-1u)*0x100u,"joins did not walk handle slots forward");
        for(const auto& [token,worker]:f.workers){(void)token;
            check(word(worker->candidate,0x24)==bits(8)&&word(worker->candidate,0x134)==0&&worker->get(WorkerFixture::entry+0xB4)==0xFFFFFFFFu,
                "callback did not execute real factor/feedback/worker setup before early ordinary return");
        }
        if(jobs!=0)check(f.requested_bytes==((jobs*4u+15u)&~15u),"native stack-probe/alignment byte count differs");
    }
    DispatchFixture early(5);early.query=4;early.scheduling=DispatchFixture::Scheduling::DuringSubmit;early.run(5);
    check(early.claimed.size()==5&&early.submissions.size()==4&&early.joins.size()==4,"jobs running during submission lost work or skipped remaining task creation");
    DispatchFixture concurrent(24);concurrent.query=7;concurrent.scheduling=DispatchFixture::Scheduling::Concurrent;concurrent.run(24);
    check(concurrent.claimed.size()==24&&concurrent.visited.size()==24&&concurrent.joins.size()==7,"concurrent atomic claim uniqueness/real joins differ");
    for(const auto& [token,worker]:concurrent.workers){(void)token;check(word(worker->candidate,0x24)==bits(8),"concurrent real worker setup was skipped");}
}
void mutations_and_failure_prefixes(){
    DispatchFixture handles(3);handles.query=2;unsigned join_index=0;
    handles.hook=[&](const std::string& e){if(e=="join"){
        const auto replacement=0x72000000u+join_index*0x100u;handles.handle_vtables[replacement]=0x12340000u+join_index;
        store(handles.handle_cells.at(DispatchFixture::stack+join_index*4u),0,replacement);++join_index;
    }};handles.run(3);
    check(handles.releases==std::vector<U>({0x72000000u,0x72000100u}),"release cached handles across actual join mutation");
    DispatchFixture metadata(2);auto& second=*metadata.workers.at(DispatchFixture::begin+0x170u);
    second.expected_reference=metadata.second_context.data();second.bound_reference_token=DispatchFixture::second_context_token;second.last_timing=128;
    metadata.workers.at(DispatchFixture::begin)->hook=[&](const std::string& e){if(e=="prepare-final")metadata.descriptor.context=DispatchFixture::second_context_token;};
    metadata.run(2);check(metadata.callback_contexts==std::vector<U>({DispatchFixture::context_token,DispatchFixture::second_context_token}),
        "callback did not reload native context/timing for each real worker call");
    DispatchFixture target(2);target.workers.at(DispatchFixture::begin)->hook=[&](const std::string& e){if(e=="prepare-final")target.descriptor.callback=0xDEADBEEF;};
    bool caught=false;try{target.run(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
    check(caught&&target.claimed.size()==1&&std::atomic_ref<U>{target.descriptor.cursor}.load()==DispatchFixture::begin+0x2E0u,"unknown live callback was replaced or rejected before its actual atomic claim");
    for(bool missing_inputs:{false,true}){
        DispatchFixture f(1);f.fail_candidate=!missing_inputs;f.fail_inputs=missing_inputs;caught=false;
        try{f.run(1);}catch(const Failure&){caught=true;}
        check(caught&&std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin+0x170u&&f.releases.empty(),"missing worker native inputs lost claim prefix or invented cleanup");
    }
    for(const std::string fail: {"pool","query","stack-probe","stack-binding","allocate","task-write:8","descriptor-binding","submit","join","release"}){
        DispatchFixture f(3);f.query=2;f.hook=[&](const std::string& e){if(e==fail)throw Failure{};};caught=false;
        try{f.run(3);}catch(const Failure&){caught=true;}
        check(caught&&f.events.back()==fail,"dispatcher swallowed dependency failure or continued cleanup");
        if(fail=="pool")check(f.descriptor.cursor==0xDEADBEEF&&f.descriptor.end==0xDEADBEEF,"failed initial pool read changed descriptor");
        else check(f.descriptor.end==DispatchFixture::begin+3*0x170u,"later failure rolled back published end");
    }
    DispatchFixture invalid(2);invalid.pool_vtable=0;caught=false;
    try{invalid.run(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
    check(caught&&invalid.submissions.empty()&&invalid.descriptor.cursor==DispatchFixture::begin,"zero pool vtable took a fabricated ordinary route");
    DispatchFixture late_vtable(2);late_vtable.query=1;late_vtable.hook=[&](const std::string& e){if(e=="allocate")late_vtable.pool_vtable=0;};caught=false;
    try{late_vtable.run(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
    check(caught&&late_vtable.submissions.empty()&&word(late_vtable.tasks.begin()->second,20)==DispatchFixture::descriptor_address&&
        word(late_vtable.tasks.begin()->second,4)==0x6D6D6D6D,"late submission vtable failure lost completed task stores or guessed task4");
    DispatchFixture unwritten(2);unwritten.query=1;unwritten.leave_handle_unwritten=true;caught=false;
    try{unwritten.run(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
    check(caught&&unwritten.joins==std::vector<U>{0xA5A5A5A5u}&&unwritten.releases.empty()&&unwritten.claimed.size()==2,
        "unwritten actual submission handle was invented/cleared or consumed before real candidate work");
    DispatchFixture missing_context(1);missing_context.descriptor.context=0xBADF00D;caught=false;
    try{missing_context.run(1);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
    check(caught&&missing_context.claimed.empty()&&std::atomic_ref<U>{missing_context.descriptor.cursor}.load()==DispatchFixture::begin+0x170u,
        "missing callback context was acquired before atomic claim or silently replaced");
}
void cached_end_and_raw_arithmetic(){
    DispatchFixture helper(3);helper.descriptor.cursor=DispatchFixture::begin;helper.descriptor.end=DispatchFixture::begin+3*0x170u;
    helper.workers.at(DispatchFixture::begin)->hook=[&](const std::string& e){if(e=="prepare-final")helper.descriptor.end=DispatchFixture::begin+0x170u;};
    fc::claim_candidate_dispatch_ordinary(helper.descriptor,helper);
    check(helper.claimed.size()==3,"claim helper reread end after actual callback instead of retaining native snapshot");
    DispatchFixture query(2);query.hook=[&](const std::string& e){if(e=="query"){
        check(std::atomic_ref<U>{query.descriptor.cursor}.load()==DispatchFixture::begin&&query.descriptor.end==DispatchFixture::begin+0x2E0u,
            "pool query ran before cursor exchange/end publication");fc::claim_candidate_dispatch_ordinary(query.descriptor,query);
    }};query.run(2);check(query.claimed.size()==2,"actual pool query could not consume already published real worker range");
    DispatchFixture empty(0);empty.query=0;empty.run(0xFFFFFFFFu);
    check(empty.claimed.empty()&&empty.submissions.empty()&&empty.descriptor.end==DispatchFixture::begin-0x170u,
        "wrapped count/end or signed negative helper count was clamped");
    DispatchFixture overflow(0);overflow.query=2;overflow.run(0x80000000u);
    check(overflow.descriptor.end==DispatchFixture::begin&&overflow.claimed.empty()&&overflow.submissions.size()==2&&overflow.joins.size()==2,
        "native DEC wrapped helper count or end multiplication was replaced by a signed count guard");
    DispatchFixture negative(1);negative.query=4;negative.run(0x80000001u);
    check(negative.descriptor.end==DispatchFixture::begin+0x170u&&negative.claimed.size()==1&&negative.submissions.empty(),
        "raw count multiplication and signed helper count were conflated");
    DispatchFixture thunk(1);thunk.context[12]=128;thunk.workers.at(DispatchFixture::begin)->last_timing=128;
    fc::evaluate_candidate_dispatch_thunk_ordinary(DispatchFixture::begin,DispatchFixture::context_token,thunk);
    check(thunk.claimed.size()==1&&thunk.workers.at(DispatchFixture::begin)->candidate[0x1E]==1,"actual thunk did not pass context+C timing to real worker");
}

void operative_thunk_main_and_helpers(){
    {DispatchFixture f(1);auto& worker=*f.workers.at(DispatchFixture::begin);worker.put(0x424B1C9Cu,0);worker.recovered_probe=true;f.run(1);
        check(f.operand_calls.empty()&&worker.trace_calls==2,"raw entry point implicitly selected operative provider");
    }
    {DispatchFixture f(1);f.enable_actual_probe();
        fc::evaluate_candidate_dispatch_thunk_baseline_ordinary(DispatchFixture::begin,DispatchFixture::context_token,f,f);
        check(f.operand_calls==std::vector<U>({0x414B418D,0x414A6B12}),"direct operative thunk did not reach real nested/outer worker MOVs");
        const auto& worker=*f.workers.at(DispatchFixture::begin);
        check(worker.trace_calls==2&&worker.probe_scratch_calls==1&&word(worker.candidate,0x24)==bits(8),"direct thunk substituted worker/probe policy");
    }
    {DispatchFixture f(1);f.enable_actual_probe();f.run_baseline(1);
        check(f.operand_calls==std::vector<U>({0x414B418D,0x414A6B12})&&f.baseline_submits==0&&f.raw_submits==0,"main-only operative dispatcher lost required provider");
    }
    {DispatchFixture f(2);f.enable_actual_probe();f.descriptor.cursor=DispatchFixture::begin;f.descriptor.end=DispatchFixture::begin+0x2E0;
        fc::claim_candidate_dispatch_baseline_ordinary(f.descriptor,f,f);
        check(f.claimed.size()==2&&f.operand_calls==std::vector<U>({0x414B418D,0x414A6B12,0x414B418D,0x414A6B12}),"direct operative helper did not call actual baseline worker");
    }
    {DispatchFixture f(3);f.enable_actual_probe();bool reached=false;f.hook=[&](const std::string& site){if(site=="query"){
        reached=true;check(f.operand_calls.empty(),"dispatcher acquired provider before worker MOV");
        fc::claim_candidate_dispatch_baseline_ordinary(f.descriptor,f,f);
    }};f.run_baseline(3);
        check(reached&&f.claimed.size()==3&&f.operand_calls.size()==6&&f.submissions.empty(),"query helper did not consume published operative range");
    }
    for(auto scheduling:{DispatchFixture::Scheduling::Queued,DispatchFixture::Scheduling::DuringSubmit,DispatchFixture::Scheduling::Concurrent}){
        const U count=scheduling==DispatchFixture::Scheduling::Concurrent?24u:5u;
        DispatchFixture f(count);f.query=scheduling==DispatchFixture::Scheduling::Concurrent?7u:4u;f.scheduling=scheduling;f.wait_for_first_helper=scheduling==DispatchFixture::Scheduling::Concurrent;f.enable_actual_probe();
        f.run_baseline(count);
        check(f.claimed.size()==count&&f.visited.size()==count&&f.operand_calls.size()==count*2u,"operative scheduled claims lost/duplicated real worker invocations");
        check(f.raw_submits==0&&f.baseline_submits==f.query&&f.joins.size()==f.query&&f.releases.size()==f.query,"operative tasks selected raw submission or skipped normal cleanup");
        check(static_cast<U>(std::count(f.operand_calls.begin(),f.operand_calls.end(),0x414B418Du))==count&&static_cast<U>(std::count(f.operand_calls.begin(),f.operand_calls.end(),0x414A6B12u))==count,"scheduled operands used a worker/trace literal fallback");
        for(const auto& [token,worker]:f.workers){(void)token;check(worker->trace_calls==2&&worker->probe_scratch_calls==1,"scheduled claim skipped actual baseline nested probe");}
        for(U i=0;i<f.query;++i)check(f.submitted_positions[i]==DispatchFixture::stack+(f.query-i-1u)*4u,"operative submission order changed native handle layout");
        if(scheduling==DispatchFixture::Scheduling::Concurrent)check(f.helper_claims>0,"concurrent operative fixture only ran empty helpers");
    }
    {DispatchFixture f(3);f.operative=true;f.enable_actual_probe();f.descriptor.cursor=DispatchFixture::begin;f.descriptor.end=DispatchFixture::begin+3*0x170;
        f.stack_probe_41da7e70(16);const auto handles=f.stack_handle_base(16,1);const auto task=f.allocate_41da7b7c(24);
        for(auto field:std::array<std::array<U,2>,5>{{{0,0x42078214},{8,0x42078118},{12,1},{16,0x41496170},{20,DispatchFixture::descriptor_address}}})f.write_word(task,field[0],field[1]);
        f.pool_submit_baseline_virtual50(DispatchFixture::pool,f.pool_vtable,task,f.handle_slot(handles),0,8,
            fc::CandidateDispatchBaselineClaim{f.descriptor,f,f,DispatchFixture::descriptor_address});
        check(f.claimed.empty()&&f.operand_calls.empty(),"queued actual pool fixture eagerly executed before join");
        const auto handle=word(f.handle_cells.at(handles),0);f.join_414ac330(handle);
        check(f.claimed.size()==3&&f.operand_calls.size()==6&&f.baseline_submits==1&&f.raw_submits==0,"queued retained claim bundle did not execute actual operative workers at join");
        for(const auto& [token,worker]:f.workers){(void)token;check(worker->trace_calls==2,"queued helper skipped actual baseline worker/probe");}
        f.release_virtual4(handle,f.read_word(handle,0));check(f.releases.size()==1,"queued actual helper normal release missing");
    }
    {DispatchFixture f(5);f.query=4;f.missing_operand_cell=0x414B418D;f.run_baseline(5);
        check(f.operand_calls.empty()&&f.claimed.size()==5,"early operative workers eagerly consumed an unused provider");
        check(f.baseline_submits==4&&f.raw_submits==0&&f.joins.size()==4,"early-return queued route silently fell back to raw helper");
    }
    {DispatchFixture f(0);f.missing_baseline_submit=true;f.missing_operand_cell=0x414B418D;f.run_baseline(0);
        check(f.claimed.empty()&&f.operand_calls.empty()&&f.baseline_submits==0,"empty operative range eagerly requested unused backend/operands");
    }
}

void operative_missing_bindings_and_failure_prefixes(){
    for(U missing:{0x414B418Du,0x414A6B12u}){
        DispatchFixture f(1);f.enable_actual_probe();f.missing_operand_cell=missing;bool caught=false;
        try{f.run_baseline(1);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
        auto& worker=*f.workers.at(DispatchFixture::begin);
        check(caught&&f.operand_calls.back()==missing&&f.claimed.size()==1&&std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin+0x170,"missing operative operand was rejected before its actual claim or silently replaced");
        check(word(worker.candidate,0x24)==bits(8)&&worker.get(WorkerFixture::entry+0xB4)==0xFFFFFFFFu&&worker.probe_scratch_calls==1,"missing operand rolled back actual worker prefix");
        check(worker.trace_calls==(missing==0x414B418D?0u:1u)&&f.joins.empty()&&f.releases.empty(),"missing operand guessed trace/cleanup after failure");
    }
    {DispatchFixture f(3);f.query=2;f.scheduling=DispatchFixture::Scheduling::DuringSubmit;f.enable_actual_probe();f.missing_operand_cell=0x414B418D;bool caught=false;
        try{f.run_baseline(3);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
        check(caught&&f.baseline_submits==1&&f.submissions.size()==1&&f.raw_submits==0&&f.claimed.size()==1,"scheduled missing operand used raw helper or skipped native task prefix");
        check(f.descriptor.end==DispatchFixture::begin+3*0x170&&std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin+0x170&&f.joins.empty()&&f.releases.empty(),"scheduled missing operand changed publication/claim/cleanup order");
    }
    {DispatchFixture f(2);f.query=1;f.missing_baseline_submit=true;bool caught=false;
        try{f.run_baseline(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
        const auto& task=f.tasks.begin()->second;
        check(caught&&f.baseline_submits==1&&f.raw_submits==0&&f.submissions.empty()&&f.claimed.empty()&&f.operand_calls.empty(),"missing operative submission backend fell back or eagerly ran worker");
        check(word(task,4)==0x6D6D6D6D&&word(task,16)==0x41496170&&word(task,20)==DispatchFixture::descriptor_address&&word(f.handle_cells.begin()->second,0)==0xA5A5A5A5,"missing backend lost task stores or invented handle bytes");
        check(std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin&&f.descriptor.end==DispatchFixture::begin+0x2E0&&f.joins.empty(),"missing backend lost published descriptor or invented cleanup");
    }
    for(U field:{0x10u,0x14u}){
        DispatchFixture f(2);f.query=1;f.scheduling=DispatchFixture::Scheduling::DuringSubmit;bool reached=false;
        f.hook=[&](const std::string& site){if(site=="submit"){reached=true;store(f.tasks.begin()->second,field,0xBADF00D);}};bool caught=false;
        try{f.run_baseline(2);}catch(const fc::UnsupportedCandidateDispatchPath&){caught=true;}
        check(reached&&caught&&f.claimed.empty()&&std::atomic_ref<U>{f.descriptor.cursor}.load()==DispatchFixture::begin,"operative helper ignored live native task target/context redirection");
        check(word(f.tasks.begin()->second,field)==0xBADF00D&&f.joins.empty()&&f.releases.empty(),"task binding failure rewrote input or invented cleanup");
    }
    for(const std::string fail:{"submit","join","release"}){
        DispatchFixture f(3);f.query=2;f.enable_actual_probe();bool reached=false;
        f.hook=[&](const std::string& site){if(site==fail){reached=true;throw Failure{};}};bool caught=false;
        try{f.run_baseline(3);}catch(const Failure&){caught=true;}
        check(reached&&caught&&f.events.back()==fail&&f.raw_submits==0,"operative pool failure was swallowed or used raw submission");
        check(f.claimed.size()==(fail=="submit"?0u:3u)&&f.operand_calls.size()==(fail=="submit"?0u:6u),"operative pool failure prefix changed actual worker count");
        check(f.releases.size()==(fail=="release"?1u:0u),"operative pool failure invented later releases");
    }
}
} // namespace
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
    ordinary_jobs_and_real_worker();mutations_and_failure_prefixes();cached_end_and_raw_arithmetic();
    operative_thunk_main_and_helpers();operative_missing_bindings_and_failure_prefixes();
    std::cout<<"candidate dispatch: "<<checks.load()<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate dispatch failed after "<<checks.load()<<" checks: "<<e.what()<<'\n';return 1;}}
