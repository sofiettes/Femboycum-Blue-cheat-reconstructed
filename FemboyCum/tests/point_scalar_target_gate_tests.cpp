#include "fc/point_scalar_target_gate.hpp"

#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <emmintrin.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
unsigned checks{};
void check(bool value, const char* why) {
    if (!value) throw std::runtime_error(why);
    ++checks;
}
struct Failure {};
using Context = fc::PointScalarContext;
using Vec = fc::PointScalarBits3;
using Inputs = fc::PointScalarTargetGateInputs;
using fc::point_scalar_detail::word;
using fc::point_scalar_detail::store;
using fc::point_scalar_detail::store_vector;
double widened(std::uint32_t bits) { return static_cast<double>(std::bit_cast<float>(bits)); }

struct Effects final : fc::PointScalarTargetGateEffects {
    Context& context;
    std::vector<std::string> trace;
    std::uint32_t base{0x3F000000u}, factor{0x3F000000u};
    double seen_base{}, seen_exponent{};
    std::uint32_t seen_object{};
    bool fail_base{}, fail_pow{}, mutate_base{}, mutate_pow{};
    explicit Effects(Context& value) : context(value) {}
    std::uint32_t attenuation_base_bits(fc::PointScalarToken object) override {
        trace.push_back("base"); seen_object = object;
        if (mutate_base) { store(context, 0x20, 0x40400000u); store_vector(context, 0x2C, {0x7FC12345u, 0x7FC12345u, 0x7FC12345u}); }
        if (fail_base) throw Failure{};
        return base;
    }
    std::uint32_t pow_to_binary32(double value, double exponent) override {
        trace.push_back("pow"); seen_base = value; seen_exponent = exponent;
        if (mutate_pow) store(context, 0x20, 0x40E00000u);
        if (fail_pow) throw Failure{};
        return factor;
    }
};
struct Fixture {
    Context context{};
    Vec saved{}, end{0x3F800000u, 0, 0};
    Inputs inputs;
    Effects effects;
    Fixture() : inputs{&saved, &end, 0, 0x3F800000u, end, 1}, effects(context) {
        for (std::size_t index = 0; index < context.size(); ++index)
            context[index] = static_cast<std::uint8_t>(index * 37u + 11u);
        context[0x1B] = 1;
        store(context, 4, 0x12340000u); store(context, 8, 0x56780000u);
        store(context, 0x20, 0x41200000u); store(context, 0x28, 0x3F800000u);
        store_vector(context, 0x2C, {0, 0, 0}); store_vector(context, 0x50, {0, 0, 0});
        store(context, 0x70, 0x3F000000u); store(context, 0x90, 0x12340000u);
    }
    bool run() { return fc::apply_point_scalar_target_gate(context, inputs, effects); }
};
void check_other_bytes(const Context& before, const Context& after) {
    for (std::size_t index = 0; index < before.size(); ++index)
        if (index < 0x20 || index >= 0x24) check(before[index] == after[index], "gate changed a context byte outside scalar20");
}

void ordinary_threshold_and_fallback() {
    for (const auto threshold : {0u, 0x80000000u, 0x7FC12345u, 0x7F800001u}) {
        for (const auto fraction : {0u, 0x3F000000u, 0x3F800000u, 0x3F800001u, 0x7FC54321u, 0x7F800001u}) {
            Fixture test; test.context[0x1B] = 0; test.inputs.saved_origin = nullptr; test.inputs.end = nullptr;
            store(test.context, 0x28, threshold); store(test.context, 0x70, fraction);
            const auto before = test.context;
            const bool terminal = fraction == 0x3F800000u || fraction == 0x7FC54321u || fraction == 0x7F800001u;
            check(test.run() == terminal, "zero/unordered threshold or fallback JNE differs");
            check(word(test.context, 0x20) == (terminal ? 0xBF800000u : 0x41200000u), "fallback scalar write differs");
            check(test.effects.trace.empty(), "ordinary fallback called external math");
            check_other_bytes(before, test.context);
        }
    }
    for (const auto threshold : {0x409FFFFFu, 0x40A00000u, 0x40A00001u, 0xBF800000u}) {
        Fixture test; test.context[0x1B] = 0; test.saved = {0x40400000u, 0x40800000u, 0};
        store(test.context, 0x28, threshold); test.inputs.end = nullptr;
        const auto before = test.context;
        check(test.run() == (threshold != 0x40A00001u), "ordered exact distance threshold differs");
        check(test.context == before && test.effects.trace.empty(), "unchanged true/false threshold path mutated context");
    }
    Fixture unordered; unordered.context[0x1B] = 0; unordered.saved[0] = 0x7FC12345u;
    check(!unordered.run() && unordered.effects.trace.empty(), "unordered exact distance passed JAE");
    // Native z²+(x²+y²) sqrt rounds to40958A70. Reassociation yields40958A6F.
    Fixture rounding; rounding.context[0x1B] = 0; rounding.saved = {0x4076AEC5u, 0x3F3F121Du, 0x40223894u};
    store(rounding.context, 0x28, 0x40958A70u);
    check(rounding.run() && rounding.effects.trace.empty(), "exact distance grouping/rounding changed boundary acceptance");
}

