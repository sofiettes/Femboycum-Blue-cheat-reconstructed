#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
class CandidateEntryCollectionEffects;
class WrapperInstructionOperands;
struct CandidateHistoryEntryNativeComponents;
class PointScaleNativeData;
class CandidatePrimitiveBankNativeEffects;

struct CandidatePrimitivePreparationNativeComponents {
    CandidateHistoryEntryNativeComponents& history;
    PointScaleNativeData& scale_data;
    CandidatePrimitiveBankNativeEffects& bank;
};

// Complete selected307 entry4148BCF0. Actual ECX supplies the candidate;
// source owns all saves, alignment/E0 frame, FS0, five CALLs and plain RET.
// Native result is current ABI data, including residual EAX from currentSI+D0.
void prepare_candidate_primitive_banks_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&,CandidatePrimitivePreparationNativeComponents&,
    WrapperInstructionOperands&);

// Complete71 entry413F89C0. Actual ECX and existing stack supply entry,
// selector and full-DWORD option. Own scratch pair, three CALLs, three POPs,
// RET8; actual EAX is the source-selected address, with no typed result.
void select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateEntryCollectionEffects&,CandidateHistoryEntryNativeComponents&,
    WrapperInstructionOperands&);
} // namespace fc
