#include "fc/voice_transport_x86.hpp"

#if FC_NATIVE_VOICE_TRANSPORT_X86_SUPPORTED
#include <cstring>
#include <exception>
#include <stdexcept>

namespace fc {
namespace {

static_assert(sizeof(void*) == 4);
using ReadyQuery = bool (__thiscall *)(void* receiver);
using ChannelQuery = void* (__thiscall *)(void* receiver);
// The caller does not consume the send routine's return register.
using ChannelSend = void (__thiscall *)(void* receiver, void* message,
                                       bool force_reliable, bool voice);

template<class Function>
Function entry_at(void* object, std::size_t byte_offset) noexcept {
    static_assert(sizeof(Function) == sizeof(void*));
    if (!object) return nullptr;
    const std::uint8_t* table{};
    std::memcpy(&table, object, sizeof(table));
    if (!table) return nullptr;
    Function entry{};
    std::memcpy(&entry, table + byte_offset, sizeof(entry));
    return entry;
}

template<class Value>
void store(std::uint8_t* destination, const Value& value) noexcept {
    std::memcpy(destination, &value, sizeof(value));
}

} // namespace

NativeVoiceTransport::NativeVoiceTransport(NativeVoiceBindings bindings)
    : bindings_(bindings) {
    if (!bindings_.engine) return;
    if (!bindings_.ctor || !bindings_.dtor || !bindings_.status_logger)
        throw std::invalid_argument("present native voice engine requires ctor, dtor and logger bindings");
    if (!entry_at<ReadyQuery>(bindings_.engine, ready_query_offset) ||
        !entry_at<ChannelQuery>(bindings_.engine, channel_query_offset))
        throw std::invalid_argument("native voice engine query entries are missing");
}

bool NativeVoiceTransport::engine_present() { return bindings_.engine != nullptr; }

bool NativeVoiceTransport::engine_ready() {
    if (!bindings_.engine) return false;
    const auto query = entry_at<ReadyQuery>(bindings_.engine, ready_query_offset);
    if (!query) throw std::invalid_argument("native voice ready query entry is missing");
    return query(bindings_.engine);
}

bool NativeVoiceTransport::acquire_channel() {
    channel_ = nullptr;
    if (!bindings_.engine) return false;
    const auto query = entry_at<ChannelQuery>(bindings_.engine, channel_query_offset);
    if (!query) throw std::invalid_argument("native voice channel query entry is missing");
    channel_ = query(bindings_.engine);
    if (!channel_) return false;
    if (!entry_at<ChannelSend>(channel_, channel_send_offset))
        throw std::invalid_argument("native voice channel send entry is missing");
    return true;
}

void NativeVoiceTransport::log_callback_error(std::uint32_t status) {
    if (!bindings_.status_logger)
        throw std::logic_error("native voice status logger is not bound");
    bindings_.status_logger(bindings_.logger_context, status);
}

void NativeVoiceTransport::construct_message(const ResearchVoiceMessage20& message) noexcept {
    if (message_live_ || !channel_ || !bindings_.ctor || !bindings_.dtor)
        std::terminate();
    message_.fill(0);
    bindings_.ctor(message_.data());
    message_[0x34] = static_cast<std::uint8_t>(message_[0x34] | 0x3Eu);
    store(message_.data() + 0x18, message.xuid);
    const std::uint32_t format = 0;
    store(message_.data() + 0x20, format);
    store(message_.data() + 0x24, message.sequence_bytes);
    store(message_.data() + 0x28, message.section_number);
    store(message_.data() + 0x2C, message.uncompressed_sample_offset);
    message_live_ = true;
}

void NativeVoiceTransport::send_message(bool force_reliable, bool voice) noexcept {
    if (!message_live_ || !channel_) std::terminate();
    const auto send = entry_at<ChannelSend>(channel_, channel_send_offset);
    if (!send) std::terminate();
    send(channel_, message_.data(), force_reliable, voice);
}

void NativeVoiceTransport::destroy_message() noexcept {
    if (!message_live_ || !bindings_.dtor) std::terminate();
    bindings_.dtor(message_.data());
    message_live_ = false;
}

} // namespace fc
#endif
