#include "fc/point_worker_probe.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
using U = std::uint32_t;
unsigned checks;
struct Failure final : std::runtime_error { Failure() : std::runtime_error("fixture failure") {} };
void check(bool ok, const char* reason) { ++checks; if (!ok) throw std::runtime_error(reason); }
U bits(float value) { return std::bit_cast<U>(value); }
template<class T> U word(const T& b, std::size_t offset) {
    U result = 0; for (unsigned i = 0; i < 4; ++i) result |= static_cast<U>(b[offset+i]) << (8*i);
    return result;
}
template<class T> void put(T& b, std::size_t offset, U value) {
    for (unsigned i = 0; i < 4; ++i) b[offset+i] = static_cast<std::uint8_t>(value >> (8*i));
}
template<class T> void xyz(T& b, float x, float y, float z) {
    put(b,0,bits(x)); put(b,4,bits(y)); put(b,8,bits(z));
}
bool padding(std::size_t i) {
    return (i >= 0xC && i <= 0xF) || (i >= 0x1C && i <= 0x1F) ||
        (i >= 0x2C && i <= 0x2F) || (i >= 0x3C && i <= 0x3F) || i >= 0x46;
}
float add(float a, float b) { volatile float value = a+b; return value; }
float sub(float a, float b) { volatile float value = a-b; return value; }
float mul(float a, float b) { volatile float value = a*b; return value; }

struct Fixture final : fc::PointWorkerProbeBindings, fc::PointWorkerProbeTraceEffects,
    fc::WrapperInstructionOperands {
    static constexpr U lower_token=0x100000,upper_token=0x200000,output_token=0x300000,peb_token=0x400000;
    std::array<std::uint8_t,16> context{};
    std::array<std::uint8_t,12> start{},end{},lower{},upper{};
    std::array<std::uint8_t,0x54> output{};
    fc::ProbeRayBytes ray{},captured{};
    std::array<U,5> environment{0x20,0,0,0,0};
    std::vector<std::string> events;
    std::function<void()> trace_hook;
    std::function<fc::PointWorkerProbeVectorView(U)> bind_vector;
    U expected_filter=0xFEDCBA98u,fail_vector{},fail_environment_offset{};
    unsigned trace_calls{};
    U expected_receiver{0x53267404u},runtime_receiver{0x1234ABCDu};
    unsigned operand_calls{};
    bool missing_operand{};
    Fixture() {
        for(std::size_t i=0;i<ray.size();++i)ray[i]=static_cast<std::uint8_t>(0x80u+i);
        put(context,0,lower_token);put(context,4,upper_token);
        put(context,8,expected_filter);put(context,12,output_token);
        xyz(start,1,2,3);xyz(end,5,8,9);xyz(lower,-2,-4,123);xyz(upper,6,8,-456);
        output.fill(0x5A);
    }
    U run(U option) { return fc::probe_point_worker_ordinary(context,start,end,option,ray,*this,*this); }
    U run_baseline(U option) {
        expected_receiver=runtime_receiver;
        return fc::probe_point_worker_baseline_ordinary(context,start,end,option,ray,*this,*this,*this);
    }
    U instruction_operand_word(U cell) override {
        ++operand_calls;events.push_back("operand");
        check(cell==0x414B418Du,"probe acquired a different runtime operand cell");
        check(word(ray,0x40)==0&&ray[0x44]<=1&&ray[0x45]<=1,
            "probe acquired runtime operand before completed Ray stores");
        if(missing_operand)throw Failure{};
        return runtime_receiver;
    }
    fc::PointWorkerProbeVectorView vector_binding(U token) override {
        events.push_back("vector:"+std::to_string(token));
        if(token==fail_vector)throw Failure{};
        if(bind_vector)return bind_vector(token);
        if(token==lower_token)return lower;
        if(token==upper_token)return upper;
        throw Failure{};
    }
    fc::PointWorkerProbeTraceView trace_binding(U token) override {
        events.push_back("output:"+std::to_string(token));
        check(token==output_token,"unconsumed changed return token was resolved");return output;
    }
    U process_environment() override { events.push_back("environment");return peb_token; }
    U read_word(U object,U offset) override {
        events.push_back("read:"+std::to_string(offset));check(object==peb_token,"PEB object differs");
        if(offset==fail_environment_offset)throw Failure{};
        constexpr std::array<U,5> offsets{0xA8,0xA4,0xB8,0xBC,0x64};
        const auto found=std::find(offsets.begin(),offsets.end(),offset);
        check(found!=offsets.end(),"unexpected PEB read");
        return environment[static_cast<std::size_t>(found-offsets.begin())];
    }
    void trace_virtual14(U receiver,fc::PointWorkerProbeRayView value,U mask,U filter,
                         fc::PointWorkerProbeTraceView target) override {
        check(receiver==expected_receiver&&mask==0x0201400Bu&&filter==expected_filter,"actual trace arguments differ");
        check(target.data()==output.data(),"actual trace output binding differs");
        std::copy(value.begin(),value.end(),captured.begin());
        put(target,0,0x12345678);target[0x1C]=0x73;
        ++trace_calls;events.push_back("trace");if(trace_hook)trace_hook();
    }
};

