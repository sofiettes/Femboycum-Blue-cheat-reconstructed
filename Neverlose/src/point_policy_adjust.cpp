#include "fc/point_policy_adjust.hpp"

#include <bit>
#include <cstddef>
#include <emmintrin.h>

namespace fc {
namespace {
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw UnsupportedPointPolicyAdjustPath("point-policy input DWORD is unavailable");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
template<class Storage>
void store(Storage& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}
__m128 scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
__m128 pair(const PointScalarBits2& value) noexcept {
    return _mm_castsi128_ps(_mm_set_epi32(0, 0,
        std::bit_cast<std::int32_t>(value[1]), std::bit_cast<std::int32_t>(value[0])));
}
__m128 pair(const PointScalarBits3& value) noexcept { return pair(PointScalarBits2{value[0], value[1]}); }
std::uint32_t low(__m128 value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
bool above(__m128 left, __m128 right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
bool ordered_unequal(__m128 left, __m128 right) noexcept {
    return (_mm_movemask_ps(_mm_and_ps(_mm_cmpord_ss(left, right),
        _mm_cmpneq_ss(left, right))) & 1) != 0;
}
template<class State>
CandidateResultRecord& candidate(State& state) {
    if (!state.candidate) throw UnsupportedPointPolicyAdjustPath("point-policy candidate pointer is null");
    return *state.candidate;
}
template<class Point>
void increment(Point& point) { store(point, 0x28, word(point, 0x28) + 1u); }

template<class State>
bool test_bank(State& state, PointPolicyAdjustEffects& effects,
               std::uint32_t bank) {
    auto& descriptor_owner = candidate(state);
    const auto descriptor = 0x13Cu + bank * 12u;
    if (word(descriptor_owner, descriptor) == word(descriptor_owner, descriptor + 4)) return true;
    store(state.result, 0x14, 0x3F800000u);
    const auto mode = word(state.point, 0x1C);
    auto& threshold_owner = candidate(state);
    const auto scale = state.scale_bits;
    PointRayThresholds thresholds;
    for (std::size_t i = 0; i < thresholds.size(); ++i)
        thresholds[i] = word(threshold_owner, 0x20 + i * 4);
    const auto entries = effects.ray_entries(state.saved_candidate_index);
    const auto primitives = effects.policy_primitives(descriptor_owner, bank);
    return test_point_ray_ordinary({state.ray.start, state.ray.delta}, entries,
        primitives, state.result, state.scale_origin, scale, thresholds, mode);
}

struct Basis { __m128 at68, at78, at88; };
Basis basis(const PointScalarBits3& direction) noexcept {
    const auto xy = pair(direction);
    const auto zero = _mm_setzero_ps();
    const auto eq = _mm_cmpeq_ps(xy, zero);
    if ((_mm_movemask_ps(eq) & 3) == 3) {
        return {_mm_castsi128_ps(_mm_set_epi32(0, 0, std::bit_cast<std::int32_t>(0xBF800000u),
                    std::bit_cast<std::int32_t>(direction[2] ^ 0x80000000u))), zero, zero};
    }
    const auto squared = _mm_mul_ps(xy, xy);
    const auto neg = _mm_xor_ps(_mm_set1_ps(-0.0f), xy);
    auto zneg = _mm_mul_ps(_mm_shuffle_ps(scalar(direction[2]), scalar(direction[2]), 0), neg);
    const auto zsq = _mm_mul_ps(zneg, zneg);
    const auto sum = _mm_add_ps(_mm_shuffle_ps(squared, squared, 0x55), squared);
    const auto sum_squared = _mm_mul_ps(sum, sum);
    const auto total = _mm_add_ps(_mm_add_ps(_mm_shuffle_ps(zsq, zsq, 0x55), zsq), sum_squared);
    auto norm = _mm_unpacklo_ps(sum, total);
    auto estimate = _mm_rsqrt_ps(norm);
    auto product = _mm_mul_ps(norm, estimate);
    const auto half = _mm_mul_ps(_mm_set1_ps(-0.5f), product);
    product = _mm_mul_ps(product, estimate);
    product = _mm_add_ps(product, _mm_set1_ps(-3.0f));
    product = _mm_mul_ps(product, half);
    norm = _mm_and_ps(norm, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    const auto valid = _mm_cmple_ps(_mm_castsi128_ps(_mm_set1_epi32(0x00800000)), norm);
    auto length = _mm_add_ps(_mm_and_ps(valid, product),
        _mm_castsi128_ps(_mm_set_epi32(0, 0, 0x34000000, 0x34000000)));
    estimate = _mm_rcp_ps(length);
    length = _mm_mul_ps(length, estimate);
    auto reciprocal = _mm_sub_ps(_mm_castsi128_ps(_mm_set_epi32(0, 0, 0x3F800000, 0x3F800000)), length);
    reciprocal = _mm_mul_ps(reciprocal, estimate);
    reciprocal = _mm_add_ps(reciprocal, estimate);
    const auto at68 = _mm_mul_ps(_mm_unpacklo_ps(zneg, neg), _mm_shuffle_ps(reciprocal, reciprocal, 0xE1));
    zneg = _mm_shuffle_ps(zneg, xy, 0x55);
    zneg = _mm_shuffle_ps(zneg, xy, 0x52);
    const auto at78 = _mm_mul_ps(zneg, reciprocal);
    const auto at88 = _mm_mul_ss(_mm_shuffle_ps(reciprocal, reciprocal, 0x55), sum);
    return {at68, at78, at88};
}

template<class State>
void sample_ray(State& state, PointPolicyAdjustEffects& effects,
                const Basis& axes, std::uint32_t index) {
    const auto source = effects.sample_object();
    const auto sample = pair(effects.sample_pair(index));
    const auto live_xy = pair(state.direction);
    auto xy = _mm_mul_ps(sample, axes.at78);
    xy = _mm_add_ps(xy, live_xy);
    xy = _mm_add_ps(xy, _mm_mul_ps(_mm_shuffle_ps(sample, sample, 0xE1), axes.at68));
    auto range = scalar(effects.read_word(source, 0x10C));
    auto z = _mm_mul_ss(_mm_shuffle_ps(sample, sample, 0x55), axes.at88);
    z = _mm_add_ss(z, scalar(state.direction[2]));
    z = _mm_mul_ss(z, range);
    range = _mm_shuffle_ps(range, range, 0);
    xy = _mm_mul_ps(range, xy);
    state.ray.delta = {low(xy), low(_mm_shuffle_ps(xy, xy, 0x55)), low(z)};
    const auto squared_xy = _mm_mul_ps(xy, xy);
    auto squared = _mm_add_ss(_mm_mul_ss(z, z), squared_xy);
    squared = _mm_add_ss(_mm_shuffle_ps(squared_xy, squared_xy, 0x55), squared);
    state.ray.swept = static_cast<std::uint8_t>(ordered_unequal(squared, _mm_setzero_ps()));
    state.ray.extents = {};
    state.ray.transform_token = 0;
    state.ray.is_ray = 1;
    state.ray.start_offset = {};
    // Native loads reference Z, then XY, before either start store.
    const auto reference_z = word(state.reference_xyz, 8);
    const auto reference_x = word(state.reference_xyz, 0);
    const auto reference_y = word(state.reference_xyz, 4);
    state.ray.start = {reference_x, reference_y, reference_z};
    store(state.result, 0x14, 0x3F800000u);
}
}

UnsupportedPointPolicyAdjustPath::UnsupportedPointPolicyAdjustPath(const char* reason)
    : std::runtime_error(reason) {}

template<class State>
void adjust_point_policy_impl(State state, PointPolicyAdjustEffects& effects) {
    const auto object = effects.adjustment_object();
    bool samples = false;
    if (ordered_unequal(_mm_setzero_ps(), scalar(effects.read_word(object, 0xE8)))) {
        const auto count = effects.control_count();
        bool kind_check = count && *count > 1;
        if (!kind_check) {
            const auto adjusted_time = _mm_add_ss(scalar(effects.read_word(object, 8)), scalar(0x3A83126Fu));
            const auto timing = effects.timing_object();
            const auto interval = scalar(effects.read_word(timing, 0x20));
            kind_check = above(adjusted_time, interval);
            if (!kind_check)
                samples = above(_mm_mul_ss(interval, scalar(0x3F000000u)), scalar(effects.read_word(timing, 0xC)));
        }
        if (!samples) samples = word(state.point, 0x1C) == 1;
    }
    if (!samples) {
        for (std::uint32_t bank = 0; bank != 4; ++bank)
            if (test_bank(state, effects, bank)) increment(state.point);
        return;
    }
    const auto axes = basis(state.direction);
    const auto required = word(candidate(state), 0x68);
    const auto limit = 32u - required;
    std::array<std::uint32_t, 4> successes{};
    std::uint32_t qualified = 0;
    for (std::uint32_t attempts = 0; attempts != 32; ++attempts) {
        bool possible = false;
        for (std::uint32_t bank = 0; bank != 4; ++bank)
            if ((qualified & (1u << bank)) == 0 &&
                std::bit_cast<std::int32_t>(attempts - successes[bank]) <= std::bit_cast<std::int32_t>(limit)) {
                possible = true;
                break;
            }
        if (!possible) return;
        sample_ray(state, effects, axes, attempts * 4u);
        for (std::uint32_t bank = 0; bank != 4; ++bank)
            if ((qualified & (1u << bank)) == 0 && test_bank(state, effects, bank)) ++successes[bank];
        for (std::uint32_t bank = 0; bank != 4; ++bank)
            if ((qualified & (1u << bank)) == 0 &&
                std::bit_cast<std::int32_t>(successes[bank]) >= std::bit_cast<std::int32_t>(required)) {
                qualified |= 1u << bank;
                increment(state.point);
            }
        if (qualified == 15) return;
    }
}

void adjust_point_policy_ordinary(PointPolicyAdjustState state, PointPolicyAdjustEffects& effects) {
    adjust_point_policy_impl(state, effects);
}

void adjust_point_policy_ordinary(PointPolicyAdjustViewState state, PointPolicyAdjustEffects& effects) {
    adjust_point_policy_impl(state, effects);
}

} // namespace fc
