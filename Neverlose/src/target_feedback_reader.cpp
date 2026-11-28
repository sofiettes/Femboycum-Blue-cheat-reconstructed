#include "fc/target_feedback_reader.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
std::int32_t si(U x) noexcept { return std::bit_cast<std::int32_t>(x); }
__m128 scalar(U x) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(si(x))); }
U low(__m128 x) noexcept { return std::bit_cast<U>(_mm_cvtsi128_si32(_mm_castps_si128(x))); }
U add(U a, U b) noexcept { return low(_mm_add_ss(scalar(a), scalar(b))); }
U sub(U a, U b) noexcept { return low(_mm_sub_ss(scalar(a), scalar(b))); }
U mul(U a, U b) noexcept { return low(_mm_mul_ss(scalar(a), scalar(b))); }
bool above(U a, U b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(scalar(a), scalar(b))) & 1) != 0; }
bool below_or_unordered(U a, U b) noexcept {
    return (_mm_movemask_ps(_mm_or_ps(_mm_cmplt_ss(scalar(a), scalar(b)),
        _mm_cmpunord_ss(scalar(a), scalar(b)))) & 1) != 0;
}
double widen(U x) noexcept { return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(), scalar(x))); }
U absolute(U x) noexcept { return x & 0x7FFFFFFFu; }
U integer_distance(U x) noexcept {
    const auto negative = 0u - x;
    return si(negative) < 0 ? x : negative; //NEG/CMOVS, including INT_MIN.
}

