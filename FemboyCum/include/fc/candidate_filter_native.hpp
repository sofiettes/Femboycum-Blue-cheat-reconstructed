#pragma once
#include "fc/candidate_native_abi.hpp"
namespace fc {
// Complete11-row41B7FCA0 constructor. ECX is the output token and three
// physical formals supply the fields at+4/+8/+C. All formals load before the
// first object store; source owns the saved ESI, literal vtable and RET12.
// No instruction modifies FP or integer conditions and no primitive is called.
void construct_candidate_filter_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&);
}
