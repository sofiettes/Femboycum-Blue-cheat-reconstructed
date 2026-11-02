#pragma once

#include "fc/candidate_history.hpp"
#include "fc/wrapper_instruction_operands.hpp"

namespace fc {

class CandidateEntryStateEffects;

class UnsupportedCandidateEntryTestPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidateEntryTestPath(const char* reason);
};

// Complete supported ordinary413FFE80 policy after the supplied October22
// wrapper's successful setup:614 raw body rows project to652 decoded/symbolic
// effective nodes. The checksum reads and surviving local79A719 store remain;
// the wrapper's unconditional JMP ignores comparison flags. The raw checksum
// failure predicate is not imposed on the operative wrapper path.
//
// ECX is entry; raw value/option DWORDs overlay EBP+8/+C. Only the low option
// byte selects the value load versus the real time getter. All32 bits remain
// supplied bytes, without Boolean normalization. Only AL is projected because
// the known caller consumes AL; native true-path EAX high24 is not inferred.
//
// All frames/globals/object bytes resolve through the same separate storage.
// Native data spills, complete48-byte state90..BF, early entryB8/B4 writes,
// cached/fresh inputs, raw wrapping/signed branches and all five matrix banks
// remain source policy. Named virtual/query/history/process/copy calls may
// mutate valid live aliases or throw; earlier writes survive without copyback.
std::uint8_t candidate_entry_test_al_ordinary(std::uint32_t entry,
    std::uint32_t value_bits, std::uint32_t option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& history, WrapperInstructionOperands& operands);

// The same controller with its five actual matrix-processing boundaries
// connected directly to the recovered667-row processor and closed client math.
// The test's own48-byte state initialization remains inline. Required child
// frames are acquired at the exact native call sites through history, with
// this same storage/common input provider and the supplied extra actual calls.
// No whole matrix-processing result callback replaces the recovered policy.
std::uint8_t candidate_entry_test_with_processing_al_ordinary(std::uint32_t entry,
    std::uint32_t value_bits, std::uint32_t option,
    CandidateCollectionCallFrame frame, CandidateStorageEffects& storage,
    CandidateHistoryEffects& history, WrapperInstructionOperands& operands,
    CandidateEntryStateEffects& processing);

// The interface operand40188 must be an actual successfully resolved runtime
// VClientEntityList003 token. The PEB binding supplies the effective MOV result
// from the wrapper's successful fake-page hook; a captured raw-image pointer
// or real-FS assumption is not a fallback. No discovery/image patching occurs.
// Cold TLS/index/invalid storage and failed setup domains fail explicitly when
// consumed. Raw guard failure successors require separate native control-state
// and dynamic-target inputs; they are not silently promoted to ordinary success.
// Strict SSE2 nearest/even, masked exceptions and gradual underflow are required.
// Native ABI/SEH/unwind, full FP-status/NaN-payload parity and live game acceptance
// are not supplied by this authored controller.
} // namespace fc
