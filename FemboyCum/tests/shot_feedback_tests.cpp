#include "fc/shot_feedback.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iostream>
#include <new>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

unsigned checks{};

void check(bool condition, std::string_view message) {
    if (!condition) throw std::runtime_error(std::string(message));
    ++checks;
}

using Stage = fc::ShotFeedbackStage;
using Tag = fc::ShotFeedbackTag;
using Record = fc::ShotFeedbackRecord;
using Outcome = fc::ShotFeedbackOutcome;
using Words = std::array<std::uint32_t, 5>;

std::string_view stage_name(Stage stage) {
    switch (stage) {
    case Stage::WeaponFireBeforeLocalIndex: return "fire.local";
    case Stage::WeaponFireBeforeActorConversion: return "fire.actor";
    case Stage::BulletImpactBeforeActorConversion: return "impact.actor";
    case Stage::BulletImpactBeforeLocalIndex: return "impact.local";
    case Stage::PlayerHurtBeforeActorConversion: return "hurt.actor";
    case Stage::PlayerHurtBeforeLocalIndex: return "hurt.local";
    case Stage::PlayerHurtAfterAppend: return "hurt.payload";
    case Stage::PlayerDeathAfterAppend: return "death.payload";
    }
    throw std::runtime_error("unknown authored guard stage");
}

struct CallbackFailure {};
struct Frame {
    std::string step;
    std::optional<Words> before;
};

class Effects final : public fc::ShotFeedbackEffects {
public:
    bool empty_pending{};
    std::string name{"weapon_fire"};
    std::string weapon{"glock"};
    std::int32_t userid{100};
    std::int32_t actor_index{7};
    std::int32_t victim_index{13};
    std::optional<Stage> failed_guard;
    std::string failed_callback;
    bool fail_append{};
    bool insert_before_append_failure{};
    std::vector<Record> records;
    std::vector<Frame> frames;
    std::array<std::uint32_t, 3> xyz{{0x80000000u, 0x7FC12345u, 0x3FC00000u}};

    void step(std::string value) {
        const auto before = records.empty() ? std::optional<Words>{} : records.back().payload;
        frames.push_back({std::move(value), before});
        if (frames.back().step == failed_callback) throw CallbackFailure{};
    }

    bool pending_shots_empty() override { step("pending"); return empty_pending; }
    std::string_view event_name() override { step("name"); return name; }
    bool environment_matches(Stage stage) override {
        step("guard:" + std::string(stage_name(stage)));
        return failed_guard != stage;
    }
    std::int32_t local_index() override { step("local"); return 7; }
    std::int32_t convert_userid(std::int32_t value) override {
        step("convert:" + std::to_string(value));
        if (value == 100) return actor_index;
        if (value == 200) return victim_index;
        throw std::runtime_error("unexpected supplied userid");
    }
    std::int32_t event_integer(std::string_view key, std::int32_t fallback) override {
        check(fallback == 0, "integer default must be zero");
        step("int:" + std::string(key));
        if (key == "userid") return userid;
        if (key == "attacker") return 100;
        if (key == "dmg_health") return 34;
        if (key == "hitgroup") return 2;
        if (key == "health") return 66;
        throw std::runtime_error("unexpected supplied integer key");
    }
    float event_floating(std::string_view key, float fallback) override {
        check(std::bit_cast<std::uint32_t>(fallback) == 0, "floating default must be positive zero");
        step("float:" + std::string(key));
        if (key == "x") return std::bit_cast<float>(xyz[0]);
        if (key == "y") return std::bit_cast<float>(xyz[1]);
        if (key == "z") return std::bit_cast<float>(xyz[2]);
        throw std::runtime_error("unexpected supplied floating key");
    }
    std::string_view event_string(std::string_view key, std::string_view fallback) override {
        check(key == "weapon" && fallback.empty(), "string key/default differs");
        step("string:weapon");
        return weapon;
    }
    Record& append_record(const Record& initial) override {
        check(initial.payload == Words{}, "appender did not receive all twenty payload bytes zero");
        step("append:" + std::to_string(static_cast<std::uint32_t>(initial.tag)));
        if (fail_append && !insert_before_append_failure) throw std::bad_alloc{};
        records.push_back(initial);
        if (fail_append) throw std::bad_alloc{};
        return records.back();
    }

