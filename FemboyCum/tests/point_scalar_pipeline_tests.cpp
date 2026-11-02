#include "fc/point_scalar.hpp"
#include "fc/point_scalar_target_gate.hpp"
#include "fc/point_scalar_loss.hpp"
#include "fc/point_scalar_exit.hpp"

#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* why) {
    if (!value) throw std::runtime_error(why);
    ++checks;
}
using Context = fc::PointScalarContext;
using Vec = fc::PointScalarBits3;
using Token = fc::PointScalarToken;
using fc::point_scalar_detail::word;
using fc::point_scalar_detail::store;
using fc::point_scalar_detail::vector;
using fc::point_scalar_detail::store_vector;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Vec xyz(float x, float y = 0, float z = 0) { return {bits(x), bits(y), bits(z)}; }
struct AfterLossFailure {};

template<class Storage> void raw_store(Storage& value, std::size_t offset, std::uint32_t data) {
    for (unsigned index = 0; index < 4; ++index) value[offset + index] = static_cast<std::uint8_t>(data >> (index * 8));
}
template<class Storage> std::uint32_t raw_word(const Storage& value, std::size_t offset) {
    return static_cast<std::uint32_t>(value[offset]) | (static_cast<std::uint32_t>(value[offset + 1]) << 8) |
        (static_cast<std::uint32_t>(value[offset + 2]) << 16) | (static_cast<std::uint32_t>(value[offset + 3]) << 24);
}

