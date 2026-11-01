#pragma once

#include "fc/bit_writer.hpp"
#include "fc/voice_message.hpp"

#include <cstdint>

namespace fc {

enum class VoiceCallOutcome {
    MissingEngine,
    EngineNotReady,
    MissingChannel,
    Overflow,
    SendAttempted,
};

struct VoiceCallResult {
    VoiceCallOutcome outcome{VoiceCallOutcome::MissingEngine};
    bool callback_invoked{};
    std::uint32_t callback_status{};
};

// Authored adapter boundary for the selected October 22 call sequence. This
// interface supplies no game pointer, engine vtable, Lua userdata, or transport
// implementation. The adapter owns its channel/message state and outlives a call.
class VoiceCallEffects {
public:
    virtual ~VoiceCallEffects() = default;

    // Preserve the observed gate order: engine pointer, its +0x68 boolean query,
    // then its +0x138 channel query. The native interface ABI is not modeled here.
    virtual bool engine_present() = 0;
    virtual bool engine_ready() = 0;
    virtual bool acquire_channel() = 0;

    // Borrow the zeroed writer for this invocation only; never retain its address.
    // An adapter using Lua must contain Lua nonlocal exits in a protected boundary
    // and return callback errors as unsigned status values. It owns callback-setup
    // references and releases them before returning. A C++ setup exception is
    // supported only before a callback result exists; the adapter cleans that
    // setup itself. Every normal return transfers one result-cleanup obligation
    // to invoke_voice_call(), including an error status.
    virtual std::uint32_t invoke_callback(ResearchBitWriter20& writer) = 0;
    virtual void log_callback_error(std::uint32_t status) = 0;
    virtual void cleanup_callback_result() noexcept = 0;

    // Narrow normal-return domain: construction, send and destruction must not
    // throw. Each active call needs its own adapter session state. The native
    // unwind map has no message-destructor
    // action, so this interface does not promise message cleanup on a C++ throw.
    // The adapter owns any message representation derived from these value fields.
    virtual void construct_message(const ResearchVoiceMessage20& message) noexcept = 0;
    virtual void send_message(bool force_reliable, bool voice) noexcept = 0;
    virtual void destroy_message() noexcept = 0;
};

// Status >= 2 logs and continues; only the writer's overflow flag drops the send.
// SendAttempted records the adapter call; the native send return value is ignored.
// C++ gate/setup/logging exceptions propagate under the ownership rules above.
VoiceCallResult invoke_voice_call(VoiceCallEffects& effects);

} // namespace fc
