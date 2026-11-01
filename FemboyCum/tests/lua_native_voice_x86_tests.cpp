#include "fc/lua_native_voice_x86.hpp"
#if !FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED
#error This integration fixture requires Windows and Microsoft x86.
#endif
#include "fc/lua_bit_writer_candidate.hpp"
extern "C" {
#include "lauxlib.h"
#include "lualib.h"
}
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {
unsigned checks{};
void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
    ++checks;
}
template<class To, class From> To pointer_bits(From from) noexcept {
    static_assert(sizeof(To) == sizeof(From));
    To result{}; std::memcpy(&result, &from, sizeof(result)); return result;
}
template<class T> T read(const std::uint8_t* bytes) noexcept {
    T result{}; std::memcpy(&result, bytes, sizeof(result)); return result;
}
void ready_entry(); void channel_entry(); void ctor_entry(); void send_entry(); void dtor_entry();
struct Fixture;
struct Channel { const std::uintptr_t* table{}; Fixture* owner{}; unsigned id{}; };
struct Engine { const std::uintptr_t* table{}; Fixture* owner{}; Channel* next{}; };
struct Sent {
    std::uintptr_t message{};
    unsigned channel{};
    std::uint64_t xuid{};
    std::int32_t sequence{};
    std::uint32_t section{}, sample{}, format{}, reliable{}, voice{};
    std::uint8_t presence{};
};
struct Fixture {
    std::array<std::uintptr_t, 79> engine_table{};
    std::array<std::uintptr_t, 41> channel_table{};
    Engine engine;
    std::array<Channel, 2> channels;
    std::array<Sent, 8> sent{};
    unsigned ready_calls{}, channel_calls{}, ctor_calls{}, send_calls{}, dtor_calls{}, log_calls{};
    std::uint32_t status{};
    void* current_message{};
    bool bad{};
    Fixture() {
        engine_table[0x68 / 4] = pointer_bits<std::uintptr_t>(&ready_entry);
        engine_table[0x138 / 4] = pointer_bits<std::uintptr_t>(&channel_entry);
        channel_table[0xA0 / 4] = pointer_bits<std::uintptr_t>(&send_entry);
        engine = {engine_table.data(), this, &channels[0]};
        channels[0] = {channel_table.data(), this, 0};
        channels[1] = {channel_table.data(), this, 1};
    }
    void reset() noexcept {
        ready_calls = channel_calls = ctor_calls = send_calls = dtor_calls = log_calls = 0;
        status = 0; current_message = nullptr; bad = false; engine.next = &channels[0]; sent = {};
    }
};
Fixture* active{};
std::uint32_t __cdecl ready_helper(void* receiver) noexcept {
    auto& e = *static_cast<Engine*>(receiver); ++e.owner->ready_calls;
    if (receiver != &e.owner->engine) e.owner->bad = true;
    return 0xA5A50001u;
}
void* __cdecl channel_helper(void* receiver) noexcept {
    auto& e = *static_cast<Engine*>(receiver); ++e.owner->channel_calls;
    if (receiver != &e.owner->engine) e.owner->bad = true;
    return e.next;
}
void __cdecl ctor_helper(void* message) noexcept {
    auto& f = *active; ++f.ctor_calls; f.current_message = message;
    auto* bytes = static_cast<std::uint8_t*>(message);
    if (reinterpret_cast<std::uintptr_t>(message) % 16 != 0) f.bad = true;
    for (std::size_t i = 0; i < 128; ++i) if (bytes[i] != 0) f.bad = true;
    const std::uint32_t default_format = 1;
    std::memcpy(bytes + 0x20, &default_format, sizeof(default_format));
    bytes[0x34] = 0x80;
}
std::uint32_t __cdecl send_helper(void* receiver, void* message,
                                  std::uint32_t reliable, std::uint32_t voice) noexcept {
    auto& ch = *static_cast<Channel*>(receiver); auto& f = *ch.owner;
    if (receiver != &f.channels[ch.id] || message != f.current_message || f.send_calls >= f.sent.size()) {
        f.bad = true; return 0;
    }
    const auto* b = static_cast<const std::uint8_t*>(message);
    f.sent[f.send_calls++] = {reinterpret_cast<std::uintptr_t>(message), ch.id,
        read<std::uint64_t>(b + 0x18), read<std::int32_t>(b + 0x24),
        read<std::uint32_t>(b + 0x28), read<std::uint32_t>(b + 0x2C),
        read<std::uint32_t>(b + 0x20), reliable & 0xFFu, voice & 0xFFu, b[0x34]};
    return 0; // A false native return must not become a delivery/result claim.
}
void __cdecl dtor_helper(void* message) noexcept {
    ++active->dtor_calls;
    if (message != active->current_message) active->bad = true;
}
__declspec(naked) void ready_entry() {
    __asm { push ecx
        call ready_helper
        add esp, 4
        ret }
}
__declspec(naked) void channel_entry() {
    __asm { push ecx
        call channel_helper
        add esp, 4
        ret }
}
__declspec(naked) void ctor_entry() {
    __asm { push ecx
        call ctor_helper
        add esp, 4
        ret }
}
__declspec(naked) void dtor_entry() {
    __asm { push ecx
        call dtor_helper
        add esp, 4
        ret }
}
__declspec(naked) void send_entry() {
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
void __cdecl logger(void* context, std::uint32_t status) {
    auto& f = *static_cast<Fixture*>(context); ++f.log_calls; f.status = status;
    if (f.ctor_calls != 0) f.bad = true; // Error logging precedes message construction.
}
fc::NativeVoiceBindings native_bindings(Fixture& f) {
    return {&f.engine, pointer_bits<fc::NativeVoiceMessageRoutine>(&ctor_entry),
        pointer_bits<fc::NativeVoiceMessageRoutine>(&dtor_entry), logger, &f};
}
struct Install { fc::LuaVoiceCallBackend* backend; Fixture* fixture; };
int select_channel(lua_State* state) {
    auto* f = static_cast<Fixture*>(lua_touserdata(state, lua_upvalueindex(1)));
    const auto index = luaL_checkinteger(state, 1);
    if (index < 0 || index > 1) return luaL_error(state, "invalid authored channel index");
    f->engine.next = &f->channels[static_cast<std::size_t>(index)]; return 0;
}
int install(lua_State* state) {
    auto* context = static_cast<Install*>(lua_touserdata(state, 1));
    luaL_openlibs(state);
    lua_newtable(state); lua_setglobal(state, "fc_research");
    fc::install_bit_writer_candidate(state);
    fc::install_event_candidate(state, context->backend);
    lua_pushlightuserdata(state, context->fixture);
    lua_pushcclosure(state, select_channel, 1); lua_setglobal(state, "test_select_channel");
    return 0;
}
struct State {
    lua_State* value{luaL_newstate()};
    ~State() { close(); }
    void close() noexcept { if (value) { lua_close(value); value = nullptr; } }
};
void run(lua_State* state, const char* script) {
    int status = luaL_loadstring(state, script);
    if (!status) status = lua_pcall(state, 0, 0, 0);
    if (status) throw std::runtime_error(lua_tostring(state, -1));
}
void valid_send(const Fixture& f, const Sent& sent) {
    check(!f.bad && sent.message != 0, "native ABI receiver/storage invariant failed");
    check(sent.format == 0 && sent.presence == 0xBE, "constructor defaults or unrelated hasbits changed");
    check(sent.reliable == 0 && sent.voice == 0, "native send bool stack flags differ");
}
void exercise() {
    Fixture fixture; active = &fixture;
    auto input = native_bindings(fixture);
    fc::LuaNativeVoiceBackend backend(input);
    input = {}; // The backend owns an immutable value snapshot, not this variable.
    {
        auto first = backend.create_session(), second = backend.create_session();
        check(first && second && first.get() != second.get(), "factory reused an active session");
        check(first->engine_present() && second->engine_present(), "binding snapshot followed caller mutation");
        check(fixture.ready_calls == 0 && fixture.channel_calls == 0 && fixture.ctor_calls == 0,
              "session creation invoked engine query/message routines");
    }
    State state; check(state.value != nullptr, "Lua state allocation failed");
    Install context{nullptr, &fixture};
    check(lua_cpcall(state.value, install, &context) == 0, "protected component installation failed");
    run(state.value, R"lua(
        local called = false
        assert(not pcall(function() events.voice_message:call(function() called = true end) end))
        assert(not called)
    )lua");
    check(fixture.send_calls == 0, "unbound Event unexpectedly reached native transport");
    context.backend = &backend;
    check(lua_cpcall(state.value, install, &context) == 0, "protected backend installation failed");
    run(state.value, R"lua(
        events.voice_message:call(function(writer)
            saved_writer = writer
            for _, word in ipairs({0x11223344, 0xffffff80, 0x55667788, 0x99aabbcc, 0xddeeff00}) do
                writer:write_bits(word, 32)
            end
        end)
        assert(not pcall(function() saved_writer:snapshot() end))
    )lua");
    check(fixture.send_calls == 1 && fixture.ctor_calls == 1 && fixture.dtor_calls == 1 && fixture.log_calls == 0,
          "Lua callback did not complete one native send sequence");
    const auto& normal = fixture.sent[0]; valid_send(fixture, normal);
    check(normal.channel == 0 && normal.xuid == 0xDDEEFF0099AABBCCull && normal.sequence == -128 &&
          normal.section == 0x11223344u && normal.sample == 0x55667788u,
          "Lua bit writer did not project into native message fields");

    fixture.reset();
    run(state.value, R"lua(
        events.voice_message:call(function(writer)
            saved_writer = writer
            writer:write_bits(5, 3)
            error("authored protected callback failure")
        end)
        assert(not pcall(function() saved_writer:write_bits(1, 1) end))
    )lua");
    check(fixture.log_calls == 1 && fixture.status >= 2 && fixture.send_calls == 1 && fixture.dtor_calls == 1,
          "protected callback error did not log and continue through native transport");
    valid_send(fixture, fixture.sent[0]);
    check(fixture.sent[0].xuid == 0 && fixture.sent[0].sequence == 0 && fixture.sent[0].section == 5 &&
          fixture.sent[0].sample == 0, "partial Lua callback payload was discarded");

    fixture.reset();
    run(state.value, R"lua(
        local key = "sol.\240\159\148\169"
        rawset(_G, key, function()
            saved_writer:write_bits(1, 1)
            error("authored handler failure")
        end)
        events.voice_message:call(function(writer)
            saved_writer = writer
            writer:write_bits(5, 3)
            error("authored callback failure")
        end)
        rawset(_G, key, nil)
        assert(not pcall(function() saved_writer:snapshot() end))
    )lua");
    check(fixture.log_calls == 1 && fixture.status == LUA_ERRERR && fixture.send_calls == 1 &&
          fixture.dtor_calls == 1 && fixture.sent[0].section == 13,
          "default-handler failure did not preserve status 5 and writer edits through native transport");
    valid_send(fixture, fixture.sent[0]);

    fixture.reset();
    run(state.value, R"lua(
        test_select_channel(0)
        events.voice_message:call(function(outer)
            outer_saved = outer
            outer:write_bits(42, 32)
            test_select_channel(1)
            events.voice_message:call(function(inner)
                inner_saved = inner
                inner:write_bits(11, 32)
            end)
            assert(not pcall(function() inner_saved:snapshot() end))
            assert(outer:snapshot().bit_cursor == 32)
        end)
        assert(not pcall(function() outer_saved:snapshot() end))
    )lua");
    check(fixture.send_calls == 2 && fixture.ctor_calls == 2 && fixture.dtor_calls == 2,
          "nested Lua calls did not create two native sessions");
    valid_send(fixture, fixture.sent[0]); valid_send(fixture, fixture.sent[1]);
    check(fixture.sent[0].channel == 1 && fixture.sent[0].section == 11 &&
          fixture.sent[1].channel == 0 && fixture.sent[1].section == 42 &&
          fixture.sent[0].message != fixture.sent[1].message,
          "nested factory sessions shared channel or message storage");
    const auto destroys = fixture.dtor_calls;
    state.close(); // The bound backend and pointed-to fixture objects still exist.
    check(fixture.dtor_calls == destroys, "closing Lua repeated native message destruction");
    active = nullptr;
}
} // namespace
int main() {
    try {
        static_assert(sizeof(void*) == 4);
        exercise();
        std::cout << "Lua native voice x86 integration checks: " << checks << '\n'; return 0;
    } catch (const std::exception& error) {
        std::cerr << "Lua native voice x86 integration test failed: " << error.what() << '\n'; return 1;
    }
}
