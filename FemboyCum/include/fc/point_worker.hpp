#pragma once

#include "fc/point_calculator.hpp"
#include "fc/point_construction.hpp"
#include "fc/point_scalar_transform.hpp"
#include "fc/candidate_feedback.hpp"
#include "fc/point_worker_probe.hpp"
#include "fc/candidate_entry_collection.hpp"
#include <array>
#include <cstdint>
#include <span>

namespace fc {

class UnsupportedPointWorkerPath final : public std::runtime_error {
public:
    explicit UnsupportedPointWorkerPath(const char* reason);
};

// Required incoming native data-local bytes. This is authored storage, not a
// host stack or an executable native frame. Saved-register/SEH cells208+ are
// outside the calculation. A zero-filled fixture is an explicit supplied input,
// not a recovered initialization rule. Source overlays actual data stores.
using PointWorkerIncomingScratch = std::array<std::uint8_t, 0x208>;
using PointWorkerRayView = std::span<const std::uint8_t, 0x48>;
using PointWorkerTraceView = std::span<std::uint8_t, 0x54>;
using PointWorkerVectorView = std::span<std::uint8_t, 12>;

enum class PointWorkerCalculatorSite { ReferencePrepass, GeneratedPoint, Centroid };

struct PointWorkerIntegerResult {
    std::uint32_t eax;
    std::uint32_t edx; //Required actual post-call bits, including high24.
};

// Actual incoming scratch for each nested4149C740 invocation. Its stack frame
// is separate from the worker's data frame and may reuse earlier native storage.
// Supply actual replay/acquired values; no zero or independent-call default is
// provided. A provider can retain/reuse backing state according to its evidence.
// The returned object remains valid throughout that invocation. Missing input
// must raise an explicit unsupported exception rather than fabricate a seed.
class PointWorkerCalculatorScratch {
public:
    virtual ~PointWorkerCalculatorScratch() = default;
    virtual const PointCalculatorIncomingScratch& incoming(
        PointWorkerCalculatorSite site, std::uint32_t invocation_ordinal) = 0;
};

// Direct real components used by the worker. Input/effect adapters supply actual
// dependencies of those components; they do not replace generators, geometry,
// calculator or reducer algorithms with successful callbacks.
struct PointWorkerComponents {
    PointScalarTransformEffects& factor;
    PointConstructionEffects& construction;
    PointCalculatorEffects& calculator;
    CandidateFeedbackEffects& feedback;
    CandidateResultProfile& reducer_profile;
    PointWorkerCalculatorScratch& calculator_scratch;
};

// Live pointer cells supplied to414B3FC0. Pointees are acquired by the helper
// only at consumption. The ordinal identifies this separate helper invocation
// for caller-supplied Ray scratch, including its18 retained padding bytes.
struct PointWorkerProbeContext {
    PointWorkerProbeContextView pointer_fields;
    PointWorkerProbeBindings& bindings;
    std::uint32_t invocation_ordinal;
};

class CandidateEntryStateEffects;

// Checked access to the caller's negative8-byte stack window. During the
// preparation call these are the fully written MOVSD arguments. After it
// returns, CALL/unknown callee control bytes may replace them: the binding
// requires actual current ABI bytes instead of returning saved arguments.
// Views must be reacquired after the call phase changes. This accessor itself
// remains valid only during the containing Worker invocation.
// Crossing/outside requests fail; an in-window zero extent reads no ABI input.
class PointWorkerCallerStackBindings {
public:
    virtual ~PointWorkerCallerStackBindings() = default;
    virtual std::span<std::uint8_t> bind_bytes(PointScalarToken token,
        std::uint32_t count) = 0;
};

// Required live address projection for the actual414A5CFD call. The outgoing
//8 bytes are fully written by its native MOVSD; token=parent_stack-8. Candidate
// references/tokens denote the captured current object and the original object
// (which may be the same). No fresh binding or host-address truncation is used.
struct PointWorkerEntryPreparationContext {
    PointScalarToken parent_stack;
    std::span<std::uint8_t, 0x208> parent_data;
    PointScalarToken outgoing_token;
    PointWorkerCallerStackBindings& caller_stack;
    PointScalarToken candidate_token;
    CandidateResultRecord& candidate;
    PointScalarToken original_candidate_token;
    CandidateResultRecord& original_candidate;
};

// Pure required input binding. Storage and actual runtime copy/backends must
// resolve the context's tokens to those exact live bytes for this invocation,
// plus actual seeded child frames. For aligned parent S, preparation has
// stack_base=S-0x130 and frame_pointer=S-0x10; BP+8/+C are the same outgoing
// S-8/S-4 bytes, not an independent argument shadow. Storage/backends reacquire
// this window through caller_stack instead of retaining its active-call span.
// Child F0/F4/BC bytes are independent
// of the caller's two DWORDs. Missing consumed inputs raise at use; no zero
// seeds, independent shadow frame or whole preparation result is supplied.
struct PointWorkerEntryPreparationInputs {
    CandidateCollectionCallFrame frame;
    CandidateStorageEffects& storage;
    CandidateHistoryEffects& history;
    CandidateEntryStateEffects& state;
};

class PointWorkerEffects : public PointWorkerProbeTraceEffects {
public:
    virtual ~PointWorkerEffects() = default;
    // Actual global/property acquisition. Global arguments are the original
    // fixed addresses, not host pointers. Undefined/uninitialized inputs raise
    // unsupported. Reads preserve calculation inputs and FP controls; actual
    // named calls below can mutate valid shared inputs or throw.
    virtual std::uint32_t global_word(std::uint32_t address) = 0;
    virtual std::uint8_t global_byte(std::uint32_t address) = 0;
    virtual std::uint32_t thread_epoch() = 0;
    // Raw FS30 result, or the successful wrapper hook's actual fake-page result
    // for a baseline invocation. Remaining PEB guards are retained.
    virtual PointScalarToken process_environment() = 0;
    // Pure required x86 address bindings for native address-valued local stores.
    // The frame binding is consistent for this invocation. These are supplied
    // replay inputs, not host-pointer truncation or native calculation calls.
    virtual PointScalarToken candidate_token(const CandidateResultRecord& candidate) = 0;
    virtual PointScalarToken frame_token() = 0;
    virtual PointScalarToken reference_token(std::span<const std::uint8_t> reference_xyz) = 0;
    // Pure safe input bindings for valid redirected x86 tokens. Known original
    // frame/candidate ranges are resolved directly. A missing alternate binding
    // raises unsupported only when consumed. Returned storage remains live for
    // the invocation. No policy result or synthetic pointee is supplied here.
    virtual CandidateResultRecord& redirected_candidate(PointScalarToken) {
        throw UnsupportedPointWorkerPath("missing redirected worker candidate binding");
    }
    virtual PointWorkerVectorView redirected_vector(PointScalarToken) {
        throw UnsupportedPointWorkerPath("missing redirected worker vector binding");
    }
    virtual PointWorkerTraceView redirected_trace(PointScalarToken) {
        throw UnsupportedPointWorkerPath("missing redirected worker trace binding");
    }
    virtual std::span<std::uint8_t, 4> redirected_counter(PointScalarToken) {
        throw UnsupportedPointWorkerPath("missing redirected worker counter binding");
    }
    virtual std::span<std::uint8_t, 0x1C> redirected_accumulator(PointScalarToken) {
        throw UnsupportedPointWorkerPath("missing redirected worker accumulator binding");
    }
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual PointScalarBits2 read_pair(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(PointScalarToken object, std::uint32_t offset) = 0;
    virtual void write_word(PointScalarToken object, std::uint32_t offset,
        std::uint32_t value) = 0;

    virtual void prepare_entry_413f3ac0(PointScalarToken entry,
        std::uint32_t timing_bits, std::uint32_t option_word) = 0;
    // Explicit baseline actual-callee route. The default acquires required
    // inputs and invokes real history preparation/state/processing using the
    // same operand provider. It never falls back to the raw effect above.
    virtual PointWorkerEntryPreparationInputs entry_preparation_inputs_413f3ac0(
        PointWorkerEntryPreparationContext context);
    // Pure lazy binding for actual current negative-window ABI bytes after
    // preparation returns. Return/control/prologue values are required data,
    // not guessed or simulated. A missing consumed binding fails explicitly.
    virtual std::span<std::uint8_t> current_caller_stack_bytes(PointScalarToken token,
        std::uint32_t count);
    virtual void prepare_entry_baseline_413f3ac0(PointScalarToken entry,
        std::uint32_t timing_bits, std::uint32_t option_word,
        PointWorkerEntryPreparationContext context, WrapperInstructionOperands& operands);
    virtual void prepare_candidate_4148bcf0(CandidateResultRecord& candidate) = 0;
    virtual void prepare_candidate_4149dfe0(CandidateResultRecord& candidate) = 0;
    virtual void prepare_candidate_41478530(CandidateResultRecord& candidate,
        std::uint32_t raw_timing) = 0;
    // Actual four-argument call after the literal decoded local format strings.
    // Buffer views are mutable because the unproved callee must retain its
    // actual bounded write contract. No guessed property offset is supplied.
    virtual void format_41bc0660(std::span<std::uint8_t> first,
        std::span<std::uint8_t> second, std::span<std::uint8_t> third,
        std::span<std::uint8_t> fourth) = 0;
    virtual void construct_filter_41b7fca0(
        std::span<std::uint8_t, 0x10> storage, PointScalarToken actor,
        std::uint32_t mode, std::uint32_t zero) = 0; //Observed mode8,zero0; EAX unused.
    virtual void probe_414b3fc0(PointWorkerProbeContext context,
        PointWorkerVectorView start, PointWorkerVectorView end,
        std::uint32_t option);
    // Baseline nested calls use the real recovered probe with the same required
    // operand provider. An override represents this actual named callee and
    // must preserve its operative contract, including prior writes on failure.
    virtual void probe_baseline_414b3fc0(PointWorkerProbeContext context,
        PointWorkerVectorView start, PointWorkerVectorView end,
        std::uint32_t option, WrapperInstructionOperands& operands);
    // Mandatory mutable working storage for the default recovered probe.
    // This is a separate helper frame; it cannot be inferred from the worker
    // scratch or from zero padding. Reuse must reflect actual acquired seeds.
    virtual ProbeRayBytes& probe_ray_scratch(std::uint32_t invocation_ordinal) {
        (void)invocation_ordinal;
        throw UnsupportedPointWorkerPath("missing nested worker-probe Ray scratch");
    }
    virtual void trace_virtual14(PointScalarToken trace_object,
        PointWorkerRayView ray, std::uint32_t mask, PointScalarToken filter,
        PointWorkerTraceView output) override = 0;

    virtual PointScalarToken object_413130e0(PointScalarToken property_object) = 0;
    virtual PointScalarToken object_41b70940(PointScalarToken actor) = 0;
    virtual PointScalarToken object_41b70930(PointScalarToken actor) = 0;
    virtual void prepare_candidate_4148ec00(CandidateResultRecord& candidate) = 0;
    virtual bool condition_414f2240() = 0;
    // Both actual volatile outputs are explicit: the first caller changes only
    // DL with SETNE before storing the entire EDX DWORD in its live frame.
    virtual PointWorkerIntegerResult integer_virtual34(PointScalarToken convar) = 0;
    virtual std::uint32_t index_virtual28(PointScalarToken actor) = 0;
    virtual PointScalarToken context_41343b20(std::uint32_t index) = 0;
    virtual void adjust_reference_41473980(CandidateResultRecord& candidate,
        std::span<const std::uint8_t> reference_xyz,
        PointWorkerVectorView adjusted_reference, PointWorkerVectorView direction,
        std::uint32_t option) = 0;
    // Historical ST0 returns after the worker's observed FSTP DWORD narrowing.
    virtual std::uint32_t policy_4139cbe0_return_bits(PointScalarToken object,
        std::uint32_t identifier, PointScalarToken parameters, std::uint32_t zero) = 0;
    virtual std::uint32_t prescreen_4148c720_return_bits(
        CandidateResultRecord& candidate, std::uint32_t kind) = 0;
    virtual std::uint32_t prescreen_414793d0_return_bits(
        CandidateResultRecord& candidate, std::uint32_t kind) = 0;
    virtual bool condition_41b8ad90() = 0;
    virtual std::int32_t history_413341e0(std::uint32_t delta, std::uint32_t index) = 0;
    virtual PointScalarToken history_4135f0e0(PointScalarToken context,
        std::uint32_t index) = 0;
};

// Full supported ordinary414A5530. Actual inline setup, gates, probing, row
// selection, generator dispatch, option0/1 point calculation, reduction,
// spatial ranking/centroid and summaries remain source. The required incoming
// frame is copied once to source-owned byte storage; traceA0..F3 and centroid
// pointA0..EF use actual shared subviews, including retained point27/localC7.
// Named effects receive those live views, so intermediate stores and throws
// never depend on delayed copies or std::array type-punning.
//
// The proof's TLS/cache/pointer/profile/index/allocation/PEB-sum domains remain
// explicit unsupported boundaries. External real helper bodies, engine/native
// pointer ABI, allocation faults/SEH and complete FP-status/NaN-payload parity
// are not invented. SSE2 nearest/even, masked exceptions, gradual underflow and
// strict compilation are required; host reciprocal estimates execute directly.
// Valid token bindings must identify the supplied live storage consistently.
// Connected calculator/reducer point and candidate storage remain separate;
// overlap is diagnosed at their candidate consumption, preserving prior reducer
// writes. Address comparisons validate host storage only, never create x86 tokens.
void calculate_candidate_worker_ordinary(CandidateResultRecord& candidate,
    std::span<const std::uint8_t> reference_xyz, std::uint32_t raw_timing,
    const PointWorkerIncomingScratch& incoming, PointWorkerComponents components,
    PointWorkerEffects& effects);

// Source-bound successful October22 wrapper counterpart. Trace operands
//414A6B12/414A7D78 are acquired lazily at their surviving MOVs and published to
// native locals158/80. The retained PEB guards use effective hook inputs. The
// nested probe receives this same operand provider through its real default
// implementation. Other component/effect dependencies remain explicit; this
// does not assert complete gameplay or native engine acceptance.
void calculate_candidate_worker_baseline_ordinary(CandidateResultRecord& candidate,
    std::span<const std::uint8_t> reference_xyz, std::uint32_t raw_timing,
    const PointWorkerIncomingScratch& incoming, PointWorkerComponents components,
    PointWorkerEffects& effects, WrapperInstructionOperands& operands);

} // namespace fc
