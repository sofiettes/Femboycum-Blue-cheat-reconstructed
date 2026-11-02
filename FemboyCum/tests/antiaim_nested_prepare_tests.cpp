#include "fc/antiaim_nested_prepare.hpp"

#include <array>
#include <cfenv>
#include <cstdint>
#include <emmintrin.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
unsigned checks{};
void check(bool value, const char* why) {
    if (!value) throw std::runtime_error(why);
    ++checks;
}
struct Failure {};
using State = fc::AntiAimPrepareState;
using Token = fc::NestedPrepareToken;

struct Effects final : fc::AntiAimNestedPrepareEffects {
    std::vector<std::string> trace;
    std::string fail_at;
    std::vector<std::uint32_t> counters{100}, inputs{0}, currents{0};
    std::size_t counter_reads{}, input_reads{}, current_reads{}, flag_reads{}, entity_reads{}, shared_reads{}, publish_reads{};
    std::vector<std::uint32_t> flags{1}, neighbors{6};
    std::size_t neighbor_reads{};
    std::vector<std::uint8_t> blockers{0}, enables{1};
    std::size_t blocker_reads{}, enable_reads{};
    std::uint8_t disabled{}, selector{}, integer_selector{}, active{0xFF};
    std::array<std::uint8_t, 2> setting_values{1, 1};
    std::uint32_t buttons{}, output{0xDEADBEEFu}, last_time{}, cooldown{}, tickbase{100};
    std::uint32_t interval{0x3C800000u}, speed{0x41000000u}, amount{0x3F000000u}, setting{9}, limit{9};
    Token forced_entity{};
    bool force_entity{};
    bool freeze{};
    std::vector<std::uint32_t> output_writes, button_writes;
    std::vector<std::pair<Token, std::uint8_t>> published, published_blockers;
    std::vector<Token> read_current_objects, property_references, amount_reads;
    void step(std::string_view name) {
        trace.emplace_back(name);
        if (fail_at == name) throw Failure{};
    }
    template<class T> static T next(const std::vector<T>& values, std::size_t& index) {
        const auto pos = index++; return values[pos < values.size() ? pos : values.size() - 1];
    }
    std::uint32_t counter() override { step("counter"); return next(counters, counter_reads); }
    void write_output_counter(std::uint32_t value) override { step("write_output"); output = value; output_writes.push_back(value); }
    std::uint8_t disabled_byte() override { step("disabled"); return disabled; }
    void write_active_byte(std::uint8_t value) override { step("write_active"); active = value; }
    std::uint8_t setting_selector() override { step("setting_selector"); return selector; }
    std::uint8_t setting_byte(bool alternate) override { step(alternate ? "setting_alt" : "setting_base"); return setting_values[alternate ? 1 : 0]; }
    std::uint32_t command_buttons() override { step("buttons"); return buttons; }
    void write_command_buttons(std::uint32_t value) override { step("write_buttons"); buttons = value; button_writes.push_back(value); }
    std::uint32_t original_input_buttons() override { step("input"); return next(inputs, input_reads); }
    Token current_entity() override { step("entity"); ++entity_reads; return force_entity ? forced_entity : static_cast<Token>(0x100000u + entity_reads * 0x100u); }
    std::uint32_t entity_neighbor_bits(Token) override { step("neighbor"); return next(neighbors, neighbor_reads); }
    std::uint32_t entity_flags(Token) override { step("flags"); return next(flags, flag_reads); }
    bool freeze_period() override { step("freeze"); return freeze; }
    Token shared_object() override { step("shared"); return static_cast<Token>(0x500000u + ++shared_reads * 0x100u); }
    std::uint32_t shared_current(Token object) override { step("current"); read_current_objects.push_back(object); return next(currents, current_reads); }
    std::uint32_t last_duck_time_bits(Token) override { step("last_time"); return last_time; }
    std::uint32_t duck_interval_convar_bits() override { step("cooldown"); return cooldown; }
    std::uint32_t interval_bits() override { step("interval"); return interval; }
    std::uint32_t entity_tickbase(Token) override { step("tickbase"); return tickbase; }
    std::uint32_t duck_speed_bits(Token) override { step("speed"); return speed; }
    Token duck_amount_reference(Token entity) override { step("amount_ref"); const auto value = entity + 0x100000u; property_references.push_back(value); return value; }
    std::uint32_t duck_amount_bits(Token property) override { step("amount"); amount_reads.push_back(property); return amount; }
    std::uint8_t integer_setting_selector() override { step("integer_selector"); return integer_selector; }
    std::uint32_t integer_setting(std::uint8_t index) override { step("integer_setting"); check(index == integer_selector, "integer setting selector was normalized"); return setting; }
    std::uint32_t integer_limit() override { step("limit"); return limit; }
    std::uint8_t publish_blocker() override { step("blocker"); return next(blockers, blocker_reads); }
    std::uint8_t publish_enabled() override { step("enabled"); return next(enables, enable_reads); }
    Token published_object() override { step("published"); return static_cast<Token>(0x600000u + ++publish_reads * 0x100u); }
    void write_published_byte(Token object, std::uint8_t value) override { step(value == 0 ? "publish0" : "publish1"); published.emplace_back(object, value); }
    void write_published_blocker(Token object, std::uint8_t value) override { step("published_blocker"); published_blockers.emplace_back(object, value); }
};

