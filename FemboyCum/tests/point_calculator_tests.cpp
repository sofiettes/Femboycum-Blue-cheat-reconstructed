#include "fc/point_calculator.hpp"
#include "fc/point_sample_bank.hpp"
#include "fc/point_scalar_transform.hpp"
#include "fc/point_scale.hpp"
#include "fc/point_calculation_gates.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool condition, const char* reason) { ++checks; if (!condition) throw std::runtime_error(reason); }
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
float number(std::uint32_t value) { return std::bit_cast<float>(value); }
using Vector = fc::PointScalarBits3;
using Pair = fc::PointScalarBits2;
Vector xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
template<class T> std::uint32_t word(const T& value, std::size_t offset) {
    return static_cast<std::uint32_t>(value[offset]) |
        (static_cast<std::uint32_t>(value[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(value[offset + 2]) << 16) |
        (static_cast<std::uint32_t>(value[offset + 3]) << 24);
}
template<class T> void store(T& value, std::size_t offset, std::uint32_t raw) {
    for (unsigned i = 0; i != 4; ++i) value[offset + i] = static_cast<std::uint8_t>(raw >> (i * 8));
}
template<class T> void put_vector(T& value, std::size_t offset, const Vector& vector) {
    for (unsigned i = 0; i != 3; ++i) store(value, offset + i * 4, vector[i]);
}
fc::PointRayPrimitive box(Vector minimum, Vector maximum) {
    fc::PointRayPrimitive value{};
    store(value, 0, bits(1)); store(value, 0x14, bits(1)); store(value, 0x28, bits(1));
    put_vector(value, 0x30, minimum); put_vector(value, 0x3C, maximum); return value;
}
struct Fixture : fc::PointCalculatorEffects {
    static constexpr std::uint32_t cell = 0x10000, metadata = 0x20000, header = 0x20100,
        row = 0x20200, entry = 0x30000, parameters = 0x40000, profile = 0x50000,
        nested = 0x60000, filter = 0x70000, adjustment = 0x80000, context_token = 0x90000,
        actor = 0xA0000, convar = 0xB0000;
    fc::CandidatePointResult point{};
    fc::CandidateResultRecord candidate{};
    std::vector<std::uint8_t> reference = std::vector<std::uint8_t>(12);
    fc::PointCalculatorIncomingScratch incoming;
    std::map<std::pair<std::uint32_t, std::uint32_t>, std::uint32_t> words;
    std::vector<std::string> events;
    std::vector<std::pair<fc::CandidatePointResult, fc::CandidateResultRecord>> before_effect;
    std::function<void(const std::string&)> action;
    std::function<void(fc::PointScalarContext&)> scalar_action;
    std::function<void(fc::PointPolicyAdjustState)> policy_action;
    std::vector<fc::PointRayEntry> initial_entries{{0, 1, 0}}, sample_entries{{0, 1, 0}};
    std::vector<fc::PointRayPrimitive> hits{box(xyz(4, -1, -1), xyz(6, 1, 1))};
    std::vector<fc::PointRayPrimitive> misses{box(xyz(4, 2, -1), xyz(6, 3, 1))};
    std::set<std::uint32_t> missed_samples, missed_poses;
    std::array<Pair, 11> groups{{{0,30},{30,50},{50,65},{65,77},{77,88},{88,97},
        {97,104},{104,112},{112,118},{118,124},{124,128}}};
    std::vector<std::uint32_t> sample_indices, geometry_indices, pose_indices;
    std::vector<std::array<std::uint32_t, 5>> transforms;
    std::vector<fc::PointRayInput> count_rays;
    std::vector<fc::PointScalarContext> scalar_inputs;
    std::vector<fc::PointScalarTarget> targets;
    std::vector<std::array<std::uint32_t, 3>> writes;
    std::vector<std::uint32_t> final_indices;
    std::vector<std::uint32_t> group_end_reads = std::vector<std::uint32_t>(11);
    bool angular = true, secondary = true, sampling = false;
    std::int32_t poses = 1;
    std::int16_t current = 31;
    std::uint32_t scalar_result = bits(50), scale = bits(1), condition_token = 0,
        condition_result = 0, local = actor, counter = 0xF1234567u;
    Pair sample{};
    std::uint32_t selected_sample{};
    unsigned geometry_calls{}, policy_calls{}, secondary_calls{};
    Fixture() {
        incoming.scalar_context.fill(0xA5); incoming.target_option_word = 0xC3B2A1FFu;
        put_vector(point, 0, xyz(10, 0, 0)); store(point, 0x18, 0);
        store(candidate, 0, actor); store(candidate, 4, entry); store(candidate, 0x4C, 7);
        store(candidate, 0x50, 100); store(candidate, 0x54, 10);
        store(candidate, 0xD8, 1); store(candidate, 0xE0, 1);
        for (std::size_t i = 0x20; i <= 0x48; i += 4) store(candidate, i, bits(100));
        words[{cell, 0}] = metadata; words[{metadata, 0xB0}] = 0x100;
        words[{metadata, 0xAC}] = 10; words[{header, 8}] = 0x100;
        words[{header, 4}] = 100;
        for (std::uint32_t i = 0; i != 20; ++i) {
            words[{row + i * 68u, 4}] = 1;
            words[{row + i * 68u, 0x30}] = bits(2.0f + static_cast<float>(i));
        }
        words[{entry, 0}] = 0; words[{entry, 4}] = 0; words[{entry, 8}] = 0;
        words[{entry, 0xB0}] = 0;
        words[{parameters, 0x10C}] = bits(10);
        words[{parameters, 0xF4}] = bits(1); words[{parameters, 0xF8}] = bits(2);
        words[{profile, 0x5D64}] = nested; words[{nested, 0x2CC}] = 0;
        words[{profile, 0x67CE}] = 0; words[{profile, 0x67CC}] = 7;
        words[{profile, 0x67CD}] = 9; words[{adjustment, 0xE8}] = 0;
    }
    void event(const std::string& name) {
        events.push_back(name); before_effect.push_back({point, candidate}); if (action) action(name);
    }
    unsigned occurrences(const std::string& name) const {
        return static_cast<unsigned>(std::count(events.begin(), events.end(), name));
    }
    bool angular_gate(const fc::CandidatePointResult&, std::span<const std::uint8_t>) override {
        event("angular"); return angular;
    }
    std::int32_t pose_count(const fc::CandidatePointResult&, const fc::CandidateResultRecord&,
        const fc::PointRayInput& ray) override { count_rays.push_back(ray); event("poses"); return poses; }
    std::uint32_t scale_return_bits(std::uint32_t value) override {
        check(value == word(candidate, 0), "scale actor was not live"); event("scale"); return scale;
    }
    std::uint32_t transform_return_bits(std::uint32_t a, std::uint32_t input,
        std::uint32_t ratio, std::uint32_t s, std::uint32_t kind) override {
        transforms.push_back({a, input, ratio, s, kind}); event("transform"); return input;
    }
    std::uint32_t construct_filter(std::uint32_t a, std::uint32_t z1, std::uint32_t z2) override {
        check(a == local && z1 == 0 && z2 == 0, "filter constructor arguments differ"); event("filter"); return filter;
    }
    std::uint32_t scalar_return_bits(fc::PointScalarContext& context, std::uint32_t token,
        const fc::PointScalarTarget& target) override {
        check(token == filter, "scalar filter token differs"); scalar_inputs.push_back(context); targets.push_back(target);
        event("scalar"); if (scalar_action) scalar_action(context); return scalar_result;
    }
    bool secondary_gate() override { ++secondary_calls; event("secondary"); return secondary; }
    void adjust_policy(fc::PointPolicyAdjustState state) override {
        ++policy_calls; event("policy"); if (policy_action) policy_action(state);
    }
    std::uint32_t context_for_index(std::uint32_t index) override {
        final_indices.push_back(index); event("context"); return context_token;
    }
    std::uint32_t metadata_cell(std::uint32_t value) override {
        check(value == word(candidate, 0), "metadata cell actor differs"); event("metadata_cell"); return cell;
    }
    std::uint32_t metadata_selector(std::uint32_t value) override {
        check(value == word(candidate, 0), "metadata selector actor was not reread"); event("metadata_selector"); return 0;
    }
    std::uint32_t condition_object() override { event("condition_object"); return condition_token; }
    std::uint32_t condition_value(std::uint32_t value) override {
        check(value == convar, "condition object differs"); event("condition_value"); return condition_result;
    }
    std::uint32_t parameter_object() override { event("parameters"); return parameters; }
    std::uint32_t local_actor() override { event("local"); return local; }
    std::int16_t current_word() override { event("current"); return current; }
    std::uint32_t profile_object() override { event("profile"); return profile; }
    std::uint32_t adjustment_object() override { event("adjustment"); return adjustment; }
    std::uint32_t current_counter() override { event("counter"); return counter; }
    std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) override {
        event("word:" + std::to_string(object) + ":" + std::to_string(offset));
        const auto found = words.find({object, offset});
        if (found == words.end()) throw fc::UnsupportedPointCalculatorPath("fixture token cell unavailable");
        return found->second;
    }
    Pair read_pair(std::uint32_t object, std::uint32_t offset) override {
        event("pair:" + std::to_string(object) + ":" + std::to_string(offset));
        const auto first = words.find({object, offset}), second = words.find({object, offset + 4});
        if (first == words.end() || second == words.end())
            throw fc::UnsupportedPointCalculatorPath("fixture pair unavailable");
        return {first->second, second->second};
    }
    std::uint8_t read_byte(std::uint32_t object, std::uint32_t offset) override {
        event("byte:" + std::to_string(object) + ":" + std::to_string(offset));
        const auto found = words.find({object, offset});
        if (found == words.end()) throw fc::UnsupportedPointCalculatorPath("fixture byte unavailable");
        return static_cast<std::uint8_t>(found->second);
    }
    void write_word(std::uint32_t object, std::uint32_t offset, std::uint32_t value) override {
        event("write:" + std::to_string(offset)); writes.push_back({object, offset, value});
    }
    std::uint32_t sample_group_word(std::uint32_t group, std::uint32_t offset) override {
        if (offset == 4) ++group_end_reads[group];
        event("group:" + std::to_string(group) + ":" + std::to_string(offset));
        return groups[group][offset / 4];
    }
    Pair sample_pair(std::uint32_t index) override {
        sampling = true; selected_sample = index; sample_indices.push_back(index);
        event("sample:" + std::to_string(index)); return sample;
    }
    std::span<const fc::PointRayEntry> ray_entries(std::uint32_t index) override {
        ++geometry_calls; geometry_indices.push_back(index);
        return sampling ? std::span<const fc::PointRayEntry>(sample_entries) :
            std::span<const fc::PointRayEntry>(initial_entries);
    }
    std::span<const fc::PointRayPrimitive> pose_primitives(const fc::CandidateResultRecord&,
        std::uint32_t pose) override {
        pose_indices.push_back(pose);
        return (sampling && (missed_samples.contains(selected_sample) || missed_poses.contains(pose))) ?
            std::span<const fc::PointRayPrimitive>(misses) : std::span<const fc::PointRayPrimitive>(hits);
    }
    void run(std::uint8_t option = 0) {
        fc::calculate_point_ordinary(point, candidate, reference, option, incoming, *this);
    }
};
template<class F> void unsupported(F&& action, const char* reason) {
    bool threw = false;
    try { action(); } catch (const fc::UnsupportedPointCalculatorPath&) { threw = true; }
    check(threw, reason);
}
void entry_and_nonzero_option() {
    Fixture rejected; rejected.angular = false; rejected.reference.clear();
    rejected.point.fill(0xA5); const auto before = rejected.point; rejected.run();
    check(rejected.point == before && rejected.events == std::vector<std::string>{"angular"},
        "angular failure consumed later input or changed point");
    Fixture f; f.candidate[0x1B] = 0x55; f.run(255);
    check(word(f.point, 0x1C) == 1 && word(f.point, 0x2C) == 1 && f.point[0x25] == 1,
        "initial kind/count publication differs");
    check(word(f.point, 0x38) == bits(2) && word(f.point, 0x3C) == bits(50), "scalar result fields differ");
    check(word(f.point, 0xC) == bits(4) && word(f.point, 0x10) == 0 && word(f.point, 0x14) == 0,
        "real geometry endpoint differs");
    check(word(f.point, 0x30) == 2 && f.point[0x23] == 1 && f.secondary_calls == 1,
        "quantity==2 did not invoke secondary gate");
    check(f.point[0x20] == 1 && f.candidate[0x1B] == 0x55 && f.final_indices.empty() && f.sample_indices.empty(),
        "nonzero option entered sampling/final context tail");
    check(f.targets.size() == 1 && f.targets[0][3] == 0xC3B2A101u, "target option upper bytes were fabricated");
    const auto& context = f.scalar_inputs[0];
    for (std::size_t i = 0; i != context.size(); ++i) {
        const bool gap = (i >= 0x1D && i < 0x20) || (i >= 0x68 && i < 0x70) || (i >= 0x80 && i < 0x88);
        if (gap) check(context[i] == 0xA5, "native unwritten context byte lost incoming seed");
    }
    check(context[0x18] == 7 && context[0x19] == 0 && context[0x1A] == 0 && context[0x1B] == 1,
        "context profile/option-byte overlays differ");
    check(word(context, 0x10) == 4 && word(context, 0x70) == bits(1) && word(context, 0x24) == bits(10),
        "scalar constructor fields differ");
    check(f.writes == std::vector<std::array<std::uint32_t, 3>>{{Fixture::filter, 0, 0x42067C34u}},
        "filter vtable override differs");
}
void fast_gate_and_counter_tail() {
    for (const auto gate : {0u, 0x80000000u, 0x7FC00000u, 0xFFC01234u}) {
        for (const auto kind : {1u, 2u, 3u, 6u, 7u, 0u, 0xFFFFFFFFu}) {
            Fixture f; f.words[{Fixture::adjustment, 0xE8}] = gate;
            f.words[{Fixture::row, 4}] = kind; f.initial_entries[0].metadata_value = kind;
            // Geometry modes are bounded0..10; change the final kind through the actual context call.
            if (kind > 10) { f.words[{Fixture::row, 4}] = 1; f.initial_entries[0].metadata_value = 1; }
            store(f.candidate, 0x60, 101);
            f.action = [&](const std::string& e) { if (e == "context") store(f.point, 0x1C, kind); };
            f.run();
            check(f.point[0x20] == 1 && f.candidate[0x1B] == 1, "fast gate did not finalize");
            check(word(f.point, 0x34) == bits(100) && f.sample_indices.empty(), "zero/unordered gate sampled or checked threshold");
            for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
                check(word(f.point, offset) == 0xFFFFFFFFu, "fast gate did not fill full success mask");
            check(f.final_indices == std::vector<std::uint32_t>{7}, "context lookup skipped for an unselected kind");
            const auto expected = kind == 1 ? 0x54u : kind == 3 ? 0x58u : kind == 6 ? 0x60u : kind == 7 ? 0x5Cu : 0u;
            check(f.occurrences("counter") == (expected == 0 ? 0u : 1u), "counter read was not lazy by final kind");
            if (expected != 0) check(f.writes.back() == std::array<std::uint32_t, 3>{Fixture::context_token, expected, f.counter},
                "counter kind mapping differs");
        }
    }
}
void quantity_and_scalar_failures() {
    struct Case { float scalar; std::uint32_t health, expected; bool gate, secondary; };
    for (const auto c : {Case{2, 2, 1, false, true}, Case{2, 4, 2, true, true}, Case{2, 5, 3, false, false},
        Case{2, 4, 2, true, false}, Case{100, 0x7FFFFFFFu, 1, false, true},
        Case{0, 100, 0x7FFFFFFFu, false, false}, Case{INFINITY, 100, 0x7FFFFFFFu, false, false}}) {
        Fixture f; store(f.candidate, 0x54, 0); store(f.candidate, 0x50, c.health);
        f.scalar_result = bits(c.scalar); f.secondary = c.secondary; f.run(1);
        check(word(f.point, 0x30) == c.expected && f.point[0x23] == static_cast<std::uint8_t>(c.secondary),
            "wrapped quantity/CVTTSS2SI/secondary result differs");
        check(f.secondary_calls == static_cast<unsigned>(c.gate), "secondary gate invocation differs");
    }
    for (const auto value : {bits(9), bits(-1), 0x7FC00000u, 0xFFC00001u}) {
        Fixture f; f.scalar_result = value; store(f.point, 0x3C, 0x11223344u); f.run();
        check(word(f.point, 0x38) == bits(2) && word(f.point, 0x3C) == 0x11223344u && f.point[0x20] == 0,
            "scalar rejection erased early writes or accepted unordered/low result");
        check(f.occurrences("adjustment") == 0, "scalar rejection read sampling gate");
    }
    Fixture transforms; transforms.current = -1;
    transforms.scalar_action = [&](fc::PointScalarContext& c) {
        store(transforms.point, 0x1C, 7); store(c, 0x10, 3); store(c, 4, 0x12340000);
        store(c, 8, Fixture::parameters); store(c, 0xC, 2);
    };
    transforms.run(1);
    check(transforms.transforms.size() == 2 && transforms.transforms[0][4] == 1 && transforms.transforms[1][4] == 1,
        "post-scalar transform reread live kind instead of cached result metadata");
    check(transforms.transforms[1][0] == 0x12340000u && transforms.point[0x24] == 1,
        "post-scalar context rereads/penetration flag differ");
    check(word(transforms.scalar_inputs[0], 0xC) == 0xFFFFFFFFu &&
        word(transforms.scalar_inputs[0], 0x24) == bits(10), "signed current word or first transform threshold differs");
}
void condition_table_and_metadata() {
    const std::array<std::uint32_t, 19> masks{1,0,0,4,2,2,2,16,16,16,16,32,32,0,0,8,8,8,8};
    for (std::uint32_t selector = 0; selector != 20; ++selector) {
        for (const auto config : {0u, 1u, 2u, 4u, 8u, 16u, 32u, 0x80000100u}) {
            Fixture f; store(f.point, 0x18, selector); store(f.candidate, 0xCC, config);
            store(f.candidate, 0xD8, 2); f.poses = 1; f.run(1);
            const bool stop = selector < masks.size() && (config & masks[selector]) != 0;
            check(f.occurrences("scale") == (stop ? 0u : 1u), "selector config jump table differs");
            check(word(f.point, 0x2C) == 1 && f.point[0x25] == 0, "condition gate changed preceding pose writes");
        }
    }
    for (const auto selector : {0u, 1u}) {
        Fixture f; store(f.point, 0x18, selector); store(f.candidate, 0xCC, 1);
        store(f.candidate, 0xD8, 2); f.condition_token = Fixture::convar; f.condition_result = 1; f.run(1);
        check(f.occurrences("condition_value") == 1, "selector zero skipped present convar virtual call");
        check(f.occurrences("scale") == (selector == 0 ? 0u : 1u), "convar override condition differs");
    }
    Fixture bad; bad.words[{Fixture::metadata, 0xAC}] = 0xFFFFFFFFu;
    unsupported([&] { bad.run(); }, "signed metadata count failed to substitute null header");
    check(bad.occurrences("parameters") == 0, "invalid metadata header progressed into geometry");
    Fixture row_bad; row_bad.words[{Fixture::header, 4}] = 0xFFFFFFFFu;
    unsupported([&] { row_bad.run(); }, "signed row count failed to substitute null row");
    Fixture remap; remap.initial_entries[0] = {2, 3, 0}; remap.hits.resize(3, remap.hits[0]); remap.run(1);
    check(word(remap.point, 0x18) == 2 && word(remap.point, 0x1C) == 3 && word(remap.point, 0x38) == bits(4),
        "geometry metadata replacement did not traverse cached header or publish selector");
    Fixture alias; alias.action = [&](const std::string& e) {
        if (e == "scale") { store(alias.candidate, 0x4C, 8); store(alias.candidate, 4, 0x31000); }
    };
    alias.words[{0x31000, 8}] = 0; alias.words[{0x31000, 0}] = 0; alias.words[{0x31000, 4}] = 0; alias.run(1);
    check(alias.geometry_indices == std::vector<std::uint32_t>{7}, "scale mutation replaced cached descriptor index");
    check(alias.occurrences("word:200704:8") == 1 && alias.occurrences("pair:200704:0") == 1,
        "scale origin token/XYZ were not freshly read after scale callback");
}
void sampler_masks_and_stops() {
    Fixture optimized; optimized.words[{Fixture::adjustment, 0xE8}] = bits(1); optimized.run();
    check(optimized.sample_indices.size() == 30 && optimized.group_end_reads[0] == 3,
        "all-same-kind first group did not use two live optimization end rereads");
    check(word(optimized.point, 0x34) == bits(100), "optimized success count differs");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(optimized.point, offset) == 0xFFFFFFFFu, "remaining optimization mask differs");
    Fixture full; full.words[{Fixture::adjustment, 0xE8}] = bits(-1); full.sample_entries[0].metadata_value = 2; full.run();
    check(full.sample_indices.size() == 128 && full.geometry_calls == 129 && word(full.point, 0x34) == bits(100),
        "mixed metadata did not execute all128 real sample tests");
    for (std::uint32_t i = 0; i != 128; ++i) check(full.sample_indices[i] == i, "group traversal omitted/reordered a native sample");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(full.point, offset) == 0xFFFFFFFFu, "native32/64/96 mask boundary differs");
    Fixture half; half.words[{Fixture::adjustment, 0xE8}] = bits(1);
    for (std::uint32_t i = 1; i < 128; i += 2) half.missed_samples.insert(i);
    store(half.candidate, 0x60, 51); half.run();
    check(half.sample_indices.size() == 128 && word(half.point, 0x34) == bits(50) && half.point[0x20] == 0,
        "real sample misses or signed percentage threshold differ");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(half.point, offset) == 0x55555555u, "sample misses overwrote success-bit mapping");
    Fixture early; early.words[{Fixture::adjustment, 0xE8}] = bits(1); early.missed_samples.insert(0);
    store(early.candidate, 0x64, 128); early.run();
    check(early.sample_indices == std::vector<std::uint32_t>{0} && word(early.point, 0x34) == 0,
        "miss budget did not test before the next sample");
    Fixture none; none.words[{Fixture::adjustment, 0xE8}] = bits(1); store(none.candidate, 0x64, 129); none.run();
    check(none.sample_indices.empty() && word(none.point, 0x34) == 0, "negative signed miss budget did not stop before sample zero");
    Fixture modulo; modulo.words[{Fixture::adjustment, 0xE8}] = bits(1); modulo.sample_entries[0].metadata_value = 33;
    modulo.run(); check(modulo.sample_indices.size() == 30, "BTS metadata shift did not use modulo32");
    Fixture retained; retained.words[{Fixture::adjustment, 0xE8}] = bits(1);
    retained.missed_samples.insert(0); store(retained.candidate, 0x64, 128);
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        store(retained.point, offset, 0xA5A50000u | static_cast<std::uint32_t>(offset));
    retained.run();
    check(word(retained.point, 0x34) == 0, "incoming mask bits were counted as new sample successes");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(retained.point, offset) == (0xA5A50000u | static_cast<std::uint32_t>(offset)),
            "miss/early stop cleared an incoming success-mask word");
    Fixture merged; merged.words[{Fixture::adjustment, 0xE8}] = bits(1);
    for (std::uint32_t i = 1; i < 128; i += 2) merged.missed_samples.insert(i);
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4) store(merged.point, offset, 0xAAAAAAAAu);
    merged.run(); check(word(merged.point, 0x34) == bits(50), "seeded masks changed fresh success percentage");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(merged.point, offset) == 0xFFFFFFFFu, "new sample successes did not OR with retained mask bits");
}

