#include "fc/point_worker.hpp"
#include "fc/candidate_history.hpp"

#include <bit>
#include <cstddef>
#include <cstring>
#include <emmintrin.h>
#include <type_traits>

namespace fc {
namespace {
using F = __m128;
using Bits3 = PointScalarBits3;
using Bits2 = PointScalarBits2;
using Bytes = std::span<std::uint8_t>;
using ConstBytes = std::span<const std::uint8_t>;

std::int32_t signed_bits(std::uint32_t value) noexcept { return std::bit_cast<std::int32_t>(value); }
std::uint32_t raw(std::int32_t value) noexcept { return std::bit_cast<std::uint32_t>(value); }
template<class Storage>
std::uint32_t word(const Storage& bytes, std::size_t offset) {
    if (offset > bytes.size() || bytes.size() - offset < 4)
        throw UnsupportedPointWorkerPath("point-worker DWORD is unavailable");
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
template<class Storage>
void store(Storage& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}
F scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(value)));
}
F pair(Bits2 value) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(signed_bits(value[0]), signed_bits(value[1]), 0, 0));
}
F lanes(std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d) noexcept {
    return _mm_castsi128_ps(_mm_setr_epi32(signed_bits(a), signed_bits(b), signed_bits(c), signed_bits(d)));
}
std::uint32_t low(F value) noexcept { return raw(_mm_cvtsi128_si32(_mm_castps_si128(value))); }
Bits2 low_pair(F value) noexcept { return {low(value), low(_mm_shuffle_ps(value, value, 0x55))}; }
F integer(std::uint32_t value) noexcept { return _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(value)); }
bool above(F a, F b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(a, b)) & 1) != 0; }
bool above_equal(F a, F b) noexcept { return (_mm_movemask_ps(_mm_cmpge_ss(a, b)) & 1) != 0; }
bool below(F a, F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0;
}
bool equal_or_unordered(F a, F b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmpeq_ss(a, b), _mm_cmpunord_ss(a, b))) & 1) != 0;
}
bool below_double(double a, double b) noexcept {
    const auto left = _mm_set_sd(a), right = _mm_set_sd(b);
    return (_mm_movemask_pd(_mm_or_pd(_mm_cmplt_sd(left, right), _mm_cmpunord_sd(left, right))) & 1) != 0;
}
F abs_mask() noexcept { return lanes(0x7FFFFFFFu, 0x7FFFFFFFu, 0x7FFFFFFFu, 0x7FFFFFFFu); }

struct FrameStorage {
    std::array<std::uint8_t, 0x30> before_points;
    PointConstructionVector points;
    std::array<std::uint8_t, 0x34> before_counter;
    std::uint32_t counter;
    std::array<std::uint8_t, 12> before_accumulator;
    CandidateResultAccumulator accumulator;
    std::array<std::uint8_t, 0xBC> before_prepass;
    PointConstructionVector prepass_points;
    std::array<std::uint8_t, 0xA4> remainder;
};
static_assert(std::is_standard_layout_v<FrameStorage> && std::is_trivially_copyable_v<FrameStorage>);
static_assert(offsetof(FrameStorage, points) == 0x30 && offsetof(FrameStorage, counter) == 0x70);
static_assert(offsetof(FrameStorage, accumulator) == 0x80 && offsetof(FrameStorage, prepass_points) == 0x158);
static_assert(sizeof(FrameStorage) == 0x208 && std::is_same_v<std::uint8_t, unsigned char>);
struct Frame {
    FrameStorage storage;
    std::span<std::uint8_t, 0x208> bytes;
    explicit Frame(const PointWorkerIncomingScratch& incoming)
        : bytes(reinterpret_cast<unsigned char*>(&storage), sizeof(storage)) {
        // All scalar members are unsigned. Their complete object representation
        // may be copied/inspected through unsigned char without type-punning.
        std::memcpy(&storage, incoming.data(), sizeof(storage));
    }
    std::uint32_t get(std::size_t offset) const { return word(bytes, offset); }
    void put(std::size_t offset, std::uint32_t value) {
        if (offset > bytes.size() || bytes.size() - offset < 4)
            throw UnsupportedPointWorkerPath("point-worker local DWORD store is unavailable");
        store(bytes, offset, value);
    }
    F s(std::size_t offset) const { return scalar(get(offset)); }
    F p(std::size_t offset) const { return pair({get(offset), get(offset + 4)}); }
    F v(std::size_t offset) const noexcept {
        F result; std::memcpy(&result, bytes.data() + offset, 16); return result;
    }
    void scalar_store(std::size_t offset, F value) noexcept { put(offset, low(value)); }
    void pair_store(std::size_t offset, F value) noexcept {
        const auto result = low_pair(value); put(offset, result[0]); put(offset + 4, result[1]);
    }
    void vector_store(std::size_t offset, F value) noexcept { std::memcpy(bytes.data() + offset, &value, 16); }
    PointWorkerVectorView vector_view(std::size_t offset) noexcept { return PointWorkerVectorView{bytes.data() + offset, 12}; }
    PointWorkerTraceView trace() noexcept { return PointWorkerTraceView{bytes.data() + 0xA0, 0x54}; }
    PointWorkerRayView ray() const noexcept { return PointWorkerRayView{bytes.data() + 0x100, 0x48}; }
    CandidatePointView centroid() noexcept { return CandidatePointView{bytes.data() + 0xA0, 0x50}; }
};

// Native signed magnitude idiom NEG/CMOVS, with modulo32 subtraction inputs.
std::uint32_t magnitude(std::uint32_t value) noexcept {
    const auto negated = 0u - value;
    return signed_bits(negated) < 0 ? value : negated;
}
std::uint32_t quantity(std::uint32_t numerator_base, std::int32_t denominator) {
    if (denominator <= 0) return 0x7FFFFFFFu;
    const auto numerator = numerator_base + raw(denominator) - 1u;
    const auto result = signed_bits(numerator) / denominator;
    return result >= 2 ? raw(result) : 1u;
}
std::uint32_t selector_mask(std::uint32_t selector) noexcept {
    switch (selector) {
    case 0: return 1;
    case 3: return 4;
    case 4: case 5: case 6: return 2;
    case 7: case 8: case 9: case 10: return 16;
    case 11: case 12: return 32;
    case 15: case 16: case 17: case 18: return 8;
    default: return 0;
    }
}

struct Worker : CandidateResultLiveInputs, PointWorkerProbeBindings, PointWorkerCallerStackBindings {
    CandidateResultRecord& original_candidate;
    ConstBytes reference;
    std::uint32_t timing;
    Frame frame;
    PointWorkerComponents components;
    PointWorkerEffects& effects;
    WrapperInstructionOperands* operands;
    std::uint32_t calculator_ordinal{};
    std::uint32_t probe_ordinal{};
    std::uint32_t metadata_header{};
    std::uint32_t selector_count{};
    std::optional<std::uint32_t> frame_base;
    std::array<std::uint8_t, 8> entry_prepare_arguments;
    bool entry_prepare_arguments_ready = false;
    bool entry_prepare_active = false;
    std::uint32_t original_candidate_address{};
    std::optional<CandidatePointConstView> reducing_point;
    PointConstructionVector& prepass_points;
    PointConstructionVector& points;
    CandidateResultAccumulator& accumulator;
    std::uint32_t& reduction_count;

    Worker(CandidateResultRecord& c, ConstBytes r, std::uint32_t t,
        const PointWorkerIncomingScratch& incoming, PointWorkerComponents algorithms,
        PointWorkerEffects& e, WrapperInstructionOperands* bindings)
        : original_candidate(c), reference(r), timing(t), frame(incoming),
        components(algorithms), effects(e), operands(bindings), prepass_points(frame.storage.prepass_points),
        points(frame.storage.points), accumulator(frame.storage.accumulator), reduction_count(frame.storage.counter) {}