void run(State& state, std::uint32_t& window, Effects& effects) {
    fc::prepare_anti_aim_nested(state, window, effects);
}
std::size_t position(const Effects& effects, std::string_view name, std::size_t start = 0) {
    for (std::size_t index = start; index < effects.trace.size(); ++index)
        if (effects.trace[index] == name) return index;
    throw std::runtime_error("missing trace operation");
}
void eligibility_and_selectors() {
    for (unsigned selector = 0; selector < 256; ++selector) {
        Effects effects; effects.selector = static_cast<std::uint8_t>(selector); effects.setting_values = {0, 0x80};
        check(fc::anti_aim_nested_eligible(effects) == (selector == 0 ? 0 : 1), "setting byte selector differs");
        check(effects.trace[1] == (selector == 0 ? "setting_base" : "setting_alt"), "nonzero selector did not choose alternate byte");
    }
    const std::array<std::size_t, 7> lengths{2, 4, 6, 7, 8, 9, 10};
    const std::vector<std::string> all{"setting_selector", "setting_base", "entity", "flags", "entity", "flags", "freeze", "disabled", "input", "input"};
    for (unsigned gate = 0; gate < 7; ++gate) {
        Effects effects;
        switch (gate) {
        case 0: effects.setting_values[0] = 0; break;
        case 1: effects.flags = {0}; break;
        case 2: effects.flags = {1, 0x41}; break;
        case 3: effects.freeze = true; break;
        case 4: effects.disabled = 0x80; break;
        case 5: effects.inputs = {2}; break;
        case 6: effects.inputs = {0, 4}; break;
        default: throw std::runtime_error("bad eligibility case");
        }
        check(fc::anti_aim_nested_eligible(effects) == 0, "blocked eligibility passed");
        check(effects.trace == std::vector<std::string>(all.begin(), all.begin() + lengths[gate]), "eligibility read order/laziness differs");
    }
    Effects effects; effects.inputs = {4, 0};
    check(fc::anti_aim_nested_eligible(effects) == 1 && effects.input_reads == 2, "original input reads were collapsed");
}

