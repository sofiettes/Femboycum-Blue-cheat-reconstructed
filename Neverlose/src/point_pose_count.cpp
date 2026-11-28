#include "fc/point_pose_count.hpp"

#include <bit>
#include <cstddef>
#include <emmintrin.h>

namespace fc {
namespace {
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
bool scale_consumes_origin(std::uint32_t scale_bits) noexcept {
    const auto scalar = [](std::uint32_t value) {
        return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
    };
    const auto scale = scalar(scale_bits);
    return (_mm_movemask_ps(_mm_cmpgt_ss(scalar(0x3F7FFFFEu), scale)) & 1) != 0 ||
        (_mm_movemask_ps(_mm_cmpgt_ss(scale, scalar(0x3F800001u))) & 1) != 0;
}
}

UnsupportedPointPoseCountPath::UnsupportedPointPoseCountPath(const char* reason)
    : std::runtime_error(reason) {}

std::int32_t count_point_poses_ordinary(const CandidatePointResult& point,
    const CandidateResultRecord& candidate, const PointRayInput& ray,
    PointPoseCountEffects& effects) {
    return count_point_poses_ordinary(CandidatePointConstView{point}, candidate, ray, effects);
}

std::int32_t count_point_poses_ordinary(CandidatePointConstView point,
    const CandidateResultRecord& candidate, const PointRayInput& ray,
    PointPoseCountEffects& effects) {
    const auto flags = effects.entry_flags(word(candidate, 4));
    if ((flags & 0x20u) == 0 || (flags & 0x100u) != 0 || word(candidate, 0xE0) == 1)
        return std::bit_cast<std::int32_t>(word(candidate, 0xD8));

    const auto scale = effects.scale_bits(word(candidate, 0));
    const auto count = word(candidate, 0xD8);
    const auto origin_token = word(candidate, 4);
    const auto index = word(candidate, 0x4C);
    if (index >= 65) throw UnsupportedPointPoseCountPath("unsupported native candidate index");
    if (std::bit_cast<std::int32_t>(count) <= 0) return 1;

    std::uint32_t total = 1;
    for (std::uint32_t pose = 0; pose != count; ++pose) {
        if (pose == word(candidate, 0xDC)) continue;
        PointRayResult result{};
        result[0x16] = 0x80;
        result[0x17] = 0x3F;
        const auto mode = word(point, 0x1C);
        PointRayThresholds thresholds;
        for (std::size_t cell = 0; cell < thresholds.size(); ++cell)
            thresholds[cell] = word(candidate, 0x20 + cell * 4);
        // This zero value is ignored by native geometry when scaling does not
        // read origin. It is not an inferred native origin or fallback input.
        PointScalarBits3 origin{};
        if (scale_consumes_origin(scale)) origin = effects.scale_origin(origin_token);
        const auto entries = effects.ray_entries(index);
        const auto primitives = effects.pose_primitives(candidate, pose);
        total += static_cast<std::uint32_t>(test_point_ray_ordinary(ray, entries,
            primitives, result, origin, scale, thresholds, mode));
    }
    return std::bit_cast<std::int32_t>(total);
}

} // namespace fc
