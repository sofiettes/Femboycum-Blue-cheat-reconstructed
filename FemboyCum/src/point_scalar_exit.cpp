#include "fc/point_scalar_exit.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Scalar = __m128;
Scalar scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
std::uint32_t bits(Scalar value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
std::uint16_t half(const PointScalarExitTrace& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint16_t>(bytes[offset] | (static_cast<std::uint16_t>(bytes[offset + 1]) << 8));
}
void store(PointScalarExitTrace& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
PointScalarBits3 vector(PointScalarVectorView bytes) noexcept {
    return {word(bytes, 0), word(bytes, 4), word(bytes, 8)};
}
bool greater(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
PointScalarBits3 add(const PointScalarBits3& left, const PointScalarBits3& right) noexcept {
    return {bits(_mm_add_ss(scalar(left[0]), scalar(right[0]))),
            bits(_mm_add_ss(scalar(left[1]), scalar(right[1]))),
            bits(_mm_add_ss(scalar(left[2]), scalar(right[2])))};
}
bool known_class(PointScalarToken entity, PointScalarExitEffects& effects) {
    const auto name = effects.class_name(entity);
    const auto prefix = effects.class_word(name, 0);
    if (prefix == 0x73614243u) return effects.class_word(name, 7) == 0x79746974u;
    if (prefix == 0x65724243u) return effects.class_word(name, 7) == 0x53656C62u;
    return false;
}
bool accepted_entity(PointScalarToken entity, PointScalarExitEffects& effects) {
    return known_class(entity, effects) || effects.entity_check(entity) != 0;
}
void fallback_projection(PointScalarContext& context, PointScalarVectorView start,
                         PointScalarVectorView direction, PointScalarExitTrace& output) noexcept {
    // Native rereads the unscaled live vectors on this path, then the surface.
    const auto z = bits(_mm_add_ss(scalar(word(direction, 8)), scalar(word(start, 8))));
    const auto xy_start = vector(start);
    const auto xy_direction = vector(direction);
    store(output, 0x0C, bits(_mm_add_ss(scalar(xy_direction[0]), scalar(xy_start[0]))));
    store(output, 0x10, bits(_mm_add_ss(scalar(xy_direction[1]), scalar(xy_start[1]))));
    store(output, 0x14, z);
    output[0x40] = context[0x84];
    output[0x41] = context[0x85];
}
}

UnsupportedPointScalarExitPath::UnsupportedPointScalarExitPath()
    : std::runtime_error("original exit-finder environment gate enters an opaque path") {}

bool find_point_scalar_exit_ordinary(PointScalarContext& context,
    PointScalarVectorView start, PointScalarVectorView direction,
    PointScalarExitTrace& output, std::uint32_t bound_bits,
    PointScalarExitEffects& effects) {
    const auto direction_initial = vector(direction);
    const auto count = _mm_cvttss_si32(_mm_mul_ss(scalar(bound_bits), scalar(0x3E800000u)));
    auto point = vector(start);
    const std::uint32_t mask = 0x0600400Bu | (context[0x1B] == 0 ? 0x40000000u : 0u);
    if (count < 0) return false;
    PointScalarBits3 step{};
    for (std::size_t i = 0; i < 3; ++i)
        step[i] = bits(_mm_mul_ss(scalar(direction_initial[i]), scalar(0x40800000u)));
    std::uint32_t first_contents{};
    for (std::uint32_t index = 0; index <= static_cast<std::uint32_t>(count); ++index) {
        const auto previous_point = point;
        point = add(point, step);
        if (!effects.environment_matches(PointScalarExitEnvironment::StepContents))
            throw UnsupportedPointScalarExitPath{};
        const auto contents = effects.point_contents(point, mask);
        if (first_contents == 0) first_contents = contents;
        if ((contents & 0x0600400Bu) != 0 &&
            ((contents & 0x40000000u) == 0 || contents == first_contents)) continue;

        PointScalarExitTraceRequest request{point, previous_point, mask,
            PointScalarExitFilter::Context, 0, 0};
        if (context[0x1B] != 0) request.filter_token = word(context, 0xD4);
        else {
            request.filter_kind = PointScalarExitFilter::Constructed;
            request.filter_token = effects.construct_filter(word(context, 0));
        }
        effects.trace(context, request, output);
        if (output[0x37] != 0 && (half(output, 0x42) & 0x8000u) != 0) {
            const auto ignored = word(output, 0x4C);
            const auto filter = effects.construct_filter(word(context, 0));
            PointScalarExitTraceRequest secondary{point, vector(start), 0x0600400Bu,
                PointScalarExitFilter::IgnoreEntity, filter, ignored};
            effects.trace(context, secondary, output);
            if ((greater(scalar(0x3F800000u), scalar(word(output, 0x2C))) || output[0x36] != 0) &&
                output[0x37] == 0) return true;
            continue;
        }

        if ((greater(scalar(0x3F800000u), scalar(word(output, 0x2C))) || output[0x36] != 0) &&
            output[0x37] == 0) {
            const auto entry_flags = static_cast<std::uint16_t>(context[0x86] |
                (static_cast<std::uint16_t>(context[0x87]) << 8));
            const auto exit_flag = half(output, 0x42) & 0x80u;
            if ((entry_flags & 0x80u) != 0 || exit_flag == 0) {
                const auto current_direction = vector(direction);
                const auto x = _mm_mul_ss(scalar(current_direction[0]), scalar(word(output, 0x18)));
                const auto y = _mm_mul_ss(scalar(current_direction[1]), scalar(word(output, 0x1C)));
                const auto z = _mm_mul_ss(scalar(current_direction[2]), scalar(word(output, 0x20)));
                const auto dot = _mm_add_ss(z, _mm_add_ss(x, y));
                // UCOMISS/JBE accepts <=1 and unordered.
                if (!greater(dot, scalar(0x3F800000u))) return true;
                if (exit_flag == 0) continue;
            }
            const auto exit_entity = word(output, 0x4C);
            if (exit_entity == 0 || !accepted_entity(exit_entity, effects)) continue;
            const auto entry_entity = word(context, 0x90);
            if (word(output, 0x4C) == entry_entity) return true;
            if (entry_entity == 0 || !accepted_entity(entry_entity, effects)) continue;
            return true;
        }

        const auto entry_entity = word(context, 0x90);
        if (entry_entity == 0) continue;
        if (!effects.environment_matches(PointScalarExitEnvironment::FallbackEntity))
            throw UnsupportedPointScalarExitPath{};
        if (effects.entity_at_zero() == entry_entity) continue;
        const auto reread_entity = word(context, 0x90);
        if (reread_entity == 0 || !accepted_entity(reread_entity, effects)) continue;
        fallback_projection(context, start, direction, output);
        return true;
    }
    return false;
}

} // namespace fc
