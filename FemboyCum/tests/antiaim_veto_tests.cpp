#include "fc/antiaim_veto.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {
unsigned checks{};
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
    ++checks;
}
struct CallbackFailure {};

using Flag = fc::AntiAimVetoFlag;
using State = fc::AntiAimVetoState;
struct Effects final : fc::AntiAimVetoEffects {
    State& state;
    std::uint32_t stamp{};
    std::array<std::uint8_t, 4> flags{};
    std::uint8_t published{0x77};
    bool supported{true};
    bool mutate_stamp_in_command{};
    bool fail_after_published_write{};
    std::string fail_at;
    std::vector<std::string> trace;
    std::uint32_t command_stamp{};
    std::uint8_t guard_marker{}, command_marker{};

    explicit Effects(State& value) : state(value) {}
    void step(std::string_view value) {
        trace.emplace_back(value);
        if (fail_at == value) throw CallbackFailure{};
    }
    std::uint32_t current_stamp() override { step("stamp"); return stamp; }
    std::uint8_t read_flag(Flag flag) override {
        const auto index = static_cast<unsigned>(flag);
        constexpr std::array names{"a", "b", "c", "enabled"};
        step(names[index]);
        return flags[index];
    }
    void write_published_byte(std::uint8_t value) override {
        if (fail_after_published_write) published = value;
        step("publish");
        published = value;
    }
    bool environment_matches() override {
        guard_marker = state.stale_marker;
        step("guard");
        return supported;
    }
    void command(std::string_view value) override {
        check(value == "drop", "native command string differs");
        command_stamp = state.pending_stamp;
        command_marker = state.stale_marker;
        if (mutate_stamp_in_command) state.pending_stamp = 0x12345678u;
        step("command");
    }
};

void no_pending() {
    for (const auto marker : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{0x80}}) {
        State state{State::no_pending_stamp, marker};
        Effects effects(state);
        effects.fail_at = "stamp";
        check(!fc::pending_drop_veto(state, effects), "sentinel unexpectedly vetoed");
        check(effects.trace.empty(), "sentinel touched an external dependency");
        check(state.pending_stamp == State::no_pending_stamp && state.stale_marker == marker &&
              effects.published == 0x77, "sentinel changed state");
    }
}

void matching_stamps() {
    for (const auto stamp : {0u, 0x80000000u, 0xFFFFFFFEu}) {
        for (unsigned mask = 0; mask < 16; ++mask) {
            State state{stamp, 0x80};
            Effects effects(state);
            effects.stamp = stamp;
            effects.flags = {static_cast<std::uint8_t>(mask & 1u ? 0x80 : 0),
                static_cast<std::uint8_t>(mask & 2u ? 2 : 0),
                static_cast<std::uint8_t>(mask & 4u ? 0xFF : 0),
                static_cast<std::uint8_t>(mask & 8u ? 0xA5 : 0)};
            effects.supported = false; // Matching path must never consult it.
            check(fc::pending_drop_veto(state, effects), "matching stamp did not veto");
            const bool should_write = (mask & 7u) == 0 && (mask & 8u) != 0;
            check(effects.published == (should_write ? 1 : 0x77), "flag-controlled byte write differs");
            std::vector<std::string> expected{"stamp", "a", "b"};
            if ((mask & 3u) == 0) {
                expected.emplace_back("c");
                if ((mask & 4u) == 0) {
                    expected.emplace_back("enabled");
                    if (should_write) expected.emplace_back("publish");
                }
            }
            check(effects.trace == expected, "matching path read order or lazy dependencies differ");
            check(state.pending_stamp == stamp && state.stale_marker == 0x80,
                  "matching path changed context fields");
        }
    }
}

void stale_stamps() {
    for (const auto stamp : {0u, 1u, 0x80000000u, 0xFFFFFFFEu}) {
        for (const bool mutate : {false, true}) {
            State state{stamp, 0x80};
            Effects effects(state);
            effects.stamp = stamp ^ 1u;
            effects.mutate_stamp_in_command = mutate;
            check(!fc::pending_drop_veto(state, effects), "stale stamp unexpectedly vetoed");
            check(effects.trace == std::vector<std::string>{"stamp", "guard", "command"},
                  "stale path query/command order differs");
            check(effects.guard_marker == 1 && effects.command_marker == 1 && effects.command_stamp == stamp,
                  "stale marker or stamp was changed at the wrong stage");
            check(state.pending_stamp == State::no_pending_stamp && state.stale_marker == 1,
                  "normal command return did not reset the pending stamp");
            check(effects.published == 0x77, "stale path touched published-byte dependencies");
        }
    }
}

void unsupported_and_callback_failures() {
    State unsupported{7, 0};
    Effects guard(unsupported);
    guard.stamp = 8;
    guard.supported = false;
    bool rejected{};
    try { (void)fc::pending_drop_veto(unsupported, guard); }
    catch (const fc::UnsupportedAntiAimVetoPath&) { rejected = true; }
    check(rejected, "opaque environment mismatch became a clean return");
    check(guard.trace == std::vector<std::string>{"stamp", "guard"} &&
          unsupported.pending_stamp == 7 && unsupported.stale_marker == 1,
          "unsupported path lost its earlier marker write or submitted a command");

    for (const auto failure : {"stamp", "guard", "command"}) {
        State state{7, 0x80};
        Effects effects(state);
        effects.stamp = 8;
        effects.fail_at = failure;
        bool failed{};
        try { (void)fc::pending_drop_veto(state, effects); }
        catch (const CallbackFailure&) { failed = true; }
        check(failed, "external failure was swallowed or replaced");
        check(state.pending_stamp == 7, "failure fabricated pending-stamp cleanup");
        check(state.stale_marker == (effects.fail_at == "stamp" ? 0x80 : 1),
              "failure rolled back or prematurely wrote the stale marker");
        check(effects.trace.back() == failure, "effects continued after failure");
    }

    const std::vector<std::string> complete{"stamp", "a", "b", "c", "enabled", "publish"};
    for (std::size_t index = 0; index < complete.size(); ++index) {
        State state{7, 0x80};
        Effects effects(state);
        effects.stamp = 7;
        effects.flags[3] = 1;
        effects.fail_at = complete[index];
        bool failed{};
        try { (void)fc::pending_drop_veto(state, effects); }
        catch (const CallbackFailure&) { failed = true; }
        check(failed, "matching-path failure was swallowed");
        check(effects.trace == std::vector<std::string>(complete.begin(), complete.begin() + index + 1),
              "matching-path effects continued or were reordered after failure");
        check(state.pending_stamp == 7 && state.stale_marker == 0x80 && effects.published == 0x77,
              "matching-path failure changed context or unwritten output");
    }

    State written{7, 0x80};
    Effects writer(written);
    writer.stamp = 7;
    writer.flags[3] = 1;
    writer.fail_at = "publish";
    writer.fail_after_published_write = true;
    bool failed{};
    try { (void)fc::pending_drop_veto(written, writer); }
    catch (const CallbackFailure&) { failed = true; }
    check(failed && writer.published == 1 && written.pending_stamp == 7,
          "callback failure rolled back an externally completed byte write");
}
} // namespace

int main() {
    try {
        no_pending(); matching_stamps(); stale_stamps(); unsupported_and_callback_failures();
        std::cout << "anti-aim pending-drop veto checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "anti-aim veto test failed: " << error.what() << '\n';
    } catch (...) {
        std::cerr << "anti-aim veto test failed: unexpected exception\n";
    }
    return 1;
}
