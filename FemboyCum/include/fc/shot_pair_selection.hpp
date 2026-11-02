#pragma once

#include <array>
#include <cstdint>
#include <stdexcept>

namespace fc {

using ShotPairBits2 = std::array<std::uint32_t, 2>;
using ShotPairBits3 = std::array<std::uint32_t, 3>;
using ShotPairEntity = std::uint32_t;

struct ShotPairSelectionOutputs {
    ShotPairBits2 result{};
    std::uint32_t distance_bits{};
    std::uint32_t auxiliary_word{};
};

struct ShotPairApplyInput {
    ShotPairEntity expected_entity{};
    ShotPairBits2 pair{};
    std::uint32_t trailing_one{1};
};

// Observed ray fields only. This is not the native engine's class or ABI;
// padding and unused output initialization are not represented.
struct ShotPairRay {
    ShotPairBits3 start{};
    ShotPairBits3 delta{};
    ShotPairBits3 start_offset{};
    ShotPairBits3 extents{};
    std::uint32_t transform_token{};
    std::uint8_t is_ray{1};
    std::uint8_t swept{};
};

struct ShotPairTraceRequest {
    ShotPairRay ray{};
    std::uint32_t mask{0x4600400Bu};
    ShotPairEntity expected_entity{};
};

struct ShotPairTraceResult {
    ShotPairBits3 endpoint{};
    std::uint32_t auxiliary_word{};
    ShotPairEntity entity{};
};

class UnsupportedShotPairSelectionPath final : public std::runtime_error {
public:
    UnsupportedShotPairSelectionPath();
};

// Raw reads correspond to individual native scalar/qword reads, preserving
// their order around externally supplied snapshot/replay and trace operations.
// The effects own the pending-shot context (including its +D0 replay context)
// and supplied impact storage. No live globals or native backend are supplied.
class ShotPairSelectionEffects {
public:
    virtual ~ShotPairSelectionEffects() = default;
    virtual std::uint32_t shot_flags180() = 0;
    virtual std::uint32_t impact_z_bits() = 0;
    virtual std::uint32_t shot_origin_z_bits() = 0;
    virtual ShotPairBits2 impact_xy_bits() = 0;
    virtual ShotPairBits2 shot_origin_xy_bits() = 0;
    // Native 0x413FA900; its implementation and target-state mutations remain
    // external. Input always contains the expected entity and trailing DWORD1.
    virtual void apply_pair(const ShotPairApplyInput& input) = 0;
    // Native mismatch enters opaque indirect control flow after ray setup.
    virtual bool environment_matches() = 0;
    virtual ShotPairTraceResult trace(const ShotPairTraceRequest& request) = 0;
    virtual std::uint32_t impact_x_bits() = 0;
    virtual ShotPairBits2 impact_yz_bits() = 0;
    // Read only on an improving, ordered distance strictly greater than0.1.
    virtual std::uint32_t shot_auxiliary_match_word() = 0; // Shot+0xA4.
};

// Complete supported ordinary policy of 0x414BAD30, not the full classifier or
// a recovered snapshot/trace backend. Bit0x20 gates ordered choices (0,0),
// (1,0),(2,0), optional (3,0) for0x80, then optional (0,1) for0x40.
// On selection: result={0,index}, distance_bits=selected distance. Otherwise
// result={INT_MAX,INT_MAX} and distance_bits is untouched. auxiliary_word is
// written on every accepted candidate, before later replay/trace operations.
//
// Storage must be valid and the three output objects represented here distinct,
// as in the selected classifier caller. Effects may change the shot/impact
// fields; observed native re-reads are retained. Effects must not change FP
// controls. FP domain: IEEE binary32, nearest/even, masked exceptions, FTZ/DAZ
// clear. SSE arithmetic, strict comparisons and unordered decisions are kept;
// full FP status/NaN-payload parity is not claimed. Compile without fast-math or
// reassociation. Throws propagate with earlier writes retained, without invented
// native unwind/restoration. Unsupported paths must not be treated as misses.
void select_shot_pair_ordinary(ShotPairSelectionOutputs& outputs,
                               ShotPairEntity expected_entity,
                               ShotPairSelectionEffects& effects);

} // namespace fc
