#include "fc/lua_events.hpp"
#include "fc/lua_bit_writer_candidate.hpp"
extern "C" {
#include "lauxlib.h"
}
#include <bit>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>

namespace fc {
namespace {
constexpr char metatable_name[] = "fc.candidate.Event";
constexpr std::uint64_t max_entry = (std::uint64_t{1} << 53) - 1;
char map_registry_key;
char voice_backend_registry_key;
constexpr char voice_context_metatable[] = "fc.candidate.VoiceCallContext";
constexpr std::uint32_t voice_context_magic = 0x56433230u;
// Exact UTF-8 global name read by the native protected-function constructor.
constexpr char voice_error_handler_key[] = "sol.\xF0\x9F\x94\xA9";
struct Name { std::uint32_t hash; std::uint32_t length; };
struct VoiceSetupFailure {};

struct VoiceLuaContext {
    std::uint32_t magic{voice_context_magic};
    ResearchBitWriter20* writer{};
    std::uint32_t status{};
    bool active{};
    bool callback_completed{};
};
static_assert(std::is_trivially_destructible_v<VoiceLuaContext>);

// Allocating Lua calls run before C++ owners exist or inside a protected Lua
// boundary. A Lua nonlocal exit must never skip a live C++ owner.
Name* event_name(lua_State* state) {
    auto* name = static_cast<Name*>(luaL_checkudata(state, 1, metatable_name));
    const auto bytes = lua_objlen(state, 1);
    if (bytes < sizeof(Name) || name->length > bytes - sizeof(Name))
        luaL_error(state, "invalid candidate Event storage");
    return name;
}

int vector_for(lua_State* state, std::uint32_t hash, bool create) {
    lua_pushnumber(state, static_cast<lua_Number>(hash));
    lua_rawget(state, lua_upvalueindex(1));
    if (lua_isnil(state, -1) && create) {
        lua_pop(state, 1);
        lua_newtable(state);
        lua_pushnumber(state, static_cast<lua_Number>(hash));
        lua_pushvalue(state, -2);
        lua_rawset(state, lua_upvalueindex(1));
    }
    return lua_gettop(state);
}

void function_argument(lua_State* state) {
    if (lua_type(state, 2) != LUA_TFUNCTION)
        luaL_error(state, "bad argument #1 (function expected)");
}

// Entry [1] owns the function, [2] marks active registration, [3] is its ID. Snapshots
// retain entries, while a remove/re-add makes a distinct entry for next call.
int find_function(lua_State* state, int vector, int count) {
    for (int index = 1; index <= count; ++index) {
        lua_rawgeti(state, vector, index);
        lua_rawgeti(state, -1, 1);
        const bool equal = lua_rawequal(state, -1, 2) != 0;
        lua_pop(state, 2);
        if (equal) return index;
    }
    return 0;
}

int callback_count(lua_State* state, int vector) {
    const auto count = lua_objlen(state, vector);
    if (count >= static_cast<std::size_t>(std::numeric_limits<int>::max()))
        luaL_error(state, "candidate Event callback capacity exceeded");
    return static_cast<int>(count);
}

void erase_function(lua_State* state, int vector, int index, int count) {
    lua_rawgeti(state, vector, index);
    lua_pushboolean(state, 0);
    lua_rawseti(state, -2, 2);
    lua_pop(state, 1);
    for (int current = index; current < count; ++current) {
        lua_rawgeti(state, vector, current + 1);
        lua_rawseti(state, vector, current);
    }
    lua_pushnil(state);
    lua_rawseti(state, vector, count);
}

int edit(lua_State* state, int mode) {
    const auto* name = event_name(state);
    function_argument(state);
    const int vector = vector_for(state, name->hash, mode != 0);
    if (lua_isnil(state, vector)) return 0;
    const int count = callback_count(state, vector);
    const int index = find_function(state, vector, count);
    if (index != 0) {
        if (mode != 1) erase_function(state, vector, index, count);
    } else if (mode != 0) {
        lua_getfield(state, lua_upvalueindex(1), "next_entry");
        const auto token = static_cast<std::uint64_t>(lua_tonumber(state, -1));
        lua_pop(state, 1);
        if (token > max_entry) return luaL_error(state, "candidate Event registration IDs exhausted");
        // Reserve the ID before publishing an entry; failed allocation leaves a gap.
        lua_pushnumber(state, static_cast<lua_Number>(token + 1));
        lua_setfield(state, lua_upvalueindex(1), "next_entry");
        lua_createtable(state, 3, 0);
        lua_pushvalue(state, 2);
        lua_rawseti(state, -2, 1);
        lua_pushboolean(state, 1);
        lua_rawseti(state, -2, 2);
        lua_pushnumber(state, static_cast<lua_Number>(token));
        lua_rawseti(state, -2, 3);
        lua_rawseti(state, vector, count + 1);
    }
    return 0;
}
int set(lua_State* state) { return edit(state, 1); }
int unset(lua_State* state) { return edit(state, 0); }

int callable(lua_State* state) {
    const auto* name = event_name(state);
    const int arguments = lua_gettop(state);
    if (arguments == 1) {
        const int vector = vector_for(state, name->hash, false);
        lua_pushinteger(state, lua_isnil(state, vector) ? 0 : callback_count(state, vector));
        return 1;
    }
    if (arguments == 2) return edit(state, 2);
    if (arguments == 3) {
        if (lua_type(state, 3) != LUA_TBOOLEAN)
            return luaL_error(state, "candidate Event explicit toggle requires a boolean");
        return edit(state, lua_toboolean(state, 3) ? 1 : 0);
    }
    return luaL_error(state, "unsupported candidate Event callable argument count");
}

bool manual_skip(std::uint32_t hash) noexcept {
    constexpr std::uint32_t hashes[] = {
        0x987aff41u, 0x9c62a07fu, 0xb1db03abu, 0xd3793758u, 0xd7e8e984u,
        0xdc09e123u, 0xfc460361u, 0x03b7c8c4u, 0x087391cau, 0x16422f92u,
        0x192ccfe5u, 0x1a0e622eu, 0x1bf01450u, 0x2b687d4au, 0x2ecdb4b7u,
        0x3647f691u, 0x76c9fe3bu
    };
    for (const auto value : hashes) if (hash == value) return true;
    return false;
}

int voice_handler_trampoline(lua_State* state) noexcept {
    // lua_getfield preserves a globals-table __index effect. This runs inside a
    // protected call after the engine/channel gates, before callback capture.
    lua_getfield(state, LUA_GLOBALSINDEX, voice_error_handler_key);
    return 1;
}

int voice_callback_trampoline(lua_State* state) noexcept {
    auto* context = static_cast<VoiceLuaContext*>(
        luaL_checkudata(state, lua_upvalueindex(1), voice_context_metatable));
    if (lua_objlen(state, lua_upvalueindex(1)) != sizeof(VoiceLuaContext) ||
        context->magic != voice_context_magic || !context->active || !context->writer)
        return luaL_error(state, "inactive candidate voice callback");
    if (!lua_checkstack(state, 8))
        return luaL_error(state, "candidate voice callback stack exhausted");
    lua_pushvalue(state, lua_upvalueindex(2));
    const int writer = lua_gettop(state); // A strong root through callback and GC.
    if (!activate_borrowed_bit_writer_candidate(state, writer, *context->writer))
        return luaL_error(state, "candidate voice writer is unavailable");
    // Arguments were copied only after the per-invocation handler lookup:
    // [1] callback, [2] handler (nil selects the no-handler path).
    lua_pushvalue(state, 1);
    lua_pushvalue(state, writer);
    const int error_handler = lua_isnil(state, 2) ? 0 : 2;
    context->status = static_cast<std::uint32_t>(
        lua_pcall(state, 1, LUA_MULTRET, error_handler));
    context->callback_completed = true;
    // Keep all callback returns (or its error object) until the send/result cleanup.
    return lua_gettop(state) - writer;
}

class LuaVoiceEffects final : public VoiceCallEffects {
public:
    LuaVoiceEffects(lua_State* state, VoiceCallTransport& transport,
                    VoiceLuaContext& context, int writer, int closure,
                    int lookup, int callback, int setup_error, int top) noexcept
        : state_(state), transport_(transport), context_(context),
          writer_(writer), closure_(closure), lookup_(lookup), callback_(callback),
          setup_error_(setup_error), top_(top) {}
    bool engine_present() override { return transport_.engine_present(); }
    bool engine_ready() override { return transport_.engine_ready(); }
    bool acquire_channel() override { return transport_.acquire_channel(); }
    std::uint32_t invoke_callback(ResearchBitWriter20& writer) override {
        context_.writer = &writer;
        context_.active = true;
        context_.callback_completed = false;
        // Both closures and the error slot were allocated before C++ owners.
        // Handler lookup can invoke a globals-table metamethod; protect it and
        // preserve native timing rather than capturing it before the gates.
        lua_pushvalue(state_, lookup_);
        if (lua_pcall(state_, 0, 1, 0) != 0) setup_failed();
        const int handler = lua_gettop(state_);
        lua_pushvalue(state_, closure_);
        if (callback_) lua_pushvalue(state_, callback_);
        else lua_pushnil(state_);
        lua_pushvalue(state_, handler);
        const int status = lua_pcall(state_, 2, LUA_MULTRET, 0);
        if (status != 0) setup_failed();
        lua_remove(state_, handler);
        context_.active = false;
        context_.writer = nullptr;
        return context_.status;
    }
    void log_callback_error(std::uint32_t status) override {
        transport_.log_callback_error(status);
    }
    void cleanup_callback_result() noexcept override {
        // The native writer is stack-backed through message handling. End the
        // candidate lease here, immediately before the controller's writer dies.
        retire_borrowed_bit_writer_candidate(state_, writer_);
        lua_settop(state_, top_);
    }
    void construct_message(const ResearchVoiceMessage20& value) noexcept override {
        transport_.construct_message(value);
    }
    void send_message(bool reliable, bool voice) noexcept override {
        transport_.send_message(reliable, voice);
    }
    void destroy_message() noexcept override { transport_.destroy_message(); }
private:
    [[noreturn]] void setup_failed() {
        // Keep the Lua error object rooted until the session owner has gone.
        // Throw a trivial C++ marker; only voice_call raises the Lua error.
        lua_replace(state_, setup_error_);
        context_.active = false;
        context_.writer = nullptr;
        throw VoiceSetupFailure{};
    }
    lua_State* state_;
    VoiceCallTransport& transport_;
    VoiceLuaContext& context_;
    int writer_;
    int closure_;
    int lookup_;
    int callback_;
    int setup_error_;
    int top_;
};

int voice_call(lua_State* state) {
    const int original_top = lua_gettop(state);
    lua_pushlightuserdata(state, &voice_backend_registry_key);
    lua_rawget(state, LUA_REGISTRYINDEX);
    auto* backend = static_cast<LuaVoiceCallBackend*>(lua_touserdata(state, -1));
    lua_pop(state, 1);
    if (!backend)
        return luaL_error(state, "special native Event call path is not reconstructed without a voice backend");
    if (!lua_checkstack(state, 16))
        return luaL_error(state, "candidate voice call stack exhausted");

    // Allocate all bridge userdata/closures before creating C++ session owners.
    // Actual handler lookup and callback capture remain after the native gates.
    lua_pushnil(state);
    const int setup_error = lua_gettop(state);
    prepare_borrowed_bit_writer_candidate(state);
    const int writer = lua_gettop(state);
    void* context_storage = lua_newuserdata(state, sizeof(VoiceLuaContext));
    auto* context = new (context_storage) VoiceLuaContext{};
    luaL_getmetatable(state, voice_context_metatable);
    lua_setmetatable(state, -2);
    lua_pushvalue(state, writer);
    lua_pushcclosure(state, &voice_callback_trampoline, 2);
    const int closure = lua_gettop(state);
    lua_pushcfunction(state, &voice_handler_trampoline);
    const int lookup = lua_gettop(state);
    const char* failure = nullptr;
    bool setup_failed = false;
    {
        try {
            auto session = backend->create_session();
            if (!session) failure = "candidate voice backend returned no session";
            else {
                LuaVoiceEffects effects{state, *session, *context, writer, closure,
                    lookup, original_top >= 2 ? 2 : 0, setup_error, lookup};
                (void)invoke_voice_call(effects);
            }
        } catch (const VoiceSetupFailure&) { setup_failed = true; }
          catch (...) { failure = "candidate voice adapter failed"; }
    }
    context->active = false;
    context->writer = nullptr;
    retire_borrowed_bit_writer_candidate(state, writer);
    if (setup_failed) {
        lua_pushvalue(state, setup_error);
        lua_replace(state, original_top + 1);
        lua_settop(state, original_top + 1);
        return lua_error(state);
    }
    lua_settop(state, original_top);
    if (failure) return luaL_error(state, "%s", failure);
    return 0;
}

int call(lua_State* state) {
    const auto* name = event_name(state);
    const int arguments = lua_gettop(state);
    if (manual_skip(name->hash)) return 0;
    if (name->hash == 0xdb78e17fu)
        return voice_call(state);
    const int vector = vector_for(state, name->hash, false);
    if (lua_isnil(state, vector)) return 0;
    const int count = callback_count(state, vector);
    lua_createtable(state, count, 0);
    const int snapshot = lua_gettop(state);
    for (int index = 1; index <= count; ++index) {
        lua_rawgeti(state, vector, index);
        lua_rawseti(state, snapshot, index);
    }
    for (int index = 1; index <= count; ++index) {
        lua_rawgeti(state, snapshot, index);
        const int entry = lua_gettop(state);
        lua_rawgeti(state, entry, 2);
        const bool active = lua_toboolean(state, -1) != 0;
        lua_pop(state, 1);
        if (active) {
            if (!lua_checkstack(state, arguments + 2))
                return luaL_error(state, "candidate Event argument stack exhausted");
            lua_rawgeti(state, entry, 1);
            for (int argument = 2; argument <= arguments; ++argument)
                lua_pushvalue(state, argument);
            if (lua_pcall(state, arguments - 1, 0, 0) != 0) return lua_error(state);
        }
        lua_pop(state, 1);
    }
    return 0;
}

int lookup(lua_State* state) {
    const int receiver_type = lua_type(state, 1);
    if (receiver_type != LUA_TTABLE && receiver_type != LUA_TUSERDATA)
        return luaL_error(state, "value is not a table or a userdata that can behave like one");
    if (lua_type(state, 2) != LUA_TSTRING)
        return luaL_error(state, "candidate Event lookup requires a string key");
    std::size_t length{};
    const char* bytes = lua_tolstring(state, 2, &length);
    if (length > std::numeric_limits<std::size_t>::max() - sizeof(Name) ||
        length > std::numeric_limits<std::uint32_t>::max())
        return luaL_error(state, "candidate Event name exceeds capacity");
    auto* name = static_cast<Name*>(lua_newuserdata(state, sizeof(Name) + length));
    name->hash = 0x1505u;
    name->length = static_cast<std::uint32_t>(length);
    std::memcpy(name + 1, bytes, length);
    for (std::size_t index = 0; index < length; ++index) {
        const auto byte = static_cast<std::uint8_t>(bytes[index]);
        const auto signed_byte = std::bit_cast<std::int8_t>(byte);
        name->hash = name->hash * 33u + static_cast<std::uint32_t>(static_cast<std::int32_t>(signed_byte));
    }
    luaL_getmetatable(state, metatable_name);
    lua_setmetatable(state, -2);
    return 1;
}

void method(lua_State* state, int map, const char* name, lua_CFunction function) {
    lua_pushvalue(state, map);
    lua_pushcclosure(state, function, 1);
    lua_setfield(state, -2, name);
}
}

void install_event_candidate(lua_State* state, LuaVoiceCallBackend* voice_backend) noexcept {
    const int top = lua_gettop(state);
    luaL_newmetatable(state, voice_context_metatable);
    lua_pop(state, 1);
    lua_pushlightuserdata(state, &voice_backend_registry_key);
    if (voice_backend) lua_pushlightuserdata(state, voice_backend);
    else lua_pushnil(state);
    lua_rawset(state, LUA_REGISTRYINDEX);
    lua_newtable(state);
    const int map = lua_gettop(state);
    lua_pushnumber(state, 1);
    lua_setfield(state, map, "next_entry");
    lua_pushlightuserdata(state, &map_registry_key);
    lua_pushvalue(state, map);
    lua_rawset(state, LUA_REGISTRYINDEX);
    luaL_newmetatable(state, metatable_name);
    const int metatable = lua_gettop(state);
    lua_newtable(state);
    method(state, map, "set", &set);
    method(state, map, "unset", &unset);
    method(state, map, "call", &call);
    lua_setfield(state, metatable, "__index");
    method(state, map, "__call", &callable);
    lua_newtable(state);
    lua_newtable(state);
    lua_pushcfunction(state, &lookup);
    lua_setfield(state, -2, "__index");
    lua_setmetatable(state, -2);
    lua_setglobal(state, "events");
    lua_settop(state, top);
}

std::uint64_t event_candidate_checkpoint(lua_State* state) noexcept {
    lua_pushlightuserdata(state, &map_registry_key);
    lua_rawget(state, LUA_REGISTRYINDEX);
    lua_getfield(state, -1, "next_entry");
    const auto token = static_cast<std::uint64_t>(lua_tonumber(state, -1));
    lua_pop(state, 2);
    return token;
}

void rollback_event_candidate(lua_State* state, std::uint64_t first_new) noexcept {
    lua_pushlightuserdata(state, &map_registry_key);
    lua_rawget(state, LUA_REGISTRYINDEX);
    const int map = lua_gettop(state);
    lua_pushnil(state);
    while (lua_next(state, map) != 0) {
        if (lua_istable(state, -1)) {
            const int vector = lua_gettop(state);
            int count = callback_count(state, vector);
            for (int index = count; index > 0; --index) {
                lua_rawgeti(state, vector, index);
                lua_rawgeti(state, -1, 3);
                const auto token = static_cast<std::uint64_t>(lua_tonumber(state, -1));
                lua_pop(state, 2);
                if (token >= first_new) erase_function(state, vector, index, count--);
            }
        }
        lua_pop(state, 1);
    }
    lua_pop(state, 1);
}
}