    std::uint32_t global(std::uint32_t address) { return effects.global_word(address); }
    std::uint8_t global_byte(std::uint32_t address) { return effects.global_byte(address); }
    CandidateResultRecord& bound_candidate(std::uint32_t token) {
        return token == original_candidate_address ? original_candidate : effects.redirected_candidate(token);
    }
    static void require_separate(CandidatePointConstView point_view, const CandidateResultRecord& selected) {
        const auto p = reinterpret_cast<std::uintptr_t>(point_view.data());
        const auto c = reinterpret_cast<std::uintptr_t>(selected.data());
        if ((p >= c && p - c < selected.size()) || (c >= p && c - p < point_view.size()))
            throw UnsupportedPointWorkerPath("point/candidate overlap is outside the connected component contract");
    }
    CandidateResultRecord& current_candidate() { return bound_candidate(frame.get(0xC)); }
    CandidateResultRecord& accumulator_candidate() { return bound_candidate(word(accumulator, 0)); }
    std::uint32_t field(std::size_t offset) { return word(current_candidate(), offset); }
    std::uint32_t address(std::uint32_t offset_value) {
        if (!frame_base) frame_base = effects.frame_token();
        return *frame_base + offset_value;
    }
    template<std::size_t Size>
    std::optional<std::span<std::uint8_t, Size>> known_bytes(std::uint32_t token) {
        if (frame_base) {
            if constexpr (Size <= 8) {
                const auto delta = token - (*frame_base - 8u);
                if (entry_prepare_arguments_ready && delta <= 8u - Size) {
                    auto bytes = bind_bytes(token, static_cast<std::uint32_t>(Size));
                    return std::span<std::uint8_t, Size>{bytes.data(), Size};
                }
            }
            const auto delta = token - *frame_base;
            if (delta <= frame.bytes.size() - Size)
                return std::span<std::uint8_t, Size>{frame.bytes.data() + delta, Size};
        }
        const auto delta = token - original_candidate_address;
        if (delta <= original_candidate.size() - Size)
            return std::span<std::uint8_t, Size>{original_candidate.data() + delta, Size};
        return std::nullopt;
    }
    std::span<std::uint8_t> bind_bytes(PointScalarToken token, std::uint32_t count) override {
        if (!frame_base || !entry_prepare_arguments_ready)
            throw UnsupportedPointWorkerPath("caller argument window is not initialized");
        const auto delta = token - (*frame_base - 8u);
        if (delta > 8u || count > 8u - delta)
            throw UnsupportedPointWorkerPath("caller stack request exceeds its negative8-byte window");
        if (count == 0) return {};
        if (entry_prepare_active)
            return std::span<std::uint8_t>{entry_prepare_arguments}.subspan(delta, count);
        auto bytes = effects.current_caller_stack_bytes(token, count);
        if (bytes.size() != count)
            throw UnsupportedPointWorkerPath("actual caller stack binding has the wrong extent");
        return bytes;
    }
    PointWorkerVectorView vector_binding(std::uint32_t token) override {
        if (const auto known = known_bytes<12>(token)) return *known;
        return effects.redirected_vector(token);
    }
    PointWorkerTraceView trace_binding(std::uint32_t token) override {
        if (const auto known = known_bytes<0x54>(token)) return *known;
        return effects.redirected_trace(token);
    }
    PointWorkerProbeContext probe_context() {
        return {PointWorkerProbeContextView{frame.bytes.data() + 0x80, 0x10},
            *this, probe_ordinal++};
    }
    PointScalarToken process_environment() override { return effects.process_environment(); }
    std::uint32_t read_word(PointScalarToken object, std::uint32_t offset_value) override {
        return read(object, offset_value);
    }
    CandidateResultCounterView counter_view() override {
        const auto token = frame.get(0x50);
        if (const auto known = known_bytes<4>(token)) return *known;
        return effects.redirected_counter(token);
    }
    CandidateResultAccumulatorView accumulator_view() override {
        const auto token = frame.get(0x54);
        if (const auto known = known_bytes<0x1C>(token)) return *known;
        return effects.redirected_accumulator(token);
    }
    CandidateResultRecord& candidate_for_token(std::uint32_t token) override {
        auto& selected = bound_candidate(token);
        if (reducing_point) require_separate(*reducing_point, selected);
        return selected;
    }
    std::uint32_t entry_flags(CandidateResultRecord& selected) override { return read(word(selected, 4), 0xB0); }
    std::uint32_t read(std::uint32_t object, std::uint32_t offset) {
        if (const auto known = known_bytes<4>(object + offset)) return word(*known, 0);
        return effects.read_word(object, offset);
    }
    Bits2 read_pair(std::uint32_t object, std::uint32_t offset) {
        if (const auto known = known_bytes<8>(object + offset)) return {word(*known, 0), word(*known, 4)};
        return effects.read_pair(object, offset);
    }
    std::uint8_t read_byte(std::uint32_t object, std::uint32_t offset) {
        if (const auto known = known_bytes<1>(object + offset)) return (*known)[0];
        return effects.read_byte(object, offset);
    }
    void write_word(std::uint32_t object, std::uint32_t offset, std::uint32_t value) {
        if (auto known = known_bytes<4>(object + offset)) { store(*known, 0, value); return; }
        effects.write_word(object, offset, value);
    }
    std::uint16_t half_word(std::uint32_t object, std::uint32_t offset_value) {
        const auto lo = read_byte(object, offset_value);
        const auto hi = read_byte(object, offset_value + 1u);
        return static_cast<std::uint16_t>(static_cast<std::uint16_t>(lo) |
            (static_cast<std::uint16_t>(hi) << 8));
    }
    F read_float(std::uint32_t object, std::uint32_t offset) { return scalar(read(object, offset)); }
    F global_float(std::uint32_t address) { return scalar(global(address)); }
    std::uint32_t local_actor(std::uint32_t threshold = 0x3FFFFu) {
        const auto actor = read(global(0x424AFD68u), 0);
        if (actor != 0 && actor <= threshold)
            throw UnsupportedPointWorkerPath("low nonzero local-actor pointer is outside the ordinary worker");
        return actor;
    }
    std::uint32_t checked_index(std::uint32_t index) {
        if (index >= 65u) throw UnsupportedPointWorkerPath("worker entity index is outside the ordinary domain");
        return index;
    }
    void cache_ready(std::uint32_t cache_epoch) {
        const auto epoch = global(cache_epoch);
        if (signed_bits(epoch) > signed_bits(effects.thread_epoch()))
            throw UnsupportedPointWorkerPath("worker enters an unreconstructed TLS initializer");
    }
    std::uint32_t offset(std::uint32_t cache_epoch, std::uint32_t cached_offset) {
        cache_ready(cache_epoch); return global(cached_offset);
    }
    std::uint32_t offset_thread_first(std::uint32_t cache_epoch, std::uint32_t cached_offset) {
        const auto epoch = effects.thread_epoch();
        if (signed_bits(global(cache_epoch)) > signed_bits(epoch))
            throw UnsupportedPointWorkerPath("worker enters an unreconstructed TLS initializer");
        return global(cached_offset);
    }
    void environment(std::size_t scratch_offset) {
        const auto object = effects.process_environment();
        auto sum = read(object, 0xA8); sum += read(object, 0xA4);
        sum += read(object, 0xB8); sum += read(object, 0xBC); sum += read(object, 0x64);
        frame.put(scratch_offset, 0x20);
        if (sum != 0x20u) throw UnsupportedPointWorkerPath("worker trace environment is outside the corroborated ordinary path");
    }
    void release(PointConstructionVector& vector) {
        if (vector.begin == 0) return;
        auto token = vector.begin;
        auto bytes = vector.capacity - vector.begin;
        if (bytes >= 0x1000u) {
            const auto original = components.construction.read_word(token - 4u, 0);
            if ((token - 4u - original) >= 0x20u)
                throw UnsupportedPointWorkerPath("worker vector allocation header enters terminal failure");
            bytes += 0x23u; token = original;
        }
        components.construction.dispose_41da7be5(token, bytes);
    }
    const PointRayPrimitive& primitive(std::uint32_t selector) {
        const auto pose = field(0x134);
        const auto values = components.calculator.pose_primitives(current_candidate(), pose);
        if (selector >= values.size())
            throw UnsupportedPointWorkerPath("worker pose primitive cell is unavailable");
        return values[selector];
    }
    CandidatePointView point(std::uint32_t token) {
        if (const auto known = known_bytes<0x50>(token)) return *known;
        return CandidatePointView{components.construction.point_slot(token)};
    }
    void calculate(CandidatePointView point_view, ConstBytes origin, std::uint8_t option,
                   PointWorkerCalculatorSite site) {
        const auto ordinal = calculator_ordinal++;
        const auto& scratch = components.calculator_scratch.incoming(site, ordinal);
        auto& selected = current_candidate();
        require_separate(CandidatePointConstView{point_view}, selected);
        calculate_point_ordinary(point_view, selected, origin, option, scratch, components.calculator);
    }
    void reduce(CandidatePointConstView point_view) {
        reducing_point = point_view;
        CandidateResultOutcome outcome;
        try { outcome = reduce_candidate_result(*this, point_view, components.reducer_profile); }
        catch (...) { reducing_point.reset(); throw; }
        reducing_point.reset();
        if (outcome == CandidateResultOutcome::UnsupportedProfileIndex)
            throw UnsupportedPointWorkerPath("worker reducer enters a terminal profile-index path");
    }
    void generate(const PointRayPrimitive& shape, std::uint32_t kind,
        PointConstructionVector& output, ConstBytes origin) {
        const auto radius = scalar(word(shape, 0x48));
        if (above_equal(_mm_setzero_ps(), radius))
            construct_box_points_ordinary(shape, output, origin, components.construction);
        else if (kind == 1)
            construct_capsule_points_ordinary(shape, current_candidate(), output, origin, 0, components.construction);
        else if ((kind & 0xFFFFFFFCu) == 4u)
            construct_endpoint_points_ordinary(shape, output, components.construction);
        else construct_reference_points_ordinary(shape, current_candidate(), output, origin, components.construction);
    }
    void reference_probe();
    std::uint32_t collision_offset(std::size_t format_scratch);
    void collision_bounds(std::uint32_t actor);
    bool ready_local_state();
    void movement_reference();
    void select_rows();
    void configure_reduction();
    bool history_exemption();
    bool evaluate_row(std::uint32_t selector);
    void spatial_point();
    bool prefer(CandidatePointConstView next, CandidatePointConstView old,
        bool special, bool relaxed_quantity, std::optional<std::uint32_t> general_previous = std::nullopt);
    void run();
};

