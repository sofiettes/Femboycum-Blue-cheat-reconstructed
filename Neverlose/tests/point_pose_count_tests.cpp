#include "fc/point_pose_count.hpp"

#include <array>
#include <bit>
#include <cfenv>
#include <cstdint>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* reason) { ++checks; if (!value) throw std::runtime_error(reason); }
using Candidate = fc::CandidateResultRecord;
using Point = fc::CandidatePointResult;
using Primitive = fc::PointRayPrimitive;
using Entry = fc::PointRayEntry;
using Bits3 = fc::PointScalarBits3;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Bits3 xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
template<class Storage>
void store(Storage& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
}
Candidate candidate(std::uint32_t count = 3, std::uint32_t skipped = 1) {
    Candidate value{};
    store(value, 0, 0x11110000u); store(value, 4, 0x22220000u);
    store(value, 0x4C, 4); store(value, 0xD8, count); store(value, 0xDC, skipped);
    for (std::size_t offset = 0x20; offset <= 0x48; offset += 4) store(value, offset, bits(100));
    return value;
}
Point point(std::uint32_t mode = 1) { Point value{}; value.fill(0xA5); store(value, 0x1C, mode); return value; }
Primitive box(float low, float high) {
    Primitive value{}; store(value, 0, bits(1)); store(value, 0x14, bits(1)); store(value, 0x28, bits(1));
    const auto minimum = xyz(low, -1, -1), maximum = xyz(high, 1, 1);
    for (unsigned axis = 0; axis < 3; ++axis) {
        store(value, 0x30 + axis * 4, minimum[axis]); store(value, 0x3C + axis * 4, maximum[axis]);
    }
    return value;
}
Primitive sphere(float center, float radius) {
    Primitive value{}; store(value, 0x30, bits(center)); store(value, 0x3C, bits(center)); store(value, 0x48, bits(radius)); return value;
}
struct Failure {};
struct Effects final : fc::PointPoseCountEffects {
    std::uint32_t flags{0x20}, scale{bits(1)};
    Bits3 origin{};
    std::vector<std::string> trace;
    std::vector<std::uint32_t> entry_indices, pose_indices, flag_tokens, scale_tokens, origin_tokens;
    std::vector<Entry> entries{{0, 0xFFFFFFFFu, 0}};
    std::vector<std::vector<Primitive>> poses{{box(2, 3)}, {box(4, 5)}, {box(6, 7)}};
    const Candidate* expected_candidate{};
    std::function<void()> scale_hook;
    std::string failing_event;
    unsigned external_mutations{};
    void event(const std::string& name) {
        trace.push_back(name);
        if (name == failing_event) { ++external_mutations; throw Failure{}; }
    }
    std::uint32_t entry_flags(fc::PointScalarToken token) override {
        event("flags"); flag_tokens.push_back(token); return flags;
    }
    std::uint32_t scale_bits(fc::PointScalarToken token) override {
        event("scale"); scale_tokens.push_back(token); if (scale_hook) scale_hook(); return scale;
    }
    Bits3 scale_origin(fc::PointScalarToken token) override {
        event("origin"); origin_tokens.push_back(token); return origin;
    }
    std::span<const Entry> ray_entries(std::uint32_t index) override {
        event("entries"); entry_indices.push_back(index); return entries;
    }
    std::span<const Primitive> pose_primitives(const Candidate& value, std::uint32_t index) override {
        event("pose" + std::to_string(index));
        check(&value == expected_candidate, "pose acquisition did not receive the actual candidate");
        pose_indices.push_back(index);
        if (index >= poses.size()) throw fc::UnsupportedPointPoseCountPath("test pose descriptor is undefined");
        return poses[index];
    }
};
std::int32_t count(const Point& p, const Candidate& c, Effects& effects,
                   const fc::PointRayInput& ray = {{}, xyz(10, 0, 0)}) {
    effects.expected_candidate = &c;
    return fc::count_point_poses_ordinary(p, c, ray, effects);
}

