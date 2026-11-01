#include "fc/voice_transport_x86.hpp"
#if !FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED
#error This ABI fixture requires Windows and Microsoft x86.
#endif

#include <array>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
unsigned checks{};
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
    ++checks;
}

template<class To, class From> To pointer_bits(From from) noexcept {
    static_assert(sizeof(To) == sizeof(From));
    To result{};
    std::memcpy(&result, &from, sizeof(result));
    return result;
}
template<class T> T read(const std::uint8_t* bytes) noexcept {
    T value{}; std::memcpy(&value, bytes, sizeof(value)); return value;
}
template<class T> void write(std::uint8_t* bytes, T value) noexcept {
    std::memcpy(bytes, &value, sizeof(value));
}

void abi_ready(); void abi_channel(); void abi_ctor(); void abi_send(); void abi_dtor();
struct Fixture;
struct FakeChannel {
    const std::uintptr_t* table{};
    Fixture* owner{};
    std::array<std::uint8_t, 256> spare{};
};
struct FakeEngine {
    const std::uintptr_t* table{};
    Fixture* owner{};
    FakeChannel* next_channel{};
    bool ready{true};
    std::array<std::uint8_t, 256> spare{};
};
enum class Step { Present, Ready, Channel, Callback, Log, Construct, Send, Destroy, Cleanup };
constexpr fc::ResearchVoiceMessage20 word_message{
    0xDDEEFF0099AABBCCull, -128, 0x11223344u, 0x55667788u};
struct Fixture {
    std::array<std::uintptr_t, 79> engine_table{};
    std::array<std::uintptr_t, 41> channel_table{};
    FakeEngine engine;
    FakeChannel channel;
    fc::ResearchVoiceMessage20 expected{word_message};
    std::array<std::uint8_t, 128> after_ctor{};
    std::array<std::uint8_t, 128> after_send{};
    std::array<Step, 64> trace{};
    std::size_t trace_count{};
    void* message_address{};
    bool bad{};
    bool aligned{true};
    bool zeroed{true};
    bool result_live{};
    bool throw_log{};
    unsigned ctor_calls{}, send_calls{}, dtor_calls{}, cleanup_calls{};
    std::uint32_t reliable{}, voice{}, logged_status{};
    std::uint32_t send_return{};
    Fixture() {
        engine_table[0x68 / 4] = pointer_bits<std::uintptr_t>(&abi_ready);
        engine_table[0x138 / 4] = pointer_bits<std::uintptr_t>(&abi_channel);
        channel_table[0xA0 / 4] = pointer_bits<std::uintptr_t>(&abi_send);
        engine.table = engine_table.data(); engine.owner = this; engine.next_channel = &channel;
        channel.table = channel_table.data(); channel.owner = this;
    }
    void record(Step step) noexcept {
        if (trace_count < trace.size()) trace[trace_count++] = step;
        else bad = true;
    }
};
Fixture* active{};
struct Active {
    Fixture* previous;
    explicit Active(Fixture& fixture) noexcept : previous(active) { active = &fixture; }
    ~Active() noexcept { active = previous; }
};

