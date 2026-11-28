#include "fc/point_scale.hpp"

#include <cfenv>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* reason) {
    ++checks; if (!value) throw std::runtime_error(reason);
}
constexpr fc::PointScalarToken actor = 0x1000, cell = 0x2000, metadata = 0x3000;
struct Failure {};
struct Effects final : fc::PointScaleEffects {
    std::uint32_t state_at = 0x80, metadata_at = 0x90, scale_at = 0xA0;
    std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t> words{
        {{actor,0x80},0},{{actor,0x90},cell},{{cell,0},metadata},
        {{metadata,0x9C},1},{{actor,0xA0},0x3F000000u}};
    std::vector<std::string> events;
    std::function<void(const std::string&)> hook;
    void event(const std::string& value) { events.push_back(value); if (hook) hook(value); }
    std::uint32_t state_offset() override { event("state-offset"); return state_at; }
    std::uint32_t metadata_offset() override { event("metadata-offset"); return metadata_at; }
    std::uint32_t scale_offset() override { event("scale-offset"); return scale_at; }
    std::uint32_t read_word(std::uint32_t object, std::uint32_t offset) override {
        event("read:" + std::to_string(object) + ":" + std::to_string(offset));
        const auto found = words.find({object,offset});
        if (found == words.end()) throw fc::UnsupportedPointScalePath("fixture input is undefined");
        return found->second;
    }
};

void branches_and_lazy_reads() {
    Effects effects;
    effects.words.erase({actor,0x90}); effects.metadata_at = 0;
    check(fc::point_scale_return_bits_ordinary(actor,effects) == 0x3F000000u,
        "state zero directly selects raw scale");
    check(effects.events == std::vector<std::string>{"state-offset","read:4096:128","scale-offset","read:4096:160"},
        "state zero does not consume metadata cache");
    for (const auto state : {1u,0x80000000u,0xFFFFFFFFu}) {
        for (const auto stop : {0u,1u,2u,3u,4u}) {
            effects = Effects{}; effects.words[{actor,0x80}] = state;
            if (stop == 0) effects.words[{actor,0x90}] = 0;
            if (stop == 1) effects.words[{cell,0}] = 0;
            if (stop == 2) effects.words[{metadata,0x9C}] = 0;
            if (stop == 3) effects.words[{metadata,0x9C}] = 0xFFFFFFFFu;
            if (stop != 4) effects.words.erase({actor,0xA0});
            check(fc::point_scale_return_bits_ordinary(actor,effects) == (stop == 4 ? 0x3F000000u : 0x3F800000u),
                "nonzero raw state and exact metadata-kind selection");
            check((effects.events.back() == "read:4096:160") == (stop == 4), "unselected scale is not read");
        }
    }
    effects = Effects{}; effects.words[{actor,0x80}] = 1; effects.metadata_at = 0;
    bool caught{};
    try { (void)fc::point_scale_return_bits_ordinary(actor,effects); }
    catch (const fc::UnsupportedPointScalePath&) { caught = true; }
    check(caught && effects.events.back() == "metadata-offset", "zero metadata cache raises only at consumed initializer");
    effects = Effects{}; effects.state_at = 0; effects.scale_at = 4;
    effects.words[{actor,0}] = 0; effects.words[{actor,4}] = 0x3F400000u;
    check(fc::point_scale_return_bits_ordinary(actor,effects) == 0x3F400000u,
        "initialized property offsets are not constrained by invented nonzero checks");
}

#if defined(_MSC_VER) && defined(_M_IX86)
std::uint32_t authored_fld_fstp(std::uint32_t value) {
    std::uint32_t output;
    __asm {
        fld dword ptr value
        fstp dword ptr output
    }
    return output;
}
#endif
void return_bits_and_failures() {
    constexpr std::pair<std::uint32_t,std::uint32_t> values[]{
        {0u,0u},{0x80000000u,0x80000000u},{1u,1u},{0x80000001u,0x80000001u},
        {0x007FFFFFu,0x007FFFFFu},{0x00800000u,0x00800000u},{0x3F800001u,0x3F800001u},
        {0x7F7FFFFFu,0x7F7FFFFFu},{0x7F800000u,0x7F800000u},{0xFF800000u,0xFF800000u},
        {0x7FC01234u,0x7FC01234u},{0xFFC05678u,0xFFC05678u},
        {0x7F801234u,0x7FC01234u},{0xFF805678u,0xFFC05678u},
        {0x7FFFFFFFu,0x7FFFFFFFu},{0xFFFFFFFFu,0xFFFFFFFFu}};
    for (const auto& [value, expected] : values) {
        Effects effects; effects.words[{actor,0xA0}] = value;
        check(fc::point_scale_return_bits_ordinary(actor,effects) == expected, "fixed scale-return bit fixtures");
        Effects raw; raw.words[{actor,0xA0}] = value;
        check(fc::point_scale_load_bits_ordinary(actor,raw) == value,
            "native MOVSS selection retains original bits before the raw local spill");
        check(fc::point_scale_fstp32_bits_ordinary(value) == expected,
            "return conversion occurs after raw local data remains observable");
#if defined(_MSC_VER) && defined(_M_IX86)
        check(expected == authored_fld_fstp(value),
            "value matches authored masked-nearest FLD DWORD FSTP DWORD");
#endif
    }
    const std::vector<std::string> order{"state-offset","read:4096:128","metadata-offset","read:4096:144",
        "read:8192:0","read:12288:156","scale-offset","read:4096:160"};
    for (const auto& stop : order) {
        Effects effects; effects.words[{actor,0x80}] = 1;
        effects.hook = [&](const std::string& value) { if (value == stop) throw Failure{}; };
        bool caught{};
        try { (void)fc::point_scale_return_bits_ordinary(actor,effects); }
        catch (const Failure&) { caught = true; }
        check(caught && effects.events.back() == stop, "external failure stops at actual read");
    }
    Effects effects; effects.words[{actor,0x80}] = 1;
    effects.hook = [&](const std::string& value) {
        if (value == "read:12288:156") { effects.scale_at = 0xB0; effects.words[{actor,0xB0}] = 0x3FC00000u; }
    };
    check(fc::point_scale_return_bits_ordinary(actor,effects) == 0x3FC00000u,
        "scale cache is read after metadata kind rather than prefetched");
}
}
int main() {
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm fninit
#endif
    std::fesetround(FE_TONEAREST); _mm_setcsr(0x1F80);
    try {
        branches_and_lazy_reads(); return_bits_and_failures();
        std::cout << "point_scale: " << checks << " checks passed\n"; return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