void exceptional_groups_and_remaining_reads() {
    Fixture empty; empty.words[{Fixture::adjustment, 0xE8}] = bits(1);
    empty.groups[0] = {0, 0}; empty.run();
    check(empty.sample_indices.empty() && word(empty.point, 0x34) == bits(100),
        "empty first group failed remaining-range optimization");
    for (std::size_t offset = 0x40; offset != 0x50; offset += 4)
        check(word(empty.point, offset) == 0xFFFFFFFFu, "empty group did not fill remaining mask");
    Fixture negative; negative.words[{Fixture::adjustment, 0xE8}] = bits(1);
    negative.groups[0] = {0xFFFFFFFFu, 0xFFFFFFFFu};
    unsupported([&] { negative.run(); }, "negative remaining end did not preserve terminal unsupported path");
    check(word(negative.point, 0x3C) == bits(50) && negative.point[0x20] == 0 &&
        word(negative.point, 0x34) == 0, "negative terminal incorrectly finalized/rolled back accepted fields");
    Fixture over; over.words[{Fixture::adjustment, 0xE8}] = bits(1); over.groups[0] = {128, 129};
    unsupported([&] { over.run(); }, "successful sample128 did not terminate after real geometry");
    check(over.sample_indices == std::vector<std::uint32_t>{128} && over.geometry_calls == 2,
        "successful sample bound was moved ahead of acquisition/geometry");
    Fixture miss_over; miss_over.words[{Fixture::adjustment, 0xE8}] = bits(1);
    miss_over.groups.fill({128, 129}); miss_over.missed_samples.insert(128); miss_over.run();
    check(miss_over.sample_indices.size() == 11 && word(miss_over.point, 0x34) == 0,
        "failed sample128 was incorrectly clamped or treated as terminal");
    Fixture reversed; reversed.words[{Fixture::adjustment, 0xE8}] = bits(1);
    reversed.groups.fill({0x7FFFFFFFu, 0x80000000u}); reversed.run();
    check(reversed.sample_indices.empty() && word(reversed.point, 0x34) == 0,
        "SUB/JLE used wrapped positive difference instead of original signed operands");
    Fixture wrapped_positive; wrapped_positive.words[{Fixture::adjustment, 0xE8}] = bits(1);
    wrapped_positive.groups[0] = {0x80000000u, 0x7FFFFFFFu};
    unsupported([&] { wrapped_positive.run(); }, "overflowed SUB/JLE failed to enter positive signed range");
    check(wrapped_positive.sample_indices == std::vector<std::uint32_t>{0x80000000u},
        "overflow-positive descriptor was discarded by wrapped signed difference");
    Fixture large_empty; large_empty.words[{Fixture::adjustment, 0xE8}] = bits(1);
    large_empty.groups[0] = {129, 129}; large_empty.run();
    check(large_empty.sample_indices.empty() && word(large_empty.point, 0x34) == bits(-0.78125f),
        "signed end>127 optimization clamped its wrapped count");
    check(large_empty.group_end_reads[0] == 2, "end>127 path performed an extra end reread");
    Fixture live; live.words[{Fixture::adjustment, 0xE8}] = bits(1);
    live.action = [&](const std::string& e) {
        if (e == "group:0:4" && live.group_end_reads[0] == 2) live.groups[0][1] = 31;
        if (e == "group:0:4" && live.group_end_reads[0] == 3) live.groups[0][1] = 32;
    };
    live.run();
    check(live.sample_indices.size() == 30 && word(live.point, 0x34) == bits(126.0f * 0.78125f),
        "optimization did not separately consume both live end rereads");
    check(word(live.point, 0x40) == 0xBFFFFFFFu, "optimization used cached end instead of live31 mask start");
    Fixture budget_wrap; budget_wrap.words[{Fixture::adjustment, 0xE8}] = bits(1);
    store(budget_wrap.candidate, 0x64, 0x80000000u); budget_wrap.run();
    check(budget_wrap.sample_indices.empty(), "wrapped miss limit was treated as unbounded positive integer");
}

