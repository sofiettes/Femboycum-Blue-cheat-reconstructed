#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <optional>

namespace fc {
using CandidateNativeX87Environment28 = std::array<std::uint8_t,28>;
enum class CandidateNativeEnvFpOpcode { Unsupported=0, FnstenvProtected32, FldenvProtected32 };
enum class CandidateNativeEnvFpLayout { Unsupported=0, Protected32Operand32 };
// Explicit source contract, not host inference: protected32, source-processor
// CPUID.07H.00H:EBX[13]=0 selector transport, canonical CW, supplied save effects.
enum class CandidateNativeEnvFpProfile { Unsupported=0, MaskedCoherentSupplied };
struct CandidateNativeEnvFpSaveObservation {
    std::uint16_t serialized_cw{},post_cw{},post_sw{};
    CandidateNativeX87Environment28 gap_values{},gap_known_mask{},byte_writes{};
};
struct CandidateNativeEnvFpInstruction {
    CandidateNativeEnvFpOpcode opcode=CandidateNativeEnvFpOpcode::Unsupported;
    CandidateNativeEnvFpLayout layout=CandidateNativeEnvFpLayout::Unsupported;
    CandidateNativeEnvFpProfile profile=CandidateNativeEnvFpProfile::Unsupported;
    std::uint32_t evidence_instruction{}; // identity only, never a runtime FIP
    std::optional<CandidateNativeX87Environment28> captured_load;
    std::optional<CandidateNativeEnvFpSaveObservation> captured_save;
};
struct CandidateNativeEnvFpStore {
    CandidateNativeX87Environment28 bytes{},byte_writes{};
    // 00 means retain: its canonical-zero bytes entry is nonsemantic. Source
    // skips it. FF means a checked source byte write; no partial-bit masks.
};
struct CandidateNativeEnvFpEffects {
    CandidateNativeFpCompletion completion=CandidateNativeFpCompletion::Unspecified;
    CandidateNativeFpWriteback writeback=CandidateNativeFpWriteback::None;
    CandidateNativeFpResultDestination result_destination=CandidateNativeFpResultDestination::None;
    std::optional<CandidateNativeEnvFpStore> memory_output;
    std::array<CandidateNativeFpFieldWrite,8> writes{};
    std::uint8_t write_count{};
    std::uint16_t pending_x87_causes_after{};
    std::optional<CandidateNativeFpDelivery> delivery;
};
class CandidateNativeEnvFpInstructionBackend {
public:
    virtual ~CandidateNativeEnvFpInstructionBackend()=default;
    // One environment operation, no Storage/CPU/helper access. The before view
    // is invocation-local and must not be retained beyond this preparation.
    virtual CandidateNativeEnvFpEffects prepare_environment_instruction(
        const CandidateNativeEnvFpInstruction&,const CandidateNativeFpReadView&)=0;
};
class CandidateNativeEnvFpSourceJoinBackend final:public CandidateNativeEnvFpInstructionBackend {
public:
    explicit CandidateNativeEnvFpSourceJoinBackend(CandidateNativeEnvFpProfile);
    CandidateNativeEnvFpEffects prepare_environment_instruction(
        const CandidateNativeEnvFpInstruction&,const CandidateNativeFpReadView&)override;
private:
    CandidateNativeEnvFpProfile profile_;
};
class CandidateNativeEnvFpPrepared final {
public:
    ~CandidateNativeEnvFpPrepared();
    CandidateNativeEnvFpPrepared(CandidateNativeEnvFpPrepared&&)noexcept;
    CandidateNativeEnvFpPrepared& operator=(CandidateNativeEnvFpPrepared&&)noexcept;
    CandidateNativeEnvFpPrepared(const CandidateNativeEnvFpPrepared&)=delete;
    CandidateNativeEnvFpPrepared& operator=(const CandidateNativeEnvFpPrepared&)=delete;
    CandidateNativeFpCompletion completion()const;
    CandidateNativeFpWriteback writeback()const;
    CandidateNativeFpResultDestination result_destination()const;
    std::optional<CandidateNativeEnvFpStore> captured_output()const;
    std::uint16_t pending_x87_causes_after()const;
    std::optional<CandidateNativeFpDelivery> delivery()const;
private:
    struct Impl;
    explicit CandidateNativeEnvFpPrepared(std::unique_ptr<Impl>)noexcept;
    std::unique_ptr<Impl> impl_;
    friend CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,const CandidateNativeEnvFpInstruction&,CandidateNativeEnvFpInstructionBackend&);
    friend void commit_native_environment_fp_instruction(
        CandidateNativeFpState&,CandidateNativeConditionState&,CandidateNativeEnvFpPrepared&);
};
// Current CW must be canonical and fully masked; current SW must be coherent
// and nonpending. Masked sticky flags, arbitrary CC/TOP and SF remain admitted.
// Save uses supplied concrete poststate; source publishes only FF-marked runs
// before commit. Load owns actual current28 bytes, reads complete retained raw80
// for loaded-nonempty physical slots only, and writes no raw payload. A coherent
// pending load is Advanced; a later actual waiting instruction owns delivery.
CandidateNativeEnvFpPrepared prepare_native_environment_fp_instruction(
    CandidateNativeFpState&,CandidateNativeConditionState&,
    const CandidateNativeEnvFpInstruction&,CandidateNativeEnvFpInstructionBackend&);
void commit_native_environment_fp_instruction(
    CandidateNativeFpState&,CandidateNativeConditionState&,CandidateNativeEnvFpPrepared&);
} // namespace fc
