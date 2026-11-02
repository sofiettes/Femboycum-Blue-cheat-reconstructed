#include "fc/point_sample_bank.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Lane = __m128;
Lane scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
std::uint32_t bits(Lane value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
double widen(std::uint32_t value) noexcept {
    return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), scalar(value)));
}
}

UnsupportedPointSamplePath::UnsupportedPointSamplePath(const char* reason)
    : std::runtime_error(reason) {}

void initialize_point_sample_bank_ordinary(PointSampleBank& bank,
    PointSampleInitEffects& effects) {
    const auto observed = static_cast<std::uint8_t>(effects.query_mode() != 0);
    if (bank.cached_mode != observed) {
        bank.cached_mode = static_cast<std::uint8_t>(effects.query_mode() != 0);
        bank.initialized = 0;
    } else if (bank.initialized != 0) {
        return;
    }
    bank.initialized = 1;
    constexpr std::uint32_t one = 0x3F800000u, full_angle = 0x40C90FDBu;
    for (std::uint32_t seed = 1; seed != 257; ++seed) {
        auto& row = bank.rows[seed - 1];
        effects.seed_random(seed);
        row[0] = effects.random_f32(0, one);
        const auto first_angle = std::bit_cast<double>(effects.random_f64(0, full_angle));
        row[3] = effects.math_420338d0_f32(first_angle);
        row[2] = effects.math_42030390_f32(first_angle);
        std::uint32_t second_angle;
        if (bank.cached_mode == 0) {
            row[1] = effects.random_f32(0, one);
            second_angle = effects.random_f32(0, full_angle);
        } else {
            second_angle = effects.random_f32(0, full_angle);
            row[1] = effects.random_f32(0, one);
        }
        const auto widened = widen(second_angle);
        row[5] = effects.math_420338d0_f32(widened);
        row[4] = effects.math_42030390_f32(widened);
    }
}

PointScalarBits2 calculate_point_sample_ordinary(const PointSampleRows& rows,
    PointScalarToken actor, std::uint32_t index, std::uint32_t argument_bits,
    PointSampleValueEffects& effects) {
    if (index >= rows.size())
        throw UnsupportedPointSamplePath("unsupported native sample row");
    auto first = scalar(rows[index][0]);
    auto second = scalar(rows[index][1]);
    if (effects.actor_tag(actor) == 0x1C) {
        const auto property = scalar(effects.actor_scalar_bits(actor));
        const auto three = scalar(0x40400000u);
        if ((_mm_movemask_ps(_mm_cmpgt_ss(three, property)) & 1) != 0) {
            auto exponent = _mm_sub_ss(three, property);
            exponent = _mm_mul_ss(exponent, exponent);
            const auto wide_exponent = widen(bits(exponent));
            const auto first_power = effects.pow_return_bits(widen(bits(first)), wide_exponent);
            first = _mm_sub_ss(scalar(0x3F800000u), scalar(first_power));
            const auto second_power = effects.pow_return_bits(widen(bits(second)), wide_exponent);
            second = _mm_sub_ss(scalar(0x3F800000u), scalar(second_power));
        }
    }
    first = _mm_mul_ss(first, scalar(argument_bits));
    second = _mm_mul_ss(second, scalar(effects.current_parameter_e4_bits()));
    const auto first_x = _mm_mul_ss(scalar(rows[index][2]), first);
    const auto second_x = _mm_mul_ss(scalar(rows[index][4]), second);
    const auto first_y = _mm_mul_ss(first, scalar(rows[index][3]));
    const auto second_y = _mm_mul_ss(second, scalar(rows[index][5]));
    return {bits(_mm_add_ss(second_x, first_x)), bits(_mm_add_ss(second_y, first_y))};
}

void build_point_sample_pairs_ordinary(const PointSampleRows& rows,
    PointSamplePairs& output, PointSampleWriterEffects& effects) {
    for (std::uint32_t sample = 0; sample != 128; ++sample) {
        const auto index = effects.seed_index(sample);
        const auto actor = effects.current_actor();
        const auto argument = effects.saved_parameter_f0_bits();
        output[sample] = calculate_point_sample_ordinary(rows, actor, index, argument, effects);
    }
}

} // namespace fc
