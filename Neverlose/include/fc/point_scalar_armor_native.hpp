#pragma once
#include "fc/candidate_native_abi.hpp"
#include "fc/candidate_native_fp.hpp"
#include "fc/candidate_resource_native.hpp"
namespace fc {
class CandidateEntryStateNativeData;
class WrapperInstructionOperands;

// Actual named algorithms only. Bind the object to this invocation's real ABI
// inputs and checked storage. Entry GP metadata and FP view are immutable/lazy;
// physical argument/object memory stays live. Returned GP/ESP/FS0/FP uses the
// exact issued opaque phase. A binding needing entryFS0 uses the SAME bound
// ABI state during the active entry, never a generic captured/zero token.
class PointScalarArmorNativeEffects {
public:
    virtual ~PointScalarArmorNativeEffects() = default;
    virtual void actor_virtual24_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void actor_virtual28_from_target(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp,
        std::uint32_t captured_table,std::uint32_t captured_target) = 0;
    virtual void register_atexit_41da7e9b(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
    // Exact41BC0660 diagnostic algorithm remains explicitly unreconstructed.
    // Four actual PUSH arguments and all referenced buffers are physical cells;
    // no typed string/status/result, nonzero-result assumption or blanket core call.
    virtual void diagnostic_formatter_41bc0660(const CandidateNativePrimitiveEntry&,
        const CandidateNativeFpReadView& immutable_entry_fp) = 0;
};

// Complete selected779 cold+warm41 36CC20 source on the exact eight offset-guard
// domains. Actor/kind are actual [entryESP+4]/[entryESP+8]. Full EAX remains in
// shared state, with AL-only MOV/SETcc writes and source BOOL tests preserved.
// Owns alignment, real frame/SEH-FS0 saves/stores, bitwise XMM0 moves/XORs,
// CALL words, checked memory, conditions and plainRET. Resource53 and property92
// enter their actual default SOURCE bodies, with no outer opaque completion.
// Header/footer reuse the resource's two actual void CRT methods.
void armor_predicate_4136cc20_with_abi_ordinary(
    const CandidateNativeCallBoundary&,CandidateNativeAbiState&,
    CandidateNativeFpState&,CandidateNativeConditionState&,
    CandidateEntryStateNativeData&,CandidateResourceCrtNativeEffects&,
    PointScalarArmorNativeEffects&,WrapperInstructionOperands&);
}
