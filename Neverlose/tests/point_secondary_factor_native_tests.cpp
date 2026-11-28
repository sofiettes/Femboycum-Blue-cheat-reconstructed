#include "point_secondary_factor_native_test_access.hpp"
#include "point_scalar_adjustment_native_fixture.hpp"
#include <limits>

namespace {
using namespace adjustment_fixture;
using fc::secondary_tests::Observer;
std::set<U> coverage;

struct Secondary;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
    Secondary& c;
    explicit Effects(Secondary& owner):c(owner) {}
    void named(U,const Entry&,const View&);
    void thread_header_41da7c6a(const Entry& e,const View& v)override { named(0,e,v); }
    void thread_footer_41da7ce4(const Entry& e,const View& v)override { named(1,e,v); }
    void register_atexit_41da7e9b(const Entry& e,const View& v)override { named(2,e,v); }
    void actor_virtual24_from_target(const Entry&,const View&,U,U)override;
    void actor_virtual28_from_target(const Entry&,const View&,U,U)override;
    void diagnostic_formatter_41bc0660(const Entry&,const View&)override;
};
struct Secondary {
    static constexpr U candidate=0x80000,weapon=0x88000,info=0x89000;
    Case f;
    Effects effects;
    U bp,frame,offset=0x120,throw_site=0;
    bool trace,cold=false,table_cold=false,skip_header=false;
    std::vector<U> rows,sites;
    Observer observer;
    fc::PointSecondaryFactorNativeOrigins origins{};
    std::function<void(Secondary&,const Entry&,Phase&)> on_return;
    explicit Secondary(bool t=true,U kind=3):f(false),effects(*this),bp(f.s-4),frame(bp-0x2C),trace(t) {
        f.cpu.define_register(R::Ecx,candidate);
        f.m.put(f.s+4,kind);
        f.m.put(candidate,Case::actor);
        f.m.put(candidate+0x20+kind*4,0x3F000000);
        f.m.put(0x42505204,info);f.m.put(info+0xF0,100);f.m.put(info+0xF8,0x3F000000);
        f.m.put(0x425051E0,weapon);f.m.put(weapon+offset,31);
        f.m.put(0x424B03B4,0);f.m.put(0x424B0028,offset);f.m.put(0x424B1C50,0);
        // The real child uses its own lower frame, not the secondary frame.
        const U child_s=frame-0x14;
        f.current_bp=child_s-4;f.frame=((child_s-16)&~15u)-0xF0;
        f.current_frame=f.frame;f.armor_bp=f.frame-16;
        f.armor_frame=(((f.frame-12)-16)&~15u)-0xC0;
        f.config.actor_armor=0;f.m.put(Case::actor+0x200,0);
        seed();f.m.clear();
    }
    void seed() {
        f.m.put(Case::object,0x90000);f.m.put(Case::object+4,0x9002C);f.m.put(Case::object+8,0x9002C);
        f.record(0x90000);f.m.put(0x90000,0xA6703EE9);
        f.m.put(0x90010,0x91000);f.m.put(0x90014,0x91008);
        f.m.put(0x91000,0xE443550A);f.m.put(0x91004,0x95000);f.m.put(0x9502C,offset);
    }
    void prepare_cold(bool shared,bool skip=false) {
        cold=true;table_cold=shared;skip_header=skip;
        f.m.put(0x424B03B4,1);f.m.put(0x424B1C50,shared?1u:0u);
    }
    void run() {
        try {
            if(trace) fc::secondary_tests::traced(f.parent,f.cpu,f.fp,f.flags,f.data,effects,effects,
                f.operands,f.backend,origins,rows,observer?&observer:nullptr);
            else fc::secondary_factor_4148c720_with_abi_ordinary(f.parent,f.cpu,f.fp,f.flags,
                f.data,effects,effects,f.operands,f.backend,origins);
        } catch(...) { coverage.insert(rows.begin(),rows.end());throw; }
        coverage.insert(rows.begin(),rows.end());
    }
    void normal() {
        check(f.cpu.reg(R::Esp).read()==f.config.q+4,"secondary RET4 consumes actual kind");
        check(f.cpu.reg(R::Eax).read()==f.config.entry_fs0&&f.cpu.exception_chain_head()==f.config.entry_fs0,"secondary EAX/FS0 restore physical saved head");
        check(f.cpu.reg(R::Ebp).read()==0xB0B01010&&f.cpu.reg(R::Ebx).read()==0xB0B02020&&
            f.cpu.reg(R::Edi).read()==0xB0B03030&&f.cpu.reg(R::Esi).read()==0xB0B04040,"secondary restores four physical saved GP cells");
    }
};
void Effects::named(U kind,const Entry& e,const View& v) {
    const auto call=e.native().call;
    if(call.instruction<0x4148C700||call.instruction>0x4148C900) { c.f.method(kind,e,v);return; }
    const U argument=word(e.stack_bytes(call.entry_esp+4,4));
    check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"secondary named call owns physical return word");
    const U expected=kind==2?0x412E8B30u:
        (call.instruction==0x4148C89E||call.instruction==0x4148C8DF)?0x424B1C50u:0x424B03B4u;
    check(argument==expected,"secondary exact named call argument");
    check(e.reg(R::Ebp).read()==c.bp,"secondary immutable actual EBP at named boundary");
    c.sites.push_back(call.instruction);
    c.f.m.effect=true;
    if(kind==0)c.f.m.put(argument,c.skip_header?0u:0xFFFFFFFFu);
    if(kind==1) { c.f.m.put(argument,0);if(argument==0x424B1C50)c.seed(); }
    if(call.instruction==c.throw_site) { c.f.m.put(0x42500800,0x13579BDF);c.f.m.effect=false;throw Failure{}; }
    Phase returned;
    for(U n=0;n<8;++n)returned.gp[n]=c.f.cpu.reg(static_cast<R>(n)).read();
    returned.gp[static_cast<U>(R::Esp)]=call.entry_esp+4;
    returned.gp[static_cast<U>(R::Ebp)]=c.bp;
    returned.fs=0xABCD0000u+static_cast<U>(call.phase.ordinal);
    if(c.on_return)c.on_return(c,e,returned);
    returned.stack=c.f.m.regions.front().data;
    c.f.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.f.m.effect=false;
}
void Effects::actor_virtual24_from_target(const Entry& e,const View& v,U table,U target) { c.f.method(3,e,v,table,target); }
void Effects::actor_virtual28_from_target(const Entry& e,const View& v,U table,U target) { c.f.method(4,e,v,table,target); }
void Effects::diagnostic_formatter_41bc0660(const Entry& e,const View& v) { c.f.method(5,e,v); }