void extra_poses_and_live_ray_inputs() {
    Fixture f; f.words[{Fixture::adjustment, 0xE8}] = bits(1);
    f.words[{Fixture::entry, 0xB0}] = 0x20;
    store(f.candidate, 0xE0, 0); store(f.candidate, 0xD8, 3); store(f.candidate, 0xDC, 1);
    f.poses = 3; f.candidate[0xCB] = 1; //Keeps the native qualification condition true.
    f.run();
    check(f.sample_indices.size() == 128 && word(f.point, 0x34) == 0,
        "extra poses reset the shared fraction for each pose or counted equal incumbent twice");
    // Each sample primary hits fraction.4. Extra pose0 hits with a reset1;
    // pose1 is skipped, then equal fraction from pose2 fails and rejects sample.
    check(f.geometry_calls == 1 + 128 * 3 &&
        std::count(f.pose_indices.begin(), f.pose_indices.end(), 1u) == 0,
        "extra pose skip/count or shared-fraction loop differs");
    for (const auto flags : {0u, 0x100u, 0x120u}) {
        Fixture off; off.words[{Fixture::adjustment, 0xE8}] = bits(1);
        off.words[{Fixture::entry, 0xB0}] = flags; store(off.candidate, 0xE0, 0);
        store(off.candidate, 0xD8, 3); off.poses = 3; off.candidate[0xCB] = 1; off.run();
        check(off.geometry_calls == 31 && word(off.point, 0x34) == bits(100),
            "entry flag gates did not disable extra poses");
    }
    for (const auto raw_count : {0u, 0xFFFFFFFFu, 0x80000000u}) {
        Fixture no_extra; no_extra.words[{Fixture::adjustment, 0xE8}] = bits(1);
        no_extra.words[{Fixture::entry, 0xB0}] = 0x20; store(no_extra.candidate, 0xE0, 0);
        store(no_extra.candidate, 0xD8, raw_count); no_extra.candidate[0xCB] = 1; no_extra.run();
        check(no_extra.geometry_calls == 31, "nonpositive signed extra count entered pose loop");
    }
    Fixture live; live.words[{Fixture::adjustment, 0xE8}] = bits(1);
    live.candidate[0x138] = 1;
    live.action = [&](const std::string& e) {
        if (e == "sample:0") { put_vector(live.reference, 0, xyz(0, 0.25f, 0));
            live.words[{Fixture::parameters, 0x10C}] = bits(20); }
    };
    live.policy_action = [&](fc::PointPolicyAdjustState s) {
        check(s.ray.start == xyz(0, 0.25f, 0) && s.ray.delta == xyz(20, 0, 0),
            "sample Ray reused initial reference/range instead of live reads");
        check(s.saved_candidate_index == 7 && s.direction == xyz(1, 0, 0),
            "post-policy state did not preserve saved index/initial direction");
        check(word(s.result, 8) == bits(4), "sample tests erased retained endpoint scratch");
    };
    live.run();
    check(live.policy_calls == 1, "optional policy was not invoked");
    Fixture vertical; put_vector(vertical.point, 0, xyz(0, 0, 10));
    vertical.hits[0] = box(xyz(-2, -2, 4), xyz(2, 2, 6));
    vertical.words[{Fixture::adjustment, 0xE8}] = bits(1); vertical.sample = {bits(0.25f), bits(-0.125f)};
    vertical.candidate[0x138] = 1;
    vertical.policy_action = [&](fc::PointPolicyAdjustState s) {
        check(s.ray.delta == xyz(1.25f, -2.5f, 10) && s.ray.swept == 1,
            "vertical special basis/shuffle sample Ray differs");
    };
    vertical.run(); check(vertical.policy_calls == 1, "vertical basis fixture did not reach policy");
}

