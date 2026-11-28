#pragma once

// This adapter expresses one Microsoft x86 ABI; unsupported targets expose only
// the feature macro and do not acquire a native implementation accidentally.
#if defined(_WIN32) && defined(_MSC_VER) && defined(_M_IX86)
#define FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED 1

#include "fc/voice_call.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace fc {

using NativeVoiceMessageRoutine = void (__thiscall *)(void* message);
using NativeVoiceStatusLogger = void (__cdecl *)(void* context, std::uint32_t status);

struct NativeVoiceBindings {
    void* engine{};
    NativeVoiceMessageRoutine ctor{};
    NativeVoiceMessageRoutine dtor{};
    NativeVoiceStatusLogger status_logger{};
    void* logger_context{};
};

// One session per active call. The caller must establish the exact module/ABI
// identity and keep every supplied object, vtable and routine alive and valid.
// Null checks here do not authenticate arbitrary addresses. Nothing is loaded,
// discovered, injected or owned on behalf of the engine.
#pragma warning(push)
#pragma warning(disable: 4324) // Intentional padding for the aligned caller buffer.
class NativeVoiceTransport final : public VoiceCallTransport {
public:
    static constexpr std::size_t message_capacity = 128;
    static constexpr std::size_t message_alignment = 16;
    static constexpr std::size_t ready_query_offset = 0x68;
    static constexpr std::size_t channel_query_offset = 0x138;
    static constexpr std::size_t channel_send_offset = 0xA0;

    // A present engine requires nonnull ctor, dtor and logger bindings. The
    // engine/query entries must be valid; a missing engine permits empty bindings.
    explicit NativeVoiceTransport(NativeVoiceBindings bindings);
    ~NativeVoiceTransport() override = default;
    NativeVoiceTransport(const NativeVoiceTransport&) = delete;
    NativeVoiceTransport& operator=(const NativeVoiceTransport&) = delete;
    NativeVoiceTransport(NativeVoiceTransport&&) = delete;
    NativeVoiceTransport& operator=(NativeVoiceTransport&&) = delete;

    bool engine_present() override;
    bool engine_ready() override;
    bool acquire_channel() override;
    void log_callback_error(std::uint32_t status) override;

    // Follow invoke_voice_call's successful-guard, normal-return protocol.
    // These engine routines must return normally; unsupported C++ exceptions
    // cross noexcept and terminate. There is deliberately no engine-object RAII.
    // 128 bytes is the zeroed caller capacity, not a recovered C++ sizeof.
    void construct_message(const ResearchVoiceMessage20& message) noexcept override;
    void send_message(bool force_reliable, bool voice) noexcept override;
    void destroy_message() noexcept override;

private:
    NativeVoiceBindings bindings_;
    void* channel_{};
    bool message_live_{};
    alignas(message_alignment) std::array<std::uint8_t, message_capacity> message_{};
};
#pragma warning(pop)

} // namespace fc
#else
#define FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED 0
#endif
