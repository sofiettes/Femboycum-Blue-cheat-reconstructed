#pragma once

#include "fc/point_scalar.hpp"
#include <array>
#include <cstdint>
#include <stdexcept>

namespace fc {

using PointSampleRow = std::array<std::uint32_t, 6>;
using PointSampleRows = std::array<PointSampleRow, 256>;
using PointSamplePairs = std::array<PointScalarBits2, 128>;

struct PointSampleBank {
    std::uint8_t cached_mode{};
    std::uint8_t initialized{};
    PointSampleRows rows{};
};

class UnsupportedPointSamplePath final : public std::runtime_error {
public:
    explicit UnsupportedPointSamplePath(const char* reason);
};

// Actual callees of412A6C90, with their caller's individual ST0 stores made
// explicit. random_f64 is the same412A53C0 callee as random_f32, but its first
// angle return is stored directly as binary64. It must not be narrowed through
// binary32. Math methods are420338D0 and42030390, each narrowed with FSTP DWORD.
// These dependencies may mutate bank state through an existing shared alias or
// throw. They preserve FP controls. No RNG implementation or CRT parity is
// inferred by this interface, and a failed call retains previous bank writes.
class PointSampleInitEffects {
public:
    virtual ~PointSampleInitEffects() = default;
    virtual std::uint32_t query_mode() = 0; // Object424B0000 vtable+34, full EAX.
    virtual void seed_random(std::uint32_t seed) = 0; // 412EA1B0, seeds1..256.
    virtual std::uint32_t random_f32(std::uint32_t low, std::uint32_t high) = 0;
    virtual std::uint64_t random_f64(std::uint32_t low, std::uint32_t high) = 0;
    virtual std::uint32_t math_420338d0_f32(double angle) = 0;
    virtual std::uint32_t math_42030390_f32(double angle) = 0;
};

// Complete initialized-TLS ordinary initializer. Preserves raw state bytes,
// normalized query comparison, the second query on a changed mode, early exit,
// all256 rows, mode-dependent call order and first/second-angle precision.
void initialize_point_sample_bank_ordinary(PointSampleBank& bank,
    PointSampleInitEffects& effects);

class PointSampleValueEffects {
public:
    virtual ~PointSampleValueEffects() = default;
    virtual std::uint16_t actor_tag(PointScalarToken actor) = 0;
    virtual std::uint32_t actor_scalar_bits(PointScalarToken actor) = 0;
    virtual std::uint32_t current_parameter_e4_bits() = 0;
    // Actual42032780 result after FSTP DWORD, with two separately widened
    // binary32 operands. Do not replace ST0 narrowing with an extra double
    // intermediate. A missing native/math dependency must be unsupported.
    virtual std::uint32_t pow_return_bits(double base, double exponent) = 0;
};

// Complete initialized-TLS ordinary41304340. index selects a24-byte row;
// supported defined input rows are0..255. The first two cells are saved before
// actor/property/pow calls; four later cells and parameter E4 are read at their
// actual stages. Returns native EAX/EDX bits. Special tag1C is transformed only
// for ordered actor-scalar<3. NaN skips that transform. FP: strict SSE2, nearest
// even, gradual underflow; full exception/status/NaN-payload parity is unproved.
PointScalarBits2 calculate_point_sample_ordinary(const PointSampleRows& rows,
    PointScalarToken actor, std::uint32_t index, std::uint32_t argument_bits,
    PointSampleValueEffects& effects);

class PointSampleWriterEffects : public PointSampleValueEffects {
public:
    // Acquisition only, in native read order. Seed ordering is supplied rather
    // than guessed or replaced by sequential indices. Invalid cells throw.
    virtual std::uint32_t seed_index(std::uint32_t sample) = 0;
    virtual PointScalarToken current_actor() = 0;
    virtual std::uint32_t saved_parameter_f0_bits() = 0;
};

// The two ordinary128-iteration writer loops4147B830/4147FE20, connected to the
// real41304340 projection above. Earlier pairs survive a later failed input or
// call. Rows, output and caller scratch are distinct valid storage. This does
// not implement the enclosing aim/fire owner, cache discovery or live binding.
void build_point_sample_pairs_ordinary(const PointSampleRows& rows,
    PointSamplePairs& output, PointSampleWriterEffects& effects);

} // namespace fc