// Controlled engine/parameter/math data only. Every controller hook below calls
// the actual authored outer/gate/loss/exit implementation. These fixtures do not
// supply a native game trace/CRT binding or claim physical damage accuracy.
struct Pipeline final : fc::PointScalarEffects, fc::PointScalarTargetGateEffects,
    fc::PointScalarLossEffects, fc::PointScalarExitEffects {
    Context& context;
    bool early_fraction_one{}, throw_after_loss{};
    unsigned primary_calls{}, gate_calls{}, loss_calls{}, finder_calls{}, exit_trace_calls{}, contents_calls{};
    std::vector<Vec> primary_ends, primary_origins;
    std::vector<double> exponents;
    std::vector<std::uint32_t> loss_inputs, loss_outputs, exit_bounds;
    std::vector<fc::PointScalarExitTraceRequest> exit_requests;
    explicit Pipeline(Context& state) : context(state) {}
    [[noreturn]] static void unexpected() { throw std::runtime_error("fixture reached an unconfigured external dependency"); }

    std::uint32_t read_word(Token object, std::uint32_t offset) override {
        if (object == 0x200000u) {
            switch (offset) {
            case 0xF0: return 100;
            case 0x10C: return bits(40);
            case 0x110: return bits(1);
            case 0x100: return bits(3);
            default: break;
            }
        }
        if ((object == 10 || object == 20) && offset == 0x58) return bits(1);
        unexpected();
    }
    fc::PointScalarBits2 read_pair(Token, std::uint32_t) override { unexpected(); }
    void trace_primary(Context& actual, Vec& end, std::uint32_t mask, Token filter) override {
        check(&actual == &context && mask == 0x0600400Bu && filter == 0x500000u, "primary trace ABI projection differs");
        primary_ends.push_back(end); primary_origins.push_back(vector(actual, 0x2C));
        ++primary_calls;
        check(primary_calls <= 2, "unexpected third primary trace");
        for (std::size_t offset = 0x44; offset < 0x98; ++offset) actual[offset] = 0;
        store_vector(actual, 0x50, xyz(primary_calls == 1 ? 10.0f : 20.0f));
        store(actual, 0x70, primary_calls == 1 ? bits(early_fraction_one ? 1.0f : 0.25f) : bits(0.2f));
        actual[0x84] = 5; actual[0x85] = 0;
        store(actual, 0x90, primary_calls == 1 ? 0x300000u : 0x100000u);
    }
    void trace_without_target(Context&, Vec&, std::uint32_t, Token) override { unexpected(); }
    std::int32_t entity_index(Token entity) override { check(entity == 0x100000u, "direct entity-index query used wrong target"); return 1; }
    std::int32_t maximum_entity_index() override { return 64; }
    bool target_gate(Context& actual, Vec& saved, Vec& end, std::uint32_t accumulated,
                     std::uint32_t retained, const fc::PointScalarTarget& target) override {
        ++gate_calls; check(&actual == &context, "gate received copied context");
        const fc::PointScalarTargetGateInputs inputs{&saved, &end, accumulated, retained,
            {target[0], target[1], target[2]}, target[3]};
        return fc::apply_point_scalar_target_gate(actual, inputs, *this);
    }
    std::uint32_t attenuation_base_bits(Token object) override { return read_word(object, 0x110); }
    std::uint32_t pow_to_binary32(double base, double exponent) override { return pow_return_bits(base, exponent); }
    std::uint32_t pow_return_bits(double base, double exponent) override {
        check(base == 1.0 && std::isfinite(exponent), "pow fixture requires finite exponent and base one");
        exponents.push_back(exponent);
        return bits(1); // Explicit exact mathematical fixture pow(1, finite)=1.
    }
    bool environment_matches(fc::PointScalarEnvironment) override { return true; }
    Token surface_data(std::int32_t index) override { check(index == 5, "outer surface index differs"); return 10; }
    bool apply_loss(Context& actual, Token surface) override {
        ++loss_calls; check(&actual == &context && surface == 10, "loss received copied context/surface");
        loss_inputs.push_back(word(actual, 0x20));
        const auto result = fc::apply_point_scalar_loss_ordinary(actual, surface, *this);
        loss_outputs.push_back(word(actual, 0x20));
        if (throw_after_loss) throw AfterLossFailure{};
        return result;
    }
    std::uint32_t bounds_offset() override { unexpected(); }
    std::uint32_t origin_offset() override { unexpected(); }
    fc::PointScalarTraceBytes trace_actor(const fc::PointScalarActorRay&, std::uint32_t, Token) override { unexpected(); }
    std::uint32_t factor_return_bits(Token, std::uint32_t, std::uint32_t) override { unexpected(); }
    std::uint32_t adjust_return_bits(Token, std::uint32_t, std::uint32_t, std::uint32_t) override { unexpected(); }

    std::uint32_t penetration_bits(Token weapon) override { return read_word(weapon, 0x100); }
    std::uint16_t surface_material(Token surface) override { check(surface == 10 || surface == 20, "loss material used wrong surface"); return 71; }
    std::uint32_t surface_modifier_bits(Token surface) override { return read_word(surface, 0x58); }
    bool actor_matches(Token, Token) override { unexpected(); }
    bool environment_matches(fc::PointScalarLossEnvironment) override { return true; }
    std::uint32_t material_convar_bits() override { unexpected(); }
    Token secondary_convar() override { unexpected(); }
    std::uint32_t secondary_convar_bits(Token) override { unexpected(); }
    bool find_exit(Context& actual, const fc::PointScalarLossExitRequest& request,
                   fc::PointScalarLossExitTrace& output) override {
        ++finder_calls; check(&actual == &context, "exit adapter copied context");
        check(request.start == vector(actual, 0x50) && request.direction == vector(actual, 0x38), "loss exit request snapshots differ from live fields at call");
        exit_bounds.push_back(request.bound_bits);
        fc::PointScalarExitTrace raw;
        raw.fill(0xCD); // Explicit incoming scratch fixture, not native zeroing.
        for (unsigned index = 0; index < 3; ++index) raw_store(raw, 0x0C + index * 4, output.endpoint[index]);
        if (output.surface_index) {
            const auto value = static_cast<std::uint16_t>(*output.surface_index);
            raw[0x40] = static_cast<std::uint8_t>(value); raw[0x41] = static_cast<std::uint8_t>(value >> 8);
        }
        const auto before_traces = exit_trace_calls;
        const auto found = fc::find_point_scalar_exit_ordinary(actual,
            fc::PointScalarVectorView(actual.data() + 0x50, 12),
            fc::PointScalarVectorView(actual.data() + 0x38, 12), raw, request.bound_bits, *this);
        output.endpoint = {raw_word(raw, 0x0C), raw_word(raw, 0x10), raw_word(raw, 0x14)};
        // This fixture's trace supplies every raw cell. A path without an actual
        // trace retains the optional incoming seed rather than inventing one.
        if (exit_trace_calls != before_traces) {
            const auto value = static_cast<std::uint16_t>(raw[0x40] | (static_cast<std::uint16_t>(raw[0x41]) << 8));
            output.surface_index = std::bit_cast<std::int16_t>(value);
        }
        return found;
    }
    std::uint32_t point_contents(const Vec&, std::uint32_t, Token) override { unexpected(); }
    Token exit_surface(std::int32_t index) override { check(index == -7, "exit surface index sign extension differs"); return 20; }

    bool environment_matches(fc::PointScalarExitEnvironment) override { return true; }
    std::uint32_t point_contents(const Vec& point, std::uint32_t mask) override {
        ++contents_calls; check(point == xyz(14) && mask == 0x0600400Bu, "real exit finder did not step four units from entry endpoint");
        return 0; // Controlled empty-space contents sample triggers a reverse trace.
    }
    Token construct_filter(Token) override { unexpected(); }
    void trace(Context& actual, const fc::PointScalarExitTraceRequest& request, fc::PointScalarExitTrace& output) override {
        ++exit_trace_calls; check(&actual == &context, "exit trace copied context");
        exit_requests.push_back(request);
        check(request.start == xyz(14) && request.end == xyz(10) && request.mask == 0x0600400Bu &&
            request.filter_kind == fc::PointScalarExitFilter::Context && request.filter_token == 0x500000u,
            "real exit trace direction/filter/mask differs");
        output.fill(0); // Fully specified authored trace result, not a controller result.
        raw_store(output, 0x0C, bits(14)); raw_store(output, 0x2C, bits(0.5f));
        output[0x40] = 0xF9; output[0x41] = 0xFF; // Signed surface index -7.
    }
    Token entity_at_zero() override { unexpected(); }
    Token class_name(Token) override { unexpected(); }
    std::uint32_t class_word(Token, std::size_t) override { unexpected(); }
    std::uint8_t entity_check(Token) override { unexpected(); }
};

