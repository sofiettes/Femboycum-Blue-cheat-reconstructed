#include "fc/bit_writer.hpp"
#include "fc/lua_bit_writer_candidate.hpp"
#include "fc/lua_events.hpp"

extern "C" {
#include "lauxlib.h"
#include "lualib.h"
}

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
unsigned checks{};
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
    ++checks;
}

struct Chunk { const char* bytes; std::size_t size; };
int run_chunk(lua_State* state) noexcept {
    const auto* chunk = static_cast<Chunk*>(lua_touserdata(state, 1));
    if (luaL_loadbuffer(state, chunk->bytes, chunk->size, "=voice_candidate_test") != 0)
        return lua_error(state);
    lua_call(state, 0, 0);
    return 0;
}
void run(lua_State* state, const char* source) {
    const int top = lua_gettop(state);
    Chunk chunk{source, std::strlen(source)};
    const int status = lua_cpcall(state, &run_chunk, &chunk);
    if (status != 0) {
        const std::string detail = lua_type(state, -1) == LUA_TSTRING ?
            lua_tostring(state, -1) : "non-string Lua error";
        lua_settop(state, top);
        throw std::runtime_error(detail);
    }
    lua_settop(state, top);
}
int initialize(lua_State* state) noexcept {
    auto* backend = static_cast<fc::LuaVoiceCallBackend*>(lua_touserdata(state, 1));
    luaL_openlibs(state);
    lua_newtable(state);
    lua_setglobal(state, "fc_research");
    fc::install_bit_writer_candidate(state);
    fc::install_event_candidate(state, backend);
    return 0;
}
class State final {
public:
    lua_State* value{};
    explicit State(fc::LuaVoiceCallBackend* backend = nullptr) : value(luaL_newstate()) {
        if (!value) throw std::bad_alloc();
        if (lua_cpcall(value, &initialize, backend) != 0) {
            lua_close(value);
            value = nullptr;
            throw std::runtime_error("standalone Lua candidate initialization failed");
        }
        lua_settop(value, 0);
    }
    ~State() { if (value) lua_close(value); }
    State(const State&) = delete;
    State& operator=(const State&) = delete;
};

struct Probe { bool first{}; bool second{}; bool writer_active{}; bool handler_alive{}; };
int probe_returns(lua_State* state) noexcept {
    auto* probe = static_cast<Probe*>(lua_touserdata(state, 1));
    lua_gc(state, LUA_GCCOLLECT, 0);
    lua_gc(state, LUA_GCCOLLECT, 0);
    lua_getglobal(state, "voice_return_weak");
    if (lua_istable(state, -1)) {
        lua_rawgeti(state, -1, 1);
        probe->first = !lua_isnil(state, -1);
        lua_pop(state, 1);
        lua_rawgeti(state, -1, 2);
        probe->second = !lua_isnil(state, -1);
        lua_pop(state, 1);
    }
    lua_pop(state, 1);
    lua_getglobal(state, "voice_handler_weak");
    if (lua_istable(state, -1)) {
        lua_rawgeti(state, -1, 1);
        probe->handler_alive = !lua_isnil(state, -1);
        lua_pop(state, 1);
    }
    lua_pop(state, 1);
    lua_getglobal(state, "voice_retained_writer");
    if (lua_type(state, -1) == LUA_TUSERDATA) {
        lua_getfield(state, -1, "snapshot");
        lua_pushvalue(state, -2);
        const int status = lua_pcall(state, 1, 0, 0);
        probe->writer_active = status == 0;
        if (status != 0) lua_pop(state, 1);
    }
    lua_pop(state, 1);
    return 0;
}