void baseline_runtime_operand() {
    for(U option:{0u,0x100u,0xFFFFFF00u,1u,0x10001u,0xFFFFFFFFu}) {
        Fixture raw_reference,baseline;const auto seed=baseline.ray;
        raw_reference.run(option);
        check(baseline.run_baseline(option)==Fixture::output_token,
            "baseline probe output token differs");
        check(baseline.operand_calls==1&&baseline.trace_calls==1&&
            baseline.ray==raw_reference.ray&&baseline.output==raw_reference.output,
            "baseline probe changed Ray policy or acquired operand more than once");
        const auto operand=std::find(baseline.events.begin(),baseline.events.end(),"operand");
        check(operand!=baseline.events.end()&&operand!=baseline.events.begin()&&
            *(operand-1)=="read:100"&&*(operand+1)=="output:"+std::to_string(Fixture::output_token),
            "baseline operand acquisition moved across PEB reads or output binding");
        for(std::size_t i=0;i<seed.size();++i)if(padding(i))
            check(baseline.ray[i]==seed[i],"baseline probe changed retained Ray padding");
    }
    Fixture missing;missing.missing_operand=true;const auto output=missing.output;bool caught=false;
    try{missing.run_baseline(1);}catch(const Failure&){caught=true;}
    check(caught&&missing.operand_calls==1&&missing.trace_calls==0&&missing.output==output&&
        missing.events.back()=="operand"&&word(missing.ray,0)==bits(3)&&word(missing.ray,0x38)==bits(4),
        "missing runtime operand fabricated a trace receiver or lost constructed Ray");
    Fixture guard;guard.environment[0]=0x21;caught=false;
    try{guard.run_baseline(1);}catch(const fc::UnsupportedPointWorkerProbePath&){caught=true;}
    check(caught&&guard.operand_calls==0&&guard.trace_calls==0&&word(guard.ray,0x38)==bits(4),
        "failed baseline PEB guard acquired a later trace operand");
    Fixture fresh;fresh.trace_hook=[&]{put(fresh.context,12,0xDEADBEEF);fresh.runtime_receiver=0;};
    check(fresh.run_baseline(0)==0xDEADBEEF&&fresh.operand_calls==1,
        "baseline trace did not retain fresh context return or reloaded receiver");
    Fixture failed;failed.trace_hook=[&]{put(failed.context,12,0xBADF00D);throw Failure{};};caught=false;
    try{failed.run_baseline(1);}catch(const Failure&){caught=true;}
    check(caught&&failed.operand_calls==1&&failed.trace_calls==1&&
        word(failed.output,0)==0x12345678&&word(failed.context,12)==0xBADF00D&&failed.captured==failed.ray,
        "baseline trace failure rolled back output/Ray/context effects");
}

void point_and_hull_fields() {
    for(U option:{0u,0x100u,0xFFFFFF00u,1u,0x10001u,0xFFFFFFFFu}) {
        Fixture f;const auto seed=f.ray;const bool hull=(option&0xFFu)!=0;
        check(f.run(option)==Fixture::output_token&&f.trace_calls==1,"ordinary probe did not return output token");
        const std::array<U,3> start{bits(hull?3.0f:1.0f),bits(hull?4.0f:2.0f),bits(hull?7.0f:3.0f)};
        const std::array<U,3> delta{bits(4),bits(6),bits(6)};
        const std::array<U,3> extent{hull?bits(4):0u,hull?bits(6):0u,hull?bits(4):0u};
        const std::array<U,3> offset{hull?bits(-2):0u,hull?bits(-2):0u,hull?bits(-4):0u};
        for(std::size_t i=0;i<3;++i){
            check(word(f.ray,4*i)==start[i],"probe start/midpoint differs");
            check(word(f.ray,0x10+4*i)==delta[i],"probe delta differs");
            check(word(f.ray,0x20+4*i)==offset[i],"probe start offset differs");
            check(word(f.ray,0x30+4*i)==extent[i],"probe extents differ");
        }
        check(word(f.ray,0x40)==0&&f.ray[0x44]==static_cast<std::uint8_t>(!hull)&&f.ray[0x45]==1,"probe transform/flags differ");
        for(std::size_t i=0;i<f.ray.size();++i)if(padding(i))check(f.ray[i]==seed[i],"incoming Ray padding was overwritten");
        check(f.captured==f.ray&&word(f.output,0)==0x12345678&&f.output[0x1C]==0x73,"trace did not receive final working storage");
        const auto vectors=std::count_if(f.events.begin(),f.events.end(),[](const auto& e){return e.starts_with("vector:");});
        check(vectors==(hull?2:0),"bounds acquisition did not follow option low byte");
        if(hull)check(f.events[0]=="vector:"+std::to_string(Fixture::upper_token)&&
            f.events[1]=="vector:"+std::to_string(Fixture::lower_token),"upper/lower XY acquisition order differs");
    }
    Fixture ignored;put(ignored.context,0,0xDEADBEEF);put(ignored.context,4,0);ignored.run(0x80000000u);
    check(ignored.events.front()=="environment","point branch eagerly demanded bounds");
    Fixture z;put(z.lower,8,0x7F812345);put(z.upper,8,0xFF800000);z.run(1);
    check(word(z.ray,8)==bits(7)&&word(z.ray,0x38)==bits(4),"unused bound Z affected fixed-height hull");
}

