#define FC_COLLECTOR_FMOD_JOIN_NO_MAIN
#include "collector_fmod_source_join_tests.cpp"
#undef FC_COLLECTOR_FMOD_JOIN_NO_MAIN

namespace compact_fmod_join {
using namespace collector_fmod_join;
struct Allocation final:fc::TargetFeedbackCompactNativeEffects {
    Joined& j;std::vector<std::array<U,2>> releases;bool fail{};
    explicit Allocation(Joined& j):j(j){}
    void collect_414c3840(const Entry&,const View&)override{throw Failure("completed compact collector forbidden");}
    void terminal_42028cef(const Entry&,const View&)override{throw Failure("unreached compact terminal");}
    void release_41da7be5(const Entry& e,const View& before)override{
        check(e.native().call.instruction==0x413FE83B,"compact retains its actual native release CALL after required collector/math returns");
        const U pointer=word(e.stack_bytes(e.native().call.entry_esp+4,4)),count=word(e.stack_bytes(e.native().call.entry_esp+8,4));
        releases.push_back({pointer,count});check(word(e.stack_bytes(e.native().call.entry_esp,4))==0x413FE840,"compact release has its physical return word");
        if(fail){const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::optional,b);throw Failure("actual compact release failure");}
        j.c.effects.complete(e,before);
    }
};
struct Compact {
    Joined j;Allocation allocation;fc::TargetFeedbackCompactNativeComponents components;
    explicit Compact(U top=0x6000):j(top,0x413F88D3),allocation(j),components{j.common,allocation,j.growth}{
        auto& c=j.c;c.cpu.define_register(R::Ecx,Case::current);c.m.put(c.q,0xDEADBEEF);c.m.put(c.q+4,3);
        c.m.put(0x424B1C98,Case::slot-3*68);c.active_output=c.q-0x30;c.bp=c.q-0x44;
        c.m.put(Case::current+0xB0,0x41);
    }
    void entry(U a=1,U b=0,U special=1,U flag6=1,U angle=0,U angle2=0){
        const U token=j.c.entry(a,b,special,flag6,0,angle,angle2);
        j.c.m.put(token+0x14,2);j.c.m.put(token+0x10,0);j.c.m.byte(token+0x28,1);j.c.m.put(token+0x30,0xDEADBEEF);
    }
    void run(){fc::read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(j.c.parent,j.c.cpu,j.c.fp,j.c.flags,components,j.fmod);}
    void normal(U expected){auto& c=j.c;
        check(c.cpu.reg(R::Eax).read()==expected&&c.cpu.reg(R::Esp).read()==c.q+8,("required compact/source/math chain returns raw selected EAX and owns physical RET8: actual="+std::to_string(c.cpu.reg(R::Eax).read())+", expected="+std::to_string(expected)+", guards="+std::to_string(j.guards)).c_str());
        check(c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Ebx).read()==0x11111111&&c.cpu.reg(R::Edi).read()==0x33333333,"both physical frame owners restore current saved GP cells");
        check(c.cpu.exception_chain_head()==Case::entry_fs,"collector restores compact FS0 then compact restores actual outer saved FS0");
        check(c.fmod_count==0&&c.grow_count==0&&j.guards>=3,"required compact forwards same math and growth references without completed callbacks");
        check(j.parent_stores==j.guards+1,"every reached recovered math child returns to one current-EBP parent FSTP");
    }
};
void cases(){
    for(U residue=0;residue<16;++residue){Compact c(0x6000+residue);c.j.c.m.put(Case::current+0xB0,0x41);
        for(U n=0;n<3;++n)c.entry(1,0,1,1);c.run();c.normal(0xDEADBEEF);
        check(c.j.callers==std::vector<U>{0x414C398D,0x414C3A48,0x414C3B01},"compact required route enters all three initial recovered fmod calls under every caller residue");
        check(c.j.growth_effects.sizes==std::vector<U>{4,8,12}&&c.j.growth_effects.copies==3&&c.j.growth_effects.releases==2,"real collector/growth chain allocates and copies three distinct capacities");
        check(c.allocation.releases==std::vector<std::array<U,2>>{{0xA3000,12}},"compact final cleanup uses actual source-published descriptor and allocation extent");
        for(U n=0;n<3;++n)check(c.j.c.m.peek(0xA3000+n*4)==c.j.c.entries[n],"all original ring pointer identities survive real math/growth and compact scan");}
    {Compact c;c.j.c.m.put(Case::current+0xB0,0x40);c.j.c.m.put(Case::current+0x80,1);for(U n=0;n<3;++n)c.entry(0,0,1,1,0,bits(100));c.run();c.normal(0xDEADBEEF);
        check(c.j.callers==std::vector<U>{0x414C398D,0x414C3A48,0x414C3B01,0x414C4004,0x414C40C8,0x414C4004,0x414C40C8,0x414C4004,0x414C40C8,0x414C4241,0x414C4241,0x414C4241},"same required reference reaches dual-angle and fallback numerical sites through compact source");
        check(c.j.c.m.peek(c.j.c.active_output+4)==0xA300C&&c.allocation.releases==std::vector<std::array<U,2>>{{0xA3000,12}},"fallback source math publishes actual descriptor consumed by compact");}
    for(U angle:{0xC3AF0000u,0x420C0000u,0x420C0001u,0x43AF0000u}){Compact c;c.j.c.m.put(Case::current+0xB0,0x40);c.entry(0,1,1,1,angle);c.run();const bool accepted=angle!=0x420C0001;c.normal(accepted?0xDEADBEEF:0);
        check(c.j.callers.back()==0x414C3E71&&c.allocation.releases.size()==U(accepted),"literal wrapped angular boundary changes real compact selection and cleanup");}
    {Compact c;c.entry();c.j.action=[&](const Entry& e,Phase&,FpPhase&){if(c.j.guards==1){const auto b=bytes(0x12340000);e.native().storage.write_bytes(c.j.c.q-0x20,b);}};c.run();
        check(c.j.c.cpu.exception_chain_head()==0x12340000&&c.j.c.cpu.reg(R::Eax).read()==0xDEADBEEF,"nested actual primitive can alter outer physical saved FS0 consumed by compact epilogue");}
    {Compact c;c.entry();c.j.c.on_return=[&](const Entry& e,Phase& returned){if(e.native().call.instruction==0x413FE83B)returned.gp[U(R::Esi)]=0x12345678;};c.run();
        check(c.j.c.cpu.reg(R::Eax).read()==0x12345678,"actual release-returned current ESI controls final raw compact result after real math");}
    for(U site:{0x414C398Du,0x414C3B01u,0x414C4241u}){Compact c;c.j.c.m.put(Case::current+0xB0,0);c.j.c.m.put(Case::current+0x80,1);c.entry(0,0,1,0,0,bits(100));c.j.fail_site=site;
        rejected([&]{c.run();},"required nested fmod failure propagates without fabricated compact cleanup");check(c.j.last_site==site&&c.allocation.releases.empty()&&c.j.c.m.peek(Case::optional)==0x76543210,"early and late source child failures retain physical prefix without calling release");
        rejected([&]{(void)c.j.c.cpu.reg(R::Esp).read();},"failed nested primitive poisons outer CPU");}
    {Compact c;c.entry();c.j.action=[&](const Entry&,Phase&,FpPhase&){if(c.j.guards==1)c.j.c.m.missing=Case::current+0x68;};rejected([&]{c.run();},"late collector input remains lazy through compact direct call");
        check(c.j.guards==1&&c.j.parent_stores==2&&c.allocation.releases.empty(),"late parent input retains first numerical publication and no invented cleanup");}
    {Compact c;c.entry();c.j.action=[&](const Entry&,Phase&,FpPhase&){if(c.j.guards==1){c.j.c.m.failed_address=c.j.c.bp-0x5C;c.j.c.m.prefix=2;}};rejected([&]{c.run();},"partial parent narrowing fails after actual recovered child returned");
        check(c.j.c.m.peek(c.j.c.bp-0x5C)==0xA5A50000&&c.allocation.releases.empty(),"compact prefix preserves actual narrowed bytes without later allocation cleanup");const auto sw=c.j.c.fp.read_field({Field::X87StatusWord,0},0,2);
        check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3800,"failed joined parent memory write suppresses x87 pop");}
    {Compact c;c.entry();c.allocation.fail=true;rejected([&]{c.run();},"actual final release failure follows completed real collector and fmod source");
        check(c.j.guards==3&&c.allocation.releases.size()==1&&c.j.c.m.peek(Case::optional)==0x76543210,"release effect failure preserves selected raw source output and exact primitive prefix");}
}
}
int main(){using namespace compact_fmod_join;try{compact_fmod_join::cases();std::cout<<"compact/collector/fmod source joins: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"compact/fmod join after "<<checks<<": "<<e.what()<<'\n';return 1;}}