void option_and_entity_paths() {
    for (const auto flag : {std::uint8_t{0}, std::uint8_t{1}, std::uint8_t{0x80}}) {
        for (const auto option : {0u, 1u, 0x80u, 0xFFFFFF00u, 0x7F800001u, 0xFFFFFF01u}) {
            Fixture test; test.context[0x1B] = flag; test.inputs.option = option;
            test.inputs.saved_origin = nullptr;
            store(test.context, 0x28, 0);
            const bool selected = flag != 0 && (option & 0xFFu) != 0;
            check(test.run() == selected, "raw flag/option low-byte selection differs");
            check(test.effects.trace.empty() != selected, "flag/option path used wrong external math branch");
            check(word(test.context, 0x20) == (selected ? 0x40A00000u : 0x41200000u), "option upper bits contaminated scalar lanes");
        }
    }
    Fixture equal_null; store(equal_null.context, 4, 0); store(equal_null.context, 0x90, 0); equal_null.inputs.saved_origin = nullptr;
    check(equal_null.run() && equal_null.effects.trace.size() == 2, "equal null target/trace words did not bypass saved-origin distance");
    for (const auto distance : {0x3F000000u, 0x3F800000u, 0x7FC12345u}) {
        Fixture test; store(test.context, 0x90, 0x87650000u); test.saved = {distance, 0, 0};
        const bool accepted = distance == 0x3F800000u;
        check(test.run() == accepted, "selected unequal-target initial distance JB differs");
        check(test.effects.trace.empty() != accepted, "selected distance gate used wrong math path");
    }
    Fixture live_origin; live_origin.saved = {0x7FC12345u, 0, 0};
    store_vector(live_origin.context, 0x2C, {0x41200000u, 0, 0});
    live_origin.end = {0x41400000u, 0, 0}; live_origin.inputs.target_point = {0x41300000u, 0, 0};
    live_origin.inputs.retained_bits = 0x40000000u;
    check(live_origin.run() && live_origin.effects.seen_exponent == widened(0x3B03126Fu), "ratio used saved origin instead of live origin");
}

void ratio_rejection_and_degenerate_masks() {
    Fixture outside; outside.inputs.target_point = {0x40000000u, 0, 0}; const auto before = outside.context;
    check(outside.run() && word(outside.context, 0x20) == 0xBF800000u && outside.effects.trace.empty(), "ordered ratio>1 did not reject before pow");
    check_other_bytes(before, outside.context);
    for (const auto coordinate : {0x1F800000u, 0x7FC12345u, 0x7F800001u}) {
        Fixture test; test.inputs.target_point = {coordinate, 0, 0}; test.inputs.retained_bits = 0x5F800000u;
        check(test.run() && test.effects.trace.size() == 2 && test.effects.seen_exponent == 0.0,
            "subnormal/NaN squared length was not bitwise masked to zero");
    }
    for (const auto coordinate : {0x1FFFFFFFu, 0x20000000u}) {
        Fixture test; test.inputs.target_point = {coordinate, 0, 0}; test.inputs.retained_bits = 0x5F000000u;
        check(test.run() && test.effects.trace.size() == 2, "minimum-normal distance mask path did not reach pow");
        if (coordinate == 0x1FFFFFFFu) check(test.effects.seen_exponent == 0.0, "squared length below FLT_MIN was not suppressed");
        else check(std::isfinite(test.effects.seen_exponent) && test.effects.seen_exponent > 0.0019 && test.effects.seen_exponent < 0.0021,
            "squared length equal to FLT_MIN was suppressed by a strict mask comparison");
    }
    for (const auto coordinate : {0u, 0x1F800000u, 0x7FC12345u}) {
        Fixture test; test.end = {coordinate, 0, 0};
        check(test.run() && word(test.context, 0x20) == 0xBF800000u && test.effects.trace.empty(),
            "zero/subnormal/NaN end length failed to produce infinite ratio rejection");
    }
    for (const auto coordinate : {0x1FFFFFFFu, 0x20000000u}) {
        Fixture test; test.inputs.target_point = {coordinate, 0, 0}; test.inputs.retained_bits = 0x5F000000u;
        check(test.run() && test.effects.trace.size() == 2, "minimum-normal distance mask path did not reach pow");
        if (coordinate == 0x1FFFFFFFu) check(test.effects.seen_exponent == 0.0, "squared length below FLT_MIN was not suppressed");
        else check(std::isfinite(test.effects.seen_exponent) && test.effects.seen_exponent > 0.0019 && test.effects.seen_exponent < 0.0021,
            "squared length equal to FLT_MIN was suppressed by a strict mask comparison");
    }
    for (const auto coordinate : {0u, 0x1F800000u, 0x7FC12345u}) {
        Fixture test; test.end = {coordinate, 0, 0}; test.inputs.target_point = test.end;
        check(test.run() && test.effects.trace.size() == 2 && std::isnan(test.effects.seen_exponent),
            "zero-over-zero refined ratio did not reach pow as unordered");
    }
    Fixture infinite; infinite.inputs.target_point = {0x7F800000u, 0, 0};
    check(infinite.run() && infinite.effects.trace.size() == 2 && std::isnan(infinite.effects.seen_exponent),
        "infinite squared length refinement was replaced with mathematical sqrt");
}