class Reader {
    U entry_, object_, target_, worker_, reason_;
    TargetFeedbackReaderEffects& e_;
    U context_{};
    TargetFeedbackPointerVector collected_{};
    bool collected_live_{};
    U r(U a) { return e_.read_word(a); }
    std::uint8_t b(U a) { return e_.read_byte(a); }
    void w(U a, U v) { e_.write_word(a, v); }
    void reason(U v) { w(reason_, v); }
    void hot(U guard) {
        const auto observed = r(guard);
        const auto epoch = e_.tls_epoch();
        if (si(observed) > epoch) throw UnsupportedTargetFeedbackReaderPath("cold TLS property initialization");
    }
    U local_actor() {
        const auto cell = r(0x424AFD68u);
        const auto actor = r(cell);
        if (actor != 0 && actor <= 0x3FFFFu)
            throw UnsupportedTargetFeedbackReaderPath("low local-actor pointer leaves ordinary reader");
        return actor;
    }
    bool profile(U selector_address, U base_address) {
        const auto object = r(0x424F639Cu);
        const auto selector = b(object + selector_address);
        return b(object + base_address - static_cast<U>(selector < 1u)) != 0;
    }
    void collect(U optional_address) {
        collected_ = {};
        const auto slot = e_.owner_base() + target_ * 68u;
        e_.collect_414c3840(slot, collected_, entry_, optional_address);
        collected_live_ = true;
    }
    void release_collected() {
        if (!collected_live_) return;
        if (collected_.begin != 0) {
            auto allocation = collected_.begin;
            auto size = collected_.capacity - allocation;
            if (size >= 0x1000u) {
                const auto original = r(allocation - 4u);
                if ((allocation - 4u) - original >= 0x20u)
                    throw UnsupportedTargetFeedbackReaderPath("allocation metadata enters terminal413FFC2A");
                size += 0x23u;
                allocation = original;
            }
            e_.release_41da7be5(allocation, size);
        }
        collected_live_ = false;
    }
    U finish(U value) { release_collected(); return value; }
    std::optional<U> first_state(U* saved_state = nullptr) {
        for (auto p = collected_.begin; p != collected_.end; p += 4u) {
            const auto sequence = r(p);
            const auto state = r(sequence + 0x14u);
            if (state != 0) {
                if (saved_state) *saved_state = state;
                return sequence;
            }
        }
        return std::nullopt;
    }
    U normalized_angle(U original) {
        U input = original;
        if (e_.classify_float_bits(original) == 2) input = 0;
        else if (e_.classify_float_bits(original) == 1) input = 0;
        auto result = e_.fmod_return_bits(widen(input), 360.0);
        // Native SIMD bit selections preserve unordered operands instead of
        // treating them as a finite angle or a failed policy result.
        if (above(result, 0x43340000u)) result = add(result, 0xC3B40000u);
        if (above(0xC3340000u, result)) result = add(result, 0x43B40000u);
        return result;
    }
    std::optional<U> preference() {
        const auto a74 = r(entry_ + 0x74u);
        const auto a70 = r(entry_ + 0x70u);
        const auto left = absolute(normalized_angle(sub(a74, a70)));
        const auto a78 = r(entry_ + 0x78u);
        const auto fresh70 = r(entry_ + 0x70u);
        const auto right = absolute(normalized_angle(sub(a78, fresh70)));
        if (!above(absolute(sub(left, right)), 0x40A00000u)) return std::nullopt;
        const bool less_equal = !above(left, right);
        return static_cast<U>(less_equal) + 1u;
    }
    U geometric_fallback() {
        const auto actor = local_actor();
        hot(0x424FD7ACu);
        const auto origin = r(0x424F4B24u) + actor;
        const auto x = r(entry_);
        const auto y = r(entry_ + 4u);
        const auto ox = r(origin);
        const auto oy = r(origin + 4u);
        const auto heading = mul(e_.atan2_return_bits(widen(sub(y, oy)), widen(sub(x, ox))), 0x42652EE0u);
        const auto angle78 = r(entry_ + 0x78u);
        const auto first = absolute(normalized_angle(sub(angle78, heading)));
        if (below_or_unordered(first, 0x41200000u)) return finish(2);
        const auto angle74 = r(entry_ + 0x74u);
        const auto second = absolute(normalized_angle(sub(angle74, heading)));
        if (below_or_unordered(second, 0x41200000u)) return finish(1);
        if ((b(entry_ + 0xB0u) & 1u) != 0) return finish(0);
        const auto selected = preference();
        return finish(selected ? *selected : 0u);
    }
    std::optional<U> history(bool condition) {
        if (!condition) return std::nullopt;
        const auto x = r(entry_ + 0x18u);
        const auto y = r(entry_ + 0x1Cu);
        const auto square = add(mul(y, y), mul(x, x));
        const auto speed = low(_mm_sqrt_ss(scalar(square)));
        if (!above(speed, 0x40000000u) || (b(entry_ + 0x80u) & 1u) == 0) return std::nullopt;
        auto count = r(context_ + 0x100Cu);
        if (si(count) <= 0) return std::nullopt;
        const auto scale = r(0x4223DC24u);
        const auto window = scale * 5u;
        auto index = r(context_ + 0x1008u) - 1u;
        const auto base = context_ + 0xF68u;
        U seen = 0;
        for (;;) {
            const auto cell = base + (index & 7u) * 20u;
            const auto stamp = r(cell + 4u);
            const auto maximum = r(entry_ + 0x84u);
            if (si(stamp) <= si(maximum)) {
                const auto counter = r(0x424F4B7Cu);
                if (si(integer_distance(counter - stamp)) <= si(window)) {
                    const auto angle = r(cell);
                    const auto base_angle = r(entry_ + 0x68u);
                    const auto direct = absolute(normalized_angle(sub(angle, base_angle)));
                    if (!above(direct, 0x420C0000u)) {
                        reason(2);
                        return r(cell + 8u);
                    }
                    const auto opposite = normalized_angle(add(r(cell), 0xC3340000u));
                    const auto fresh_base_angle = r(entry_ + 0x68u);
                    const auto difference = absolute(normalized_angle(sub(opposite, fresh_base_angle)));
                    if (!above(difference, 0x420C0000u)) {
                        reason(3);
                        const auto selected = r(cell + 8u);
                        constexpr U alternatives[]{2, 1, 1};
                        return selected - 1u < 3u ? alternatives[selected - 1u] : selected;
                    }
                    count = r(context_ + 0x100Cu);
                }
            }
            ++seen;
            --index;
            if (si(seen) >= si(count)) return std::nullopt;
        }
    }
    U no_state_selection() {
        const auto first = r(collected_.begin);
        const auto size = collected_.end - collected_.begin;
        U previous = 0;
        if (size >= 8u) {
            const auto second = r(collected_.begin + 4u);
            previous = r(second + 0xCu);
        }
        const auto current = r(first + 0xCu);
        if (current - 1u >= 2u && (b(entry_ + 0xB0u) & 0x80u) != 0)
            return finish(current == 0 ? 3u : static_cast<U>(current == 3) * 2u);
        const auto fallback = static_cast<U>(current == 1) + 1u;
        if (size < 8u || current == previous) return finish(fallback);
        return finish((previous - 3u) > 0xFFFFFFFDu ? 0u : fallback);
    }
    bool pair_has(U sequence, U value) {
        auto p = r(sequence + 0x3Cu);
        const auto end = r(sequence + 0x40u);
        for (; p != end; p += 8u) if (r(p + 4u) == value) return true;
        return false;
    }
    U options(U sequence) {
        TargetFeedbackPointerVector values{};
        auto p = r(sequence + 0x3Cu);
        const auto pairs_end = r(sequence + 0x40u);
        for (; p != pairs_end; p += 8u) {
            if (r(p) != 0) continue;
            const auto source = p + 4u;
            if (values.end == values.capacity) e_.grow_insert_412f0f50(values, values.end, source);
            else { const auto value = r(source); w(values.end, value); values.end += 4u; }
        }
        if (values.begin == values.end) {
            e_.append_41335240(values, {false, 0});
            if ((b(entry_ + 0xB0u) & 0x80u) != 0) e_.append_41335240(values, {false, 3});
            e_.append_41335240(values, {false, 2});
            e_.append_41335240(values, {false, 1});
        }
        if (values.end - values.begin >= 5u) {
            const auto state = r(sequence + 0x14u);
            if (state - 4u >= 0xFFFFFFFDu) {
                const auto prior = r(sequence + 0xCu);
                for (auto cell = values.begin; cell != values.end; cell += 4u) {
                    if (r(cell) == prior) {
                        e_.destroy_412a25c0(values);
                        return finish(prior);
                    }
                }
            }
        }
        TargetFeedbackPointerVector recent{};
        if (collected_.begin != collected_.end) {
            auto now = r(0x424F4B7Cu);
            auto scale = r(0x4223DC24u);
            auto window = scale * 5u;
            for (auto cursor = collected_.begin; cursor != collected_.end; cursor += 4u) {
                const auto old = r(cursor);
                if ((r(old + 0x14u) & 0xFFFFFFFEu) != 4u) continue;
                const auto stamp = r(old + 4u);
                if (si(integer_distance(stamp - now)) > si(window)) break;
                if (r(old + 0xCu) - 1u > 1u) continue;
                e_.append_41335240(recent, {true, cursor});
                if (recent.end - recent.begin > 4u) break;
                // 413FF968..971 returns to8F6 only after an actual append
                // and only when another source entry remains. Skipped entries
                // retain these snapshots instead of reloading the globals.
                if (cursor + 4u != collected_.end) {
                    now = r(0x424F4B7Cu);
                    scale = r(0x4223DC24u);
                    window = scale * 5u;
                }
            }
        }
        U selected = 0;
        bool fixed = false;
        if (recent.end - recent.begin >= 5u) {
            const auto first = r(recent.begin);
            const auto second = r(recent.begin + 4u);
            const auto first_value = r(first + 0xCu);
            const auto second_value = r(second + 0xCu);
            if (first_value != second_value) {
                const bool first_has_second = pair_has(first, second_value);
                const bool second_has_first = pair_has(second, first_value);
                if (first_has_second && second_has_first) { selected = first_value; fixed = true; }
            }
        }
        if (!fixed) {
            U best = 0xFFFFFFFFu;
            for (auto option = values.begin; option != values.end; option += 4u) {
                const auto value = r(option);
                auto cursor = collected_.begin;
                for (; cursor != collected_.end; cursor += 4u) {
                    const auto old = r(cursor);
                    if (r(old + 0xCu) == value) break;
                }
                const auto distance = std::bit_cast<U>(si(cursor - collected_.begin) >> 2);
                if (si(distance) > si(best)) { best = distance; selected = value; }
                if (cursor == collected_.end) break;
            }
        }
        e_.destroy_412a25c0(recent);
        e_.destroy_412a25c0(values);
        return finish(selected);
    }
public:
    Reader(U entry, U object, U target, U worker, U reason_address, TargetFeedbackReaderEffects& effects)
        : entry_(entry), object_(object), target_(target), worker_(worker), reason_(reason_address), e_(effects) {}
    U run() {
        reason(0);
        const auto peb = e_.peb_object();
        auto sum = r(peb + 0xA8u);
        sum += r(peb + 0xA4u); sum += r(peb + 0xB8u); sum += r(peb + 0xBCu); sum += r(peb + 0x64u);
        if (sum != 0x20u) throw UnsupportedTargetFeedbackReaderPath("PEB equality leaves ordinary reader");
        const auto query = e_.query_virtual20(0x5325D3E8u, target_);
        if (query.result_al != 0) {
            if (!query.output_flag) throw UnsupportedTargetFeedbackReaderPath("consumed virtual20 output byte is unavailable");
            if (*query.output_flag != 0) return 0;
        }
        bool clear_cache = true;
        if ((b(entry_ + 0xB0u) & 0x40u) != 0 && profile(0x5EEu, 0x5EDu) && e_.gate_41b71c70() == 0) {
            const auto cached_stamp = r(entry_ + 0x54u);
            const auto stamp = r(0x424F4B18u);
            U compact;
            if (cached_stamp == stamp) compact = r(entry_ + 0x50u);
            else {
                compact = read_target_feedback_compact_ordinary(entry_, target_, e_);
                w(entry_ + 0x50u, compact);
                const auto fresh = r(0x424F4B18u);
                w(entry_ + 0x54u, fresh);
            }
            if (compact == 1u) return 0;
            clear_cache = false;
        }
        if (clear_cache) { w(entry_ + 0x50u, 0); w(entry_ + 0x54u, 0); }
        if (profile(0x8BEu, 0x8BDu)) {
            const auto owner = e_.owner_base();
            if (r(owner + 0x1144u) == target_) {
                const auto angle74 = r(entry_ + 0x74u);
                const auto angle78 = r(entry_ + 0x78u);
                return e_.selection_41348a60(object_, angle74, angle78);
            }
        }
        context_ = e_.context_41343b20(target_);
        bool condition = false;
        if (context_ != 0 && b(entry_ + 0xA5u) == 0) {
            if (e_.predicate_413353e0(context_, object_) != 0) {
                condition = true;
                if ((b(entry_ + 0xB0u) & 4u) != 0) { reason(1); return r(entry_ + 0x90u); }
            }
        }
        const auto actor = local_actor();
        hot(0x424FD7A8u);
        const auto property = r(0x424B0020u) + actor;
        const auto entity = e_.entity_413130e0(property);
        if (entity == 0) return 0;
        if ((b(entry_ + 0xB0u) & 1u) == 0) {
            e_.update_413fd8f0(entry_, object_, entity, worker_);
            if (r(entry_ + 0x48u) != 0) {
                reason(5);
                collect(entry_ + 0x48u);
                U state = 0;
                const auto first = first_state(&state);
                bool keep = !first.has_value();
                bool reload_current = true;
                U current = 0;
                if (first) {
                    const auto marked = b(*first + 0x28u);
                    current = r(entry_ + 0x48u);
                    if (marked != 0 && r(*first + 0x2Cu) == current) { keep = true; reload_current = false; }
                    else {
                        const auto previous = r(*first + 0xCu);
                        if (previous == current && (state & 0xFFFFFFFEu) != 4u &&
                            (marked == 0 || r(*first + 0x2Cu) == current)) { reason(7); keep = true; }
                        else {
                            const auto pairs = r(*first + 0x3Cu);
                            const auto end = r(*first + 0x40u);
                            if (end - pairs == 8u && r(pairs + 4u) == current) { reason(8); keep = true; }
                            else if (b(entry_ + 0x44u) != 0) {
                                const auto time = r(context_ + 0xF60u);
                                const auto globals = r(0x4223CA04u);
                                const auto now = r(globals);
                                if (above(absolute(sub(time, now)), 0x41200000u)) {
                                    if (b(entry_ + 0xA5u) != 0 || (b(entry_ + 0xB1u) & 4u) != 0) {
                                        keep = true; reload_current = false;
                                    }
                                }
                            }
                        }
                    }
                }
                if (keep) {
                    // The no-sequence/reason7/reason8 join reloads current48.
                    // Marked equality and the stale-time keep path use its
                    // earlier saved value instead.
                    if (reload_current) current = r(entry_ + 0x48u);
                    release_collected();
                    return current;
                }
                release_collected();
            }
            if (const auto selected = history(condition)) return *selected;
        }
        collect(0);
        if (collected_.begin == collected_.end) {
            reason(4);
            if ((b(entry_ + 0xB0u) & 1u) != 0) {
                if (const auto selected = preference()) return finish(*selected);
            }
            return geometric_fallback();
        }
        reason(6);
        const auto first = first_state();
        if (!first) return no_state_selection();
        if (b(*first + 0x28u) != 0) return finish(r(*first + 0x2Cu));
        return options(*first);
    }
};
}

