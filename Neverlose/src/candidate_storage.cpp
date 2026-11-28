#include "fc/candidate_storage.hpp"

#include <array>
#include <cstddef>

namespace fc {
namespace {
using U = std::uint32_t;
using Effects = CandidateStorageEffects;
std::span<std::uint8_t> bytes(Effects& effects, U token, U count) {
    auto result = effects.bind_bytes(token, count);
    if (result.size() != count)
        throw UnsupportedCandidateStoragePath("candidate storage binding has the wrong byte count");
    return result;
}
U word(Effects& effects, U token) {
    const auto value = bytes(effects, token, 4);
    return static_cast<U>(value[0]) | (static_cast<U>(value[1]) << 8) |
        (static_cast<U>(value[2]) << 16) | (static_cast<U>(value[3]) << 24);
}
void put(Effects& effects, U token, U value) {
    const auto target = bytes(effects, token, 4);
    for (unsigned i = 0; i < 4; ++i) target[i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::uint8_t byte(Effects& effects, U token) { return bytes(effects, token, 1)[0]; }
void put_byte(Effects& effects, U token, std::uint8_t value) { bytes(effects, token, 1)[0] = value; }
template<std::size_t N>
std::array<std::uint8_t, N> capture(Effects& effects, U token) {
    const auto source = bytes(effects, token, static_cast<U>(N));
    std::array<std::uint8_t, N> result;
    for (std::size_t i = 0; i < N; ++i) result[i] = source[i];
    return result;
}
template<std::size_t N>
void publish(Effects& effects, U token, const std::array<std::uint8_t, N>& value) {
    const auto target = bytes(effects, token, static_cast<U>(N));
    for (std::size_t i = 0; i < N; ++i) target[i] = value[i];
}
template<std::size_t N>
void chunk(Effects& effects, U destination, U source) {
    const auto value = capture<N>(effects, source);
    publish(effects, destination, value);
}
void clear_vector(Effects& effects, U object) {
    put(effects, object, 0); put(effects, object + 4u, 0); put(effects, object + 8u, 0);
}
void release_vector(Effects& effects, U object) {
    const auto begin = word(effects, object);
    if (begin == 0) return;
    const auto capacity = word(effects, object + 8u);
    const auto count = capacity - begin;
    effects.dispose_aligned_41da7bf3(begin, count, count >= 0x1000u ? 32u : 16u);
    clear_vector(effects, object);
}
void assign_vector(Effects& effects, U destination, U source) {
    release_vector(effects, destination);
    // Separate native DWORD loads/stores: earlier destination writes can alter
    // later source fields when the supplied raw ranges overlap.
    put(effects, destination, word(effects, source));
    put(effects, destination + 4u, word(effects, source + 4u));
    put(effects, destination + 8u, word(effects, source + 8u));
    clear_vector(effects, source);
}
void construct_vector(Effects& effects, U destination, U source) {
    const auto capacity = word(effects, source + 8u);
    put(effects, source + 8u, 0);
    const auto pair = capture<8>(effects, source);
    put(effects, source + 4u, 0); put(effects, source, 0);
    publish(effects, destination, pair); put(effects, destination + 8u, capacity);
}
void copy_first_result(Effects& effects, U destination, U source) {
    chunk<16>(effects, destination + 0xB0u, source + 0xB0u);
    chunk<16>(effects, destination + 0xA0u, source + 0xA0u);
    chunk<16>(effects, destination + 0x90u, source + 0x90u);
    const auto first = capture<16>(effects, source + 0x70u);
    const auto second = capture<16>(effects, source + 0x80u);
    publish(effects, destination + 0x80u, second);
    publish(effects, destination + 0x70u, first);
    put_byte(effects, destination + 0xC0u, 1);
}
void copy_replacement_result(Effects& effects, U destination, U source) {
    for (U offset = 0x70u; offset != 0x88u; offset += 4u)
        chunk<4>(effects, destination + offset, source + offset);
    const auto first = capture<16>(effects, source + 0x88u);
    const auto second = capture<16>(effects, source + 0x98u);
    publish(effects, destination + 0x88u, first);
    publish(effects, destination + 0x98u, second);
    chunk<16>(effects, destination + 0xA8u, source + 0xA8u);
    chunk<8>(effects, destination + 0xB8u, source + 0xB8u);
}
U allocate(Effects& effects, U count, U stride, U alignment_threshold) {
    auto size = count * stride;
    if (count >= alignment_threshold) {
        size += 0x23u;
        const auto allocation = effects.allocate_41da7b7c(size);
        const auto result = (allocation + 0x23u) & 0xFFFFFFE0u;
        put(effects, result - 4u, allocation);
        return result;
    }
    return count == 0 ? 0u : effects.allocate_41da7b7c(size);
}
void dispose_vector_block(Effects& effects, U begin, U capacity) {
    auto size = capacity - begin;
    auto allocation = begin;
    if (size >= 0x1000u) {
        allocation = word(effects, begin - 4u);
        if (begin - 4u - allocation >= 0x20u)
            throw UnsupportedCandidateStoragePath("candidate storage header enters terminal42028CEF");
        size += 0x23u;
    }
    effects.dispose_41da7be5(allocation, size);
}
} // namespace

UnsupportedCandidateStoragePath::UnsupportedCandidateStoragePath(const char* reason) : std::runtime_error(reason) {}

void destroy_candidate_nested_storage_ordinary(U object, Effects& effects) {
    for (const auto offset : std::array<U, 4>{0x24u, 0x18u, 0xCu, 0u})
        release_vector(effects, object + offset);
}

U move_candidate_nested_storage_ordinary(U destination, U source, Effects& effects) {
    if (destination == source) return destination;
    for (const auto offset : std::array<U, 4>{0u, 0xCu, 0x18u, 0x24u})
        assign_vector(effects, destination + offset, source + offset);
    return destination;
}

void destroy_candidate_storage_ordinary(U candidate, Effects& effects) {
    destroy_candidate_nested_storage_ordinary(candidate + 0x13Cu, effects);
    for (const auto offset : std::array<U, 5>{0x128u, 0x11Cu, 0x110u, 0x104u, 0xF8u})
        release_vector(effects, candidate + offset);
}

U move_candidate_storage_ordinary(U destination, U source, Effects& effects) {
    chunk<8>(effects, destination, source);
    for (const auto offset : std::array<U, 3>{8u, 0xCu, 0x10u})
        chunk<4>(effects, destination + offset, source + offset);
    chunk<8>(effects, destination + 0x64u, source + 0x64u);
    for (const auto offset : std::array<U, 3>{0x54u, 0x44u, 0x34u})
        chunk<16>(effects, destination + offset, source + offset);
    const auto first = capture<16>(effects, source + 0x14u);
    const auto second = capture<16>(effects, source + 0x24u);
    publish(effects, destination + 0x24u, second);
    publish(effects, destination + 0x14u, first);
    if (byte(effects, source + 0xC0u) == 0) put_byte(effects, destination + 0xC0u, 0);
    else if (byte(effects, destination + 0xC0u) == 0) copy_first_result(effects, destination, source);
    else copy_replacement_result(effects, destination, source);
    chunk<16>(effects, destination + 0xE8u, source + 0xE8u);
    const auto flags = capture<16>(effects, source + 0xC8u);
    const auto values = capture<16>(effects, source + 0xD8u);
    publish(effects, destination + 0xD8u, values);
    publish(effects, destination + 0xC8u, flags);
    for (const auto offset : std::array<U, 5>{0xF8u, 0x104u, 0x110u, 0x11Cu, 0x128u}) {
        if (destination != source) assign_vector(effects, destination + offset, source + offset);
    }
    put_byte(effects, destination + 0x138u, byte(effects, source + 0x138u));
    put(effects, destination + 0x134u, word(effects, source + 0x134u));
    move_candidate_nested_storage_ordinary(destination + 0x13Cu, source + 0x13Cu, effects);
    return destination;
}

U construct_candidate_storage_move_ordinary(U destination, U source, Effects& effects) {
    effects.copy_4200c9a0(destination, source, 0xF8u);
    for (const auto offset : std::array<U, 5>{0xF8u, 0x104u, 0x110u, 0x11Cu, 0x128u})
        construct_vector(effects, destination + offset, source + offset);
    put(effects, destination + 0x134u, word(effects, source + 0x134u));
    put_byte(effects, destination + 0x138u, byte(effects, source + 0x138u));
    for (const auto offset : std::array<U, 4>{0x13Cu, 0x148u, 0x154u, 0x160u})
        construct_vector(effects, destination + offset, source + offset);
    return destination;
}

U reserve_candidate_storage_ordinary(U descriptor, U requested_pointer, Effects& effects) {
    const auto requested = word(effects, requested_pointer);
    if (requested >= 0xB21643u)
        throw UnsupportedCandidateStoragePath("candidate reserve length enters terminal412A24C0");
    const auto initial_begin = word(effects, descriptor);
    const auto initial_end = word(effects, descriptor + 4u);
    const auto allocated_begin = allocate(effects, requested, 0x170u, 12u);
    auto cursor = word(effects, descriptor);
    const auto moved_end = word(effects, descriptor + 4u);
    auto disposed_begin = moved_end;
    if (cursor != moved_end) {
        auto output = allocated_begin;
        do {
            construct_candidate_storage_move_ordinary(output, cursor, effects);
            output += 0x170u; cursor += 0x170u;
        } while (cursor != moved_end);
        disposed_begin = word(effects, descriptor);
    }
    const auto final_requested = word(effects, requested_pointer);
    if (disposed_begin != 0) {
        const auto destroyed_end = word(effects, descriptor + 4u);
        cursor = disposed_begin;
        if (cursor != destroyed_end) {
            do {
                destroy_candidate_storage_ordinary(cursor, effects);
                cursor += 0x170u;
            } while (cursor != destroyed_end);
            disposed_begin = word(effects, descriptor);
        }
        const auto capacity = word(effects, descriptor + 8u);
        dispose_vector_block(effects, disposed_begin, capacity);
    }
    put(effects, descriptor, allocated_begin);
    put(effects, descriptor + 4u, allocated_begin + initial_end - initial_begin);
    const auto capacity = allocated_begin + final_requested * 0x170u;
    put(effects, descriptor + 8u, capacity);
    return capacity;
}

U reserve_candidate_pointer_storage_ordinary(U descriptor, U requested_pointer, Effects& effects) {
    const auto requested = word(effects, requested_pointer);
    if (requested >= 0x40000000u)
        throw UnsupportedCandidateStoragePath("pointer reserve length enters terminal412A24C0");
    const auto initial_begin = word(effects, descriptor);
    const auto initial_end = word(effects, descriptor + 4u);
    if (requested >= 0x400u && requested >= 0x3FFFFFF8u)
        throw UnsupportedCandidateStoragePath("aligned pointer reserve length enters terminal412A24C0");
    const auto allocated_begin = allocate(effects, requested, 4u, 0x400u);
    const auto copy_begin = word(effects, descriptor);
    const auto copy_end = word(effects, descriptor + 4u);
    effects.copy_4200c9a0(allocated_begin, copy_begin, copy_end - copy_begin);
    const auto final_requested = word(effects, requested_pointer);
    const auto disposed_begin = word(effects, descriptor);
    if (disposed_begin != 0) {
        const auto capacity = word(effects, descriptor + 8u);
        dispose_vector_block(effects, disposed_begin, capacity);
    }
    put(effects, descriptor, allocated_begin);
    put(effects, descriptor + 4u, allocated_begin + initial_end - initial_begin);
    const auto capacity = allocated_begin + final_requested * 4u;
    put(effects, descriptor + 8u, capacity);
    return capacity;
}

} // namespace fc
