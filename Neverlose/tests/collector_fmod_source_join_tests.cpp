#pragma push_macro("main")
#undef main
#define main collector_boundary_fixture_main
#include "target_feedback_collection_native_tests.cpp"
#undef main
#pragma pop_macro("main")
#include "native_fmod_source_join_fixture.hpp"
#include "native_fmod_x87_fixture.hpp"

namespace collector_fmod_join {
using namespace collection_native_fixture;
constexpr std::array<U,8> fmod_sites{0x414C398D,0x414C3A48,0x414C3B01,0x414C3C1E,0x414C3E71,0x414C4004,0x414C40C8,0x414C4241};
constexpr std::array<U,9> store_sites{0x414C3925,0x414C3992,0x414C3A4D,0x414C3B06,0x414C3C23,0x414C3E76,0x414C4009,0x414C40CD,0x414C4246};
constexpr std::array<U,9> store_offsets{0x60,0x5C,0x58,0x54,0x50,0x40,0x4C,0x48,0x44};
std::set<U> reached_calls,reached_stores;
struct Joined;
struct Algorithms final:fc::TargetFeedbackCollectionNativeEffects {
    Case& c;explicit Algorithms(Case& c):c(c){}
    void atan2_4202f7d0(const Entry& e,const View& v)override{c.effects.atan2_4202f7d0(e,v);}
    void classify_42026d1b(const Entry&,const View&)override{throw Failure("completed classifier forbidden");}
    void fmod_42031040(const Entry&,const View&)override{throw Failure("completed collector fmod forbidden");}
    void grow_412f0f50(const Entry&,const View&)override{throw Failure("completed collector growth forbidden");}
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
    Joined& j;NativeFmodX87Fixture actual;std::vector<Request> requests;
    explicit Numeric(Joined& j):j(j){}
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request&,const View&)override;
};
struct Effects final:fc::NativeFmodSharedNativeEffects {
    Joined& j;explicit Effects(Joined& j):j(j){}
    void guard_check_from_target(const Entry&,const View&,U,U)override;
    void report_42051423(const Entry&,const View&)override{throw Failure("unreached collector fmod reporter");}
};
struct Joined {
    Case c;Algorithms algorithms;Numeric numeric;Effects effects;
    native_fmod_join_fixture::Origins origins;
    fc::NativeFmodSharedNativeComponents fmod;
    SourceGrowthAlgorithms growth_effects;fc::CandidatePointerInsertNativeComponents growth;
    fc::TargetFeedbackCollectionNativeComponents common;
    fc::TargetFeedbackCollectionBaselineNativeComponents baseline;
    U fail_site{},last_site{},guards{},parent_stores{};
    std::vector<U> callers,stores;std::vector<std::array<W,2>> arguments;
    std::function<void(const Entry&,Phase&,FpPhase&)> action;
    std::optional<FpPhase> failed_store_before;
    explicit Joined(U top=0x6000,U caller=0x413FE7D4):c(false,top,caller),algorithms(c),numeric(*this),effects(*this),
        fmod{effects,numeric,origins},growth_effects(c),growth{growth_effects},
        common{c.data,c.effects,c.effects,algorithms,numeric,c.components.origins},baseline{common,growth}{
        for(U a=c.q-0x800;a<c.q-4;++a)c.m.byte(a,0xA5);
        native_fmod_join_fixture::seed(c.m);c.m.reads.clear();c.m.writes.clear();
        for(U n=0;n<9;++n){auto& o=common.origins.result_stores[n];o.virtual_instruction=0x74000000+n*8;
            o.code_selector=std::uint16_t(0x33+n*8);o.data_selector=std::uint16_t(0x2B+n*8);o.x87_opcode=std::uint16_t{0x15D};}
    }
    void run(){c.m.put(c.q+8,c.optional_token);fc::collect_target_feedback_414c3840_with_abi_ordinary(c.parent,c.cpu,c.fp,c.flags,baseline,fmod);}
    void normal(){c.normal();check(c.fmod_count==0&&c.grow_count==0,"required collector never invokes completed fmod or growth");
        check(guards==callers.size()&&guards>=3&&parent_stores==guards+1,"each real fmod returns to one parent narrowing after named atan2 narrowing");
        check(std::all_of(arguments.begin(),arguments.end(),[](auto a){return a[1]==0x4076800000000000ull;}),"all actual collector modulus arguments are literal binary64 360");
        check(!origins.queries.empty()&&numeric.actual.last_host_restored,"recovered child asks genuine origins and isolated instruction adapter restores host");}
};
fc::CandidateNativeFpInstructionEffects Numeric::prepare_instruction(const Request& r,const View& before){
    requests.push_back(r);const auto found=std::find(store_sites.begin(),store_sites.end(),r.origin.evidence_instruction);
    if(found!=store_sites.end()){
        const U n=U(found-store_sites.begin());++j.parent_stores;j.stores.push_back(*found);reached_stores.insert(*found);
        const auto& o=j.common.origins.result_stores[n];
        check(r.opcode==Op::Fstp32&&r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==std::uint16_t{0x15D},"nine exact parent FSTP opcodes preserve separate authored PC/selector mappings");
        check(r.origin.memory_token==j.c.cpu.reg(R::Ebp).read()-store_offsets[n],"collector narrowing captures actual current EBP rather than cached original frame");
        if(j.c.m.failed_address==r.origin.memory_token){FpPhase snapshot;for(auto key:keys())snapshot.fields[index(key)]=before.read_field(key,0,width(key));j.failed_store_before=std::move(snapshot);}
    }else if(std::find_if(native_fmod_join_fixture::origin_sites.begin(),native_fmod_join_fixture::origin_sites.end(),[&](auto s){return s.evidence==r.origin.evidence_instruction;})!=native_fmod_join_fixture::origin_sites.end()){
        const auto o=j.origins.value(r.origin.evidence_instruction);
        check(r.origin.virtual_instruction==o.virtual_instruction&&r.origin.code_selector==o.code_selector&&r.origin.data_selector==o.data_selector&&r.origin.x87_opcode==o.x87_opcode,"child computations keep independent exact FOP and supplied execution mapping");
    }
    if(native_fmod_join_fixture::handles_x87(r.opcode))return actual.prepare_instruction(r,before);
    return j.c.backend.prepare_instruction(r,before);
}
void Effects::guard_check_from_target(const Entry& e,const View& before,U checker,U checked){
    auto& c=j.c;const auto call=e.native().call;++j.guards;
    check(call.instruction==0x420507B4&&checker==0x41DA96E0&&(checked==0x420498D0||checked==0x420507F0),"only exact target-aware guard primitive remains within recovered collector fmod");
    check(word(e.stack_bytes(call.entry_esp,4))==0x420507BA,"internal guard owns physical CALL return word");
    const U child_bp=e.reg(R::Ebp).read(),parent_site=word(e.stack_bytes(child_bp+4,4))-5;
    check(std::find(fmod_sites.begin(),fmod_sites.end(),parent_site)!=fmod_sites.end(),"recovered fmod frame exposes one actual collector return word");
    check(child_bp==c.bp-0x98,"nested fmod frame retains collector fixed outgoing area without added cleanup");
    j.callers.push_back(parent_site);j.last_site=parent_site;reached_calls.insert(parent_site);
    std::array<W,2> arguments{};for(U n=0;n<2;++n){const auto b=e.stack_bytes(child_bp+8+n*8,8);for(U k=0;k<8;++k)arguments[n]|=W(b[k])<<(k*8);}j.arguments.push_back(arguments);
    if(j.fail_site==parent_site){const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::optional,b);throw Failure("actual child guard failure");}
    Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4;returned.fs=0xFA000000+U(call.phase.ordinal);
    FpPhase numeric;for(auto key:keys())numeric.fields[index(key)]=before.read_field(key,0,width(key));
    if(j.action)j.action(e,returned,numeric);returned.stack=c.m.cells;
    c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
