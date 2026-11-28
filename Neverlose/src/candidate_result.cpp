#include "fc/candidate_result.hpp"

#include <bit>
#include <cstddef>
#include <limits>

namespace fc {
namespace {

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559 &&
              std::numeric_limits<float>::digits == 24);

template<class Storage>
std::uint32_t word(const Storage& bytes,
                   std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}
template<class Storage>
std::int32_t signed_word(const Storage& bytes,
                         std::size_t offset) noexcept {
    return std::bit_cast<std::int32_t>(word(bytes, offset));
}
template<class Storage>
float scalar(const Storage& bytes, std::size_t offset) noexcept {
    return std::bit_cast<float>(word(bytes, offset));
}
template<class Storage>
void store(Storage& bytes, std::size_t offset,
           std::uint32_t value) noexcept {
    for (unsigned index = 0; index < 4; ++index)
        bytes[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
}
float mul32(float left, float right) noexcept {
    volatile float result = left * right;
    return result;
}
float add32(float left, float right) noexcept {
    volatile float result = left + right;
    return result;
}
float sub32(float left, float right) noexcept {
    volatile float result = left - right;
    return result;
}
bool group23(std::uint32_t value) noexcept { return (value & ~1u) == 2u; }
bool ordered_nonzero(float value) noexcept {
    // UCOMISS value,0 followed by JNE: unordered sets ZF, so does not branch.
    return value < 0.0f || value > 0.0f;
}
std::int32_t difference(std::uint32_t left, std::uint32_t right) noexcept {
    return std::bit_cast<std::int32_t>(left - right);
}
std::uint32_t unsigned_magnitude(std::uint32_t value) noexcept {
    return std::bit_cast<std::int32_t>(value) < 0 ? 0u - value : value;
}

void copy_chunk(CandidateResultRecord& candidate, CandidatePointConstView point,
                std::size_t offset, std::size_t size) noexcept {
    // The native caller supplies separate result and candidate storage.
    for (std::size_t index = 0; index < size; ++index)
        candidate[0x70 + offset + index] = point[offset + index];
}
void copy_first(CandidateResultRecord& candidate,
                CandidatePointConstView point) noexcept {
    // Native descending vector stores precede publishing the active byte.
    copy_chunk(candidate, point, 0x40, 0x10);
    copy_chunk(candidate, point, 0x30, 0x10);
    copy_chunk(candidate, point, 0x20, 0x10);
    copy_chunk(candidate, point, 0x10, 0x10);
    copy_chunk(candidate, point, 0, 0x10);
    candidate[0xc0] = 1;
}
void copy_replacement(CandidateResultRecord& candidate,
                      CandidatePointConstView point) noexcept {
    for (std::size_t offset = 0; offset < 0x18; offset += 4)
        copy_chunk(candidate, point, offset, 4);
    copy_chunk(candidate, point, 0x18, 0x10);
    copy_chunk(candidate, point, 0x28, 0x10);
    copy_chunk(candidate, point, 0x38, 0x10);
    copy_chunk(candidate, point, 0x48, 8);
}

template<class Storage, class CandidateBinding, class EntryFlags>
CandidateResultOutcome reduce_body(
    Storage& accumulator, CandidatePointConstView point,
    CandidateResultProfile& profile, CandidateBinding&& candidate_binding,
    EntryFlags&& entry_flags) {
    std::uint8_t priority = accumulator[7];
    const auto kind = word(point, 0x1c);
    const auto load_profile = [&profile](std::uint32_t& flags) noexcept {
        const auto index = profile.read_index();
        if (index >= 16) return false;
        flags = profile.read_flags(index);
        return true;
    };
    if (!group23(kind)) {
        auto& candidate = candidate_binding();
        const bool active = candidate[0xc0] != 0;
        const auto special_allowed = [&]() noexcept {
            return candidate[0x138] == 0 || signed_word(point, 0x28) >= 3;
        };
        if (!active && accumulator[6] != 0) {
            std::uint32_t flags{};
            if (!load_profile(flags)) return CandidateResultOutcome::UnsupportedProfileIndex;
            if ((flags & 8u) == 0 &&
                !(kind == 1 && (flags & 4u) != 0 && point[0x25] != 0 && special_allowed()))
                return CandidateResultOutcome::Retained;
        } else if (active && group23(word(candidate, 0x8c))) {
            if (accumulator[6] != 0) {
                std::uint32_t flags{};
                if (!load_profile(flags)) return CandidateResultOutcome::UnsupportedProfileIndex;
                const bool special_distance = kind == 1 && (flags & 8u) != 0 &&
                    difference(word(candidate, 0xa0), word(point, 0x30)) > 1;
                if (!special_distance &&
                    !(kind == 1 && (flags & 4u) != 0 && point[0x25] != 0 && special_allowed()))
                    return CandidateResultOutcome::Retained;
            } else if (priority != 0) {
                std::uint32_t flags{};
                if (!load_profile(flags)) return CandidateResultOutcome::UnsupportedProfileIndex;
                if (kind == 1 && (flags & 8u) != 0 &&
                    difference(word(candidate, 0xa0), word(point, 0x30)) > 1) {
                    priority = 0;
                } else {
                    priority = 1;
                    if (kind == 1 && (flags & 4u) != 0 && point[0x25] != 0)
                        priority = candidate[0x138] != 0 && signed_word(point, 0x28) < 3;
                }
            }
        }
    }

    constexpr float weight = 0.009999999776482582f;
    const float weighted = mul32(mul32(scalar(point, 0x3c), weight), scalar(point, 0x34));
    store(accumulator, 0x18, std::bit_cast<std::uint32_t>(
        add32(weighted, scalar(accumulator, 0x18))));
    const float aggregate34 = scalar(point, 0x34);
    if (aggregate34 >= scalar(accumulator, 0x14)) {
        store(accumulator, 0x14, word(point, 0x34));
        // MAXSS selects its second operand for equality or unordered operands.
        store(accumulator, 0x10,
            scalar(accumulator, 0x10) > scalar(point, 0x3c)
                ? word(accumulator, 0x10) : word(point, 0x3c));
    }
    if (point[0x25] != 0 && scalar(point, 0x3c) > scalar(accumulator, 0xc))
        store(accumulator, 0xc, word(point, 0x3c));

    auto& candidate = candidate_binding();
    if (candidate[0xc0] == 0) {
        copy_first(candidate, point);
        return CandidateResultOutcome::FirstSelected;
    }
    const auto finish = [&](bool replace) noexcept {
        if (!replace) return CandidateResultOutcome::Retained;
        copy_replacement(candidate, point);
        return CandidateResultOutcome::Replaced;
    };
    const bool new_high = signed_word(point, 0x28) >= 3;
    const bool old_high = signed_word(candidate, 0x98) >= 3;
    if (accumulator[8] != 0) {
        if ((entry_flags(candidate) & 4u) != 0) {
            if (new_high != old_high) return finish(new_high);
            if (point[0x25] != candidate[0x95]) return finish(point[0x25] != 0);
        } else {
            if (point[0x25] != candidate[0x95]) return finish(point[0x25] != 0);
            if (new_high != old_high) return finish(new_high);
        }
    }
    const auto current_kind = word(point, 0x1c);
    if (priority != 0 && group23(current_kind) != group23(word(candidate, 0x8c)))
        return finish(group23(current_kind));
    const bool new_composite = point[0x23] != 0 && point[0x25] != 0;
    const bool old_composite = candidate[0x93] != 0 && candidate[0x95] != 0;
    if (new_composite != old_composite) return finish(new_composite);

    const std::uint32_t threshold =
        ((point[0x23] != 0 && candidate[0x93] != 0) || accumulator[5] != 0) ? 1u : 0u;
    const auto gap = unsigned_magnitude(word(point, 0x30) - word(candidate, 0xa0));
    const auto prefer3c = [&]() noexcept {
        return scalar(point, 0x3c) > scalar(candidate, 0xac);
    };
    if (gap > threshold) return finish(prefer3c());

    const float new34 = scalar(point, 0x34);
    const float delta = sub32(new34, scalar(candidate, 0xa4));
    const float absolute = std::bit_cast<float>(
        std::bit_cast<std::uint32_t>(delta) & 0x7fffffffu);
    if (absolute > 5.0f) return finish(new34 > scalar(candidate, 0xa4));
    const auto greater_integer = [&](std::size_t point_offset, std::size_t old_offset) noexcept {
        return signed_word(point, point_offset) > signed_word(candidate, old_offset);
    };
    if ((entry_flags(candidate) & 4u) == 0) {
        if (word(point, 0x2c) != word(candidate, 0x9c))
            return finish(greater_integer(0x2c, 0x9c));
        if (word(point, 0x28) != word(candidate, 0x98))
            return finish(greater_integer(0x28, 0x98));
    } else {
        if (word(point, 0x28) != word(candidate, 0x98))
            return finish(greater_integer(0x28, 0x98));
        if (word(point, 0x2c) != word(candidate, 0x9c))
            return finish(greater_integer(0x2c, 0x9c));
    }
    if (ordered_nonzero(delta)) return finish(new34 > scalar(candidate, 0xa4));
    if (point[0x21] != candidate[0x91]) return finish(point[0x21] != 0);
    if (point[0x22] != candidate[0x92]) return finish(point[0x22] != 0);
    if (scalar(candidate, 0xa8) >= scalar(point, 0x38))
        return CandidateResultOutcome::Retained;
    return finish(prefer3c());
}

} // namespace

CandidateResultOutcome reduce_candidate_result(
    std::uint32_t& counter, CandidateResultAccumulator& accumulator,
    CandidateResultRecord& candidate, const CandidatePointResult& point,
    std::uint32_t entry_flags, CandidateResultProfile& profile) noexcept {
    return reduce_candidate_result(counter, accumulator, candidate,
        CandidatePointConstView{point}, entry_flags, profile);
}

CandidateResultOutcome reduce_candidate_result(
    std::uint32_t& counter, CandidateResultAccumulator& accumulator,
    CandidateResultRecord& candidate, CandidatePointConstView point,
    std::uint32_t entry_flags, CandidateResultProfile& profile) noexcept {
    ++counter;
    return reduce_body(accumulator, point, profile,
        [&]() noexcept -> CandidateResultRecord& { return candidate; },
        [&](CandidateResultRecord&) noexcept { return entry_flags; });
}

CandidateResultOutcome reduce_candidate_result(
    CandidateResultLiveInputs& inputs, CandidatePointConstView point,
    CandidateResultProfile& profile) {
    auto counter = inputs.counter_view();
    store(counter, 0, word(counter, 0) + 1u);
    auto accumulator = inputs.accumulator_view();
    return reduce_body(accumulator, point, profile,
        [&]() -> CandidateResultRecord& {
            return inputs.candidate_for_token(word(accumulator, 0));
        },
        [&](CandidateResultRecord& candidate) {
            return inputs.entry_flags(candidate);
        });
}

} // namespace fc
