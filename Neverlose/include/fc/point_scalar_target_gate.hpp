#pragma once

#include "fc/point_scalar_context.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

// Typed equivalent of the eight native stack DWORDs, not an x86 ABI structure.
// The final four DWORDs are copied by value. Pointer inputs may be null on paths
// that never dereference them; active pointer reads require valid stable xyz.
struct PointScalarTargetGateInputs {
    const PointScalarBits3* saved_origin{};
    const PointScalarBits3* end{};
    std::uint32_t accumulated_bits{};
    std::uint32_t retained_bits{};
    PointScalarBits3 target_point{};
    std::uint32_t option{}; // Low byte chooses the path; upper bytes are retained.
};

class UnsupportedPointScalarTargetGatePath final : public std::runtime_error {
public:
    UnsupportedPointScalarTargetGatePath();
};

class PointScalarTargetGateEffects {
public:
    virtual ~PointScalarTargetGateEffects() = default;
    virtual std::uint32_t attenuation_base_bits(PointScalarToken object) = 0; // Object+110.
    // Inputs are separately widened binary32 values. Return the exact narrowed
    // binary32 bits of historical pow's ST0/FSTP DWORD, not an arbitrary double
    // result with an added narrowing step. No default CRT backend is supplied.
    virtual std::uint32_t pow_to_binary32(double base, double exponent) = 0;
};

// Complete ordinary 413724B0 gate. Returns native Boolean AL only. Explicit
// context writes affect +20; other context bytes remain live inputs. Pow may
// mutate the shared context: +20 is read after it returns, then multiplied C*P.
// Earlier backend mutations survive exceptions; no restoration is fabricated.
// RSQRTPS and its full four-lane refinement/mask run inline, including raw option
// bits in upper lanes. CPU approximation bits are those of the executing x86
// SSE2 CPU. Compile strict FP without reassociation; nearest/even, masked FP
// exceptions and gradual underflow are required. Native FP flags/exceptions,
// faults, unwinding, CRT exceptional parity and game bindings remain outside.
// Used null vector pointers throw an explicit unsupported-path exception; native
// access-violation behavior is not substituted for a successful gate result.
bool apply_point_scalar_target_gate(PointScalarContext& context,
    const PointScalarTargetGateInputs& inputs, PointScalarTargetGateEffects& effects);

} // namespace fc
