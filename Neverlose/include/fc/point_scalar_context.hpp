#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace fc {

// Authored storage for the observed +0..+D7 calculation context. Pointer words
// are opaque x86 tokens. This is not a native engine class or a live binding.
using PointScalarContext = std::array<std::uint8_t, 0xD8>;
using PointScalarToken = std::uint32_t;
using PointScalarBits3 = std::array<std::uint32_t, 3>;

namespace point_scalar_detail {

// Callers use only fixed in-range offsets recovered for this context. Explicit
// little-endian access avoids alignment, aliasing and host-pointer assumptions.
inline std::uint32_t word(const PointScalarContext& context, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(context[offset]) |
        (static_cast<std::uint32_t>(context[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(context[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(context[offset + 3]) << 24);
}

inline void store(PointScalarContext& context, std::size_t offset, std::uint32_t value) noexcept {
    for (unsigned index = 0; index < 4; ++index)
        context[offset + index] = static_cast<std::uint8_t>(value >> (index * 8));
}

inline PointScalarBits3 vector(const PointScalarContext& context, std::size_t offset) noexcept {
    return {word(context, offset), word(context, offset + 4), word(context, offset + 8)};
}

inline void store_vector(PointScalarContext& context, std::size_t offset,
                         const PointScalarBits3& value) noexcept {
    for (std::size_t index = 0; index < 3; ++index)
        store(context, offset + index * 4, value[index]);
}

} // namespace point_scalar_detail
} // namespace fc
