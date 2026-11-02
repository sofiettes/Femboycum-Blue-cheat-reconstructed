#include "fc/target_feedback_collection.hpp"

#include <bit>
#include <emmintrin.h>

namespace fc {
namespace {
using Lane = __m128;
Lane scalar(std::uint32_t value) noexcept {
    return _mm_castsi128_ps(_mm_cvtsi32_si128(std::bit_cast<std::int32_t>(value)));
}
std::uint32_t bits(Lane value) noexcept {
    return std::bit_cast<std::uint32_t>(_mm_cvtsi128_si32(_mm_castps_si128(value)));
}
double widen(std::uint32_t value) noexcept {
    return _mm_cvtsd_f64(_mm_cvtss_sd(_mm_setzero_pd(),scalar(value)));
}
Lane remainder(Lane value,TargetFeedbackCollectionEffects& effects) {
    const auto saved=bits(value);
    if(effects.classify_float_bits(saved)==2) value=_mm_setzero_ps();
    else if(effects.classify_float_bits(saved)==1) value=_mm_setzero_ps();
    return scalar(effects.fmod_return_bits(widen(bits(value)),360.0));
}
Lane wrap(Lane value,bool constant_first) noexcept {
    const auto minus360=scalar(0xC3B40000u),plus360=scalar(0x43B40000u);
    auto adjusted=constant_first?_mm_add_ss(minus360,value):_mm_add_ss(value,minus360);
    const auto upper=_mm_cmplt_ss(scalar(0x43340000u),value);
    adjusted=_mm_and_ps(adjusted,upper);
    auto result=_mm_or_ps(_mm_andnot_ps(upper,value),adjusted);
    adjusted=constant_first?_mm_add_ss(plus360,result):_mm_add_ss(result,plus360);
    const auto lower=_mm_cmplt_ss(result,scalar(0xC3340000u));
    return _mm_or_ps(_mm_andnot_ps(lower,result),_mm_and_ps(adjusted,lower));
}
bool exceeds_angle(Lane difference,TargetFeedbackCollectionEffects& effects) {
    const auto normalized=wrap(remainder(difference,effects),false);
    const auto absolute=_mm_and_ps(normalized,_mm_castsi128_ps(_mm_set1_epi32(0x7FFFFFFF)));
    return (_mm_movemask_ps(_mm_cmpgt_ss(absolute,scalar(0x420C0000u)))&1)!=0;
}
bool same_flags(std::uint32_t entry,std::uint32_t current,TargetFeedbackCollectionEffects& effects) {
    const auto flags=effects.read_word(current+0xB0u);
    if(effects.read_byte(entry+0x1Cu)!=((flags>>6)&1u)) return false;
    return effects.read_byte(entry+0x1Bu)==((flags>>5)&1u);
}
void append(TargetFeedbackPointerVector& output,std::uint32_t entry,
    TargetFeedbackCollectionEffects& effects) {
    const auto position=output.end;
    if(position==output.capacity) effects.grow_pointer_vector_412f0f50(output,position,entry);
    else {
        effects.write_word(position,entry);
        output.end+=4u;
    }
}
struct RingSnapshot { std::uint32_t descriptor_cell,start,count; };
template<class Predicate>
void scan(TargetFeedbackPointerVector& output,RingSnapshot ring,
    TargetFeedbackCollectionEffects& effects,Predicate accepts) {
    for(auto remaining=ring.count;remaining!=0;--remaining,++ring.start) {
        const auto descriptor=effects.read_word(ring.descriptor_cell);
        const auto array=effects.read_word(descriptor+4u);
        const auto capacity=effects.read_word(descriptor+8u);
        const auto entry=effects.read_word(array+(((capacity-1u)&ring.start)*4u));
        if(accepts(entry)) append(output,entry,effects);
    }
}
}

UnsupportedTargetFeedbackCollectionPath::UnsupportedTargetFeedbackCollectionPath(const char* reason)
    : std::runtime_error(reason) {}

void collect_target_feedback_ordinary(std::uint32_t slot,TargetFeedbackPointerVector& output,
    std::uint32_t current,std::uint32_t optional,TargetFeedbackCollectionEffects& effects) {
    if(output.begin!=output.end) output.end=output.begin;
    const auto mode=effects.read_word(current+0x80u);
    const auto initial_flags=effects.read_word(current+0xB0u);
    const auto actor=effects.local_actor();
    if(actor!=0&&actor<=0x3FFFFu)
        throw UnsupportedTargetFeedbackCollectionPath("low actor pointer enters unsupported native collector path");
    const auto origin=effects.origin_offset();
    auto dx=scalar(effects.read_word(actor+origin));
    auto dy=scalar(effects.read_word(actor+origin+4u));
    dx=_mm_sub_ss(dx,scalar(effects.read_word(current)));
    dy=_mm_sub_ss(dy,scalar(effects.read_word(current+4u)));
    auto yaw=scalar(effects.atan2_return_bits(widen(bits(dy)),widen(bits(dx))));
    yaw=_mm_mul_ss(yaw,scalar(0x42652EE0u));
    yaw=wrap(remainder(yaw,effects),true);
    const auto first_delta=wrap(remainder(_mm_sub_ss(scalar(effects.read_word(current+0x68u)),yaw),effects),true);
    const auto second_remainder=remainder(_mm_sub_ss(scalar(effects.read_word(current+0x60u)),yaw),effects);

    if(optional!=0&&effects.read_word(optional)!=0) {
        auto count=effects.read_word(slot+0x30u);
        if(count!=0) {
            const auto cell=effects.read_word(slot+0x20u);
            const auto start=effects.read_word(slot+0x2Cu);
            scan(output,{cell,start,count},effects,[&](std::uint32_t entry) {
                if(effects.read_byte(entry+0x34u)==0||!same_flags(entry,current,effects)) return false;
                return !exceeds_angle(_mm_sub_ss(scalar(effects.read_word(entry+0x20u)),first_delta),effects);
            });
        }
        if(output.begin!=output.end) return;
        count=effects.read_word(slot+0x30u);
        if(count==0) return;
        const auto cell=effects.read_word(slot+0x20u);
        const auto start=effects.read_word(slot+0x2Cu);
        scan(output,{cell,start,count},effects,[&](std::uint32_t entry) {
            return effects.read_byte(entry+0x34u)!=0&&same_flags(entry,current,effects);
        });
        return;
    }
    const auto cell=effects.read_word(slot+0x20u);
    const auto start=effects.read_word(slot+0x2Cu);
    const auto count=effects.read_word(slot+0x30u);
    if((initial_flags&1u)!=0) {
        scan(output,{cell,start,count},effects,[&](std::uint32_t entry) {
            return effects.read_byte(entry+0x18u)!=0&&same_flags(entry,current,effects);
        });
        return;
    }
    if((mode&1u)==0) {
        scan(output,{cell,start,count},effects,[&](std::uint32_t entry) {
            if(effects.read_byte(entry+0x19u)==0||!same_flags(entry,current,effects)) return false;
            return !exceeds_angle(_mm_sub_ss(scalar(effects.read_word(entry+0x20u)),first_delta),effects);
        });
        return;
    }
    if(count==0) return;
    const auto second_delta=wrap(second_remainder,true);
    bool reached_second_angle=false;
    scan(output,{cell,start,count},effects,[&](std::uint32_t entry) {
        const auto flag18=effects.read_byte(entry+0x18u);
        const auto flag19=effects.read_byte(entry+0x19u);
        if((flag18|flag19)!=0||!same_flags(entry,current,effects)) return false;
        if(exceeds_angle(_mm_sub_ss(scalar(effects.read_word(entry+0x20u)),first_delta),effects)) return false;
        const auto rejected=exceeds_angle(_mm_sub_ss(scalar(effects.read_word(entry+0x24u)),second_delta),effects);
        reached_second_angle=true;
        return !rejected;
    });
    if(output.begin!=output.end||!reached_second_angle) return;
    const auto fallback_count=effects.read_word(slot+0x30u);
    if(fallback_count==0) return;
    const auto fallback_cell=effects.read_word(slot+0x20u);
    const auto fallback_start=effects.read_word(slot+0x2Cu);
    scan(output,{fallback_cell,fallback_start,fallback_count},effects,[&](std::uint32_t entry) {
        const auto flag18=effects.read_byte(entry+0x18u);
        const auto flag19=effects.read_byte(entry+0x19u);
        if((flag18|flag19)!=0||!same_flags(entry,current,effects)) return false;
        return !exceeds_angle(_mm_sub_ss(scalar(effects.read_word(entry+0x20u)),first_delta),effects);
    });
}

} // namespace fc
