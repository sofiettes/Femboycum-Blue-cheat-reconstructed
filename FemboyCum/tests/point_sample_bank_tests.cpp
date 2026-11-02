#include "fc/point_sample_bank.hpp"

#include <bit>
#include <cfenv>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
struct Failure {};

struct Init final : fc::PointSampleInitEffects {
    std::vector<std::uint32_t> queries{0};
    std::vector<std::uint32_t> seeds;
    std::vector<std::string> events;
    std::vector<double> angle_a, angle_b;
    unsigned query_count{}, radius_count{}, angle_count{};
    static constexpr double first_angle = 1.0 + 0x1p-40;
    std::function<void(const std::string&)> hook;
    void event(const std::string& value) {
        events.push_back(value);
        if (hook) hook(value);
    }
    std::uint32_t query_mode() override {
        event("query");
        return queries.at(query_count++);
    }
    void seed_random(std::uint32_t seed) override {
        event("seed"); seeds.push_back(seed); radius_count = angle_count = 0;
    }
    std::uint32_t random_f32(std::uint32_t low, std::uint32_t high) override {
        check(low == 0, "native random lower bound");
        if (high == 0x3F800000u) {
            event("radius"); return bits(++radius_count == 1 ? .25f : .5f);
        }
        check(high == 0x40C90FDBu, "native angle upper bound");
        event("angle32"); return bits(2.0f);
    }
    std::uint64_t random_f64(std::uint32_t low, std::uint32_t high) override {
        check(low == 0 && high == 0x40C90FDBu, "native first angle bounds");
        event("angle64"); return std::bit_cast<std::uint64_t>(first_angle);
    }
    std::uint32_t math_420338d0_f32(double angle) override {
        event("mathA"); angle_a.push_back(angle); return bits(++angle_count == 1 ? 3.0f : 5.0f);
    }
    std::uint32_t math_42030390_f32(double angle) override {
        event("mathB"); angle_b.push_back(angle); return bits(angle_count == 1 ? 4.0f : 6.0f);
    }
};

void initializer_branches() {
    for (const auto mode : {0u, 1u}) {
        fc::PointSampleBank bank{}; bank.cached_mode = static_cast<std::uint8_t>(mode);
        Init effects; effects.queries = {mode ? 0x80000000u : 0u};
        fc::initialize_point_sample_bank_ordinary(bank, effects);
        check(bank.initialized == 1 && bank.cached_mode == mode, "cache flags after initialization");
        check(effects.query_count == 1 && effects.seeds.size() == 256, "all256 seeds");
        bool sequential = true, precision = true, rows = true;
        const fc::PointSampleRow expected{bits(.25f), bits(.5f), bits(4), bits(3), bits(6), bits(5)};
        for (unsigned index = 0; index != 256; ++index) {
            sequential &= effects.seeds[index] == index + 1;
            rows &= bank.rows[index] == expected;
            precision &= effects.angle_a[index * 2] == effects.first_angle &&
                effects.angle_b[index * 2] == effects.first_angle &&
                effects.angle_a[index * 2 + 1] == 2 && effects.angle_b[index * 2 + 1] == 2;
        }
        check(sequential && rows, "native row offsets and seed range");
        check(precision && static_cast<double>(static_cast<float>(effects.first_angle)) != effects.first_angle,
            "first angle directly binary64, second angle binary32 then widened");
        const std::vector<std::string> expected_events = mode ?
            std::vector<std::string>{"query","seed","radius","angle64","mathA","mathB","angle32","radius","mathA","mathB"} :
            std::vector<std::string>{"query","seed","radius","angle64","mathA","mathB","radius","angle32","mathA","mathB"};
        check(std::vector<std::string>(effects.events.begin(), effects.events.begin() + 10) == expected_events,
            "native mode-specific RNG order");
    }
    {
        fc::PointSampleBank bank{}; bank.initialized = 0x80; bank.rows[0].fill(0xDEADBEEFu);
        Init effects;
        fc::initialize_point_sample_bank_ordinary(bank, effects);
        check(effects.events == std::vector<std::string>{"query"}, "raw nonzero initialized byte skips regeneration");
        check(bank.initialized == 0x80 && bank.rows[0][0] == 0xDEADBEEFu, "cache hit preserves raw storage");
    }
    {
        fc::PointSampleBank bank{}; bank.cached_mode = 2; bank.initialized = 0xFF;
        Init effects; effects.queries = {0x100, 0};
        fc::initialize_point_sample_bank_ordinary(bank, effects);
        check(effects.query_count == 2 && bank.cached_mode == 0 && bank.initialized == 1,
            "changed raw cache byte uses fresh normalized second query");
        check(effects.seeds.size() == 256, "changed mode regenerates despite old initialized flag");
    }
    {
        fc::PointSampleBank bank{};
        Init effects;
        effects.hook = [&](const std::string& value) {
            if (value == "mathB" && effects.seeds.size() == 1) bank.cached_mode = 0x80;
        };
        fc::initialize_point_sample_bank_ordinary(bank, effects);
        check(effects.events[6] == "angle32" && effects.events[7] == "radius",
            "mode read occurs after first angle math calls");
    }
}