void attenuation_rounding_and_callback_mutations() {
    struct Case { std::uint32_t retained, accumulated, exponent; };
    constexpr Case cases[]{{0x3F800001u, 0xBF800000u, 0x2F83126Fu}, {0x4B800000u, 0x3F800000u, 0x4703126Fu}};
    for (const auto& data : cases) {
        Fixture test; test.inputs.retained_bits = data.retained; test.inputs.accumulated_bits = data.accumulated;
        test.effects.base = 0x3F7FFFFFu; test.effects.factor = 0x3EAAAAABu; store(test.context, 0x20, 0x3F800001u);
        const auto before = test.context;
        check(test.run(), "attenuation branch returned false");
        check(test.effects.seen_base == widened(0x3F7FFFFFu) && test.effects.seen_exponent == widened(data.exponent),
            "ratio/R/T/exponent binary32 rounding or separate double widening differs");
        check(test.effects.seen_object == 0x56780000u && test.effects.trace == std::vector<std::string>{"base", "pow"}, "object/pow argument/call order differs");
        check(word(test.context, 0x20) == 0x3EAAAAACu, "current*factor multiplication rounding differs");
        check_other_bytes(before, test.context);
    }
    Fixture changed; changed.effects.mutate_base = changed.effects.mutate_pow = true;
    check(changed.run() && word(changed.context, 0x20) == 0x40600000u, "current scalar was cached before pow mutation");
    check(changed.effects.seen_exponent == widened(0x3B03126Fu), "base callback mutation changed already-cached ratio geometry");
    Fixture negative; store(negative.context, 0x20, 0xC0000000u);
    check(negative.run() && word(negative.context, 0x20) == 0xBF800000u, "gate invented a scalar positivity rejection");
    Fixture nan_factor; nan_factor.effects.factor = 0x7FC54321u;
    check(nan_factor.run() && word(nan_factor.context, 0x20) == 0x7FC54321u, "narrowed raw NaN pow factor was replaced or rejected");
    Fixture negative_zero; negative_zero.effects.factor = 0x80000000u;
    check(negative_zero.run() && word(negative_zero.context, 0x20) == 0x80000000u, "signed zero factor bits were lost");
}

void exceptions_and_lazy_null_pointers() {
    for (const bool pow_failure : {false, true}) {
        Fixture test; test.effects.mutate_base = true; test.effects.mutate_pow = true;
        test.effects.fail_base = !pow_failure; test.effects.fail_pow = pow_failure;
        bool caught{};
        try { (void)test.run(); } catch (const Failure&) { caught = true; }
        check(caught && test.effects.trace.back() == (pow_failure ? "pow" : "base"), "backend exception swallowed or calls continued");
        check(word(test.context, 0x20) == (pow_failure ? 0x40E00000u : 0x40400000u), "backend mutation was restored or followed by fabricated scalar store");
    }
    for (const bool selected : {false, true}) {
        Fixture test; test.context[0x1B] = selected ? 1 : 0;
        if (selected) test.inputs.end = nullptr;
        else test.inputs.saved_origin = nullptr;
        const auto before = test.context;
        bool caught{};
        try { (void)test.run(); } catch (const fc::UnsupportedPointScalarTargetGatePath&) { caught = true; }
        check(caught && test.context == before && test.effects.trace.empty(), "used null pointer was fabricated into a successful gate");
    }
    Fixture selected_nan; store(selected_nan.context, 0x90, 0x87650000u); store(selected_nan.context, 0x28, 0x7FC12345u);
    selected_nan.inputs.saved_origin = nullptr;
    bool caught{};
    try { (void)selected_nan.run(); } catch (const fc::UnsupportedPointScalarTargetGatePath&) { caught = true; }
    check(caught, "selected unequal-target path checked NaN threshold before required distance read");
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "round-to-nearest is required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked exceptions/gradual underflow are required");
        ordinary_threshold_and_fallback(); option_and_entity_paths(); ratio_rejection_and_degenerate_masks();
        attenuation_rounding_and_callback_mutations(); exceptions_and_lazy_null_pointers();
        std::cout << "point scalar target gate checks: " << checks << '\n';
        return 0;
    } catch (const std::exception& error) { std::cerr << "target gate test failed: " << error.what() << '\n'; }
    catch (...) { std::cerr << "target gate test failed: unexpected exception\n"; }
    return 1;
}
