#pragma once
#include "fc/native_fmod_shared_native.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

// Authored backing and execution metadata shared by native math source joins.
// This is test-only: no original module, complete fmod result or runtime
// discovery is used. Individual instruction adapters remain separate.
namespace native_fmod_join_fixture {
using U = std::uint32_t;
using W = std::uint64_t;
inline void word(fc::CandidateStorageEffects& storage,U address,U value) {
    std::array<std::uint8_t,4> bytes{};
    for(U n=0;n<4;++n)bytes[n]=std::uint8_t(value>>(8*n));
    storage.write_bytes(address,bytes);
}
inline void seed(fc::CandidateStorageEffects& storage,
    U checker_target=0x41DA96E0u,U reporting_mode=0) {
    std::array<std::uint8_t,0x50> descriptor{};
    descriptor[0]=4;descriptor[1]='f';descriptor[2]='m';
    descriptor[3]='o';descriptor[4]='d';descriptor[0xD]=2;descriptor[0xE]=0x16;
    constexpr std::array<U,16> targets{
        0x420498D0,0x420508C0,0x42050850,0x420507D0,
        0x420507F0,0x420508C0,0x42050850,0x420507D0,
        0x42050840,0x42050840,0x42050880,0x42050840,
        0x420508C0,0x420508C0,0x42050850,0x420508C0};
    for(U n=0;n<targets.size();++n)for(U b=0;b<4;++b)
        descriptor[0x10+n*4+b]=std::uint8_t(targets[n]>>(8*b));
    storage.write_bytes(0x4216A840u,descriptor);
    constexpr std::array<std::uint8_t,16> classes{8,4,8,8,8,4,8,8,0,4,12,8,0,4,12,8};
    storage.write_bytes(0x4216BFAEu,classes);
    constexpr std::array<W,6> constants{
        0x7FEFFFFFFFFFFFFFull,0x0010000000000000ull,
        0xC098000000000000ull,0x4098000000000000ull,
        0x7FF0000000000000ull,0};
    for(U n=0;n<constants.size();++n){
        std::array<std::uint8_t,8> bytes{};
        for(U b=0;b<8;++b)bytes[b]=std::uint8_t(constants[n]>>(8*b));
        storage.write_bytes(0x4216A5E0u+n*8,bytes);
    }
    constexpr std::array<std::uint8_t,10> indefinite{0,0,0,0,0,0,0,0xC0,0xFF,0xFF};
    storage.write_bytes(0x4216BF80u,indefinite);
    word(storage,0x42528B58u,reporting_mode);
    word(storage,0x42529000u,checker_target);
}

struct OriginSite {U evidence;std::uint16_t opcode;};
// Exact encoded FOP values for the46 computational sites. The execution PC
// below is an explicitly authored relocated image mapping, never a default
// production mapping or an inferred host instruction pointer.
inline constexpr std::array<OriginSite,46> origin_sites{{
    {0x4204885Au,0x595u},
    {0x420488E6u,0x505u},
    {0x420488ECu,0x1C9u},
    {0x420488EEu,0x1FDu},
    {0x420488F0u,0x5D9u},
    {0x420488F2u,0x1C0u},
    {0x420488F4u,0x1E1u},
    {0x420488F6u,0x41Du},
    {0x42048902u,0x40Du},
    {0x42048914u,0x505u},
    {0x4204891Au,0x1C9u},
    {0x4204891Cu,0x1FDu},
    {0x4204891Eu,0x5D9u},
    {0x42048920u,0x1C0u},
    {0x42048922u,0x1E1u},
    {0x42048924u,0x41Du},
    {0x42048930u,0x40Du},
    {0x42048968u,0x55Du},
    {0x42048990u,0x545u},
    {0x420489FCu,0x36Du},
    {0x42048A01u,0x545u},
    {0x420498D0u,0x1C9u},
    {0x420498D2u,0x1F8u},
    {0x420498DBu,0x5D9u},
    {0x42050752u,0x1E5u},
    {0x42050768u,0x1C9u},
    {0x42050770u,0x1E5u},
    {0x42050779u,0x1C9u},
    {0x420507D0u,0x5D8u},
    {0x420507F0u,0x5D8u},
    {0x420507F2u,0x5D8u},
    {0x420507F4u,0x1EEu},
    {0x420507FAu,0x1E0u},
    {0x42050840u,0x1C9u},
    {0x42050850u,0x3BDu},
    {0x42050856u,0x3ADu},
    {0x42050875u,0x6C1u},
    {0x42050880u,0x3BDu},
    {0x42050886u,0x3ADu},
    {0x42050895u,0x1C9u},
    {0x42050897u,0x3BDu},
    {0x4205089Du,0x3ADu},
    {0x420508BCu,0x6C1u},
    {0x420508C0u,0x5D8u},
    {0x420508C2u,0x5D8u},
    {0x420508C4u,0x32Du},
}};
class Origins final : public fc::NativeFmodSharedNativeOrigins {
public:
    U virtual_image_base=0x73000000u;
    std::uint16_t code_selector=0x33,data_selector=0x2B;
    bool mapped=true;
    std::optional<U> missing;
    mutable std::vector<U> queries;
    fc::CandidateNativeFpInstructionOrigin value(U site) const {
        if(missing==site)throw fc::UnsupportedCandidateNativeAbiPath("missing authored fmod execution origin");
        const auto found=std::find_if(origin_sites.begin(),origin_sites.end(),
            [site](const auto& entry){return entry.evidence==site;});
        if(found==origin_sites.end())throw fc::UnsupportedCandidateNativeAbiPath("unexpected computational fmod origin site");
        fc::CandidateNativeFpInstructionOrigin result{};
        if(mapped){
            result.virtual_instruction=virtual_image_base+(site-0x412A0000u);
            result.code_selector=code_selector;result.data_selector=data_selector;
            result.x87_opcode=found->opcode;
        }
        return result;
    }
    fc::CandidateNativeFpInstructionOrigin origin_for_x87_instruction(U site) const override {
        queries.push_back(site);return value(site);
    }
};
inline bool handles_x87(fc::CandidateNativeFpOpcode op) {
    using O=fc::CandidateNativeFpOpcode;
    switch(op){
    case O::Fnstcw:case O::Wait:case O::Fldcw:case O::FnstswAx:
    case O::Fld64:case O::Fst64:case O::Fstp64:case O::Fstp32:
    case O::FxchSt:case O::FstpSt:case O::Fld80:case O::Fstp80:
    case O::FnstswMemory16:case O::FldSt:case O::Fldz:case O::Fabs:
    case O::Fchs:case O::Fscale:case O::Fxam:case O::Fprem:
    case O::Fcomp64:case O::Fmul64:case O::FaddpSt:return true;
    default:return false;
    }
}
}