std::uint32_t Worker::collision_offset(std::size_t format_scratch) {
    auto collision = offset(0x424FDDA0u, 0x425006E8u);
    if (collision == 0) {
        // Constant folding of the native local XOR strings. The final key
        // bytes also remain in the shared frame's later Ray padding.
        static constexpr char member[16] = "m_Collision";
        static constexpr char table[16] = "DT_BaseEntity";
        static constexpr char format[16] = "%s %s %s is 0\n";
        std::memcpy(frame.bytes.data() + 0x80, member, 16);
        std::memcpy(frame.bytes.data() + 0x30, table, 16);
        std::memcpy(frame.bytes.data() + 0x50, member, 16);
        std::memcpy(frame.bytes.data() + 0x70, format, 16);
        frame.vector_store(0x100, lanes(0x64825B07u, 0x23695A6Eu, 0x671B4784u, 0x6FCA658Fu));
        frame.put(format_scratch, address(0x100)); frame.put(format_scratch + 4u, 0);
        effects.format_41bc0660(Bytes{frame.bytes}.subspan(0x70, 16),
            Bytes{frame.bytes}.subspan(0x50, 16), Bytes{frame.bytes}.subspan(0x30, 16),
            Bytes{frame.bytes}.subspan(0x80, 16));
        collision = global(0x425006E8u);
    }
    return collision;
}

void Worker::collision_bounds(std::uint32_t actor) {
    const auto collision = collision_offset(0x168);
    frame.put(0x38, read(actor, collision + 0x10u));
    frame.pair_store(0x30, pair(read_pair(actor, collision + 8u)));
    frame.put(0x58, read(actor, collision + 0x1Cu));
    frame.pair_store(0x50, pair(read_pair(actor, collision + 0x14u)));
}

void Worker::reference_probe() {
    frame.put(0x180, word(reference, 8));
    frame.put(0x178, word(reference, 0)); frame.put(0x17C, word(reference, 4));
    if (global_byte(0x424B1C9Cu) != 0) return;
    const auto actor = field(0);
    const auto metadata_offset = offset_thread_first(0x424B03A8u, 0x424F4AE8u);
    if (metadata_offset == 0) throw UnsupportedPointWorkerPath("worker probe metadata cache is uninitialized");
    const auto cell = read(actor, metadata_offset);
    const auto metadata = cell == 0 ? 0u : read(cell, 0);
    const auto selector_actor = field(0);
    const auto selector_offset = offset_thread_first(0x424F46DCu, 0x424F4ABCu);
    const auto selector = read(selector_actor, selector_offset);
    const auto relative = read(metadata, 0xB0);
    const auto proposed = metadata + relative + selector * 12u;
    const auto available = read(metadata, 0xAC);
    const auto header = signed_bits(available) < signed_bits(selector) ? 0u : proposed;
    frame.put(0x18C, header);
    if (global_byte(0x425009E9u) != 0) {
        const auto local = local_actor();
        const auto origin = offset(0x424FD7ACu, 0x424F4B24u);
        frame.scalar_store(0x180, _mm_add_ss(read_float(local, origin + 8u), scalar(0x42800000u)));
    }
    auto speed = global_float(0x42502BD4u); speed = _mm_mul_ss(speed, speed);
    auto other = global_float(0x425030A8u); other = _mm_mul_ss(other, other);
    other = _mm_add_ss(other, speed);
    if (above(other, scalar(0x42C80000u))) {
        frame.vector_store(0x1A0, pair({global(0x42505208u), global(0x4250520Cu)}));
    } else {
        const auto local = local_actor();
        const auto origin = offset(0x424FD7ACu, 0x424F4B24u);
        const auto local_xy = pair(read_pair(local, origin));
        const auto entry_xy = pair(read_pair(field(4), 0));
        auto difference = _mm_sub_ps(local_xy, entry_xy);
        auto squared = _mm_mul_ps(difference, difference);
        auto length = _mm_add_ss(_mm_shuffle_ps(squared, squared, 0x55), squared);
        length = _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), length));
        length = _mm_add_ss(length, scalar(0x34000000u));
        auto reciprocal = _mm_div_ss(scalar(0x3F800000u), length);
        reciprocal = _mm_shuffle_ps(reciprocal, reciprocal, 0);
        frame.vector_store(0x1A0, _mm_mul_ps(reciprocal, difference));
    }
    const auto filter_actor = local_actor(0xFFFu);
    effects.construct_filter_41b7fca0(
        std::span<std::uint8_t, 0x10>{frame.bytes.data() + 0x1F8, 0x10}, filter_actor, 8, 0);
    const auto filter = address(0x1F8);
    frame.vector_store(0xB0, _mm_setzero_ps()); frame.vector_store(0xA0, _mm_setzero_ps());
    frame.put(0xC0, 0); frame.vector_store(0xCC, lanes(0x3F800000u, 0, 0, 0));
    frame.vector_store(0xE4, _mm_setzero_ps());
    collision_bounds(local_actor());
    frame.put(0x80, address(0x30)); frame.put(0x84, address(0x50));
    frame.put(0x88, filter); frame.put(0x8C, address(0xA0));
    frame.put(0x78, frame.get(0x180)); frame.pair_store(0x70, frame.p(0x178));
    const auto entry = field(4);
    const auto origin_xy = pair(read_pair(entry, 0));
    frame.vector_store(0x10, origin_xy);
    frame.vector_store(0x1D0, _mm_shuffle_ps(origin_xy, origin_xy, 0x55));
    const auto entry_height = read_float(entry, 0xA0);
    const auto entry_z = read_float(entry, 8);
    frame.scalar_store(0x40, _mm_add_ss(entry_height, entry_z));
    frame.put(0x16C, 0); frame.put(0x168, 0); frame.put(0x170, 0);
    frame.put(0x164, 0x7F7FFFFFu);
    auto probe_offset = 0xFFFFFFB8u;
    for (;;) {
        frame.put(0xFC, probe_offset);
        auto vector = pair({global(0x42505278u + probe_offset), global(0x4250527Cu + probe_offset)});
        vector = _mm_mul_ps(vector, frame.v(0x1A0));
        auto squared = _mm_mul_ps(vector, vector);
        auto length_squared = _mm_add_ss(_mm_shuffle_ps(squared, squared, 0x55), squared);
        auto estimate = _mm_rsqrt_ss(_mm_move_ss(_mm_setzero_ps(), length_squared));
        auto product = _mm_mul_ss(length_squared, estimate);
        auto length = _mm_mul_ss(product, scalar(0xBF000000u));
        product = _mm_mul_ss(product, estimate);
        product = _mm_add_ss(product, scalar(0xC0400000u));
        length = _mm_mul_ss(length, product);
        auto mask = _mm_cmplt_ss(_mm_and_ps(length_squared, abs_mask()), scalar(0x00800000u));
        length = _mm_andnot_ps(mask, length);
        estimate = _mm_mul_ss(estimate, scalar(0xBF000000u));
        estimate = _mm_mul_ss(estimate, product);
        const auto defined = !equal_or_unordered(length, _mm_setzero_ps());
        vector = _mm_mul_ps(vector, lanes(0x41F00000u, 0x41F00000u, 0, 0));
        auto displacement = _mm_mul_ps(_mm_shuffle_ps(estimate, estimate, 0), vector);
        const auto integer_mask = defined ? 0xFFFFFFFFu : 0u;
        displacement = _mm_and_ps(lanes(integer_mask, integer_mask, 0, 0), displacement);
        frame.pair_store(0x100, _mm_add_ps(displacement, frame.p(0x70)));
        frame.put(0x108, frame.get(0x78));
        if (operands) effects.probe_baseline_414b3fc0(probe_context(),
            frame.vector_view(0x70), frame.vector_view(0x100), 1, *operands);
        else effects.probe_414b3fc0(probe_context(),
            frame.vector_view(0x70), frame.vector_view(0x100), 1);
        const auto previous_xy = frame.p(0xAC);
        const auto previous_z = frame.s(0xB4);
        auto delta_z = _mm_sub_ss(frame.s(0x40), previous_z);
        auto delta_xy = _mm_sub_ps(frame.v(0x10), previous_xy);
        frame.pair_store(0x110, delta_xy); frame.scalar_store(0x118, delta_z);
        delta_xy = _mm_mul_ps(delta_xy, delta_xy);
        auto norm = _mm_add_ss(_mm_shuffle_ps(delta_xy, delta_xy, 0x55), delta_xy);
        norm = _mm_add_ss(norm, _mm_mul_ss(delta_z, delta_z));
        frame.bytes[0x145] = static_cast<std::uint8_t>(!equal_or_unordered(norm, _mm_setzero_ps()));
        frame.pair_store(0x130, _mm_setzero_ps()); frame.put(0x140, 0); frame.put(0x138, 0);
        frame.bytes[0x144] = 1;
        frame.vector_store(0x1E0, previous_xy); frame.pair_store(0x100, previous_xy);
        frame.scalar_store(0x190, previous_z); frame.scalar_store(0x108, previous_z);
        frame.pair_store(0x120, _mm_setzero_ps()); frame.put(0x128, 0);
        environment(0x158);
        const auto trace = operands ? operands->instruction_operand_word(0x414A6B12u) : 0x53267404u;
        frame.put(0x158, trace);
        const auto trace_filter = frame.get(0x88);
        frame.put(0x2C, trace_filter);
        const auto output_token = frame.get(0x8C);
        frame.put(0x6C, output_token);
        effects.trace_virtual14(trace, frame.ray(), 0x0201400Bu, trace_filter, trace_binding(output_token));
        if (equal_or_unordered(scalar(0x3F800000u), frame.s(0xCC)) || frame.get(0xEC) == field(0)) {
            frame.pair_store(0x168, frame.v(0x1E0)); frame.put(0x170, frame.get(0x190));
            break;
        }
        auto x = _mm_sub_ss(frame.s(0xAC), frame.s(0x10));
        auto y = _mm_sub_ss(frame.s(0xB0), frame.s(0x1D0));
        auto z = _mm_sub_ss(frame.s(0xB4), frame.s(0x40));
        x = _mm_mul_ss(x, x); y = _mm_mul_ss(y, y);
        y = _mm_add_ss(y, x); z = _mm_mul_ss(z, z); z = _mm_add_ss(z, y);
        auto distance = _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), z));
        if (!above_equal(distance, frame.s(0x164))) {
            frame.pair_store(0x168, frame.v(0x1E0)); frame.put(0x170, frame.get(0x190));
            frame.scalar_store(0x164, distance);
        }
        probe_offset = frame.get(0xFC) + 8u;
        if (probe_offset == 0) break;
    }
    if (equal_or_unordered(frame.s(0x168), frame.s(0x178)) &&
        equal_or_unordered(frame.s(0x17C), frame.s(0x16C)) &&
        equal_or_unordered(frame.s(0x180), frame.s(0x170))) return;

    const auto live_header = frame.get(0x18C);
    const auto row_offset = read(live_header, 8);
    constexpr std::array<std::uint32_t, 4> selectors{0, 3, 7, 8};
    for (std::size_t i = 0; i < selectors.size(); ++i) {
        const auto count = read(live_header, 4);
        const auto selected_offset = i == 3 ? read(live_header, 8) : row_offset;
        const auto row = signed_bits(count) >= signed_bits(selectors[i]) ?
            live_header + selected_offset + selectors[i] * 68u : 0u;
        frame.put(0x100 + i * 8u, row); frame.put(0x104 + i * 8u, selectors[i]);
    }
    prepass_points = {};
    const auto context = effects.context_41343b20(field(0x4C));
    frame.put(0xFC, context);
    std::uint32_t row_index = 0;
    while (row_index != 4u) {
        const auto i = row_index;
        const auto row = frame.get(0x100 + i * 8u);
        frame.put(0x6C, row);
        auto selected = frame.get(0x104 + i * 8u);
        auto config = field(0x58);
        const auto convar = global(0x42500A10u);
        frame.put(0x2C, row_index);
        if (convar != 0) {
            frame.put(0x40, config); frame.put(0x10, selected);
            const auto setting = effects.integer_virtual34(convar).eax;
            selected = frame.get(0x10); row_index = frame.get(0x2C); config = frame.get(0x40);
            if (selected != 0 && setting != 0) { ++row_index; continue; }
        }
        const auto bit = selector_mask(selected);
        if ((config & bit) == 0) { ++row_index; continue; }
        const auto& shape = primitive(selected);
        const auto origin = ConstBytes{frame.vector_view(0x178)};
        if (above_equal(_mm_setzero_ps(), scalar(word(shape, 0x48))))
            construct_box_points_ordinary(shape, prepass_points, origin, components.construction);
        else generate(shape, read(frame.get(0x6C), 4), prepass_points, origin);
        auto next = prepass_points.begin;
        frame.put(0x40, prepass_points.end);
        while (next != frame.get(0x40)) {
            frame.put(0x10, next);
            auto value = point(next);
            calculate(CandidatePointView{value}, ConstBytes{frame.vector_view(0x168)}, 1,
                PointWorkerCalculatorSite::ReferencePrepass);
            const auto current_point = frame.get(0x10);
            next = current_point + 0x50u;
            if (point(current_point)[0x20] == 0) continue;
            const auto kind = read(frame.get(0x6C), 4);
            const auto offset_value = kind == 1 ? 0x54u : kind == 3 ? 0x58u :
                kind == 6 ? 0x60u : kind == 7 ? 0x5Cu : 0u;
            if (offset_value != 0) {
                const auto counter = global(0x424F4B7Cu);
                const auto live_context = frame.get(0xFC);
                write_word(live_context, offset_value, counter);
                if (kind == 3) {
                    write_word(live_context, 0x74, counter);
                    auto z = _mm_sub_ss(frame.s(0x170), frame.s(0x180));
                    auto xy = _mm_sub_ps(frame.p(0x168), frame.p(0x178));
                    const auto zsq = _mm_mul_ss(z, z);
                    const auto xysq = _mm_mul_ps(xy, xy);
                    auto length = _mm_add_ss(_mm_shuffle_ps(xysq, xysq, 0x55), zsq);
                    length = _mm_add_ss(length, xysq);
                    length = _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), length));
                    length = _mm_add_ss(length, scalar(0x34000000u));
                    auto reciprocal = _mm_div_ss(scalar(0x3F800000u), length);
                    xy = _mm_mul_ps(_mm_unpacklo_ps(reciprocal, reciprocal), xy);
                    z = _mm_mul_ss(reciprocal, z);
                    const auto pair_bits = low_pair(xy);
                    write_word(live_context, 0x78, pair_bits[0]);
                    write_word(live_context, 0x7C, pair_bits[1]);
                    write_word(live_context, 0x80, low(z));
                }
            }
            break;
        }
        prepass_points.end = prepass_points.begin;
        row_index = frame.get(0x2C) + 1u;
    }
    release(prepass_points);
}

