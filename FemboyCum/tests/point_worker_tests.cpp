#include "fc/point_worker.hpp"
#include "fc/point_calculation_gates.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_history.hpp"
#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
unsigned checks{};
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
struct Fixture final : fc::PointWorkerEffects, fc::PointScalarTransformEffects,
    fc::PointConstructionEffects, fc::PointCalculatorEffects,
    fc::PointPoseCountEffects, fc::CandidateFeedbackEffects,
    fc::CandidateResultProfile, fc::PointWorkerCalculatorScratch,
    fc::PointCalculationGateEffects, fc::WrapperInstructionOperands {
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
    bool recovered_preparation{};
    std::function<fc::PointWorkerEntryPreparationInputs(fc::PointWorkerEntryPreparationContext)> preparation_inputs;
    fc::PointScalarBits3 probe_endpoint{};
    unsigned epoch_calls{};
    U trace_tail_after_backend{};
    U expected_worker_filter{frame_base+0x1F8};
    bool angular_pass{true};
    bool saw_alternate_candidate{};
    U expected_trace_receiver{0x53267404u},missing_operand{};
    std::array<U,3> trace_operands{0x12345678u,0x23456789u,0x3456789Au};
    std::vector<U> operand_cells;
    std::map<U,U> preparation_operands;
    std::vector<const fc::CandidateResultRecord*> post_preparation_receivers;
    std::function<std::optional<std::span<std::uint8_t>>(U,U)> addressed_alias;
    std::array<std::uint8_t,8> caller_abi_bytes{};
    bool caller_abi_present{},caller_abi_short{},closed_reader{};
    unsigned caller_abi_reads{},reader_collections{};
    std::function<void(U,U)> abi_observer;
    std::array<double,2> reader_atan_arguments{};
    fc::PointWorkerProbeBindings* retained_bindings{};
    std::function<void(U)> operand_observer;
    Math math;

    Fixture() {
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
        if(addressed_alias)if(auto bytes=addressed_alias(address,1))return (*bytes)[0];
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
    void run_baseline(U timing=64) {
        last_timing=timing;
        fc::calculate_candidate_worker_baseline_ordinary(candidate,reference,timing,scratch,
            {*this,*this,*this,*this,*this,*this},*this,*this);
    }
    U instruction_operand_word(U cell) override {
        operand_cells.push_back(cell);
        if(operand_observer)operand_observer(cell);
        if(cell==missing_operand)throw Failure{};
        if(const auto supplied=preparation_operands.find(cell);supplied!=preparation_operands.end())return supplied->second;
        const auto index=cell==0x414B418Du?0u:cell==0x414A6B12u?1u:cell==0x414A7D78u?2u:3u;
        check(index<3,"worker acquired a different runtime operand cell");
        expected_trace_receiver=trace_operands[index];
        return expected_trace_receiver;
    }
    U global_word(U address) override { event("global:"+std::to_string(address)); return get(address); }
    std::uint8_t global_byte(U address) override { event("byte-global:"+std::to_string(address)); return cell(address); }
    U thread_epoch() override { ++epoch_calls;event("epoch");return 0; }
    U process_environment() override { return peb; }
    U candidate_token(const fc::CandidateResultRecord& value) override { check(&value==&candidate,"candidate binding lost identity"); return candidate_address; }
    U frame_token() override { event("frame-binding"); return frame_base; }
    U reference_token(std::span<const std::uint8_t> value) override { check(value.data()==reference.data(),"reference token binding differs"); return reference_address; }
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
    fc::PointWorkerEntryPreparationInputs entry_preparation_inputs_413f3ac0(
        fc::PointWorkerEntryPreparationContext preparation_context) override {
        if(preparation_inputs)return preparation_inputs(preparation_context);
        return fc::PointWorkerEffects::entry_preparation_inputs_413f3ac0(preparation_context);
    }
    std::span<std::uint8_t> current_caller_stack_bytes(U token,U count) override {
        ++caller_abi_reads;if(abi_observer)abi_observer(token,count);
        if(!caller_abi_present)return fc::PointWorkerEffects::current_caller_stack_bytes(token,count);
        const U delta=token-(frame_base-8u);
        check(delta<=8&&count<=8-delta,"actual ABI input requested outside supplied negative window");
        return std::span(caller_abi_bytes).subspan(delta,caller_abi_short&&count?count-1:count);
    }
    void prepare_entry_baseline_413f3ac0(U object,U elapsed,U option,
        fc::PointWorkerEntryPreparationContext preparation_context,fc::WrapperInstructionOperands& operands) override {
        if(recovered_preparation)fc::PointWorkerEffects::prepare_entry_baseline_413f3ac0(object,elapsed,option,preparation_context,operands);
        else observe_prepare_entry(object,elapsed,option); // Explicit named-callee fixture scope.
    }
    void prepare_candidate_4148bcf0(fc::CandidateResultRecord& value) override { post_preparation_receivers.push_back(&value);event("prepare-first"); }
    void prepare_candidate_4149dfe0(fc::CandidateResultRecord& value) override { post_preparation_receivers.push_back(&value);event("prepare-second"); }
    void prepare_candidate_41478530(fc::CandidateResultRecord& value,U) override { post_preparation_receivers.push_back(&value);event("prepare-final"); }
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
        check(word(start,0)==word(reference,0),"probe baseline differs");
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
    void probe_baseline_414b3fc0(fc::PointWorkerProbeContext ctx,fc::PointWorkerVectorView start,
        fc::PointWorkerVectorView end,U option,fc::WrapperInstructionOperands& operands) override {
        retained_probe_fields=ctx.pointer_fields;retained_probe_end=end;retained_bindings=&ctx.bindings;
        check(word(start,0)==word(reference,0)&&option==1,"baseline nested probe arguments differ");
        for(U i=0;i<3;++i)probe_endpoint[i]=word(end,i*4);
        ++probe_calls;event("probe");inside_recovered_probe=true;
        try { fc::PointWorkerEffects::probe_baseline_414b3fc0(ctx,start,end,option,operands); }
        catch(...) { inside_recovered_probe=false;throw; }
        inside_recovered_probe=false;
    }
    fc::ProbeRayBytes& probe_ray_scratch(U ordinal) override {
        check(ordinal==probe_scratch_calls++,"helper Ray scratch ordinal differs");
        event("probe-ray-scratch");
        if(missing_probe_scratch)throw fc::UnsupportedPointWorkerPath("missing fixture helper Ray seed");
        return helper_ray;
    }
    void trace_virtual14(U object,fc::PointWorkerRayView ray,U mask,U filter,fc::PointWorkerTraceView output) override {
        check(object==expected_trace_receiver&&filter==expected_worker_filter,"trace object/filter differs");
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
    std::uint8_t query_41b72a10_byte_13c(U) override {event("feedback-query");return closed_reader?0u:1u;}
    U owner_base() override { if(closed_reader)return 0x1A00000u;throw Failure{}; }
    void collect_414c3840(U slot,fc::TargetFeedbackPointerVector& output,U object,U optional) override {
        if(!closed_reader)throw Failure{};
        check(slot==0x1A00000u+word(candidate,0x4C)*68u&&object==frame_base-8u&&optional==0,
            "closed reader actual collection inputs differ");
        ++reader_collections;output={}; // Explicit authored empty actual-callee input, not a reader decision.
    }
    U read_word(U address) override {return get(address);}
    std::uint8_t read_byte(U address) override {return cell(address);}
    void write_word(U address,U value) override {put(address,value);}
    void release_41da7be5(U,U) override {throw Failure{};}
    U peb_object() override {return peb;}
    std::int32_t tls_epoch() override {return 0;}
    fc::TargetFeedbackQueryResult query_virtual20(U receiver,U target) override {
        if(!closed_reader)throw Failure{};check(receiver==0x5325D3E8u&&target==3,"closed reader actual virtual query differs");return{0,std::nullopt};
    }
    std::uint8_t gate_41b71c70() override {throw Failure{};}
    U selection_41348a60(U,U,U) override {throw Failure{};}
    std::uint8_t predicate_413353e0(U,U) override {throw Failure{};}
    U entity_413130e0(U property) override {if(!closed_reader)throw Failure{};check(property==actor+0x100,"closed reader actual entity property differs");return actor;}
    void update_413fd8f0(U object,U receiver,U entity,U worker) override {
        if(!closed_reader)throw Failure{};check(object==frame_base-8u&&receiver==actor&&entity==actor&&worker==reference_address,
            "closed reader actual update inputs differ");put(object+0x48,0);
    }
    std::uint16_t classify_float_bits(U value) override {if(!closed_reader)throw Failure{};check(std::isfinite(std::bit_cast<float>(value)),"closed reader finite fixture domain differs");return 0;}
    U fmod_return_bits(double value,double modulus) override {if(!closed_reader)throw Failure{};return bits(static_cast<float>(std::fmod(value,modulus)));}
    U atan2_return_bits(double y,double x) override {if(!closed_reader)throw Failure{};reader_atan_arguments={y,x};return bits(static_cast<float>(std::atan2(y,x)));}
    void grow_insert_412f0f50(fc::TargetFeedbackPointerVector&,U,U) override {throw Failure{};}
    void append_41335240(fc::TargetFeedbackPointerVector&,fc::TargetFeedbackWordSource) override {throw Failure{};}
    void destroy_412a25c0(fc::TargetFeedbackPointerVector&) override {throw Failure{};}
};

struct PreparationBackend final : fc::CandidateStorageEffects,fc::CandidateHistoryEffects,fc::CandidateEntryStateEffects {
    Fixture& f;
    std::optional<fc::PointWorkerEntryPreparationContext> context;
    std::vector<std::array<U,3>> frames,copies;
    std::vector<U> extra_operands;
    unsigned providers{},lookups{},indexes{},process_indexes{},engines{},trig{};
    U integer_result{};
    bool missing_inputs{},missing_child{},fail_trig{};
    std::function<void()> on_engine,on_process,on_integer;
    std::array<std::uint8_t,8> copied_arguments{};
    std::array<U,4> prefix{};
    static constexpr U entity_list=0x1500000,entity_table=0x1510000,
        masks=0x1600000,engine=0x1700000,engine_table=0x1710000,network_table=0x1300000;
    static constexpr U prepare_stack=Fixture::frame_base-0x130u;
    explicit PreparationBackend(Fixture& fixture):f(fixture) {
        f.recovered_preparation=true;
        f.memory.at(Fixture::entry).resize(0xF100,0);
        f.add(Fixture::frame_base-0x1000u,0x1000);std::fill(f.memory.at(Fixture::frame_base-0x1000u).begin(),f.memory.at(Fixture::frame_base-0x1000u).end(),std::uint8_t{0xA5});
        f.add(0x7FFE0000u,0x400);f.add(network_table,0x40);f.put(network_table+0x28,0xABCDEF12u);
        f.add(0x1800000u,0x300);f.put(Fixture::actor,0x1800000u);f.put(0x1800278u,0x55556666u);
        f.add(entity_list,4);f.add(entity_table,0x20);f.put(entity_list,entity_table);f.put(entity_table+0xC,0x11112222u);
        f.add(engine,4);f.add(engine_table,0x200);f.put(engine,engine_table);f.put(engine_table+0x174,0x33334444u);
        f.add(masks,0x400);f.put(masks,0x7FF00);
        f.preparation_operands.emplace(0x41400188u,entity_list);f.preparation_operands.emplace(0x413F3DDEu,entity_list);
        f.put(0x424B004Cu,0x1400000u);f.put(0x42518540u,0);f.put(0x42508430u,0);
        f.put(Fixture::actor_cell,Fixture::actor);
        f.put(Fixture::clock+0x18,64);f.put(Fixture::actor+8,network_table);f.put(Fixture::entry+0x3C,1);
        f.put(0x424F6398u,0x280);f.put(0x424B03D0u,0x284);f.put(0x42500658u,0x290);
        f.put(0x425008D0u,0x294);f.put(0x424F4B24u,0x2A0);f.put(0x425006E8u,0x2B0);
        f.put(0x42500650u,0x2D0);f.put(0x424FDD7Cu,0x2E0);f.put(0x42506C8Cu,0x2F0);
        f.put(Fixture::metadata+0x9C,1);
        f.memory.at(Fixture::metadata_cell_token).resize(0x40,0);f.put(Fixture::metadata_cell_token+0x30,masks);
        f.cell(0x424B34C8u+72u)=1;
        for(U i=0;i<12;++i)f.put(Fixture::entry+0xC0+i*4,0);
        f.put(Fixture::entry+0xC0,bits(1));f.put(Fixture::entry+0xD4,bits(1));
        f.put(Fixture::entry+0xE8,bits(1));f.put(Fixture::entry+0xEC,bits(10));
        f.put(prepare_stack+0xF0,0x7FC01234u);f.put(prepare_stack+0xF4,0xA1B2C355u);
        f.preparation_inputs=[&](fc::PointWorkerEntryPreparationContext value){return inputs(value);};
    }
    ~PreparationBackend(){f.addressed_alias={};}
    fc::PointWorkerEntryPreparationInputs inputs(fc::PointWorkerEntryPreparationContext value) {
        ++providers;context.emplace(value);
        f.addressed_alias=[&](U token,U count){return context_bytes(token,count);};
        check(value.parent_stack==Fixture::frame_base&&value.outgoing_token==value.parent_stack-8,
            "real preparation context lost actual parent/outgoing token");
        check(value.candidate_token==Fixture::candidate_address&&&value.candidate==&f.candidate&&
            value.original_candidate_token==Fixture::candidate_address&&&value.original_candidate==&f.candidate,
            "real preparation context lost captured/original candidate identity");
        const auto outgoing=value.caller_stack.bind_bytes(value.outgoing_token,8);
        std::copy(outgoing.begin(),outgoing.end(),copied_arguments.begin());
        prefix={word(value.parent_data,0xC),word(value.parent_data,0x1C8),word(value.parent_data,0x1CC),f.get(Fixture::entry+0xB4)};
        check(word(copied_arguments,0)==bits(1)&&word(copied_arguments,4)==0xA5A5A501u,
            "real preparation failed full two-DWORD MOVSD/raw-option copy");
        if(missing_inputs)return f.fc::PointWorkerEffects::entry_preparation_inputs_413f3ac0(value);
        return{{prepare_stack,Fixture::frame_base-0x10u},*this,*this,*this};
    }
    std::optional<std::span<std::uint8_t>> context_bytes(U token,U count) {
        if(context) {
            const auto project=[&](U base,std::span<std::uint8_t> bytes)->std::optional<std::span<std::uint8_t>> {
                const U delta=token-base;if(delta<=bytes.size()&&count<=bytes.size()-delta)return bytes.subspan(delta,count);return std::nullopt;
            };
            const U delta=token-context->outgoing_token;
            if(delta<8||(count==0&&delta==8)||(context->outgoing_token-token)<count)
                return context->caller_stack.bind_bytes(token,count);
            if(auto result=project(context->parent_stack,context->parent_data))return *result;
            if(auto result=project(context->candidate_token,context->candidate))return *result;
            if(auto result=project(context->original_candidate_token,context->original_candidate))return *result;
        }
        return std::nullopt;
    }
    std::span<std::uint8_t> bind_bytes(U token,U count) override {
        if(missing_child&&token==prepare_stack+0xF0)throw Failure{};
        if(auto result=context_bytes(token,count))return *result;
        auto it=f.memory.upper_bound(token);if(it==f.memory.begin())throw Failure{};--it;
        const U delta=token-it->first;if(delta>it->second.size()||count>it->second.size()-delta)throw Failure{};
        return{it->second.data()+delta,count};
    }
    U get(U token){return word(bind_bytes(token,4),0);}
    void put(U token,U value){auto bytes=bind_bytes(token,4);store(bytes,0,value);}
    U allocate_41da7b7c(U)override{throw Failure{};}
    void copy_4200c9a0(U to,U from,U count)override{copies.push_back({to,from,count});auto src=bind_bytes(from,count),dst=bind_bytes(to,count);std::memmove(dst.data(),src.data(),count);}
    void dispose_41da7be5(U,U)override{throw Failure{};}
    void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent)override {
        frames.push_back({callee,site,parent});
        const auto aligned=[](U bp,U amount){return((bp-12u)&~15u)-amount;};
        if(callee==0x413FFE80u){const U bp=parent-0x10u;return{aligned(bp,0x100),bp};}
        if(callee==0x41B65AC0u){const U bp=parent-0x14u;return{aligned(bp,0xB0),bp};}
        if(callee==0x41B6D170u){const U bp=parent-0x14u;return{aligned(bp,0x140),bp};}
        if(callee==0x41574070u)return{parent-0x9Cu,0};
        throw Failure{};
    }
    U thread_epoch(U tls)override{check(tls==0,"real preparation shared TLS input differs");return 0;}
    U peb_object()override{return Fixture::peb;}
    U actor_index_virtual28(U receiver)override{check(receiver==Fixture::actor+8,"real preparation actor receiver differs");++indexes;return 1;}
    U actor_index_virtual28_from_vtable(U receiver,U table)override{check(table==get(receiver),"real preparation captured table differs");return actor_index_virtual28(receiver);}
    U integer_virtual34(U receiver)override{check(receiver==0x1900000u,"real suppression convar receiver differs");if(on_integer)on_integer();return integer_result;}
    U float_virtual30_return_bits(U)override{throw Failure{};}
    U context_41343b20(U index)override{check(index==1,"real preparation context index differs");return 0;}
    U history_index_413341e0(U,U)override{throw Failure{};}
    U history_4135f0e0(U,U)override{throw Failure{};}
    U fallback_414f2d80_eax()override{throw Failure{};}
    void format_41bc0660(U,U,U,U)override{throw Failure{};}
    void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
    std::uint8_t test_413ffe80_al(U,U,U,fc::CandidateStorageEffects&)override{throw Failure{};}
    void state_41b65ac0(U,U,U,U,fc::CandidateStorageEffects&)override{throw Failure{};}
    void process_41b6d170(U,U,U,U,fc::CandidateStorageEffects&)override{throw Failure{};}
    U query_413130e0(U)override{throw Failure{};}
    U conversion_414f2a50(U)override{throw Failure{};}
    U entity_virtual0c(U,U)override{throw Failure{};}
    U entity_virtual0c_from_target(U receiver,U target,U index)override {
        check(receiver==entity_list&&target==0x11112222u&&index==1,"real preparation actual entity target differs");
        ++lookups;return Fixture::actor;
    }
    std::uint8_t actor_virtual278_al(U actor)override{check(actor==Fixture::actor,"real preparation actor gate differs");return 1;}
    U fmod_42031040_binary32(double,double)override{throw Failure{};}
    U sin_420338d0_binary32(double value)override{++trig;if(fail_trig)throw Failure{};return bits(static_cast<float>(std::sin(value)));}
    U cos_42030390_binary32(double value)override{++trig;if(fail_trig)throw Failure{};return bits(static_cast<float>(std::cos(value)));}
    std::uint64_t atan2_4202f7d0_binary64(double,double)override{throw Failure{};}
    U atan2_4202f7d0_binary32(double,double)override{throw Failure{};}
    U instruction_operand_word(U cell)override{extra_operands.push_back(cell);check(cell==0x41B664BCu,"real state consumed unexpected operand");return engine;}
    U actor_index_virtual28_from_target(U receiver,U table,U target)override {
        check(receiver==Fixture::actor+8&&table==network_table&&target==0xABCDEF12u,"real processor captured target differs");
        ++process_indexes;if(on_process)on_process();return 1;
    }
    U convar_integer_virtual34_from_target(U,U,U)override{throw Failure{};}
    std::uint8_t engine_virtual174_al_from_target(U receiver,U table,U target)override {
        check(receiver==engine&&table==engine_table&&target==0x33334444u,"real state engine target differs");
        ++engines;if(on_engine)on_engine();return 1;
    }
};

void full_center_pipeline() {
    Fixture f;f.run();
    check(f.factor_calls==10,"all eleven factor kinds did not execute");
    const std::array<float,11> factors{1,8,1,1.25f,1,1,.75f,.75f,1,1,1};
    for(std::size_t i=0;i<factors.size();++i)check(word(f.candidate,0x20+4*i)==bits(factors[i]),"factor bank differs");
    check(f.kinds==std::vector<U>{1}&&f.allocations.size()==1&&f.disposals.size()==1,"real center constructor/selection/release differs");
    check(f.sites==std::vector<fc::PointWorkerCalculatorSite>{fc::PointWorkerCalculatorSite::GeneratedPoint},"normal point call site differs");
    check(f.scalar_calls==1&&f.candidate[0xC0]==1,"real calculator/reducer chain did not select point");
    check(word(f.candidate,0xF0)==50&&word(f.candidate,0xEC)==2&&word(f.candidate,0xE8)==2,"worker averages/quantity summaries differ");
    check(f.candidate[0x91]==1&&f.candidate[0x92]==0,"center constructor flag provenance differs");
    check(f.get(Fixture::entry+0xB4)==0xFFFFFFFFu&&f.get(Fixture::context+0x54)==321,"entry/context connected writes differ");
}
void row_order_and_failure_prefix() {
    Fixture f;store(f.candidate,0x58,0x3F);f.angular_pass=false;f.run();
    const std::vector<U> expected{3,4,6,1,8,7,10,9,12,11,15,17,16,18};
    check(f.kinds==expected,"literal fourteen-row order differs");
    check(f.scalar_calls==0&&f.candidate[0xC0]==0,"failed angular gate entered scalar/reducer");
    check(f.allocations.size()==1&&f.disposals.size()==1,"one retained vector was not reused between rows");
    Fixture early;early.candidate[0x1D]=1;early.candidate[0x1E]=1;early.put(0x424B1C9Cu,1);early.run();
    check(early.allocations.empty()&&early.kinds.empty()&&word(early.candidate,0x20)==bits(1),"prepass/early-return skipped prior factor/stage writes or generated points");
    Fixture lazy;lazy.candidate[0x1E]=1;lazy.run();check(lazy.scalar_calls==1,"1E was read without 1D gate");
    for(const std::string fail : {"prepare-entry","prepare-first","prepare-second","feedback-query","prepare-final","policy","prescreen","allocate","scratch","scalar","dispose"}) {
        Fixture x;x.hook=[&](const std::string& event){if(event==fail)throw Failure{};};
        bool caught=false;try{x.run();}catch(const Failure&){caught=true;}
        check(caught&&x.events.back()==fail,"dependency failure was swallowed or followed by cleanup");
        check(word(x.candidate,0x24)==bits(8)&&x.get(Fixture::entry+0xB4)==0xFFFFFFFFu,"later failure rolled back setup writes");
        if(fail=="dispose")check(x.candidate[0xC0]==1&&word(x.candidate,0xEC)==2,"failure at normal release rolled back selected point/summaries");
    }
}
void prepass_centroid_and_live_storage() {
    Fixture f;f.candidate[0x1D]=1;
    f.put(0x42502BD4u,bits(11));f.put(0x42505208u,bits(1));
    for(U i=0;i<9;++i)f.put(0x42505230u+i*8,bits(1));
    f.put(Fixture::profile+0x605C,1); // Real box generator adds both X endpoints.
    bool checked_generator=false,checked_centroid=false;
    f.hook=[&](const std::string& event){
        if(event=="probe"){
            check(word(f.retained_accumulator,0)==Fixture::frame_base+0x30&&
                word(f.retained_accumulator,4)==Fixture::frame_base+0x50&&
                word(f.retained_accumulator,8)==Fixture::frame_base+0x1F8&&
                word(f.retained_accumulator,12)==Fixture::frame_base+0xA0,
                "prepass pointer context did not overwrite actual retained formatter bytes");
        }
        if(event=="prescreen"&&f.sites.size()>=1){
            check(word(f.retained_counter,0)==0&&word(f.retained_accumulator,0)==Fixture::candidate_address,
                "real frame count/candidate-pointer setup was hidden from retained view");
            check(word(f.retained_upper,0)==Fixture::frame_base+0x70&&word(f.retained_upper,4)==Fixture::frame_base+0x80,
                "reducer context pointer stores did not share actual upper-bound storage");
        }
        if(event=="scalar"&&f.sites.back()==fc::PointWorkerCalculatorSite::GeneratedPoint){
            const auto begin=word(f.retained_lower,0),end=word(f.retained_lower,4);
            check(begin!=0&&end-begin==240,"generator descriptor changes were delayed outside shared POD storage");
            checked_generator=true;
        }
        if(event=="angular"&&f.sites.back()==fc::PointWorkerCalculatorSite::Centroid){
            check(f.observed_points.back()[0x27]==0xA5&&f.observed_points.back()[0x21]==0&&f.observed_points.back()[0x22]==1,
                "inline centroid gap/flags differed from overlapping native writes");
            check(word(f.retained_counter,0)==3,"real reducer count writes were not live before centroid calculation");
            check(word(f.observed_points.back(),0)==bits(16.25f),"three-point selected midpoint differs");
            check(word(f.retained_trace,0x50)==f.trace_tail_after_backend,"centroid touched trace tail outside point");
            checked_centroid=true;
        }
    };
    f.run();
    check(f.probe_calls==1&&f.trace_calls==1,"first unobstructed prepass probe did not stop immediately");
    check(std::count(f.sites.begin(),f.sites.end(),fc::PointWorkerCalculatorSite::ReferencePrepass)==1,
        "prepass did not use actual option1 calculator only through first eligible point");
    check(std::count(f.sites.begin(),f.sites.end(),fc::PointWorkerCalculatorSite::GeneratedPoint)==3&&checked_generator&&checked_centroid,
        "real main points/inline centroid or alias observers were not exercised");
    check(f.disposals.size()>=2&&f.disposals.back()[0]!=f.disposals.front()[0],"prepass and main allocations were not independently released");
    Fixture missing;missing.candidate[0x1D]=1;missing.put(0x42502BD4u,bits(11));missing.put(0x42505208u,bits(1));
    missing.put(0x42505230u,bits(1));missing.put(Fixture::profile+0x605C,1);
    missing.hook=[&](const std::string& event){if(event=="angular"&&missing.sites.back()==fc::PointWorkerCalculatorSite::Centroid){
        check(word(missing.retained_counter,0)==3&&missing.retained_trace[0x22]==1&&missing.retained_trace[0x27]==0xA5,
            "throw did not observe exact published centroid/counter prefix");throw Failure{};}};
    bool caught=false;try{missing.run();}catch(const Failure&){caught=true;}
    check(caught&&missing.events.back()=="angular"&&missing.disposals.size()>=1,"centroid exception rolled back writes or invented final disposal");
}
void native_gates_dispatch_and_lazy_reads() {
    for(U raw_timing : {0u,1u,0xFFFFFFFFu,0x7FFFFFFFu,0x80000000u,0x12345678u}) {
        Fixture f;store(f.candidate,0x58,0);f.run(raw_timing);
        check(f.kinds.empty()&&f.sites.empty(),"empty row configuration calculated a point");
    }
    for(U count : {0u,1u,3u,4u,19u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}) {
        Fixture f;f.put(Fixture::metadata+0x204,count);store(f.candidate,0x58,5);f.angular_pass=false;f.run();
        std::vector<U> expected;
        if(std::bit_cast<std::int32_t>(count)>3)expected.push_back(3);
        if(std::bit_cast<std::int32_t>(count)>0)expected.push_back(1);
        check(f.kinds==expected,"row bound lost signed strict comparison");
    }
    for(U screened : {0u,bits(.5f),bits(1),bits(100),0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u}) {
        Fixture f;f.prescreen_bits=screened;f.angular_pass=false;f.run();
        const auto value=std::bit_cast<float>(screened);
        const bool accepted=value>=1.0f;
        check(f.allocations.empty()!=accepted&&f.sites.empty()!=accepted,"prescreen JB ordered/unordered condition differs");
    }
    Fixture cached;cached.prescreen_bits=bits(2);cached.angular_pass=false;
    cached.hook=[&](const std::string& e){if(e=="prescreen")store(cached.candidate,0x54,100);};cached.run();
    check(cached.allocations.size()==1,"worker prescreen minimum was reread after actual helper mutation");
    Fixture override;store(override.candidate,0x58,0x3F);override.put(0x42500A10u,Fixture::clock);override.integer_value=0xFFFFFFFFu;
    override.angular_pass=false;override.run();check(override.kinds==std::vector<U>{1},"initial convar override did not retain only selector0");
    Fixture stop8;store(stop8.candidate,0x58,0x3F);stop8.cell(Fixture::entry+0xA5)=0xFF;stop8.angular_pass=false;stop8.run();
    check(stop8.kinds==std::vector<U>({3,4,6,1}),"entryA5/selector8 did not finish literal-list traversal");
    for(U selector : {0u,3u,4u}) {
        Fixture f;store(f.candidate,0x58,selector==0?1u:selector==3?4u:2u);
        store(f.primitives[selector],0x48,bits(2));f.angular_pass=false;f.run();
        const auto first=f.observed_points.front();
        check(word(first,0)==bits(15)&&first[0x21]==1&&first[0x22]==0,"real positive-radius generator center/flags differ");
        check(f.disposals.size()==1,"positive-radius generator vector was not released");
    }
    Fixture headstop;store(headstop.candidate,0x58,6);headstop.put(Fixture::profile+0x1031C,2);headstop.angular_pass=false;
    headstop.run();check(headstop.kinds==std::vector<U>{3},"head-only mode did not finish rows after group2/3 bypass");
    Fixture headpermission;headpermission.put(Fixture::profile+0x1031C,2);headpermission.run();
    check(headpermission.kinds.empty(),"head-only setting without maskC did not finish before prescreen");
    Fixture allowed;allowed.put(Fixture::profile+0x1031C,2);allowed.cell(Fixture::profile+0x10424)=4;allowed.run();
    check(allowed.kinds==std::vector<U>{1},"head-only maskC permission was ignored");
}
void explicit_domains_and_prefixes() {
    Fixture cold;cold.put(0x424B03A8u,1);bool caught=false;
    try{cold.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&cold.factor_calls==0&&cold.get(Fixture::entry+0xB4)==0,"cold metadata TLS guard occurred after ordinary stores");
    Fixture profile;profile.put(Fixture::nested+0x2CC,16);caught=false;
    try{profile.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&profile.kinds.empty()&&profile.get(Fixture::entry+0xB4)==0xFFFFFFFFu,"terminal reduction profile index was fabricated or prior writes lost");
    Fixture bad;bad.candidate[0x1D]=1;bad.put(0x42502BD4u,bits(11));bad.put(0x42505208u,bits(1));bad.put(0x42505230u,bits(1));bad.put(Fixture::peb+0xA8,0x21);
    caught=false;try{bad.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&bad.probe_calls==1&&bad.trace_calls==0&&!bad.retained_trace.empty(),"bad environment entered trace or lost probe output prefix");
    Fixture missing;missing.candidate[0x1D]=1;missing.put(0x42502BD4u,bits(11));missing.put(0x42505208u,bits(1));missing.put(0x42505230u,bits(1));
    missing.hook=[&](const std::string& e){if(e=="frame-binding")throw Failure{};};caught=false;
    try{missing.run();}catch(const Failure&){caught=true;}
    check(caught&&missing.probe_calls==0&&missing.events.back()=="frame-binding"&&missing.retained_lower.empty(),
        "missing native frame binding was silently supplied or later work proceeded");
}
void configure_movement(Fixture& f,bool fast) {
    f.put(0x42501CB4u,0);f.type_object=Fixture::clock;f.cell(Fixture::clock)=2;
    f.cell(Fixture::profile+0x66DC)=1;f.put(0x424F6398u,0x100);f.cell(Fixture::local+0x100)=1;
    f.put(0x42505215u,1);f.put(0x424B004Cu,0x1100000);
    f.add(0x1100000+3*0x10940u,0x10940);f.put(0x1100000+3*0x10940u+0x10,1);
    f.put(0x424B0010u,0x400);f.put(Fixture::local+0x400,bits(fast?5.0f:0.0f));
    f.put(0x424B03CCu,Fixture::adjustment);f.put(0x424F63D8u,0x500);
    f.put(Fixture::local+0x500,bits(.1f));f.put(Fixture::adjustment+0x230,bits(1));
    f.put(0x424F4B10u,0x400);f.put(0x424F4B24u,0x300);
    f.put(Fixture::local+0x300,bits(10));f.put(Fixture::local+0x314,bits(4));
    f.put(Fixture::local+0x214,bits(4));f.put(Fixture::local+0x218,bits(6));
    f.put(Fixture::local+0x208,bits(-4));f.put(Fixture::local+0x20C,bits(-6));
    f.put(Fixture::local+0x210,bits(-8));
    store(f.candidate,0x58,0); // No main point rows are needed for ray observation.
}
void movement_rays_and_history_modes() {
    Fixture slow;configure_movement(slow,false);slow.run();
    check(slow.adjust_option==0&&slow.adjusted_reference==fc::PointScalarBits3{0,0,bits(64)}&&
        slow.adjusted_direction==fc::PointScalarBits3{},"slow reference offset/direction/option differs");
    check(slow.trace_calls==0,"slow reference path unexpectedly traced");
    for(U raw_flags : {0u,1u,4u,8u,0x10u,0x200u,0x400u,0x800u,0xFFFFFFFFu}) {
        Fixture f;configure_movement(f,true);f.put(0x424F4B10u,raw_flags);f.run();
        const bool accepted=(raw_flags&0x618u)!=0;
        check((f.trace_calls!=0)==accepted,"folded fast movement mask differs");
        if(accepted){
            check(f.adjust_option==1&&f.adjusted_reference==fc::PointScalarBits3{bits(4),0,0},"fast uncollided reference or option differs");
            check(word(f.observed_ray,0)==0&&word(f.observed_ray,4)==0&&word(f.observed_ray,8)==0,
                "fast hull start differs from midpoint bounds");
            check(word(f.observed_ray,0x10)==bits(4)&&word(f.observed_ray,0x14)==0&&word(f.observed_ray,0x18)==0,
                "fast hull delta differs");
            check(word(f.observed_ray,0x30)==bits(4)&&word(f.observed_ray,0x34)==bits(6)&&word(f.observed_ray,0x38)==bits(8)&&
                f.observed_ray[0x44]==0&&f.observed_ray[0x45]==1,"fast hull extents/flags differ");
        }
    }
    for(U fraction : {bits(0),bits(.5f),bits(1),bits(2),0x7FC12345u})for(bool flag:{false,true}) {
        Fixture f;configure_movement(f,true);f.trace_fraction=fraction;f.trace_startsolid=static_cast<std::uint8_t>(flag?0xFF:0);f.run();
        const bool collided=std::bit_cast<float>(fraction)<1.0f||flag;
        check(f.adjust_option==static_cast<U>(!collided),"movement fraction/flag unordered collision condition differs");
        check(f.adjusted_reference[0]==(collided?0u:bits(4)),"collided trace endpoint was not used lazily");
    }
    Fixture fallback;configure_movement(fallback,true);fallback.put(Fixture::local+0x300,0);fallback.run();
    check(fallback.adjusted_direction==fc::PointScalarBits3{bits(1),0,0},"zero origin delta did not normalize live velocity fallback");
    for(bool exempt : {false,true}) {
        Fixture f;store(f.candidate,0x58,6);f.put(Fixture::profile+0x1031C,2);f.put(Fixture::profile+0x10424,1);
        f.cell(Fixture::entry+0xB1)=static_cast<std::uint8_t>(exempt?1:0);f.angular_pass=false;f.run();
        check(f.kinds==(exempt?std::vector<U>{3,4,6}:std::vector<U>{3}),"entryB1 history exemption changed head-only reduction mode incorrectly");
    }
    for(U numerator : {0u,8u,9u,10u}) {
        Fixture f;store(f.candidate,0x58,6);f.put(Fixture::profile+0x1031C,2);f.put(Fixture::profile+0x10424,1);
        f.put(Fixture::entry+0x18,bits(2));f.put(0x424B004Cu,0x1100000);f.add(0x1100000+3*0x10940u,0x10940);
        f.put(Fixture::context+0xB0,1);f.put(Fixture::context+0x14,10);f.put(Fixture::context+0x10,numerator);
        f.hook=[&](const std::string& e){if(e=="prepare-final")store(f.candidate,0xE4,1);};f.angular_pass=false;
        f.history_result=0;f.history_token=Fixture::entry;
        f.run();
        check(f.kinds==(numerator>=9?std::vector<U>{3,4,6}:std::vector<U>{3}),
            "native double 100*current/total ratio or ninety-percent threshold differs");
    }
}
void general_centroid_and_quantity_extremes() {
    Fixture f;store(f.primitives[0],0x48,bits(2));f.put(Fixture::profile+0x605C,1);
    store(f.reference,8,bits(20));
    bool centroid=false;
    f.hook=[&](const std::string& e){
        if(e=="scalar")f.scalar_bits=bits(std::ldexp(1.0f,static_cast<int>(f.scalar_calls)-1));
        if(e=="angular"&&f.sites.back()==fc::PointWorkerCalculatorSite::Centroid){
            const auto& all=f.observed_points;
            check(all.size()>=5,"general centroid did not follow at least four real generated points");
            const auto& center=all.front();const auto& penultimate=all[all.size()-3];const auto& last=all[all.size()-2];
            for(U i=0;i<3;++i){
                volatile float first=std::bit_cast<float>(word(center,4*i))+std::bit_cast<float>(word(last,4*i));
                volatile float sum=first+std::bit_cast<float>(word(penultimate,4*i));
                volatile float expected=sum*(1.0f/3.0f);
                check(word(all.back(),4*i)==bits(expected),"general ranked-two centroid operand/grouping differs");
            }
            check(all.back()[0x27]==0xA5&&all.back()[0x22]==1,"general centroid did not retain incoming trace scratch gap");
            centroid=true;
        }
    };
    f.run();check(centroid&&f.observed_points.size()==8,"real capsule surface generator/general centroid path not exercised");
    for(U base : {0u,1u,99u,100u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}) {
        Fixture x;store(x.candidate,0x50,base);x.run();
        const auto numerator=std::bit_cast<std::int32_t>(base+49u);
        const auto quotient=numerator/50;
        const auto expected=quotient>=2?static_cast<U>(quotient):1u;
        check(word(x.candidate,0xEC)==expected&&word(x.candidate,0xE8)==expected,
            "wrapped signed quantity summaries or clamp-to-one differ");
    }
}
void qualified_group_stop_and_fresh_kind() {
    for(U raw_selector : {0u,1u,255u})for(U returned : {bits(99),bits(100),bits(1000),0u,0x7FC12345u,0x7F800000u}) {
        Fixture f;store(f.candidate,0x58,6);f.candidate[0x1A]=1;f.entries[0].metadata_value=3;
        f.cell(Fixture::profile+0x1052E)=static_cast<std::uint8_t>(raw_selector);
        f.cell(Fixture::profile+(raw_selector==0?0x1052C:0x1052D))=0xFF;
        f.alternative_prescreen_bits=returned;f.run();
        const bool stop=returned==bits(100)||returned==bits(1000);
        check(f.kinds==(stop?std::vector<U>{3}:std::vector<U>{3,4,6}),"FC/group qualifier scalar conversion/ceil or CMP-SBB profile branch differs");
        check(f.candidate[0x1A]==static_cast<std::uint8_t>(stop),"FC path or fresh non-group row clear changed 1A incorrectly");
    }
    Fixture active;store(active.candidate,0x58,6);active.candidate[0x1A]=1;active.entries[0].metadata_value=3;active.scalar_bits=bits(100);active.run();
    check(active.kinds==std::vector<U>{3}&&active.candidate[0x93]!=0&&active.candidate[0x95]!=0,
        "active eligible group2/3 incumbent did not stop subsequent non-group rows");
    Fixture fresh;fresh.hook=[&](const std::string& e){if(e=="prescreen")fresh.put(Fixture::metadata+0x304,4);};
    store(fresh.primitives[0],0x48,bits(2));fresh.angular_pass=false;fresh.run();
    check(fresh.observed_points.size()==1&&fresh.allocations.size()==1,"fresh post-prescreen kind did not dispatch real endpoint generator");
    Fixture notread;notread.hook=[&](const std::string& e){if(e=="prescreen")notread.put(Fixture::metadata+0x304,0xFFFFFFFFu);};
    notread.angular_pass=false;notread.run();check(notread.observed_points.size()==1,
        "nonpositive radius eagerly consumed mutated generator kind");
}
void configure_prepass(Fixture& f) {
    f.candidate[0x1D]=1;f.put(0x42502BD4u,bits(11));f.put(0x42505208u,bits(1));
    for(U i=0;i<9;++i)f.put(0x42505230u+i*8,bits(1));
}
void redirected_inputs_and_live_native_cells() {
    Fixture row;configure_prepass(row);store(row.candidate,0x58,4);row.angular_pass=false;row.put(0x42500A10u,Fixture::clock);
    bool mutated=false,convar_mutated=false;unsigned relative_reads{};
    row.hook=[&](const std::string& e){
        if(e=="read:"+std::to_string(Fixture::metadata+0x208))++relative_reads;
        if(e=="worker-context"&&!mutated){
            check(relative_reads==2,"fourth prepass row did not reread relative after its count check");
            store(row.retained_probe_end,0,Fixture::metadata+0x300+3*68u);store(row.retained_probe_end,4,3);mutated=true;
        }
        if(e=="integer"&&mutated&&!convar_mutated){
            store(row.retained_probe_end,0,0);store(row.retained_probe_end,4,0);convar_mutated=true;
        }
    };
    row.run();check(row.observed_points.size()==3&&word(row.observed_points[0],0x18)==3&&word(row.observed_points[1],0x18)==3,
        "prepass ignored live frame row/selector table or lost values cached across convar call");
    Fixture output;configure_prepass(output);std::span<std::uint8_t> original_output;
    output.hook=[&](const std::string& e){if(e=="probe"){
        original_output=output.retained_trace;store(output.retained_probe_fields,8,0xABCDEF42);store(output.retained_probe_fields,12,0x1400000);
        output.expected_worker_filter=0xABCDEF42;
    }};output.run();
    check(word(output.alternate_trace,0x2C)==bits(1)&&word(original_output,0x2C)==bits(1)&&
        std::count(output.events.begin(),output.events.end(),"redirected-trace")==1,"trace ignored freshly redirected filter/output native pointer cells");
    Fixture vector;configure_prepass(vector);vector.trace_fraction=bits(.5f);bool bound=false;
    vector.hook=[&](const std::string& e){if(e=="probe"){
        if(vector.probe_calls==1)store(vector.retained_probe_fields,0,0x1300000);
        else{check(vector.retained_lower.data()==vector.alternate_vector.data(),"next probe retained stale bound pointer");bound=true;}
    }if(e=="trace")vector.trace_fraction=bits(1);};vector.run();
    check(bound&&vector.probe_calls==2,"redirected vector provider was not consumed at next actual probe");
    Fixture end;configure_prepass(end);end.angular_pass=false;end.trace_fraction=bits(.5f);end.put(Fixture::profile+0x605C,1);bool changed=false;
    end.hook=[&](const std::string& e){
        if(e=="probe"&&end.probe_calls==1)store(end.retained_probe_fields,0,Fixture::frame_base+0x158);
        if(e=="trace")end.trace_fraction=bits(1);
        if(e=="angular"&&end.sites.back()==fc::PointWorkerCalculatorSite::ReferencePrepass&&!changed){
            store(end.retained_lower,4,word(end.retained_lower,0)+80u);changed=true;
        }
    };end.run();
    check(changed&&std::count(end.sites.begin(),end.sites.end(),fc::PointWorkerCalculatorSite::ReferencePrepass)==3,
        "prepass loop consumed live vector end instead of its snapshotted frame40 bound");
    for(bool external_accumulator : {false,true}) {
        Fixture f;configure_prepass(f);store(f.alternate_accumulator,0,0x1200000);
        f.hook=[&](const std::string& e){if(e=="prescreen"){
            if(external_accumulator){store(f.retained_upper,0,0x1500000);store(f.retained_upper,4,0x1600000);}
            else store(f.retained_accumulator,0,0x1200000);
        }};f.run();
        check(f.alternate_candidate[0xC0]==1&&f.candidate[0xC0]==0,"real reducer ignored redirected candidate token");
        if(external_accumulator)check(word(f.alternate_counter,0)==1&&word(f.alternate_accumulator,0x18)==bits(50)&&word(f.candidate,0xF0)==0,
            "redirected counter/accumulator writes were copied back into unrelated fixed scratch");
    }
    Fixture missing;configure_prepass(missing);missing.hook=[&](const std::string& e){if(e=="prescreen"){
        store(missing.retained_upper,0,0x1500000);store(missing.retained_upper,4,0xDEADBEEF);
    }};bool caught=false;try{missing.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&word(missing.alternate_counter,0)==1&&missing.candidate[0xC0]==0&&missing.events.back()=="redirected-accumulator",
        "missing accumulator binding occurred before real counter increment or fabricated fixed storage");
    Fixture alias;configure_prepass(alias);alias.hook=[&](const std::string& e){if(e=="prescreen"){
        store(alias.retained_upper,0,Fixture::frame_base+0x54);store(alias.retained_upper,4,0x1600000u-1u);
    }};alias.run();check(word(alias.retained_upper,4)==0x1600000&&word(alias.alternate_accumulator,0x18)==bits(50)&&alias.candidate[0xC0]==1,
        "counter increment alias did not change subsequently acquired accumulator token");
    Fixture current;configure_prepass(current);current.trace_fraction=bits(.5f);current.angular_pass=false;
    current.hook=[&](const std::string& e){if(e=="probe"){
        if(current.probe_calls==1)store(current.retained_probe_fields,0,Fixture::frame_base+0xC);
        else store(current.retained_lower,0,0x1200000);
    }if(e=="trace")current.trace_fraction=bits(1);};current.run();
    check(current.saw_alternate_candidate,"live frameC candidate pointer redirected by actual probe was ignored");
}
void readiness_epoch_snapshot() {
    Fixture f;store(f.candidate,0x58,0);f.put(0x42501CB4u,0);f.ready_object=Fixture::clock;
    f.put(0x42500928u,0x30);f.put(0x425009A8u,0x34);f.put(0x42500970u,0x38);f.put(0x42500958u,0x3C);
    f.put(Fixture::clock+0x30,1);f.put(Fixture::clock+0x34,1);f.put(Fixture::clock+0x38,1);f.put(Fixture::clock+0x3C,bits(1));
    f.put(0x424B03D4u,0x600);f.put(Fixture::local+0x600,64);
    f.put(Fixture::parameters+0xDC,0);f.put(0x42500974u,1);f.put(Fixture::profile+0xC7C,1);f.put(0x425057F4u,1);f.put(0x42500660u,1);
    f.run();check(f.epoch_calls==7,"readiness tick/value pair did not reuse one native epoch acquisition");
    const auto epoch=std::find(f.events.begin(),f.events.end(),"epoch");
    check(epoch!=f.events.end()&&*std::next(epoch)=="global:"+std::to_string(0x424B03A8u),"prefix TLS/cache acquisition order differs");
}
void expose_probe_views(Fixture& f,const std::string& event,U lower,U upper) {
    if(event=="probe"&&f.probe_calls==1){
        if(lower!=0)store(f.retained_probe_fields,0,Fixture::frame_base+lower);
        if(upper!=0)store(f.retained_probe_fields,4,Fixture::frame_base+upper);
    }
    if(event=="trace")f.trace_fraction=bits(1);
}
void final_native_spill_regressions() {
    Fixture index;configure_prepass(index);index.trace_fraction=bits(.5f);index.angular_pass=false;
    index.hook=[&](const std::string& e){if(e=="probe"){
        if(index.probe_calls==1)store(index.retained_probe_fields,0,Fixture::frame_base+0xFC);
        else{check(word(index.retained_lower,0)==0xFFFFFFC0u,"probe indexFC was not stored/reloaded as native raw offset");store(index.retained_lower,0,0xFFFFFFF8u);}
    }};index.run();
    check(index.probe_calls==2&&std::count(index.events.begin(),index.events.end(),"global:"+std::to_string(0x42505240u))==0,
        "wrapped mutable probe offset did not control continuation/sample address");
    Fixture convar;configure_prepass(convar);convar.trace_fraction=bits(.5f);convar.angular_pass=false;
    store(convar.candidate,0x58,0x3F);convar.put(0x42500A10u,Fixture::clock);convar.integer_edx=0xC0FFEEA5;
    bool prepass_done=false;unsigned list_calls{};
    convar.hook=[&](const std::string& e){
        expose_probe_views(convar,e,0x40,0x10);
        if(e=="dispose")prepass_done=true;
        if(e=="integer"&&prepass_done&&++list_calls==2){
            check(word(convar.retained_lower,0)==0xC0FFEE00u,"initial SETNE DL did not preserve actual returned EDX high24");
            store(convar.retained_lower,0,0xC0FFEE01);store(convar.retained_upper,0,0);
        }
    };convar.run();check(convar.kinds==std::vector<U>{1},"live override40/config10 mutations across convar call were ignored");
    Fixture minimum;configure_prepass(minimum);minimum.trace_fraction=bits(.5f);minimum.angular_pass=false;
    minimum.hook=[&](const std::string& e){expose_probe_views(minimum,e,0x30,0x10);if(e=="prescreen")store(minimum.retained_upper,0,2000);};
    minimum.run();check(std::count(minimum.sites.begin(),minimum.sites.end(),fc::PointWorkerCalculatorSite::GeneratedPoint)==0&&word(minimum.candidate,0x54)==1,
        "prescreen used private minimum instead of fresh frame10 while candidate minimum remained cached");
    Fixture history;configure_prepass(history);history.trace_fraction=bits(.5f);history.angular_pass=false;
    store(history.candidate,0x58,6);history.put(Fixture::profile+0x1031C,2);history.put(Fixture::profile+0x10424,1);
    history.put(Fixture::entry+0x18,bits(2));history.put(Fixture::context+0xB0,1);history.put(Fixture::context+0x14,10);
    history.put(0x424B004Cu,0x1100000);history.add(0x1100000+3*0x10940u,0x10940);
    history.put(Fixture::parameters+0x10,9);history.put(Fixture::parameters+0x14,10);history.history_result=0;history.history_token=Fixture::entry;
    history.hook=[&](const std::string& e){
        expose_probe_views(history,e,0x30,0x10);
        if(e=="prepare-final")store(history.candidate,0xE4,1);
        if(e=="history-search")store(history.retained_upper,0,Fixture::clock);
        if(e=="history-result")store(history.retained_upper,0,Fixture::parameters);
    };history.run();check(history.observed_history_context==Fixture::clock&&history.kinds==std::vector<U>({3,4,6}),
        "history context spill10 was not reread after both actual helper calls");
    Fixture ranked;configure_prepass(ranked);ranked.trace_fraction=bits(.5f);store(ranked.primitives[0],0x48,bits(2));ranked.put(Fixture::profile+0x605C,1);
    store(ranked.reference,8,bits(20));bool counted=false;
    ranked.hook=[&](const std::string& e){
        expose_probe_views(ranked,e,0x30,0x10);
        if(e=="scalar")ranked.scalar_bits=bits(std::ldexp(1.0f,static_cast<int>(ranked.scalar_calls)-1));
        if(e=="angular"&&ranked.sites.back()==fc::PointWorkerCalculatorSite::Centroid){
            check(word(ranked.retained_upper,0)==6,"general ranking published replacement count before its increment");counted=true;
        }
    };ranked.run();check(counted,"general ranking live spill observer was not exercised");
    for(bool overlap : {false,true}) {
        Fixture f;configure_prepass(f);f.trace_fraction=bits(.5f);bool redirected=false;
        f.hook=[&](const std::string& e){
            expose_probe_views(f,e,0x40,0x10);
            if(e=="scalar"&&f.sites.back()==fc::PointWorkerCalculatorSite::GeneratedPoint){
                store(f.retained_upper,0,Fixture::candidate_address+0x70);
                store(f.retained_lower,0,Fixture::candidate_address+0xC0);
                store(f.candidate,0x8C,1);f.candidate[0x90]=1;f.candidate[0x95]=0;
                store(f.candidate,0xA4,bits(100));store(f.candidate,0xAC,bits(50));
                if(!overlap)store(f.retained_accumulator,0,0x1200000);
                redirected=true;
            }
        };
        bool caught=false;try{f.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
        check(redirected&&caught==overlap,"point/candidate overlap guard rejected unrelated original storage or accepted overlapping selected candidate");
        if(overlap)check(word(f.retained_counter,0)==1&&f.candidate[0xC0]==0,"overlap guard ran before native reducer counter prefix");
        else check(f.alternate_candidate[0xC0]==1,"nonoverlapping redirected candidate did not receive real reduced point");
    }
}
void baseline_history_preparation_defaults() {
    const auto finish_early=[](Fixture& f){f.candidate[0x1D]=1;f.candidate[0x1E]=1;f.cell(0x424B1C9Cu)=1;};
    {
        Fixture f;PreparationBackend backend(f);finish_early(f);bool saw_state=false,saw_alias=false;
        backend.on_engine=[&] {
            auto& context=*backend.context;
            bool outside=false,crossing=false;
            try{(void)context.caller_stack.bind_bytes(context.outgoing_token-1,1);}catch(const fc::UnsupportedPointWorkerPath&){outside=true;}
            try{(void)context.caller_stack.bind_bytes(context.outgoing_token+4,8);}catch(const fc::UnsupportedPointWorkerPath&){crossing=true;}
            check(outside&&crossing&&context.caller_stack.bind_bytes(context.outgoing_token+8,0).empty()&&f.caller_abi_reads==0,
                "active caller-window extent checks consumed ABI inputs or exposed crossing bytes");
            check(backend.get(Fixture::frame_base-8u)==bits(1)&&backend.get(Fixture::frame_base-4u)==0xA5A5A501u,
                "child EBP arguments were copied shadows instead of actual outgoing cells");
            backend.put(context.outgoing_token,0x12345678u);
            store(context.parent_data,0x1C8,0x87654321u);
            saw_alias=word(context.caller_stack.bind_bytes(context.outgoing_token,8),0)==0x12345678u&&word(context.parent_data,0x1C8)==0x87654321u;
        };
        backend.on_process=[&] {
            saw_state=backend.get(PreparationBackend::prepare_stack+0xC4)==bits(1);
            check(backend.get(PreparationBackend::prepare_stack+0xF0)==0x7FC01234u&&
                backend.get(PreparationBackend::prepare_stack+0xF4)==0xA1B2C300u,
                "child own F0/F4 seeds were replaced with worker arguments or zero padding");
        };
        f.run_baseline();
        check(backend.providers==1&&backend.lookups==2&&backend.process_indexes==1&&backend.engines==1&&backend.trig==6,
            ("worker default skipped real history/test/state/processor calculations: "+std::to_string(backend.providers)+","+
                std::to_string(backend.lookups)+","+std::to_string(backend.process_indexes)+","+std::to_string(backend.engines)+","+std::to_string(backend.trig)).c_str());
        check(saw_state&&saw_alias&&backend.copies==std::vector<std::array<U,3>>{{Fixture::entry+0x78C0,Fixture::entry+0xC0,48}},
            "real default lost held time, live aliases or actual matrix copy");
        check(f.get(Fixture::entry+0xB4)==0&&f.get(Fixture::entry+0x78C0+0x2C)==bits(-4),
            "real prepare/processor failed native completion or analytic vertical correction");
        check(f.operand_cells==std::vector<U>({0x41400188u,0x413F3DDEu})&&
            backend.extra_operands==std::vector<U>{0x41B664BCu},
            "worker default lost same operand provider or actual state interface binding");
        check(std::find(f.events.begin(),f.events.end(),"prepare-entry")==f.events.end()&&f.post_preparation_receivers.size()==3,
            "baseline default called raw preparation effect or skipped following native calls");
    }
    {
        Fixture f;PreparationBackend backend(f);backend.missing_inputs=true;bool caught=false;
        try{f.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
        check(caught&&backend.providers==1&&backend.lookups==0&&backend.copies.empty()&&f.operand_cells.empty(),
            "missing default preparation binding fell back or invoked actual child calls");
        check(backend.prefix==std::array<U,4>{Fixture::candidate_address,bits(1),0xA5A5A501u,0xFFFFFFFFu}&&
            f.post_preparation_receivers.empty()&&f.disposals.empty(),
            "missing preparation binding lost caller stores/MOVSD prefix or guessed continuation");
    }
    {
        Fixture f;PreparationBackend backend(f);backend.missing_child=true;bool caught=false;
        try{f.run_baseline();}catch(const Failure&){caught=true;}
        check(caught&&backend.lookups==0&&f.operand_cells.empty()&&
            f.get(PreparationBackend::prepare_stack+0xF4)==0xA1B2C300u&&f.get(Fixture::entry+0xB4)==0xFFFFFFFFu,
            "missing child seed failed before native low-byte clear or fabricated zero seed");
    }
    {
        Fixture f;PreparationBackend backend(f);f.missing_operand=0x41400188u;bool caught=false;
        try{f.run_baseline();}catch(const Failure&){caught=true;}
        check(caught&&f.operand_cells==std::vector<U>{0x41400188u}&&backend.lookups==0&&backend.copies.empty()&&
            f.get(Fixture::entry+0xB4)==0xFFFFFFFFu&&f.post_preparation_receivers.empty(),
            "default child missing interface operand silently selected raw entry test or later preparation");
    }
    {
        Fixture f;PreparationBackend backend(f);backend.fail_trig=true;bool caught=false;
        try{f.run_baseline();}catch(const Failure&){caught=true;}
        check(caught&&backend.process_indexes==1&&backend.trig==1&&backend.copies.size()==1&&
            f.get(Fixture::entry+0x78C0+0x2C)==bits(10)&&f.get(Fixture::entry+0xB4)==0xFFFFFFFFu&&
            f.post_preparation_receivers.empty(),"real nested CRT failure lost matrix/caller prefix or invented completed processing");
    }
    {
        Fixture f;PreparationBackend backend(f);std::array<U,3> partial{};bool caught=false;
        backend.on_engine=[&] {
            backend.put(backend.context->outgoing_token+4,0xDEADBEEFu);
            store(backend.context->parent_data,0x1CC,0xCAFEBABEu);
            partial={word(backend.context->caller_stack.bind_bytes(backend.context->outgoing_token,8),4),word(backend.context->parent_data,0x1CC),
                backend.get(PreparationBackend::prepare_stack+0xC4)};
            throw Failure{};
        };
        try{f.run_baseline();}catch(const Failure&){caught=true;}
        check(caught&&partial==std::array<U,3>{0xDEADBEEFu,0xCAFEBABEu,bits(1)}&&
            backend.process_indexes==0&&backend.copies.empty()&&f.post_preparation_receivers.empty(),
            "actual state call throw lost live argument/frame mutations or continued worker setup");
    }
    {
        Fixture f;PreparationBackend backend(f);f.cell(0x424B1C9Cu)=1;
        backend.on_process=[&] {
            store(backend.context->parent_data,0xC,0x1200000u);
            f.candidate[0x1D]=1;f.candidate[0x1E]=0;
            f.alternate_candidate[0x1D]=0;f.alternate_candidate[0x1E]=1;
            store(f.alternate_candidate,0x134,0xABCDEF01u);
        };
        f.hook=[&](const std::string& event){if(event=="prepare-final"){
            store(f.candidate,0xE0,0);store(f.candidate,0xDC,7);
            store(f.alternate_candidate,0xE0,0);store(f.alternate_candidate,0xDC,9);
        }};
        f.run_baseline();
        check(f.post_preparation_receivers==std::vector<const fc::CandidateResultRecord*>({&f.candidate,&f.candidate,&f.candidate})&&
            word(f.candidate,0x134)==7&&word(f.alternate_candidate,0x134)==0xABCDEF01u,
            "real child frameC mutation redirected cached native EDI postcalls/134 too early");
        check(std::find(f.events.begin(),f.events.end(),"byte-global:"+std::to_string(0x424B1C9Cu))!=f.events.end()&&
            std::find(f.events.begin(),f.events.end(),"redirected-candidate")!=f.events.end()&&f.scalar_calls==0&&f.trace_calls==0,
            "cached1D versus fresh post-reference1E decisions lost actual candidate timing");
    }
    {
        Fixture f;f.recovered_preparation=true;const U aliased_entry=Fixture::frame_base+0xCu-0xB4u;
        store(f.candidate,4,aliased_entry);std::array<U,4> prefix{};bool caught=false;
        f.preparation_inputs=[&](fc::PointWorkerEntryPreparationContext value)->fc::PointWorkerEntryPreparationInputs {
            prefix={word(value.parent_data,0xC),value.candidate_token,word(value.candidate,4),word(value.caller_stack.bind_bytes(value.outgoing_token,8),4)};
            throw Failure{};
        };
        try{f.run_baseline();}catch(const Failure&){caught=true;}
        check(caught&&prefix==std::array<U,4>{0xFFFFFFFFu,Fixture::candidate_address,aliased_entry,0xA5A5A501u}&&
            std::find(f.events.begin(),f.events.end(),"redirected-candidate")==f.events.end(),
            "entry B4 alias replaced captured native EDI before entry/context acquisition");
    }
    {
        Fixture f;f.recovered_preparation=true;f.put(0x424F4AE8u,0);bool caught=false;
        try{f.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
        check(caught&&f.operand_cells.empty()&&f.post_preparation_receivers.empty()&&
            std::find(f.events.begin(),f.events.end(),"frame-binding")==f.events.end(),
            "unreachable baseline preparation acquired unused frame or runtime bindings");
    }
}

void baseline_current_stack_reader_alias() {
    for(U mode:{0u,1u,2u}) {
        Fixture f;PreparationBackend backend(f);f.closed_reader=true;
        const U entry=Fixture::frame_base-8u;store(f.candidate,4,entry);
        f.candidate[0x1D]=1;f.candidate[0x1E]=1;f.cell(0x424B1C9Cu)=1;
        f.cell(Fixture::profile+0x5EC)=1;f.put(0x424F4B18u,99);
        f.add(0x1900000u,4);f.put(0x1900000u,0x1910000u);f.put(0x42508430u,0x1900000u);
        backend.integer_result=1;
        backend.on_integer=[&] {
            auto& context=*backend.context;
            check(word(context.caller_stack.bind_bytes(entry,8),0)==bits(1)&&
                word(context.caller_stack.bind_bytes(entry,8),4)==0xA5A5A501u&&f.caller_abi_reads==0,
                "active actual preparation asked later ABI binding or lost full MOVSD pair");
            store(context.parent_data,0xA8,0x20); // entryB0 enables real large-reader cache.
            store(context.parent_data,0x44,1);store(context.parent_data,0x40,0);
            store(context.parent_data,0x68,0);store(context.parent_data,0x6C,0);store(context.parent_data,0x70,0);
            context.parent_data[0x9D]=1;
        };
        store(f.caller_abi_bytes,0,0x414A5D1Au);store(f.caller_abi_bytes,4,Fixture::reference_address);
        f.caller_abi_present=mode!=1;f.caller_abi_short=mode==2;
        std::array<U,3> prefix{};
        f.abi_observer=[&](U token,U count) {
            check(token>=entry&&token<entry+8&&count==1&&f.post_preparation_receivers.size()==2,
                "current ABI data was acquired outside actual5D15 reader consumption");
            prefix={word(backend.context->parent_data,0x50),word(f.candidate,0xDC),word(backend.context->parent_data,0xAC)};
        };
        f.hook=[&](const std::string& event){if(event=="prepare-first") {
            const auto before=f.caller_abi_reads;
            check(backend.context->caller_stack.bind_bytes(entry+8,0).empty()&&f.caller_abi_reads==before,
                "post-return zero-extent request consumed actual ABI bytes");
        }};
        bool caught=false;
        try{f.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
        check(backend.providers==1&&backend.lookups==0&&backend.copies.empty()&&backend.process_indexes==0,
            "closed alias fixture skipped real suppressed preparation or consumed unused deeper state");
        check(f.reader_collections==1&&prefix==std::array<U,3>{4,0,0xFFFFFFFFu},
            "closed reader ABI failure lost actual reason/cache/caller prefix");
        if(mode==0) {
            check(!caught&&f.caller_abi_reads==8&&word(f.candidate,0xDC)==2&&word(f.candidate,0x134)==2,
                "actual ABI entry words did not feed real cached-reader/geometric result");
            check(f.reader_atan_arguments==std::array<double,2>{static_cast<double>(std::bit_cast<float>(Fixture::reference_address)),
                static_cast<double>(std::bit_cast<float>(0x414A5D1Au))},
                "real closed reader used stale time/option instead of actual return-EIP/reference bytes");
            check(f.post_preparation_receivers.size()==3&&backend.extra_operands.empty()&&f.operand_cells.empty(),
                "closed alias success skipped native continuation or fabricated unused runtime bindings");
        } else {
            check(caught&&f.caller_abi_reads==1&&f.post_preparation_receivers.size()==2&&f.disposals.empty()&&
                f.reader_atan_arguments==std::array<double,2>{0,0},
                "missing/wrong-extent current ABI binding fell back to saved arguments or continued computation");
        }
    }
}

void baseline_worker_trace_operands() {
    Fixture lazy;store(lazy.candidate,0x58,0);lazy.run_baseline();
    check(lazy.operand_cells.empty()&&lazy.trace_calls==0,
        "baseline worker acquired unreachable trace operands");

    Fixture first;configure_prepass(first);bool saw_guard=false,saw_spill=false;
    first.operand_observer=[&](U cell){if(cell==0x414A6B12u){
        check(first.retained_bindings!=nullptr,"worker did not retain actual nested probe bindings");
        const auto local=first.retained_bindings->vector_binding(Fixture::frame_base+0x158);
        saw_guard=word(local,0)==0x20;
    }};
    first.hook=[&](const std::string& event){if(event=="trace"&&!first.inside_recovered_probe){
        const auto local=first.retained_bindings->vector_binding(Fixture::frame_base+0x158);
        saw_spill=word(local,0)==first.trace_operands[1];
    }};
    first.run_baseline();
    check(first.operand_cells==std::vector<U>({0x414B418Du,0x414A6B12u})&&
        first.trace_calls==2&&first.probe_scratch_calls==1&&first.candidate[0xC0]==1,
        "baseline worker/default probe did not use both actual lazy trace operands");
    check(saw_guard&&saw_spill,"baseline worker lost the retained guard or native local158 operand store");
    constexpr std::array<U,18> padding{12,13,14,15,28,29,30,31,44,45,46,47,60,61,62,63,70,71};
    for(U offset:padding)check(first.helper_ray[offset]==0x9B,
        "baseline nested probe changed actual incoming Ray padding");

    Fixture missing;configure_prepass(missing);missing.missing_operand=0x414A6B12u;bool caught=false,missing_guard=false;
    missing.operand_observer=[&](U cell){if(cell==0x414A6B12u)
        missing_guard=word(missing.retained_bindings->vector_binding(Fixture::frame_base+0x158),0)==0x20;};
    try{missing.run_baseline();}catch(const Failure&){caught=true;}
    check(caught&&missing.operand_cells==std::vector<U>({0x414B418Du,0x414A6B12u})&&
        missing_guard&&missing.trace_calls==1&&missing.scalar_calls==0&&missing.disposals.empty()&&
        missing.get(Fixture::entry+0xB4)==0xFFFFFFFFu,
        "missing worker operand fabricated raw fallback or discarded prior nested trace effects");

    Fixture bad;configure_prepass(bad);bad.hook=[&](const std::string& event){
        if(event=="trace"&&bad.inside_recovered_probe)bad.put(Fixture::peb+0xA8,0x21);
    };caught=false;
    try{bad.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&bad.operand_cells==std::vector<U>{0x414B418Du}&&bad.trace_calls==1,
        "failed worker PEB guard consumed its later operand or lost nested trace prefix");

    Fixture failed_trace;configure_prepass(failed_trace);bool reached_trace=false;
    failed_trace.hook=[&](const std::string& event){if(event=="trace"&&!failed_trace.inside_recovered_probe){
        reached_trace=true;
        auto local=failed_trace.retained_bindings->vector_binding(Fixture::frame_base+0x158);
        check(word(local,0)==failed_trace.trace_operands[1],"failing trace did not observe published runtime receiver");
        store(local,0,0xCAFEBABEu);failed_trace.candidate[0xC0]=0x5A;throw Failure{};
    }};caught=false;
    try{failed_trace.run_baseline();}catch(const Failure&){caught=true;}
    check(reached_trace&&caught&&failed_trace.trace_calls==2&&failed_trace.scalar_calls==0&&
        failed_trace.candidate[0xC0]==0x5A&&failed_trace.disposals.empty(),
        "baseline outer trace failure discarded actual writes or invented continuation/cleanup");

    Fixture movement;configure_movement(movement,true);movement.run_baseline();
    check(movement.operand_cells==std::vector<U>{0x414A7D78u}&&movement.trace_calls==1&&
        movement.adjust_option!=0xFFFFFFFFu,
        "baseline movement trace consumed wrong operand or skipped actual adjustment");
    Fixture failed_movement;configure_movement(failed_movement,true);
    failed_movement.missing_operand=0x414A7D78u;caught=false;
    try{failed_movement.run_baseline();}catch(const Failure&){caught=true;}
    check(caught&&failed_movement.operand_cells==std::vector<U>{0x414A7D78u}&&
        failed_movement.trace_calls==0&&failed_movement.adjust_option==0xFFFFFFFFu,
        "missing movement trace operand called engine or invented adjustment");

    Fixture movement_guard;configure_movement(movement_guard,true);movement_guard.put(Fixture::peb+0xA8,0x21);caught=false;
    try{movement_guard.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&movement_guard.operand_cells.empty()&&movement_guard.trace_calls==0&&
        movement_guard.adjust_option==0xFFFFFFFFu,"failed movement PEB guard demanded later runtime operand");

    Fixture combined;configure_prepass(combined);configure_movement(combined,true);
    bool movement_guard_seen=false,movement_store_seen=false;
    combined.operand_observer=[&](U cell){if(cell==0x414A7D78u)
        movement_guard_seen=word(combined.retained_bindings->vector_binding(Fixture::frame_base+0x80),0)==0x20;};
    combined.hook=[&](const std::string& event){if(event=="trace"&&combined.expected_trace_receiver==combined.trace_operands[2])
        movement_store_seen=word(combined.retained_bindings->vector_binding(Fixture::frame_base+0x80),0)==combined.trace_operands[2];};
    combined.run_baseline();
    check(combined.operand_cells==std::vector<U>({0x414B418Du,0x414A6B12u,0x414A7D78u})&&
        combined.trace_calls==3&&movement_guard_seen&&movement_store_seen,
        "combined baseline worker/default probe lost native local80 publication or actual receiver order");

    Fixture missing_scratch;configure_prepass(missing_scratch);missing_scratch.missing_probe_scratch=true;
    const auto seed=missing_scratch.helper_ray;caught=false;
    try{missing_scratch.run_baseline();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&missing_scratch.operand_cells.empty()&&missing_scratch.trace_calls==0&&
        missing_scratch.helper_ray==seed,"missing baseline probe seed demanded a later operand or fabricated storage");
}

void recovered_probe_connected_paths() {
    Fixture f;configure_prepass(f);f.recovered_probe=true;f.run();
    check(f.probe_calls==1&&f.probe_scratch_calls==1&&f.trace_calls==2&&f.candidate[0xC0]==1,
        "worker did not call the real seeded probe before its separate trace/calculator/reducer chain");
    check(word(f.helper_ray,8)==bits(4)&&word(f.helper_ray,0x28)==bits(-4)&&
        word(f.helper_ray,0x38)==bits(4)&&f.helper_ray[0x44]==0&&f.helper_ray[0x45]==1,
        "connected helper lost native fixed-height hull or raw ray flags");
    constexpr std::array<U,18> padding{12,13,14,15,28,29,30,31,44,45,46,47,60,61,62,63,70,71};
    for(U offset:padding)check(f.helper_ray[offset]==0x9B,
        "default worker probe invented padding instead of consuming its separate seed");
    check(std::count(f.sites.begin(),f.sites.end(),fc::PointWorkerCalculatorSite::ReferencePrepass)==1&&
        word(f.candidate,0xF0)==50,"real probe did not connect through reference prepass and worker summary");

    Fixture reused;configure_prepass(reused);reused.recovered_probe=true;reused.trace_fraction=bits(.5f);
    reused.hook=[&](const std::string& e){if(e=="trace"&&!reused.inside_recovered_probe&&reused.trace_calls==2){
        reused.trace_fraction=bits(1);reused.helper_ray[0xC]=0x4D;
    }};reused.run();
    check(reused.probe_calls==2&&reused.probe_scratch_calls==2&&reused.trace_calls==4&&
        reused.helper_ray[0xC]==0x4D,"per-invocation probe scratch lost explicitly supplied reuse or ordinal");

    Fixture missing;configure_prepass(missing);missing.recovered_probe=true;missing.missing_probe_scratch=true;
    const auto incoming=missing.helper_ray;bool caught=false;
    try{missing.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&missing.probe_scratch_calls==1&&missing.trace_calls==0&&missing.helper_ray==incoming&&
        missing.get(Fixture::entry+0xB4)==0xFFFFFFFFu,
        "missing separate probe seed fabricated zeros, traced, or rolled back prior worker stores");

    Fixture binding;configure_prepass(binding);binding.recovered_probe=true;
    binding.hook=[&](const std::string& e){if(e=="probe")store(binding.retained_probe_fields,0,0xBAD);};
    caught=false;try{binding.run();}catch(const fc::UnsupportedPointWorkerPath&){caught=true;}
    check(caught&&binding.probe_scratch_calls==1&&binding.trace_calls==0&&
        word(binding.helper_ray,0)==0&&word(binding.helper_ray,0x10)==0&&
        word(binding.helper_ray,0x14)==0x9B9B9B9Bu&&binding.helper_ray[0x45]==0x9B,
        "default probe ignored live pointer cells or lost exact lazy-binding write prefix");

    Fixture failed;configure_prepass(failed);failed.recovered_probe=true;
    failed.hook=[&](const std::string& e){if(e=="trace"&&failed.inside_recovered_probe)throw Failure{};};
    caught=false;try{failed.run();}catch(const Failure&){caught=true;}
    check(caught&&failed.probe_scratch_calls==1&&failed.trace_calls==1&&failed.scalar_calls==0&&
        failed.disposals.empty()&&failed.helper_ray[0x44]==0&&word(failed.retained_trace,0x2C)==bits(1),
        "real probe trace failure swallowed earlier helper/output writes or invented worker continuation");
}
}
int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");
    check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
    full_center_pipeline();row_order_and_failure_prefix();prepass_centroid_and_live_storage();
    native_gates_dispatch_and_lazy_reads();explicit_domains_and_prefixes();
    movement_rays_and_history_modes();
    general_centroid_and_quantity_extremes();
    qualified_group_stop_and_fresh_kind();
    redirected_inputs_and_live_native_cells();readiness_epoch_snapshot();
    final_native_spill_regressions();recovered_probe_connected_paths();baseline_worker_trace_operands();baseline_history_preparation_defaults();baseline_current_stack_reader_alias();
    std::cout<<"point worker: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"point worker failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
