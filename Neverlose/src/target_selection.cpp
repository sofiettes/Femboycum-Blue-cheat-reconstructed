#include "fc/target_selection.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
using F = __m128;
std::int32_t signed_bits(U value) noexcept { return std::bit_cast<std::int32_t>(value); }
template<class Storage>
U word(const Storage& bytes, std::size_t offset) noexcept {
    return static_cast<U>(bytes[offset]) | (static_cast<U>(bytes[offset + 1]) << 8) |
        (static_cast<U>(bytes[offset + 2]) << 16) | (static_cast<U>(bytes[offset + 3]) << 24);
}
U count(U bytes) noexcept {
    const auto shifted = (bytes >> 4) | ((bytes & 0x80000000u) != 0 ? 0xF0000000u : 0u);
    return shifted * 0xE9BD37A7u;
}
F scalar(U bits) noexcept { return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(bits))); }
bool above(F a, F b) noexcept { return (_mm_movemask_ps(_mm_cmpgt_ss(a, b)) & 1) != 0; }

struct Selector {
    TargetSelectionDescriptorView descriptor;
    TargetSelectionEffects& effects;
    U global(U address) { return effects.global_word(address); }
    U begin() const noexcept { return word(descriptor, 0); }
    U end() const noexcept { return word(descriptor, 4); }
    CandidateResultRecord& candidate(U token) { return effects.candidate_for_token(token); }
    void initialized(U epoch, U thread) {
        if (signed_bits(epoch) > signed_bits(thread))
            throw UnsupportedTargetSelectionPath("target selector enters an unreconstructed TLS initializer");
    }
    bool prefer(U next_token, U old_token) {
        auto& next = candidate(next_token);
        auto& old = candidate(old_token);
        const auto next_entry = word(next, 4), old_entry = word(old, 4);
        const auto old_a6 = effects.read_byte(old_entry, 0xA6);
        const auto next_a6 = effects.read_byte(next_entry, 0xA6);
        if (next_a6 != old_a6) return old_a6 != 0;
        if (next[0x17] != old[0x17]) return old[0x17] != 0;
        const auto current = global(0x424F4B18u);
        const bool next_other = effects.read_word(next_entry, 0xA8) != current;
        const bool old_current = effects.read_word(old_entry, 0xA8) == current;
        if (next_other == old_current) return old_current;
        if (next[0x14] != old[0x14]) return next[0x14] != 0;
        if (next[0x15] != old[0x15]) return next[0x15] != 0;
        if (next[0xC9] != old[0xC9]) return next[0xC9] != 0;
        if (next[0xC8] != old[0xC8]) return old[0xC8] != 0;
        if (word(next, 0xEC) != word(old, 0xEC))
            return signed_bits(word(next, 0xEC)) < signed_bits(word(old, 0xEC));
        if (word(next, 0xE8) != word(old, 0xE8))
            return signed_bits(word(next, 0xE8)) > signed_bits(word(old, 0xE8));

        const auto next_actor = word(next, 0);
        const auto epoch = global(0x42500990u);
        const auto tls_index = global(0x42518540u);
        const auto thread = effects.thread_epoch(tls_index);
        initialized(epoch, thread);
        const auto next_offset = global(0x425009D0u);
        const auto next_property = effects.read_byte(next_actor, next_offset);
        const auto old_actor = word(old, 0);
        initialized(epoch, thread);
        const auto old_offset = global(0x425009D0u);
        const auto old_property = effects.read_byte(old_actor, old_offset);
        if (next_property != old_property) {
            const auto live_next_actor = word(next, 0);
            const auto live_epoch = global(0x42500990u);
            const auto live_tls_index = global(0x42518540u);
            const auto live_thread = effects.thread_epoch(live_tls_index);
            initialized(live_epoch, live_thread);
            const auto live_offset = global(0x425009D0u);
            return effects.read_byte(live_next_actor, live_offset) != 0;
        }
        const auto next_flag = effects.read_byte(word(next, 4), 0xB0) & 4u;
        const auto old_flag = effects.read_byte(word(old, 4), 0xB0) & 4u;
        if (next_flag != old_flag) return next_flag != 0;
        for (const auto offset : {0x98u, 0xF0u, 0xF4u}) {
            if (word(next, offset) != word(old, offset))
                return signed_bits(word(next, offset)) > signed_bits(word(old, offset));
        }
        if (next[0x19] != old[0x19]) return next[0x19] != 0;
        const auto old_d4 = scalar(word(old, 0xD4));
        const auto next_d4 = scalar(word(next, 0xD4));
        const auto gap = _mm_and_ps(_mm_sub_ss(old_d4, next_d4), scalar(0x7FFFFFFFu));
        if (above(gap, scalar(0x41700000u))) return above(old_d4, next_d4);
        return above(scalar(word(old, 0xD0)), scalar(word(next, 0xD0)));
    }
    U run() {
        const auto first_begin = begin(), first_end = end();
        const auto first_bytes = first_end - first_begin;
        if (count(first_bytes) <= 1u) {
            if (first_bytes == 0x170u) return first_begin;
            throw UnsupportedTargetSelectionPath("target selector count enters terminal412A6430");
        }
        bool inspect_recent = true;
        if (effects.global_byte(0x42501CB4u) == 0) {
            const auto value = global(0x42505854u);
            const auto shared = global(0x4223F428u);
            inspect_recent = signed_bits(value) > signed_bits(effects.read_word(shared, 0x4D34));
        }
        U recent = 0, recent_stamp = 0;
        for (auto cursor = first_begin; cursor != first_end; cursor += 0x170u) {
            auto& record = candidate(cursor);
            if (record[0xC0] == 0) continue;
            const auto receiver = global(0x424B1C98u);
            const auto index = word(record, 0x4C);
            const auto scalar50 = word(record, 0x50);
            if (effects.qualify_414b4d50(receiver, index, scalar50) != 0) {
                record[0xC8] = 1;
                continue;
            }
            if (!inspect_recent) continue;
            bool timestamp = effects.entry_gate_413f6d50(word(record, 4)) != 0;
            if (!timestamp) {
                const auto entry = word(record, 4);
                if ((effects.read_byte(entry, 0xB1) & 8u) != 0 || record[0x17] != 0 ||
                    effects.read_byte(entry, 0xA6) != 0) continue;
                if (effects.read_byte(entry, 0xA5) != 0) timestamp = true;
                else {
                    const auto current = global(0x424F4B18u);
                    if (effects.read_word(entry, 0xAC) == current) timestamp = true;
                    else if (record[0x15] != 0 && effects.read_word(entry, 0xA8) != current && record[0x14] != 0)
                        timestamp = true;
                }
            }
            if (!timestamp) continue;
            const auto live_index = word(record, 0x4C);
            if (live_index >= 65u)
                throw UnsupportedTargetSelectionPath("target selector index enters terminal412AF300");
            const auto stamp = global(0x425056E8u + live_index * 4u);
            if (signed_bits(recent_stamp) >= signed_bits(stamp)) continue;
            const auto scale = global(0x4223DC24u);
            const auto rounded = scale + (scale >> 31);
            const auto half = (rounded >> 1) | (rounded & 0x80000000u);
            const auto elapsed = global(0x424F4B7Cu) - stamp;
            if (signed_bits(elapsed) <= signed_bits(half)) { recent_stamp = stamp; recent = cursor; }
        }
        if (recent != 0) candidate(recent)[0xC9] = 1;

        auto base = begin(), limit = end();
        const auto bytes = limit - base;
        if (bytes == 0)
            throw UnsupportedTargetSelectionPath("target selector fresh empty descriptor enters terminal412A6430");
        if (count(bytes) < 2u) return base;
        U best = base, index = 1, offset = 0x170u;
        for (;;) {
            const auto next = base + offset;
            if (candidate(next)[0xC0] != 0) {
                if (prefer(next, best)) best = next;
                base = begin(); limit = end();
            }
            ++index; offset += 0x170u;
            if (index >= count(limit - base)) return best;
        }
    }
};
} // namespace

UnsupportedTargetSelectionPath::UnsupportedTargetSelectionPath(const char* reason) : std::runtime_error(reason) {}

std::uint8_t TargetSelectionEffects::qualify_414b4d50(std::uint32_t receiver,
    std::uint32_t target_index, std::uint32_t scalar_word50) {
    return static_cast<std::uint8_t>(qualify_target_return_bits_ordinary(
        receiver, target_index, scalar_word50, *this));
}

std::uint8_t TargetSelectionEffects::entry_gate_413f6d50(std::uint32_t entry) {
    return static_cast<std::uint8_t>(target_entry_gate_return_bits_ordinary(entry, *this));
}

std::uint32_t select_target_ordinary(TargetSelectionDescriptorView descriptor,
    TargetSelectionEffects& effects) {
    return Selector{descriptor, effects}.run();
}

} // namespace fc
