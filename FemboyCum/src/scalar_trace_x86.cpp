#include "fc/scalar_trace_x86.hpp"
#if FC_SCALAR_TRACE_X86_SUPPORTED
#include <cstring>
#include <stdexcept>

namespace fc {
namespace {
static_assert(sizeof(void*) == 4);
using Contents = std::uint32_t (__thiscall *)(void*, const void*, std::uint32_t, void*);
using Trace = void (__thiscall *)(void*, const void*, std::uint32_t, void*, void*);
template<class Function>
Function entry(void* object, std::size_t offset) noexcept {
    const std::uint8_t* table{};
    if (!object) return nullptr;
    std::memcpy(&table,object,sizeof(table));
    if (!table) return nullptr;
    Function function{};
    std::memcpy(&function,table+offset,sizeof(function));
    return function;
}
struct alignas(16) NativeRay { std::array<std::uint8_t,0x50> bytes{}; };
static_assert(sizeof(NativeRay)==0x50 && alignof(NativeRay)==16);
NativeRay encode(const PointScalarActorRay& ray) noexcept {
    NativeRay result;
    const auto put=[&](std::size_t offset,const auto& value) {
        std::memcpy(result.bytes.data()+offset,&value,sizeof(value));
    };
    put(0,ray.start);put(0x10,ray.delta);put(0x20,ray.start_offset);put(0x30,ray.extents);
    put(0x40,ray.transform_token);
    result.bytes[0x44]=ray.is_ray;result.bytes[0x45]=ray.swept;
    return result;
}
void require_output(std::span<std::uint8_t> output) {
    if(output.size()<ScalarTraceX86::trace_bytes)
        throw std::invalid_argument("native scalar trace requires 0x54 writable output bytes");
}
}

ScalarTraceX86::ScalarTraceX86(void* engine_trace) : engine_trace_(engine_trace) {
    if(!entry<Contents>(engine_trace_,contents_offset) ||
       !entry<Trace>(engine_trace_,clip_entity_offset) || !entry<Trace>(engine_trace_,trace_offset))
        throw std::invalid_argument("matching native scalar trace interface entries are required");
}

std::uint32_t ScalarTraceX86::point_contents(const PointScalarBits3& point,std::uint32_t mask,
                                           PointScalarToken* entity_output) {
    const auto function=entry<Contents>(engine_trace_,contents_offset);
    if(!function)throw std::invalid_argument("native point contents entry is missing");
    alignas(16) const std::array<std::uint32_t,4> input{point[0],point[1],point[2],0};
    return function(engine_trace_,input.data(),mask,entity_output);
}

void ScalarTraceX86::trace_ray(const PointScalarActorRay& ray,std::uint32_t mask,
                              PointScalarToken filter,std::span<std::uint8_t> output) {
    require_output(output);
    const auto function=entry<Trace>(engine_trace_,trace_offset);
    if(!function)throw std::invalid_argument("native trace ray entry is missing");
    auto native=encode(ray);
    function(engine_trace_,native.bytes.data(),mask,reinterpret_cast<void*>(filter),output.data());
}

void ScalarTraceX86::clip_ray_to_entity(const PointScalarActorRay& ray,std::uint32_t mask,
                                       PointScalarToken entity,std::span<std::uint8_t> output) {
    require_output(output);
    const auto function=entry<Trace>(engine_trace_,clip_entity_offset);
    if(!function)throw std::invalid_argument("native clip ray entry is missing");
    auto native=encode(ray);
    function(engine_trace_,native.bytes.data(),mask,reinterpret_cast<void*>(entity),output.data());
}
} // namespace fc
#endif