bool Worker::ready_local_state() {
    const auto local = local_actor();
    const auto handle_offset = offset(0x424FD7A8u, 0x424B0020u);
    const auto object = effects.object_413130e0(local + handle_offset);
    if (object == 0) return false;
    const auto first = offset(0x425009B8u, 0x42500928u);
    if (signed_bits(read(object, first)) <= 0) return false;
    const auto enabled = offset(0x42500A04u, 0x425009A8u);
    if (read_byte(object, enabled) == 0) return false;
    const auto second = offset(0x42500920u, 0x42500970u);
    if (signed_bits(read(object, second)) <= 0) return false;
    const auto timing_object = global(0x4223CA04u);
    const auto interval = read_float(timing_object, 0x20);
    const auto shared_epoch = effects.thread_epoch();
    const auto tick_epoch = global(0x424B03BCu);
    if (signed_bits(tick_epoch) > signed_bits(shared_epoch))
        throw UnsupportedPointWorkerPath("worker enters an unreconstructed tick TLS initializer");
    const auto ticks_offset = global(0x424B03D4u);
    const auto ticks = integer(read(local, ticks_offset));
    if (signed_bits(global(0x425009A4u)) > signed_bits(shared_epoch))
        throw UnsupportedPointWorkerPath("worker enters an unreconstructed timing TLS initializer");
    const auto value_offset = global(0x42500958u);
    const auto elapsed = _mm_mul_ss(interval, ticks);
    const auto limit = read_float(object, value_offset);
    return above_equal(elapsed, limit);
}