void configure_route(Joined& j,U route,U angle=0){
    auto& c=j.c;
    if(route<2){c.optional_token=Case::optional;c.m.put(Case::optional,1);c.entry(0,0,1,0,0,route?bits(100):angle);}
    if(route==2)c.entry();
    if(route==3){c.m.put(Case::current+0xB0,0);c.entry(0,1,1,0,0,angle);}
    if(route>=4){c.m.put(Case::current+0xB0,0);c.m.put(Case::current+0x80,1);c.entry(0,0,1,0,0,angle,route==5?bits(100):0);}
}
void cases(){
    for(U route=0;route<6;++route){Joined j;configure_route(j,route);j.c.m.put(Case::out+8,0x50000);j.run();j.normal();
        check(j.c.result()==j.c.entries,"each collector branch retains original ring pointer identity through real math");
        check(j.growth_effects.allocations==1&&j.growth_effects.sizes==std::vector<U>{4},"required math and real117 growth coexist at every append branch");}
    check(reached_calls==std::set<U>(fmod_sites.begin(),fmod_sites.end()),"authored corridors reach all eight direct source fmod call sites");
    check(reached_stores==std::set<U>(store_sites.begin(),store_sites.end()),"all nine parent numerical stores have independent origin checks");
    for(U residue=0;residue<16;++residue){Joined j(0x6000+residue);configure_route(j,5);j.run();j.normal();check(j.c.result()==j.c.entries,"dual-angle and fallback source chain retains all16 stack residues");}
    for(U raw:{0xC3AF0000u,0xC20C0000u,0x420C0000u,0x420C0001u,0x43340000u,0x43AF0000u}){Joined j;configure_route(j,3,raw);j.run();j.normal();
        const bool accepted=raw==0xC3AF0000||raw==0xC20C0000||raw==0x420C0000||raw==0x43AF0000;
        check(j.c.result()==(accepted?j.c.entries:std::vector<U>{}),"literal sign/wrap/35-degree boundary policy consumes recovered fmod result");
        check(j.arguments.back()[0]==std::bit_cast<W>(double(std::bit_cast<float>(raw))),"ring difference is freshly widened into actual physical child formal");}
    {Joined j;j.c.m.put(Case::current+0x68,bits(370));j.c.m.put(Case::current+0x60,bits(-380));j.run();j.normal();
        check(j.arguments==std::vector<std::array<W,2>>{{0,0x4076800000000000ull},{std::bit_cast<W>(370.0),0x4076800000000000ull},{std::bit_cast<W>(-380.0),0x4076800000000000ull}},"three initial source calls receive independent literal binary64 inputs");
        check(j.c.m.peek(j.c.bp-0x58)==bits(10)&&j.c.m.peek(j.c.bp-0x54)==bits(-20),"parent narrows actual positive/negative recovered remainders");}
    {Joined j;j.action=[&](const Entry& e,Phase&,FpPhase&){if(j.guards==1){const auto b=bytes(bits(370));e.native().storage.write_bytes(Case::current+0x68,b);}};j.run();j.normal();
        check(j.arguments[1][0]==std::bit_cast<W>(370.0)&&j.c.m.peek(j.c.bp-0x58)==bits(10),"actual primitive mutation is consumed by later parent source input");}
    {Joined j;const U original=j.c.bp,redirected=original+0x800;
        j.action=[&](const Entry& e,Phase&,FpPhase&){if(j.guards!=1)return;const auto old=e.native().storage.read_bytes(original-0x80,0x94);const std::vector<std::uint8_t> snapshot(old.begin(),old.end());e.native().storage.write_bytes(redirected-0x80,snapshot);const auto b=bytes(redirected);e.native().storage.write_bytes(e.reg(R::Ebp).read(),b);};
        j.run();j.normal();check(j.c.m.peek(redirected-0x5C)==0&&j.c.m.peek(original-0x5C)==0xA5A5A5A5,"current returned parent EBP selects distinct narrowing/continuation locals while physical ESP remains current");}
    {Joined j;j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==1)j.c.m.missing=Case::current+0x68;};rejected([&]{j.run();},"late parent input remains lazy until after first recovered child");
        check(j.guards==1&&j.parent_stores==2&&j.c.m.peek(j.c.bp-0x5C)==0,"late input failure retains atan2 and first fmod publication prefix");}
    for(U site:fmod_sites){Joined j;configure_route(j,site==0x414C3C1E?0u:site==0x414C3E71?3u:5u);j.fail_site=site;rejected([&]{j.run();},"each actual child primitive failure stops its own collector call corridor");
        check(j.last_site==site&&j.parent_stores==j.guards&&j.c.m.peek(Case::optional)==0x76543210,"failure keeps all prior stores and physical primitive mutation without a fabricated current result");
        rejected([&]{(void)j.c.cpu.reg(R::Esp).read();},"failed actual primitive poisons shared CPU");rejected([&]{(void)j.c.fp.read_field({Field::Mxcsr,0},0,4);},"failed actual primitive poisons shared FP");}
    {Joined j;configure_route(j,5);j.action=[&](const Entry&,Phase&,FpPhase&){if(j.last_site==0x414C4241)j.origins.missing=0x4204885A;};rejected([&]{j.run();},"last source child rejects a genuinely unavailable numerical origin lazily");check(j.last_site==0x414C4241&&j.parent_stores==j.guards,"missing late child origin preserves earlier parent stores");}
    for(U prefix=0;prefix<4;++prefix){Joined j;j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==1){j.c.m.failed_address=j.c.bp-0x5C;j.c.m.prefix=prefix;}};rejected([&]{j.run();},"partial parent FSTP publication follows complete real child return");
        for(U n=0;n<4;++n)check(j.c.m.cells[j.c.bp-0x5C+n]==(n<prefix?0u:0xA5u),"exact byte prefix from failed current-EBP narrowing store");
        const auto sw=j.c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3800,"failed memory write leaves actual fmod result unpopped");}
    {Joined j;j.action=[&](const Entry&,Phase&,FpPhase&){if(j.guards==1){j.c.m.failed_address=j.c.bp-0x5C;j.c.m.prefix=2;}};rejected([&]{j.run();},"parent memory failure suppresses every prepared numerical delta");
        check(j.failed_store_before.has_value(),"failed narrowing captured its exact immutable entry FP state");for(auto key:keys()){const auto actual=j.c.fp.read_field(key,0,width(key)),expected=j.failed_store_before->fields[index(key)];
            check(actual.size==expected.size&&std::equal(actual.bytes.begin(),actual.bytes.begin()+actual.size,expected.bytes.begin()),"failed parent FSTP retains all25 pre-store FP fields including rawST/TW/CW and code/data metadata");}}
}
}
#ifndef FC_COLLECTOR_FMOD_JOIN_NO_MAIN
int main(){using namespace collector_fmod_join;try{cases();std::cout<<"collector/fmod source joins: "<<checks<<" checks passed; "<<reached_calls.size()<<" call sites\n";return 0;}catch(const std::exception& e){std::cerr<<"collector/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
#endif
