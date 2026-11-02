#include "fc/candidate_population.hpp"
#include <bit>
#include <emmintrin.h>
#include <limits>

namespace fc {
namespace {
using F = __m128;
using U = std::uint32_t;
std::int32_t signed_bits(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
U raw(std::int32_t value) noexcept { return std::bit_cast<U>(value); }
F scalar(U value) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(value))); }
F pair(std::array<std::uint32_t, 2> value) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(signed_bits(value[0]), signed_bits(value[1]), 0, 0));
}
U low(F value) noexcept { return raw(_mm_cvtsi128_si32(_mm_castps_si128(value))); }
F integer(U value) noexcept { return _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(value)); }
U word(std::span<const std::uint8_t> bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw UnsupportedCandidatePopulationPath("candidate population input DWORD is unavailable");
    return static_cast<U>(bytes[offset]) | (static_cast<U>(bytes[offset + 1]) << 8) |
        (static_cast<U>(bytes[offset + 2]) << 16) | (static_cast<U>(bytes[offset + 3]) << 24);
}
void store(CandidateResultRecord& record, std::size_t offset, U value) noexcept {
    for (unsigned i = 0; i < 4; ++i) record[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
bool above(F a, F b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(a, b)) & 1) != 0; }
bool below(F a, F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0;
}
bool below_equal(F a, F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmple_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0;
}
bool finite(U value) noexcept { return (value & 0x7F800000u) != 0x7F800000u; }
CandidateGeometryVector3 vector(PointScalarBits3 value) noexcept {
    return {std::bit_cast<float>(value[0]), std::bit_cast<float>(value[1]), std::bit_cast<float>(value[2])};
}
PointScalarBits3 bits(CandidateGeometryVector3 value) noexcept {
    return {std::bit_cast<U>(value.x), std::bit_cast<U>(value.y), std::bit_cast<U>(value.z)};
}
bool all_finite(PointScalarBits3 value) noexcept { return finite(value[0]) && finite(value[1]) && finite(value[2]); }
__m128i quad(std::array<U, 4> value) noexcept {
    return _mm_setr_epi32(signed_bits(value[0]), signed_bits(value[1]), signed_bits(value[2]), signed_bits(value[3]));
}
__m128i min_signed(__m128i a, __m128i b) noexcept {
    const auto mask = _mm_cmpgt_epi32(a, b);
    return _mm_or_si128(_mm_and_si128(b, mask), _mm_andnot_si128(mask, a));
}
__m128i max_signed(__m128i a, __m128i b) noexcept {
    const auto mask = _mm_cmpgt_epi32(a, b);
    return _mm_or_si128(_mm_and_si128(a, mask), _mm_andnot_si128(mask, b));
}
bool uniform_history(U count, CandidatePopulationEffects& effects) {
    U index = 0;
    auto minimum = std::numeric_limits<std::int32_t>::max();
    auto maximum = std::numeric_limits<std::int32_t>::min();
    if (count >= 8u) {
        const auto end = count & 0xFFFFFFF8u;
        auto min_a = _mm_set1_epi32(minimum), min_b = min_a;
        auto max_a = _mm_set1_epi32(maximum), max_b = max_a;
        do {
            const auto a = quad(effects.read_history_quad4(index));
            const auto b = quad(effects.read_history_quad4(index + 4u));
            min_a = min_signed(min_a, a); max_a = max_signed(max_a, a);
            min_b = min_signed(min_b, b); max_b = max_signed(max_b, b);
            index += 8u;
        } while (index != end);
        auto min_lanes = min_signed(min_b, min_a);
        min_lanes = min_signed(_mm_shuffle_epi32(min_lanes, 0xEE), min_lanes);
        min_lanes = min_signed(_mm_shuffle_epi32(min_lanes, 0x55), min_lanes);
        minimum = _mm_cvtsi128_si32(min_lanes);
        auto max_lanes = max_signed(max_a, max_b);
        max_lanes = max_signed(max_lanes, _mm_shuffle_epi32(max_lanes, 0xEE));
        max_lanes = max_signed(max_lanes, _mm_shuffle_epi32(max_lanes, 0x55));
        maximum = _mm_cvtsi128_si32(max_lanes);
    }
    while (index != count) {
        const auto value = signed_bits(effects.global_word(0x42504EDCu + index * 4u));
        if (value < minimum) minimum = value;
        if (maximum <= value) maximum = value;
        ++index;
    }
    return minimum == maximum;
}
void geometry(CandidateResultRecord& record, U entry, std::span<const std::uint8_t> reference,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects) {
    store(record, 4, entry);
    const auto flags = effects.read_word(entry, 0xB0);
    store(record, 0xD8, 3u + static_cast<U>((flags & 0x81u) == 0x80u));
    auto z = scalar(effects.read_word(entry, 0x38));
    z = _mm_add_ss(z, scalar(effects.read_word(entry, 0x2C)));
    z = _mm_mul_ss(z, scalar(0x3F000000u));
    z = _mm_add_ss(z, scalar(effects.read_word(entry, 8)));
    const auto origin = pair(effects.read_pair(entry, 0));
    const auto lower = pair(effects.read_pair(entry, 0x24));
    auto xy = pair(effects.read_pair(entry, 0x30));
    xy = _mm_add_ps(xy, lower);
    xy = _mm_mul_ps(xy, pair({0x3F000000u, 0x3F000000u}));
    xy = _mm_add_ps(xy, origin);
    store(record, 8, low(xy)); store(record, 0xC, low(_mm_shuffle_ps(xy, xy, 0x55)));
    store(record, 0x10, low(z));
    z = _mm_sub_ss(z, scalar(word(reference, 8)));
    xy = _mm_sub_ps(xy, pair({word(reference, 0), word(reference, 4)}));
    const auto squared_xy = _mm_mul_ps(xy, xy);
    auto length = _mm_add_ss(_mm_shuffle_ps(squared_xy, squared_xy, 0x55), _mm_mul_ss(z, z));
    length = _mm_add_ss(length, squared_xy);
    length = _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), length));
    store(record, 0xD0, low(length));
    if (above(length, scalar(0x3F800000u))) {
        const auto reciprocal = _mm_div_ss(scalar(0x3F800000u), length);
        z = _mm_mul_ss(z, reciprocal);
        xy = _mm_mul_ps(xy, _mm_unpacklo_ps(reciprocal, reciprocal));
    }
    const PointScalarBits3 direction{low(xy), low(_mm_shuffle_ps(xy, xy, 0x55)), low(z)};
    PointScalarBits3 angles{};
    if (all_finite(direction)) angles = bits(candidate_direction_angles(vector(direction), math));
    else effects.direction_angles_41575170(direction, angles);
    const auto view = effects.view_angles_xy();
    const auto result = finite(view[0]) && finite(view[1]) && all_finite(angles) ?
        std::bit_cast<U>(candidate_angle_metric(vector({view[0], view[1], 0}), vector(angles), math)) :
        effects.angle_metric_41573e80_return_bits(view, angles);
    store(record, 0xD4, result);
}
} // namespace