enum class Failure { None, Factory, Engine, Ready, Channel, Log };
int channel_hook(lua_State* state) noexcept {
    lua_getglobal(state, "voice_channel_hook");
    lua_call(state, 0, 0);
    return 0;
}
struct Observation {
    unsigned engine_queries{};
    unsigned ready_queries{};
    unsigned channel_queries{};
    unsigned logs{};
    std::uint32_t status{};
    unsigned constructed{};
    unsigned sends{};
    unsigned destroyed{};
    unsigned session_destroyed{};
    bool message_live{};
    bool bad_lifetime{};
    bool reliable{true};
    bool voice{true};
    fc::ResearchVoiceMessage20 message{};
    std::array<Probe, 3> probes{};
    std::array<int, 3> probe_status{};
    Probe log_probe{};
    int log_probe_status{};
};
class Factory;
class Session final : public fc::VoiceCallTransport {
    Factory& factory_;
    Observation& observation_;
    bool engine_;
    bool ready_;
    bool channel_;
    bool probe_;
    bool probe_writer_;
    Failure failure_;
    void probe(unsigned index) noexcept;
public:
    Session(Factory&, Observation&);
    ~Session() override;
    bool engine_present() override;
    bool engine_ready() override;
    bool acquire_channel() override;
    void log_callback_error(std::uint32_t) override;
    void construct_message(const fc::ResearchVoiceMessage20&) noexcept override;
    void send_message(bool, bool) noexcept override;
    void destroy_message() noexcept override;
};
class Factory final : public fc::LuaVoiceCallBackend {
public:
    lua_State* state{};
    bool engine{true};
    bool ready{true};
    bool channel{true};
    bool observe_returns{};
    bool observe_writer{};
    bool run_channel_hook{};
    Failure failure{Failure::None};
    unsigned live_sessions{};
    std::deque<Observation> observations;
    std::unique_ptr<fc::VoiceCallTransport> create_session() override {
        if (failure == Failure::Factory)
            throw std::runtime_error("authored session factory failure");
        observations.emplace_back();
        return std::make_unique<Session>(*this, observations.back());
    }
};
Session::Session(Factory& factory, Observation& observation)
    : factory_(factory), observation_(observation), engine_(factory.engine),
      ready_(factory.ready), channel_(factory.channel), probe_(factory.observe_returns),
      probe_writer_(factory.observe_writer),
      failure_(factory.failure) { ++factory_.live_sessions; }
Session::~Session() {
    if (observation_.message_live) observation_.bad_lifetime = true;
    ++observation_.session_destroyed;
    --factory_.live_sessions;
}
bool Session::engine_present() {
    ++observation_.engine_queries;
    if (failure_ == Failure::Engine) throw std::runtime_error("authored engine query failure");
    return engine_;
}
bool Session::engine_ready() {
    ++observation_.ready_queries;
    if (failure_ == Failure::Ready) throw std::runtime_error("authored ready query failure");
    return ready_;
}
bool Session::acquire_channel() {
    ++observation_.channel_queries;
    if (failure_ == Failure::Channel) throw std::runtime_error("authored channel query failure");
    if (factory_.run_channel_hook && lua_cpcall(factory_.state, &channel_hook, nullptr) != 0)
        throw std::runtime_error("authored channel hook failed");
    return channel_;
}
void Session::log_callback_error(std::uint32_t status) {
    ++observation_.logs;
    observation_.status = status;
    if (failure_ == Failure::Log) throw std::runtime_error("authored log failure");
    if (probe_writer_)
        observation_.log_probe_status = lua_cpcall(
            factory_.state, &probe_returns, &observation_.log_probe);
}
void Session::probe(unsigned index) noexcept {
    if (probe_ || probe_writer_)
        observation_.probe_status[index] = lua_cpcall(
            factory_.state, &probe_returns, &observation_.probes[index]);
}
void Session::construct_message(const fc::ResearchVoiceMessage20& message) noexcept {
    if (observation_.message_live) observation_.bad_lifetime = true;
    ++observation_.constructed;
    observation_.message_live = true;
    observation_.message = message;
    probe(0);
}
void Session::send_message(bool reliable, bool voice) noexcept {
    if (!observation_.message_live) observation_.bad_lifetime = true;
    ++observation_.sends;
    observation_.reliable = reliable;
    observation_.voice = voice;
    probe(1);
}
void Session::destroy_message() noexcept {
    if (!observation_.message_live) observation_.bad_lifetime = true;
    probe(2);
    ++observation_.destroyed;
    observation_.message_live = false;
}
void normal_session(const Factory& factory, const Observation& observation) {
    check(factory.live_sessions == 0 && observation.session_destroyed == 1,
          "session owner survived a completed Lua call");
    check(!observation.bad_lifetime && !observation.message_live,
          "message lifetime order differs");
}

