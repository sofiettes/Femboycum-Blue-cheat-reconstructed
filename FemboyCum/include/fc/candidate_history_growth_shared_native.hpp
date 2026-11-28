#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
namespace fc {
// Each named algorithm receives its real issued CALL, immutable incoming GP/FP
// metadata and checked live storage. Returned EAX/ESP/FS0/FP/conditions are the
// exact call phase, never a typed allocation or completed growth result.
class CandidateHistoryGrowthSharedNativeEffects {
public:
    virtual ~CandidateHistoryGrowthSharedNativeEffects()=default;
    virtual void allocate_41da7b7c(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void fill_4200cf20(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void copy_4200c9a0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void dispose_41da7be5(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    // The three distinct native error routines are normally nonreturning.
    // Their actual CALL/argument/saved-word prefixes remain visible. A binding
    // which returns normally stops as unsupported, without invented unwind.
    virtual void terminal_runtime_412a24c0(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void terminal_runtime_412a3500(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
    virtual void terminal_runtime_42028cef(const CandidateNativePrimitiveEntry&,const CandidateNativeFpReadView&)=0;
};
struct CandidateHistoryGrowthSharedNativeComponents {
    CandidateHistoryGrowthSharedNativeEffects& effects;
};
// Complete106-row4134E3E0. ECX is the raw three-DWORD56-byte-record descriptor;
// physical +4 is requested count, +8 remains unused. Source owns five PUSHes,
// current integer flags/aliases, allocation/alignment/fill/copy/free phases,
// descriptor publication, physical POPs and RET8. No numerical origin/backend,
// cookie, TLS or FS0 operand is consumed. Existing Generator APIs are separate.
void grow_candidate_history_4134e3e0_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateHistoryGrowthSharedNativeComponents&);
}
