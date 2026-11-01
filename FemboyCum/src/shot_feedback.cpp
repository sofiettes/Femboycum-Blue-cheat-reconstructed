#include "fc/shot_feedback.hpp"

#include <bit>

namespace fc {
namespace {

std::string_view c_string_prefix(std::string_view value) noexcept {
    const auto end = value.find('\0');
    return end == std::string_view::npos ? value : value.substr(0, end);
}

void guard(ShotFeedbackEffects& effects, ShotFeedbackStage stage) {
    if (!effects.environment_matches(stage)) throw UnsupportedShotFeedbackPath(stage);
}

ShotFeedbackRecord& append(ShotFeedbackEffects& effects, ShotFeedbackTag tag) {
    const ShotFeedbackRecord initial{tag, {}};
    return effects.append_record(initial);
}

std::uint32_t word(std::int32_t value) noexcept {
    return static_cast<std::uint32_t>(value);
}

} // namespace

UnsupportedShotFeedbackPath::UnsupportedShotFeedbackPath(ShotFeedbackStage stage)
    : std::runtime_error("original shot feedback environment gate enters an opaque path"),
      stage_(stage) {}

std::uint32_t shot_feedback_name_hash(std::string_view name) noexcept {
    std::uint32_t result = 5381;
    for (const char value : c_string_prefix(name)) {
        const auto byte = static_cast<unsigned char>(value);
        const std::int32_t signed_byte = byte < 128 ? byte : static_cast<std::int32_t>(byte) - 256;
        result = result * 33u + static_cast<std::uint32_t>(signed_byte);
    }
    return result;
}

ShotFeedbackOutcome collect_shot_feedback(ShotFeedbackEffects& effects) {
    if (effects.pending_shots_empty()) return ShotFeedbackOutcome::NoPendingShots;
    const auto name = c_string_prefix(effects.event_name());
    if (name.empty()) return ShotFeedbackOutcome::EmptyEventName;

    switch (shot_feedback_name_hash(name)) {
    case 0x69A9E014u: { // weapon_fire
        guard(effects, ShotFeedbackStage::WeaponFireBeforeLocalIndex);
        const auto local = effects.local_index();
        const auto userid = effects.event_integer("userid", 0);
        guard(effects, ShotFeedbackStage::WeaponFireBeforeActorConversion);
        if (effects.convert_userid(userid) != local) return ShotFeedbackOutcome::NonlocalActor;
        auto& record = append(effects, ShotFeedbackTag::WeaponFire);
        const auto weapon = effects.event_string("weapon", "");
        record.payload[0] = shot_feedback_name_hash(weapon);
        break;
    }
    case 0xB6D31B6Au: { // bullet_impact
        const auto userid = effects.event_integer("userid", 0);
        guard(effects, ShotFeedbackStage::BulletImpactBeforeActorConversion);
        const auto shooter = effects.convert_userid(userid);
        guard(effects, ShotFeedbackStage::BulletImpactBeforeLocalIndex);
        if (shooter != effects.local_index()) return ShotFeedbackOutcome::NonlocalActor;
        auto& record = append(effects, ShotFeedbackTag::BulletImpact);
        const auto x = effects.event_floating("x", 0.0f);
        const auto y = effects.event_floating("y", 0.0f);
        const auto z = effects.event_floating("z", 0.0f);
        // All three reads precede all payload writes in the native collector.
        record.payload[0] = std::bit_cast<std::uint32_t>(x);
        record.payload[1] = std::bit_cast<std::uint32_t>(y);
        record.payload[2] = std::bit_cast<std::uint32_t>(z);
        break;
    }
    case 0x364AEDF4u: { // player_hurt
        const auto attacker = effects.event_integer("attacker", 0);
        guard(effects, ShotFeedbackStage::PlayerHurtBeforeActorConversion);
        const auto attacker_index = effects.convert_userid(attacker);
        guard(effects, ShotFeedbackStage::PlayerHurtBeforeLocalIndex);
        if (attacker_index != effects.local_index()) return ShotFeedbackOutcome::NonlocalActor;
        auto& record = append(effects, ShotFeedbackTag::PlayerHurt);
        guard(effects, ShotFeedbackStage::PlayerHurtAfterAppend);
        const auto victim = effects.event_integer("userid", 0);
        record.payload[0] = word(effects.convert_userid(victim));
        record.payload[2] = word(effects.event_integer("dmg_health", 0));
        record.payload[1] = word(effects.event_integer("hitgroup", 0));
        const auto weapon = effects.event_string("weapon", "");
        record.payload[4] = shot_feedback_name_hash(weapon);
        record.payload[3] = word(effects.event_integer("health", 0));
        break;
    }
    case 0xFF573C77u: { // player_death: no local actor filter
        auto& record = append(effects, ShotFeedbackTag::PlayerDeath);
        guard(effects, ShotFeedbackStage::PlayerDeathAfterAppend);
        const auto victim = effects.event_integer("userid", 0);
        record.payload[0] = word(effects.convert_userid(victim));
        break;
    }
    default:
        return ShotFeedbackOutcome::UnrecognizedEvent;
    }
    return ShotFeedbackOutcome::Appended;
}

} // namespace fc