void early_flags_and_signed_count() {
    const auto p = point();
    for (const auto raw_count : {0u, 3u, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu}) {
        for (const auto flags : {0u, 0x100u, 0x10020u, 0x120u, 0xFFFFFFFFu}) {
            auto c = candidate(raw_count); store(c, 0x4C, 0xFFFFFFFFu);
            Effects effects; effects.flags = flags; effects.poses.clear();
            // 0x10020 retains bit20 without bit100 and therefore uses E0==1.
            if (flags == 0x10020u) store(c, 0xE0, 1);
            check(count(p, c, effects) == std::bit_cast<std::int32_t>(raw_count), "early return changed signed raw D8 bits");
            check(effects.trace == std::vector<std::string>{"flags"} && effects.flag_tokens == std::vector<std::uint32_t>{0x22220000u},
                "early flags/special mode queried scale or geometry");
        }
    }
    for (const auto raw_count : {0u, 0x80000000u, 0xFFFFFFFFu}) {
        auto c = candidate(raw_count); Effects effects; effects.scale = 0;
        check(count(p, c, effects) == 1 && effects.trace == std::vector<std::string>{"flags", "scale"},
            "signed nonpositive count skipped scale or accessed geometry");
    }
    for (const auto index : {65u, 0x80000000u, 0xFFFFFFFFu}) {
        auto c = candidate(0); store(c, 0x4C, index); Effects effects; bool unsupported{};
        try { (void)count(p, c, effects); } catch (const fc::UnsupportedPointPoseCountPath&) { unsupported = true; }
        check(unsupported && effects.trace == std::vector<std::string>{"flags", "scale"},
            "invalid candidate index became the nonpositive-count ordinary return");
    }
}

void real_geometry_counts_and_local_output_reset() {
    const auto p = point();
    for (const auto skipped : {0u, 1u, 2u, 3u, 0xFFFFFFFFu}) {
        auto c = candidate(3, skipped); const auto before = c; Effects effects;
        check(count(p, c, effects) == (skipped < 3 ? 3 : 4), "count did not start at1 or skip the designated pose");
        std::vector<std::uint32_t> expected;
        for (std::uint32_t pose = 0; pose < 3; ++pose) if (pose != skipped) expected.push_back(pose);
        check(effects.pose_indices == expected && c == before, "pose order changed or count wrote candidate fields");
        check(effects.entry_indices == std::vector<std::uint32_t>(expected.size(), 4), "entry descriptor index was not reused");
    }
    auto c = candidate(3, 99); Effects mixed;
    mixed.poses = {{box(2, 3)}, {box(12, 13)}, {sphere(5, 1)}};
    const auto original_point = p;
    check(count(p, c, mixed) == 3 && p == original_point, "real box miss or real capsule result was replaced by a callback result");
    Effects empty; empty.entries.clear();
    check(count(p, c, empty) == 1 && empty.pose_indices == std::vector<std::uint32_t>{0, 1, 2},
        "empty entry lists fabricated positive geometry counts");
    for (const auto special : {0u, 2u, 0xFFFFFFFFu}) {
        auto alternate = candidate(1, 0); store(alternate, 0xE0, special); Effects skipped;
        skipped.poses.clear();
        check(count(p, alternate, skipped) == 1 && skipped.trace == std::vector<std::string>{"flags", "scale"},
            "non-1 E0 or fully skipped pose selected an early D8 fallback");
    }
}

void real_category_threshold_policy() {
    auto c = candidate(1, 99);
    Effects special; special.entries = {{0, 0, 0}, {1, 1, 1}}; special.poses = {{box(4, 5), box(2, 3)}};
    check(count(point(1), c, special) == 1, "AL-false geometry with accepted local writes incorrectly increased count");
    Effects ordinary; ordinary.entries = special.entries; ordinary.poses = special.poses;
    check(count(point(0), c, ordinary) == 2, "ordinary category policy failed through the real point-ray component");
    store(c, 0x20, bits(100)); store(c, 0x28, bits(50));
    Effects rejected; rejected.entries = {{0, 2, 1}}; rejected.poses = {{box(2, 3)}};
    check(count(point(0), c, rejected) == 1, "threshold rejection was counted as a successful primitive hit");
    store(c, 0x20, 0x7FC12345u); Effects unordered; unordered.entries = rejected.entries; unordered.poses = rejected.poses;
    check(count(point(0), c, unordered) == 2, "unordered threshold failed to preserve the connected geometry branch");
}

