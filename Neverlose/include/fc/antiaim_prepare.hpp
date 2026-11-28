#pragma once

#include <array>
#include <cstdint>

namespace fc {

// Selected context bytes/words, not the native context's complete layout.
struct AntiAimPrepareState {
    std::uint8_t phase_byte{};       // +0x0D, toggled with XOR 1.
    std::uint8_t eligible_byte{};    // +0x0E, set before prediction.
    std::uint8_t applied_byte{};     // +0x2CC, set after the velocity gate.
    std::uint16_t clear_word28{};
    std::array<std::uint32_t, 4> clear_words30{};
};

using PrepareEntity = std::uintptr_t;
using PreparePropertyRef = std::uintptr_t;
using PrepareAnglePair = std::array<std::uint32_t, 2>;

struct AntiAimPredictionInput {
    PrepareEntity entity{};
    PreparePropertyRef origin{};
    PreparePropertyRef velocity{};
    std::uint32_t flags{};
    std::uint32_t trailing_zero{};
};

// Authored observations; the original enclosing function returns void.
enum class AntiAimPrepareOutcome {
    BodyYawDisabled,
    ModeBlocked,
    EntityFlagBlocked,
    FreezePeriod,
    PublishedStateBlocked,
    ButtonsBlocked,
    MovementByteMismatch,
    VelocityGate,
    ForwardWritten,
};

// Explicit dependencies for the ordinary 0x413611C0 preparation body. This
// provides no game pointer, original object layout, engine ABI or native backend.
// Entity/property tokens must denote valid aligned objects and initialized valid
// offsets. Low-pointer, invalid-offset, TLS initialization and environment opaque
// paths remain outside this projection. Each active call needs its own prediction
// session, which is owned by the effects and outlives this function.
class AntiAimPrepareEffects {
public:
    virtual ~AntiAimPrepareEffects() = default;
    // Unreconstructed nested 0x41362A50; may update the projected state.
    virtual void nested_prepare(AntiAimPrepareState& state) = 0;
    virtual std::uint8_t nested_active_byte() = 0; // 0x425009E9.
    virtual bool body_yaw_enabled() = 0; // Selected setting, not a UI backend.
    virtual bool mode_blocked() = 0; // AL from unreconstructed 0x414134A0.
    virtual PrepareEntity current_entity() = 0;
    virtual std::uint32_t entity_flags(PrepareEntity entity) = 0;
    virtual bool freeze_period() = 0; // Normal m_bFreezePeriod helper result.
    virtual std::uint8_t published_state_blocker() = 0; // State +0x30.
    virtual std::uint32_t command_buttons() = 0;
    // Byte at (entity|1)+resolved m_nRenderMode offset; no method-name inference.
    virtual std::uint8_t movement_neighbor_byte(PrepareEntity entity) = 0;
    virtual PrepareAnglePair command_angle_pair() = 0;
    virtual std::uint32_t command_angle_last() = 0;
    virtual PreparePropertyRef velocity_reference(PrepareEntity entity) = 0;
    virtual PreparePropertyRef origin_reference(PrepareEntity entity) = 0;
    virtual void construct_prediction(const AntiAimPredictionInput& input) = 0;
    virtual PrepareAnglePair cached_angle_pair() = 0;
    virtual std::uint32_t cached_angle_last() = 0;
    virtual void write_command_angle_pair(PrepareAnglePair value) = 0;
    virtual void write_command_angle_last(std::uint32_t value) = 0;
    virtual void predict() = 0;
    virtual std::uint32_t prediction_velocity_first_bits() = 0;
    virtual std::array<std::uint32_t, 2> prediction_velocity_pair_bits() = 0;
    virtual std::uint8_t entity_ducking(PrepareEntity entity) = 0;
    virtual std::uint32_t prediction_duck_amount_bits() = 0;
    virtual void write_command_forward_bits(std::uint32_t value) = 0;
    virtual std::uint32_t tail_counter() = 0; // 0x424F4B7C.
    virtual void write_tail_counter(std::uint32_t value) = 0; // 0x424FDDA8.
};

// A scoped ordinary-body projection, not a complete recovered preparation or
// anti-aim pipeline. FP domain: IEEE binary32, round-to-nearest, FTZ/DAZ clear,
// no fast-math/contraction; native FP status/exception delivery is not reproduced.
// Effects normally return. If an effect throws, it propagates and earlier writes
// remain; in particular predict() failure does not fabricate angle restoration.
AntiAimPrepareOutcome prepare_anti_aim_ordinary(
    AntiAimPrepareState& state, AntiAimPrepareEffects& effects);

} // namespace fc