struct AllocationControl {
    lua_Alloc original{};
    void* userdata{};
    std::size_t budget{};
    unsigned failures{};
};
void* bounded_allocator(void* userdata, void* pointer, std::size_t old_size,
                        std::size_t new_size) noexcept {
    auto* control = static_cast<AllocationControl*>(userdata);
    if (new_size && (!pointer || new_size > old_size)) {
        if (control->budget == 0) { ++control->failures; return nullptr; }
        --control->budget;
    }
    return control->original(control->userdata, pointer, old_size, new_size);
}
struct BorrowContext {
    fc::ResearchBitWriter20* writer{};
    AllocationControl allocator{};
    bool first{};
    bool second{};
};
int prepare_direct(lua_State* state) noexcept {
    fc::prepare_borrowed_bit_writer_candidate(state);
    lua_setglobal(state, "direct_writer");
    return 0;
}
int push_direct(lua_State* state) noexcept {
    auto* context = static_cast<BorrowContext*>(lua_touserdata(state, 1));
    fc::push_borrowed_bit_writer_candidate(state, *context->writer);
    lua_setglobal(state, "direct_writer");
    return 0;
}
int activate_direct(lua_State* state) noexcept {
    auto* context = static_cast<BorrowContext*>(lua_touserdata(state, 1));
    lua_getglobal(state, "direct_writer");
    lua_setallocf(state, &bounded_allocator, &context->allocator);
    context->first = fc::activate_borrowed_bit_writer_candidate(state, -1, *context->writer);
    context->second = fc::activate_borrowed_bit_writer_candidate(state, -1, *context->writer);
    return 0;
}
int retire_direct(lua_State* state) noexcept {
    auto* context = static_cast<BorrowContext*>(lua_touserdata(state, 1));
    lua_getglobal(state, "direct_writer");
    lua_setallocf(state, &bounded_allocator, &context->allocator);
    fc::retire_borrowed_bit_writer_candidate(state, -1);
    fc::retire_borrowed_bit_writer_candidate(state, -1);
    context->first = fc::activate_borrowed_bit_writer_candidate(state, -1, *context->writer);
    return 0;
}
void nonallocating_operation(lua_State* state, BorrowContext& context, lua_CFunction operation) {
    context.allocator.original = lua_getallocf(state, &context.allocator.userdata);
    context.allocator.budget = 0;
    context.allocator.failures = 0;
    const int status = lua_cpcall(state, operation, &context);
    // Restore even if an unexpected Lua nonlocal exit bypassed the trampoline.
    lua_setallocf(state, context.allocator.original, context.allocator.userdata);
    check(status == 0 && context.allocator.failures == 0,
          "activate/retire attempted Lua allocation or raised an error");
}
void borrowed_api() {
    State lua;
    fc::ResearchBitWriter20 writer;
    BorrowContext context{&writer};
    check(lua_cpcall(lua.value, &prepare_direct, nullptr) == 0, "prepare borrowed writer failed");
    run(lua.value, "assert(not pcall(function() direct_writer:snapshot() end))");
    nonallocating_operation(lua.value, context, &activate_direct);
    check(context.first && !context.second, "fresh/active borrowed activation state differs");
    run(lua.value, R"lua(
        direct_writer:write_bits(5,3)
        assert(direct_writer:snapshot().data:byte(1) == 5)
        assert(#fc_research.voice_message_body(direct_writer) >= 17)
        local forged = newproxy(true)
        debug.setmetatable(forged, debug.getmetatable(direct_writer))
        assert(not pcall(function() forged:snapshot() end))
        debug.getmetatable(forged).__gc(forged)
        owned_writer = fc_research.new_bit_writer20()
        owned_writer:write_bits(1,1)
    )lua");
    check(writer.snapshot().bit_cursor == 3 && writer.snapshot().data[0] == 5,
          "borrowed Lua writes did not update the supplied writer");
    nonallocating_operation(lua.value, context, &retire_direct);
    check(!context.first, "retired writer reactivated");
    run(lua.value, R"lua(
        for _,action in ipairs({
            function() direct_writer:write_bits(1,1) end,
            function() direct_writer:write_coord(0) end,
            function() direct_writer:crypt("x") end,
            function() direct_writer:is_overflowed() end,
            function() direct_writer:snapshot() end,
            function() fc_research.voice_message_body(direct_writer) end,
            function() fc_research.voice_message_frame(direct_writer) end
        }) do assert(not pcall(action)) end
        owned_writer:write_bits(1,1)
        assert(owned_writer:snapshot().bit_cursor == 2)
    )lua");
    check(lua_cpcall(lua.value, &push_direct, &context) == 0, "push borrowed convenience failed");
    run(lua.value, R"lua(
        local mt = debug.getmetatable(direct_writer)
        mt.__gc(direct_writer); mt.__gc(direct_writer)
        assert(not pcall(function() direct_writer:snapshot() end))
    )lua");
    nonallocating_operation(lua.value, context, &retire_direct);
    check(!context.first, "manually finalized borrow reactivated");
    writer.write_bits(1,1);
    check(writer.snapshot().bit_cursor == 4 && writer.snapshot().data[0] == 13,
          "borrowed __gc destroyed the caller-owned writer");
}

void normal_and_error_calls() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    factory.observe_writer = true;
    run(lua.value, R"lua(
        registered_voice_callback_ran = false
        events.voice_message:set(function() registered_voice_callback_ran = true end)
        events.voice_message:call(function(w)
            voice_retained_writer = w
            collectgarbage("collect"); collectgarbage("collect")
            w:write_bits(0x11223344,32); w:write_bits(0xffffff80,32)
            w:write_bits(0x55667788,32); w:write_bits(0x99aabbcc,32)
            w:write_bits(0xddeeff00,32)
        end)
        assert(not registered_voice_callback_ran)
        assert(not pcall(function() voice_retained_writer:snapshot() end))
    )lua");
    check(factory.observations.size() == 1, "normal voice call did not create one session");
    const auto& first = factory.observations[0];
    check(first.message == fc::ResearchVoiceMessage20{
        0xDDEEFF0099AABBCCull,-128,0x11223344u,0x55667788u}, "Lua writer payload projection differs");
    check(first.sends == 1 && first.destroyed == 1 && first.logs == 0 &&
          !first.reliable && !first.voice, "normal send flags/counts differ");
    check(first.probe_status[1] == 0 && first.probes[1].writer_active,
          "borrowed writer expired before the normal send effect");
    normal_session(factory, first);

    run(lua.value, R"lua(
        assert(pcall(function()
            events.voice_message:call(function(w)
                voice_retained_writer = w
                w:write_bits(5,3)
                error("authored partial callback failure")
            end)
        end))
        assert(not pcall(function() voice_retained_writer:write_bits(1,1) end))
        events.voice_message:call(123)
        events.voice_message:call(setmetatable({}, {__call=function(_,w) w:write_bits(6,3) end}))
    )lua");
    const auto& partial = factory.observations[1];
    check(partial.logs == 1 && partial.status >= 2 && partial.sends == 1 &&
          partial.message == fc::ResearchVoiceMessage20{0,0,5,0},
          "Lua callback error did not log and submit partial bytes");
    check(partial.log_probe_status == 0 && partial.log_probe.writer_active &&
          partial.probe_status[1] == 0 && partial.probes[1].writer_active,
          "borrowed writer expired before error logging or partial-data send");
    const auto& nonfunction = factory.observations[2];
    check(nonfunction.logs == 1 && nonfunction.status >= 2 && nonfunction.sends == 1 &&
          nonfunction.message == fc::ResearchVoiceMessage20{},
          "nonfunction callback was not protected and submitted as zero bytes");
    check(factory.observations[3].logs == 0 && factory.observations[3].message.section_number == 6,
          "Lua-callable value was rejected by a function-only type check");
    for (const auto& observation : factory.observations) normal_session(factory, observation);

    run(lua.value, R"lua(
        for _,fail in ipairs({false,true}) do
            events.voice_message:call(function(w)
                for i=1,5 do w:write_bits(0xffffffff,32) end
                w:write_coord(0)
                if fail then error("overflow plus callback error") end
            end)
        end
        events.voice_message:call(function(w)
            w:write_bits(7,3)
            local mt = debug.getmetatable(w)
            mt.__gc(w); mt.__gc(w)
            assert(not pcall(function() w:snapshot() end))
        end)
    )lua");
    for (std::size_t index = 4; index < 6; ++index) {
        const auto& dropped = factory.observations[index];
        check(dropped.constructed == 0 && dropped.sends == 0 && dropped.destroyed == 0,
              "overflow reached native message effects");
        check(dropped.logs == (index == 5 ? 1u : 0u), "error/overflow logging order differs");
        normal_session(factory, dropped);
    }
    check(factory.observations[6].sends == 1 && factory.observations[6].message.section_number == 7,
          "manual borrowed __gc destroyed the callback's supplied writer");
}

