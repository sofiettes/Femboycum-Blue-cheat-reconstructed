#pragma once

#include "fc/candidate_geometry.hpp"
#include "fc/candidate_result.hpp"
#include "fc/point_scalar_context.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <optional>
#include <span>
#include <stdexcept>

namespace fc {

class UnsupportedCandidatePopulationPath final : public std::runtime_error {
public:
    explicit UnsupportedCandidatePopulationPath(const char* reason);
};

class CandidatePopulationEffects {
public:
    virtual ~CandidatePopulationEffects() = default;
    // Pure raw input acquisition. Undefined cells raise unsupported at access;
    // reads preserve calculation inputs and FP controls. Named calls below may
    // mutate valid aliased external objects or throw, retaining prior writes.
    virtual std::uint32_t global_word(std::uint32_t address) = 0;
    virtual std::uint8_t global_byte(std::uint32_t address) = 0;
    virtual std::uint32_t read_word(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::array<std::uint32_t, 2> read_pair(PointScalarToken object, std::uint32_t offset) = 0;
    virtual std::uint8_t read_byte(PointScalarToken object, std::uint32_t offset) = 0;
    // Exact two MOVDQU acquisitions per eight signed history DWORDs. This is
    // storage acquisition at42504EDC+raw_index*4, not a min/max policy callback.
    virtual std::array<std::uint32_t, 4> read_history_quad4(std::uint32_t raw_index) = 0;
    // Actual424AFD14/+4, acquired after the direction helper. Roll is unused.
    virtual std::array<std::uint32_t, 2> view_angles_xy() = 0;
    virtual PointScalarToken peb_object() = 0;

    virtual std::uint32_t integer_virtual34(PointScalarToken receiver) = 0;
    // Actual ST0 value after historical caller FSTP32, with no extra narrowing.
    virtual std::uint32_t float_virtual30_return_bits(PointScalarToken receiver) = 0;
    virtual std::uint8_t condition_414f21d0_al() = 0;
    virtual std::uint32_t fallback_414f2d80_eax() = 0;
    virtual PointScalarToken context_41343b20(std::uint32_t index) = 0;
    // Only the unproved exceptional helper-math boundary uses these effects.
    // Direction output starts with three zero DWORDs as in the native caller.
    virtual void direction_angles_41575170(const PointScalarBits3& direction,
        PointScalarBits3& output) = 0;
    virtual std::uint32_t angle_metric_41573e80_return_bits(
        const std::array<std::uint32_t, 2>& view, const PointScalarBits3& angles) = 0;
};

// Complete12-row413F6DB0. Incoming native ECX is unused. Actual nullable convar
//42501CA4 and global42241C4C remain lazily acquired at their native branches.
bool candidate_population_fast_gate_ordinary(CandidatePopulationEffects& effects);

class CandidatePopulationWindowBindings {
public:
    virtual ~CandidatePopulationWindowBindings() = default;
    // Pure storage projection, not helper policy. Output presence/identity is
    // captured once on entry (native EDI); A/B pointer cells and their DWORDs
    // are acquired lazily at the actual read, with null represented by nullopt.
    // Reads preserve inputs. Stores publish directly to supplied live storage;
    // coherent aliases among arguments, pointees and scratch remain visible.
    virtual bool has_byte_output() = 0;
    virtual std::optional<std::uint32_t> read_local_a() = 0;
    virtual std::optional<std::uint32_t> read_local_b() = 0;
    virtual std::uint32_t input_time_bits() = 0;
    virtual std::uint32_t window_bits() = 0;
    virtual void write_byte_output(std::uint8_t value) = 0;
    // Native post-prologue data-local offsets0/4/8/C, each a raw LE DWORD.
    // No host uint32_t object or alignment is inferred from a raw byte view.
    virtual void write_scratch(std::uint32_t offset, std::uint32_t bits) = 0;
    virtual std::uint32_t read_scratch(std::uint32_t offset) = 0;
};

// Same complete120-row ordinary algorithm as the host-pointer wrapper below.
// Raw adapters map actual native argument cells24/28/2C/30/34 (time/window/
// output/B/A) relative to the post-prologue ESP, plus scratch0/4/8/C. The output
// token is captured once; time is read after virtual30 and window at the final
// compare. Native saved interval/A are reread after the output store. Caller
// bindings own lifetime, initial bytes and consistent x86-token aliases.
bool candidate_population_window_live_ordinary(PointScalarToken context,
    CandidatePopulationWindowBindings& bindings, CandidatePopulationEffects& effects);

// Successful October 22 wrapper setup binds the immediate at41400CDE to
// sv_maxunlag and removes its following fold. This entry consumes that actual
// operand at the surviving MOV and publishes it to native scratchC. The PEB
// provider supplies the result of the source-bound successful fake-page hook.
// Other window policy, lazy inputs and shared scratch use the same algorithm.
bool candidate_population_window_live_baseline_ordinary(PointScalarToken context,
    CandidatePopulationWindowBindings& bindings, CandidatePopulationEffects& effects,
    WrapperInstructionOperands& operands);

// Complete120-row ordinary41400BF0, with its failed PEB-sum successor surfaced
// as unsupported. Logical host pointers project the observed nullable inputs,
// not a native ABI. LocalA (fifth native argument) is read before virtual30;
// localB (fourth argument) is read later only when byte_output is nonnull.
// Neither local DWORD is written. The byte output precedes the final Boolean.
// Delegates the shared live body with stable by-value time/window and private
// scratch; the raw overload above projects mutable native argument/scratch cells.
bool candidate_population_window_ordinary(PointScalarToken context,
    std::uint32_t input_time_bits, std::uint32_t window_bits,
    std::uint8_t* byte_output, const std::uint32_t* local_b,
    const std::uint32_t* local_a, CandidatePopulationEffects& effects);

// Complete252-row4149C000. The source owns all inline geometry/window/history/
// flag policy and calls the real fast/window helpers above. The local A/B raw
// input copies retain the native argument order; the inner call receives &B
// then&A. No invented A/B output stores are exposed. Record17 false paths retain
// its incoming byte. Entry is captured for geometry/flag16; final flag17 uses a
// fresh record4 after the actual lookup. Reference XYZ is a live read-only view.
//
// Reuses real candidate_geometry helpers for their supported finite domain.
// Exceptional named helper outputs remain explicit dependencies. Valid storage,
// initialized inputs and ordinary PEB sum0x20 are required. SSE2 nearest/even,
// masked exceptions, gradual underflow and strict compilation are required.
// No live engine binding, original execution, native ABI/SEH/cookies, complete
// FP-status/NaN-payload or cross-CRT transcendental identity is supplied.
void populate_candidate_ordinary(CandidateResultRecord& record,
    PointScalarToken entry, std::span<const std::uint8_t> reference_xyz,
    std::uint32_t local_a, std::uint32_t local_b,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects);

// The population and fast-gate bodies have no selected inline wrapper changes.
// This entry connects their real window call to the source-bound baseline
// implementation above. The raw-image entry remains a separate reference.
void populate_candidate_baseline_ordinary(CandidateResultRecord& record,
    PointScalarToken entry, std::span<const std::uint8_t> reference_xyz,
    std::uint32_t local_a, std::uint32_t local_b,
    CandidateGeometryMath& math, CandidatePopulationEffects& effects,
    WrapperInstructionOperands& operands);

} // namespace fc
