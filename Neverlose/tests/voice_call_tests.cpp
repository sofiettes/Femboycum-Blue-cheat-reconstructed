#include "fc/voice_call.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

unsigned checks{};

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
    ++checks;
}

enum class Step {
    Engine, Ready, Channel, Callback, SetupCleanup, Log,
    Construct, Send, Destroy, ResultCleanup,
};
enum class Payload { Zero, Words, Partial, Overflow, ClampedBlock };

class Effects final : public fc::VoiceCallEffects {
public:
    bool engine{true};
    bool ready{true};
    bool channel{true};
    std::uint32_t status{};
    Payload payload{Payload::Zero};
    bool throw_setup{};
    bool throw_log{};

    bool writer_started_zero{};
    bool setup_live{};
    bool result_live{};
    bool message_live{};
    bool lifetime_error{};
    bool reliable_flag{true};
    bool voice_flag{true};
    std::uint32_t logged_status{};
    unsigned setup_cleanups{};
    unsigned result_cleanups{};
    unsigned message_destroys{};
    fc::ResearchVoiceMessage20 projected{};

    std::array<Step, 16> steps{};
    std::size_t count{};

    void record(Step step) noexcept {
        if (count < steps.size()) steps[count++] = step;
        else lifetime_error = true;
    }

    bool engine_present() override { record(Step::Engine); return engine; }
    bool engine_ready() override { record(Step::Ready); return ready; }
    bool acquire_channel() override { record(Step::Channel); return channel; }

    std::uint32_t invoke_callback(fc::ResearchBitWriter20& writer) override {
        record(Step::Callback);
        setup_live = true;
        struct SetupCleanup {
            Effects& owner;
            ~SetupCleanup() noexcept {
                owner.record(Step::SetupCleanup);
                owner.setup_live = false;
                ++owner.setup_cleanups;
            }
        } setup_cleanup{*this};
        if (throw_setup) throw std::runtime_error("authored callback setup failure");

        const auto initial = writer.snapshot();
        writer_started_zero = initial.bit_cursor == 0 && !initial.overflow &&
                              initial.data == std::array<std::uint8_t, 20>{};
        if (payload == Payload::Words) {
            for (const auto word : {0x11223344u, 0xFFFFFF80u, 0x55667788u,
                                    0x99AABBCCu, 0xDDEEFF00u})
                writer.write_bits(word, 32);
        } else if (payload == Payload::Partial) {
            writer.write_bits(5, 3);
        } else if (payload == Payload::Overflow || payload == Payload::ClampedBlock) {
            for (unsigned index = 0; index < 5; ++index)
                writer.write_bits(0xFFFFFFFFu, 32);
            if (payload == Payload::Overflow) writer.write_coord(0.0f);
            else writer.write_bits(1, 1);
        }
        result_live = true;
        return status;
    }

    void log_callback_error(std::uint32_t value) override {
        record(Step::Log);
        logged_status = value;
        if (!result_live || setup_live) lifetime_error = true;
        if (throw_log) throw std::runtime_error("authored logging failure");
    }
    void cleanup_callback_result() noexcept override {
        record(Step::ResultCleanup);
        if (!result_live || setup_live || message_live) lifetime_error = true;
        result_live = false;
        ++result_cleanups;
    }
    void construct_message(const fc::ResearchVoiceMessage20& message) noexcept override {
        record(Step::Construct);
        if (!result_live || setup_live || message_live) lifetime_error = true;
        projected = message;
        message_live = true;
    }
    void send_message(bool reliable, bool voice) noexcept override {
        record(Step::Send);
        if (!message_live || !result_live || setup_live) lifetime_error = true;
        reliable_flag = reliable;
        voice_flag = voice;
    }
    void destroy_message() noexcept override {
        record(Step::Destroy);
        if (!message_live || !result_live) lifetime_error = true;
        message_live = false;
        ++message_destroys;
    }
};

void trace_is(const Effects& effects, std::initializer_list<Step> expected) {
    check(effects.count == expected.size(), "voice call trace length differs");
    std::size_t index{};
    for (const auto step : expected)
        check(effects.steps[index++] == step, "voice call trace order differs");
    check(!effects.lifetime_error, "adapter resource lifetime violated");
}

void guards() {
    Effects absent;
    absent.engine = false;
    const auto missing = fc::invoke_voice_call(absent);
    check(missing.outcome == fc::VoiceCallOutcome::MissingEngine &&
          !missing.callback_invoked && missing.callback_status == 0,
          "missing engine outcome differs");
    trace_is(absent, {Step::Engine});

    Effects unready;
    unready.ready = false;
    const auto waiting = fc::invoke_voice_call(unready);
    check(waiting.outcome == fc::VoiceCallOutcome::EngineNotReady &&
          !waiting.callback_invoked && waiting.callback_status == 0,
          "unready engine outcome differs");
    trace_is(unready, {Step::Engine, Step::Ready});

    Effects no_channel;
    no_channel.channel = false;
    const auto unavailable = fc::invoke_voice_call(no_channel);
    check(unavailable.outcome == fc::VoiceCallOutcome::MissingChannel &&
          !unavailable.callback_invoked && unavailable.callback_status == 0,
          "missing channel outcome differs");
    trace_is(no_channel, {Step::Engine, Step::Ready, Step::Channel});
    check(absent.result_cleanups == 0 && unready.result_cleanups == 0 &&
          no_channel.result_cleanups == 0, "early guards cleaned nonexistent callback results");
}

