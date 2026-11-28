#pragma once

#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace fc {

// Two observed context fields, not the native context's complete layout.
struct AntiAimVetoState {
    static constexpr std::uint32_t no_pending_stamp = 0xFFFFFFFFu;
    std::uint32_t pending_stamp{no_pending_stamp}; // Native context +0x2B0.
    std::uint8_t stale_marker{};                  // Native context +0x2B4.
};

// Analyst labels for the conditions on the published-byte write. Their wider
// gameplay meanings are unresolved; they do not select the function's result.
enum class AntiAimVetoFlag {
    WriteBlockerA, // Native 0x425009E9.
    WriteBlockerB, // Native 0x425009BC.
    WriteBlockerC, // Native 0x424B1C9C.
    WriteEnabled,  // Native 0x425007F0.
};

class UnsupportedAntiAimVetoPath final : public std::runtime_error {
public:
    UnsupportedAntiAimVetoPath();
};

class AntiAimVetoEffects {
public:
    virtual ~AntiAimVetoEffects() = default;
    virtual std::uint32_t current_stamp() = 0;
    virtual std::uint8_t read_flag(AntiAimVetoFlag flag) = 0;
    // Resolves the published context's +0x2C byte pointer only when needed.
    // This interface does not assign the unproved send-packet interpretation.
    virtual void write_published_byte(std::uint8_t value) = 0;
    // Only used on the stale path, after stale_marker is written. Native
    // mismatch enters opaque indirect control flow, not a clean return.
    virtual bool environment_matches() = 0;
    // Selected native engine call receives exactly the string "drop"; its
    // return is ignored. The caller supplies valid engine/command behavior.
    virtual void command(std::string_view value) = 0;
};

// Selected ordinary flow of 0x41365CF0. No game pointer or engine ABI is supplied.
// A matching stamp returns true whether or not the published byte is written.
// A stale stamp sets the marker, checks the supported environment, submits drop,
// then resets the stamp only after normal command return. Effects may throw;
// earlier writes are retained, with no invented native unwind cleanup guarantee.
// The native Boolean is in AL; this does not model the remaining EAX bits.
bool pending_drop_veto(AntiAimVetoState& state, AntiAimVetoEffects& effects);

} // namespace fc
