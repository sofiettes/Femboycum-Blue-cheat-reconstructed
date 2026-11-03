#pragma once

#include "fc/candidate_native_abi.hpp"
#include <cstdint>
#include <span>

namespace fc {
// Shared validated entry captures lazy eight-GP metadata and checked aliases.
using CandidatePrimitiveBankCallContext = CandidateNativePrimitiveEntry;

// Actual external CRT effects only. Formal arguments are acquired by the
// binding at entryESP+4 onward after source CALL. No pre-CALL marshalling loads,
// retained unchecked backing, typed legacy fallback or whole-bank result.
class CandidatePrimitiveBankNativeEffects {
public:
    virtual ~CandidatePrimitiveBankNativeEffects() = default;
    // bytes,alignment; normal full integer EAX installed after opaque completion.
    virtual std::uint32_t allocate_aligned_41da7bac(
        const CandidatePrimitiveBankCallContext&) = 0;
    // destination,value,bytes. Source discards their integer return values.
    virtual void fill_4200cf20(const CandidatePrimitiveBankCallContext&) = 0;
    // destination,source,bytes; actual checked storage mutations.
    virtual void copy_4200c9a0(const CandidatePrimitiveBankCallContext&) = 0;
    // allocation,bytes,alignment; fresh source values at the reached call.
    virtual void dispose_aligned_41da7bf3(const CandidatePrimitiveBankCallContext&) = 0;
};

// Full481-row41343D00 entry/body/epilogue. Actual ECX and four existing stack
// arguments; own PUSH BP/BX/DI/SI, SUB94, real growth/column and four POPs/RET10.
void build_candidate_primitive_bank_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidatePrimitiveBankNativeEffects&);

// Full99-row41342820 including two explicit terminal CALL boundaries. Own four
// saves, currentESP+14 request rereads, actual named CRT calls, POPs and RET8.
// The second formal/tag DWORD and pointed byte are never acquired.
void grow_candidate_primitive_storage_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidatePrimitiveBankNativeEffects&);

// Full10-row41575440. Capture column/matrix/vector at E+C/E+4/E+8 into EAX/ECX/
// EDX, alternate actual XYZ loads and stores, then real plain RET. No overlay.
void write_candidate_primitive_column_with_abi_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&);
} // namespace fc