void Worker::movement_reference() {
    if (global_byte(0x42501CB4u) != 0) return;
    if (ready_local_state()) return;
    const auto info = effects.object_41b70940(local_actor());
    if (read_byte(info, 0) != 2) return;
    effects.prepare_candidate_4148ec00(current_candidate());
    auto profile = global(0x424F639Cu);
    const auto nested = read(profile, 0x5D64);
    const auto profile_index = read(nested, 0x2CC);
    if (profile_index >= 16u) throw UnsupportedPointWorkerPath("worker movement profile index is unsupported");
    const auto profile_delta = profile_index * 0xA30u;
    const auto selector = read_byte(profile, profile_delta + 0x66DEu);
    if (read_byte(profile, profile_delta + (selector == 0 ? 0x66DCu : 0x66DDu)) == 0) return;
    const auto local_for_flags = local_actor();
    const auto flags_offset = offset(0x424B0408u, 0x424F6398u);
    if ((read_byte(local_for_flags, flags_offset) & 1u) == 0) return;

    if (global_byte(0x42505215u) == 0 && global_byte(0x424B1C9Du) != 0 &&
        global_byte(0x425009E9u) == 0 && signed_bits(global(0x4250527Cu)) > 0) {
        bool no_count = true;
        std::uint32_t count = 0;
        if (global_byte(0x42500974u) != 0 && effects.condition_414f2240()) {
            if (global_byte(0x425009DCu) != 0) {
                count = global(0x4250367Cu);
                const auto local = local_actor();
                const auto tick_offset = offset(0x424B03BCu, 0x424B03D4u);
                count -= read(local, tick_offset);
            } else count = global(0x425057F4u);
            no_count = false;
        }
        const auto control = global(0x424FDD5Cu);
        if (read_byte(control, 0x14) != 0) {
            const auto maximum = read(control, 0xC);
            if (no_count || signed_bits(count) <= signed_bits(maximum)) count = maximum;
            no_count = false;
        }
        if (!no_count && signed_bits(count - 1u) <= signed_bits(global(0x4250527Cu))) return;
    }
    const auto history = global(0x424B004Cu);
    const auto actor_index = checked_index(effects.index_virtual28(field(0)));
    if (read(history, actor_index * 0x10940u + 0x10u) == 0) return;
    (void)effects.context_41343b20(field(0x4C));
    frame.put(0x180, word(reference, 8));
    frame.pair_store(0x178, pair({word(reference, 0), word(reference, 4)}));
    frame.pair_store(0x168, _mm_setzero_ps()); frame.put(0x170, 0);
    bool fast = false;
    if (global_byte(0x425009E9u) == 0) {
        const auto local = local_actor();
        const auto velocity = offset(0x424F6640u, 0x424B0010u);
        auto squared = pair(read_pair(local, velocity)); squared = _mm_mul_ps(squared, squared);
        squared = _mm_add_ss(_mm_shuffle_ps(squared, squared, 0x55), squared);
        fast = above_equal(squared, scalar(0x41C80000u));
    }
    if (!fast) {
        const auto control = global(0x424B03CCu);
        if ((read(control, 0x30) & 4u) != 0) return;
        const auto local = local_actor();
        const auto scalar_offset = offset(0x424F4AB4u, 0x424F63D8u);
        const auto value = read_float(local, scalar_offset);
        if (above_equal(scalar(0x3CCCCCCDu), value)) return;
        const auto adjustment = global(0x424B040Cu);
        if (above_equal(value, read_float(adjustment, 0x230))) return;
        frame.scalar_store(0x180, _mm_add_ss(frame.s(0x180), scalar(0x42800000u)));
        effects.adjust_reference_41473980(current_candidate(), reference, frame.vector_view(0x178),
            frame.vector_view(0x168), 0);
        return;
    }
    if ((global(0x424F4B10u) & 0x618u) == 0) return;
    cache_ready(0x424B03B4u);
    const auto filter_actor = local_actor(0xFFFu);
    effects.construct_filter_41b7fca0(
        std::span<std::uint8_t, 0x10>{frame.bytes.data() + 0x1F8, 0x10}, filter_actor, 8, 0);
    const auto filter = address(0x1F8);
    frame.vector_store(0xB0, _mm_setzero_ps()); frame.vector_store(0xA0, _mm_setzero_ps());
    frame.put(0xC0, 0); frame.vector_store(0xCC, lanes(0x3F800000u, 0, 0, 0));
    frame.vector_store(0xE4, _mm_setzero_ps());
    const auto bounds_actor = local_actor();
    const auto collision = collision_offset(0x158);
    const auto origin_actor = local_actor();
    frame.put(0x10, origin_actor);
    const auto origin_offset = offset(0x424FD7ACu, 0x424F4B24u);
    const auto adjustment = global(0x424B040Cu);
    auto z = read_float(origin_actor, origin_offset + 8u);
    z = _mm_sub_ss(z, read_float(adjustment, 0x21C));
    auto xy = pair(read_pair(origin_actor, origin_offset));
    xy = _mm_sub_ps(xy, pair(read_pair(adjustment, 0x214)));
    const auto xysq = _mm_mul_ps(xy, xy);
    auto squared = _mm_add_ss(_mm_shuffle_ps(xysq, xysq, 0x55), _mm_mul_ss(z, z));
    squared = _mm_add_ss(squared, xysq);
    if (!above(squared, _mm_setzero_ps())) {
        const auto local = local_actor(); frame.put(0x10, local);
        const auto velocity = offset(0x424F6640u, 0x424B0010u);
        xy = pair(read_pair(local, velocity));
        z = read_float(local, velocity + 8u);
        const auto vxysq = _mm_mul_ps(xy, xy);
        squared = _mm_add_ss(_mm_mul_ss(z, z), vxysq);
        squared = _mm_add_ss(_mm_shuffle_ps(vxysq, vxysq, 0x55), squared);
    }
    auto length = _mm_sqrt_ss(squared);
    length = _mm_add_ss(length, scalar(0x34000000u));
    auto reciprocal = _mm_div_ss(scalar(0x3F800000u), length);
    z = _mm_mul_ss(z, reciprocal);
    xy = _mm_mul_ps(_mm_shuffle_ps(reciprocal, reciprocal, 0), xy);
    frame.pair_store(0x168, xy); frame.scalar_store(0x170, z);
    auto reference_z = scalar(word(reference, 8));
    auto reference_xy = pair({word(reference, 0), word(reference, 4)});
    frame.vector_store(0x10, reference_xy);
    auto upper = pair(read_pair(bounds_actor, collision + 0x14u));
    auto displacement = _mm_mul_ps(_mm_shuffle_ps(upper, upper, 0), xy);
    frame.pair_store(0x178, _mm_add_ps(reference_xy, displacement));
    auto lower_z = read_float(bounds_actor, collision + 0x10u);
    auto height = _mm_add_ss(lower_z, scalar(0x41000000u));
    auto ray_z = _mm_mul_ss(scalar(0x3F000000u), height);
    ray_z = _mm_add_ss(ray_z, reference_z);
    z = _mm_mul_ss(z, upper);
    reference_z = _mm_add_ss(reference_z, z);
    frame.scalar_store(0x180, reference_z);
    const auto lower = pair(read_pair(bounds_actor, collision + 8u));
    frame.vector_store(0x40, lower);
    frame.pair_store(0x110, displacement); frame.scalar_store(0x118, z);
    const auto displacement_sq = _mm_mul_ps(displacement, displacement);
    auto ray_squared = _mm_add_ss(_mm_mul_ss(z, z), displacement_sq);
    ray_squared = _mm_add_ss(_mm_shuffle_ps(displacement_sq, displacement_sq, 0x55), ray_squared);
    lower_z = _mm_mul_ss(lower_z, scalar(0xBF000000u));
    lower_z = _mm_add_ss(lower_z, scalar(0x40800000u));
    auto extent_sq = _mm_mul_ss(lower_z, lower_z);
    frame.put(0x140, 0);
    frame.bytes[0x145] = static_cast<std::uint8_t>(!equal_or_unordered(ray_squared, _mm_setzero_ps()));
    auto extents = _mm_sub_ps(upper, lower);
    extents = _mm_mul_ps(extents, lanes(0x3F000000u, 0x3F000000u, 0, 0));
    frame.pair_store(0x130, extents);
    const auto extents_sq = _mm_mul_ps(extents, extents);
    extent_sq = _mm_add_ss(extent_sq, extents_sq);
    extent_sq = _mm_add_ss(_mm_shuffle_ps(extents_sq, extents_sq, 0x55), extent_sq);
    frame.scalar_store(0x138, lower_z);
    frame.bytes[0x144] = static_cast<std::uint8_t>(below_double(
        static_cast<double>(std::bit_cast<float>(low(extent_sq))),
        std::bit_cast<double>(std::uint64_t{0x3EB0C6F7A0B5ED8Dull})));
    upper = _mm_add_ps(upper, lower);
    auto ray_xy = _mm_mul_ps(lanes(0x3F000000u, 0x3F000000u, 0, 0), upper);
    ray_xy = _mm_add_ps(ray_xy, frame.v(0x10));
    frame.pair_store(0x100, ray_xy); frame.scalar_store(0x108, ray_z);
    frame.pair_store(0x120, _mm_mul_ps(upper, lanes(0xBF000000u, 0xBF000000u, 0, 0)));
    frame.scalar_store(0x128, _mm_mul_ss(height, scalar(0xBF000000u)));
    // The second trace's inline opaque constants are also stored in local80.
    environment(0x80);
    const auto trace = operands ? operands->instruction_operand_word(0x414A7D78u) : 0x53267404u;
    frame.put(0x80, trace);
    effects.trace_virtual14(trace, frame.ray(), 0x0200400Bu, filter, frame.trace());
    const bool collided = above(scalar(0x3F800000u), frame.s(0xCC)) ||
        frame.bytes[0xD6] != 0 || frame.bytes[0xD7] != 0;
    if (collided) {
        frame.pair_store(0x178, frame.p(0xAC)); frame.put(0x180, frame.get(0xB4));
    }
    effects.adjust_reference_41473980(current_candidate(), reference, frame.vector_view(0x178),
        frame.vector_view(0x168), static_cast<std::uint32_t>(!collided));
}

void Worker::select_rows() {
    const auto initial_convar = global(0x42500A10u);
    selector_count = 0;
    frame.put(0x188, 0);
    std::uint32_t override_word = 0;
    if (initial_convar != 0) {
        const auto result = effects.integer_virtual34(initial_convar);
        override_word = (result.edx & 0xFFFFFF00u) | static_cast<std::uint32_t>(result.eax != 0);
    }
    frame.put(0x40, override_word);
    constexpr std::array<std::uint32_t, 14> selectors{3, 4, 6, 0, 8, 7, 10, 9, 12, 11, 15, 17, 16, 18};
    for (const auto selector : selectors) {
        if (signed_bits(selector) >= signed_bits(read(frame.get(0x19C), 4))) continue;
        bool accept = false;
        if ((override_word & 0xFFu) != 0) accept = selector == 0;
        else {
            if (selector == 8 && read_byte(field(4), 0xA5) != 0 &&
                signed_bits(frame.get(0x188)) > 0) break;
            const auto config = field(0x58);
            frame.put(0x10, config);
            const auto convar = global(0x42500A10u);
            if (convar != 0) {
                const auto value = effects.integer_virtual34(convar).eax;
                override_word = frame.get(0x40);
                if (selector != 0 && value != 0) continue;
            }
            accept = (frame.get(0x10) & selector_mask(selector)) != 0;
        }
        if (accept) {
            const auto count = frame.get(0x188);
            frame.put(0x100 + count * 4u, selector);
            frame.put(0x188, count + 1u);
        }
    }
    selector_count = frame.get(0x188);
}

