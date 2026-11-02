#include "fc/point_scalar_exit.hpp"

#include <algorithm>
#include <bit>
#include <cfenv>
#include <functional>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include <xmmintrin.h>

namespace {
unsigned checks{};
void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); ++checks; }
using Context = fc::PointScalarContext;
using Trace = fc::PointScalarExitTrace;
using Bits = fc::PointScalarBits3;
using Token = fc::PointScalarToken;
using Request = fc::PointScalarExitTraceRequest;
using Filter = fc::PointScalarExitFilter;
using Environment = fc::PointScalarExitEnvironment;
std::uint32_t bits(float value) { return std::bit_cast<std::uint32_t>(value); }
Bits xyz(float x, float y, float z) { return {bits(x),bits(y),bits(z)}; }
template<class T> std::uint32_t word(const T& a, std::size_t at) {
    return static_cast<std::uint32_t>(a[at]) | (static_cast<std::uint32_t>(a[at+1])<<8) |
        (static_cast<std::uint32_t>(a[at+2])<<16) | (static_cast<std::uint32_t>(a[at+3])<<24);
}
template<class T> void store(T& a, std::size_t at, std::uint32_t value) {
    for (unsigned i=0;i<4;++i) a[at+i]=static_cast<std::uint8_t>(value>>(8*i));
}
Context initial_context() {
    Context context{};
    context[0x1B]=1;
    store(context,0,0x1000);
    store(context,0xD4,0x5000);
    fc::point_scalar_detail::store_vector(context,0x50,xyz(0,0,0));
    fc::point_scalar_detail::store_vector(context,0x38,xyz(1,0,0));
    return context;
}
Trace trace_result(float fraction=0.5f, std::uint8_t solid=0, std::uint8_t all=0,
                   std::uint16_t flags=0, Token entity=0) {
    Trace trace{};
    store(trace,0x2C,bits(fraction));
    trace[0x36]=solid; trace[0x37]=all;
    trace[0x42]=static_cast<std::uint8_t>(flags);
    trace[0x43]=static_cast<std::uint8_t>(flags>>8);
    store(trace,0x4C,entity);
    return trace;
}
struct Failure {};
struct Effects final : fc::PointScalarExitEffects {
    Context& context;
    Trace& output;
    std::vector<std::string> events;
    std::vector<std::uint32_t> contents;
    std::vector<Bits> points;
    std::vector<std::uint32_t> masks;
    std::vector<Trace> results;
    std::vector<Request> requests;
    std::vector<Token> actors;
    std::map<Token,std::array<std::uint32_t,2>> names;
    std::map<Token,std::uint8_t> accepted;
    std::string fail_at;
    bool step_environment{true}, fallback_environment{true};
    Token zero_entity{};
    std::function<void(Effects&)> contents_hook, trace_hook, filter_hook, zero_hook;
    std::function<void(Effects&,Token)> class_hook;
    Effects(Context& c, Trace& o) : context(c), output(o) {}
    void event(const std::string& name) { events.push_back(name); if(fail_at==name)throw Failure{}; }
    bool environment_matches(Environment stage) override {
        event(stage==Environment::StepContents ? "environment.step" : "environment.entity");
        return stage==Environment::StepContents ? step_environment : fallback_environment;
    }
    std::uint32_t point_contents(const Bits& point, std::uint32_t mask) override {
        event("contents"); points.push_back(point); masks.push_back(mask);
        if(contents_hook)contents_hook(*this);
        const auto index=points.size()-1;
        return index<contents.size() ? contents[index] : 0;
    }
    Token construct_filter(Token actor) override {
        event("construct"); actors.push_back(actor);
        if(filter_hook)filter_hook(*this);
        return static_cast<Token>(0x9000+actors.size());
    }
    void trace(Context& c, const Request& request, Trace& out) override {
        event("trace"); check(&c==&context && &out==&output,"trace storage was copied");
        requests.push_back(request);
        const auto index=requests.size()-1;
        out=index<results.size() ? results[index] : trace_result();
        if(trace_hook)trace_hook(*this);
    }
    Token entity_at_zero() override { event("entity.zero"); if(zero_hook)zero_hook(*this); return zero_entity; }
    Token class_name(Token entity) override {
        event("class."+std::to_string(entity)); if(class_hook)class_hook(*this,entity); return entity;
    }
    std::uint32_t class_word(Token name, std::size_t offset) override {
        event("word."+std::to_string(name)+"."+std::to_string(offset));
        check(offset==0||offset==7,"unexpected class-word offset");
        return names[name][offset==0?0:1];
    }
    std::uint8_t entity_check(Token entity) override { event("check."+std::to_string(entity)); return accepted[entity]; }
};
bool run(Context& c, Trace& out, Effects& effect, float bound) {
    const auto control=_mm_getcsr()&~0x3Fu;
    const bool result=fc::find_point_scalar_exit_ordinary(c,
        fc::PointScalarVectorView(c.data()+0x50,12),fc::PointScalarVectorView(c.data()+0x38,12),
        out,bits(bound),effect);
    check((_mm_getcsr()&~0x3Fu)==control,"FP controls changed");
    return result;
}

