#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
// Complete selected31 outer entry and61 recursive child. Formal arguments,
// result EAX, optional output and every saved/return word remain actual shared
// CPU/storage data. The outer owns RET12; the child owns a plain RET.
// Traversal uses source equality and8/44-byte steps; no metadata/result callback,
// opaque completion, FP backend, synthetic frame or whole-tree preflight.
void lookup_property_41b89800_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&, CandidateNativeConditionState&);
void lookup_property_child_41b89240_with_abi_ordinary(const CandidateNativeCallBoundary&,
    CandidateNativeAbiState&, CandidateNativeConditionState&);
}
