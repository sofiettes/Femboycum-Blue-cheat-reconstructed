#include "fc/scalar_trace.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using F = __m128;
F scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
F pair(PointScalarBits2 value) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(std::bit_cast<std::int32_t>(value[0]),
        std::bit_cast<std::int32_t>(value[1]), 0, 0));
}
std::uint32_t bits(F value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
F y(F value) noexcept { return _mm_shuffle_ps(value, value, 0x55); }
F sqrt_scalar(F value) noexcept { return _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), value)); }
bool above(F left, F right) noexcept { return _mm_ucomigt_ss(left, right) != 0; }
bool above_equal(F left, F right) noexcept { return _mm_ucomige_ss(left, right) != 0; }
bool ordered_nonzero(F value) noexcept {
    const auto zero = _mm_setzero_ps();
    return (_mm_movemask_ps(_mm_and_ps(_mm_cmpneq_ss(value, zero), _mm_cmpord_ss(value, zero))) & 1) != 0;
}
void range(std::size_t available, std::size_t offset, std::size_t size) {
    if (offset > available || size > available - offset)
        throw UnsupportedScalarTracePath("scalar trace active byte view is too short");
}
std::uint32_t word(std::span<const std::uint8_t> view, std::size_t offset) {
    range(view.size(), offset, 4);
    return static_cast<std::uint32_t>(view[offset]) |
        (static_cast<std::uint32_t>(view[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(view[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(view[offset + 3]) << 24);
}
F value(std::span<const std::uint8_t> view, std::size_t offset) { return scalar(word(view, offset)); }
F pair_value(std::span<const std::uint8_t> view, std::size_t offset) {
    return pair({word(view, offset), word(view, offset + 4)});
}
void store(std::span<std::uint8_t> view, std::size_t offset, std::uint32_t v) {
    range(view.size(), offset, 4);
    for (unsigned i = 0; i < 4; ++i) view[offset + i] = static_cast<std::uint8_t>(v >> (i * 8));
}
PointScalarActorRay ray(ScalarTraceInputs inputs) {
    const auto end_z = value(inputs.end, 8);
    const auto start_z = value(inputs.start, 8);
    const auto delta_z = _mm_sub_ss(end_z, start_z);
    const auto end_xy = pair_value(inputs.end, 0);
    const auto start_xy = pair_value(inputs.start, 0);
    const auto delta_xy = _mm_sub_ps(end_xy, start_xy);
    const auto squares = _mm_mul_ps(delta_xy, delta_xy);
    const auto zx = _mm_add_ss(_mm_mul_ss(delta_z, delta_z), squares);
    const auto squared = _mm_add_ss(y(squares), zx);
    PointScalarActorRay result{};
    result.start = {bits(start_xy), bits(y(start_xy)), bits(start_z)};
    result.delta = {bits(delta_xy), bits(y(delta_xy)), bits(delta_z)};
    result.swept = static_cast<std::uint8_t>(ordered_nonzero(squared));
    return result;
}
F initial_ratio(ScalarTraceInputs inputs) {
    auto sx = value(inputs.start, 0);
    auto sy = value(inputs.start, 4);
    auto ox = value(inputs.output, 0xC);
    auto oy = value(inputs.output, 0x10);
    oy = _mm_unpacklo_ps(oy, sy);
    const auto ex = value(inputs.end, 0);
    const auto ey = value(inputs.end, 4);
    sy = _mm_unpacklo_ps(sy, ey);
    oy = _mm_sub_ps(oy, sy);
    oy = _mm_mul_ps(oy, oy);
    auto sz = value(inputs.start, 8);
    auto oz = value(inputs.output, 0x14);
    oz = _mm_unpacklo_ps(oz, sz);
    const auto ez = value(inputs.end, 8);
    sz = _mm_unpacklo_ps(sz, ez);
    oz = _mm_sub_ps(oz, sz);
    oz = _mm_mul_ps(oz, oz);
    oz = _mm_add_ps(oz, oy);
    ox = _mm_unpacklo_ps(ox, sx);
    sx = _mm_unpacklo_ps(sx, ex);
    ox = _mm_sub_ps(ox, sx);
    ox = _mm_mul_ps(ox, ox);
    const auto squared = _mm_add_ps(ox, oz);
    const auto inverse = _mm_rsqrt_ps(squared);
    auto product = _mm_mul_ps(squared, inverse);
    const auto half_product = _mm_mul_ps(_mm_set1_ps(-0.5f), product);
    product = _mm_mul_ps(product, inverse);
    product = _mm_add_ps(product, _mm_set1_ps(-3.0f));
    product = _mm_mul_ps(product, half_product);
    const auto absolute = _mm_and_ps(squared, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    const auto normal = _mm_castsi128_ps(_mm_set1_epi32(0x00800000));
    const auto lengths = _mm_and_ps(_mm_cmple_ps(normal, absolute), product);
    return _mm_div_ss(lengths, y(lengths));
}
F length(F delta_xy, F delta_z) noexcept {
    const auto squares = _mm_mul_ps(delta_xy, delta_xy);
    const auto zx = _mm_add_ss(_mm_mul_ss(delta_z, delta_z), squares);
    return sqrt_scalar(_mm_add_ss(y(squares), zx));
}
F entity_distance(ScalarTraceInputs inputs, PointScalarToken entity, ScalarTraceEffects& effects) {
    const auto bounds = effects.bounds_offset();
    if (bounds == 0) throw UnsupportedScalarTracePath("scalar trace bounds cache enters its initializer");
    const auto high_z = scalar(effects.read_word(entity, bounds + 0x1Cu));
    const auto low_z = scalar(effects.read_word(entity, bounds + 0x10u));
    auto center_z = _mm_add_ss(high_z, low_z);
    const auto low_xy = pair(effects.read_pair(entity, bounds + 8u));
    const auto high_xy = pair(effects.read_pair(entity, bounds + 0x14u));
    auto center_xy = _mm_add_ps(high_xy, low_xy);
    center_z = _mm_mul_ss(center_z, scalar(0x3F000000u));
    center_xy = _mm_mul_ps(center_xy, _mm_set1_ps(0.5f));
    const auto origin = effects.origin_offset();
    const auto start_z = value(inputs.start, 8);
    center_xy = _mm_add_ps(pair(effects.read_pair(entity, origin)), center_xy);
    const auto start_xy = pair_value(inputs.start, 0);
    const auto end_z = value(inputs.end, 8);
    const auto end_xy = pair_value(inputs.end, 0);
    const auto direction_z = _mm_sub_ss(end_z, start_z);
    const auto direction_xy = _mm_sub_ps(end_xy, start_xy);
    const auto distance = length(direction_xy, direction_z);
    const auto zero = _mm_setzero_ps();
    const auto nonzero = _mm_cmpneq_ss(distance, zero);
    const auto denominator = _mm_or_ps(_mm_and_ps(nonzero, distance),
        _mm_andnot_ps(nonzero, scalar(0x3F800000u)));
    const auto reciprocal = _mm_div_ss(scalar(0x3F800000u), denominator);
    const auto normalized_z = _mm_mul_ss(direction_z, reciprocal);
    const auto normalized_xy = _mm_mul_ps(_mm_shuffle_ps(reciprocal, reciprocal, 0), direction_xy);
    center_z = _mm_add_ss(center_z, scalar(effects.read_word(entity, origin + 8u)));
    const auto from_start_xy = _mm_sub_ps(center_xy, start_xy);
    const auto from_start_z = _mm_sub_ss(center_z, start_z);
    const auto products = _mm_mul_ps(normalized_xy, from_start_xy);
    const auto projection = _mm_add_ss(_mm_mul_ss(normalized_z, from_start_z),
        _mm_add_ss(y(products), products));
    F result;
    if (!above_equal(projection, zero)) result = length(from_start_xy, from_start_z);
    else if (above(projection, distance))
        result = length(_mm_sub_ps(center_xy, end_xy), _mm_sub_ss(center_z, end_z));
    else {
        const auto closest_z = _mm_add_ss(start_z, _mm_mul_ss(normalized_z, projection));
        const auto closest_xy = _mm_add_ps(start_xy,
            _mm_mul_ps(_mm_shuffle_ps(projection, projection, 0), normalized_xy));
        return length(_mm_sub_ps(center_xy, closest_xy), _mm_sub_ss(center_z, closest_z));
    }
    return _mm_xor_ps(result, scalar(0x80000000u));
}
void initialize_scratch(ScalarTraceScratch& scratch) noexcept {
    for (std::size_t i = 0; i < 0x24; ++i) { scratch.bytes[i] = 0; scratch.initialized[i] = 1; }
    for (std::size_t i = 0x2C; i < 0x3C; ++i) { scratch.bytes[i] = 0; scratch.initialized[i] = 1; }
    scratch.bytes[0x2E] = 0x80; scratch.bytes[0x2F] = 0x3F;
    for (std::size_t i = 0x44; i < 0x54; ++i) { scratch.bytes[i] = 0; scratch.initialized[i] = 1; }
}
void require_known(const ScalarTraceScratch& scratch, std::size_t offset, std::size_t size) {
    range(scratch.bytes.size(), offset, size);
    for (std::size_t i = offset; i < offset + size; ++i)
        if (scratch.initialized[i] == 0)
            throw UnsupportedScalarTracePath("scalar trace reads unknown incoming scratch bytes");
}
void copy_chunk(const ScalarTraceScratch& scratch, std::span<std::uint8_t> output,
                 std::size_t offset, std::size_t size) {
    require_known(scratch, offset, size); range(output.size(), offset, size);
    for (std::size_t i = offset; i < offset + size; ++i) output[i] = scratch.bytes[i];
}
void copy_result(const ScalarTraceScratch& scratch, std::span<std::uint8_t> output, std::uint32_t fraction) {
    copy_chunk(scratch, output, 0, 0x10);
    copy_chunk(scratch, output, 0x10, 0x10);
    copy_chunk(scratch, output, 0x20, 4);
    const auto word24 = scalar_trace_scratch_word(scratch, 0x24);
    const auto word28 = scalar_trace_scratch_word(scratch, 0x28);
    store(output, 0x28, word28);
    store(output, 0x24, word24);
    store(output, 0x2C, fraction);
    copy_chunk(scratch, output, 0x30, 4);
    copy_chunk(scratch, output, 0x34, 2);
    copy_chunk(scratch, output, 0x36, 1);
    copy_chunk(scratch, output, 0x37, 1);
    copy_chunk(scratch, output, 0x38, 4);
    copy_chunk(scratch, output, 0x3C, 8);
    copy_chunk(scratch, output, 0x44, 4);
    copy_chunk(scratch, output, 0x48, 4);
    copy_chunk(scratch, output, 0x4C, 4);
    copy_chunk(scratch, output, 0x50, 4);
}
} // namespace

UnsupportedScalarTracePath::UnsupportedScalarTracePath(const char* reason) : std::runtime_error(reason) {}

void scalar_trace_mark_written(ScalarTraceScratch& scratch, std::size_t offset, std::size_t size) {
    range(scratch.bytes.size(), offset, size);
    for (std::size_t i = offset; i < offset + size; ++i) scratch.initialized[i] = 1;
}
void scalar_trace_store_word(ScalarTraceScratch& scratch, std::size_t offset, std::uint32_t v) {
    store(scratch.bytes, offset, v); scalar_trace_mark_written(scratch, offset, 4);
}
std::uint32_t scalar_trace_scratch_word(const ScalarTraceScratch& scratch, std::size_t offset) {
    require_known(scratch, offset, 4); return word(scratch.bytes, offset);
}

void trace_scalar_ray_ordinary(ScalarTraceInputs inputs, ScalarTraceEffects& effects) {
    const auto prepared = ray(inputs);
    if (!effects.environment_matches(ScalarTraceEnvironment::PrimaryCall))
        throw UnsupportedScalarTracePath("primary scalar trace environment enters an opaque path");
    effects.engine_virtual14(prepared, inputs.mask, inputs.filter, inputs.output);
}

void clip_scalar_entities_ordinary(ScalarTraceInputs inputs, ScalarTraceEffects& effects,
                                   const PointScalarTraceBytes* incoming_stack_seed) {
    if (effects.maximum_entities() <= 0) return;
    auto best = initial_ratio(inputs);
    std::uint32_t index{};
    ScalarTraceScratch scratch{};
    bool seeded{};
    for (;;) {
        if (!effects.external_checksum_matches())
            throw UnsupportedScalarTracePath("secondary scalar trace external checksum enters an opaque path");
        if (!effects.environment_matches(ScalarTraceEnvironment::EntityLookup))
            throw UnsupportedScalarTracePath("secondary scalar trace lookup environment enters an opaque path");
        ++index;
        const auto entity = effects.entity_by_index(index);
        if (entity != 0) {
            if (!effects.entity_vtable_present(entity))
                throw UnsupportedScalarTracePath("secondary scalar trace entity has an unsupported vtable");
            if (effects.entity_virtual278(entity)) {
                const auto entity_index = effects.entity_index(entity);
                if (entity_index <= 0)
                    throw UnsupportedScalarTracePath("secondary scalar trace entity index is not positive");
                if (entity_index > effects.maximum_entities())
                    throw UnsupportedScalarTracePath("secondary scalar trace entity index exceeds maximum");
                if (!effects.entity_virtual24(entity) && effects.entity_body_check(entity) &&
                    (inputs.filter == 0 || effects.filter_virtual0(inputs.filter, entity, inputs.mask))) {
                    const auto prepared = ray(inputs);
                    const auto distance = entity_distance(inputs, entity, effects);
                    if (above_equal(distance, _mm_setzero_ps()) && !above(distance, scalar(0x42700000u))) {
                        if (!seeded) {
                            if (incoming_stack_seed != nullptr) {
                                scratch.bytes = *incoming_stack_seed;
                                scratch.initialized.fill(1);
                            }
                            seeded = true;
                        }
                        initialize_scratch(scratch);
                        if (!effects.environment_matches(ScalarTraceEnvironment::EntityClip))
                            throw UnsupportedScalarTracePath("secondary scalar trace clip environment enters an opaque path");
                        effects.engine_virtual0c(prepared, inputs.mask, entity, scratch);
                        const auto fraction_bits = scalar_trace_scratch_word(scratch, 0x2C);
                        const auto fraction = scalar(fraction_bits);
                        if (above(best, fraction)) {
                            copy_result(scratch, inputs.output, fraction_bits);
                            best = fraction;
                        }
                    }
                }
            }
        }
        if (std::bit_cast<std::int32_t>(index) >= effects.maximum_entities()) return;
    }
}

} // namespace fc