void guards_and_nesting() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    for (unsigned gate = 0; gate < 3; ++gate) {
        factory.engine = gate != 0; factory.ready = gate != 1; factory.channel = gate != 2;
        run(lua.value, R"lua(
            guarded_callback_ran = false
            events.voice_message:call(function() guarded_callback_ran = true end)
            assert(not guarded_callback_ran)
        )lua");
        const auto& observation = factory.observations.back();
        check(observation.engine_queries == 1 && observation.ready_queries == (gate > 0 ? 1u : 0u) &&
              observation.channel_queries == (gate > 1 ? 1u : 0u) && observation.sends == 0,
              "native guard order or early callback suppression differs");
        normal_session(factory, observation);
    }
    factory.engine = factory.ready = factory.channel = true;
    run(lua.value, R"lua(
        events.voice_message:call(function(outer)
            outer:write_bits(1,1)
            events.voice_message:call(function(inner) inner:write_bits(6,3) end)
            assert(outer:snapshot().bit_cursor == 1)
            outer:write_bits(1,1)
        end)
    )lua");
    check(factory.observations.size() == 5 && factory.observations[3].message.section_number == 3 &&
          factory.observations[4].message.section_number == 6,
          "nested voice calls did not keep independent writer/session state");
    normal_session(factory, factory.observations[3]);
    normal_session(factory, factory.observations[4]);
    State unsupported;
    run(unsupported.value, R"lua(
        local ran = false
        assert(not pcall(function() events.voice_message:call(function() ran = true end) end))
        assert(not ran)
    )lua");
}