void initializer_partial_writes() {
    fc::PointSampleBank bank{};
    for (auto& row : bank.rows) row.fill(0xA5A5A5A5u);
    Init effects;
    effects.hook = [&](const std::string& value) {
        if (effects.seeds.size() == 2 && value == "mathB") throw Failure{};
    };
    bool caught{};
    try { fc::initialize_point_sample_bank_ordinary(bank, effects); }
    catch (const Failure&) { caught = true; }
    check(caught && bank.initialized == 1, "failed initialization retains already set flag");
    check(bank.rows[0] == fc::PointSampleRow{bits(.25f),bits(.5f),bits(4),bits(3),bits(6),bits(5)},
        "completed row survives later exception");
    check(bank.rows[1][0] == bits(.25f) && bank.rows[1][3] == bits(3), "partial radius and first math write survive");
    check(bank.rows[1][2] == 0xA5A5A5A5u && bank.rows[1][1] == 0xA5A5A5A5u &&
        bank.rows[2][0] == 0xA5A5A5A5u, "unreached row cells remain untouched");
    bank.cached_mode = 0x80; bank.initialized = 0x40;
    effects = Init{}; effects.queries = {0};
    effects.hook = [&](const std::string& value) {
        if (value == "query" && effects.query_count == 1) throw Failure{};
    };
    caught = false;
    try { fc::initialize_point_sample_bank_ordinary(bank, effects); }
    catch (const Failure&) { caught = true; }
    check(caught && bank.cached_mode == 0x80 && bank.initialized == 0x40,
        "failed second query occurs before cache/reset writes");
}

struct Value : fc::PointSampleWriterEffects {
    std::uint16_t tag{};
    std::uint32_t property{bits(2)}, e4{bits(4)};
    std::vector<std::string> events;
    std::vector<std::pair<double, double>> powers;
    std::vector<std::uint32_t> indices, actors;
    std::function<void(const std::string&)> hook;
    unsigned sample{};
    void event(const std::string& value) {
        events.push_back(value); if (hook) hook(value);
    }
    std::uint16_t actor_tag(fc::PointScalarToken actor) override {
        actors.push_back(actor); event("tag"); return tag;
    }
    std::uint32_t actor_scalar_bits(fc::PointScalarToken) override { event("property"); return property; }
    std::uint32_t current_parameter_e4_bits() override { event("E4"); return e4; }
    std::uint32_t pow_return_bits(double base, double exponent) override {
        powers.emplace_back(base, exponent); event("pow"); return bits(powers.size() % 2 ? .5f : .75f);
    }
    std::uint32_t seed_index(std::uint32_t value) override {
        sample = value; indices.push_back(value); event("index"); return 255 - value;
    }
    fc::PointScalarToken current_actor() override { event("actor"); return 0x1000 + sample; }
    std::uint32_t saved_parameter_f0_bits() override { event("F0"); return bits(2); }
};
fc::PointSampleRows source_rows() {
    fc::PointSampleRows rows{};
    for (auto& row : rows) row = {bits(.25f),bits(.5f),bits(4),bits(3),bits(6),bits(5)};
    return rows;
}

