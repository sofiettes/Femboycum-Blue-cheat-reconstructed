#include "fc/point_worker_probe.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using F = __m128;
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
void put(ProbeRayBytes& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
F scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
template<class Storage>
F pair(const Storage& bytes) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(word(bytes, 0)),
        std::bit_cast<std::int32_t>(word(bytes, 4)), 0, 0));
}
std::uint32_t low(F value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
void put_pair(ProbeRayBytes& bytes, std::size_t offset, F value) noexcept {
    put(bytes, offset, low(value));
    put(bytes, offset + 4, low(_mm_shuffle_ps(value, value, 0x55)));
}
bool equal_or_unordered(F a, F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0;
}
bool below_or_unordered(__m128d a, __m128d b) noexcept {
    return (_mm_movemask_pd(_mm_or_pd(_mm_cmplt_sd(a, b), _mm_cmpunord_sd(a, b))) & 1) != 0;
}
F half_pair(bool negative = false) noexcept {
    const auto bits = negative ? 0xBF000000u : 0x3F000000u;
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(bits),
        std::bit_cast<std::int32_t>(bits), 0, 0));
}
} // namespace

UnsupportedPointWorkerProbePath::UnsupportedPointWorkerProbePath(const char* reason)
    : std::runtime_error(reason) {}

namespace {
std::uint32_t probe(PointWorkerProbeContextView context,
    std::span<const std::uint8_t, 12> start, std::span<const std::uint8_t, 12> end,
    std::uint32_t option, ProbeRayBytes& ray, PointWorkerProbeBindings& bindings,
    PointWorkerProbeTraceEffects& effects, WrapperInstructionOperands* operands) {
    const auto zero = _mm_setzero_ps();
    put_pair(ray, 0, zero); put(ray, 8, 0);
    put(ray, 0x10, 0);
    put_pair(ray, 0x20, zero); put(ray, 0x28, 0);

    auto delta_z = scalar(word(end, 8));
    auto start_z = scalar(word(start, 8));
    delta_z = _mm_sub_ss(delta_z, start_z);
    auto start_xy = pair(start);
    auto delta_xy = _mm_sub_ps(pair(end), start_xy);
    const auto xy_squared = _mm_mul_ps(delta_xy, delta_xy);
    auto squared = _mm_add_ss(_mm_mul_ss(delta_z, delta_z), xy_squared);
    squared = _mm_add_ss(_mm_shuffle_ps(xy_squared, xy_squared, 0x55), squared);
    const auto swept = static_cast<std::uint8_t>(!equal_or_unordered(squared, zero));
    put(ray, 0x38, 0);

    F offset_xy = zero, offset_z = zero, extent_z = zero;
    std::uint8_t is_ray = 1;
    if (static_cast<std::uint8_t>(option) != 0) {
        const auto lower_token = word(context, 0);
        const auto upper_token = word(context, 4);
        const auto upper = pair(bindings.vector_binding(upper_token));
        const auto lower = pair(bindings.vector_binding(lower_token));
        put_pair(ray, 0x10, delta_xy); put(ray, 0x18, low(delta_z));
        put(ray, 0x40, 0); ray[0x45] = swept;
        const auto half = half_pair();
        auto extents = _mm_sub_ps(upper, lower);
        extents = _mm_mul_ps(extents, half);
        put_pair(ray, 0x30, extents);
        const auto extents_squared = _mm_mul_ps(extents, extents);
        auto extent_sum = _mm_add_ss(_mm_shuffle_ps(extents_squared, extents_squared, 0x55), scalar(0x41800000u));
        extent_sum = _mm_add_ss(extent_sum, extents_squared);
        const auto widened = _mm_cvtss_sd(_mm_setzero_pd(), extent_sum);
        is_ray = static_cast<std::uint8_t>(below_or_unordered(widened,
            _mm_set_sd(std::bit_cast<double>(std::uint64_t{0x3EB0C6F7A0B5ED8Dull}))));
        const auto sum = _mm_add_ps(lower, upper);
        const auto center = _mm_mul_ps(half, sum);
        extent_z = scalar(0x40800000u);
        start_z = _mm_add_ss(start_z, extent_z);
        start_xy = _mm_add_ps(start_xy, center);
        offset_xy = _mm_mul_ps(sum, half_pair(true));
        offset_z = scalar(0xC0800000u);
    } else {
        put_pair(ray, 0x10, delta_xy); put(ray, 0x18, low(delta_z));
        ray[0x45] = swept;
        put_pair(ray, 0x30, zero); put(ray, 0x40, 0);
    }
    put(ray, 0x38, low(extent_z)); ray[0x44] = is_ray;
    put_pair(ray, 0, start_xy); put(ray, 8, low(start_z));
    put_pair(ray, 0x20, offset_xy); put(ray, 0x28, low(offset_z));

    const auto environment = bindings.process_environment();
    auto sum = bindings.read_word(environment, 0xA8);
    sum += bindings.read_word(environment, 0xA4);
    sum += bindings.read_word(environment, 0xB8);
    sum += bindings.read_word(environment, 0xBC);
    sum += bindings.read_word(environment, 0x64);
    if (sum != 0x20u)
        throw UnsupportedPointWorkerProbePath("worker probe enters an unsupported environment branch");
    const auto receiver = operands ? operands->instruction_operand_word(0x414B418Du) : 0x53267404u;
    const auto filter = word(context, 8);
    const auto output = word(context, 0xC);
    effects.trace_virtual14(receiver, ray, 0x0201400Bu, filter, bindings.trace_binding(output));
    return word(context, 0xC);
}

} // namespace

std::uint32_t probe_point_worker_ordinary(PointWorkerProbeContextView context,
    std::span<const std::uint8_t, 12> start, std::span<const std::uint8_t, 12> end,
    std::uint32_t option, ProbeRayBytes& ray, PointWorkerProbeBindings& bindings,
    PointWorkerProbeTraceEffects& effects) {
    return probe(context,start,end,option,ray,bindings,effects,nullptr);
}

std::uint32_t probe_point_worker_baseline_ordinary(PointWorkerProbeContextView context,
    std::span<const std::uint8_t, 12> start, std::span<const std::uint8_t, 12> end,
    std::uint32_t option, ProbeRayBytes& ray, PointWorkerProbeBindings& bindings,
    PointWorkerProbeTraceEffects& effects, WrapperInstructionOperands& operands) {
    return probe(context,start,end,option,ray,bindings,effects,&operands);
}

} // namespace fc
