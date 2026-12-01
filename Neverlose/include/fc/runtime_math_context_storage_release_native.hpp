#pragma once
#include "fc/candidate_native_fp.hpp"
#include "fc/runtime_math_error_context_source_components.hpp"

namespace fc {
enum class RuntimeMathContextStorageReleaseNativeEvidenceCallee : std::uint32_t {
    Unsupported = 0,
    Direct42026ffd = 0x42026FFDu,
    Direct42026fb4 = 0x42026FB4u,
};
class RuntimeMathContextStorageReleaseNativeUnresolvedCallBindings {
public:
    virtual ~RuntimeMathContextStorageReleaseNativeUnresolvedCallBindings() = default;
    virtual void unresolved_direct_call(
        RuntimeMathContextStorageReleaseNativeEvidenceCallee,
        const CandidateNativeMathReporterContext& actual_call) = 0;
    virtual void unresolved_indirect_call(std::uint32_t captured_target,
        const CandidateNativeMathReporterContext& actual_call) = 0;
};

// Own22-row body with required ordinary mapper and primary-slot source.
// The primary slot enters the full context getter and fields. Getter storage
// children share this same bundle. Only actual remaining calls produce opaque
// phases; native preservation, SDK identities and atomic backends are not inferred.
void apply_runtime_math_context_storage_release_4203d838_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
// Required allocation-aware route. The caller keeps the extended bundle
// and all borrowed bindings alive through the synchronous source cycle.
void apply_runtime_math_context_storage_release_4203d838_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeFpState&,
    CandidateNativeConditionState&,const RuntimeMathErrorContextAllocationSourceNativeComponents&);
} // namespace fc