void entry_and_manual_branch() {
    State state{0, 0, 0, 0xBEEFu, {7, 8, 9, 10}}; std::uint32_t window = 0xA5A5A5A5u;
    Effects disabled; disabled.disabled = 0x80; disabled.counters = {0xFFFFFFFFu};
    run(state, window, disabled);
    check(disabled.trace == std::vector<std::string>{"counter", "write_output", "write_active", "disabled"}, "entry order differs");
    check(disabled.output == 0 && disabled.active == 0 && state.clear_word28 == 0xBEEF && window == 0xA5A5A5A5u, "disabled entry writes differ");
    for (const auto neighbor : {0u, 2u}) {
        State sample{}; std::uint32_t value{}; Effects effects; effects.buttons = 2; effects.neighbors = {neighbor}; effects.setting_values[0] = 0;
        run(sample, value, effects);
        check(effects.neighbor_reads == 1 && effects.active == 0, "jump neighbor gate differs");
        check(effects.trace.back() == (neighbor == 0 ? "neighbor" : "write_active"), "neighbor gate did not stop at correct stage");
    }
    for (const auto current : {13u, 14u}) {
        State sample{0, 0, 0, 0x00ABu}; std::uint32_t value{0x12345678u}; Effects effects;
        effects.inputs = {0, 0, 4}; effects.neighbors = {0}; effects.currents = {current}; effects.amount = 0;
        run(sample, value, effects);
        check(effects.active == 1 && effects.buttons == 0x400000u, "active/manual setup changed buttons");
        check(sample.clear_word28 == (current == 13 ? 0x01AB : 0x00AB), "manual latch threshold differs");
        check(effects.published.size() == (current == 13 ? 1u : 0u), "manual current gate/publish differs");
        check(value == 0x12345678u && sample.clear_words30 == std::array<std::uint32_t, 4>{}, "manual branch touched phase/window");
    }
    for (const auto amount : {0x3F800000u, 0x7FC12345u, 0x3F000000u}) {
        State sample{0, 0, 0, 0x8080}; std::uint32_t value{}; Effects effects;
        effects.inputs = {0, 0, 4}; effects.neighbors = {4}; effects.amount = amount;
        run(sample, value, effects);
        const bool lower = amount == 0x3F000000u;
        check(sample.clear_word28 == (lower ? 0x8080 : 0x0080), "manual unordered or raw latch handling differs");
        check(effects.published.size() == (lower ? 1u : 0u), "manual unordered comparison published incorrectly");
    }
    State sample{}; std::uint32_t value{}; Effects no_latch; no_latch.inputs = {0, 0, 4}; no_latch.neighbors = {4};
    run(sample, value, no_latch);
    check(no_latch.current_reads == 0 && no_latch.amount_reads.empty(), "manual zero latch read later inputs");
}

void timer_speed_and_property_order() {
    State state{0, 0, 0, 0xBEEF}; std::uint32_t window{0x1234}; Effects timer;
    timer.last_time = 0x3F800000u; timer.cooldown = 0x3F800000u; timer.tickbase = 64;
    run(state, window, timer);
    check(state.clear_word28 == 0x00EF && (timer.buttons & 4u) != 0 && timer.trace.back() == "write_buttons", "cooldown branch effects differ");
    check(timer.entity_reads == 4 && timer.amount_reads.empty() && window == 0x1234, "cooldown branch read later dependencies");
    for (const auto speed : {0x40FFFFFFu, 0x41000000u, 0x7FC12345u}) {
        State sample{}; std::uint32_t value{}; Effects effects; effects.speed = speed;
        run(sample, value, effects);
        check(effects.amount_reads.empty() == (speed == 0x40FFFFFFu), "speed threshold/unordered gate differs");
        if (!effects.amount_reads.empty()) {
            check(position(effects, "amount_ref") < position(effects, "integer_selector") &&
                position(effects, "integer_selector") < position(effects, "limit") &&
                position(effects, "limit") < position(effects, "amount"), "property/config/value order differs");
            check(effects.amount_reads == effects.property_references, "duck property token was not retained");
        }
    }
    State sample{}; std::uint32_t value{}; Effects unordered; unordered.last_time = 0x7FC12345u;
    run(sample, value, unordered);
    check(!unordered.amount_reads.empty(), "unordered cooldown comparison took ordered greater branch");
    for (unsigned selector = 0; selector < 256; ++selector) {
        Effects effects; effects.integer_selector = static_cast<std::uint8_t>(selector);
        run(sample, value, effects);
        check(effects.active == 1, "raw integer bank selector changed eligibility");
    }
}

