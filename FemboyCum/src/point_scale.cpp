#include "fc/point_scale.hpp"

namespace fc {
namespace {
std::uint32_t load_store_float(std::uint32_t value) noexcept {
    if ((value & 0x7F800000u) == 0x7F800000u && (value & 0x007FFFFFu) != 0)
        return value | 0x00400000u;
    return value;
}
}

UnsupportedPointScalePath::UnsupportedPointScalePath(const char* reason)
    : std::runtime_error(reason) {}

std::uint32_t point_scale_return_bits_ordinary(PointScalarToken actor,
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
    return load_store_float(effects.read_word(actor, scale_offset));
}

} // namespace fc
