#pragma once

#include "fc/antiaim_prepare.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

using NestedPrepareToken = std::uint32_t;

class UnsupportedNestedPreparePath final : public std::runtime_error {
public:
    UnsupportedNestedPreparePath() : std::runtime_error("unsupported nested preparation pointer/property path") {}
};

// Explicit ordinary-path dependencies for native 41362A50 and 413609A0.
// Tokens denote caller-owned valid native-domain objects, not discovered game
// pointers. Property caches must already be initialized with valid offsets.
// A property accessor must throw UnsupportedNestedPreparePath for unresolved,
// invalid or zero neighbor offsets; TLS/error-formatting paths are not replaced
// by fabricated property values. Entity tokens <=3FFFF are explicitly unsupported.
class AntiAimNestedPrepareEffects {
public:
    virtual ~AntiAimNestedPrepareEffects() = default;
    virtual std::uint32_t counter() = 0; // 424F4B7C.
    virtual void write_output_counter(std::uint32_t value) = 0; // 4250097C.
    virtual std::uint8_t disabled_byte() = 0; // 425009E8.
    virtual void write_active_byte(std::uint8_t value) = 0; // 425009E9.
    virtual std::uint8_t setting_selector() = 0; // Setting +17B46.
    virtual std::uint8_t setting_byte(bool alternate) = 0; // +17B44/+17B45.
    virtual std::uint32_t command_buttons() = 0;
    virtual void write_command_buttons(std::uint32_t value) = 0;
    virtual std::uint32_t original_input_buttons() = 0; // 424F4B10, reread lazily.
    virtual NestedPrepareToken current_entity() = 0;
    // Opaque DWORD at entity + resolved(m_flDuckSpeed) + 0x4C.
    virtual std::uint32_t entity_neighbor_bits(NestedPrepareToken entity) = 0;
    virtual std::uint32_t entity_flags(NestedPrepareToken entity) = 0;
    virtual bool freeze_period() = 0;
    virtual NestedPrepareToken shared_object() = 0; // 4223F428.
    virtual std::uint32_t shared_current(NestedPrepareToken object) = 0; // +4D30.
    virtual std::uint32_t last_duck_time_bits(NestedPrepareToken entity) = 0;
    // Cached sv_timebetweenducks, virtual+30 ST0 narrowed to binary32 by FSTP.
    virtual std::uint32_t duck_interval_convar_bits() = 0;
    virtual std::uint32_t interval_bits() = 0; // [4223CA04]+20.
    virtual std::uint32_t entity_tickbase(NestedPrepareToken entity) = 0;
    virtual std::uint32_t duck_speed_bits(NestedPrepareToken entity) = 0;
    virtual NestedPrepareToken duck_amount_reference(NestedPrepareToken entity) = 0;
    virtual std::uint32_t duck_amount_bits(NestedPrepareToken property) = 0;
    virtual std::uint8_t integer_setting_selector() = 0; // Raw bank byte +17854.
    virtual std::uint32_t integer_setting(std::uint8_t index) = 0; // +1784C+index*4.
    virtual std::uint32_t integer_limit() = 0; // 4223FE20, signed minimum.
    virtual std::uint8_t publish_blocker() = 0; // 424B1C9C.
    virtual std::uint8_t publish_enabled() = 0; // 425007F0.
    virtual NestedPrepareToken published_object() = 0; // 424FDD5C.
    virtual void write_published_byte(NestedPrepareToken object, std::uint8_t value) = 0;
    virtual void write_published_blocker(NestedPrepareToken object, std::uint8_t value) = 0; // +30.
};

// Complete selected ordinary eligibility body. Every call repeats its own lazy
// setting/entity/global reads. The freeze helper and property backends stay explicit.
std::uint8_t anti_aim_nested_eligible(AntiAimNestedPrepareEffects& effects);

// Bounded ordinary reconstruction of 41362A50. This directly shares the parent's
// state: clear_word28 low/high bytes are native +28/+29, and clear_words30[0..3]
// are +30/+34/+38/+3C. window_bits is the separate raw binary32 field +2B8.
// No copies, bool normalization or restoration of those overlapping fields occur.
// FP domain: x86 SSE2, nearest/even, masked exceptions, gradual underflow, strict
// compilation without reassociation/contraction. Unordered branch choices and
// CVTTSS2SI indefinite results are modeled; native FP status delivery is not.
// Effects may throw: the exception propagates and earlier writes remain. This
// projection does not claim parity for native callee unwind, TLS/opaque paths,
// game ABI acquisition, the complete anti-aim owner or packet-send semantics.
void prepare_anti_aim_nested(AntiAimPrepareState& state,
    std::uint32_t& window_bits, AntiAimNestedPrepareEffects& effects);

} // namespace fc