void phases_and_repeated_reads() {
    for (const auto count : {1u, 0x80000000u, 0xFFFFFFFFu}) {
        State state{0, 0, 0, 0xCDEF, {1, 7, 8, count}}; std::uint32_t window{0x1234}; Effects effects;
        run(state, window, effects);
        check(state.clear_words30 == std::array<std::uint32_t, 4>{1, 7, 8, count - 1u}, "phase1 count semantics differ");
        check((effects.buttons & 4u) == 0 && effects.published.size() == 1 && effects.published.back().second == 1, "phase1 command/publish differs");
        check(state.clear_word28 == 0x00EF && window == 0x1234, "phase1 touched unrelated shared fields");
    }
    for (const auto current : {0u, 9u, 10u}) {
        State state{0, 0, 0, 0, {2, 1, 8, 7}}; std::uint32_t window{}; Effects effects; effects.currents = {0, current};
        effects.counters = {100, 200, 300};
        run(state, window, effects);
        check(state.clear_words30[0] == 2 && state.clear_words30[1] == 0, "phase2 decrement differs");
        check(effects.read_current_objects.size() == 2 && effects.read_current_objects[0] != effects.read_current_objects[1], "phase2 reused old shared object");
        check(effects.published.back().second == (current < 9 ? 0 : 1), "phase2 remaining/publish differs");
        check(effects.output == (current < 9 ? 309u - current : 209u), "phase2 counter reread/output differs");
    }
    for (const bool negative_count : {false, true}) {
        State state{0, 0, 0, 0, {2, 1, 8, 7}}; std::uint32_t value{}; Effects effects;
        effects.currents = {0, negative_count ? 1u : 0x80000009u};
        effects.counters = {100, 200, 300};
        if (negative_count) effects.setting = 0x80000000u;
        run(state, value, effects);
        // SUB/JLE tests signed original operands in both overflow directions.
        // The positive-count case continues with raw difference80000000;
        // the INT_MIN-count case takes JLE despite raw difference7FFFFFFF.
        check(effects.published.size() == 1 && effects.published.back().second == (negative_count ? 1 : 0),
            "phase2 SUB/JLE ignored signed overflow flag");
        check(effects.output == (negative_count ? 0x800000C8u : 0x8000012Cu) &&
            effects.counter_reads == (negative_count ? 2u : 3u),
            "phase2 overflow gate used wrapped sign or lost wrapped output bits");
        check(((effects.buttons & 4u) != 0) == negative_count && state.clear_words30[1] == 0,
            "phase2 overflow branch changed command/decrement order");
    }
    State negative{0, 0, 0, 0, {2, 0xFFFFFFFFu, 8, 7}}; std::uint32_t window{}; Effects skip;
    run(negative, window, skip);
    check(negative.clear_words30[0] == 2 && skip.published.empty() && skip.current_reads == 1, "negative phase2 counter was treated as zero/positive");
    for (const bool allowed : {false, true}) {
        State state{0, 0, 0, 0, {3, 0x12345678, 2, 7}}; Effects effects; effects.currents = {0, 1, 5}; effects.counters = {100, 200, 300};
        if (!allowed) effects.blockers = {0x80};
        run(state, window, effects);
        check(state.clear_words30 == std::array<std::uint32_t, 4>{3, 0x12345678, 1, 7}, "phase3 shared state differs");
        check(effects.current_reads == (allowed ? 3u : 2u) && effects.shared_reads == effects.current_reads, "phase3 conditional refresh differs");
        check(effects.output == (allowed ? 304u : 308u), "phase3 refreshed counter output differs");
        check(effects.enable_reads == (allowed ? 1u : 0u), "phase3 blocker did not short circuit enable");
        if (allowed) check(position(effects, "publish0") < position(effects, "shared", position(effects, "publish0")), "phase3 refreshed before publication");
    }
    State zero{0, 0, 0, 0, {3, 7, 0, 9}}; Effects reset;
    run(zero, window, reset);
    check(zero.clear_words30 == std::array<std::uint32_t, 4>{0, 7, 0, 9} && reset.published.empty(), "phase3 zero counter reset differs");
    State negative_third{0, 0, 0, 0, {3, 7, 0x80000000u, 9}}; Effects decrement;
    run(negative_third, window, decrement);
    check(negative_third.clear_words30[2] == 0x7FFFFFFFu, "phase3 did not wrap negative raw counter");
}