bool Worker::history_exemption() {
    // The native cold branch captures the accumulator's candidate token in EDI
    // and keeps that object across its actual helper calls.
    auto& selected = accumulator_candidate();
    const auto entry = word(selected, 4);
    if ((read_byte(entry, 0xB1) & 1u) != 0) return true;
    auto speed = pair(read_pair(entry, 0x18)); speed = _mm_mul_ps(speed, speed);
    speed = _mm_add_ss(_mm_shuffle_ps(speed, speed, 0x55), speed);
    speed = _mm_sqrt_ss(_mm_move_ss(_mm_setzero_ps(), speed));
    if (below(speed, scalar(0x40000000u))) return false;
    if ((word(selected, 0xE4) - 1u) > 1u) return false;
    if (effects.condition_41b8ad90()) return true;
    const auto index = effects.index_virtual28(word(selected, 0));
    const auto context = effects.context_41343b20(index);
    if (context == 0) return false;
    if (read(context, 0xB0) == 0) return false;
    if (signed_bits(read(context, 0x14)) <= 0) return false;
    frame.put(0x10, context);
    const auto history = global(0x424B004Cu);
    const auto candidate_index = checked_index(word(selected, 0x4C));
    auto selected_time = global(0x424B1C74u); selected_time += global(0x424F4B7Cu);
    const auto history_time = read(history, candidate_index * 0x10940u + 0x10930u);
    if (signed_bits(selected_time) <= signed_bits(history_time)) selected_time = history_time;
    const auto delta = selected_time - read(frame.get(0x10), 0x4C);
    const auto selected_history = effects.history_413341e0(delta, candidate_index);
    if (selected_history < 0) return true;
    if (effects.history_4135f0e0(frame.get(0x10), raw(selected_history)) == 0) return true;
    const auto final_context = frame.get(0x10);
    auto first = _mm_cvtsi32_sd(_mm_setzero_pd(), signed_bits(read(final_context, 0x10)));
    const auto second = _mm_cvtsi32_sd(_mm_setzero_pd(), signed_bits(read(final_context, 0x14)));
    first = _mm_mul_sd(first, _mm_set_sd(100.0));
    first = _mm_div_sd(first, second);
    return !below_double(_mm_cvtsd_f64(first), 90.0);
}

void Worker::configure_reduction() {
    // Accumulator, counter and vector are actual frame members. Raw retained
    // views observe component writes immediately, including during exceptions.
    const auto adjustment = global(0x424B040Cu);
    const auto parameters = global(0x42505204u);
    const auto identifier = global(0x425051E0u);
    const auto returned = effects.policy_4139cbe0_return_bits(adjustment, identifier, parameters, 0);
    frame.put(0x1C4, returned);
    frame.put(0x80, frame.get(0xC));
    const auto adjusted = _mm_add_ss(scalar(returned), scalar(0x3BA3D70Au));
    const auto live_adjustment = global(0x424B040Cu);
    bool first_policy = above_equal(adjusted, read_float(live_adjustment, 0xE8));
    if (!first_policy) {
        const auto live_identifier = global(0x425051E0u);
        const auto current_offset = offset(0x424B03B4u, 0x424B0028u);
        if (half_word(live_identifier, current_offset) == 9) {
            const auto object = effects.object_41b70930(local_actor());
            first_policy = object != 0 && read_byte(object, 0x109) != 0;
        }
    }
    accumulator[4] = static_cast<std::uint8_t>(first_policy); frame.bytes[0x84] = accumulator[4];
    const auto secondary_parameters = global(0x42505204u);
    bool relaxed = false;
    if (above(scalar(0x3F000000u), read_float(secondary_parameters, 0xDC)) &&
        global_byte(0x42500974u) != 0) {
        const auto profile = global(0x424F639Cu);
        const auto selector = read_byte(profile, 0xC7E);
        if (read_byte(profile, selector == 0 ? 0xC7Cu : 0xC7Du) != 0) {
            const auto first = global(0x425057F4u);
            const auto second = global(0x42500660u);
            if (signed_bits(first) > 0 && signed_bits(second) > 0) relaxed = true;
            else if (global_byte(0x42501CB4u) != 0) relaxed = true;
            else {
                const auto value = global(0x42505854u);
                const auto shared = global(0x4223F428u);
                relaxed = signed_bits(value) > signed_bits(read(shared, 0x4D34));
            }
        }
    }
    if (!relaxed) relaxed = ready_local_state();
    accumulator[5] = static_cast<std::uint8_t>(relaxed); frame.bytes[0x85] = accumulator[5];
    accumulator[6] = 0; accumulator[7] = 0; frame.bytes[0x86] = 0; frame.bytes[0x87] = 0;
    auto profile = global(0x424F639Cu);
    auto nested = read(profile, 0x1012C);
    auto index = read(nested, 0x2CC);
    if (index >= 16u) throw UnsupportedPointWorkerPath("worker reduction profile index is unsupported");
    auto delta = index * 0x5D8u;
    auto base = profile + delta + 0x10198u;
    const auto selected = read_byte(profile, delta + 0x10624u);
    accumulator[8] = static_cast<std::uint8_t>(read(base, selected * 4u + 0x484u) == 1u);
    frame.bytes[0x88] = accumulator[8];
    for (std::size_t i = 0xC; i < accumulator.size(); ++i) accumulator[i] = 0;
    frame.vector_store(0x8C, _mm_setzero_ps());
    const auto mode_selector = read_byte(profile, delta + 0x10324u);
    const auto mode = read(base, mode_selector * 4u + 0x184u);
    bool assign_mode = mode != 0;
    if (assign_mode) {
        const auto choice = read_byte(base, 0x294);
        if (read(base, choice * 4u + 0x28Cu) != 0) {
            const auto low_choice = static_cast<std::uint32_t>(choice != 0);
            const bool inspect_history = (read_byte(base + 0x1D0u, low_choice * 4u + 0xBCu) & 1u) != 0;
            if (inspect_history && history_exemption()) assign_mode = false;
            else {
                profile = global(0x424F639Cu);
                nested = read(profile, 0x1012C); index = read(nested, 0x2CC);
                if (index >= 16u) throw UnsupportedPointWorkerPath("worker live reduction profile index is unsupported");
                delta = index * 0x5D8u; base = profile + delta;
                const auto live_choice = read_byte(profile, delta + 0x1042Cu);
                if ((read_byte(base, live_choice * 4u + 0x10424u) & 2u) != 0 &&
                    (read_byte(word(accumulator_candidate(), 4), 0xB0) & 1u) != 0) assign_mode = false;
            }
        }
    }
    if (assign_mode) {
        accumulator[6] = static_cast<std::uint8_t>(mode == 2u);
        accumulator[7] = static_cast<std::uint8_t>(mode == 1u);
        frame.bytes[0x86] = accumulator[6]; frame.bytes[0x87] = accumulator[7];
    }
    reduction_count = 0; frame.put(0x70, 0);
    points = {}; frame.put(0x30, 0); frame.put(0x34, 0); frame.put(0x38, 0);
    frame.put(0x50, address(0x70)); frame.put(0x54, address(0x80));
    frame.put(0xFC, 0);
}