std::uint32_t __cdecl ready_helper(void* self) noexcept {
    auto& engine = *static_cast<FakeEngine*>(self);
    engine.owner->record(Step::Ready);
    if (self != &engine.owner->engine) engine.owner->bad = true;
    // High EAX bits deliberately stay nonzero for the false result. Only AL is bool.
    return 0xA5A50000u | static_cast<std::uint32_t>(engine.ready);
}
void* __cdecl channel_helper(void* self) noexcept {
    auto& engine = *static_cast<FakeEngine*>(self);
    engine.owner->record(Step::Channel);
    if (self != &engine.owner->engine) engine.owner->bad = true;
    return engine.next_channel;
}
void __cdecl ctor_helper(void* message) noexcept {
    auto& f = *active;
    f.record(Step::Construct); ++f.ctor_calls; f.message_address = message;
    f.aligned = f.aligned && (reinterpret_cast<std::uintptr_t>(message) % 16 == 0);
    auto* bytes = static_cast<std::uint8_t*>(message);
    for (std::size_t i = 0; i < 128; ++i) if (bytes[i] != 0) f.zeroed = false;
    if (!f.zeroed) { f.bad = true; return; }
    // Authored sentinels cover the caller capacity, not the recovered class size.
    std::memset(bytes, 0xA5, 128);
    write(bytes + 8, reinterpret_cast<std::uintptr_t>(&f));
    write<std::uint32_t>(bytes + 0x20, 1); // Constructor default must be overwritten.
    bytes[0x34] = 0x81;                  // Preserve unrelated hasbits.
    std::memcpy(f.after_ctor.data(), bytes, 128);
}
std::uint32_t __cdecl send_helper(void* self, void* message,
                                  std::uint32_t reliable, std::uint32_t voice) noexcept {
    auto& channel = *static_cast<FakeChannel*>(self);
    auto& f = *channel.owner;
    f.record(Step::Send); ++f.send_calls; f.reliable = reliable; f.voice = voice;
    const auto* bytes = static_cast<const std::uint8_t*>(message);
    if (self != &f.channel || message != f.message_address ||
        read<std::uintptr_t>(bytes + 8) != reinterpret_cast<std::uintptr_t>(&f)) f.bad = true;
    if (read<std::uint64_t>(bytes + 0x18) != f.expected.xuid ||
        read<std::uint32_t>(bytes + 0x20) != 0 ||
        read<std::int32_t>(bytes + 0x24) != f.expected.sequence_bytes ||
        read<std::uint32_t>(bytes + 0x28) != f.expected.section_number ||
        read<std::uint32_t>(bytes + 0x2C) != f.expected.uncompressed_sample_offset ||
        bytes[0x34] != 0xBF) f.bad = true;
    for (std::size_t i = 0; i < 128; ++i) {
        if ((i >= 0x18 && i < 0x30) || i == 0x34) continue;
        if (bytes[i] != f.after_ctor[i]) f.bad = true;
    }
    std::memcpy(f.after_send.data(), bytes, 128);
    return f.send_return;
}
void __cdecl dtor_helper(void* message) noexcept {
    auto& f = *active;
    f.record(Step::Destroy); ++f.dtor_calls;
    if (message != f.message_address ||
        read<std::uintptr_t>(static_cast<const std::uint8_t*>(message) + 8) !=
            reinterpret_cast<std::uintptr_t>(&f)) f.bad = true;
}

// These authored thunks expose the exact physical x86 call shape. The adapter
// never calls an original core, game module, loader or process in this fixture.
__declspec(naked) void abi_ready() {
    __asm {
        push ecx
        call ready_helper
        add esp, 4
        ret
    }
}
__declspec(naked) void abi_channel() {
    __asm {
        push ecx
        call channel_helper
        add esp, 4
        ret
    }
}
__declspec(naked) void abi_ctor() {
    __asm {
        push ecx
        call ctor_helper
        add esp, 4
        ret
    }
}
__declspec(naked) void abi_dtor() {
    __asm {
        push ecx
        call dtor_helper
        add esp, 4
        ret
    }
}
__declspec(naked) void abi_send() {
    __asm {
        mov eax, esp
        push dword ptr [eax + 12]
        push dword ptr [eax + 8]
        push dword ptr [eax + 4]
        push ecx
        call send_helper
        add esp, 16
        ret 12
    }
}
void __cdecl status_logger(void* context, std::uint32_t status) {
    auto& f = *static_cast<Fixture*>(context);
    f.record(Step::Log); f.logged_status = status;
    if (!f.result_live) f.bad = true;
    if (f.throw_log) throw std::runtime_error("authored logger failure");
}
fc::NativeVoiceBindings bindings(Fixture& f) {
    return {&f.engine, pointer_bits<fc::NativeVoiceMessageRoutine>(&abi_ctor),
        pointer_bits<fc::NativeVoiceMessageRoutine>(&abi_dtor), status_logger, &f};
}