void cubic_golden_cases_and_init_publish() {
    struct Case { std::uint32_t count, interval, amount, window, first, second, winner; };
    constexpr Case cases[]{
        {9u,0x3C639B45u,0x3F638C97u,0x3EAA9718u,5u,5u,0u},
        {9u,0x3C3A3444u,0x3F68B978u,0x3EBA2488u,5u,5u,1u},
        {9u,0x3C1DA598u,0x3F6C4B4Du,0x3EC4B4D0u,5u,5u,2u},
        {9u,0x3C088B54u,0x3F6EEE96u,0x3ECCC684u,5u,5u,3u},
        {9u,0x3BF0F9D3u,0x3F70F063u,0x3ED2C7B8u,5u,5u,4u},
        {9u,0x3BD7BE98u,0x3F728416u,0x3ED759F0u,5u,5u,5u},
        {9u,0x3BC319C6u,0x3F73CE64u,0x3EDB5958u,5u,5u,6u},
        {9u,0x3BB22079u,0x3F74DDF8u,0x3EDE8B3Cu,5u,5u,7u},
        {9u,0x3BA3E7D1u,0x3F75C183u,0x3EE12A52u,5u,5u,8u},
        {1u,0x3951B717u,0x3F7F9724u,0x3F7B7E91u,1u,1u,9u},
    };
    for (const auto& test : cases) {
        State state{0, 0, 0, 0x80EF, {0, 0xDEADBEEF, 0xDEADBEEF, 0xDEADBEEF}}; std::uint32_t window{0x12345678}; Effects effects;
        effects.setting = effects.limit = test.count; effects.interval = test.interval; effects.amount = test.amount;
        run(state, window, effects);
        check(window == test.window, "cubic selected window bits differ from independent rounded fixture");
        check(state.clear_words30[0] == (test.winner == 0 ? 2u : 1u), "cubic phase entry differs");
        check(state.clear_words30[1] == test.first - (test.winner == 0 ? 1u : 0u) && state.clear_words30[2] == test.second &&
            state.clear_words30[3] == (test.winner == 0 ? 0 : test.winner - 1), "cubic counters or immediate phase handler differ");
        check(effects.published.size() == 3 && effects.published[0].second == 0 && effects.published[1].second == 1 &&
            effects.published[2].second == (test.winner == 0 ? 0 : 1), "initializer/phase publication order differs");
        check(effects.published_blockers.size() == 1 && effects.published_blockers[0].first == effects.published[0].first &&
            effects.published_blockers[0].second == 1, "initializer blocker used different object");
        const auto start = position(effects, "blocker");
        check(effects.trace[start + 1] == "enabled" && effects.trace[position(effects, "published_blocker") + 1] == "blocker" &&
            effects.trace[position(effects, "published_blocker") + 2] == "enabled", "initializer did not read both guard bytes before testing");
    }
    for (const auto first_blocker : {0u, 0x80u}) {
        State state{}; std::uint32_t window{0xABCD}; Effects effects;
        effects.interval = cases[5].interval; effects.amount = cases[5].amount;
        effects.blockers = {static_cast<std::uint8_t>(first_blocker), 0x80}; effects.enables = {1, 0};
        run(state, window, effects);
        check(effects.published.size() == (first_blocker == 0 ? 1u : 0u), "initializer rechecked guards incorrectly");
        check(effects.enable_reads == (first_blocker == 0 ? 2u : 1u), "initializer first pair did not eagerly read enable");
    }
    for (const auto count : {0xFFFFFFFFu, 0x80000000u}) {
        State state{}; std::uint32_t window{0xDEADBEEFu}; Effects effects;
        effects.setting = count; effects.amount = 0x3F600000u;
        run(state, window, effects);
        if (count == 0xFFFFFFFFu) {
            check(state.clear_words30 == std::array<std::uint32_t, 4>{0, 0, 0, 0} && window == 0xDEADBEEFu,
                "wrapped N+1 zero split or nonpositive cost retention differs");
        } else {
            check(state.clear_words30 == std::array<std::uint32_t, 4>{2, 0xC0000001u, 0xC0000000u, 0},
                "negative signed half split or negative phase2 count differs");
        }
    }
    for (const auto mode : {0u, 4u, 0xFFFFFFFFu, 0x80000000u}) {
        State state{0, 0, 0, 0, {mode, 7, 8, 9}}; std::uint32_t window{0xDEADBEEFu}; Effects effects; effects.amount = 0x7FC12345u;
        run(state, window, effects);
        check(state.clear_words30 == std::array<std::uint32_t, 4>{mode, 7, 8, 9} && window == 0xDEADBEEFu,
            "unordered default-state predicate initialized counters/window");
    }
}