std::uint32_t fp_add(std::uint32_t a, std::uint32_t b) {
    const auto value = _mm_add_ss(_mm_set_ss(number(a)), _mm_set_ss(number(b)));
    return bits(_mm_cvtss_f32(value));
}
std::uint32_t fp_mul(std::uint32_t a, std::uint32_t b) {
    const auto value = _mm_mul_ss(_mm_set_ss(number(a)), _mm_set_ss(number(b)));
    return bits(_mm_cvtss_f32(value));
}
// Independent low-lane equations. They do not use the controller's packed
// shuffles, so wrong XY interleaving or a combined/reassociated factor fails.
std::uint32_t refined_reciprocal_length(std::uint32_t square) {
    const auto estimate = bits(_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(number(square)))));
    auto product = fp_mul(square, estimate);
    const auto half = fp_mul(bits(-0.5f), product);
    product = fp_mul(product, estimate);
    product = fp_add(product, bits(-3));
    product = fp_mul(product, half);
    if (!((square & 0x7FFFFFFFu) >= 0x00800000u && !std::isnan(number(square)))) product = 0;
    const auto length = fp_add(product, 0x34000000u);
    const auto reciprocal = bits(_mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(number(length)))));
    const auto difference = bits(_mm_cvtss_f32(_mm_sub_ss(_mm_set_ss(1),
        _mm_set_ss(number(fp_mul(length, reciprocal))))));
    return fp_add(fp_mul(difference, reciprocal), reciprocal);
}
Vector independent_sample(const Vector& d, Pair pair_value, std::uint32_t range) {
    const auto square = fp_add(fp_mul(d[1], d[1]), fp_mul(d[0], d[0]));
    const auto nz_nx = fp_mul(d[2], d[0] ^ 0x80000000u);
    const auto nz_ny = fp_mul(d[2], d[1] ^ 0x80000000u);
    const auto total = fp_add(fp_add(fp_mul(nz_ny, nz_ny), fp_mul(nz_nx, nz_nx)), fp_mul(square, square));
    const auto rs = refined_reciprocal_length(square), rk = refined_reciprocal_length(total);
    const auto at230 = fp_mul(d[0] ^ 0x80000000u, rs);
    const auto at210 = fp_mul(rk, nz_nx);
    const auto at220x = fp_mul(d[1], rs), at220y = fp_mul(nz_ny, rk);
    const auto at240 = fp_mul(rk, square);
    const auto x = fp_add(fp_mul(pair_value[1], at210), fp_add(d[0], fp_mul(pair_value[0], at220x)));
    const auto y = fp_add(d[1], fp_add(fp_mul(pair_value[0], at230), fp_mul(pair_value[1], at220y)));
    const auto z = fp_mul(fp_add(fp_mul(pair_value[1], at240), d[2]), range);
    return {fp_mul(range, x), fp_mul(range, y), z};
}
void nonvertical_basis_and_rereads() {
    for (const auto target : {xyz(3, 4, 5), xyz(-3, 4, -5), xyz(1, 0, 0), xyz(0, -2, 3), xyz(1e-8f, 2e-8f, 1)}) {
        for (const auto sample : {Pair{bits(0.125f), bits(-0.25f)}, Pair{bits(-0.5f), bits(0.75f)}, Pair{0, 0x80000000u}}) {
            Fixture f; put_vector(f.point, 0, target); f.hits[0] = box(xyz(-100, -100, -100), xyz(100, 100, 100));
            f.words[{Fixture::adjustment, 0xE8}] = bits(1); f.sample = sample; f.candidate[0x138] = 1;
            f.policy_action = [&](fc::PointPolicyAdjustState state) {
                const auto expected = independent_sample(state.direction, sample, bits(10));
                check(state.ray.delta == expected, "nonvertical packed basis/refinement/sample grouping differs from scalar equations");
                check(state.ray.start_offset == Vector{} && state.ray.extents == Vector{} &&
                    state.ray.transform_token == 0 && state.ray.is_ray == 1,
                    "sample Ray scratch/flags were not reinitialized");
            };
            f.run(); check(f.policy_calls == 1, "general basis fixture failed before policy");
        }
    }
    Fixture raw_current; raw_current.current = 31;
    raw_current.scalar_action = [](fc::PointScalarContext& c) { store(c, 0xC, 0xFFFF001Fu); };
    raw_current.run(1);
    check(raw_current.transforms.size() == 1, "post-scalar current comparison used lowWORD instead of fullDWORD");
    Fixture secondary; secondary.action = [&](const std::string& e) {
        if (e == "secondary") { store(secondary.point, 0x30, 99); store(secondary.point, 0x1C, 7); }
    };
    secondary.run(1);
    check(word(secondary.point, 0x30) == 99 && word(secondary.point, 0x1C) == 7 && secondary.point[0x23] == 1,
        "secondary effect mutation was overwritten by stale point state");
    Fixture replacement; auto alternate = replacement.candidate; store(alternate, 0x4C, 0x80000042u);
    replacement.candidate[0x138] = 1;
    replacement.policy_action = [&](fc::PointPolicyAdjustState s) { s.candidate = &alternate; };
    replacement.run();
    check(replacement.final_indices == std::vector<std::uint32_t>{0x80000042u},
        "final context lookup did not reread post-policy pointer slot/index");
    for (const auto choice : {0u, 1u, 255u}) {
        Fixture f; f.words[{Fixture::profile, 0x67CE}] = choice; f.run(1);
        check(f.scalar_inputs[0][0x18] == (choice == 0 ? 7 : 9), "profile choice was reduced to equality with1");
    }
    Fixture unordered_sample; unordered_sample.words[{Fixture::adjustment, 0xE8}] = bits(1);
    unordered_sample.sample = {0x7FC01234u, 0}; unordered_sample.candidate[0x138] = 1;
    unordered_sample.policy_action = [&](fc::PointPolicyAdjustState s) {
        check(std::isnan(number(s.ray.delta[0])) && std::isnan(number(s.ray.delta[1])) && s.ray.swept == 0,
            "raw UCOMISS/SETNE swept flag treated unordered sample length as true");
    };
    unordered_sample.run(); check(unordered_sample.policy_calls == 1, "unordered sample fixture failed before final policy");
}

