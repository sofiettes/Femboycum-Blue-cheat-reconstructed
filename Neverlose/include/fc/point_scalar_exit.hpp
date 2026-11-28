#pragma once

#include "fc/point_scalar_context.hpp"
#include <span>
#include <stdexcept>

namespace fc {

using PointScalarExitTrace = std::array<std::uint8_t, 0x54>;
using PointScalarVectorView = std::span<const std::uint8_t, 12>;

enum class PointScalarExitEnvironment { StepContents, FallbackEntity };
enum class PointScalarExitFilter { Context, Constructed, IgnoreEntity };

struct PointScalarExitTraceRequest {
    PointScalarBits3 start{};
    PointScalarBits3 end{};
    std::uint32_t mask{};
    PointScalarExitFilter filter_kind{};
    PointScalarToken filter_token{};
    PointScalarToken ignored_entity{};
};

class UnsupportedPointScalarExitPath final : public std::runtime_error {
public:
    UnsupportedPointScalarExitPath();
};

class PointScalarExitEffects {
public:
    virtual ~PointScalarExitEffects() = default;
    virtual bool environment_matches(PointScalarExitEnvironment stage) = 0;
    // Historical trace object's virtual+0: point, mask, trailing zero.
    virtual std::uint32_t point_contents(const PointScalarBits3& point, std::uint32_t mask) = 0;
    // Native 0x41B7FCA0 with {context actor,0,0}. Effects own per-call filter
    // storage. IgnoreEntity requests also project the observed vtable override
    // and ignored-entity word before the trace, without asserting a game ABI.
    virtual PointScalarToken construct_filter(PointScalarToken actor) = 0;
    virtual void trace(PointScalarContext& context, const PointScalarExitTraceRequest& request,
                       PointScalarExitTrace& output) = 0;
    virtual PointScalarToken entity_at_zero() = 0;
    // Native virtual class query followed by separate lazy DWORD reads at0/7.
    virtual PointScalarToken class_name(PointScalarToken entity) = 0;
    virtual std::uint32_t class_word(PointScalarToken name, std::size_t offset) = 0;
    virtual std::uint8_t entity_check(PointScalarToken entity) = 0;
};

// Complete selected ordinary body of 0x413715B0. Start/direction views remain
// live: they may alias context fields and be changed by supplied effects.
// Output is caller-supplied raw trace storage; no whole-buffer zeroing occurs.
// A false return can preserve all incoming bytes, or retain earlier trace writes.
// The trace backend must supply every observed output cell on its executed path.
// Output must not overlap the context/input vectors. Tokens require matching
// valid external objects; pointer acquisition and the trace/filter ABI are not
// implemented here. Effects must return normally or throw, retain FP controls,
// and keep referenced storage valid. Throws retain prior writes.
// FP domain: SSE2 binary32 nearest/even, masked exceptions, FTZ/DAZ clear,
// strict compilation. CVTTSS2SI, unordered branches and exact operation order
// are preserved; full native status/NaN-payload/unwind parity is not claimed.
bool find_point_scalar_exit_ordinary(PointScalarContext& context,
    PointScalarVectorView start, PointScalarVectorView direction,
    PointScalarExitTrace& output, std::uint32_t bound_bits,
    PointScalarExitEffects& effects);

} // namespace fc