void long_count_and_indefinite_conversion() {
    for (const auto amount : {0x3F800000u, 0x7FC12345u, 0x3F000000u}) {
        State state{0, 0, 0, 0x8000}; std::uint32_t window{0xDEADBEEF}; Effects effects;
        effects.setting = effects.limit = 16; effects.amount = amount;
        run(state, window, effects);
        check(state.clear_word28 == (amount == 0x3F800000u ? 0x0001 : 0), "long-count latch threshold/unordered differs");
        check(window == 0 && effects.current_reads == (amount == 0x3F800000u ? 2u : 1u), "inactive latch read remaining time");
    }
    State state{0, 0, 0, 0x80EF}; std::uint32_t window{0x1234}; Effects zero_interval;
    zero_interval.setting = zero_interval.limit = 16; zero_interval.interval = 0; zero_interval.amount = 0;
    run(state, window, zero_interval);
    check(state.clear_word28 == 0x00EF && (zero_interval.buttons & 4u) == 0 && zero_interval.published.size() == 1,
        "SSE NaN clamp/CVTTSS2SI indefinite path differs");
    check(window == 0, "long count failed to clear window");
    for (const auto interval : {0x7FC12345u, 0x7F800000u}) {
        State sample{}; std::uint32_t value{0xDEADBEEFu}; Effects effects;
        effects.setting = effects.limit = 16; effects.interval = interval; effects.amount = 0x3F800000u;
        run(sample, value, effects);
        check(sample.clear_word28 == 1 && effects.current_reads == 2 && effects.published.size() == 1 && value == 0,
            "NaN threshold did not select MINSS second operand one");
        check((effects.buttons & 4u) == 0, "NaN/infinite interval CVTT path did not clear duck");
    }
    State negative_interval{}; std::uint32_t negative_window{}; Effects clamped_zero;
    clamped_zero.setting = clamped_zero.limit = 16; clamped_zero.interval = 0xBC800000u;
    clamped_zero.tickbase = 0; clamped_zero.amount = 0;
    run(negative_interval, negative_window, clamped_zero);
    check(negative_interval.clear_word28 == 1 && clamped_zero.published.size() == 1,
        "negative threshold did not clamp to zero before latch comparison");
    for (const auto current : {16u, 17u}) {
        State sample{0, 0, 0, 1}; Effects effects; effects.setting = effects.limit = 16; effects.currents = {0, current}; effects.amount = 0;
        run(sample, window, effects);
        check(effects.published.empty(), "signed N<=current remaining-time gate published");
    }
    State overflow_state{0, 0, 0, 1}; std::uint32_t overflow_window{0xDEADBEEFu}; Effects overflow;
    overflow.setting = overflow.limit = 16; overflow.currents = {0, 0x80000010u}; overflow.amount = 0;
    run(overflow_state, overflow_window, overflow);
    // Native SUB 16,80000010 sets OF. JLE is not taken because signed 16>
    // signed 80000010; the subsequent CMP sees wrapped remaining=80000000.
    check(overflow.published.size() == 1 && overflow.published.back().second == 0 && overflow_window == 0,
        "long-count SUB/JLE ignored signed overflow flag");
    check((overflow.buttons & 4u) != 0 && overflow.current_reads == 2,
        "long-count wrapped result was lost before later signed estimate comparison");
    State sample{0, 0, 0, 1}; Effects limited; limited.setting = 0xFFFFFFFFu; limited.limit = 16;
    run(sample, window, limited);
    check(limited.current_reads == 1 && limited.output == 99, "setting minimum used unsigned ordering");
}

void partial_writes_and_unsupported() {
    for (const auto failure : {"disabled", "freeze", "amount", "publish0", "published_blocker"}) {
        State state{0, 0, 0, 0xBEEF}; std::uint32_t window{0x12345678}; Effects effects; effects.fail_at = failure;
        effects.interval = 0x3BD7BE98u; effects.amount = 0x3F728416u;
        bool caught{};
        try { run(state, window, effects); } catch (const Failure&) { caught = true; }
        check(caught && effects.trace.back() == failure, "dependency failure was swallowed or continued");
        check(effects.output_writes.front() == 101 && effects.active == (effects.fail_at == "disabled" || effects.fail_at == "freeze" ? 0 : 1),
            "failure rolled back initial output/active writes");
        if (effects.fail_at == "publish0" || effects.fail_at == "published_blocker") {
            check(window == 0x3ED759F0u && state.clear_words30 == std::array<std::uint32_t, 4>{0, 5, 5, 5},
                "initializer failure rolled back earlier selector writes or published phase too early");
            check(effects.published.size() == (effects.fail_at == "publish0" ? 0u : 1u), "failure publication retention differs");
        }
    }
    for (const auto token : {0u, 1u, 0x3FFFFu}) {
        State state{}; std::uint32_t window{0x1234}; Effects effects; effects.forced_entity = token; effects.force_entity = true;
        bool caught{};
        try { run(state, window, effects); } catch (const fc::UnsupportedNestedPreparePath&) { caught = true; }
        check(caught && effects.trace.back() == "entity" && effects.flag_reads == 0,
            "unsupported low entity pointer was fabricated into a valid property read");
        check(effects.output == 101 && effects.active == 0 && effects.buttons == 0x400000u, "unsupported boundary lost earlier writes");
    }
}

