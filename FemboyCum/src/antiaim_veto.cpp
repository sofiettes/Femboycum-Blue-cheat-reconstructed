#include "fc/antiaim_veto.hpp"

namespace fc {

UnsupportedAntiAimVetoPath::UnsupportedAntiAimVetoPath()
    : std::runtime_error("original anti-aim veto environment gate enters an opaque path") {}

bool pending_drop_veto(AntiAimVetoState& state, AntiAimVetoEffects& effects) {
    const auto pending = state.pending_stamp;
    if (pending == AntiAimVetoState::no_pending_stamp) return false;

    if (pending == effects.current_stamp()) {
        // Both byte loads precede the first branch; do not short-circuit B.
        const auto first = effects.read_flag(AntiAimVetoFlag::WriteBlockerA);
        const auto second = effects.read_flag(AntiAimVetoFlag::WriteBlockerB);
        if ((first | second) != 0) return true;
        if (effects.read_flag(AntiAimVetoFlag::WriteBlockerC) != 0) return true;
        if (effects.read_flag(AntiAimVetoFlag::WriteEnabled) == 0) return true;
        effects.write_published_byte(1);
        return true;
    }

    state.stale_marker = 1;
    if (!effects.environment_matches()) throw UnsupportedAntiAimVetoPath{};
    effects.command("drop");
    state.pending_stamp = AntiAimVetoState::no_pending_stamp;
    return false;
}

} // namespace fc