enum class Payload { Words, Partial, Overflow };
struct Effects final : fc::VoiceCallEffects {
    Fixture& fixture;
    fc::NativeVoiceTransport& native;
    std::uint32_t status{};
    Payload payload{Payload::Words};
    Effects* nested{};
    bool nested_sent{};
    Effects(Fixture& f, fc::NativeVoiceTransport& n) : fixture(f), native(n) {}
    bool engine_present() override { fixture.record(Step::Present); return native.engine_present(); }
    bool engine_ready() override { return native.engine_ready(); }
    bool acquire_channel() override { return native.acquire_channel(); }
    std::uint32_t invoke_callback(fc::ResearchBitWriter20& writer) override {
        fixture.record(Step::Callback); fixture.result_live = true;
        if (nested) {
            fixture.engine.next_channel = &nested->fixture.channel;
            Active select(nested->fixture);
            nested_sent = fc::invoke_voice_call(*nested).outcome == fc::VoiceCallOutcome::SendAttempted;
        }
        if (payload == Payload::Partial) writer.write_bits(5, 3);
        else {
            for (auto word : {0x11223344u, 0xFFFFFF80u, 0x55667788u, 0x99AABBCCu, 0xDDEEFF00u})
                writer.write_bits(word, 32);
            if (payload == Payload::Overflow) writer.write_coord(0.0f);
        }
        return status;
    }
    void cleanup_callback_result() noexcept override {
        fixture.record(Step::Cleanup); ++fixture.cleanup_calls;
        if (!fixture.result_live) fixture.bad = true;
        fixture.result_live = false;
    }
    void log_callback_error(std::uint32_t value) override { native.log_callback_error(value); }
    void construct_message(const fc::ResearchVoiceMessage20& message) noexcept override { native.construct_message(message); }
    void send_message(bool reliable, bool voice) noexcept override { native.send_message(reliable, voice); }
    void destroy_message() noexcept override { native.destroy_message(); }
};
void trace_is(const Fixture& f, std::initializer_list<Step> expected) {
    check(f.trace_count == expected.size(), "ABI call trace length differs");
    std::size_t i{}; for (auto step : expected) check(f.trace[i++] == step, "ABI call trace order differs");
    check(!f.bad, "ABI receiver, fields or sentinel invariant failed");
}

