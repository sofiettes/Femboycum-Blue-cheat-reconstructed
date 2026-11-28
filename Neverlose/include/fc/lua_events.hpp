#pragma once
extern "C" {
#include "lua.h"
}
#include <cstdint>
#include <memory>
#include "fc/voice_call.hpp"
namespace fc {
// A session isolates channel/message state for one active call, including nested
// Lua calls. The non-owning factory binding must outlive the installed Lua state.
// Factory/transport operations must not perform unprotected Lua nonlocal exits.
class LuaVoiceCallBackend {
public:
    virtual ~LuaVoiceCallBackend() = default;
    virtual std::unique_ptr<VoiceCallTransport> create_session() = 0;
};
// Call only within a protected Lua boundary. Installs a bounded reconstructed
// Event namespace in the optional candidate, not a complete historical Lua API.
void install_event_candidate(lua_State* state, LuaVoiceCallBackend* voice_backend = nullptr) noexcept;
// Protected-call-only lifecycle helpers. Rollback removes new registrations,
// preserving earlier successful cancellations and other script side effects.
std::uint64_t event_candidate_checkpoint(lua_State* state) noexcept;
void rollback_event_candidate(lua_State* state, std::uint64_t first_new) noexcept;
}
