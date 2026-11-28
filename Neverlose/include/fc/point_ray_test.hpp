#pragma once

#include "fc/point_scalar_context.hpp"
#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace fc {

struct PointRayInput {
    PointScalarBits3 start{};
    PointScalarBits3 delta{};
};

// Raw observed matrix/min/max/radius descriptor, not a native class declaration.
// Matrix3x4 occupies0..2F; two three-float vectors30/3C; radius48. DWORD4C unused.
using PointRayPrimitive = std::array<std::uint8_t, 0x50>;
using PointRayResult = std::array<std::uint8_t, 0x18>;
using PointRayThresholds = std::array<std::uint32_t, 11>;

// Observed output DWORD0/byte4 of4149F0B0. Both are caller-initialized inputs;
// a miss or tiny-radius return can retain either cell. Native padding is unused.
struct PointCapsuleResult {
    std::uint32_t fraction_bits;
    std::uint8_t inside;
};

// The same complete493-instruction capsule arithmetic used by point ray tests,
// exposed for actual point construction. Writes fraction conditionally and sets
// inside to1 only on the selected short-delta path; zero fraction elsewhere can
// retain this byte. Preserves caller seeds, native lane/order
// and short-delta quirks. Inputs and output are distinct valid storage; FP and
// estimate/status limits are those documented for test_point_ray_ordinary.
void calculate_point_capsule_fraction_ordinary(PointCapsuleResult& output,
    const PointScalarBits3& start, const PointScalarBits3& delta,
    const std::array<std::uint32_t, 6>& endpoints, std::uint32_t radius_bits);

// Decoded immutable fields of one native0x40-byte entry. Metadata is the DWORD
// at its referenced object's+4, not an inferred hitgroup/priority meaning.
struct PointRayEntry {
    std::uint32_t primitive_index{};
    std::uint32_t metadata_value{};
    std::int32_t category{};
};

class UnsupportedPointRayPath final : public std::runtime_error {
public:
    explicit UnsupportedPointRayPath(const char* reason);
};

// Complete selected ordinary414F62C0 calculation, including its actual primitive
// and capsule geometry. Immutable inputs/result must be distinct and valid, with
// no concurrent writes. Input decoding/acquisition and native pointer ABI are not
// supplied. Accessed primitive/threshold/category indices outside their observed
// valid storage raise UnsupportedPointRayPath, retaining earlier output writes.
// Native early returns before such accesses still apply to arbitrary raw values.
//
// Result initialization belongs to the caller. Only DWORD0/4 and float14 may be
// written. False may retain accepted index/metadata/fraction writes. Each private
// category fraction changes before the incumbent comparison on selected paths.
// Scale origin/scalar and the eleven threshold words are explicit native args.
// FP: x86 SSE2 nearest/even, masked exceptions, gradual underflow, strict compile
// without reassociation/contraction. Host RSQRT estimates execute directly; full
// cross-CPU estimate identity, status/NaN-payload and native unwind are unproved.
bool test_point_ray_ordinary(const PointRayInput& ray,
    std::span<const PointRayEntry> entries, std::span<const PointRayPrimitive> primitives,
    PointRayResult& result, const PointScalarBits3& scale_origin, std::uint32_t scale_bits,
    const PointRayThresholds& thresholds, std::uint32_t mode);

} // namespace fc
