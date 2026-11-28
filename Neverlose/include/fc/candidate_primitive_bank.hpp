#pragma once

#include "fc/candidate_primitive_storage.hpp"
#include <cstdint>
#include <stdexcept>

namespace fc {

class UnsupportedCandidatePrimitiveBankPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidatePrimitiveBankPath(const char* reason);
};

struct CandidatePrimitiveBankCallFrame {
    std::uint32_t stack_base; // Native ESP after the 41343D00 prologue.
};

// Complete 481-row ordinary primitive-bank policy. source_descriptor is ECX;
// the four live argument DWORDs at stack_base+A8/AC/B0/B4 are destination
// descriptor, matrix pool, reference XYZ and raw scale. Local0..93 and outgoing
// argument cells -C..-1 share the same actual token/storage bindings. No frame
// bytes are implicitly initialized or copied back. Preserve actual backing
// reuse/lifetime; no independent per-call seed or guessed native ABI bytes.
//
// Source owns resizing, both matrix/endpoint paths, exact SSE grouping, actual
// outgoing argument stores, and the real growth/column helpers. Only actual
// allocator/copy/free/fill calls remain effects. Native MOVAPS token alignment
// is checked at consumption, independently of host backing-span alignment.
// All source/output/shape/reference/frame aliases are live; bindings remain
// pure and exact as in CandidateStorageEffects. Earlier writes survive throws.
// Pinned native read-only constants are source data, with no mutable-image
// alias contract. Residual EAX is ignored by both proven callers.
void build_candidate_primitive_bank_ordinary(std::uint32_t source_descriptor,
    CandidatePrimitiveBankCallFrame frame, CandidatePrimitiveStorageEffects& effects);

// Complete ten-row41575440. argument_block addresses the three actual cdecl
// argument cells: matrix, vector, column. Native capture order is column,
// matrix, vector; XYZ loads/stores then alternate sequentially, so vector and
// matrix may overlap. Normal EAX is the captured column DWORD.
std::uint32_t write_candidate_primitive_column_return_bits_ordinary(
    std::uint32_t argument_block, CandidateStorageEffects& storage);

// FP scope: strict x86 SSE2 nearest/even, masked exceptions, gradual underflow,
// no reassociation/contraction. NaN/zero/infinite operands retain native branch
// policy. Full FP status/payload cross-platform identity, CPU prologue/control/
// saved-register bytes, faults, SEH/unwind and live gameplay are not supplied.
} // namespace fc