struct InjectedFailure {};
void unsupported_and_effect_failure_prefixes() {
    for (const auto local : {1u, 0xFFFu}) {
        Fixture f; f.local = local;
        unsupported([&] { f.run(); }, "low nonzero local actor was accepted");
        check(f.scalar_inputs.empty() && word(f.point, 0x38) == bits(2), "low actor failure lost early fields");
    }
    Fixture second_local; second_local.action = [&](const std::string& e) {
        if (e == "local" && second_local.occurrences("local") == 2) second_local.local = 1;
    };
    unsupported([&] { second_local.run(); }, "second live local actor read was cached");
    for (const auto index : {65u, 0xFFFFFFFFu}) {
        Fixture f; store(f.candidate, 0x4C, index);
        unsupported([&] { f.run(); }, "candidate unsigned index boundary omitted");
        check(f.occurrences("scale") == 0, "invalid candidate index called scale first");
    }
    Fixture profile; profile.words[{Fixture::nested, 0x2CC}] = 16;
    unsupported([&] { profile.run(); }, "profile>=16 was silently normalized");
    check(profile.occurrences("filter") == 0, "invalid profile progressed to filter construction");
    Fixture short_reference; short_reference.reference.resize(8);
    unsupported([&] { short_reference.run(); }, "short live reference did not fail at first Z read");
    check(word(short_reference.point, 0x1C) == 1 && short_reference.count_rays.empty(),
        "short reference failure did not retain preceding kind store");
    Fixture null_final; null_final.candidate[0x138] = 1;
    null_final.policy_action = [](fc::PointPolicyAdjustState s) { s.candidate = nullptr; };
    unsupported([&] { null_final.run(); }, "null post-policy candidate pointer was accepted");
    check(null_final.point[0x20] == 1 && null_final.final_indices.empty(),
        "final null pointer failed before native eligibility publication");

    Fixture baseline; baseline.current = 0; baseline.candidate[0x138] = 1;
    baseline.words[{Fixture::adjustment, 0xE8}] = bits(1); baseline.groups[0] = {0, 2}; baseline.run();
    for (std::size_t failure = 0; failure != baseline.events.size(); ++failure) {
        Fixture f; f.current = 0; f.candidate[0x138] = 1;
        f.words[{Fixture::adjustment, 0xE8}] = bits(1); f.groups[0] = {0, 2};
        f.action = [&](const std::string&) { if (f.events.size() - 1 == failure) throw InjectedFailure{}; };
        bool threw = false;
        try { f.run(); } catch (const InjectedFailure&) { threw = true; }
        check(threw && f.events.size() == failure + 1, "effect failure did not stop exactly at the selected effect");
        check(f.point == baseline.before_effect[failure].first && f.candidate == baseline.before_effect[failure].second,
            "effect exception rolled back or invented caller-visible stores");
    }
}

