#pragma once

#include "fc/point_scalar_context.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <span>
#include <stdexcept>

namespace fc {

using ProbeRayBytes = std::array<std::uint8_t, 0x48>;
using PointWorkerProbeContextView = std::span<std::uint8_t, 0x10>;
using PointWorkerProbeVectorView = std::span<std::uint8_t, 12>;
using PointWorkerProbeTraceView = std::span<std::uint8_t, 0x54>;
using PointWorkerProbeRayView = std::span<const std::uint8_t, 0x48>;

class UnsupportedPointWorkerProbePath final : public std::runtime_error {
public:
    explicit UnsupportedPointWorkerProbePath(const char* reason);
};

// Pure input projections, acquired at their actual native reads. Bindings keep
// inputs/FP controls unchanged, preserve valid aliases and raise unsupported at
// an absent consumed pointee. Only XY of a bound vector is read by this helper.
class PointWorkerProbeBindings {
public:
    virtual ~PointWorkerProbeBindings() = default;
    virtual PointWorkerProbeVectorView vector_binding(PointScalarToken token) = 0;
    virtual PointWorkerProbeTraceView trace_binding(PointScalarToken token) = 0;
    virtual PointScalarToken process_environment() = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
};

class PointWorkerProbeTraceEffects {
public:
    virtual ~PointWorkerProbeTraceEffects() = default;
    // The actual EngineTraceClient004 virtual+14 call. The raw reference passes
    // captured token53267404; baseline calls pass the actual wrapper operand.
    // No interface discovery or native pointer adapter is performed here.
    virtual void trace_virtual14(PointScalarToken receiver, PointWorkerProbeRayView ray,
        std::uint32_t mask, PointScalarToken filter, PointWorkerProbeTraceView output) = 0;
};

// Complete supported ordinary414B3FC0. Context contains live x86 tokens at
// 0/4 lower/upper,8 filter,C output. Only the option's low byte is tested.
// Actual ray construction, SSE arithmetic and unordered decisions remain here.
// Context0/4 are lazy on the hull path;8/C follow the PEB gate; returnedC is
// freshly read after trace and is not dereferenced or normalized.
//
// ray is mandatory initialized caller/replay scratch for this separate helper
// invocation. Source overlays54 bytes and retains18 incoming padding bytes:
// C..F,1C..1F,2C..2F,3C..3F,46..47. It is mutable working storage; prior writes
// survive binding/trace exceptions. Valid byte aliases among supplied views
// retain native read/store order. No zero-padding or independent-call default
// is inferred. The actual trace owns all output writes.
//
// Supported ordinary PEB sum is0x20 (32 decimal). Native cookie-valid path is pinned; cookie
// corruption, private native stack-address ABI, faults/SEH/unwind, live physics
// bindings and full FP-status/NaN-payload parity remain outside this projection.
// SSE2 nearest/even, masked exceptions, gradual underflow and strict build apply.
std::uint32_t probe_point_worker_ordinary(PointWorkerProbeContextView context,
    std::span<const std::uint8_t, 12> start, std::span<const std::uint8_t, 12> end,
    std::uint32_t option, ProbeRayBytes& ray, PointWorkerProbeBindings& bindings,
    PointWorkerProbeTraceEffects& effects);

// Successful October22 wrapper setup replaces the operand at414B418D with
// EngineTraceClient004 and NOPs its following fold. The operand is acquired at
// the surviving MOV after the retained PEB guard, before context8/C reads.
// Bindings supply the actual effective fake-page load. All Ray construction,
// lazy storage, alias behavior and return policy share the raw implementation.
std::uint32_t probe_point_worker_baseline_ordinary(PointWorkerProbeContextView context,
    std::span<const std::uint8_t, 12> start, std::span<const std::uint8_t, 12> end,
    std::uint32_t option, ProbeRayBytes& ray, PointWorkerProbeBindings& bindings,
    PointWorkerProbeTraceEffects& effects, WrapperInstructionOperands& operands);

} // namespace fc
