#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
class CandidateDirectionAnglesNativeEffects {
public:
    virtual ~CandidateDirectionAnglesNativeEffects()=default;
    virtual void atan2_4202f7d0(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp)=0;
};
struct CandidateDirectionAnglesNativeOrigins {
    // Genuine FSTP32 metadata for415751DB/41575256. Source replaces only
    // evidence_instruction and the actual current physical destination token.
    std::array<CandidateNativeFpInstructionOrigin,2> result_stores{};
};
struct CandidateDirectionAnglesNativeComponents {
    CandidateDirectionAnglesNativeEffects& algorithms;
    CandidateNativeFpInstructionBackend& numeric;
    CandidateDirectionAnglesNativeOrigins origins{};
};
// Complete67-instruction41575170 entry. Two actual source/output pointers at
// entryESP+4/+8, physical EDI/ESI saves and current outgoing argument cells,
// two actual atan2 calls, quiet packed equality and plainRET remain owned here.
void candidate_direction_angles_41575170_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateDirectionAnglesNativeComponents&);
}