struct ConnectedTransform final : fc::PointScalarTransformEffects {
    unsigned calls{};
    std::uint32_t non_head_guard_convar() override { return 0; }
    std::uint32_t guard_integer_value(std::uint32_t) override { throw std::logic_error("unused guard"); }
    std::uint32_t team_value(std::uint32_t) override { ++calls; return 3; }
    bool environment_matches(fc::PointScalarFactorConvar) override { return true; }
    std::uint32_t factor_convar_bits(fc::PointScalarFactorConvar) override { return bits(1); }
    std::uint8_t heavy_armor_byte(std::uint32_t) override { return 0; }
    std::uint8_t helmet_byte(std::uint32_t) override { return 0; }
    std::uint32_t local_armor_value(std::uint32_t) override { return 0; }
    std::uint8_t network_state_byte(std::uint32_t) override { return 0; }
    std::uint32_t resource_object() override { return 0; }
    std::uint32_t entity_index(std::uint32_t) override { throw std::logic_error("unused armor index"); }
    std::uint8_t resource_helmet_byte(std::uint32_t, std::uint32_t) override { throw std::logic_error("unused helmet"); }
    std::uint32_t resource_armor_value(std::uint32_t, std::uint32_t) override { throw std::logic_error("unused armor"); }
};
struct ConnectedPose final : fc::PointPoseCountEffects {
    Fixture& owner;
    explicit ConnectedPose(Fixture& f) : owner(f) {}
    std::span<const fc::PointRayEntry> ray_entries(std::uint32_t index) override { return owner.ray_entries(index); }
    std::span<const fc::PointRayPrimitive> pose_primitives(const fc::CandidateResultRecord& c, std::uint32_t p) override {
        return owner.pose_primitives(c, p);
    }
    std::uint32_t entry_flags(std::uint32_t token) override { return owner.read_word(token, 0xB0); }
    Vector scale_origin(std::uint32_t token) override {
        const auto z = owner.read_word(token, 8); const auto xy = owner.read_pair(token, 0); return {xy[0], xy[1], z};
    }
    std::uint32_t scale_bits(std::uint32_t a) override { return owner.scale_return_bits(a); }
};
struct ConnectedPolicy final : fc::PointPolicyAdjustEffects {
    Fixture& owner;
    explicit ConnectedPolicy(Fixture& f) : owner(f) {}
    std::span<const fc::PointRayEntry> ray_entries(std::uint32_t index) override { return owner.ray_entries(index); }
    std::span<const fc::PointRayPrimitive> pose_primitives(const fc::CandidateResultRecord& c, std::uint32_t p) override {
        return owner.pose_primitives(c, p);
    }
    std::uint32_t adjustment_object() override { return owner.adjustment_object(); }
    std::uint32_t timing_object() override { throw std::logic_error("unused policy timing"); }
    std::uint32_t sample_object() override { throw std::logic_error("unused policy samples"); }
    std::uint32_t read_word(std::uint32_t token, std::uint32_t offset) override { return owner.read_word(token, offset); }
    std::optional<std::int32_t> control_count() override { throw std::logic_error("unused policy control"); }
    Pair sample_pair(std::uint32_t index) override { return owner.sample_pair(index); }
    std::span<const fc::PointRayPrimitive> policy_primitives(const fc::CandidateResultRecord&, std::uint32_t) override {
        return owner.hits;
    }
};
struct ConnectedScalar final : fc::PointScalarEffects {
    Fixture& owner;
    unsigned traces{}, powers{};
    explicit ConnectedScalar(Fixture& f) : owner(f) {}
    std::uint32_t read_word(std::uint32_t token, std::uint32_t offset) override { return owner.read_word(token, offset); }
    Pair read_pair(std::uint32_t token, std::uint32_t offset) override { return owner.read_pair(token, offset); }
    void trace_primary(fc::PointScalarContext& c, Vector& end, std::uint32_t mask, std::uint32_t token) override {
        ++traces; check(mask == 0x0600400Bu && token == Fixture::filter, "connected scalar trace arguments differ");
        for (std::size_t i = 0x44; i != 0x98; ++i) c[i] = 0;
        put_vector(c, 0x50, xyz(4, 0, 0)); store(c, 0x70, bits(0.4f));
        store(c, 0x74, 0x40000000u); store(c, 0x88, 1); store(c, 0x90, word(owner.candidate, 0));
        check(number(end[0]) > 9.99f, "connected scalar normalization/range differs");
    }
    void trace_without_target(fc::PointScalarContext&, Vector&, std::uint32_t, std::uint32_t) override {
        throw std::logic_error("unused connected targetless trace");
    }
    std::int32_t entity_index(std::uint32_t) override { return 1; }
    std::int32_t maximum_entity_index() override { return 64; }
    bool target_gate(fc::PointScalarContext&, Vector&, Vector&, std::uint32_t, std::uint32_t,
        const fc::PointScalarTarget&) override { throw std::logic_error("unused connected target gate"); }
    std::uint32_t pow_return_bits(double base, double exponent) override {
        ++powers; check(base == 1.0 && exponent > 0.0, "connected attenuation arguments differ"); return bits(1);
    }
    bool environment_matches(fc::PointScalarEnvironment) override { throw std::logic_error("unused connected environment"); }
    std::uint32_t surface_data(std::int32_t) override { throw std::logic_error("unused connected surface"); }
    bool apply_loss(fc::PointScalarContext&, std::uint32_t) override { throw std::logic_error("unused connected loss"); }
    std::uint32_t bounds_offset() override { throw std::logic_error("unused connected bounds"); }
    std::uint32_t origin_offset() override { throw std::logic_error("unused connected origin"); }
    fc::PointScalarTraceBytes trace_actor(const fc::PointScalarActorRay&, std::uint32_t, std::uint32_t) override {
        throw std::logic_error("unused connected actor trace");
    }
    std::uint32_t factor_return_bits(std::uint32_t, std::uint32_t, std::uint32_t) override {
        throw std::logic_error("unused connected factor");
    }
    std::uint32_t adjust_return_bits(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) override {
        throw std::logic_error("unused connected adjustment");
    }
};
struct ConnectedScale final : fc::PointScaleEffects {
    Fixture& owner;
    unsigned calls{};
    explicit ConnectedScale(Fixture& f) : owner(f) {}
    std::uint32_t state_offset() override { ++calls; return 0x2000; }
    std::uint32_t metadata_offset() override { return 0x2400; }
    std::uint32_t scale_offset() override { return 0x2800; }
    std::uint32_t read_word(std::uint32_t token, std::uint32_t offset) override { return owner.read_word(token, offset); }
};
struct ConnectedMath final : fc::CandidateGeometryMath {
    double atan2_value(double y, double x) noexcept override { return std::atan2(y, x); }
    double fmod_value(double value, double modulus) noexcept override { return std::fmod(value, modulus); }
    float sqrt_value(float value) noexcept override { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value))); }
};
struct ConnectedGates final : fc::PointCalculationGateEffects {
    Fixture& owner;
    unsigned angular_views{}, secondary_reads{};
    explicit ConnectedGates(Fixture& f) : owner(f) {}
    std::uint32_t global_word(fc::PointCalculationGateGlobalWord field) override {
        using G = fc::PointCalculationGateGlobalWord;
        if (field == G::ProfileObject) return Fixture::profile;
        if (field == G::SecondaryCountA || field == G::SecondaryCountB) { ++secondary_reads; return 1; }
        throw std::logic_error("unused connected gate global");
    }
    std::uint8_t global_byte(fc::PointCalculationGateGlobalByte field) override {
        if (field == fc::PointCalculationGateGlobalByte::SecondaryEnabled) return 1;
        throw std::logic_error("unused connected gate flag");
    }
    std::uint32_t read_word(std::uint32_t token, std::uint32_t offset) override { return owner.read_word(token, offset); }
    std::uint8_t read_byte(std::uint32_t token, std::uint32_t offset) override { return owner.read_byte(token, offset); }
    Pair view_angles_xy() override { ++angular_views; return {}; }
    void direction_angles_41575170(const Vector&, Vector&) override {
        throw std::logic_error("unused connected exceptional angles");
    }
    std::uint32_t angle_metric_41573e80_return_bits(const Pair&, const Vector&) override {
        throw std::logic_error("unused connected exceptional metric");
    }
};
struct Connected : Fixture {
    ConnectedTransform transform;
    ConnectedPose pose{*this};
    ConnectedPolicy policy{*this};
    ConnectedScalar scalar{*this};
    ConnectedScale scale_effects{*this};
    ConnectedMath math;
    ConnectedGates gates{*this};
    bool angular_gate(const fc::CandidatePointResult& p, std::span<const std::uint8_t> r) override {
        event("angular"); return fc::point_initial_gate_ordinary(p, r, math, gates);
    }
    bool secondary_gate() override {
        ++secondary_calls; event("secondary"); return fc::point_secondary_gate_ordinary(gates);
    }
    std::uint32_t scale_return_bits(std::uint32_t a) override {
        event("scale"); return fc::point_scale_return_bits_ordinary(a, scale_effects);
    }
    std::int32_t pose_count(const fc::CandidatePointResult& p, const fc::CandidateResultRecord& c,
        const fc::PointRayInput& ray) override {
        event("poses"); return fc::count_point_poses_ordinary(p, c, ray, pose);
    }
    std::uint32_t transform_return_bits(std::uint32_t a, std::uint32_t input, std::uint32_t ratio,
        std::uint32_t scale_value, std::uint32_t kind) override {
        event("transform"); return fc::transform_point_scalar_ordinary(a, input, ratio, scale_value, kind, transform);
    }
    std::uint32_t scalar_return_bits(fc::PointScalarContext& c, std::uint32_t f,
        const fc::PointScalarTarget& target) override {
        event("scalar"); return fc::calculate_point_scalar_ordinary(c, f, target, scalar);
    }
    void adjust_policy(fc::PointPolicyAdjustState state) override {
        ++policy_calls; event("policy"); fc::adjust_point_policy_ordinary(state, policy);
    }
};
void configure_connected(Connected& f) {
    f.current = 0; f.words[{Fixture::parameters, 0xF0}] = 100;
    f.words[{Fixture::parameters, 0x110}] = bits(1); f.words[{Fixture::entry, 0xB0}] = 0x20;
    f.words[{Fixture::profile, 0x106C}] = 0; f.words[{Fixture::profile, 0x1064}] = 179;
    f.words[{Fixture::profile, 0xC7E}] = 0; f.words[{Fixture::profile, 0xC7C}] = 1;
    f.words[{Fixture::actor, 0x2000}] = 1; f.words[{Fixture::actor, 0x2400}] = Fixture::cell;
    f.words[{Fixture::metadata, 0x9C}] = 1; f.words[{Fixture::actor, 0x2800}] = bits(1);
    store(f.candidate, 0x50, 200);
    store(f.candidate, 0xD8, 2); store(f.candidate, 0xE0, 0); store(f.candidate, 0xDC, 0);
    f.candidate[0x138] = 1;
    for (std::size_t bank = 0; bank != 4; ++bank) {
        store(f.candidate, 0x13C + bank * 12, 1); store(f.candidate, 0x140 + bank * 12, 2);
    }
}
void connected_components() {
    Connected f; configure_connected(f); f.run();
    check(f.point[0x20] == 1 && word(f.point, 0x2C) == 2 && f.point[0x25] == 1,
        "connected pose counter/calculator qualification differs");
    check(word(f.point, 0x3C) == bits(100) && word(f.point, 0x30) == 2 && f.transform.calls == 2,
        "connected scalar/transform did not produce accepted direct value");
    check(f.scalar.traces == 1 && f.scalar.powers == 1 && f.geometry_calls == 6 && word(f.point, 0x28) == 4,
        "connected scalar attenuation/policy/real geometry chain was bypassed");
    check(f.policy_calls == 1 && f.final_indices == std::vector<std::uint32_t>{7},
        "connected final policy/context tail differs");
    check(f.scale_effects.calls == 2 && f.gates.angular_views == 1 && f.gates.secondary_reads == 2 && f.point[0x23] == 1,
        "connected scale/finite angular/secondary controller chain was bypassed");
}