void iteration_and_retention() {
    for(const auto limit : {-5.0f,-4.0f,std::bit_cast<float>(0x7FC12345u),
                            std::bit_cast<float>(0x7F800000u)}) {
        auto c=initial_context(); Trace out; out.fill(0xCD); const auto old=out; Effects e(c,out);
        check(!run(c,out,e,limit),"negative/indefinite CVTT bound did not reject");
        check(e.events.empty()&&out==old,"early bound path touched effects/output");
    }
    for(unsigned n=0;n<=22;++n) {
        auto c=initial_context(); Trace out; out.fill(0xAB); const auto old=out; Effects e(c,out);
        e.contents.assign(n+1,1);
        check(!run(c,out,e,static_cast<float>(n*4+3)),"solid contents unexpectedly traced");
        check(e.points.size()==n+1&&e.requests.empty()&&out==old,"step count or retained output differs");
        for(unsigned i=0;i<=n;++i)check(e.points[i]==xyz(static_cast<float>((i+1)*4),0,0),"cached step differs");
    }
    auto c=initial_context(); Trace out{}; Effects e(c,out);
    e.contents={0x40000001u,0x40000001u,0x40000002u};
    check(run(c,out,e,8),"changed extra contents did not enter trace");
    check(e.points.size()==3&&e.requests.size()==1,"first nonzero contents were not retained");
    check(e.requests[0].start==xyz(12,0,0)&&e.requests[0].end==xyz(8,0,0),"trace did not run backward one step");
}

void filters_and_live_vectors() {
    {
        auto c=initial_context(); Trace out{}; Effects e(c,out);
        check(run(c,out,e,-1.0f)&&e.points==std::vector<Bits>{xyz(4,0,0)},
              "negative fractional bound did not truncate toward zero");
    }
    for(const auto flag : {std::uint8_t{0},std::uint8_t{1},std::uint8_t{0x80}}) {
        auto c=initial_context(); c[0x1B]=flag; Trace out{}; Effects e(c,out);
        check(run(c,out,e,3),"first step beyond bound was excluded");
        check(e.points==std::vector<Bits>{xyz(4,0,0)},"fractional bound step differs");
        check(e.masks[0]==(flag==0?0x4600400Bu:0x0600400Bu),"initial contents mask differs");
        check(e.requests[0].filter_kind==(flag==0?Filter::Constructed:Filter::Context),"filter mode differs");
        check(e.requests[0].filter_token==(flag==0?0x9001u:0x5000u),"filter token differs");
        check(e.actors.size()==(flag==0?1u:0u),"unneeded filter was constructed");
    }
    {
        auto c=initial_context(); Trace out{}; Effects e(c,out);
        e.contents_hook=[](Effects& effect){effect.context[0x1B]=0;};
        check(run(c,out,e,0)&&e.masks[0]==0x0600400Bu&&
              e.requests[0].filter_kind==Filter::Constructed,
              "mask was reread or filter flag was incorrectly cached");
    }
    auto c=initial_context(); Trace out{}; Effects e(c,out);
    auto rejected=trace_result(); store(rejected,0x18,bits(2));
    e.results={rejected,trace_result()};
    e.trace_hook=[](Effects& effect) {
        if(effect.requests.size()==1)fc::point_scalar_detail::store_vector(effect.context,0x38,xyz(2,0,0));
    };
    check(run(c,out,e,4)&&e.requests.size()==2,"dot did not read changed live direction");
    check(e.requests[1].start==xyz(8,0,0),"step incorrectly changed with live direction");
}