void exceptional_flags_and_zero() {
    for(U delta:{0u,0x80000000u,bits(1),0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u,bits(std::ldexp(1.0f,-75)),bits(std::ldexp(1.0f,-74))}) {
        Fixture f;xyz(f.start,0,0,0);xyz(f.end,0,0,0);put(f.end,0,delta);f.run(0);
        const bool expected=delta==bits(1)||delta==0x7F800000u||delta==0xFF800000u||delta==bits(std::ldexp(1.0f,-74));
        check(f.ray[0x45]==static_cast<std::uint8_t>(expected),"raw SETNE unordered/subnormal swept flag differs");
        check(word(f.ray,0x10)==delta||(delta&0x7F800000u)==0x7F800000u,"finite delta bits changed");
    }
    for(U value:{0u,bits(1),0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u}) {
        Fixture f;put(f.upper,0,value);f.run(1);
        const bool nan=(value&0x7F800000u)==0x7F800000u&&(value&0x7FFFFFu)!=0;
        check(f.ray[0x44]==static_cast<std::uint8_t>(nan),"raw SETB unordered hull flag differs");
    }
    Fixture grouping;xyz(grouping.start,1,0,0);xyz(grouping.lower,1e20f,0,0);xyz(grouping.upper,-1e20f,0,0);grouping.run(1);
    check(word(grouping.ray,0)==bits(1),"center addition was reassociated across lower+upper");
}

void lazy_failures_and_fresh_return() {
    Fixture missing;const auto seed=missing.ray;missing.fail_vector=Fixture::upper_token;bool caught=false;
    try{missing.run(1);}catch(const Failure&){caught=true;}
    check(caught&&missing.trace_calls==0&&missing.events.size()==1,"missing upper bound did not stop at actual access");
    for(U offset:{0u,4u,8u,0x10u,0x20u,0x24u,0x28u,0x38u})check(word(missing.ray,offset)==0,"initial Ray prefix was rolled back");
    for(U offset:{0x14u,0x18u,0x30u,0x34u,0x40u})check(word(missing.ray,offset)==word(seed,offset),"Ray writes moved before bounds acquisition");
    for(bool read_failure:{false,true}) {
        Fixture f;const auto output=f.output;
        if(read_failure)f.fail_environment_offset=0xB8;else f.environment[0]=0x21;
        caught=false;try{f.run(1);}catch(const Failure&){caught=true;}catch(const fc::UnsupportedPointWorkerProbePath&){caught=true;}
        check(caught&&f.trace_calls==0&&f.output==output,"failed environment modified trace output or invoked engine");
        check(word(f.ray,0)==bits(3)&&word(f.ray,0x38)==bits(4),"environment failure lost complete constructed Ray");
        check(std::none_of(f.events.begin(),f.events.end(),[](const auto& e){return e.starts_with("output:");}),"output binding was demanded before environment gate");
    }
    Fixture wrap;wrap.environment={0xFFFFFFFFu,0x21,0,0,0};wrap.run(0);
    check(wrap.trace_calls==1,"PEB sum lost modulo32 wrapping");
    Fixture fresh;fresh.trace_hook=[&]{put(fresh.context,12,0xDEADBEEF);};
    check(fresh.run(0)==0xDEADBEEF&&fresh.trace_calls==1,"return did not freshly read raw contextC");
    Fixture thrown;thrown.trace_hook=[&]{put(thrown.context,12,0xBADF00D);throw Failure{};};caught=false;
    try{thrown.run(0);}catch(const Failure&){caught=true;}
    check(caught&&word(thrown.output,0)==0x12345678&&word(thrown.context,12)==0xBADF00D&&thrown.captured==thrown.ray,
        "actual trace exception discarded preceding output/context/Ray effects");
    Fixture order;order.run(0);
    check(order.events==std::vector<std::string>{"environment","read:168","read:164","read:184","read:188","read:100",
        "output:"+std::to_string(Fixture::output_token),"trace"},"environment/filter/output dependency order differs");
}

