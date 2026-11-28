#include "fc/point_scale.hpp"

namespace fc {
std::uint32_t point_scale_fstp32_bits_ordinary(std::uint32_t value) noexcept {
    if ((value & 0x7F800000u) == 0x7F800000u && (value & 0x007FFFFFu) != 0)
        return value | 0x00400000u;
    return value;
}

UnsupportedPointScalePath::UnsupportedPointScalePath(const char* reason)
    : std::runtime_error(reason) {}

std::uint32_t point_scale_load_bits_ordinary(PointScalarToken actor,
    PointScaleEffects& effects) {
    const auto state_offset = effects.state_offset();
    if (effects.read_word(actor, state_offset) != 0) {
        const auto metadata_offset = effects.metadata_offset();
        if (metadata_offset == 0)
            throw UnsupportedPointScalePath("uninitialized native point-scale metadata cache");
        const auto cell = effects.read_word(actor, metadata_offset);
        if (cell == 0) return 0x3F800000u;
        const auto metadata = effects.read_word(cell, 0);
        if (metadata == 0 || effects.read_word(metadata, 0x9C) != 1)
            return 0x3F800000u;
    }
    const auto scale_offset = effects.scale_offset();
    return effects.read_word(actor, scale_offset);
}

std::uint32_t point_scale_return_bits_ordinary(PointScalarToken actor,
    PointScaleEffects& effects) {
    return point_scale_fstp32_bits_ordinary(point_scale_load_bits_ordinary(actor, effects));
}

} // namespace fc
