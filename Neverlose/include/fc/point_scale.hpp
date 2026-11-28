#pragma once

#include "fc/point_scalar_context.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

class UnsupportedPointScalePath final : public std::runtime_error {
public:
    explicit UnsupportedPointScalePath(const char* reason);
};

// Initialized cached offsets42501CA8/424F4AE8/42501CB0. No native property
// resolver, pointer discovery or TLS initializer is supplied. read_word denotes
// the actual valid object's DWORD at offset; undefined inputs must throw.
class PointScaleEffects {
public:
    virtual ~PointScaleEffects() = default;
    virtual std::uint32_t state_offset() = 0;
    virtual std::uint32_t metadata_offset() = 0;
    virtual std::uint32_t scale_offset() = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
};

// The selected MOVSS value before the native local spill and FLD. Signaling
// NaNs remain signaling in this raw data result. The same initialized-cache
// and lazy-read requirements as the return projection below apply.
std::uint32_t point_scale_load_bits_ordinary(PointScalarToken actor,
    PointScaleEffects& effects);

// Masked-nearest FLD DWORD followed by the observed caller FSTP DWORD, without
// claiming FP-status/trap parity. Kept separate so native raw spill bytes can
// remain visible before this return conversion quiets a signaling NaN.
std::uint32_t point_scale_fstp32_bits_ordinary(std::uint32_t raw_bits) noexcept;

// Complete initialized-TLS, nonzero-metadata-cache ordinary413F77E0. If the
// actor's state DWORD is zero, read its scale property directly. Otherwise two
// nullable metadata pointers and metadata+9C==1 select that same property;
// other defined paths return1. Missing metadata cache enters an unreconstructed
// native initializer and raises unsupported only when this path consumes it.
// Return is the observed FLD binary32 then caller FSTP binary32 value: finite
// values/infinities/signed zeros retain bits, signaling NaNs are quieted. This
// does not reproduce FP status, traps, native fault/SEH or other ST0 consumers.
std::uint32_t point_scale_return_bits_ordinary(PointScalarToken actor,
    PointScaleEffects& effects);

} // namespace fc