void Worker::run() {
    original_candidate_address = effects.candidate_token(original_candidate);
    frame.put(0xC, original_candidate_address);
    const auto actor = field(0);
    const auto metadata_offset = offset_thread_first(0x424B03A8u, 0x424F4AE8u);
    if (metadata_offset == 0)
        throw UnsupportedPointWorkerPath("worker metadata cache is uninitialized");
    const auto cell = read(actor, metadata_offset);
    const auto metadata = cell == 0 ? 0u : read(cell, 0);
    const auto selector_actor = field(0);
    const auto selector_offset = offset_thread_first(0x424F46DCu, 0x424F4ABCu);
    const auto selector = read(selector_actor, selector_offset);
    const auto count = read(metadata, 0xAC);
    const auto relative = read(metadata, 0xB0);
    const auto proposed_header = metadata + relative + selector * 12u;
    for (std::uint32_t kind = 0; kind != 11; ++kind) {
        const auto parameters = global(0x42505204u);
        const auto scale = read(parameters, 0xF4);
        const auto selected_actor = field(0);
        const auto value = calculate_point_scalar_factor_ordinary(selected_actor, kind,
            scale, components.factor);
        store(current_candidate(), 0x20 + kind * 4u, value);
    }
    metadata_header = signed_bits(count) >= signed_bits(selector) ? proposed_header : 0u;
    frame.put(0x19C, metadata_header);
    CandidateResultRecord* preparation_candidate = nullptr;
    std::uint32_t preparation_candidate_token = 0;
    std::uint32_t preparation_parent_stack = 0;
    if (operands) {
        // EDI remains held even if the entry's B4 store aliases localC.
        preparation_candidate_token = frame.get(0xC);
        preparation_candidate = &bound_candidate(preparation_candidate_token);
        preparation_parent_stack = address(0);
    }
    write_word(preparation_candidate ? word(*preparation_candidate, 4) : field(4), 0xB4, 0xFFFFFFFFu);
    auto elapsed = integer(timing);
    const auto timing_object = global(0x4223CA04u);
    elapsed = _mm_mul_ss(elapsed, read_float(timing_object, 0x20));
    if (operands) {
        // Native ECX is captured before the local stores and outgoing pair
        // copy. Keep it held across pure binding and actual callee effects.
        const auto captured_token = preparation_candidate_token;
        auto& captured_candidate = *preparation_candidate;
        const auto captured_entry = word(captured_candidate, 4);
        frame.scalar_store(0x1C8, elapsed);
        frame.bytes[0x1CC] = 1;
        std::memcpy(entry_prepare_arguments.data(), frame.bytes.data() + 0x1C8, 8);
        entry_prepare_arguments_ready = true;
        const auto parent_stack = preparation_parent_stack;
        PointWorkerEntryPreparationContext context{parent_stack, frame.bytes,
            parent_stack - 8u, *this, captured_token, captured_candidate,
            original_candidate_address, original_candidate};
        struct PreparationPhase {
            bool& active;
            explicit PreparationPhase(bool& value) : active(value) { active = true; }
            ~PreparationPhase() { active = false; }
        } phase(entry_prepare_active);
        effects.prepare_entry_baseline_413f3ac0(captured_entry,
            word(entry_prepare_arguments, 0), word(entry_prepare_arguments, 4), context, *operands);
    } else {
        frame.scalar_store(0x1C8, elapsed);
        frame.bytes[0x1CC] = 1;
        effects.prepare_entry_413f3ac0(field(4), frame.get(0x1C8), frame.get(0x1CC));
    }
    const auto post_preparation_candidate = [&]() -> CandidateResultRecord& {
        return preparation_candidate ? *preparation_candidate : current_candidate();
    };
    effects.prepare_candidate_4148bcf0(post_preparation_candidate());
    effects.prepare_candidate_4149dfe0(post_preparation_candidate());
    const auto reference_token = effects.reference_token(reference);
    prepare_candidate_feedback_ordinary(post_preparation_candidate(), reference_token, components.feedback);
    effects.prepare_candidate_41478530(post_preparation_candidate(), timing);
    bool reference_path;
    if (preparation_candidate) {
        store(*preparation_candidate, 0x134, word(*preparation_candidate, 0xE0) == 1u ? 4u : word(*preparation_candidate, 0xDC));
        reference_path = (*preparation_candidate)[0x1D] != 0;
    } else {
        store(current_candidate(), 0x134, field(0xE0) == 1u ? 4u : field(0xDC));
        reference_path = current_candidate()[0x1D] != 0;
    }
    if (reference_path) {
        reference_probe();
        if (current_candidate()[0x1E] != 0) return;
    }
    movement_reference();
    select_rows();
    configure_reduction();
    frame.put(0x1A0, 0);
    while (signed_bits(frame.get(0x1A0)) < signed_bits(frame.get(0x188))) {
        const auto selected = frame.get(0x100 + frame.get(0x1A0) * 4u);
        if (!evaluate_row(selected)) break;
        frame.put(0x1A0, frame.get(0x1A0) + 1u);
    }
    if (signed_bits(reduction_count) > 0) {
        const auto average = _mm_div_ss(scalar(word(accumulator, 0x18)), integer(reduction_count));
        store(current_candidate(), 0xF0, raw(_mm_cvttss_si32(average)));
        const auto saved_base = field(0x50);
        frame.put(0x10, saved_base);
        const auto best = _mm_cvttss_si32(scalar(word(accumulator, 0xC)));
        store(current_candidate(), 0xEC, quantity(saved_base, best));
        const auto other = _mm_cvttss_si32(scalar(word(accumulator, 0x10)));
        store(current_candidate(), 0xE8, quantity(saved_base, other));
    }
    release(points);
}

bool Worker::evaluate_row(std::uint32_t selector) {
    const auto header = frame.get(0x19C);
    const auto relative = read(header, 8);
    auto row = header + relative + selector * 68u;
    frame.put(0x18C, selector);
    if (signed_bits(read(header, 4)) < signed_bits(selector)) row = 0;
    frame.put(0x40, row);
    auto kind = read(row, 4);
    if ((kind & 0xFFFFFFFEu) != 2u) {
        if (current_candidate()[0xC0] != 0 && (field(0x8C) & 0xFFFFFFFEu) == 2u &&
            current_candidate()[0x93] != 0 && current_candidate()[0x95] != 0) return false;
        if (frame.bytes[0xFC] != 0) {
            if (current_candidate()[0x1A] != 0) {
                const auto profile = global(0x424F639Cu);
                const auto nested = read(profile, 0x1012C);
                const auto index = read(nested, 0x2CC);
                if (index >= 16u) throw UnsupportedPointWorkerPath("worker stop profile index is unsupported");
                const auto delta = index * 0x5D8u;
                const auto selected = read_byte(profile, delta + 0x1052Eu);
                if (read_byte(profile, delta + (selected == 0 ? 0x1052Cu : 0x1052Du)) != 0)
                    return false;
            }
        } else {
            current_candidate()[0x1A] = 0;
            kind = read(frame.get(0x40), 4);
        }
        if (accumulator[6] != 0) {
            if (kind != 1u) return false;
            const auto profile = global(0x424F639Cu);
            const auto nested = read(profile, 0x1012C);
            const auto index = read(nested, 0x2CC);
            if (index >= 16u) throw UnsupportedPointWorkerPath("worker head profile index is unsupported");
            const auto delta = index * 0x5D8u;
            const auto selected = read_byte(profile, delta + 0x1042Cu);
            if ((read_byte(profile, delta + selected * 4u + 0x10424u) & 0xCu) == 0)
                return false;
            kind = 1;
        }
    }
    const auto minimum = field(0x54);
    frame.put(0x10, minimum);
    const auto screened = effects.prescreen_4148c720_return_bits(current_candidate(), kind);
    frame.put(0x1C0, screened);
    if (!below(scalar(screened), integer(frame.get(0x10)))) {
        const auto& shape = primitive(frame.get(0x18C));
        if (above_equal(_mm_setzero_ps(), scalar(word(shape, 0x48))))
            construct_box_points_ordinary(shape, points, reference, components.construction);
        else generate(shape, read(frame.get(0x40), 4), points, reference);
    }
    frame.put(0x10, points.begin);
    frame.put(0x40, points.end);
    while (frame.get(0x10) != frame.get(0x40)) {
        auto input_point = point(frame.get(0x10));
        calculate(CandidatePointView{input_point}, reference, 0, PointWorkerCalculatorSite::GeneratedPoint);
        const auto& value = point(frame.get(0x10));
        if (value[0x25] != 0) {
            const auto point_kind = word(value, 0x1C);
            if ((point_kind & 0xFFFFFFFEu) == 2u) {
                if (value[0x23] != 0) frame.put(0xFC, 1);
                else {
                    const auto returned = effects.prescreen_414793d0_return_bits(current_candidate(), point_kind);
                    frame.put(0x1BC, returned);
                    const auto converted = _mm_cvttss_si32(scalar(returned));
                    if (converted > 0) {
                        const auto numerator = field(0x50) + raw(converted) - 1u;
                        const auto quotient = signed_bits(numerator) / converted;
                        if (quotient <= 1) frame.put(0xFC, (raw(quotient) & 0xFFFFFF00u) | 1u);
                    }
                }
            }
        }
        const auto& final_point = point(frame.get(0x10));
        if (final_point[0x20] != 0) reduce(CandidatePointConstView{final_point});
        frame.put(0x10, frame.get(0x10) + 0x50u);
    }
    frame.put(0x194, points.end);
    spatial_point();
    points.end = points.begin;
    return true;
}

bool Worker::prefer(CandidatePointConstView next, CandidatePointConstView old,
    bool special, bool relaxed_quantity, std::optional<std::uint32_t> general_previous) {
    auto selected_candidate = [&]() -> CandidateResultRecord& {
        return general_previous ? bound_candidate(frame.get(0x1D0)) : accumulator_candidate();
    };
    const auto n25 = next[0x25], o25 = old[0x25];
    if (special) {
        const bool entry_priority = (read(word(selected_candidate(), 4), 0xB0) & 4u) != 0;
        const bool n28 = signed_bits(word(next, 0x28)) >= 3;
        const bool o28 = signed_bits(word(old, 0x28)) >= 3;
        if (entry_priority) {
            if (n28 != o28) return n28;
            if (n25 != o25) return n25 != 0;
        } else {
            if (n25 != o25) return n25 != 0;
            if (n28 != o28) return n28;
        }
    }
    const bool n23 = next[0x23] != 0, o23 = old[0x23] != 0;
    const bool n_both = n25 != 0 && n23, o_both = o25 != 0 && o23;
    if (n_both != o_both) return n_both;
    if (general_previous) frame.put(0x164, *general_previous);
    const auto tolerance = static_cast<std::uint32_t>((n23 && o23) || relaxed_quantity);
    const auto amount = magnitude(word(next, 0x30) - word(old, 0x30));
    if (amount > tolerance)
        return above(scalar(word(next, 0x3C)), scalar(word(old, 0x3C)));
    const auto n_percentage = scalar(word(next, 0x34));
    const auto o_percentage = scalar(word(old, 0x34));
    const auto difference = _mm_sub_ss(n_percentage, o_percentage);
    if (above(_mm_and_ps(difference, abs_mask()), scalar(0x40A00000u)))
        return above(n_percentage, o_percentage);
    if (general_previous) frame.put(0x10, frame.get(0x10));
    const bool count_first = (read(word(selected_candidate(), 4), 0xB0) & 4u) != 0;
    const auto first = count_first ? 0x28u : 0x2Cu;
    const auto second = count_first ? 0x2Cu : 0x28u;
    const auto n_first = word(next, first), o_first = word(old, first);
    if (n_first != o_first) return signed_bits(n_first) > signed_bits(o_first);
    const auto n_second = word(next, second), o_second = word(old, second);
    if (n_second != o_second) return signed_bits(n_second) > signed_bits(o_second);
    if (!equal_or_unordered(difference, _mm_setzero_ps()))
        return above(n_percentage, o_percentage);
    if (next[0x21] != old[0x21]) return next[0x21] != 0;
    if (next[0x22] != old[0x22]) return next[0x22] != 0;
    if (below(scalar(word(old, 0x38)), scalar(word(next, 0x38))))
        return above(scalar(word(next, 0x3C)), scalar(word(old, 0x3C)));
    return false;
}