struct ParentEffects final : fc::AntiAimPrepareEffects {
    State& shared; std::uint32_t& window; Effects& nested;
    bool clear_seen{};
    ParentEffects(State& s, std::uint32_t& w, Effects& e) : shared(s), window(w), nested(e) {}
    void nested_prepare(State& state) override { check(&state == &shared, "parent passed a copied state"); run(state, window, nested); }
    std::uint8_t nested_active_byte() override { return nested.active; }
    bool body_yaw_enabled() override { clear_seen = shared.clear_word28 == 0 && shared.clear_words30 == std::array<std::uint32_t, 4>{}; return false; }
    bool mode_blocked() override { throw Failure{}; }
    fc::PrepareEntity current_entity() override { throw Failure{}; }
    std::uint32_t entity_flags(fc::PrepareEntity) override { throw Failure{}; }
    bool freeze_period() override { throw Failure{}; }
    std::uint8_t published_state_blocker() override { throw Failure{}; }
    std::uint32_t command_buttons() override { throw Failure{}; }
    std::uint8_t movement_neighbor_byte(fc::PrepareEntity) override { throw Failure{}; }
    fc::PrepareAnglePair command_angle_pair() override { throw Failure{}; }
    std::uint32_t command_angle_last() override { throw Failure{}; }
    fc::PreparePropertyRef velocity_reference(fc::PrepareEntity) override { throw Failure{}; }
    fc::PreparePropertyRef origin_reference(fc::PrepareEntity) override { throw Failure{}; }
    void construct_prediction(const fc::AntiAimPredictionInput&) override { throw Failure{}; }
    fc::PrepareAnglePair cached_angle_pair() override { throw Failure{}; }
    std::uint32_t cached_angle_last() override { throw Failure{}; }
    void write_command_angle_pair(fc::PrepareAnglePair) override { throw Failure{}; }
    void write_command_angle_last(std::uint32_t) override { throw Failure{}; }
    void predict() override { throw Failure{}; }
    std::uint32_t prediction_velocity_first_bits() override { throw Failure{}; }
    std::array<std::uint32_t, 2> prediction_velocity_pair_bits() override { throw Failure{}; }
    std::uint8_t entity_ducking(fc::PrepareEntity) override { throw Failure{}; }
    std::uint32_t prediction_duck_amount_bits() override { throw Failure{}; }
    void write_command_forward_bits(std::uint32_t) override { throw Failure{}; }
    std::uint32_t tail_counter() override { throw Failure{}; }
    void write_tail_counter(std::uint32_t) override { throw Failure{}; }
};
void real_parent_integration() {
    for (const bool active : {false, true}) {
        State state{0x80, 0x80, 0x80, 0xBEEF, {3, 7, 2, 9}}; std::uint32_t window{0xA5A5A5A5}; Effects nested;
        if (!active) nested.inputs = {2};
        ParentEffects parent(state, window, nested);
        check(fc::prepare_anti_aim_ordinary(state, parent) == fc::AntiAimPrepareOutcome::BodyYawDisabled, "parent/nested integration did not return through body gate");
        check(parent.clear_seen == !active, "parent active gate cleared/preserved wrong shared fields");
        check(state.clear_word28 == (active ? 0x00EF : 0) && state.clear_words30 == (active ?
            std::array<std::uint32_t, 4>{3, 7, 1, 9} : std::array<std::uint32_t, 4>{}), "nested phase writes were lost or inactive state was retained");
        check(state.phase_byte == 0x80 && state.eligible_byte == 0 && state.applied_byte == 0 && window == 0xA5A5A5A5,
            "parent/nested integration changed unrelated fields");
    }
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "round-to-nearest is required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked exceptions and gradual underflow are required");
        eligibility_and_selectors(); entry_and_manual_branch(); timer_speed_and_property_order();
        phases_and_repeated_reads(); cubic_golden_cases_and_init_publish();
        long_count_and_indefinite_conversion(); partial_writes_and_unsupported(); real_parent_integration();
        std::cout << "anti-aim nested preparation checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) { std::cerr << "nested preparation test failed: " << error.what() << '\n'; }
    catch (...) { std::cerr << "nested preparation test failed: unexpected exception\n"; }
    return 1;
}