void returned_values_lifetime() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    factory.observe_returns = true;
    run(lua.value, R"lua(
        voice_return_weak = setmetatable({}, {__mode="v"})
        voice_return_finalized = 0
        events.voice_message:call(function(w)
            voice_retained_writer = w
            local a,b = newproxy(true),newproxy(true)
            debug.getmetatable(a).__gc = function() voice_return_finalized = voice_return_finalized+1 end
            debug.getmetatable(b).__gc = function() voice_return_finalized = voice_return_finalized+1 end
            voice_return_weak[1],voice_return_weak[2] = a,b
            saved_voice_trampoline = debug.getinfo(2,"f").func
            return nil,a,nil,b,w
        end)
        assert(type(saved_voice_trampoline) == "function")
        assert(not pcall(saved_voice_trampoline))
        assert(not pcall(function() voice_retained_writer:snapshot() end))
        collectgarbage("collect"); collectgarbage("collect")
        assert(voice_return_weak[1] == nil and voice_return_weak[2] == nil)
        assert(voice_return_finalized == 2)
    )lua");
    const auto& observation = factory.observations.front();
    for (std::size_t index = 0; index < observation.probes.size(); ++index) {
        check(observation.probe_status[index] == 0 && observation.probes[index].first &&
              observation.probes[index].second && observation.probes[index].writer_active,
              "MULTRET values or borrowed writer were retired before message effects completed");
    }
    normal_session(factory, observation);
}