void supplied_byte_aliases() {
    Fixture coordinates;put(coordinates.ray,0x30,bits(2));put(coordinates.ray,0x34,bits(-3));put(coordinates.ray,0x38,bits(5));
    const auto start=std::span<const std::uint8_t,12>{coordinates.ray.data()+0x30,12};
    const auto end=std::span<const std::uint8_t,12>{coordinates.ray.data(),12};
    fc::probe_point_worker_ordinary(coordinates.context,start,end,0,coordinates.ray,coordinates,coordinates);
    check(word(coordinates.ray,0)==bits(2)&&word(coordinates.ray,4)==bits(-3)&&word(coordinates.ray,8)==bits(5),"start alias was read after later extent initialization");
    check(word(coordinates.ray,0x10)==bits(-2)&&word(coordinates.ray,0x14)==bits(3)&&word(coordinates.ray,0x18)==bits(-5),"initial writes/end alias did not precede coordinate reads");
    Fixture bounds;put(bounds.ray,0x14,bits(4));bounds.bind_vector=[&](U token){
        return fc::PointWorkerProbeVectorView{bounds.ray.data()+(token==Fixture::upper_token?0x20:0x10),12};
    };bounds.run(1);
    check(word(bounds.ray,0x30)==0&&word(bounds.ray,0x34)==bits(-2)&&word(bounds.ray,0)==bits(1)&&word(bounds.ray,4)==bits(4),
        "bounds/Ray alias read crossed delta stores");
    Fixture context;put(context.ray,0xC,Fixture::output_token);context.expected_filter=bits(3);
    auto fields=fc::PointWorkerProbeContextView{context.ray.data(),16};
    context.trace_hook=[&]{put(context.ray,0xC,0xCAFEBABE);};
    const auto returned=fc::probe_point_worker_ordinary(fields,context.start,context.end,0,context.ray,context,context);
    check(returned==0xCAFEBABE&&context.trace_calls==1,"live context/Ray alias was snapshotted or resolved eagerly");
}

void finite_coordinate_oracle() {
    for(int value=-12;value<=12;++value)for(bool hull:{false,true}) {
        Fixture f;
        const float q=static_cast<float>(value)*.125f;
        xyz(f.start,q,add(q,.25f),sub(q,.5f));xyz(f.end,add(q,2),sub(q,3),add(q,4));
        xyz(f.lower,sub(q,1),sub(q,2),100);xyz(f.upper,add(q,3),add(q,6),-100);
        std::array<float,3> expected_start{},expected_delta{},expected_offset{},expected_extent{};
        for(std::size_t axis=0;axis<3;++axis){
            const auto s=std::bit_cast<float>(word(f.start,axis*4));
            const auto e=std::bit_cast<float>(word(f.end,axis*4));
            expected_delta[axis]=sub(e,s);expected_start[axis]=s;
            if(hull&&axis<2){
                const auto l=std::bit_cast<float>(word(f.lower,axis*4));
                const auto u=std::bit_cast<float>(word(f.upper,axis*4));
                expected_start[axis]=add(s,mul(.5f,add(l,u)));
                expected_offset[axis]=mul(add(l,u),-.5f);expected_extent[axis]=mul(sub(u,l),.5f);
            }else if(hull){expected_start[axis]=add(s,4);expected_offset[axis]=-4;expected_extent[axis]=4;}
        }
        f.run(hull?1u:0u);
        for(std::size_t axis=0;axis<3;++axis){
            check(word(f.ray,axis*4)==bits(expected_start[axis]),"finite start oracle differs");
            check(word(f.ray,0x10+axis*4)==bits(expected_delta[axis]),"finite delta oracle differs");
            check(word(f.ray,0x20+axis*4)==bits(expected_offset[axis]),"finite offset oracle differs");
            check(word(f.ray,0x30+axis*4)==bits(expected_extent[axis]),"finite extents oracle differs");
        }
    }
}
} // namespace

int main() {
    try {
        check(std::fegetround()==FE_TONEAREST,"nearest/even required");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked SSE/gradual underflow required");
        point_and_hull_fields();exceptional_flags_and_zero();lazy_failures_and_fresh_return();
        supplied_byte_aliases();finite_coordinate_oracle();baseline_runtime_operand();
        std::cout<<"point worker probe: "<<checks<<" checks passed\n";return 0;
    } catch(const std::exception& error) {
        std::cerr<<"point worker probe failed after "<<checks<<" checks: "<<error.what()<<'\n';return 1;
    }
}
