#include "fc/target_feedback_compact.hpp"

#include <bit>

namespace fc {
namespace {
std::uint32_t decide(const TargetFeedbackPointerVector& vector,
    TargetFeedbackCompactEffects& effects) {
    std::uint32_t selected = 0;
    bool found = false;
    for (auto cursor = vector.begin; cursor != vector.end; cursor += 4u) {
        const auto entry = effects.read_word(cursor);
        if (effects.read_word(entry + 0x14u) == 0) continue;
        if (effects.read_byte(entry + 0x1Cu) == 0) continue;
        selected = entry;
        found = true;
        break;
    }
    if (!found) return 0;
    if (effects.read_byte(selected + 0x28u) != 0)
        return effects.read_word(selected + 0x30u);
    const auto pairs = effects.read_word(selected + 0x3Cu);
    const auto pairs_end = effects.read_word(selected + 0x40u);
    if (pairs_end - pairs == 8u && effects.read_word(pairs) == 1u) return 1;

    for (auto cursor = vector.begin; cursor != vector.end; cursor += 4u) {
        const auto entry = effects.read_word(cursor);
        if (effects.read_byte(entry + 0x1Cu) == 0) continue;
        if (effects.read_word(entry + 0x10u) == 1u &&
            (effects.read_word(entry + 0x14u) & 0xFFFFFFFEu) != 4u) return 1;
        break;
    }
    std::uint32_t prefix_count = 0;
    for (auto cursor = vector.begin; cursor != vector.end; cursor += 4u) {
        const auto entry = effects.read_word(cursor);
        if (effects.read_byte(entry + 0x1Cu) == 0) continue;
        if (effects.read_word(entry + 0x10u) != 1u) break;
        prefix_count += static_cast<std::uint32_t>(
            (effects.read_word(entry + 0x14u) & 0xFFFFFFFEu) == 4u);
    }
    if (std::bit_cast<std::int32_t>(prefix_count) > 2) return 0;

    std::uint32_t matches = 0;
    for (auto cursor = vector.begin; cursor != vector.end; cursor += 4u) {
        const auto entry = effects.read_word(cursor);
        if (effects.read_byte(entry + 0x1Cu) == 0) continue;
        if ((effects.read_word(entry + 0x14u) & 0xFFFFFFFEu) == 4u) continue;
        if (effects.read_word(entry + 0x10u) == 1u) continue;
        if (effects.read_byte(entry + 0x1Bu) != 0) {
            const auto selection = effects.read_word(entry + 0xCu);
            if (selection - 1u > 1u) continue;
        }
        if (std::bit_cast<std::int32_t>(matches) > 1) return 1;
        ++matches;
    }
    return 0;
}
void release(const TargetFeedbackPointerVector& vector, TargetFeedbackCompactEffects& effects) {
    if (vector.begin == 0) return;
    auto allocation = vector.begin;
    auto byte_size = vector.capacity - vector.begin;
    if (byte_size >= 0x1000u) {
        const auto original = effects.read_word(vector.begin - 4u);
        if ((vector.begin - 4u) - original >= 0x20u)
            throw UnsupportedTargetFeedbackCompactPath("allocation metadata enters terminal42028CEF");
        byte_size += 0x23u;
        allocation = original;
    }
    effects.release_41da7be5(allocation, byte_size);
}
}

UnsupportedTargetFeedbackCompactPath::UnsupportedTargetFeedbackCompactPath(const char* reason)
    : std::runtime_error(reason) {}

std::uint32_t read_target_feedback_compact_ordinary(std::uint32_t context,
    std::uint32_t target, TargetFeedbackCompactEffects& effects) {
    TargetFeedbackPointerVector vector{};
    const auto slot = effects.owner_base() + target * 68u;
    effects.collect_414c3840(slot, vector, context, 0);
    const auto result = decide(vector, effects);
    release(vector, effects);
    return result;
}

} // namespace fc
