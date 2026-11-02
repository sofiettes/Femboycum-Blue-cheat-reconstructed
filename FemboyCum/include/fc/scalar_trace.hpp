#pragma once

#include "fc/point_scalar.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>

namespace fc {

// Byte views can refer directly to the scalar context's live origin and trace
// fields. All words are little-endian. Empty views are permitted until used.
struct ScalarTraceInputs {
    std::span<const std::uint8_t> start;
    std::span<const std::uint8_t> end;
    std::uint32_t mask{};
    PointScalarToken filter{};
    std::span<std::uint8_t> output;
};

// Native secondary scratch leaves24..2B and3C..43 untouched. Knowledge persists
// across iterations of one call, as do backend writes to these same stack bytes.
// Zero storage for an unknown byte is not a supplied native value. Backends must
// mark every real write and must not consume unknown bytes as initialized data.
struct alignas(16) ScalarTraceScratch {
    PointScalarTraceBytes bytes{};
    std::array<std::uint8_t, 0x54> initialized{};
    std::array<std::uint8_t, 8> alignment_padding{}; // Authored storage, not native trace data.
};

class UnsupportedScalarTracePath final : public std::runtime_error {
public:
    explicit UnsupportedScalarTracePath(const char* reason);
};

void scalar_trace_mark_written(ScalarTraceScratch& scratch, std::size_t offset, std::size_t size);
void scalar_trace_store_word(ScalarTraceScratch& scratch, std::size_t offset, std::uint32_t value);
std::uint32_t scalar_trace_scratch_word(const ScalarTraceScratch& scratch, std::size_t offset);

enum class ScalarTraceEnvironment { PrimaryCall, EntityLookup, EntityClip };

// Actual called methods and live external field reads. No interface discovery,
// original module execution or game ABI implementation is supplied. Cache/read
// backends must raise unsupported for unresolved TLS, invalid pointers/offsets
// and unproved property domains. Native malformed-vtable/index paths are also
// explicit unsupported boundaries in the controller.
class ScalarTraceEffects {
public:
    virtual ~ScalarTraceEffects() = default;
    virtual bool environment_matches(ScalarTraceEnvironment stage) = 0;
    // Historical object53267404; this is its observed+14 slot, not an assumed
    // ABI from the slot number. Ray contains only the observed initialized fields.
    virtual void engine_virtual14(const PointScalarActorRay& ray, std::uint32_t mask,
                                   PointScalarToken filter, std::span<std::uint8_t> output) = 0;
    virtual std::int32_t maximum_entities() = 0; // [4223CA04]+18, reread lazily.
    virtual bool external_checksum_matches() = 0; // Native expected A2A462A8.
    virtual PointScalarToken entity_by_index(std::uint32_t index) = 0;
    virtual bool entity_vtable_present(PointScalarToken entity) = 0;
    virtual bool entity_virtual278(PointScalarToken entity) = 0;
    virtual std::int32_t entity_index(PointScalarToken entity) = 0; // Object+8/vtable+28.
    virtual bool entity_virtual24(PointScalarToken entity) = 0; // Object+8/vtable+24.
    virtual bool entity_body_check(PointScalarToken entity) = 0; // 41B6FF10.
    virtual bool filter_virtual0(PointScalarToken filter, PointScalarToken entity,
                                  std::uint32_t mask) = 0;
    virtual std::uint32_t bounds_offset() = 0;
    virtual std::uint32_t origin_offset() = 0;
    virtual std::uint32_t read_word(PointScalarToken entity, std::uint32_t offset) = 0;
    virtual PointScalarBits2 read_pair(PointScalarToken entity, std::uint32_t offset) = 0;
    virtual void engine_virtual0c(const PointScalarActorRay& ray, std::uint32_t mask,
                                   PointScalarToken entity, ScalarTraceScratch& output) = 0;
};

// Complete ordinary83-row4136FFA0: construct point ray, check environment and
// call virtual+14 with {ray,mask,filter,output}. No output initialization or
// wrapper return value is invented. Native calling convention is cdecl, RET0.
void trace_scalar_ray_ordinary(ScalarTraceInputs inputs, ScalarTraceEffects& effects);

// Complete supported ordinary478-row4136F1D0 entity/filter/geometry controller,
// cdecl five stack arguments, RET0. Backend trace output replaces all0x54 caller
// bytes only on an ordered improvement over the initial RSQRTPS length ratio.
// Scratch is reused, with native fixed initialization before every clip call.
// An optional explicit incoming-stack seed supplies otherwise unknown bytes.
// If accepted output reads an unknown scratch field, it raises unsupported at
// that read, retaining earlier output chunks. No zero/default trace is fabricated.
//
// Views must address valid separate objects on active paths; effects may mutate
// their live storage and all observed rereads are retained. Earlier writes survive
// exceptions; native faults/SEH unwind are unproved. FP controls: nearest/even,
// masked exceptions, gradual underflow, strict SSE2 compilation. Host RSQRTPS
// estimates execute inline; cross-CPU identity and full flags/NaN payload parity
// are not claimed. Effects must preserve FP controls.
void clip_scalar_entities_ordinary(ScalarTraceInputs inputs, ScalarTraceEffects& effects,
                                   const PointScalarTraceBytes* incoming_stack_seed = nullptr);

} // namespace fc
