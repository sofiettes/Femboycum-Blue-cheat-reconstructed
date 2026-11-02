#include "fc/point_scalar_loss.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Scalar = __m128;
using point_scalar_detail::word;
using point_scalar_detail::store;
using point_scalar_detail::vector;
using point_scalar_detail::store_vector;
Scalar scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
Scalar pair(std::uint32_t first, std::uint32_t second) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(first),
        std::bit_cast<std::int32_t>(second), 0, 0));
}
std::uint32_t bits(Scalar value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
bool greater(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpgt_ss(left, right)) & 1) != 0;
}
bool greater_equal(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_cmpge_ss(left, right)) & 1) != 0;
}
bool below(Scalar left, Scalar right) noexcept {
    // UCOMISS/JB includes unordered; intrinsic C predicates can differ on NaN.
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(left, right),
        _mm_cmpunord_ss(left, right))) & 1) != 0;
}
bool equal_or_unordered(Scalar left, Scalar right) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(left, right),
        _mm_cmpunord_ss(left, right))) & 1) != 0;
}
std::uint16_t half(const PointScalarContext& context, std::size_t offset) noexcept {
    return static_cast<std::uint16_t>(context[offset] |
        (static_cast<std::uint16_t>(context[offset + 1]) << 8));
}
void environment(PointScalarLossEffects& effects, PointScalarLossEnvironment stage) {
    if (!effects.environment_matches(stage)) throw UnsupportedPointScalarLossPath{};
}
Scalar penetration(PointScalarContext& context, PointScalarLossEffects& effects) {
    const auto weapon = word(context, 8);
    return scalar(effects.penetration_bits(weapon));
}
bool actor(PointScalarContext& context, PointScalarLossEffects& effects) {
    const auto source = word(context, 0);
    if (source == 0) return false;
    const auto traced = word(context, 0x90);
    return effects.actor_matches(source, traced);
}
bool secondary(PointScalarLossEffects& effects, Scalar& combined) {
    const auto convar = effects.secondary_convar();
    if (convar == 0) return false;
    combined = scalar(effects.secondary_convar_bits(convar));
    // UCOMISS/JE includes unordered as well as both signed zeros.
    return !equal_or_unordered(combined, _mm_setzero_ps());
}
}

UnsupportedPointScalarLossPath::UnsupportedPointScalarLossPath()
    : std::runtime_error("unsupported point scalar loss environment or undefined exit-index path") {}