void default_error_handler() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        local first, second, extra = 0, 0, 0
        rawset(_G, key, function(problem)
            first = first + 1
            assert(problem == "callback problem")
            assert(voice_retained_writer:snapshot().bit_cursor == 3)
            voice_retained_writer:write_bits(1, 1)
            return { handled = true }
        end)
        events.voice_message:call(function(w)
            voice_retained_writer = w
            w:write_bits(5, 3)
            rawset(_G, key, function() second = second + 1 end)
            error("callback problem", 0)
        end, function() extra = extra + 1 end)
        assert(first == 1 and second == 0 and extra == 0)
        assert(not pcall(function() voice_retained_writer:snapshot() end))
        rawset(_G, key, nil)
    )lua");
    const auto& handled = factory.observations.back();
    check(handled.status == LUA_ERRRUN && handled.logs == 1 && handled.sends == 1 &&
          handled.message.section_number == 13,
          "captured default handler, writer lifetime or extra-argument handling differs");
    normal_session(factory, handled);

    // Nonnil handlers are passed through without a function-only filter. The
    // native VM's function-tag check also rules out an __call table here.
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        for _,handler in ipairs({false, 42, "not a function", setmetatable({}, {
            __call = function() error("must not invoke handler __call") end
        }), function() error("handler failed") end}) do
            rawset(_G, key, handler)
            events.voice_message:call(function(w)
                w:write_bits(9, 32)
                error("callback failed")
            end)
        end
        rawset(_G, key, nil)
    )lua");
    for (std::size_t index = 1; index < 6; ++index) {
        const auto& observation = factory.observations[index];
        check(observation.status == LUA_ERRERR && observation.logs == 1 &&
              observation.sends == 1 && observation.message.section_number == 9,
              "handler failure did not preserve status 5 and partial send");
        normal_session(factory, observation);
    }

    factory.run_channel_hook = true;
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        local stale, current = 0, 0
        rawset(_G, key, function() stale = stale + 1 end)
        voice_channel_hook = function()
            rawset(_G, key, function() current = current + 1 end)
        end
        events.voice_message:call(function() error("after channel query") end)
        assert(stale == 0 and current == 1)
        rawset(_G, key, nil)
    )lua");
    factory.run_channel_hook = false;
    normal_session(factory, factory.observations.back());

    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        local outer, inner = 0, 0
        rawset(_G, key, function() outer = outer + 1 end)
        events.voice_message:call(function(w)
            w:write_bits(1, 32)
            rawset(_G, key, function() inner = inner + 1 end)
            events.voice_message:call(function(nested)
                nested:write_bits(2, 32)
                error("inner error")
            end)
            error("outer error")
        end)
        assert(outer == 1 and inner == 1)
        rawset(_G, key, nil)
    )lua");
    const auto& outer = factory.observations[7];
    const auto& inner = factory.observations[8];
    check(outer.status == LUA_ERRRUN && inner.status == LUA_ERRRUN &&
          outer.message.section_number == 1 && inner.message.section_number == 2,
          "nested calls did not preserve separate handler snapshots");
    normal_session(factory, outer);
    normal_session(factory, inner);
}

void handler_lookup_gates_and_failure() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        voice_old_global_metatable = getmetatable(_G)
        voice_handler_lookups = 0
        rawset(_G, key, nil)
        setmetatable(_G, { __index = function(_, name)
            if name == key then
                voice_handler_lookups = voice_handler_lookups + 1
                return nil
            end
        end })
    )lua");
    for (unsigned gate = 0; gate < 3; ++gate) {
        factory.engine = gate != 0; factory.ready = gate != 1; factory.channel = gate != 2;
        run(lua.value, R"lua(
            events.voice_message:call(function() error("early gate callback") end)
            assert(voice_handler_lookups == 0)
        )lua");
        normal_session(factory, factory.observations.back());
    }
    factory.engine = factory.ready = factory.channel = true;
    run(lua.value, R"lua(
        events.voice_message:call(function() end)
        assert(voice_handler_lookups == 1)
        local problem = {}
        setmetatable(_G, { __index = function(_, name)
            if name == "sol.\240\159\148\169" then error(problem) end
        end })
        local ok, actual = pcall(function()
            events.voice_message:call(function() error("lookup must abort setup") end)
        end)
        assert(not ok and rawequal(actual, problem))
        setmetatable(_G, voice_old_global_metatable)
    )lua");
    const auto& failed = factory.observations.back();
    check(failed.channel_queries == 1 && failed.logs == 0 && failed.constructed == 0 &&
          failed.sends == 0, "handler lookup failure was treated as a completed callback");
    normal_session(factory, failed);
    run(lua.value, "events.voice_message:call(function(w) w:write_bits(7,3) end)");
    check(factory.observations.back().message.section_number == 7,
          "voice route failed to recover after protected handler lookup failure");
    normal_session(factory, factory.observations.back());
}

