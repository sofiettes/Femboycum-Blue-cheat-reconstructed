#pragma once
#include "fc/voice_transport_x86.hpp"

#if FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED
#include "fc/lua_events.hpp"
#include <memory>

namespace fc {

// Explicit opt-in factory: install_event_candidate(state, &backend) binds it.
// Keep the backend at a stable address until the installed Lua state is closed.
// The binding values are copied; every pointed-to engine object, vtable, routine
// and logger context remains caller-owned and must outlive backend and Lua state.
// No module loading, address discovery, process access or game bootstrap occurs.
class LuaNativeVoiceBackend final : public LuaVoiceCallBackend {
public:
    explicit LuaNativeVoiceBackend(NativeVoiceBindings bindings) noexcept : bindings_(bindings) {}
    ~LuaNativeVoiceBackend() override = default;
    LuaNativeVoiceBackend(const LuaNativeVoiceBackend&) = delete;
    LuaNativeVoiceBackend& operator=(const LuaNativeVoiceBackend&) = delete;
    LuaNativeVoiceBackend(LuaNativeVoiceBackend&&) = delete;
    LuaNativeVoiceBackend& operator=(LuaNativeVoiceBackend&&) = delete;

    // Each active/nested call has independent channel and aligned message state.
    // Allocation and NativeVoiceTransport binding-validation failures propagate
    // through the existing protected factory boundary before a callback result.
    std::unique_ptr<VoiceCallTransport> create_session() override {
        return std::make_unique<NativeVoiceTransport>(bindings_);
    }

private:
    const NativeVoiceBindings bindings_;
};

} // namespace fc
#endif