bool apply_point_scalar_loss_ordinary(PointScalarContext& context,
    PointScalarToken initial_surface, PointScalarLossEffects& effects,
    std::optional<std::int16_t> initial_exit_surface_index) {
    const auto zero = _mm_setzero_ps();
    const auto one = scalar(0x3F800000u);
    // UCOMISS zero,penetration / JAE rejects ordered penetration<=0 only.
    if (greater_equal(zero, penetration(context, effects))) return false;
    if (initial_surface == 0) return false;
    if (std::bit_cast<std::int32_t>(word(context, 0x10)) <= 0) return false;
    const auto contents_flag = word(context, 0x74) & 8u;
    const auto surface_flag = half(context, 0x86) & 0x80u;
    const auto material = effects.surface_material(initial_surface);
    PointScalarLossExitTrace exit_trace{{}, initial_exit_surface_index};
    auto fraction = scalar(0x3E23D70Au);
    Scalar combined{};
    bool selected{};
    switch (material) {
    case 71: case 89:
        fraction = scalar(0x3D4CCCCDu);
        combined = scalar(0x40400000u);
        selected = true;
        break;
    case 85: case 87:
        combined = scalar(0x40400000u);
        selected = true;
        break;
    case 76:
        combined = scalar(0x40000000u);
        selected = true;
        break;
    case 70:
        if (actor(context, effects)) {
            environment(effects, PointScalarLossEnvironment::InitialMaterialConvar);
            const auto convar = scalar(effects.material_convar_bits());
            if (!equal_or_unordered(convar, zero)) {
                if (!secondary(effects, combined)) return false;
                selected = true;
            }
        }
        break;
    default: break;
    }
    if (!selected) {
        if ((contents_flag | surface_flag) != 0) combined = one;
        else {
            const auto modifier = scalar(effects.surface_modifier_bits(initial_surface));
            combined = _mm_add_ss(_mm_mul_ss(modifier, scalar(0x3F000000u)), scalar(0x3F000000u));
        }
    }
    auto inverse = _mm_max_ss(_mm_div_ss(one, combined), zero);
    const auto penetration_term = _mm_max_ss(
        _mm_div_ss(scalar(0x40700000u), penetration(context, effects)), zero);
    const auto adjustment = _mm_mul_ss(_mm_mul_ss(scalar(0xC0400000u), inverse), penetration_term);
    const auto current = scalar(word(context, 0x20));
    const auto requested = scalar(word(context, 0x24));
    auto budget = _mm_sub_ss(_mm_add_ss(one, current),
        _mm_add_ss(_mm_mul_ss(fraction, current), requested));
    budget = _mm_add_ss(budget, adjustment);
    // JBE includes unordered. The sqrt input preserves multiply then divide.
    if (!greater(budget, zero)) return false;
    const auto square = _mm_div_ss(_mm_mul_ss(budget, scalar(0x41C00000u)), inverse);
    const auto bound = _mm_sqrt_ss(_mm_move_ss(zero, square));
    if (!greater_equal(bound, scalar(0x40400000u))) return false;
    PointScalarLossExitRequest request;
    request.bound_bits = bits(_mm_min_ss(scalar(0x42B40000u), bound));
    // Native pointer inputs refer to shared context fields at invocation.
    request.start = vector(context, 0x50);
    request.direction = vector(context, 0x38);
    const auto found = effects.find_exit(context, request, exit_trace);
    if (!found) {
        if (below(bound, scalar(0x42B40000u))) return false;
        environment(effects, PointScalarLossEnvironment::ExitContentsFallback);
        const auto point = vector(context, 0x50);
        const auto contents = effects.point_contents(point, 0x0600400Bu, 0);
        if ((contents & 0x0600400Bu) == 0) return false;
    }
    environment(effects, PointScalarLossEnvironment::ExitSurfaceLookup);
    if (!exit_trace.surface_index) throw UnsupportedPointScalarLossPath{};
    const auto exit_surface = effects.exit_surface(*exit_trace.surface_index);
    if (exit_surface == 0) return false;
    const auto exit_material = effects.surface_material(exit_surface);
    combined = scalar(0x40400000u);
    fraction = scalar(0x3D4CCCCDu);
    if (material != 71 && material != 89) {
        fraction = scalar(0x3E23D70Au);
        if ((contents_flag | surface_flag) != 0) combined = one;
        else {
            // Both surface values are loaded before the actor/convar calls.
            const auto initial_modifier = scalar(effects.surface_modifier_bits(initial_surface));
            const auto exit_modifier = scalar(effects.surface_modifier_bits(exit_surface));
            bool special{};
            if (material == 70 && actor(context, effects)) {
                environment(effects, PointScalarLossEnvironment::ExitMaterialConvar);
                const auto convar = scalar(effects.material_convar_bits());
                if (!equal_or_unordered(convar, zero)) {
                    if (!secondary(effects, combined)) return false;
                    special = true;
                }
            }
            if (!special) combined = _mm_mul_ss(
                _mm_add_ss(exit_modifier, initial_modifier), scalar(0x3F000000u));
        }
    }
    if (material == exit_material) {
        if ((material & 0xFFFDu) == 85u) combined = scalar(0x40400000u);
        else if (material == 76) combined = scalar(0x40000000u);
    }
    const auto exit_z = scalar(exit_trace.endpoint[2]);
    const auto delta_z = _mm_sub_ss(exit_z, scalar(word(context, 0x58)));
    const auto exit_xy = pair(exit_trace.endpoint[0], exit_trace.endpoint[1]);
    const auto entry_xy = pair(word(context, 0x50), word(context, 0x54));
    const auto delta_xy = _mm_sub_ps(exit_xy, entry_xy);
    const auto square_xy = _mm_mul_ps(delta_xy, delta_xy);
    const auto square_z = _mm_mul_ss(delta_z, delta_z);
    auto thickness = _mm_add_ss(_mm_shuffle_ps(square_xy, square_xy, 0x55), square_z);
    const auto final_penetration = _mm_max_ss(
        _mm_div_ss(scalar(0x40700000u), penetration(context, effects)), zero);
    thickness = _mm_add_ss(thickness, square_xy);
    const auto fixed_loss = _mm_mul_ss(final_penetration, scalar(0x40400000u));
    thickness = _mm_mul_ss(thickness, scalar(0x3D2AAAABu));
    inverse = _mm_max_ss(_mm_div_ss(one, combined), zero);
    auto loss = _mm_mul_ss(_mm_add_ss(thickness, fixed_loss), inverse);
    const auto damage = scalar(word(context, 0x20));
    loss = _mm_max_ss(_mm_add_ss(loss, _mm_mul_ss(fraction, damage)), zero);
    const auto reduced = _mm_sub_ss(damage, loss);
    const auto rejected = below(reduced, one);
    store(context, 0x20, bits(reduced));
    if (rejected) return false;
    store_vector(context, 0x2C, {bits(exit_xy),
        bits(_mm_shuffle_ps(exit_xy, exit_xy, 0x55)), bits(exit_z)});
    store(context, 0x10, word(context, 0x10) - 1u);
    return true;
}

} // namespace fc