    const Frame& frame(std::string_view value) const {
        const auto found = std::find_if(frames.begin(), frames.end(),
            [value](const Frame& entry) { return entry.step == value; });
        if (found == frames.end()) throw std::runtime_error("expected effect was not called");
        return *found;
    }
};

std::vector<std::string> normal_trace(std::string_view name) {
    if (name == "weapon_fire") return {"pending", "name", "guard:fire.local", "local", "int:userid",
        "guard:fire.actor", "convert:100", "append:1", "string:weapon"};
    if (name == "bullet_impact") return {"pending", "name", "int:userid", "guard:impact.actor",
        "convert:100", "guard:impact.local", "local", "append:2", "float:x", "float:y", "float:z"};
    if (name == "player_hurt") return {"pending", "name", "int:attacker", "guard:hurt.actor", "convert:100",
        "guard:hurt.local", "local", "append:3", "guard:hurt.payload", "int:userid", "convert:200",
        "int:dmg_health", "int:hitgroup", "string:weapon", "int:health"};
    if (name == "player_death") return {"pending", "name", "append:4", "guard:death.payload",
        "int:userid", "convert:200"};
    throw std::runtime_error("unexpected fixture event");
}

void trace_is(const Effects& effects, const std::vector<std::string>& expected) {
    check(effects.frames.size() == expected.size(), "effect trace length differs");
    for (std::size_t i = 0; i < expected.size(); ++i)
        check(effects.frames[i].step == expected[i], "effect trace order differs");
}

Effects event(std::string name) {
    Effects value;
    value.name = std::move(name);
    if (value.name == "player_hurt" || value.name == "player_death") value.userid = 200;
    return value;
}

void before_is(const Effects& effects, std::string_view label, const Words& expected) {
    check(effects.frame(label).before == expected, "payload writes occurred in a different effect order");
}

void successful_records() {
    auto fire = event("weapon_fire");
    check(fc::collect_shot_feedback(fire) == Outcome::Appended, "fire was not collected");
    trace_is(fire, normal_trace(fire.name));
    check(fire.records.size() == 1 && fire.records[0].tag == Tag::WeaponFire, "fire tag/append differs");
    check(fire.records[0].payload == Words{0x0F83FA55u, 0, 0, 0, 0}, "fire payload differs");
    before_is(fire, "string:weapon", {});

    auto impact = event("bullet_impact");
    check(fc::collect_shot_feedback(impact) == Outcome::Appended, "impact was not collected");
    trace_is(impact, normal_trace(impact.name));
    check(impact.records.size() == 1 && impact.records[0].tag == Tag::BulletImpact, "impact tag differs");
    check(impact.records[0].payload == Words{0x80000000u, 0x7FC12345u, 0x3FC00000u, 0, 0},
          "impact float bits were changed");
    for (const auto key : {"float:x", "float:y", "float:z"}) before_is(impact, key, {});

    auto hurt = event("player_hurt");
    check(fc::collect_shot_feedback(hurt) == Outcome::Appended, "hurt was not collected");
    trace_is(hurt, normal_trace(hurt.name));
    check(hurt.records.size() == 1 && hurt.records[0].tag == Tag::PlayerHurt, "hurt tag differs");
    check(hurt.records[0].payload == Words{13, 2, 34, 66, 0x0F83FA55u}, "hurt payload differs");
    before_is(hurt, "guard:hurt.payload", {});
    before_is(hurt, "convert:200", {});
    before_is(hurt, "int:dmg_health", {13, 0, 0, 0, 0});
    before_is(hurt, "int:hitgroup", {13, 0, 34, 0, 0});
    before_is(hurt, "string:weapon", {13, 2, 34, 0, 0});
    before_is(hurt, "int:health", {13, 2, 34, 0, 0x0F83FA55u});

    auto death = event("player_death");
    death.actor_index = -1; // A nonlocal death must still be appended.
    death.victim_index = -17;
    check(fc::collect_shot_feedback(death) == Outcome::Appended, "nonlocal death was discarded");
    trace_is(death, normal_trace(death.name));
    check(death.records.size() == 1 && death.records[0].tag == Tag::PlayerDeath, "death tag differs");
    check(death.records[0].payload == Words{0xFFFFFFEFu, 0, 0, 0, 0}, "death integer bits differ");
    before_is(death, "guard:death.payload", {});
    before_is(death, "convert:200", {});
}