struct ViewConnected final : Connected {
    std::array<std::uint8_t,0x208> frame;
    ViewConnected() {
        frame.fill(0xA5);
        std::copy(point.begin(),point.end(),frame.begin()+0xA0);
        frame[0xC7]=0xD7;
    }
    fc::CandidatePointView view() { return fc::CandidatePointView{frame.data()+0xA0,0x50}; }
    bool angular_gate_view(fc::CandidatePointConstView p, std::span<const std::uint8_t> r) override {
        check(p.data()==frame.data()+0xA0,"angular view copied or reinterpreted point storage");
        event("angular"); return fc::point_initial_gate_ordinary(p,r,math,gates);
    }
    std::int32_t pose_count_view(fc::CandidatePointConstView p,const fc::CandidateResultRecord& c,
        const fc::PointRayInput& ray) override {
        check(p.data()==frame.data()+0xA0,"pose counter lost shared point storage");
        event("poses"); return fc::count_point_poses_ordinary(p,c,ray,pose);
    }
    void adjust_policy_view(fc::PointPolicyAdjustViewState state) override {
        check(state.point.data()==frame.data()+0xA0,"policy point was buffered");
        ++policy_calls; event("policy"); fc::adjust_point_policy_ordinary(state,policy);
    }
    void run_view() { fc::calculate_point_ordinary(view(),candidate,reference,0,incoming,*this); }
};
struct ViewProfile final : fc::CandidateResultProfile {
    std::uint32_t read_index() noexcept override { return 0; }
    std::uint32_t read_flags(std::uint32_t) noexcept override { return 0; }
};
void live_worker_point_views() {
    ViewConnected f; configure_connected(f);
    bool observed_before_policy{},observed_published{};
    f.action=[&](const std::string& event) {
        if (event=="policy") {
            observed_before_policy=true;
            check(word(f.frame,0xDC)==bits(100)&&f.frame[0xC0]==0&&f.frame[0xC7]==0xD7,
                "policy did not observe preceding calculator writes in worker frame");
        }
        if (event=="context") {
            observed_published=true;
            check(f.frame[0xC0]==1&&word(f.frame,0xC8)==4,
                "context callback did not observe eligibility/policy writes immediately");
        }
    };
    f.run_view();
    check(observed_before_policy&&observed_published&&f.policy_calls==1,"live controller chain did not reach real policy/tail");
    check(f.frame[0xC7]==0xD7&&f.frame[0xF0]==0xA5&&f.frame[0xF3]==0xA5&&f.frame[0x9F]==0xA5,
        "point view changed retained27 or bytes outside actual50-byte extent");
    check(f.point[0x20]==0,"view controller wrote disconnected array fixture instead of worker bytes");
    fc::CandidateResultAccumulator accumulator{}; std::uint32_t counter=0; ViewProfile profile;
    check(fc::reduce_candidate_result(counter,accumulator,f.candidate,fc::CandidatePointConstView{f.view()},0,profile)==
        fc::CandidateResultOutcome::FirstSelected&&counter==1&&f.candidate[0x97]==0xD7,
        "real reducer did not consume complete shared point bytes including retained27");
    ViewConnected failed; configure_connected(failed);
    failed.action=[&](const std::string& event) {
        if(event=="scalar") {
            check(word(failed.frame,0xBC)==1&&word(failed.frame,0xCC)==2&&failed.frame[0xC5]==1,
                "scalar dependency did not observe preexisting point-prefix writes");
            throw InjectedFailure{};
        }
    };
    bool caught{};
    try { failed.run_view(); } catch(const InjectedFailure&) { caught=true; }
    check(caught&&word(failed.frame,0xD8)==bits(2)&&word(failed.frame,0xDC)==0&&failed.frame[0xC0]==0,
        "throwing view dependency lost earlier writes or published later results");
    check(failed.frame[0xC7]==0xD7&&failed.frame[0xF0]==0xA5,"failure changed shared trace-tail or incoming27 byte");
    Fixture missing; auto backing=missing.point; const auto before=backing;
    unsupported([&]{fc::calculate_point_ordinary(fc::CandidatePointView{backing},missing.candidate,
        missing.reference,0,missing.incoming,missing);},"missing view adapter invented an array-copy fallback");
    check(backing==before&&missing.events.empty(),"missing view hook changed point before unsupported call");
}

} // namespace

int main() {
    try {
        std::fesetround(FE_TONEAREST); _mm_setcsr(0x1F80);
        entry_and_nonzero_option(); fast_gate_and_counter_tail(); quantity_and_scalar_failures();
        condition_table_and_metadata(); sampler_masks_and_stops();
        exceptional_groups_and_remaining_reads(); extra_poses_and_live_ray_inputs();
        nonvertical_basis_and_rereads();
        unsupported_and_effect_failure_prefixes(); connected_components(); live_worker_point_views();
        std::cout << "point-calculator checks: " << checks << '\n'; return 0;
    } catch (const std::exception& error) {
        std::cerr << "point-calculator failure after " << checks << " checks: " << error.what() << '\n'; return 1;
    }
}
