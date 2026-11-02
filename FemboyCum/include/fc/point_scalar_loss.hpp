#pragma once

#include "fc/point_scalar_context.hpp"
#include <cstdint>
#include <optional>
#include <stdexcept>

namespace fc {

enum class PointScalarLossEnvironment {
    InitialMaterialConvar, ExitContentsFallback, ExitSurfaceLookup, ExitMaterialConvar,
};

// Selected trace fields, not a native class/ABI. Endpoint is explicitly zeroed
// by this caller. Surface index has no native caller initialization: absence
// denotes unproved incoming bits. Unrelated trace ABI bytes are not projected.
struct PointScalarLossExitTrace {
    PointScalarBits3 endpoint{};
    std::optional<std::int16_t> surface_index;
};

struct PointScalarLossExitRequest {
    PointScalarBits3 start{}; // Context+50.
    PointScalarBits3 direction{}; // Context+38.
    std::uint32_t bound_bits{}; // MINSS(90, derived bound).
};

class UnsupportedPointScalarLossPath final : public std::runtime_error {
public:
    UnsupportedPointScalarLossPath();
};

// Every method is a selected native read/call boundary, with no default backend.
// Effects may mutate the shared context and surface/convar data; reads are kept
// at their observed positions. Surface tokens denote valid caller-owned objects.
class PointScalarLossEffects {
public:
    virtual ~PointScalarLossEffects() = default;
    virtual std::uint32_t penetration_bits(PointScalarToken weapon) = 0; // Weapon+100.
    virtual std::uint16_t surface_material(PointScalarToken surface) = 0; // +60.
    virtual std::uint32_t surface_modifier_bits(PointScalarToken surface) = 0; // +58.
    virtual bool actor_matches(PointScalarToken actor, PointScalarToken traced_entity) = 0; // 41B70A30.
    virtual bool environment_matches(PointScalarLossEnvironment stage) = 0;
    virtual std::uint32_t material_convar_bits() = 0; // Historical virtual+30 ST0 narrowed to float.
    virtual PointScalarToken secondary_convar() = 0; // 42500A1C; zero rejects.
    virtual std::uint32_t secondary_convar_bits(PointScalarToken convar) = 0;
    // Native 413715B0. False may retain or mutate output; do not clear it or
    // manufacture a surface index on failure. Context/replay mutation is external.
    virtual bool find_exit(PointScalarContext& context, const PointScalarLossExitRequest& request,
                           PointScalarLossExitTrace& output) = 0;
    virtual std::uint32_t point_contents(const PointScalarBits3& point,
        std::uint32_t mask, PointScalarToken entity) = 0; // Vtable+0, entity=0.
    virtual PointScalarToken exit_surface(std::int32_t signed_index) = 0; // Vtable+14; zero rejects.
};

// Complete supported ordinary 41371D00 policy. Initial surface is the explicit
// native stack argument. Optional seed supplies only the otherwise uninitialized
// exit-index bits; a backend may establish them through find_exit. Consuming an
// unknown index raises UnsupportedPointScalarLossPath instead of inventing zero.
// No other uninitialized local trace cell is read by this caller projection.
//
// Returns native AL as bool. Context+20 is stored before a final ordered<1 or
// unordered rejection. Success then writes context+2C/+30/+34 and decrements
// context+10 modulo32. Other effects/partial writes survive thrown dependencies.
// No invented restoration, native unwind, TLS/opaque fallback or game ABI.
// Supported FP controls: x86 SSE2, nearest/even, masked exceptions, gradual
// underflow. SSE operand/rounding order and unordered choices are preserved;
// full FP-status/NaN-payload parity is not claimed. Compile without reassociation.
bool apply_point_scalar_loss_ordinary(PointScalarContext& context,
    PointScalarToken initial_surface, PointScalarLossEffects& effects,
    std::optional<std::int16_t> initial_exit_surface_index = std::nullopt);

} // namespace fc