void early_gates() {
    Effects none;
    none.empty_pending = true;
    check(fc::collect_shot_feedback(none) == Outcome::NoPendingShots, "pending guard differs");
    trace_is(none, {"pending"});
    check(none.records.empty(), "pending guard appended");

    for (const auto& name : {std::string{}, std::string("\0ignored", 8)}) {
        auto empty = event(name);
        check(fc::collect_shot_feedback(empty) == Outcome::EmptyEventName, "empty C-string name differs");
        trace_is(empty, {"pending", "name"});
        check(empty.records.empty(), "empty name appended");
    }
    auto unknown = event("round_start");
    check(fc::collect_shot_feedback(unknown) == Outcome::UnrecognizedEvent, "unknown event differs");
    trace_is(unknown, {"pending", "name"});
    check(unknown.records.empty(), "unknown event appended");

    for (const auto name : {"weapon_fire", "bullet_impact", "player_hurt"}) {
        auto other = event(name);
        other.actor_index = 8;
        check(fc::collect_shot_feedback(other) == Outcome::NonlocalActor, "nonlocal actor was collected");
        auto expected = normal_trace(name);
        expected.erase(std::find(expected.begin(), expected.end(), name == std::string_view("weapon_fire") ?
            "append:1" : (name == std::string_view("bullet_impact") ? "append:2" : "append:3")), expected.end());
        trace_is(other, expected);
        check(other.records.empty(), "nonlocal gate appended");
    }
}

void all_environment_failures() {
    const std::array cases{
        std::pair{"weapon_fire", Stage::WeaponFireBeforeLocalIndex},
        std::pair{"weapon_fire", Stage::WeaponFireBeforeActorConversion},
        std::pair{"bullet_impact", Stage::BulletImpactBeforeActorConversion},
        std::pair{"bullet_impact", Stage::BulletImpactBeforeLocalIndex},
        std::pair{"player_hurt", Stage::PlayerHurtBeforeActorConversion},
        std::pair{"player_hurt", Stage::PlayerHurtBeforeLocalIndex},
        std::pair{"player_hurt", Stage::PlayerHurtAfterAppend},
        std::pair{"player_death", Stage::PlayerDeathAfterAppend},
    };
    for (const auto& [name, stage] : cases) {
        auto effects = event(name);
        effects.failed_guard = stage;
        bool failed{};
        try { (void)fc::collect_shot_feedback(effects); }
        catch (const fc::UnsupportedShotFeedbackPath& error) {
            failed = true;
            check(error.stage() == stage, "unsupported path lost its call stage");
        }
        check(failed, "environment mismatch was treated as a clean return");
        auto expected = normal_trace(name);
        const auto stop = std::find(expected.begin(), expected.end(), "guard:" + std::string(stage_name(stage)));
        expected.erase(stop + 1, expected.end());
        trace_is(effects, expected);
        const bool after_append = stage == Stage::PlayerHurtAfterAppend || stage == Stage::PlayerDeathAfterAppend;
        check(effects.records.size() == (after_append ? 1u : 0u), "guard failure changed append ordering");
        if (after_append) check(effects.records[0].payload == Words{}, "post-append guard lost its zeroed record");
    }
}