UnsupportedTargetFeedbackReaderPath::UnsupportedTargetFeedbackReaderPath(const char* reason)
    : std::runtime_error(reason) {}

std::uint32_t read_target_feedback_reader_ordinary(U entry, U object, U target, U worker,
    U reason_address, TargetFeedbackReaderEffects& effects) {
    return Reader(entry, object, target, worker, reason_address, effects).run();
}

std::uint32_t read_target_feedback_cached_ordinary(U entry, U object, U target, U worker,
    TargetFeedbackReaderEffects& effects) {
    bool enabled = (effects.read_byte(entry + 0xB0u) & 0x20u) != 0;
    if (enabled) {
        const auto profile = effects.read_word(0x424F639Cu);
        const auto selector = effects.read_byte(profile + 0x5EEu);
        enabled = effects.read_byte(profile + 0x5EDu - static_cast<U>(selector < 1u)) != 0;
    }
    if (!enabled) { effects.write_word(entry + 0x8Cu, 0); effects.write_word(entry + 0x58u, 0); return 0; }
    const auto cached_stamp = effects.read_word(entry + 0x4Cu);
    const auto stamp = effects.read_word(0x424F4B18u);
    if (cached_stamp == stamp) return effects.read_word(entry + 0x8Cu);
    const auto result = read_target_feedback_reader_ordinary(entry, object, target, worker, entry + 0x58u, effects);
    effects.write_word(entry + 0x8Cu, result);
    const auto fresh = effects.read_word(0x424F4B18u);
    effects.write_word(entry + 0x4Cu, fresh);
    return result;
}

} // namespace fc
