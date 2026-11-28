#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace fc {

enum class ShotFeedbackTag : std::uint32_t {
    WeaponFire = 1,
    BulletImpact = 2,
    PlayerHurt = 3,
    PlayerDeath = 4,
};

// Selected native collector layout: tag followed by five initially zero words.
// These records are feedback input, not a resolver or a completed shot result.
struct ShotFeedbackRecord {
    ShotFeedbackTag tag{};
    std::array<std::uint32_t, 5> payload{};
};
static_assert(sizeof(ShotFeedbackRecord) == 24);
static_assert(offsetof(ShotFeedbackRecord, payload) == 4);

enum class ShotFeedbackStage {
    WeaponFireBeforeLocalIndex,
    WeaponFireBeforeActorConversion,
    BulletImpactBeforeActorConversion,
    BulletImpactBeforeLocalIndex,
    PlayerHurtBeforeActorConversion,
    PlayerHurtBeforeLocalIndex,
    PlayerHurtAfterAppend,
    PlayerDeathAfterAppend,
};

class UnsupportedShotFeedbackPath : public std::runtime_error {
public:
    explicit UnsupportedShotFeedbackPath(ShotFeedbackStage stage);
    ShotFeedbackStage stage() const noexcept { return stage_; }
private:
    ShotFeedbackStage stage_;
};

enum class ShotFeedbackOutcome {
    NoPendingShots,
    EmptyEventName,
    UnrecognizedEvent,
    NonlocalActor,
    Appended,
};

// Authored adapter boundary for 0x414B6A00's supported ordinary flow. It supplies
// no engine pointer, live game-event ABI, opponent resolver or native allocator.
// Views must refer to valid readable storage through the immediate hash/read;
// an embedded NUL ends a string, as with the observed native strlen calls.
class ShotFeedbackEffects {
public:
    virtual ~ShotFeedbackEffects() = default;
    virtual bool pending_shots_empty() = 0;
    virtual std::string_view event_name() = 0;

    // Native mismatch enters opaque indirect control flow, not a clean return.
    // False is surfaced as UnsupportedShotFeedbackPath at this exact stage.
    virtual bool environment_matches(ShotFeedbackStage stage) = 0;
    virtual std::int32_t local_index() = 0;
    virtual std::int32_t convert_userid(std::int32_t userid) = 0;
    virtual std::int32_t event_integer(std::string_view key, std::int32_t fallback) = 0;
    // Binary32 adapter domain only: native ST0/extended intermediates and other
    // x87 control-word modes are not reproduced by this float interface.
    virtual float event_floating(std::string_view key, float fallback) = 0;
    virtual std::string_view event_string(std::string_view key,
                                          std::string_view fallback) = 0;

    // Copy initial into authored storage and return the inserted record. The
    // reference must remain valid through this invocation, including subsequent
    // effects. No reentry or concurrent mutation of that storage is supported.
    // Allocation failure propagates; storage must define its own failure
    // guarantee. This is not the native growth/allocation implementation.
    virtual ShotFeedbackRecord& append_record(const ShotFeedbackRecord& initial) = 0;
};

// Signed-byte DJB2, seed 5381, modulo 2^32; stops at the first NUL.
std::uint32_t shot_feedback_name_hash(std::string_view name) noexcept;

// Effects run in observed order. Exceptions propagate without rollback: a
// record appended before a failed guard/getter remains partially populated.
// This explicit C++ failure policy does not assert native exception parity.
ShotFeedbackOutcome collect_shot_feedback(ShotFeedbackEffects& effects);

} // namespace fc