void Worker::spatial_point() {
    const auto bytes = points.end - points.begin;
    F result_xy{}, result_z{};
    const auto special = accumulator[8] != 0;
    const auto relaxed = accumulator[5] != 0;
    if (bytes == 0xF0u) {
        const auto& left = point(points.begin + 0x50u);
        const auto& right = point(points.begin + 0xA0u);
        bool left_live = left[0x20] != 0, right_live = right[0x20] != 0;
        if (!left_live && !right_live) {
            left_live = below(_mm_setzero_ps(), scalar(word(left, 0x3C)));
            right_live = below(_mm_setzero_ps(), scalar(word(right, 0x3C)));
        }
        if (!left_live && !right_live) return;
        const auto selected = !left_live || (right_live && prefer(right, left, special, relaxed)) ?
            points.begin + 0xA0u : points.begin + 0x50u;
        const auto& center = point(points.begin);
        const auto& edge = point(selected);
        result_z = _mm_add_ss(scalar(word(edge, 8)), scalar(word(center, 8)));
        result_xy = _mm_add_ps(pair({word(edge, 0), word(edge, 4)}), pair({word(center, 0), word(center, 4)}));
        result_z = _mm_mul_ss(result_z, scalar(0x3F000000u));
        result_xy = _mm_mul_ps(result_xy, lanes(0x3F000000u, 0x3F000000u, 0, 0));
    } else {
        auto remaining = raw(signed_bits(bytes) / 80);
        frame.put(0x2C, remaining);
        if (remaining < 4u) return;
        frame.vector_store(0xA0, _mm_setzero_ps());
        frame.bytes[0x190] = accumulator[8]; frame.put(0x1D0, word(accumulator, 0));
        frame.bytes[0x177] = accumulator[5]; frame.put(0x198, points.begin);
        std::uint32_t chosen = 0, replacements = 0;
        bool seen_eligible = false;
        auto address = points.begin + 0x50u;
        --remaining;
        frame.put(0x2C, remaining); frame.put(0x10, 0);
        do {
            const auto& value = point(address);
            const bool eligible = value[0x20] != 0;
            if (!eligible && (above_equal(_mm_setzero_ps(), scalar(word(value, 0x3C))) || seen_eligible)) {
                address += 0x50u;
                frame.put(0x2C, remaining - 1u);
                continue;
            }
            frame.bytes[0x40] = static_cast<std::uint8_t>(eligible);
            const auto slot = replacements & 1u;
            bool replace = chosen == 0;
            if (!replace) {
                frame.put(0x6C, chosen); frame.put(0x1E0, slot);
                const auto previous_token = frame.get(0xA8 + (slot ^ 1u) * 4u);
                const auto& previous = point(previous_token);
                replace = prefer(value, previous, special, relaxed, previous_token);
            }
            if (replace) {
                frame.put(0xA8 + slot * 4u, address);
                if (chosen < 2u) ++chosen;
                ++replacements;
            }
            frame.put(0x10, replacements);
            seen_eligible = eligible || seen_eligible;
            address += 0x50u;
            frame.put(0x2C, remaining - 1u);
        } while (--remaining != 0);
        if (chosen == 0) return;
        const auto& center = point(points.begin);
        result_xy = pair({word(center, 0), word(center, 4)});
        result_z = scalar(word(center, 8));
        if (chosen >= 2u) {
            const auto latest = replacements & 1u;
            const auto& first = point(frame.get(0xA8 + (latest ^ 1u) * 4u));
            const auto& second = point(frame.get(0xA8 + latest * 4u));
            result_z = _mm_add_ss(result_z, scalar(word(first, 8)));
            result_z = _mm_add_ss(result_z, scalar(word(second, 8)));
            result_xy = _mm_add_ps(result_xy, pair({word(first, 0), word(first, 4)}));
            result_xy = _mm_add_ps(result_xy, pair({word(second, 0), word(second, 4)}));
        } else {
            const auto& selected = point(frame.get(0xA8 + ((replacements - 1u) & 1u) * 4u));
            result_xy = _mm_add_ps(result_xy, pair({word(selected, 0), word(selected, 4)}));
            result_z = _mm_add_ss(result_z, scalar(word(selected, 8)));
        }
        const auto reciprocal = _mm_div_ss(scalar(0x3F800000u), integer(chosen + 1u));
        result_z = _mm_mul_ss(result_z, reciprocal);
        result_xy = _mm_mul_ps(_mm_shuffle_ps(reciprocal, reciprocal, 0), result_xy);
    }

    // These exact overlapping stores leave localC7 (point27) untouched. They
    // operate on the earlier trace storage, which is the same actual byte array.
    frame.put(0xC8, 0);
    frame.vector_store(0xB7, _mm_setzero_ps());
    frame.vector_store(0xA8, _mm_setzero_ps());
    frame.put(0xCC, 0xFFFFFFFFu); frame.put(0xD0, 0x7FFFFFFFu);
    frame.pair_store(0xD4, pair({0xBF800000u, 0xBF800000u}));
    frame.put(0xDC, 0xBF800000u);
    frame.vector_store(0xE0, _mm_setzero_ps());
    frame.put(0xB8, frame.get(0x18C));
    frame.pair_store(0xA0, result_xy); frame.scalar_store(0xA8, result_z);
    frame.bytes[0xC2] = 1;
    calculate(frame.centroid(), reference, 0, PointWorkerCalculatorSite::Centroid);
    if (frame.bytes[0xC0] != 0) reduce(CandidatePointConstView{frame.centroid()});
}

} // namespace

UnsupportedPointWorkerPath::UnsupportedPointWorkerPath(const char* reason) : std::runtime_error(reason) {}

PointWorkerEntryPreparationInputs PointWorkerEffects::entry_preparation_inputs_413f3ac0(
    PointWorkerEntryPreparationContext) {
    throw UnsupportedPointWorkerPath("missing baseline worker history-preparation inputs");
}

std::span<std::uint8_t> PointWorkerEffects::current_caller_stack_bytes(PointScalarToken,
    std::uint32_t) {
    throw UnsupportedPointWorkerPath("missing actual current caller-stack ABI bytes");
}

void PointWorkerEffects::prepare_entry_baseline_413f3ac0(PointScalarToken entry,
    std::uint32_t timing, std::uint32_t option, PointWorkerEntryPreparationContext context,
    WrapperInstructionOperands& operands) {
    const auto inputs = entry_preparation_inputs_413f3ac0(context);
    CandidateHistoryBaselineComponents baseline{operands, inputs.state};
    prepare_candidate_history_entry_baseline_ordinary(entry, timing, option,
        inputs.frame, inputs.storage, inputs.history, baseline);
}

void PointWorkerEffects::probe_414b3fc0(PointWorkerProbeContext context,
    PointWorkerVectorView start, PointWorkerVectorView end, std::uint32_t option) {
    auto& ray = probe_ray_scratch(context.invocation_ordinal);
    (void)probe_point_worker_ordinary(context.pointer_fields, start, end, option,
        ray, context.bindings, *this);
}

void PointWorkerEffects::probe_baseline_414b3fc0(PointWorkerProbeContext context,
    PointWorkerVectorView start, PointWorkerVectorView end, std::uint32_t option,
    WrapperInstructionOperands& operands) {
    auto& ray = probe_ray_scratch(context.invocation_ordinal);
    (void)probe_point_worker_baseline_ordinary(context.pointer_fields, start, end, option,
        ray, context.bindings, *this, operands);
}

void calculate_candidate_worker_ordinary(CandidateResultRecord& candidate,
    ConstBytes reference, std::uint32_t timing, const PointWorkerIncomingScratch& incoming,
    PointWorkerComponents components, PointWorkerEffects& effects) {
    Worker worker(candidate, reference, timing, incoming, components, effects, nullptr);
    worker.run();
}

void calculate_candidate_worker_baseline_ordinary(CandidateResultRecord& candidate,
    ConstBytes reference, std::uint32_t timing, const PointWorkerIncomingScratch& incoming,
    PointWorkerComponents components, PointWorkerEffects& effects, WrapperInstructionOperands& operands) {
    Worker worker(candidate, reference, timing, incoming, components, effects, &operands);
    worker.run();
}

} // namespace fc
