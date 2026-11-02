#include "fc/point_scalar_transform.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Scalar = __m128;
Scalar scalar(std::uint32_t bits) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(bits)));
}
std::uint32_t bits(Scalar value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
Scalar integer(std::uint32_t value) noexcept {
    return _mm_cvtsi32_ss(_mm_setzero_ps(), std::bit_cast<std::int32_t>(value));
}
std::uint32_t returned(std::uint32_t value) noexcept {
    // Each native helper stores binary32 then FLD32; the caller narrows ST0
    // with FSTP32. Masked signaling NaNs become quiet at this boundary.
    if ((value & 0x7F800000u) == 0x7F800000u && (value & 0x007FFFFFu) != 0)
        value |= 0x00400000u;
    return value;
}
void require_actor(PointScalarToken actor) {
    if (actor == 0) throw UnsupportedPointScalarTransformPath{};
}
Scalar convar(PointScalarFactorConvar slot, PointScalarTransformEffects& effects) {
    if (!effects.environment_matches(slot)) throw UnsupportedPointScalarTransformPath{};
    return scalar(effects.factor_convar_bits(slot));
}
}

UnsupportedPointScalarTransformPath::UnsupportedPointScalarTransformPath()
    : std::runtime_error("unsupported scalar transform object, property or environment path") {}

bool point_scalar_armor_applies_ordinary(PointScalarToken actor, std::uint32_t kind,
    PointScalarTransformEffects& effects) {
    require_actor(actor);
    std::uint8_t helmet{};
    std::uint32_t armor{};
    bool resource_selected{};
    if (effects.network_state_byte(actor) != 0) {
        const auto resource = effects.resource_object();
        if (resource != 0) {
            const auto helmet_index = effects.entity_index(actor);
            helmet = effects.resource_helmet_byte(resource, helmet_index);
            const auto armor_index = effects.entity_index(actor);
            armor = effects.resource_armor_value(resource, armor_index);
            resource_selected = true;
        }
    }
    if (!resource_selected) {
        helmet = effects.helmet_byte(actor);
        armor = effects.local_armor_value(actor);
    }
    if (std::bit_cast<std::int32_t>(armor) <= 0) return false;
    if (kind <= 8 && ((0x13Du >> kind) & 1u) != 0) return true;
    if (kind == 1 && helmet != 0) return true;
    return effects.heavy_armor_byte(actor) != 0;
}

std::uint32_t calculate_point_scalar_factor_ordinary(PointScalarToken actor,
    std::uint32_t kind, std::uint32_t scale_bits, PointScalarTransformEffects& effects) {
    if (kind != 1) {
        const auto guard = effects.non_head_guard_convar();
        if (guard != 0 && effects.guard_integer_value(guard) != 0) return 0;
    }
    require_actor(actor);
    const auto team = effects.team_value(actor);
    auto value = convar(team == 3 ? PointScalarFactorConvar::CtBody : PointScalarFactorConvar::TBody, effects);
    if ((kind - 1u) > 7u) return 0x3F800000u;
    if (kind == 1) {
        value = convar(team == 3 ? PointScalarFactorConvar::CtHead : PointScalarFactorConvar::THead, effects);
        if (effects.heavy_armor_byte(actor) != 0) value = _mm_mul_ss(value, scalar(0x3F000000u));
        value = _mm_mul_ss(value, scalar(scale_bits));
    } else if (kind == 3) {
        value = _mm_mul_ss(value, scalar(0x3FA00000u));
    } else if (kind == 6 || kind == 7) {
        value = _mm_mul_ss(value, scalar(0x3F400000u));
    }
    return returned(bits(value));
}

std::uint32_t adjust_point_scalar_ordinary(PointScalarToken actor,
    std::uint32_t input_bits, std::uint32_t ratio_bits, std::uint32_t kind,
    PointScalarTransformEffects& effects) {
    if (!point_scalar_armor_applies_ordinary(actor, kind, effects)) return returned(input_bits);
    const auto heavy = effects.heavy_armor_byte(actor);
    auto reduced = _mm_mul_ss(scalar(ratio_bits), scalar(input_bits));
    reduced = _mm_mul_ss(reduced, scalar(heavy == 0 ? 0x3F000000u : 0x3DCCCCCDu));
    const auto default_result = heavy == 0 ? reduced : _mm_mul_ss(scalar(0x3F59999Au), reduced);
    auto armor = effects.local_armor_value(actor);
    const auto resource = effects.resource_object();
    const auto network_state = effects.network_state_byte(actor);
    // The network query occurs even when resource==0; the local armor value
    // remains the earlier snapshot unless the resource path is actually taken.
    if (resource != 0 && network_state != 0) {
        const auto index = effects.entity_index(actor);
        armor = effects.resource_armor_value(resource, index);
    }
    const auto armor_float = integer(armor);
    const auto threshold = _mm_mul_ss(_mm_sub_ss(scalar(input_bits), reduced),
        scalar(heavy == 0 ? 0x3F000000u : 0x3DA8F5C3u));
    const auto armor_fraction = _mm_div_ss(armor_float,
        scalar(heavy == 0 ? 0x3F000000u : 0x3EA8F5C3u));
    const auto candidate = _mm_sub_ss(scalar(input_bits), armor_fraction);
    const auto mask = _mm_cmplt_ss(armor_float, threshold);
    const auto result = _mm_or_ps(_mm_and_ps(candidate, mask), _mm_andnot_ps(mask, default_result));
    return returned(bits(result));
}

std::uint32_t transform_point_scalar_ordinary(PointScalarToken actor,
    std::uint32_t input_bits, std::uint32_t ratio_bits, std::uint32_t scale_bits,
    std::uint32_t kind, PointScalarTransformEffects& effects) {
    const auto factor = calculate_point_scalar_factor_ordinary(actor, kind, scale_bits, effects);
    const auto product = _mm_mul_ss(scalar(factor), scalar(input_bits));
    // Native wrapper returns adjustment ST0 directly. Adjustment already ends
    // with a binary32 store/FLD, so this adds no invented arithmetic or rounding.
    return adjust_point_scalar_ordinary(actor, bits(product), ratio_bits, kind, effects);
}

} // namespace fc
