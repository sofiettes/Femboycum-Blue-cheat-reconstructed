#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>

namespace fc {
using CandidateNativeX87Image108 = std::array<std::uint8_t, 108>;
enum class CandidateNativeX87ImageLayout { Protected32Operand32 };
enum class CandidateNativeLargeFpOpcode { FnsaveProtected32, FrstorProtected32 };

struct CandidateNativeX87ReservedEnvironment32 {
    // Required masks: FF at bytes2,3,6,7,10,11,26,27; F8 at byte19.
    // Only these bits are consumed. In particular byte19 low3 are actual FOP.
    // Missing knowledge is unavailable data, never an implicit zero binding.
    std::array<std::uint8_t, 28> bits;
    std::array<std::uint8_t, 28> known_mask;
};
struct CandidateNativeLargeFpInstruction {
    CandidateNativeLargeFpOpcode opcode;
    CandidateNativeFpInstructionOrigin origin;
    CandidateNativeX87ImageLayout layout;
    std::optional<CandidateNativeX87Image108> captured_restore;
    std::optional<CandidateNativeX87ReservedEnvironment32> captured_save_reserved;
};
struct CandidateNativeLargeFpEffects {
    CandidateNativeFpCompletion completion;
    CandidateNativeFpWriteback writeback;
    CandidateNativeFpResultDestination result_destination;
    std::optional<CandidateNativeX87Image108> memory_output;
    // Exactly8 full reset writes for FNSAVE; exactly16 full restore writes.
    std::array<CandidateNativeFpFieldWrite, 16> writes;
    std::uint8_t write_count;
    // This normal-source profile accepts only Advanced and absent delivery.
    std::optional<CandidateNativeFpDelivery> delivery;
};
class CandidateNativeLargeFpInstructionBackend {
public:
    virtual ~CandidateNativeLargeFpInstructionBackend() = default;
    virtual CandidateNativeLargeFpEffects prepare_large_instruction(
        const CandidateNativeLargeFpInstruction&, const CandidateNativeFpReadView&) = 0;
};

// Explicit selection of the accepted authored processor/source-image profile.
// No CPUID lookup, host default, universal Intel equivalence, pending-exception
// delivery or reserved-PC01 numerical behavior is supplied by this selection.
enum class CandidateNativeLargeFpProcessorProfile { ObservedAmdProtected32SourceJoin };
class CandidateNativeLargeFpSourceJoinBackend final : public CandidateNativeLargeFpInstructionBackend {
public:
    explicit CandidateNativeLargeFpSourceJoinBackend(CandidateNativeLargeFpProcessorProfile);
    CandidateNativeLargeFpEffects prepare_large_instruction(
        const CandidateNativeLargeFpInstruction&, const CandidateNativeFpReadView&) override;
private:
    CandidateNativeLargeFpProcessorProfile profile_;
};

class CandidateNativeLargeFpPrepared final {
public:
    ~CandidateNativeLargeFpPrepared();
    CandidateNativeLargeFpPrepared(CandidateNativeLargeFpPrepared&&) noexcept;
    CandidateNativeLargeFpPrepared& operator=(CandidateNativeLargeFpPrepared&&) noexcept;
    CandidateNativeLargeFpPrepared(const CandidateNativeLargeFpPrepared&) = delete;
    CandidateNativeLargeFpPrepared& operator=(const CandidateNativeLargeFpPrepared&) = delete;
    // Each accessor revalidates both live guards and semantic generations.
    CandidateNativeFpCompletion completion() const;
    CandidateNativeFpWriteback writeback() const;
    CandidateNativeFpResultDestination result_destination() const;
    std::optional<CandidateNativeX87Image108> captured_output_bytes() const;
    std::optional<CandidateNativeFpDelivery> delivery() const;
private:
    struct Impl;
    explicit CandidateNativeLargeFpPrepared(std::unique_ptr<Impl>) noexcept;
    std::unique_ptr<Impl> impl_;
    friend CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
        CandidateNativeFpState&, CandidateNativeConditionState&,
        const CandidateNativeLargeFpInstruction&, CandidateNativeLargeFpInstructionBackend&);
    friend void commit_native_large_fp_instruction(CandidateNativeFpState&,
        CandidateNativeConditionState&, CandidateNativeLargeFpPrepared&);
};
// Source performs the checked Produced108-byte store before committing FNSAVE.
// FRSTOR owns the actual108-byte read and uses the proven post-save/closed-child
// masked join. No overwritten old x87 field is demanded to invent a preflight;
// arbitrary preexisting-pending FRSTOR remains outside this source profile.
CandidateNativeLargeFpPrepared prepare_native_large_fp_instruction(
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const CandidateNativeLargeFpInstruction&, CandidateNativeLargeFpInstructionBackend&);
void commit_native_large_fp_instruction(CandidateNativeFpState&,
    CandidateNativeConditionState&, CandidateNativeLargeFpPrepared&);
}