Context initial_context() {
    Context result{};
    store(result, 0, 0x400000u); store(result, 4, 0x100000u); store(result, 8, 0x200000u);
    result[0x18] = 1; result[0x1B] = 1;
    store(result, 0x28, bits(100)); store_vector(result, 0x38, xyz(1));
    return result;
}
std::uint32_t run(Context& context, Pipeline& pipeline) {
    const fc::PointScalarTarget target{bits(20), 0, 0, 1};
    return fc::calculate_point_scalar_ordinary(context, 0x500000u, target, pipeline);
}
void connected_exit_loss_then_direct_target() {
    auto context = initial_context(); Pipeline pipeline(context);
    check(run(context, pipeline) == 0x42BB0E39u, "connected scalar did not return exact post-loss scalar");
    check(pipeline.primary_calls == 2 && pipeline.gate_calls == 1 && pipeline.loss_calls == 1 &&
        pipeline.finder_calls == 1 && pipeline.exit_trace_calls == 1 && pipeline.contents_calls == 1,
        "pipeline did not traverse all four real controllers");
    check(pipeline.primary_ends == std::vector<Vec>{xyz(40), xyz(44)} && pipeline.primary_origins == std::vector<Vec>{xyz(0), xyz(14)},
        "post-exit live origin/retained-range endpoint recurrence differs");
    check(pipeline.loss_inputs == std::vector<std::uint32_t>{bits(100)} && pipeline.loss_outputs == std::vector<std::uint32_t>{0x42BB0E39u},
        "real material/thickness loss result differs");
    check(pipeline.exit_bounds == std::vector<std::uint32_t>{0x42A530D8u}, "real loss did not supply derived exit bound");
    check(word(context, 0x20) == 0x42BB0E39u && vector(context, 0x2C) == xyz(14) && word(context, 0x10) == 3,
        "successful loss scalar/origin/pass writes were lost");
    check(word(context, 0x14) == 2 && vector(context, 0x98) == xyz(10) && vector(context, 0xA4) == xyz(20),
        "outer endpoint ring order differs across loss/direct paths");
    check(pipeline.exponents == std::vector<double>{static_cast<double>(std::bit_cast<float>(0x3CA3D70Bu)),
        static_cast<double>(std::bit_cast<float>(0x3D03126Fu))}, "outer accumulated-distance pow exponents differ");
}
void real_gate_early_fraction_one() {
    auto context = initial_context(); Pipeline pipeline(context); pipeline.early_fraction_one = true;
    check(run(context, pipeline) == 0xBF800000u && word(context, 0x20) == 0xBF800000u,
        "real gate fraction-one path failed to return scalar minus one");
    check(pipeline.primary_calls == 1 && pipeline.gate_calls == 1 && pipeline.loss_calls == 0 && pipeline.exit_trace_calls == 0 &&
        pipeline.exponents.empty(), "real gate early return continued into attenuation/loss");
    check(word(context, 0x14) == 0 && word(context, 0x10) == 4 && vector(context, 0x2C) == xyz(0),
        "early target gate fabricated ring/loss writes");
}
void exception_after_real_loss_retains_writes() {
    auto context = initial_context(); Pipeline pipeline(context); pipeline.throw_after_loss = true;
    bool caught{};
    try { (void)run(context, pipeline); } catch (const AfterLossFailure&) { caught = true; }
    check(caught && pipeline.loss_calls == 1 && pipeline.finder_calls == 1 && pipeline.exit_trace_calls == 1 && pipeline.primary_calls == 1,
        "post-loss exception was swallowed or did not follow actual controllers");
    check(word(context, 0x20) == 0x42BB0E39u && vector(context, 0x2C) == xyz(14) && word(context, 0x10) == 3,
        "post-loss exception rolled back actual scalar/origin/pass writes");
    check(word(context, 0x14) == 1 && vector(context, 0x98) == xyz(10) && pipeline.exponents.size() == 1,
        "post-loss exception fabricated later attenuation/ring work");
}
}

int main() {
    try {
        check(std::fegetround() == FE_TONEAREST, "nearest/even controls required");
        check((_mm_getcsr() & 0xFFC0u) == 0x1F80u, "masked exceptions and gradual underflow required");
        connected_exit_loss_then_direct_target(); real_gate_early_fraction_one(); exception_after_real_loss_retains_writes();
        std::cout << "point scalar connected pipeline checks: " << checks << '\n'; return 0;
    } catch (const std::exception& error) { std::cerr << "pipeline test failed: " << error.what() << '\n'; }
    catch (...) { std::cerr << "pipeline test failed: unexpected exception\n"; }
    return 1;
}
