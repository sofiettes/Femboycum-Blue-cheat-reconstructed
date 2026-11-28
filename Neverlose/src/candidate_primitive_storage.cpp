#include "fc/candidate_primitive_storage.hpp"

namespace fc {
namespace {
using U = std::uint32_t;
using Effects = CandidatePrimitiveStorageEffects;

U word(Effects& effects, U token) {
    const auto bytes = effects.bind_bytes(token, 4);
    if (bytes.size() != 4)
        throw UnsupportedCandidateStoragePath("primitive storage DWORD binding has the wrong extent");
    return static_cast<U>(bytes[0]) | (static_cast<U>(bytes[1]) << 8) |
        (static_cast<U>(bytes[2]) << 16) | (static_cast<U>(bytes[3]) << 24);
}
void put(Effects& effects, U token, U value) {
    const auto bytes = effects.bind_bytes(token, 4);
    if (bytes.size() != 4)
        throw UnsupportedCandidateStoragePath("primitive storage DWORD binding has the wrong extent");
    for (unsigned i = 0; i < 4; ++i)
        bytes[i] = static_cast<std::uint8_t>(value >> (8u * i));
}
U native_count(U difference) noexcept {
    // SAR4 then IMUL CCCCCCCD. Keep literal wrap semantics for raw tokens,
    // including misaligned, descending and sign-bit-set descriptor differences.
    const U shifted = (difference >> 4) | ((difference & 0x80000000u) ? 0xF0000000u : 0u);
    return shifted * 0xCCCCCCCDu;
}
} // namespace

U grow_candidate_primitive_storage_return_bits_ordinary(U descriptor,
    U requested_argument_token, Effects& effects) {
    constexpr U maximum = 0x03333333u;
    const auto requested = word(effects, requested_argument_token);
    if (requested >= maximum + 1u)
        throw UnsupportedCandidateStoragePath("primitive growth length enters terminal412A3500");

    const auto initial_begin = word(effects, descriptor);
    const auto old_capacity = native_count(word(effects, descriptor + 8u) - initial_begin);
    const auto half_capacity = old_capacity >> 1;
    auto new_capacity = old_capacity + half_capacity;
    if (new_capacity <= requested) new_capacity = requested;
    if (old_capacity > maximum - half_capacity) new_capacity = maximum;
    if (new_capacity >= maximum + 1u)
        throw UnsupportedCandidateStoragePath("primitive growth capacity enters terminal412A24C0");

    const auto old_size = native_count(word(effects, descriptor + 4u) - initial_begin);
    const auto allocated_begin = new_capacity == 0 ? 0u :
        effects.allocate_aligned_41da7bac(new_capacity * 0x50u,
            new_capacity >= 0x34u ? 32u : 16u);

    const auto tail_count = word(effects, requested_argument_token) - old_size;
    if (tail_count != 0)
        effects.fill_4200cf20(allocated_begin + old_size * 0x50u, 0,
            tail_count * 0x50u);

    const auto copied_begin = word(effects, descriptor);
    const auto copy_bytes = word(effects, descriptor + 4u) - copied_begin;
    effects.copy_4200c9a0(allocated_begin, copied_begin, copy_bytes);
    if (copied_begin != 0) {
        const auto disposal_bytes = word(effects, descriptor + 8u) - copied_begin;
        effects.dispose_aligned_41da7bf3(copied_begin, disposal_bytes,
            disposal_bytes >= 0x1000u ? 32u : 16u);
    }

    put(effects, descriptor, allocated_begin);
    const auto final_requested = word(effects, requested_argument_token);
    put(effects, descriptor + 4u, allocated_begin + final_requested * 0x50u);
    const auto capacity_end = allocated_begin + new_capacity * 0x50u;
    put(effects, descriptor + 8u, capacity_end);
    return capacity_end;
}
} // namespace fc