UnsupportedCandidatePopulationPath::UnsupportedCandidatePopulationPath(const char* reason) : std::runtime_error(reason) {}

bool candidate_population_fast_gate_ordinary(CandidatePopulationEffects& effects) {
    const auto convar = effects.global_word(0x42501CA4u);
    if (convar != 0 && effects.integer_virtual34(convar) != 0) return false;
    return effects.global_word(0x42241C4Cu) == 0;
}

namespace {
bool window_live(PointScalarToken context, CandidatePopulationWindowBindings& bindings,
    CandidatePopulationEffects& effects, WrapperInstructionOperands* operands) {
    const bool byte_output = bindings.has_byte_output();
    const auto convar = effects.global_word(0x42501CA4u);
    bool fast;
    if (convar != 0) {
        const auto value = effects.integer_virtual34(convar);
        fast = (value | effects.global_word(0x42241C4Cu)) == 0;
    } else fast = effects.global_word(0x42241C4Cu) == 0;
    if (fast) { if (byte_output) bindings.write_byte_output(1); return true; }
    const auto local_a = bindings.read_local_a();
    const auto a = local_a ? *local_a : effects.fallback_414f2d80_eax();
    const auto timing = effects.global_word(0x4223CA04u);
    bindings.write_scratch(4,effects.read_word(timing, 0x20));
    const auto peb = effects.peb_object();
    auto sum = effects.read_word(peb, 0xA8); sum += effects.read_word(peb, 0xA4);
    sum += effects.read_word(peb, 0xB8); sum += effects.read_word(peb, 0xBC); sum += effects.read_word(peb, 0x64);
    bindings.write_scratch(0xC,0x20);
    if (bindings.read_scratch(0xC) != sum) throw UnsupportedCandidatePopulationPath("window helper enters its opaque PEB-sum successor");
    bindings.write_scratch(0,low(integer(a)));
    const auto receiver = operands ? operands->instruction_operand_word(0x41400CDEu) : 0x2E18D9F8u;
    bindings.write_scratch(0xC,receiver);
    bindings.write_scratch(8,effects.float_virtual30_return_bits(bindings.read_scratch(0xC)));
    const auto convar_float = scalar(bindings.read_scratch(8));
    auto combined = scalar(effects.read_word(context, 0x435944));
    combined = _mm_add_ss(combined, scalar(effects.read_word(context, 0x435940)));
    const auto nonnegative = _mm_max_ss(_mm_setzero_ps(), combined);
    const auto mask = _mm_cmplt_ss(convar_float, combined);
    const auto selected = _mm_or_ps(_mm_and_ps(convar_float, mask), _mm_andnot_ps(mask, nonnegative));
    const auto input_time = scalar(bindings.input_time_bits());
    if (byte_output) {
        U b;
        const auto local_b = bindings.read_local_b();
        if (local_b) b = *local_b;
        else {
            const auto first = effects.global_byte(0x425009E9u);
            const auto second = effects.global_byte(0x425009BCu);
            b = effects.global_word((first | second) == 0 ? 0x424F4B7Cu : 0x4250097Cu);
            b += effects.global_word(0x424B1C74u);
        }
        auto elapsed = integer(b);
        const auto live_timing = effects.global_word(0x4223CA04u);
        elapsed = _mm_mul_ss(elapsed, scalar(effects.read_word(live_timing, 0x20)));
        elapsed = _mm_sub_ss(elapsed, convar_float);
        elapsed = _mm_cvtepi32_ps(_mm_cvttps_epi32(elapsed));
        bindings.write_byte_output(static_cast<std::uint8_t>(below(elapsed, input_time)));
    }
    auto interval = scalar(bindings.read_scratch(4));
    interval = _mm_mul_ss(interval,scalar(bindings.read_scratch(0)));
    auto difference = _mm_sub_ss(input_time, interval);
    difference = _mm_add_ss(difference, selected);
    difference = _mm_and_ps(difference, _mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    return below_equal(difference, scalar(bindings.window_bits()));
}

bool window_host(PointScalarToken context, U input_time_bits, U window_bits,
    std::uint8_t* byte_output, const U* local_b, const U* local_a, CandidatePopulationEffects& effects,
    WrapperInstructionOperands* operands) {
    class HostBindings final : public CandidatePopulationWindowBindings {
        U input_time, window;
        std::uint8_t* output;
        const U* b;
        const U* a;
        std::array<U,4> scratch;
    public:
        HostBindings(U time,U threshold,std::uint8_t* out,const U* second,const U* first)
            :input_time(time),window(threshold),output(out),b(second),a(first){}
        bool has_byte_output() override{return output!=nullptr;}
        std::optional<U> read_local_a() override{return a?std::optional<U>{*a}:std::nullopt;}
        std::optional<U> read_local_b() override{return b?std::optional<U>{*b}:std::nullopt;}
        U input_time_bits() override{return input_time;}
        U window_bits() override{return window;}
        void write_byte_output(std::uint8_t value) override{*output=value;}
        void write_scratch(U offset,U value) override{scratch[offset/4u]=value;}
        U read_scratch(U offset) override{return scratch[offset/4u];}
    } bindings(input_time_bits,window_bits,byte_output,local_b,local_a);
    return window_live(context,bindings,effects,operands);
}

void populate(CandidateResultRecord& record, U entry,
    std::span<const std::uint8_t> reference, U local_a, U local_b,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects,
    WrapperInstructionOperands* operands) {
    geometry(record, entry, reference, math, effects);
    (void)effects.global_word(0x424B004Cu); //Native incoming ECX, unused inside real fast helper.
    if (candidate_population_fast_gate_ordinary(effects)) {
        record[0x14] = 1; record[0x15] = 1; record[0x16] = 0;
    } else {
        const auto context = effects.global_word(0x424B004Cu);
        F interval, selected_interval;
        U count = 0;
        bool inspect = false;
        if (effects.global_byte(0x425009DCu) != 0) {
            const auto timing = effects.global_word(0x4223CA04u);
            selected_interval = scalar(effects.read_word(timing, 0x20));
            interval = selected_interval;
            const auto first = effects.global_word(0x4223E328u);
            const auto delta = first - effects.global_word(0x42241A3Cu);
            if (signed_bits(delta) >= 3) {
                count = effects.global_word(0x42504F3Cu); interval = selected_interval;
                inspect = signed_bits(count) >= 2;
            }
        } else {
            const auto condition = effects.condition_414f21d0_al();
            const auto timing = effects.global_word(0x4223CA04u);
            interval = scalar(effects.read_word(timing, 0x20));
            if (condition != 0) {
                selected_interval = _mm_add_ss(interval, interval);
                count = effects.global_word(0x42504F3Cu); inspect = signed_bits(count) >= 2;
            } else {
                selected_interval = interval;
                const auto first = effects.global_word(0x4223E328u);
                const auto delta = first - effects.global_word(0x42241A3Cu);
                if (signed_bits(delta) >= 3) { count = effects.global_word(0x42504F3Cu); inspect = signed_bits(count) >= 2; }
            }
        }
        if (inspect) {
            auto threshold = _mm_div_ss(scalar(0x3DA00000u), interval);
            threshold = _mm_add_ss(threshold, scalar(0x3F000000u));
            const auto converted = _mm_cvttss_si32(threshold);
            if (signed_bits(effects.global_word(0x42504F1Cu)) <= converted) {
                const auto shared = effects.global_word(0x4223F428u);
                const auto shared_count = signed_bits(effects.read_word(shared, 0x4D3C));
                if (signed_bits(effects.global_word(0x425007F8u)) <= shared_count &&
                    signed_bits(effects.global_word(0x4223FE28u)) <= shared_count && uniform_history(count, effects))
                    selected_interval = interval;
            }
        }
        const auto window = _mm_sub_ss(scalar(0x3E4CCCCDu), selected_interval);
        const auto input_time = effects.read_word(entry, 0x94);
        record[0x14] = static_cast<std::uint8_t>(window_host(context,
            input_time, low(window), &record[0x15], &local_b, &local_a, effects, operands));
        record[0x16] = static_cast<std::uint8_t>((effects.read_byte(entry, 0xB0) >> 4) & 1u);
    }
    const auto context = effects.context_41343b20(word(record, 0x4C));
    if (context != 0 && effects.read_byte(word(record, 4), 0xA5) != 0) {
        const auto first = effects.read_word(context, 0x2C);
        if (first == effects.read_word(context, 0x4C)) record[0x17] = 1;
    }
}

} // namespace

bool candidate_population_window_live_ordinary(PointScalarToken context,
    CandidatePopulationWindowBindings& bindings, CandidatePopulationEffects& effects) {
    return window_live(context,bindings,effects,nullptr);
}

bool candidate_population_window_live_baseline_ordinary(PointScalarToken context,
    CandidatePopulationWindowBindings& bindings, CandidatePopulationEffects& effects,
    WrapperInstructionOperands& operands) {
    return window_live(context,bindings,effects,&operands);
}

bool candidate_population_window_ordinary(PointScalarToken context, U input_time_bits, U window_bits,
    std::uint8_t* byte_output, const U* local_b, const U* local_a, CandidatePopulationEffects& effects) {
    return window_host(context,input_time_bits,window_bits,byte_output,local_b,local_a,effects,nullptr);
}

void populate_candidate_ordinary(CandidateResultRecord& record, U entry,
    std::span<const std::uint8_t> reference, U local_a, U local_b,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects) {
    populate(record,entry,reference,local_a,local_b,math,effects,nullptr);
}

void populate_candidate_baseline_ordinary(CandidateResultRecord& record, U entry,
    std::span<const std::uint8_t> reference, U local_a, U local_b,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects,
    WrapperInstructionOperands& operands) {
    populate(record,entry,reference,local_a,local_b,math,effects,&operands);
}

} // namespace fc