void sample_value() {
    auto rows = source_rows(); Value effects;
    check(fc::calculate_point_sample_ordinary(rows, 0x1234, 2, bits(2), effects) ==
        fc::PointScalarBits2{bits(14),bits(11.5f)}, "ordinary pair multiplication and summation");
    check(effects.events == std::vector<std::string>{"tag","E4"} && effects.actors[0] == 0x1234,
        "non-special tag skips property and pow");
    for (const auto property : {bits(3),bits(4),0x7FC01234u,0x7F801234u}) {
        effects = Value{}; effects.tag = 0x1C; effects.property = property;
        const auto value = fc::calculate_point_sample_ordinary(rows, 0, 0, bits(2), effects);
        check(value == fc::PointScalarBits2{bits(14),bits(11.5f)} && effects.powers.empty(),
            "special tag bypass for equal, above and unordered property");
    }
    effects = Value{}; effects.tag = 0x1C; effects.property = bits(1.5f);
    const auto transformed = fc::calculate_point_sample_ordinary(rows, 0, 0, bits(2), effects);
    check(transformed == fc::PointScalarBits2{bits(10),bits(8)}, "special pair uses one minus each narrowed power");
    check(effects.powers == std::vector<std::pair<double,double>>{{.25,2.25},{.5,2.25}},
        "native squared float exponent and saved radius operands");
    check(effects.events == std::vector<std::string>{"tag","property","pow","pow","E4"},
        "special effect ordering");
    effects = Value{}; effects.tag = 0x1C;
    effects.hook = [&](const std::string& value) {
        if (value == "pow") { rows[0][0] = bits(100); rows[0][1] = bits(100); rows[0][2] = bits(8); effects.e4 = bits(8); }
    };
    check(fc::calculate_point_sample_ordinary(rows, 0, 0, bits(2), effects) ==
        fc::PointScalarBits2{bits(20),bits(13)}, "saved radii but fresh trig cells and global E4 after callbacks");
    check(effects.powers[0].first == .25 && effects.powers[1].first == .5, "second radius is not reloaded after first pow");
    effects = Value{};
    bool caught{};
    try { (void)fc::calculate_point_sample_ordinary(rows, 0, 256, 0, effects); }
    catch (const fc::UnsupportedPointSamplePath&) { caught = true; }
    check(caught && effects.events.empty(), "undefined source row is unsupported before actor access");
}

void writer_pipeline() {
    const auto rows = source_rows(); Value effects; fc::PointSamplePairs output{};
    fc::build_point_sample_pairs_ordinary(rows, output, effects);
    check(effects.indices.size() == 128 && effects.actors.size() == 128, "both writers run exactly128 iterations");
    bool valid = true;
    for (unsigned index = 0; index != 128; ++index)
        valid &= effects.indices[index] == index && effects.actors[index] == 0x1000 + index &&
            output[index] == fc::PointScalarBits2{bits(14),bits(11.5f)};
    check(valid, "writer uses real pair controller and fresh per-sample actor");
    check(std::vector<std::string>(effects.events.begin(), effects.events.begin() + 5) ==
        std::vector<std::string>{"index","actor","F0","tag","E4"}, "writer acquisition and helper order");
    auto distinct = rows;
    for (unsigned row = 0; row != 256; ++row) distinct[row][0] = bits(static_cast<float>(row + 1) / 512);
    effects = Value{};
    fc::build_point_sample_pairs_ordinary(distinct, output, effects);
    valid = true;
    for (unsigned sample = 0; sample != 128; ++sample) {
        const auto n = static_cast<float>(256 - sample);
        valid &= output[sample] == fc::PointScalarBits2{bits(12 + n / 64), bits(10 + 3 * n / 256)};
    }
    check(valid, "nonsequential seed ordering selects distinct source rows");
    fc::PointSampleBank initialized{}; Init init;
    fc::initialize_point_sample_bank_ordinary(initialized, init);
    effects = Value{};
    fc::build_point_sample_pairs_ordinary(initialized.rows, output, effects);
    check(output[0] == fc::PointScalarBits2{bits(14),bits(11.5f)} && output[127] == output[0],
        "real initializer to pair controller to128 writer pipeline");
    for (auto& pair : output) pair.fill(0xA5A5A5A5u);
    effects = Value{};
    effects.hook = [&](const std::string& value) { if (effects.sample == 3 && value == "E4") throw Failure{}; };
    bool caught{};
    try { fc::build_point_sample_pairs_ordinary(rows, output, effects); }
    catch (const Failure&) { caught = true; }
    check(caught && output[2] == fc::PointScalarBits2{bits(14),bits(11.5f)}, "writer preserves earlier complete samples");
    check(output[3] == fc::PointScalarBits2{0xA5A5A5A5u,0xA5A5A5A5u} &&
        output[127] == output[3], "failed and unreached sample stores remain untouched");
}
}

int main() {
    std::fesetround(FE_TONEAREST); _mm_setcsr(0x1F80);
    try {
        initializer_branches(); initializer_partial_writes(); sample_value(); writer_pipeline();
        std::cout << "point_sample_bank: " << checks << " checks passed\n"; return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
}