void secondary_trace_paths() {
    for(const auto f : {bits(0.5f),bits(1.0f),0x7FC12345u})
        for(const auto solid : {std::uint8_t{0},std::uint8_t{0x80}})
            for(const auto all : {std::uint8_t{0},std::uint8_t{0x80}}) {
                auto c=initial_context(); Trace out{}; Effects e(c,out);
                auto second=trace_result(1,solid,all); store(second,0x2C,f);
                e.results={trace_result(0.5f,0,1,0x8000,0x4444),second};
                const bool expected=(f==bits(0.5f)||solid!=0)&&all==0;
                check(run(c,out,e,0)==expected,"secondary fraction/flags/unordered route differs");
                check(e.requests.size()==2&&e.actors==std::vector<Token>{0x1000},"secondary filter count differs");
                check(e.requests[1].filter_kind==Filter::IgnoreEntity&&e.requests[1].ignored_entity==0x4444&&
                      e.requests[1].mask==0x0600400Bu&&e.requests[1].end==xyz(0,0,0),"secondary request projection differs");
                check(out==second,"secondary output was restored or cleared");
            }
}

void plane_and_entity_paths() {
    for(const auto normal : {bits(1.0f),bits(2.0f),0x7FC12345u}) {
        auto c=initial_context(); Trace out{}; Effects e(c,out); auto trace=trace_result(); store(trace,0x18,normal); e.results={trace};
        check(run(c,out,e,0)==(normal!=bits(2.0f)),"dot strict boundary/NaN differs");
    }
    for(const bool same : {false,true}) {
        auto c=initial_context(); store(c,0x90,same?0x2000u:0x3000u); Trace out{}; Effects e(c,out);
        e.results={trace_result(0.5f,0,0,0x80,0x2000)};
        e.names[0x2000]={0x73614243u,0x79746974u}; e.accepted[0x3000]=0x80;
        check(run(c,out,e,0),"accepted entity pair was rejected");
        check(std::count(e.events.begin(),e.events.end(),"class.12288")== (same?0:1),"same entity did not bypass second query");
        check(std::count(e.events.begin(),e.events.end(),"check.8192")==0,"class match called fallback check");
        if(!same)check(std::count(e.events.begin(),e.events.end(),"word.12288.7")==0,"class suffix read was eager");
    }
    auto c=initial_context(); store(c,0x90,0x2000); c[0x84]=0x80;c[0x85]=0xFF; Trace out{}; Effects e(c,out);
    e.results={trace_result(1)}; e.names[0x2000]={0x65724243u,0x53656C62u};
    e.trace_hook=[](Effects& effect){fc::point_scalar_detail::store_vector(effect.context,0x50,xyz(10,20,30));
        fc::point_scalar_detail::store_vector(effect.context,0x38,xyz(2,3,4));};
    check(run(c,out,e,0),"fallback recognized class did not return");
    check(word(out,0xC)==bits(12)&&word(out,0x10)==bits(23)&&word(out,0x14)==bits(34),"fallback used cached/scaled vectors");
    check(out[0x40]==0x80&&out[0x41]==0xFF,"fallback surface WORD changed");

    c=initial_context();fc::point_scalar_detail::store_vector(c,0x38,xyz(1,1,1));Effects grouped(c,out);
    auto large=trace_result();store(large,0x18,0x60AD78ECu);store(large,0x1C,0xE0AD78ECu);store(large,0x20,bits(2));
    grouped.results={large};
    check(!run(c,out,grouped,0),"dot was reassociated from z+(x+y) across the strict boundary");

    for(const auto entry : {std::uint8_t{0},std::uint8_t{0x80}})
        for(const auto exit : {std::uint16_t{0},std::uint16_t{0x80}}) {
            c=initial_context();c[0x86]=entry;store(c,0x90,0x2000);Effects flags(c,out);
            auto result=trace_result(0.5f,0,0,exit,0x2000);store(result,0x18,bits(2));flags.results={result};
            flags.accepted[0x2000]=0x80;
            check(run(c,out,flags,0)==(exit!=0),"surface flags changed dot/entity fallback policy");
            check(std::count(flags.events.begin(),flags.events.end(),"class.8192")== (exit!=0?1:0),
                  "surface policy made eager class query");
        }
}

