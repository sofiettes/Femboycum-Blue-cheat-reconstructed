#pragma once

#include "fc/point_scalar.hpp"
#include <span>

#if defined(_WIN32) && defined(_MSC_VER) && defined(_M_IX86)
#define FC_SCALAR_TRACE_X86_SUPPORTED 1
#else
#define FC_SCALAR_TRACE_X86_SUPPORTED 0
#endif

namespace fc {
#if FC_SCALAR_TRACE_X86_SUPPORTED

// Explicit supplied-binding adapter for the pinned EngineTraceClient004 profile.
// The caller owns a valid matching interface/filter/entity and output storage.
// This class does not load modules, acquire interfaces or attach to a process.
class ScalarTraceX86 {
public:
    explicit ScalarTraceX86(void* engine_trace);
    static constexpr std::size_t contents_offset = 0;
    static constexpr std::size_t clip_entity_offset = 0x0C;
    static constexpr std::size_t trace_offset = 0x14;
    static constexpr std::size_t trace_bytes = 0x54;

    std::uint32_t point_contents(const PointScalarBits3& point, std::uint32_t mask,
                                PointScalarToken* entity_output = nullptr);
    void trace_ray(const PointScalarActorRay& ray, std::uint32_t mask,
                   PointScalarToken filter, std::span<std::uint8_t> output);
    void clip_ray_to_entity(const PointScalarActorRay& ray, std::uint32_t mask,
                            PointScalarToken entity, std::span<std::uint8_t> output);

private:
    void* engine_trace_{};
};

// Each call encodes the observed Ray fields in a mutable, aligned 0x50-byte wire
// object, with zero padding. This is authored storage, not byte identity for
// unobserved native padding. Output is passed directly and never cleared/copied
// by the adapter. The engine may temporarily change wire transform field+40;
// the logical input is separate. Partial output writes remain on exceptions.
// No defined-byte mask or
// physical trace correctness is asserted. Source controllers retain their
// explicit backend/initialization contracts. Objects/inputs must remain valid
// and unsynchronized throughout the call. Current vtable entries are reread.
#endif
} // namespace fc