void c_strings_and_signed_hash() {
    check(fc::shot_feedback_name_hash("") == 5381u, "empty hash seed differs");
    check(fc::shot_feedback_name_hash("weapon_fire") == 0x69A9E014u, "fire hash differs");
    check(fc::shot_feedback_name_hash("bullet_impact") == 0xB6D31B6Au, "impact hash differs");
    check(fc::shot_feedback_name_hash("player_hurt") == 0x364AEDF4u, "hurt hash differs");
    check(fc::shot_feedback_name_hash("player_death") == 0xFF573C77u, "death hash differs");
    const std::array high_bytes{static_cast<char>(0x80), static_cast<char>(0xFF), '\0', 'x'};
    check(fc::shot_feedback_name_hash({high_bytes.data(), high_bytes.size()}) == 5855684u,
          "hash did not sign-extend bytes or stop at NUL");
    check(fc::shot_feedback_name_hash(std::string_view("a\0b", 3)) == 177670u, "embedded NUL was hashed");

    auto fire = event(std::string("weapon_fire\0ignored", 19));
    fire.weapon = std::string("glock\0ignored", 13);
    check(fc::collect_shot_feedback(fire) == Outcome::Appended, "C-string event prefix was not recognized");
    check(fire.records[0].payload[0] == 0x0F83FA55u, "weapon C-string prefix differs");
    auto empty_weapon = event("weapon_fire");
    empty_weapon.weapon.clear();
    check(fc::collect_shot_feedback(empty_weapon) == Outcome::Appended, "empty weapon was discarded");
    check(empty_weapon.records[0].payload[0] == 5381u, "empty weapon hash differs");
}

void effect_failures() {
    const Record earlier{Tag::PlayerDeath, {0x12345678u, 9, 8, 7, 6}};
    for (const bool insert_first : {false, true}) {
        auto effects = event("weapon_fire");
        effects.records.push_back(earlier);
        effects.fail_append = true;
        effects.insert_before_append_failure = insert_first;
        bool failed{};
        try { (void)fc::collect_shot_feedback(effects); }
        catch (const std::bad_alloc&) { failed = true; }
        check(failed, "append allocation failure was swallowed");
        check(effects.records.size() == (insert_first ? 2u : 1u), "appender's failure effects were rolled back");
        check(effects.records[0].tag == earlier.tag && effects.records[0].payload == earlier.payload,
              "existing record changed on append failure");
        if (insert_first) check(effects.records.back().payload == Words{}, "failed inserted record changed");
        check(effects.frames.back().step == "append:1", "getter ran after append failure");
    }

    struct FailureCase { const char* event; const char* step; Words retained; };
    const std::array cases{
        FailureCase{"weapon_fire", "string:weapon", {}},
        FailureCase{"bullet_impact", "float:z", {}},
        FailureCase{"player_hurt", "guard:hurt.payload", {}},
        FailureCase{"player_hurt", "int:health", {13, 2, 34, 0, 0x0F83FA55u}},
        FailureCase{"player_death", "convert:200", {}},
    };
    for (const auto& item : cases) {
        auto effects = event(item.event);
        effects.failed_callback = item.step;
        bool failed{};
        try { (void)fc::collect_shot_feedback(effects); }
        catch (const CallbackFailure&) { failed = true; }
        check(failed, "callback failure was replaced or swallowed");
        check(effects.records.size() == 1 && effects.records[0].payload == item.retained,
              "callback failure did not retain the earlier partial record");
        auto expected = normal_trace(item.event);
        expected.erase(std::find(expected.begin(), expected.end(), item.step) + 1, expected.end());
        trace_is(effects, expected);
    }
    auto name_failure = event("weapon_fire");
    name_failure.failed_callback = "name";
    bool failed{};
    try { (void)fc::collect_shot_feedback(name_failure); }
    catch (const CallbackFailure&) { failed = true; }
    check(failed && name_failure.records.empty(), "pre-append callback failure mutated storage");
    trace_is(name_failure, {"pending", "name"});
}

} // namespace

int main() {
    try {
        successful_records();
        early_gates();
        all_environment_failures();
        c_strings_and_signed_hash();
        effect_failures();
        std::cout << "shot feedback: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "shot feedback failure: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "shot feedback failure: unexpected nonstandard exception\n";
    }
    return 1;
}
