#include "fc/target_selection_helpers.hpp"

#include <bit>

namespace fc {
namespace {
std::int32_t signed_bits(std::uint32_t value) noexcept {
    return std::bit_cast<std::int32_t>(value);
}
std::uint32_t magnitude(std::uint32_t value) noexcept {
    const auto negated = 0u - value;
    return signed_bits(negated) < 0 ? value : negated;
}
} // namespace

std::uint32_t qualify_target_return_bits_ordinary(std::uint32_t receiver,
    std::uint32_t target_index, std::uint32_t scalar_word50,
    TargetSelectionHelperInputs& inputs) {
    const auto begin = inputs.read_word(receiver, 0x1154);
    const auto end = inputs.read_word(receiver, 0x1158);
    if (begin == end) return 0;
    const auto now = inputs.global_word(0x424F4B18u);
    auto cursor = begin + 0xF1A0u;
    for (;;) {
        const auto record = cursor - 0xF1A0u;
        const auto stamp = inputs.read_word(record, 0x1C);
        const auto recent = magnitude(now - stamp) < 0x20u;
        const auto index = inputs.read_word(record, 0x18);
        const auto enabled = inputs.read_byte(record, 0xCC);
        const auto threshold = inputs.read_word(record, 0xA8);
        const auto scalar = inputs.read_word(record, 0xB0);
        const bool match = recent && index == target_index && enabled != 0 &&
            signed_bits(threshold) >= 0x5B && signed_bits(scalar) > signed_bits(scalar_word50);
        const auto result = (scalar_word50 & 0xFFFFFF00u) | static_cast<std::uint32_t>(match);
        if (match || cursor == end) return result;
        cursor += 0xF1A0u;
    }
}

std::uint32_t target_entry_gate_return_bits_ordinary(std::uint32_t entry,
    TargetSelectionHelperInputs& inputs) {
    const auto original = inputs.global_word(0x4223DC24u);
    const auto adjusted = original + (original >> 31);
    const auto half = (adjusted >> 1) | (adjusted & 0x80000000u);
    auto maximum = inputs.read_word(entry, 0x40) + 8u;
    if (signed_bits(maximum) <= signed_bits(half)) maximum = half;
    auto time = inputs.global_word(0x424B1C74u);
    time += inputs.global_word(0x424F4B7Cu);
    auto limit = inputs.global_word(0x4223E328u) + 0x10u;
    if (signed_bits(maximum) < signed_bits(limit)) limit = maximum;
    limit += inputs.read_word(entry, 0x84);
    return (maximum & 0xFFFFFF00u) | static_cast<std::uint32_t>(signed_bits(time) > signed_bits(limit));
}

} // namespace fc
