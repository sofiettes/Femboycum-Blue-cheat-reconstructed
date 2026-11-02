#include "fc/candidate_feedback.hpp"

#include <bit>
#include <cstddef>
#include <emmintrin.h>

namespace fc {
namespace {
std::uint32_t word(const CandidateResultRecord& bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
void store(CandidateResultRecord& bytes, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned i = 0; i != 4; ++i)
        bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}
std::int32_t signed_bits(std::uint32_t value) noexcept { return std::bit_cast<std::int32_t>(value); }
__m128 scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(signed_bits(value)));
}
bool qualifies(CandidateResultRecord& candidate, std::uint32_t kind, CandidateFeedbackEffects& effects) {
    const auto result = scalar(effects.prescreen_414793d0_return_bits(candidate, kind));
    const auto threshold = _mm_cvtsi32_ss(_mm_setzero_ps(), signed_bits(word(candidate, 0x54)));
    if ((_mm_movemask_ps(_mm_cmpge_ss(result, threshold)) & 1) == 0) return false;
    const auto truncated = _mm_cvttss_si32(result);
    return signed_bits(word(candidate, 0x50)) <= truncated;
}
}

std::uint32_t read_candidate_feedback_compact_cached_ordinary(std::uint32_t entry,
    std::uint32_t unused_object, std::uint32_t target, CandidateFeedbackEffects& effects) {
    static_cast<void>(unused_object);
    bool enabled = (effects.read_byte(entry + 0xB0u) & 0x40u) != 0;
    if (enabled) {
        const auto profile = effects.read_word(0x424F639Cu);
        const auto selector = effects.read_byte(profile + 0x5EEu);
        enabled = effects.read_byte(profile + 0x5EDu - static_cast<std::uint32_t>(selector < 1u)) != 0;
    }
    if (!enabled || effects.gate_41b71c70() != 0) {
        effects.write_word(entry + 0x50u, 0);
        effects.write_word(entry + 0x54u, 0);
        return 0;
    }
    const auto cached_stamp = effects.read_word(entry + 0x54u);
    const auto stamp = effects.read_word(0x424F4B18u);
    if (cached_stamp == stamp) return effects.read_word(entry + 0x50u);
    const auto result = read_target_feedback_compact_ordinary(entry, target, effects);
    effects.write_word(entry + 0x50u, result);
    const auto fresh = effects.read_word(0x424F4B18u);
    effects.write_word(entry + 0x54u, fresh);
    return result;
}

void prepare_candidate_feedback_ordinary(CandidateResultRecord& candidate,
    std::uint32_t reference_token, CandidateFeedbackEffects& effects) {
    const auto object = word(candidate, 0);
    const auto bypass = effects.query_41b72a10_byte_13c(object);
    store(candidate, 0xE0, 0);
    store(candidate, 0xDC, 0);
    store(candidate, 0xE4, 0);
    bool qualified = false;
    if ((candidate[0x58] & 4u) != 0 && qualifies(candidate, 3, effects)) qualified = true;
    else if ((candidate[0x58] & 2u) != 0 && qualifies(candidate, 2, effects)) qualified = true;
    candidate[0x19] = static_cast<std::uint8_t>(qualified);
    const auto flag_entry = word(candidate, 4);
    const auto flags = effects.read_word(flag_entry + 0xB0u);
    effects.write_word(flag_entry + 0xB0u, qualified ? flags | 0x400u : flags & 0xFFFFFBFFu);
    if (bypass != 0) return;

    const auto compact_entry = word(candidate, 4);
    const auto compact_target = word(candidate, 0x4C);
    const auto compact_object = word(candidate, 0);
    const auto compact = read_candidate_feedback_compact_cached_ordinary(
        compact_entry, compact_object, compact_target, effects);
    store(candidate, 0xE0, compact);
    const auto reader_entry = word(candidate, 4);
    const auto reader_target = word(candidate, 0x4C);
    const auto reader_object = word(candidate, 0);
    const auto selected = read_target_feedback_cached_ordinary(
        reader_entry, reader_object, reader_target, reference_token, effects);
    store(candidate, 0xDC, selected);
    const auto reason_entry = word(candidate, 4);
    store(candidate, 0xE4, effects.read_word(reason_entry + 0x58u));
}

} // namespace fc
