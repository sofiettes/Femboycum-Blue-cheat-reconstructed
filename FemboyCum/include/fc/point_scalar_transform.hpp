#pragma once

#include "fc/point_scalar_context.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

enum class PointScalarFactorConvar { CtBody, TBody, CtHead, THead };

class UnsupportedPointScalarTransformPath final : public std::runtime_error {
public:
    UnsupportedPointScalarTransformPath();
};

// Ordinary initialized-property/TLS domain only. Tokens denote valid caller-owned
// objects; no game ABI, pointer acquisition or defaults are supplied. Accessors
// must throw UnsupportedPointScalarTransformPath for invalid/uninitialized
// property or array accesses, including zero resource helmet/armor offsets.
// Entity-index words preserve the native raw address-arithmetic input: there is
// no invented index clamp or same-index snapshot across separate virtual calls.
class PointScalarTransformEffects {
public:
    virtual ~PointScalarTransformEffects() = default;
    virtual PointScalarToken non_head_guard_convar() = 0; // 42500A10; nullable.
    virtual std::uint32_t guard_integer_value(PointScalarToken convar) = 0; // Virtual+34.
    virtual std::uint32_t team_value(PointScalarToken actor) = 0; // m_iTeamNum.
    virtual bool environment_matches(PointScalarFactorConvar slot) = 0; // PEB sum20.
    // Named virtual+30 ST0 result after historical FSTP DWORD narrowing.
    virtual std::uint32_t factor_convar_bits(PointScalarFactorConvar slot) = 0;
    virtual std::uint8_t heavy_armor_byte(PointScalarToken actor) = 0;
    virtual std::uint8_t helmet_byte(PointScalarToken actor) = 0;
    virtual std::uint32_t local_armor_value(PointScalarToken actor) = 0; // Signed m_ArmorValue.
    virtual std::uint8_t network_state_byte(PointScalarToken actor) = 0; // (actor+8)/virtual+24 AL.
    virtual PointScalarToken resource_object() = 0; // Ordinary41B6C670; nullable.
    virtual std::uint32_t entity_index(PointScalarToken actor) = 0; // (actor+8)/virtual+28.
    virtual std::uint8_t resource_helmet_byte(PointScalarToken resource, std::uint32_t index) = 0;
    virtual std::uint32_t resource_armor_value(PointScalarToken resource, std::uint32_t index) = 0;
};

// Native4136CC20 predicate, including separate lazy resource/index/property reads.
bool point_scalar_armor_applies_ordinary(PointScalarToken actor, std::uint32_t kind,
    PointScalarTransformEffects& effects);

// Native41370710,41370D00 and41371CA0 respectively. Return the binary32 bits
// observed after the native helper's FLD32 and its caller's FSTP32. Finite values
// keep their binary32 bits; signaling NaNs are explicitly quieted. No invented
// intermediate double rounding or additional wrapper arithmetic is introduced.
// The wrapper's product is factor*input; the outer scalar's separate direct-hit
// product has its own opposite operand order and should keep its existing hook.
//
// FP domain: x86 SSE2 and x87 nearest/even, masked exceptions, FTZ/DAZ clear,
// strict compilation. Native FPU flags/traps, all NaN payload corner cases,
// faults, opaque/TLS initialization and unwind parity remain outside this model.
// Effects normally return or throw; prior external mutations survive exceptions.
std::uint32_t calculate_point_scalar_factor_ordinary(PointScalarToken actor,
    std::uint32_t kind, std::uint32_t scale_bits, PointScalarTransformEffects& effects);
std::uint32_t adjust_point_scalar_ordinary(PointScalarToken actor,
    std::uint32_t input_bits, std::uint32_t ratio_bits, std::uint32_t kind,
    PointScalarTransformEffects& effects);
std::uint32_t transform_point_scalar_ordinary(PointScalarToken actor,
    std::uint32_t input_bits, std::uint32_t ratio_bits, std::uint32_t scale_bits,
    std::uint32_t kind, PointScalarTransformEffects& effects);

} // namespace fc