void handled_error_lifetime() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    factory.observe_returns = true;
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        voice_return_weak = setmetatable({}, { __mode = "v" })
        voice_handler_weak = setmetatable({}, { __mode = "v" })
        local handler = function(problem)
            assert(problem == "original")
            local transformed = newproxy(true)
            voice_return_weak[1] = transformed
            return transformed, "discarded extra handler return"
        end
        voice_handler_weak[1] = handler
        rawset(_G, key, handler)
        handler = nil
        events.voice_message:call(function(w)
            voice_retained_writer = w
            rawset(_G, key, nil)
            error("original", 0)
        end)
        rawset(_G, key, nil)
        collectgarbage("collect"); collectgarbage("collect")
        assert(voice_return_weak[1] == nil)
    )lua");
    const auto& observation = factory.observations.back();
    for (unsigned index = 0; index < 3; ++index)
        check(observation.probe_status[index] == 0 && observation.probes[index].first &&
              observation.probes[index].writer_active && !observation.probes[index].handler_alive,
              "error result/writer or temporary handler lifetime differs during native message effects");
    normal_session(factory, observation);
}

void backend_exceptions() {
    for (const auto failure : {Failure::Factory,Failure::Engine,Failure::Ready,Failure::Channel,Failure::Log}) {
        Factory factory;
        State lua(&factory);
        factory.state = lua.value;
        factory.failure = failure;
        run(lua.value, R"lua(
            assert(not pcall(function()
                events.voice_message:call(function(w)
                    voice_retained_writer = w
                    w:write_bits(1,1)
                    error("trigger authored log failure")
                end)
            end))
            if voice_retained_writer then
                assert(not pcall(function() voice_retained_writer:snapshot() end))
            end
        )lua");
        check(factory.live_sessions == 0, "C++ backend failure retained an owned session");
        for (const auto& observation : factory.observations) {
            check(observation.sends == 0 && observation.constructed == 0,
                  "backend failure attempted a message after exception");
            normal_session(factory, observation);
        }
    }
}

int invoke_fault_chunk(lua_State* state) noexcept {
    lua_getglobal(state, "voice_fault_chunk");
    lua_call(state, 0, 0);
    return 0;
}
struct Stage { int value{}; };
int read_fault_stage(lua_State* state) noexcept {
    auto* stage = static_cast<Stage*>(lua_touserdata(state, 1));
    lua_getglobal(state, "voice_fault_stage");
    stage->value = static_cast<int>(lua_tointeger(state, -1));
    return 0;
}

