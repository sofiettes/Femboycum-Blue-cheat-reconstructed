#pragma once

#include "fc/point_scalar_context.hpp"
#include <array>
#include <cstdint>
#include <stdexcept>

namespace fc {

using PointScalarBits2 = std::array<std::uint32_t, 2>;
using PointScalarTarget = std::array<std::uint32_t, 4>;
using PointScalarTraceBytes = std::array<std::uint8_t, 0x54>;

enum class PointScalarEnvironment { SurfaceLookup, ActorTrace };

struct PointScalarActorRay {
    PointScalarBits3 start{};
    PointScalarBits3 delta{};
    PointScalarBits3 start_offset{};
    PointScalarBits3 extents{};
    std::uint32_t transform_token{};
    std::uint8_t is_ray{1};
    std::uint8_t swept{};
};

class UnsupportedPointScalarPath final : public std::runtime_error {
public:
    explicit UnsupportedPointScalarPath(const char* reason);
};

// Explicit native dependencies. Tokens/offsets denote caller-owned valid x86
// objects; no pointer discovery, game ABI, native class or backend is provided.
// Invalid pointers/offsets, uninitialized TLS/property paths and incomplete trace
// results must raise UnsupportedPointScalarPath at the affected access. Bounds
// offset0 enters the native initializer and is explicitly unsupported below.
class PointScalarEffects {
public:
    virtual ~PointScalarEffects() = default;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual PointScalarBits2 read_pair(PointScalarToken object, std::uint32_t offset) = 0;
    // 4136FFA0/4136F1D0: start is context+2C, output is context+44..97.
    // end denotes the actual mutable local argument, separate from cached SSE
    // copies used by the alternate branch. These methods may update context.
    virtual void trace_primary(PointScalarContext& context, PointScalarBits3& end,
                               std::uint32_t mask, PointScalarToken filter) = 0;
    virtual void trace_without_target(PointScalarContext& context, PointScalarBits3& end,
                                      std::uint32_t mask, PointScalarToken filter) = 0;
    virtual std::int32_t entity_index(PointScalarToken entity) = 0; // Object+8/vtable+28.
    virtual std::int32_t maximum_entity_index() = 0;
    // 413724B0; actual pointer arguments can alter the saved local vectors.
    virtual bool target_gate(PointScalarContext& context, PointScalarBits3& saved_origin,
                             PointScalarBits3& end, std::uint32_t accumulated_bits,
                             std::uint32_t remaining_range_bits,
                             const PointScalarTarget& target) = 0;
    // Historical CRT ST0 result after its caller's FSTP binary32, not a double
    // result that would introduce an unproved intermediate rounding step.
    virtual std::uint32_t pow_return_bits(double base, double exponent) = 0;
    virtual bool environment_matches(PointScalarEnvironment stage) = 0;
    virtual PointScalarToken surface_data(std::int32_t signed_index) = 0;
    virtual bool apply_loss(PointScalarContext& context, PointScalarToken surface) = 0;
    virtual std::uint32_t bounds_offset() = 0; // Initialized425006E8.
    virtual std::uint32_t origin_offset() = 0; // Initialized424F4B24.
    // Only observed fields are projected, without engine layout/padding claims.
    // All0x54 returned trace bytes must be initialized before normal return.
    virtual PointScalarTraceBytes trace_actor(const PointScalarActorRay& ray,
                                              std::uint32_t mask,
                                              PointScalarToken entity) = 0;
    virtual std::uint32_t factor_return_bits(PointScalarToken actor, std::uint32_t kind,
                                            std::uint32_t scalar_c_bits) = 0;
    virtual std::uint32_t adjust_return_bits(PointScalarToken actor, std::uint32_t product_bits,
                                            std::uint32_t scalar_b_bits,
                                            std::uint32_t kind) = 0;
};

// Full supported ordinary outer policy of4136DF20, including alternate actor
// center/segment tracing and optional factor/adjustment. Actual named callees
// remain explicit effects. Returns binary32 bits subsequently loaded into ST0
// by the native return. -1 is an ordinary failure; unsupported is not a miss.
// Context storage and local target data are distinct, valid and unsynchronized;
// effects normally return and preserve FP controls. Earlier context writes stay
// if an effect throws; native unwind/SEH cleanup is not invented.
//
// FP domain: SSE2 nearest/even, masked exceptions, gradual underflow, strict
// compilation without reassociation/contraction. RSQRTSS executes on the host;
// cross-CPU estimate identity, all FP flags and NaN payload parity are unproved.
std::uint32_t calculate_point_scalar_ordinary(PointScalarContext& context,
    PointScalarToken filter, const PointScalarTarget& target, PointScalarEffects& effects);

} // namespace fc
