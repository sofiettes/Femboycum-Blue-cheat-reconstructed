#pragma once

#include <array>
#include <cstdint>
#include <span>

namespace fc {

// Authored opaque storage for the selected native layouts, not C++ game classes.
using CandidateResultRecord = std::array<std::uint8_t, 0x170>;
using CandidatePointResult = std::array<std::uint8_t, 0x50>;
// Live fixed-size views allow the worker's point to share actual scratch bytes.
// They create no array object, copy, ownership, or pointer reinterpretation.
using CandidatePointView = std::span<std::uint8_t, 0x50>;
using CandidatePointConstView = std::span<const std::uint8_t, 0x50>;
using CandidateResultAccumulator = std::array<std::uint8_t, 0x1c>;
using CandidateResultCounterView = std::span<std::uint8_t, 4>;
using CandidateResultAccumulatorView = std::span<std::uint8_t, 0x1c>;

// Caller-owned, stable profile inputs. The native index comes from its selected
// profile object and the flags from that profile's selected DWORD. No game
// globals, pointer discovery, or default profile values are supplied here.
// Reads must return normally and must not mutate the other reduction inputs.
class CandidateResultProfile {
public:
    virtual ~CandidateResultProfile() = default;
    virtual std::uint32_t read_index() noexcept = 0;
    virtual std::uint32_t read_flags(std::uint32_t index) noexcept = 0;
};

enum class CandidateResultOutcome {
    Retained,
    FirstSelected,
    Replaced,
    // Native profile index>=16 calls a terminal helper. This explicit unsupported
    // boundary must not be treated as an ordinary rejected point or resumed as
    // if the complete native routine had returned. Only counter++ has occurred.
    UnsupportedProfileIndex,
};

// Bounded normal-return reconstruction of native 0x4149E790. Counter increments
// modulo32 first. Accumulator byte flags+5/+6/+7/+8 and floats+C/+10/+14/+18
// retain their native opaque meanings. Accumulator+0 is not dereferenced: the
// candidate reference explicitly supplies that dependency. Entry flags are the
// caller-decoded DWORD at the candidate's referenced entry+0xB0.
//
// Candidate+70..+BF is the incumbent point; +C0 is its active byte; +138 is an
// additional policy byte. Profiles are queried only on the observed branches.
// The caller's point+20 eligibility test is outside this reducer.
//
// Inputs must be separate, stable, nonoverlapping objects; no concurrent writes
// or callback/profile mutation are supported. FP environment: binary32 nearest/
// even, masked exceptions, gradual underflow, precise compilation without
// reassociation/contraction. UCOMISS unordered decisions, raw flag comparisons,
// and bit-preserving point copies are modeled; exact NaN payload propagation of
// arithmetic across all compilers/platforms is not claimed.
CandidateResultOutcome reduce_candidate_result(
    std::uint32_t& counter, CandidateResultAccumulator& accumulator,
    CandidateResultRecord& candidate, const CandidatePointResult& point,
    std::uint32_t entry_flags, CandidateResultProfile& profile) noexcept;

CandidateResultOutcome reduce_candidate_result(
    std::uint32_t& counter, CandidateResultAccumulator& accumulator,
    CandidateResultRecord& candidate, CandidatePointConstView point,
    std::uint32_t entry_flags, CandidateResultProfile& profile) noexcept;

// Input acquisition for a live native context. These methods resolve storage or
// read the referenced entry flags; they do not implement reduction policy and
// must not mutate the inputs. An unavailable binding may throw at consumption.
// Counter acquisition/increment precedes accumulator acquisition. Candidate
// tokens and entry flags are reread only at their native consumption points.
// Counter/accumulator views may refer to other live context bytes. The point and
// candidate storage must remain separate from each other; their copies retain
// the ordinary nonoverlapping contract above.
class CandidateResultLiveInputs {
public:
    virtual ~CandidateResultLiveInputs() = default;
    virtual CandidateResultCounterView counter_view() = 0;
    virtual CandidateResultAccumulatorView accumulator_view() = 0;
    virtual CandidateResultRecord& candidate_for_token(std::uint32_t token) = 0;
    virtual std::uint32_t entry_flags(CandidateResultRecord& candidate) = 0;
};

CandidateResultOutcome reduce_candidate_result(
    CandidateResultLiveInputs& inputs, CandidatePointConstView point,
    CandidateResultProfile& profile);

} // namespace fc