U low_word(fc::CandidateNativeFpState& fp,Field field,U index,U count) {
    const auto b=fp.read_field({field,static_cast<std::uint8_t>(index)},0,count);U value=0;
    for(U n=0;n<count;++n)value|=U(b.bytes[n])<<(8*n);return value;
}
void expect_raw(Secondary& c,const std::array<std::uint8_t,10>& expected) {
    const auto raw=c.f.fp.read_field({Field::X87PhysicalRegister,7},0,10);
    check(std::equal(expected.begin(),expected.end(),raw.bytes.begin()),"secondary raw80 literal result");
}
void normal_routes(bool trace) {
    for(U input:{0u,1u,100u,0xFFFFFFFFu,0x80000000u}) {
        Secondary c(trace);c.f.m.put(Secondary::info+0xF0,input);c.run();c.normal();
        check(c.sites.empty()&&c.f.calls.empty(),"warm31 bypasses all calls");
        check(c.f.data.calls==std::vector<U>{0x4148C76D},"warm31 exact one TLS occurrence");
        check(c.f.m.peek(c.bp-0x14)==0x414B4920&&c.f.m.peek(c.bp-0x1C)==c.frame,"secondary physical handler and saved frame");
        check(c.f.m.read_count[c.f.s+4]==0,"31 route never reads kind formal");
        check(c.f.backend.requests.size()==2&&c.f.backend.requests[0].origin.evidence_instruction==0x4148C752&&
            c.f.backend.requests[1].origin.evidence_instruction==0x4148C799,"short route owns only CVTSI and FLD32");
    }
    {Secondary c(trace);c.run();expect_raw(c,{0,0,0,0,0,0,0,0xC8,0x05,0x40});}
    for(U kind:{0u,3u,8u}) {
        Secondary c(trace,kind);c.f.m.put(Secondary::weapon+c.offset,30);c.run();c.normal();
        expect_raw(c,{0,0,0,0,0,0,0,0xC8,0x04,0x40});
        check(c.f.m.peek(c.frame-0x10)==Case::actor&&c.f.m.peek(c.frame-4)==kind,"real adjustment four physical argument cells");
        check(c.f.m.peek(c.frame-0xC)==0x42480000&&c.f.m.peek(c.frame-8)==0x3F000000,"real adjustment receives MULSS50 and fresh ratio");
        check(c.f.backend.requests.back().origin.evidence_instruction==0x4137118C,"adjustment result comes from actual child FLD32");
    }
    for(bool shared:{false,true})for(bool skip:{false,true}) {
        Secondary c(trace);c.prepare_cold(shared,skip);c.run();c.normal();
        check(!c.sites.empty()&&c.sites.front()==0x4148C7F9,"cold first header exact occurrence");
        if(!skip)check(c.f.m.peek(0x424B0028)==c.offset,"real property lookup publishes offset");
        if(shared&&!skip)check(c.sites==std::vector<U>({0x4148C7F9,0x4148C89E,0x4148C8D2,0x4148C8DF,0x4148C881}),"full cold five actual named calls in order");
    }
}
void guard_and_current_inputs(bool trace) {
    {Secondary c(trace);c.f.m.short_read=std::pair{c.f.s+4,1u};c.f.m.short_count=0;
        c.run();c.normal();check(c.f.m.read_count[c.f.s+4]==0,"unreached kind formal can be genuinely unavailable on31 path");}
    for(bool adjustment:{false,true}) {
        Secondary c(trace);if(adjustment)c.f.m.put(Secondary::weapon+c.offset,30);
        c.origins.direct_result_load={0xDEAD0001,0x12003400,std::uint16_t{0x21},0x11111111,std::uint16_t{0x31},std::uint16_t{0x155}};
        c.origins.adjusted_result_load={0xDEAD0002,0x56007800,std::uint16_t{0x22},0x22222222,std::uint16_t{0x32},std::uint16_t{0x266}};
        c.f.backend.map_origins=true;c.run();c.normal();
        const auto actual=c.f.backend.requests.back().origin;
        const auto expected=adjustment?c.origins.adjusted_result_load:c.origins.direct_result_load;
        check(actual.evidence_instruction==(adjustment?0x4137118Cu:0x4148C799u),"selected source sets actual FLD evidence instruction");
        check(actual.virtual_instruction==expected.virtual_instruction&&actual.code_selector==expected.code_selector&&
            actual.data_selector==expected.data_selector&&actual.x87_opcode==expected.x87_opcode,"separate route-specific genuine FLD metadata");
        check(actual.memory_token==(adjustment?c.f.frame+0xAC:c.bp-0x2C),"FLD actual current source memory overrides supplied token");
        check(low_word(c.f.fp,Field::X87InstructionPointer,0,4)==*expected.virtual_instruction&&
            low_word(c.f.fp,Field::X87InstructionSelector,0,2)==*expected.code_selector&&
            low_word(c.f.fp,Field::X87DataSelector,0,2)==*expected.data_selector&&
            low_word(c.f.fp,Field::X87Opcode,0,2)==*expected.x87_opcode,"selected genuine origin reaches shared x87 environment");
    }
    for(U offset:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}) {
        Secondary c(trace);c.offset=offset;c.seed();c.f.m.put(Secondary::weapon+offset,31);c.prepare_cold(false);c.run();c.normal();
        check(c.f.m.peek(0x424B0028)==offset,"unsigned guard retains supported positive and negative raw offsets");
    }
    for(U offset:{0x12001u,0xFFFFFFFEu-0xFFu}) {
        Secondary c(trace);c.offset=offset;c.seed();c.prepare_cold(false);
        rejected([&]{c.run();},"opaque false offset guard rejected");
        check(c.f.m.peek(0x424B0028)==0x120&&c.sites==std::vector<U>{0x4148C7F9},"guard rejection precedes publication/footer");
    }
    {Secondary c(trace);c.prepare_cold(false);c.on_return=[](Secondary& x,const Entry& e,Phase& p){if(e.native().call.instruction==0x4148C7F9){
        x.f.m.put(x.bp-0x20,0x40000000);p.gp[static_cast<U>(R::Esi)]=Secondary::candidate;
        p.gp[static_cast<U>(R::Edi)]=Secondary::weapon;}};c.run();c.normal();
        expect_raw(c,{0,0,0,0,0,0,0,0x80,0,0x40});
        check(c.f.m.peek(c.bp-0x2C)==0x40000000,"fresh returned saved XMM1 stack bytes govern result");}
    {Secondary c(trace);c.prepare_cold(false);c.on_return=[](Secondary& x,const Entry& e,Phase& p){if(e.native().call.instruction==0x4148C881){
        x.f.m.put(x.bp-0x18,0x55667788);p.gp[static_cast<U>(R::Esi)]=0x11111111;p.gp[static_cast<U>(R::Edi)]=0x22222222;}};
        c.run();check(c.f.cpu.reg(R::Eax).read()==0x55667788&&c.f.cpu.exception_chain_head()==0x55667788,"returned stack FS0 mutation remains live");
        check(c.f.m.peek(c.bp-0x28)==Secondary::candidate&&c.f.m.peek(c.bp-0x24)==Secondary::weapon,"native source reloads retained candidate/weapon after footer");}
    {Secondary c(trace);c.f.m.before_read=[&](U a,U n){if(a==c.bp-0x2C&&n==4)c.f.m.put(a,0x3F800000);};c.run();c.normal();
        expect_raw(c,{0,0,0,0,0,0,0,0x80,0xFF,0x3F});check(c.f.m.peek(c.bp-0x2C)==0x3F800000,"FLD independently reads current stored operand");}
    if(trace) {
        Secondary c(true);c.f.m.put(Secondary::weapon+c.offset,0x8000);
        c.observer=[](U site,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState& flags){
            if(site==0x4148C789)check(flags.read(0x8D5)==0x814,"word8000 minus1F has16-bit OF AF and even parity with cleared SF");
        };
        c.run();c.normal();
    }
}
void failures(bool trace) {
    for(U prefix=0;prefix<4;++prefix) {
        Secondary c(trace);c.f.m.failed_write=std::pair{c.bp-0x2C,1u};c.f.m.write_prefix=prefix;
        rejected([&]{c.run();},"final MOVSS partial store rejects before FLD");
        check(c.f.backend.requests.size()==1&&c.f.cpu.exception_chain_head()==c.f.config.entry_fs0,"completed FS0 restore retained before failed MOVSS");
        const auto expected=bytes(0x42C80000);const auto actual=c.f.m.bind_bytes(c.bp-0x2C,4);
        for(U n=0;n<4;++n)check(actual[n]==(n<prefix?expected[n]:0xA5),"exact completed MOVSS byte prefix");
    }
    for(U extent=0;extent<4;++extent) {
        Secondary c(trace);c.f.m.short_read=std::pair{c.bp-0x2C,1u};c.f.m.short_count=extent;
        rejected([&]{c.run();},"short current FLD read rejects after store");
        check(c.f.m.peek(c.bp-0x2C)==0x42C80000&&c.f.backend.requests.size()==1,"earlier scalar store remains after short FLD input");
    }
    for(U site:{0x4148C7F9u,0x4148C89Eu,0x4148C8D2u,0x4148C8DFu,0x4148C881u}) {
        Secondary c(trace);c.prepare_cold(true);c.throw_site=site;
        rejected([&]{c.run();},"actual named boundary failure retained");
        check(c.f.m.peek(0x42500800)==0x13579BDF&&c.sites.back()==site,"named failure preserves completed binding writes");
    }
    {Secondary c(trace);c.run();const auto count=c.f.m.writes.size();rejected([&]{c.run();},"closed parent cannot be reused");check(c.f.m.writes.size()==count,"closed entry rejection has no second prefix");}
}
}
int main() {
    try {
        for(bool trace:{false,true}) { normal_routes(trace);guard_and_current_inputs(trace);failures(trace); }
        check(coverage.size()==99,"supplementary trace reaches all99 selected source instructions");
        std::ofstream output("secondary-coverage.txt");for(U va:coverage)output<<std::hex<<va<<'\n';
        std::cout<<"secondary native: "<<checks<<" checks passed\n";return 0;
    } catch(const std::exception& e) { std::cerr<<"secondary after "<<checks<<": "<<e.what()<<'\n';return 1; }
}