void guards_and_validation() {
    fc::NativeVoiceTransport missing({}); Fixture f; Effects absent(f, missing);
    check(fc::invoke_voice_call(absent).outcome == fc::VoiceCallOutcome::MissingEngine,
          "empty bindings did not take missing-engine guard");
    trace_is(f, {Step::Present});
    Fixture unready; unready.engine.ready = false;
    fc::NativeVoiceTransport waiting(bindings(unready)); Effects wait_effects(unready, waiting);
    check(fc::invoke_voice_call(wait_effects).outcome == fc::VoiceCallOutcome::EngineNotReady,
          "false AL with poisoned high EAX bypassed readiness guard");
    trace_is(unready, {Step::Present, Step::Ready});
    Fixture no_channel; no_channel.engine.next_channel = nullptr;
    fc::NativeVoiceTransport disconnected(bindings(no_channel)); Effects disconnected_effects(no_channel, disconnected);
    check(fc::invoke_voice_call(disconnected_effects).outcome == fc::VoiceCallOutcome::MissingChannel,
          "null channel EAX bypassed channel guard");
    trace_is(no_channel, {Step::Present, Step::Ready, Step::Channel});
    for (unsigned invalid = 0; invalid < 3; ++invalid) {
        Fixture candidate; auto b = bindings(candidate);
        if (invalid == 0) b.ctor = nullptr;
        else if (invalid == 1) b.dtor = nullptr;
        else b.status_logger = nullptr;
        bool rejected{}; try { fc::NativeVoiceTransport bad(b); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected && candidate.trace_count == 0, "incomplete present-engine bindings were accepted");
    }
}
void controller_routes() {
    for (auto status : {0u, 1u, 2u, std::numeric_limits<std::uint32_t>::max()}) {
        Fixture f; f.send_return = status & 1u ? 0u : 0xFFFFFFFFu;
        fc::NativeVoiceTransport native(bindings(f)); Effects effects(f, native); effects.status = status;
        Active select(f); const auto result = fc::invoke_voice_call(effects);
        check(result.outcome == fc::VoiceCallOutcome::SendAttempted && result.callback_status == status,
              "native send return register changed controller outcome");
        check(f.aligned && f.zeroed && f.ctor_calls == 1 && f.send_calls == 1 && f.dtor_calls == 1 &&
              f.cleanup_calls == 1 && !f.result_live, "native message storage or lifetime differs");
        check((f.reliable & 0xFFu) == 0 && (f.voice & 0xFFu) == 0, "native false/false stack flags differ");
        if (status >= 2) {
            check(f.logged_status == status, "logger/context did not receive unsigned status");
            trace_is(f, {Step::Present, Step::Ready, Step::Channel, Step::Callback, Step::Log,
                Step::Construct, Step::Send, Step::Destroy, Step::Cleanup});
        } else trace_is(f, {Step::Present, Step::Ready, Step::Channel, Step::Callback,
                Step::Construct, Step::Send, Step::Destroy, Step::Cleanup});
    }
    Fixture partial; partial.expected = {0, 0, 5, 0};
    fc::NativeVoiceTransport partial_native(bindings(partial)); Effects partial_effects(partial, partial_native);
    partial_effects.payload = Payload::Partial; partial_effects.status = 2;
    { Active select(partial); check(fc::invoke_voice_call(partial_effects).outcome == fc::VoiceCallOutcome::SendAttempted,
                                  "partial callback error prevented send attempt"); }
    check(!partial.bad && partial.logged_status == 2, "partial payload projection differs");
    Fixture overflow; fc::NativeVoiceTransport overflow_native(bindings(overflow)); Effects overflow_effects(overflow, overflow_native);
    overflow_effects.payload = Payload::Overflow; overflow_effects.status = 2;
    { Active select(overflow); check(fc::invoke_voice_call(overflow_effects).outcome == fc::VoiceCallOutcome::Overflow,
                                   "writer overflow did not stop native construction"); }
    trace_is(overflow, {Step::Present, Step::Ready, Step::Channel, Step::Callback, Step::Log, Step::Cleanup});
    check(overflow.ctor_calls == 0 && overflow.dtor_calls == 0, "overflow constructed or destroyed native message");
}
void stack_flags_reuse_and_nested() {
    Fixture f; Active select(f); fc::NativeVoiceTransport native(bindings(f));
    check(native.engine_ready() && native.acquire_channel(), "direct native guard setup failed");
    for (unsigned i = 0; i < 2; ++i) {
        native.construct_message(f.expected);
        for (auto flags : {std::array<bool, 2>{true, false}, std::array<bool, 2>{false, true}}) {
            std::uintptr_t before{}, after{};
            __asm mov before, esp
            native.send_message(flags[0], flags[1]);
            __asm mov after, esp
            check(before == after, "native send did not restore stack after callee RET12");
            // The pinned callee reads only each low byte; MSVC does not define
            // the upper bytes of a bool argument. The thunk verifies four-byte slots.
            check((f.reliable & 0xFFu) == static_cast<std::uint32_t>(flags[0]) &&
                  (f.voice & 0xFFu) == static_cast<std::uint32_t>(flags[1]), "message/bool/bool stack order differs");
        }
        native.destroy_message();
    }
    check(f.zeroed && f.aligned && !f.bad && f.ctor_calls == 2 && f.dtor_calls == 2,
          "serial message reuse failed to zero full aligned caller capacity");

    Fixture outer, inner; inner.expected = {0, 0, 5, 0};
    auto outer_bindings = bindings(outer); auto inner_bindings = bindings(inner);
    inner_bindings.engine = &outer.engine; // Same engine can return a different nested channel.
    fc::NativeVoiceTransport outer_native(outer_bindings), inner_native(inner_bindings);
    Effects outer_effects(outer, outer_native), inner_effects(inner, inner_native);
    inner_effects.payload = Payload::Partial; outer_effects.nested = &inner_effects;
    { Active nested_select(outer); check(fc::invoke_voice_call(outer_effects).outcome == fc::VoiceCallOutcome::SendAttempted,
                                        "outer nested session failed"); }
    check(outer_effects.nested_sent && outer.send_calls == 1 && inner.send_calls == 1 &&
          outer.dtor_calls == 1 && inner.dtor_calls == 1 && outer.message_address != inner.message_address &&
          !outer.bad && !inner.bad, "nested sessions shared channel/message state");
}
void logger_exception() {
    Fixture f; f.throw_log = true; fc::NativeVoiceTransport native(bindings(f)); Effects effects(f, native); effects.status = 2;
    bool failed{};
    try { Active select(f); (void)fc::invoke_voice_call(effects); }
    catch (const std::runtime_error&) { failed = true; }
    check(failed && f.cleanup_calls == 1 && f.ctor_calls == 0 && f.dtor_calls == 0 && !f.result_live,
          "logger failure fabricated message cleanup or lost callback-result cleanup");
    trace_is(f, {Step::Present, Step::Ready, Step::Channel, Step::Callback, Step::Log, Step::Cleanup});
}
} // namespace
int main() {
    try {
        static_assert(sizeof(void*) == 4);
        guards_and_validation(); controller_routes(); stack_flags_reuse_and_nested(); logger_exception();
        std::cout << "native voice x86 authored ABI checks: " << checks << '\n'; return 0;
    } catch (const std::exception& error) {
        std::cerr << "native voice x86 ABI test failed: " << error.what() << '\n'; return 1;
    }
}