void handler_lookup_allocation_failures() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    run(lua.value, R"lua(
        local key = "sol.\240\159\148\169"
        voice_fault_stage = 0
        voice_fault_counter = 0
        setmetatable(_G, { __index = function(_, name)
            if name == key then
                voice_fault_stage = 1
                voice_fault_counter = voice_fault_counter + 1
                local allocation = string.rep("handler lookup allocation", 100)
                    .. tostring(voice_fault_counter)
                local handler = function(problem) return allocation .. tostring(problem) end
                voice_fault_stage = 2
                return handler
            end
        end })
        voice_fault_chunk = function()
            events.voice_message:call(function(w)
                voice_fault_stage = 3
                w:write_bits(7, 3)
            end)
        end
    )lua");
    unsigned lookup_failures{};
    for (std::size_t budget = 0; budget < 64; ++budget) {
        run(lua.value, "voice_fault_stage=0");
        const auto before = factory.observations.size();
        AllocationControl control;
        control.original = lua_getallocf(lua.value, &control.userdata);
        control.budget = budget;
        lua_setallocf(lua.value, &bounded_allocator, &control);
        const int status = lua_cpcall(lua.value, &invoke_fault_chunk, nullptr);
        lua_setallocf(lua.value, control.original, control.userdata);
        lua_settop(lua.value, 0);
        check(factory.live_sessions == 0, "handler lookup allocation failure bypassed session cleanup");
        Stage stage;
        check(lua_cpcall(lua.value, &read_fault_stage, &stage) == 0,
              "handler lookup fault stage inspection failed");
        lua_settop(lua.value, 0);
        if (control.failures && stage.value == 1) {
            ++lookup_failures;
            check(status != 0 && factory.observations.size() == before + 1,
                  "handler lookup allocation failure did not abort the prepared session");
            const auto& observation = factory.observations.back();
            check(observation.logs == 0 && observation.sends == 0 && observation.constructed == 0,
                  "handler lookup allocation failure was logged or sent as a callback error");
        }
        run(lua.value, "voice_fault_chunk(); assert(voice_fault_stage == 3)");
        check(factory.observations.back().message.section_number == 7,
              "voice call did not recover after handler lookup allocation failure");
    }
    check(lookup_failures != 0, "allocation sweep did not reach a protected handler lookup failure");
    for (const auto& observation : factory.observations) normal_session(factory, observation);
}

void allocation_failures() {
    Factory factory;
    State lua(&factory);
    factory.state = lua.value;
    run(lua.value, R"lua(
        voice_fault_counter = 0
        voice_fault_chunk = function()
            events.voice_message:call(function(w)
                voice_fault_stage = 1
                voice_retained_writer = w
                voice_fault_counter = voice_fault_counter+1
                local allocated = string.rep("new callback allocation ",100)..tostring(voice_fault_counter)
                w:write_bits(#allocated,16)
                voice_fault_stage = 2
                return newproxy(true),allocated
            end)
        end
    )lua");
    unsigned reached_failures{};
    unsigned callback_failures{};
    for (std::size_t budget = 0; budget < 80; ++budget) {
        run(lua.value, "voice_fault_stage=0; voice_retained_writer=nil");
        AllocationControl control;
        control.original = lua_getallocf(lua.value, &control.userdata);
        control.budget = budget;
        lua_setallocf(lua.value, &bounded_allocator, &control);
        (void)lua_cpcall(lua.value, &invoke_fault_chunk, nullptr);
        lua_setallocf(lua.value, control.original, control.userdata);
        lua_settop(lua.value, 0);
        check(factory.live_sessions == 0, "allocation failure bypassed C++ session cleanup");
        Stage stage;
        check(lua_cpcall(lua.value, &read_fault_stage, &stage) == 0, "fault stage inspection failed");
        lua_settop(lua.value, 0);
        if (control.failures) {
            ++reached_failures;
            if (stage.value == 1) ++callback_failures;
        }
        run(lua.value, R"lua(
            if voice_retained_writer then
                assert(not pcall(function() voice_retained_writer:snapshot() end))
            end
            voice_fault_chunk()
            assert(voice_fault_stage == 2)
            assert(not pcall(function() voice_retained_writer:snapshot() end))
        )lua");
        check(factory.live_sessions == 0, "normal call failed to recover after allocation failure");
    }
    check(reached_failures != 0 && callback_failures != 0,
          "allocation sweep did not reach callback/preparation failure boundaries");
    for (const auto& observation : factory.observations) normal_session(factory, observation);
}
} // namespace

int main() {
    try {
        borrowed_api();
        normal_and_error_calls();
        guards_and_nesting();
        returned_values_lifetime();
        default_error_handler();
        handler_lookup_gates_and_failure();
        handled_error_lifetime();
        handler_lookup_allocation_failures();
        backend_exceptions();
        allocation_failures();
        std::cout << "standalone Lua voice-call candidate checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Lua voice-call candidate test failed: " << error.what() << '\n';
        return 1;
    }
}