void scale_boundaries_and_external_mutations() {
    for (const auto scale : {bits(1), 0x3F7FFFFEu, 0x3F800001u, 0x7FC12345u, 0x7F812345u}) {
        auto c = candidate(1, 99); Effects effects; effects.scale = scale;
        check(count(point(), c, effects) == 2 && effects.origin_tokens.empty(), "scale tolerance/unordered branch eagerly queried origin");
    }
    for (const auto scale : {0x3F7FFFFDu, 0x3F800002u, bits(2), 0u}) {
        auto c = candidate(1, 99); Effects effects; effects.scale = scale;
        check(count(point(), c, effects) == 2 && effects.origin_tokens == std::vector<std::uint32_t>{0x22220000u},
            "consumed scale origin or native zero-scale geometry was replaced by a shortcut");
    }
    auto c = candidate(1, 99); auto p = point(99); Effects effects; effects.scale = bits(2);
    effects.scale_hook = [&] {
        store(c, 0, 0xAAAA0000u); store(c, 4, 0xBBBB0000u); store(c, 0x4C, 64);
        store(c, 0xD8, 3); store(c, 0xDC, 1); store(p, 0x1C, 1);
    };
    check(count(p, c, effects) == 2 && effects.pose_indices == std::vector<std::uint32_t>{0, 2},
        "scale callback changes were replaced by pre-call count/skip/mode snapshots");
    check(effects.flag_tokens == std::vector<std::uint32_t>{0x22220000u} && effects.scale_tokens == std::vector<std::uint32_t>{0x11110000u} &&
        effects.origin_tokens == std::vector<std::uint32_t>{0xBBBB0000u, 0xBBBB0000u} && effects.entry_indices == std::vector<std::uint32_t>{64, 64},
        "scale-stage cached token/index inputs use the wrong read boundary");
    Effects empty; empty.entries.clear(); empty.scale = bits(2); auto one = candidate(1, 99);
    check(count(point(), one, empty) == 1 && empty.trace == std::vector<std::string>{"flags", "scale", "origin", "entries", "pose0"},
        "empty entries suppressed the real geometry's earlier scale-origin read");
}

void unsupported_and_throw_retention() {
    for (const auto failing : {std::string("flags"), std::string("scale"), std::string("entries"), std::string("pose1")}) {
        auto c = candidate(3, 99); const auto p = point(); Effects effects; effects.failing_event = failing;
        bool caught{};
        try { (void)count(p, c, effects); } catch (const Failure&) { caught = true; }
        check(caught && effects.external_mutations == 1 && effects.trace.back() == failing, "count continued or restored an external mutation after throw");
    }
    auto c = candidate(1, 99); auto p = point(); Effects mutated;
    mutated.scale_hook = [&] { store(c, 0xD8, 3); store(p, 0x1C, 11); };
    bool unsupported{};
    try { (void)count(p, c, mutated); } catch (const fc::UnsupportedPointRayPath&) { unsupported = true; }
    check(unsupported && mutated.pose_indices == std::vector<std::uint32_t>{0}, "real geometry unsupported mode became an ordinary failed pose");
    check(c == candidate(3, 99) && p == point(11), "earlier shared scale mutations were rolled back on geometry exception");
    auto invalid = candidate(1, 99); Effects missing; missing.poses = {{}}; unsupported = false;
    try { (void)count(point(), invalid, missing); } catch (const fc::UnsupportedPointRayPath&) { unsupported = true; }
    check(unsupported, "missing primitive input was replaced by successful geometry or an ordinary miss");
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "nearest/even controls required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked SSE exceptions and gradual underflow required");
        early_flags_and_signed_count(); real_geometry_counts_and_local_output_reset(); real_category_threshold_policy();
        scale_boundaries_and_external_mutations(); unsupported_and_throw_retention();
        std::cout << "point pose count checks: " << checks << '\n'; return 0;
    } catch (const std::exception& e) { std::cerr << "point pose count failure: " << e.what() << '\n'; }
    catch (...) { std::cerr << "point pose count failure: unexpected exception\n"; }
    return 1;
}
