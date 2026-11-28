#include "fc/voice_call.hpp"

namespace fc {
namespace {

struct CallbackResultCleanup final {
    VoiceCallEffects& effects;
    ~CallbackResultCleanup() noexcept { effects.cleanup_callback_result(); }
};

} // namespace

VoiceCallResult invoke_voice_call(VoiceCallEffects& effects) {
    if (!effects.engine_present())
        return {VoiceCallOutcome::MissingEngine, false, 0};
    if (!effects.engine_ready())
        return {VoiceCallOutcome::EngineNotReady, false, 0};
    if (!effects.acquire_channel())
        return {VoiceCallOutcome::MissingChannel, false, 0};

    ResearchBitWriter20 writer;
    const std::uint32_t status = effects.invoke_callback(writer);
    CallbackResultCleanup result_cleanup{effects};

    // Native 0x4199F169 uses an unsigned comparison against 2. An error does
    // not discard bytes written before the callback failed.
    if (status >= 2u) effects.log_callback_error(status);

    // Native 0x4199F298 tests the overflow byte, not cursor/capacity equality.
    if (writer.is_overflowed())
        return {VoiceCallOutcome::Overflow, true, status};

    const auto payload = writer.snapshot();
    const auto message = project_voice_message20(payload.data);
    effects.construct_message(message);
    effects.send_message(false, false);
    effects.destroy_message();
    return {VoiceCallOutcome::SendAttempted, true, status};
}

} // namespace fc