void statuses_and_projection() {
    for (const auto status : {0u, 1u, 2u, std::numeric_limits<std::uint32_t>::max()}) {
        Effects effects;
        effects.status = status;
        effects.payload = Payload::Words;
        const auto result = fc::invoke_voice_call(effects);
        check(result.outcome == fc::VoiceCallOutcome::SendAttempted && result.callback_invoked &&
              result.callback_status == status, "callback status changed the normal send outcome");
        check(effects.writer_started_zero, "callback writer was not a zeroed 20-byte writer");
        check(effects.projected == fc::ResearchVoiceMessage20{
                  0xDDEEFF0099AABBCCull, -128, 0x11223344u, 0x55667788u},
              "20-byte callback payload projection differs");
        check(!effects.reliable_flag && !effects.voice_flag,
              "native false/false send flags changed");
        check(effects.result_cleanups == 1 && effects.message_destroys == 1 &&
              !effects.result_live && !effects.message_live, "normal cleanup count differs");
        if (status >= 2u) {
            check(effects.logged_status == status, "unsigned error status was not logged");
            trace_is(effects, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
                Step::SetupCleanup, Step::Log, Step::Construct, Step::Send,
                Step::Destroy, Step::ResultCleanup});
        } else {
            trace_is(effects, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
                Step::SetupCleanup, Step::Construct, Step::Send,
                Step::Destroy, Step::ResultCleanup});
        }
    }

    Effects zero;
    check(fc::invoke_voice_call(zero).outcome == fc::VoiceCallOutcome::SendAttempted &&
          zero.projected == fc::ResearchVoiceMessage20{},
          "empty callback did not project the zero payload");
}

void errors_and_overflow() {
    Effects partial;
    partial.payload = Payload::Partial;
    partial.status = 2;
    const auto transmitted = fc::invoke_voice_call(partial);
    check(transmitted.outcome == fc::VoiceCallOutcome::SendAttempted &&
          partial.projected == fc::ResearchVoiceMessage20{0, 0, 5, 0},
          "callback failure discarded the partial payload");
    trace_is(partial, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
        Step::SetupCleanup, Step::Log, Step::Construct, Step::Send,
        Step::Destroy, Step::ResultCleanup});

    Effects before_write_error;
    before_write_error.status = 2;
    const auto zero_attempt = fc::invoke_voice_call(before_write_error);
    check(zero_attempt.outcome == fc::VoiceCallOutcome::SendAttempted &&
          before_write_error.projected == fc::ResearchVoiceMessage20{},
          "protected callback error before writes prevented the zero-payload send attempt");
    trace_is(before_write_error, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
        Step::SetupCleanup, Step::Log, Step::Construct, Step::Send,
        Step::Destroy, Step::ResultCleanup});

    for (const auto status : {0u, 2u}) {
        Effects overflow;
        overflow.payload = Payload::Overflow;
        overflow.status = status;
        const auto dropped = fc::invoke_voice_call(overflow);
        check(dropped.outcome == fc::VoiceCallOutcome::Overflow && dropped.callback_invoked &&
              dropped.callback_status == status, "overflow did not drop the send");
        check(overflow.message_destroys == 0 && overflow.result_cleanups == 1,
              "overflow constructed a message or omitted result cleanup");
        if (status >= 2u)
            trace_is(overflow, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
                Step::SetupCleanup, Step::Log, Step::ResultCleanup});
        else
            trace_is(overflow, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
                Step::SetupCleanup, Step::ResultCleanup});
    }

    Effects clamped;
    clamped.payload = Payload::ClampedBlock;
    check(fc::invoke_voice_call(clamped).outcome == fc::VoiceCallOutcome::SendAttempted,
          "capacity clamp without overflow incorrectly dropped the send");
    check(clamped.projected == fc::ResearchVoiceMessage20{
              0xFFFFFFFFFFFFFFFFull, -1, 0xFFFFFFFFu, 0xFFFFFFFFu},
          "clamped full writer payload changed");
}

void exception_ownership() {
    Effects setup;
    setup.throw_setup = true;
    bool setup_failed{};
    try { (void)fc::invoke_voice_call(setup); }
    catch (const std::runtime_error&) { setup_failed = true; }
    check(setup_failed && setup.setup_cleanups == 1 && setup.result_cleanups == 0 &&
          setup.message_destroys == 0 && !setup.setup_live && !setup.result_live,
          "callback setup failure violated adapter/result ownership");
    trace_is(setup, {Step::Engine, Step::Ready, Step::Channel,
        Step::Callback, Step::SetupCleanup});

    Effects logging;
    logging.status = 2;
    logging.throw_log = true;
    bool log_failed{};
    try { (void)fc::invoke_voice_call(logging); }
    catch (const std::runtime_error&) { log_failed = true; }
    check(log_failed && logging.result_cleanups == 1 && logging.message_destroys == 0 &&
          !logging.result_live && !logging.message_live,
          "logging exception did not clean the live callback result");
    trace_is(logging, {Step::Engine, Step::Ready, Step::Channel, Step::Callback,
        Step::SetupCleanup, Step::Log, Step::ResultCleanup});
}

} // namespace

int main() {
    try {
        guards();
        statuses_and_projection();
        errors_and_overflow();
        exception_ownership();
        std::cout << "voice call source-owned sequencing checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "voice call test failed: " << error.what() << '\n';
        return 1;
    }
}
