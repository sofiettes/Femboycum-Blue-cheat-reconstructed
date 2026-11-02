#include "fc/scalar_trace.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using Bits3 = fc::PointScalarBits3;
using Bits2 = fc::PointScalarBits2;
using Token = fc::PointScalarToken;
using Trace = fc::PointScalarTraceBytes;
using Scratch = fc::ScalarTraceScratch;
using Vec = std::array<std::uint8_t, 12>;
unsigned checks{};
void check(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
    ++checks;
}
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Bits3 xyz(float x, float y, float z) { return {bits(x), bits(y), bits(z)}; }
void store(std::span<std::uint8_t> target, std::size_t offset, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) target[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::uint32_t word(std::span<const std::uint8_t> data, std::size_t offset) {
    return static_cast<std::uint32_t>(data[offset]) | (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(data[offset + 2]) << 16) | (static_cast<std::uint32_t>(data[offset + 3]) << 24);
}
Vec vector(const Bits3& value) {
    Vec result{};
    for (unsigned i = 0; i < 3; ++i) store(result, i * 4, value[i]);
    return result;
}
Trace frame(float fraction, std::uint8_t marker) {
    Trace value{}; value.fill(marker); store(value, 0x2C, bits(fraction)); return value;
}
Trace native_initialization(Trace value) {
    for (std::size_t i = 0; i < 0x24; ++i) value[i] = 0;
    for (std::size_t i = 0x2C; i < 0x3C; ++i) value[i] = 0;
    store(value, 0x2C, bits(1.0f));
    for (std::size_t i = 0x44; i < 0x54; ++i) value[i] = 0;
    return value;
}
struct Scene {
    Vec start{vector(xyz(0, 0, 0))};
    Vec end{vector(xyz(100, 0, 0))};
    Trace output{frame(0.9f, 0xCC)};
    std::uint32_t mask{0xDEADBEEFu};
    Token filter{0x55555555u};
    Scene() {
        const auto endpoint = xyz(50, 0, 0);
        for (unsigned i = 0; i < 3; ++i) store(output, 0xC + 4 * i, endpoint[i]);
    }
    fc::ScalarTraceInputs inputs() { return {start, end, mask, filter, output}; }
};
enum class WriteMode { Full, Fraction, None, Opaque, Word24, Words24And28 };
struct Actor {
    Token token{0x100000u};
    bool vtable{true}, query278{true}, query24{}, body{true}, filter{true};
    std::int32_t index{1};
    Bits3 center{xyz(50, 10, 0)};
    Trace trace{frame(0.2f, 0x11)};
    WriteMode mode{WriteMode::Full};
};
struct CallbackFailure {};
struct SupportedControls {
    unsigned saved{_mm_getcsr()};
    SupportedControls() { _mm_setcsr((saved | 0x1F80u) & ~(0x6000u | 0x8000u | 0x40u | 0x3Fu)); }
    ~SupportedControls() { _mm_setcsr(saved); }
};

struct Effects final : fc::ScalarTraceEffects {
    Scene& scene;
    std::vector<Actor> actors{Actor{}};
    std::vector<std::int32_t> maxima{1};
    std::size_t maximum_reads{}, fail_index{std::numeric_limits<std::size_t>::max()};
    bool checksum{true}, primary_environment{true}, lookup_environment{true}, clip_environment{true};
    std::uint32_t bounds{0x100}, origin{0x200};
    std::vector<std::string> events;
    std::vector<Trace> snapshots;
    std::vector<std::uint32_t> looked_up;
    std::vector<fc::PointScalarActorRay> primary_rays, clipped_rays;
    std::vector<std::uint32_t> primary_masks, clip_masks;
    std::vector<Token> primary_filters, clipped_entities;
    std::vector<Scratch> incoming_scratch;
    std::function<void(Effects&)> filter_hook, bounds_hook;
    std::function<void(Effects&, Token, std::uint32_t)> pair_hook, word_hook;
    std::function<void(Effects&, Scratch&)> clip_hook;
    std::function<void(Effects&, std::span<std::uint8_t>)> primary_hook;
    explicit Effects(Scene& value) : scene(value) {}
    void step(const std::string& value) {
        const auto index = events.size(); events.push_back(value); snapshots.push_back(scene.output);
        if (index == fail_index) throw CallbackFailure{};
    }
    Actor& actor(Token token) {
        for (auto& value : actors) if (value.token == token) return value;
        throw std::runtime_error("unobserved actor token");
    }
    bool environment_matches(fc::ScalarTraceEnvironment stage) override {
        if (stage == fc::ScalarTraceEnvironment::PrimaryCall) { step("primary_env"); return primary_environment; }
        if (stage == fc::ScalarTraceEnvironment::EntityLookup) { step("lookup_env"); return lookup_environment; }
        step("clip_env"); return clip_environment;
    }
    void engine_virtual14(const fc::PointScalarActorRay& ray, std::uint32_t mask, Token filter,
                           std::span<std::uint8_t> output) override {
        step("slot14"); primary_rays.push_back(ray); primary_masks.push_back(mask); primary_filters.push_back(filter);
        if (primary_hook) primary_hook(*this, output);
    }
    std::int32_t maximum_entities() override {
        step("maximum"); const auto at = maximum_reads++;
        return maxima[at < maxima.size() ? at : maxima.size() - 1];
    }
    bool external_checksum_matches() override { step("checksum"); return checksum; }
    Token entity_by_index(std::uint32_t index) override {
        step("lookup"); looked_up.push_back(index);
        return index <= actors.size() ? actors[index - 1].token : 0;
    }
    bool entity_vtable_present(Token entity) override { step("vtable"); return actor(entity).vtable; }
    bool entity_virtual278(Token entity) override { step("query278"); return actor(entity).query278; }
    std::int32_t entity_index(Token entity) override { step("index"); return actor(entity).index; }
    bool entity_virtual24(Token entity) override { step("query24"); return actor(entity).query24; }
    bool entity_body_check(Token entity) override { step("body"); return actor(entity).body; }
    bool filter_virtual0(Token filter, Token entity, std::uint32_t mask) override {
        step("filter"); check(filter == scene.filter && mask == scene.mask, "filter arguments differ");
        if (filter_hook) filter_hook(*this);
        return actor(entity).filter;
    }
    std::uint32_t bounds_offset() override { step("bounds"); if (bounds_hook) bounds_hook(*this); return bounds; }
    std::uint32_t origin_offset() override { step("origin"); return origin; }
    std::uint32_t read_word(Token entity, std::uint32_t offset) override {
        step("word" + std::to_string(offset)); if (word_hook) word_hook(*this, entity, offset);
        if (offset == 0x11C || offset == 0x110) return 0;
        if (offset == 0x208) return actor(entity).center[2];
        throw std::runtime_error("unobserved actor scalar field");
    }
    Bits2 read_pair(Token entity, std::uint32_t offset) override {
        step("pair" + std::to_string(offset)); if (pair_hook) pair_hook(*this, entity, offset);
        if (offset == 0x108 || offset == 0x114) return {};
        if (offset == 0x200) return {actor(entity).center[0], actor(entity).center[1]};
        throw std::runtime_error("unobserved actor pair field");
    }
    void engine_virtual0c(const fc::PointScalarActorRay& ray, std::uint32_t mask, Token entity,
                           Scratch& scratch) override {
        step("slot0c"); clipped_rays.push_back(ray); clip_masks.push_back(mask); clipped_entities.push_back(entity);
        incoming_scratch.push_back(scratch); auto& selected = actor(entity);
        if (selected.mode == WriteMode::Full) { scratch.bytes = selected.trace; scratch.initialized.fill(1); }
        else if (selected.mode != WriteMode::None) {
            fc::scalar_trace_store_word(scratch, 0x2C, word(selected.trace, 0x2C));
            if (selected.mode == WriteMode::Opaque || selected.mode == WriteMode::Word24 || selected.mode == WriteMode::Words24And28)
                fc::scalar_trace_store_word(scratch, 0x24, 0x11223344u);
            if (selected.mode == WriteMode::Opaque || selected.mode == WriteMode::Words24And28)
                fc::scalar_trace_store_word(scratch, 0x28, 0x55667788u);
            if (selected.mode == WriteMode::Opaque) {
                fc::scalar_trace_store_word(scratch, 0x3C, 0x99AABBCCu);
                fc::scalar_trace_store_word(scratch, 0x40, 0xDDEEFF00u);
            }
        }
        if (clip_hook) clip_hook(*this, scratch);
    }
};

std::size_t count(const Effects& effects, const std::string& wanted) {
    std::size_t found{}; for (const auto& value : effects.events) if (value == wanted) ++found; return found;
}
void primary(Scene& scene, Effects& effects) {
    const auto controls = _mm_getcsr() & ~0x3Fu;
    fc::trace_scalar_ray_ordinary(scene.inputs(), effects);
    check((_mm_getcsr() & ~0x3Fu) == controls, "primary wrapper changed FP controls");
}
void secondary(Scene& scene, Effects& effects, const Trace* seed = nullptr) {
    const auto controls = _mm_getcsr() & ~0x3Fu;
    fc::clip_scalar_entities_ordinary(scene.inputs(), effects, seed);
    check((_mm_getcsr() & ~0x3Fu) == controls, "secondary wrapper changed FP controls");
}

void primary_ray_and_output_contract() {
    Scene scene; scene.start = vector(xyz(1, -2, 3)); scene.end = vector(xyz(5, 6, -9));
    const auto original = scene.output; Effects effects(scene);
    effects.primary_hook = [&original](Effects&, std::span<std::uint8_t> output) {
        check(std::equal(output.begin(), output.end(), original.begin()), "primary wrapper initialized caller output");
        output.front() = 0x12; output.back() = 0x34;
    };
    primary(scene, effects);
    check(effects.events == std::vector<std::string>{"primary_env", "slot14"}, "primary call order differs");
    check(effects.primary_rays[0].start == xyz(1, -2, 3) && effects.primary_rays[0].delta == xyz(4, 8, -12),
          "primary ray start/delta differs");
    check(effects.primary_rays[0].start_offset == Bits3{} && effects.primary_rays[0].extents == Bits3{} &&
          effects.primary_rays[0].is_ray == 1 && effects.primary_rays[0].swept == 1 &&
          effects.primary_rays[0].transform_token == 0, "primary ray flags/zero fields differ");
    check(effects.primary_masks[0] == scene.mask && effects.primary_filters[0] == scene.filter,
          "primary mask/filter bits changed");
    check(scene.output.front() == 0x12 && scene.output.back() == 0x34 && scene.output[20] == original[20],
          "primary backend output writes were not direct");
    for (const auto coordinate : {0u, 1u, 2u}) {
        for (const auto special : {0u, 1u, 0x7FC12345u, 0x7F800001u, 0x7F800000u}) {
            Scene sample; Bits3 start{}, end{}; end[coordinate] = special;
            sample.start = vector(start); sample.end = vector(end); Effects exceptional(sample);
            primary(sample, exceptional);
            const bool swept = special == 0x7F800000u;
            check(exceptional.primary_rays[0].swept == (swept ? 1 : 0), "primary SETNE unordered/underflow behavior differs");
        }
    }
    Scene failed; Effects backend(failed); const auto before = failed.output;
    backend.primary_hook = [](Effects&, std::span<std::uint8_t> output) { output[4] = 0xA5; throw CallbackFailure{}; };
    bool threw{}; try { primary(failed, backend); } catch (const CallbackFailure&) { threw = true; }
    check(threw && failed.output[4] == 0xA5 && failed.output[5] == before[5], "primary failure rolled back backend output");
    Effects bad_env(failed); bad_env.primary_environment = false;
    threw = false; try { primary(failed, bad_env); } catch (const fc::UnsupportedScalarTracePath&) { threw = true; }
    check(threw && bad_env.primary_rays.empty(), "primary environment mismatch called backend");
}

void secondary_order_and_fraction_selection() {
    Scene scene; Effects effects(scene); const auto expected = effects.actors[0].trace;
    secondary(scene, effects);
    check(scene.output == expected, "selected secondary trace did not copy all0x54 bytes");
    check(effects.looked_up == std::vector<std::uint32_t>{1} && effects.clipped_entities == std::vector<Token>{0x100000u},
          "secondary entity indices or cached token differ");
    check(effects.events == std::vector<std::string>{"maximum", "checksum", "lookup_env", "lookup", "vtable", "query278",
        "index", "maximum", "query24", "body", "filter", "bounds", "word284", "word272", "pair264", "pair276",
        "origin", "pair512", "word520", "clip_env", "slot0c", "maximum"}, "secondary lazy effect/read order differs");
    check(effects.clipped_rays[0].start == xyz(0, 0, 0) && effects.clipped_rays[0].delta == xyz(100, 0, 0) &&
          effects.clipped_rays[0].swept == 1 && effects.clip_masks[0] == scene.mask, "secondary ray snapshot/mask differs");
    const auto& initialized = effects.incoming_scratch[0];
    check(word(initialized.bytes, 0x2C) == bits(1.0f), "secondary scratch fraction was not initialized1");
    for (std::size_t i = 0; i < 0x54; ++i) {
        const bool known = i < 0x24 || (i >= 0x2C && i < 0x3C) || i >= 0x44;
        check((initialized.initialized[i] != 0) == known, "secondary scratch initialization mask differs");
    }

    Scene many; Effects ordered(many); ordered.maxima = {3}; ordered.actors.resize(3);
    for (unsigned i = 0; i < 3; ++i) {
        ordered.actors[i].token = 0x100000u + i * 0x100u; ordered.actors[i].index = static_cast<std::int32_t>(i + 1);
        ordered.actors[i].trace = frame(i == 0 ? 0.4f : i == 1 ? 0.45f : 0.3f, static_cast<std::uint8_t>(0x20 + i));
    }
    secondary(many, ordered);
    check(many.output == ordered.actors[2].trace && ordered.clipped_rays.size() == 3, "best fraction was not updated after accepted output");
    Scene radius; Effects ratio(radius); ratio.actors[0].trace = frame(0.7f, 0x11); const auto old = radius.output;
    secondary(radius, ratio);
    check(radius.output == old, "secondary used old output fraction0.9 instead of endpoint length ratio0.5");
    for (const auto fraction : {bits(0.5f), bits(0.6f), 0x7FC12345u, 0x7F800000u}) {
        Scene sample; Effects reject(sample); const auto original = sample.output;
        store(reject.actors[0].trace, 0x2C, fraction); secondary(sample, reject);
        check(sample.output == original, "equal/larger/unordered fraction replaced caller output");
    }
    Scene negative; Effects raw_fraction(negative); raw_fraction.maxima = {2}; raw_fraction.actors.resize(2);
    store(raw_fraction.actors[0].trace, 0x2C, 0xFF800000u);
    raw_fraction.actors[1].token = 0x100100; raw_fraction.actors[1].index = 2;
    secondary(negative, raw_fraction);
    check(negative.output == raw_fraction.actors[0].trace,
          "negative-infinite accepted fraction was clamped or later finite fraction replaced it");
}

void eligibility_lazy_paths_and_live_maximum() {
    for (const auto maximum : {0, -1, std::numeric_limits<std::int32_t>::min()}) {
        Scene scene; Effects effects(scene); effects.maxima = {maximum};
        fc::clip_scalar_entities_ordinary({{}, {}, 0, 0, {}}, effects);
        check(effects.events == std::vector<std::string>{"maximum"}, "nonpositive maximum read unused views");
    }
    for (unsigned reject = 0; reject < 5; ++reject) {
        Scene scene; Effects effects(scene); const auto old = scene.output;
        if (reject == 0) effects.actors[0].token = 0;
        if (reject == 1) effects.actors[0].query278 = false;
        if (reject == 2) effects.actors[0].query24 = true;
        if (reject == 3) effects.actors[0].body = false;
        if (reject == 4) effects.actors[0].filter = false;
        secondary(scene, effects);
        check(scene.output == old && effects.clipped_rays.empty(), "eligibility rejection changed output or traced");
        check(count(effects, "filter") == (reject == 4 ? 1u : 0u), "eligibility filter callback was eager");
    }
    Scene unfiltered; unfiltered.filter = 0; Effects no_filter(unfiltered); no_filter.actors[0].filter = false;
    secondary(unfiltered, no_filter);
    check(no_filter.clipped_rays.size() == 1 && count(no_filter, "filter") == 0, "null filter was queried or treated as rejection");
    Scene live; Effects maximum(live); maximum.maxima = {3, 3, 3, 3, 2}; maximum.actors.resize(3);
    for (unsigned i = 0; i < 3; ++i) { maximum.actors[i].token = 0x100000u + i * 0x100u; maximum.actors[i].index = static_cast<std::int32_t>(i + 1); }
    secondary(live, maximum);
    check(maximum.looked_up == std::vector<std::uint32_t>{1, 2} && maximum.maximum_reads == 5,
          "fresh signed maximum was replaced by an entry snapshot");
}

void geometry_coordinates_boundaries_and_live_views() {
    for (const auto center : {xyz(0, 0, 0), xyz(100, 0, 0), xyz(50, 60, 0), xyz(50, 60.000003814697265625f, 0),
                              xyz(-1, 0, 0), xyz(101, 0, 0), Bits3{bits(50), 0x7FC12345u, 0}}) {
        Scene scene; Effects effects(scene); effects.actors[0].center = center;
        secondary(scene, effects);
        const bool allowed = center == xyz(0, 0, 0) || center == xyz(100, 0, 0) || center == xyz(50, 60, 0);
        check(effects.clipped_rays.size() == (allowed ? 1u : 0u), "secondary segment endpoint/radius/NaN boundary differs");
    }
    for (unsigned axis = 0; axis < 3; ++axis) {
        Scene scene; Bits3 end{}, hit{}, center{}; end[axis] = bits(100); hit[axis] = bits(50);
        center[axis] = bits(50); center[(axis + 1) % 3] = bits(10);
        scene.end = vector(end); for (unsigned i = 0; i < 3; ++i) store(scene.output, 0xC + i * 4, hit[i]);
        Effects effects(scene); effects.actors[0].center = center;
        secondary(scene, effects);
        check(effects.clipped_rays.size() == 1 && effects.clipped_rays[0].delta == end,
              "secondary geometry mixed xyz lanes");
    }
    Scene rounded; rounded.end = vector(Bits3{}); Effects grouping(rounded);
    grouping.actors[0].center = {0xC08B0AB7u, 0x4042C1FBu, 0x426F0F67u};
    const auto unchanged = rounded.output; secondary(rounded, grouping);
    // Native y²+(z²+x²) gives42700001 (>60). Reassociation z²+(x²+y²)
    // gives42700000 (60), wrongly enabling the clip call on this finite input.
    check(grouping.clipped_rays.empty() && rounded.output == unchanged,
          "secondary distance grouping was reassociated across its60-unit boundary");
    Scene live; Effects views(live);
    views.filter_hook = [](Effects& e) { e.scene.start = vector(xyz(1, 2, 3)); e.scene.end = vector(xyz(101, 102, 103)); };
    views.bounds_hook = [](Effects& e) {
        e.scene.start = vector(xyz(0, 0, 0)); e.scene.end = vector(xyz(0, 100, 0)); e.actors[0].center = xyz(0, 50, 0);
    };
    secondary(live, views);
    check(views.clipped_rays.size() == 1 && views.clipped_rays[0].start == xyz(1, 2, 3) &&
          views.clipped_rays[0].delta == xyz(100, 100, 100), "ray snapshot was rebuilt after property side effects");

    Scene split; Effects origin_xy(split); origin_xy.actors[0].center = xyz(0, 0, 0);
    origin_xy.pair_hook = [](Effects& e, Token, std::uint32_t offset) {
        if (offset == 0x200) e.scene.start = vector(xyz(0, 0, 1000));
    };
    secondary(split, origin_xy);
    check(origin_xy.clipped_rays.size() == 1, "metric start-Z was not captured before actor origin-XY read");

    Scene cached; Effects threshold(cached); threshold.actors[0].trace = frame(0.6f, 0x42);
    threshold.filter_hook = [](Effects& e) { store(e.scene.output, 0xC, bits(999.0f)); };
    secondary(cached, threshold);
    check(word(cached.output, 0xC) == bits(999.0f), "initial private length ratio was recomputed after filter mutation");
}

void scratch_unknown_seed_partial_copy_and_reuse() {
    for (const auto mode : {WriteMode::Fraction, WriteMode::Word24, WriteMode::Words24And28}) {
        Scene scene; Effects effects(scene); effects.actors[0].mode = mode; const auto old = scene.output;
        bool unsupported{};
        try { secondary(scene, effects); } catch (const fc::UnsupportedScalarTracePath&) { unsupported = true; }
        check(unsupported && effects.events.back() == "slot0c", "unknown scratch was fabricated into accepted output");
        const std::size_t prefix = mode == WriteMode::Words24And28 ? 0x3Cu : 0x24u;
        bool partial = true;
        auto expected = native_initialization(old); store(expected, 0x2C, bits(0.2f));
        if (mode == WriteMode::Words24And28) { store(expected, 0x24, 0x11223344u); store(expected, 0x28, 0x55667788u); }
        for (std::size_t i = 0; i < scene.output.size(); ++i)
            partial = partial && scene.output[i] == (i < prefix ? expected[i] : old[i]);
        check(partial, "unknown scratch exception occurred at the wrong copy read/write boundary");
    }
    Scene seeded; Effects seed_case(seeded); seed_case.actors[0].mode = WriteMode::Fraction;
    Trace seed{}; seed.fill(0xA5); secondary(seeded, seed_case, &seed);
    auto expected = native_initialization(seed); store(expected, 0x2C, bits(0.2f));
    check(seeded.output == expected, "explicit incoming-stack seed did not retain untouched bytes");

    Scene reuse; Effects persistent(reuse); persistent.maxima = {2}; persistent.actors.resize(2);
    persistent.actors[0].mode = WriteMode::Opaque; persistent.actors[0].trace = frame(0.8f, 0);
    persistent.actors[1].token = 0x100100; persistent.actors[1].index = 2;
    persistent.actors[1].mode = WriteMode::Fraction; persistent.actors[1].trace = frame(0.1f, 0);
    secondary(reuse, persistent);
    check(word(reuse.output, 0x24) == 0x11223344u && word(reuse.output, 0x28) == 0x55667788u &&
          word(reuse.output, 0x3C) == 0x99AABBCCu && word(reuse.output, 0x40) == 0xDDEEFF00u &&
          word(reuse.output, 0x2C) == bits(0.1f), "per-call scratch was recreated and lost earlier unselected backend writes");
    check(word(persistent.incoming_scratch[1].bytes, 0x2C) == bits(1.0f) &&
          persistent.incoming_scratch[1].initialized[0x24] != 0,
          "scratch fixed initialization or knowledge did not persist correctly");
    Scene ignored; Effects unknown_unused(ignored); unknown_unused.actors[0].mode = WriteMode::None;
    const auto old = ignored.output; secondary(ignored, unknown_unused);
    check(ignored.output == old, "unread unknown scratch caused fabricated rejection/output");
}

void exceptional_ratio_and_backend_failure() {
    for (const auto end : {Bits3{}, Bits3{1, 0, 0}}) {
        Scene scene; scene.end = vector(end); for (unsigned i = 0; i < 3; ++i) store(scene.output, 0xC + i * 4, 0);
        Effects effects(scene); effects.actors[0].center = {};
        const auto old = scene.output; secondary(scene, effects);
        check(effects.clipped_rays.size() == 1 && scene.output == old,
              "zero/subnormal masked RSQRTPS length ratio was shortcut or treated ordered");
    }
    Scene infinite; infinite.end = vector(Bits3{}); Effects denominator(infinite); denominator.actors[0].center = {};
    secondary(infinite, denominator);
    check(infinite.output == denominator.actors[0].trace, "infinite initial ratio was preemptively rejected");

    Scene scene; Effects effects(scene); effects.maxima = {2}; effects.actors.resize(2);
    effects.actors[1].token = 0x100100; effects.actors[1].index = 2;
    const auto first = effects.actors[0].trace;
    effects.clip_hook = [](Effects& e, Scratch&) { if (e.clipped_rays.size() == 2) throw CallbackFailure{}; };
    bool threw{}; try { secondary(scene, effects); } catch (const CallbackFailure&) { threw = true; }
    check(threw && scene.output == first, "later backend failure lost earlier accepted output or copied incomplete scratch");
}

void unsupported_guards_and_failure_boundaries() {
    for (unsigned path = 0; path < 7; ++path) {
        Scene scene; Effects effects(scene); const auto original = scene.output;
        if (path == 0) effects.checksum = false;
        if (path == 1) effects.lookup_environment = false;
        if (path == 2) effects.actors[0].vtable = false;
        if (path == 3) effects.actors[0].index = 0;
        if (path == 4) effects.actors[0].index = 2;
        if (path == 5) effects.bounds = 0;
        if (path == 6) effects.clip_environment = false;
        bool unsupported{};
        try { secondary(scene, effects); } catch (const fc::UnsupportedScalarTracePath&) { unsupported = true; }
        check(unsupported && scene.output == original && effects.clipped_rays.empty(), "unsupported native domain became an ordinary rejection");
        if (path == 3) check(effects.maximum_reads == 1, "nonpositive index read maximum before opaque boundary");
    }
    Scene baseline_scene; Effects baseline(baseline_scene); secondary(baseline_scene, baseline);
    for (std::size_t failure = 0; failure < baseline.events.size(); ++failure) {
        Scene scene; Effects effects(scene); effects.fail_index = failure;
        bool threw{}; try { secondary(scene, effects); } catch (const CallbackFailure&) { threw = true; }
        check(threw && effects.events.size() == failure + 1, "callback failure was swallowed or continued");
        check(scene.output == baseline.snapshots[failure], "callback failure restored or fabricated output chunks");
    }
    Scene short_scene; Effects short_effects(short_scene);
    bool unsupported{};
    try { fc::clip_scalar_entities_ordinary({{}, {}, 0, 0, {}}, short_effects); }
    catch (const fc::UnsupportedScalarTracePath&) { unsupported = true; }
    check(unsupported && short_effects.events == std::vector<std::string>{"maximum"}, "active empty input views were not explicit unsupported");
    Scratch scratch{};
    unsupported = false; try { fc::scalar_trace_scratch_word(scratch, 0x24); }
    catch (const fc::UnsupportedScalarTracePath&) { unsupported = true; }
    check(unsupported, "scratch helper exposed an unknown word");
    fc::scalar_trace_store_word(scratch, 0x24, 0x80000000u);
    check(fc::scalar_trace_scratch_word(scratch, 0x24) == 0x80000000u, "scratch helper lost raw bits/knowledge");
    unsupported = false; try { fc::scalar_trace_mark_written(scratch, 0x53, 2); }
    catch (const fc::UnsupportedScalarTracePath&) { unsupported = true; }
    check(unsupported, "scratch helper accepted an out-of-range field");
}
} // namespace

int main() {
    SupportedControls controls;
    try {
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "unsupported test FP controls");
        primary_ray_and_output_contract(); secondary_order_and_fraction_selection();
        eligibility_lazy_paths_and_live_maximum(); geometry_coordinates_boundaries_and_live_views();
        scratch_unknown_seed_partial_copy_and_reuse(); exceptional_ratio_and_backend_failure();
        unsupported_guards_and_failure_boundaries();
        std::cout << "scalar trace: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << "scalar trace failure: " << error.what() << '\n'; return 1; }
}