void callback_mutation_order() {
    auto c=initial_context();store(c,0x90,0x3000);Trace out{};Effects changed(c,out);
    changed.results={trace_result(0.5f,0,0,0x80,0x2000)};
    changed.names[0x2000]={0x73614243u,0x79746974u};
    changed.class_hook=[](Effects& effect, Token entity){if(entity==0x2000){store(effect.context,0x90,0x4000);store(effect.output,0x4C,0x4000);}};
    check(run(c,out,changed,0),"post-class context/output entities were cached");
    check(std::count(changed.events.begin(),changed.events.end(),"class.16384")==0,"equal reloaded entities made second query");

    c=initial_context();store(c,0x90,0x2000);Effects fallback(c,out);fallback.results={trace_result(1)};
    fallback.zero_hook=[](Effects& effect){store(effect.context,0x90,0x3000);};
    fallback.names[0x3000]={0x73614243u,0x79746974u};
    fallback.class_hook=[](Effects& effect,Token){
        fc::point_scalar_detail::store_vector(effect.context,0x50,xyz(100,200,300));
        fc::point_scalar_detail::store_vector(effect.context,0x38,xyz(2,3,4));
        effect.context[0x84]=0x81;effect.context[0x85]=0xFF;
    };
    check(run(c,out,fallback,0),"entry entity was not reloaded after zero query");
    check(word(out,0xC)==bits(102)&&word(out,0x10)==bits(203)&&word(out,0x14)==bits(304)&&
          out[0x40]==0x81&&out[0x41]==0xFF,"fallback projection preceded live class mutations");

    c=initial_context();Effects secondary(c,out);
    secondary.results={trace_result(0.5f,0,1,0x8000,0x4444),trace_result(0.5f)};
    secondary.filter_hook=[](Effects& effect){store(effect.output,0x4C,0x9999);
        fc::point_scalar_detail::store_vector(effect.context,0x50,xyz(10,0,0));};
    check(run(c,out,secondary,0),"secondary mutation fixture did not select");
    check(secondary.requests[1].ignored_entity==0x4444&&secondary.requests[1].end==xyz(10,0,0),
          "secondary ignore token/live endpoint read order differs");
}

void failures_and_partial_writes() {
    auto c=initial_context(); Trace out; out.fill(0xAB); const auto old=out; Effects e(c,out); e.step_environment=false;
    bool unsupported{};
    try{(void)run(c,out,e,0);}catch(const fc::UnsupportedPointScalarExitPath&){unsupported=true;}
    check(unsupported&&out==old&&e.points.empty(),"step gate did not retain output");
    c=initial_context();store(c,0x90,0x2000);Effects after(c,out);after.results={trace_result(1)};after.fallback_environment=false;
    unsupported=false;
    try{(void)run(c,out,after,0);}catch(const fc::UnsupportedPointScalarExitPath&){unsupported=true;}
    check(unsupported&&out==after.results[0],"later gate lost previous trace writes");
    c=initial_context();Effects written(c,out);written.results={trace_result(0.25f)};
    written.trace_hook=[](Effects&){throw Failure{};};bool mutated_throw{};
    try{(void)run(c,out,written,0);}catch(const Failure&){mutated_throw=true;}
    check(mutated_throw&&out==written.results[0],"trace failure restored its partial output");
    for(const auto failure : {"environment.step","contents","trace","environment.entity","entity.zero","class.8192","word.8192.0","check.8192"}) {
        c=initial_context();store(c,0x90,0x2000);out=old;Effects failed(c,out);failed.results={trace_result(1)};failed.fail_at=failure;
        bool thrown{};try{(void)run(c,out,failed,0);}catch(const Failure&){thrown=true;}
        check(thrown&&failed.events.back()==failure,"effect failure continued or was hidden");
        const auto traced=std::find(failed.events.begin(),failed.events.end(),"trace");
        if(traced!=failed.events.end()&&std::string(failure)!="trace")check(out==failed.results[0],"effect failure restored output");
        else check(out==old,"failure wrote before trace completed");
    }
}
}

int main() {
    try {
        check(std::fegetround()==FE_TONEAREST,"nearest/even is required");
        check((_mm_getcsr()&0xFFC0u)==0x1F80u,"masked exceptions and gradual underflow are required");
        iteration_and_retention();filters_and_live_vectors();secondary_trace_paths();
        plane_and_entity_paths();callback_mutation_order();failures_and_partial_writes();
        std::cout<<"point scalar exit checks: "<<checks<<'\n';return 0;
    } catch(const std::exception& error){std::cerr<<error.what()<<'\n';}
    catch(...){std::cerr<<"unexpected exit test failure\n";}
    return 1;
}
