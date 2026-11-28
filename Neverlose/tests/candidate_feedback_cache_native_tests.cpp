#include "candidate_feedback_cache_native_test_access.hpp"
#include "candidate_feedback_query_native_fixture.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>

namespace {
using namespace query_fixture;
std::set<U> coverage;
struct Data final:fc::CandidateEntryStateNativeData {
    U calls{};
    U tls_array_word_for_fs2c_load(U)override { ++calls;throw Failure{}; }
};
struct Fixture;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects,
    fc::TargetFeedbackCompactNativeEffects,fc::CandidateFeedbackCachedReaderNativeEffects {
    Fixture& f;
    explicit Effects(Fixture& owner):f(owner) {}
    void thread_header_41da7c6a(const Entry&,const FpView&)override { throw Failure{}; }
    void thread_footer_41da7ce4(const Entry&,const FpView&)override { throw Failure{}; }
    void register_atexit_41da7e9b(const Entry&,const FpView&)override { throw Failure{}; }
    void actor_virtual24_from_target(const Entry&,const FpView&,U,U)override { throw Failure{}; }
    void actor_virtual28_from_target(const Entry&,const FpView&,U,U)override { throw Failure{}; }
    void diagnostic_formatter_41bc0660(const Entry&,const FpView&)override { throw Failure{}; }
    void collect_414c3840(const Entry&,const FpView&)override;
    void release_41da7be5(const Entry&,const FpView&)override;
    void terminal_42028cef(const Entry&,const FpView&)override { throw Failure{}; }
    void reader_413fe970(const Entry&,const FpView&)override;
};
struct Fixture {
    static constexpr U entry=0x40000,redirected=0x41000,profile=0x70000,q=0x6000,s=q-4;
    static constexpr U old_si=0xAABBCCDD,object=0xABCD1234,target=3,reference=0x62000;
    Backing m;CpuInputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;
    fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Data data;Effects effects;fc::CandidateFeedbackCacheNativeComponents components;
    fc::CandidateNativeCallBoundary parent;
    bool compact,trace,nonempty=true,throw_reader=false,throw_collect=false;
    U result=0xF13579BD,stamp=0x12345678;
    std::vector<U> sites,rows;
    fc::feedback_cache_tests::Observer observer;
    std::function<void(Fixture&,const Entry&,Phase&)> on_return;
    Fixture(bool small,bool traced):inputs(m),fpin(inputs),
        cpu(m,{0x1000,0x9000,"authored cache wrappers and real child frames"},inputs,0x34),
        fp(fpin,0x34),flags(0x34),effects(*this),components{data,effects,effects,effects,effects},compact(small),trace(traced) {
        m.regions.push_back({0x4223F000,std::vector<std::uint8_t>(0x1000,0xA5)});
        m.regions.push_back({0x424B0000,std::vector<std::uint8_t>(0xA0000,0xA5)});
        for(U n=0;n<8;++n)cpu.define_register(static_cast<R>(n),0xB0000000+n);
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,entry);cpu.define_register(R::Esi,old_si);
        cpu.define_exception_chain_head(0xCAFEBABE);parent=cpu.begin_call(0x414AB600,5);
        m.put(s+4,object);m.put(s+8,target);m.put(s+12,reference);
        m.byte(entry+0xB0,small?0x40:0x20);m.put(0x424F639C,profile);
        m.byte(profile+0x5EE,0);m.byte(profile+0x5EC,1);m.byte(profile+0x5ED,1);
        m.byte(profile+0x296D6,0);m.byte(profile+0x296D4,0);m.byte(profile+0x296D5,0);
        m.put(0x4223FE60,0);m.put(0x424F4B18,stamp);m.put(0x424B1C98,0x80000);
        m.put(entry+0x50,0x11223344);m.put(entry+0x54,stamp);
        m.put(entry+0x8C,0x55667788);m.put(entry+0x4C,stamp);m.put(entry+0x58,0x99AABBCC);
        m.clear();
    }
    void capture(const Entry& e,U pop,U value) {
        Phase p;
        for(U n=0;n<8;++n)p.gp[n]=cpu.reg(static_cast<R>(n)).read();
        p.gp[static_cast<U>(R::Esp)]=e.native().call.entry_esp+4+pop;
        p.gp[static_cast<U>(R::Eax)]=value;p.fs=0xD0000000+static_cast<U>(e.native().call.phase.ordinal);
        p.fp_word=0x89ABCDEF;
        if(on_return)on_return(*this,e,p);
        p.image=m.regions;inputs.phases.emplace(e.native().call.phase.ordinal,std::move(p));
    }
    void run() {
        try {
            if(trace)fc::feedback_cache_tests::traced(compact,parent,cpu,fp,flags,components,rows,observer?&observer:nullptr);
            else if(compact)fc::read_candidate_feedback_compact_cached_with_abi_ordinary(parent,cpu,fp,flags,components);
            else fc::read_target_feedback_cached_with_abi_ordinary(parent,cpu,fp,flags,components);
        } catch(...) { coverage.insert(rows.begin(),rows.end());throw; }
        coverage.insert(rows.begin(),rows.end());
    }
    void normal(U expected) {
        check(cpu.reg(R::Esp).read()==q+(compact?8u:12u),"cache owns actual RET8/RET12");
        check(cpu.reg(R::Esi).read()==old_si,"cache restores physical caller ESI");
        check(cpu.reg(R::Eax).read()==expected,"cache actual full DWORD EAX result");
        check(data.calls==0,"warm gate tail consumes no TLS or property backend");
    }
};
void Effects::reader_413fe970(const Entry& e,const FpView&) {
    const auto c=e.native().call;f.sites.push_back(c.instruction);
    check(c.instruction==0x413F3AA4&&c.return_eip==0x413F3AA9,"larger exact issued native reader call");
    check(word(e.stack_bytes(c.entry_esp,4))==c.return_eip,"larger physical reader return cell");
    check(e.reg(R::Ecx).read()==Fixture::entry,"larger reader actual entry ECX");
    for(U n=0;n<4;++n)check(word(e.stack_bytes(c.entry_esp+4+n*4,4))==
        std::array<U,4>{Fixture::object,Fixture::target,Fixture::reference,Fixture::entry+0x58}[n],"larger four real argument words in order");
    if(f.throw_reader) { f.m.put(Fixture::entry+0x58,0x13579BDF);throw Failure{}; }
    f.capture(e,16,f.result);
}
void Effects::collect_414c3840(const Entry& e,const FpView&) {
    const auto c=e.native().call;f.sites.push_back(c.instruction);
    check(c.instruction==0x413FE7D4,"cache invokes actual compact source collection");
    const U descriptor=word(e.stack_bytes(c.entry_esp+4,4));
    check(word(e.stack_bytes(c.entry_esp+8,4))==Fixture::entry&&word(e.stack_bytes(c.entry_esp+12,4))==0,"compact collector actual context/zero arguments");
    check(e.reg(R::Ecx).read()==0x80000+Fixture::target*68,"compact target stride/current ECX");
    if(f.throw_collect) { f.m.put(descriptor,0x13579BDF);throw Failure{}; }
    if(f.nonempty) {
        f.m.put(descriptor,0x50000);f.m.put(descriptor+4,0x50004);f.m.put(descriptor+8,0x50004);
        f.m.put(0x50000,0x51000);f.m.put(0x51014,1);f.m.byte(0x5101C,1);f.m.byte(0x51028,1);f.m.put(0x51030,f.result);
    }
    f.capture(e,12,0x88776655);
}
void Effects::release_41da7be5(const Entry& e,const FpView&) {
    f.sites.push_back(e.native().call.instruction);
    check(word(e.stack_bytes(e.native().call.entry_esp+4,4))==0x50000&&
        word(e.stack_bytes(e.native().call.entry_esp+8,4))==4,"real compact source release physical operands");
    f.capture(e,0,0xDDEEFFAA);
}

void enabled_and_disabled(bool trace) {
    for(bool compact:{false,true})for(U enabled:{0u,1u}) {
        Fixture f(compact,trace);if(!enabled)f.m.byte(Fixture::entry+0xB0,0);
        f.run();f.normal(enabled?(compact?0x11223344u:0x55667788u):0u);
        check(f.sites.empty(),"cache hit/disabled do not invoke reader");
        if(!enabled)check(f.m.get(Fixture::entry+(compact?0x50:0x8C))==0&&
            f.m.get(Fixture::entry+(compact?0x54:0x58))==0,"disabled clear actual selected fields");
    }
    for(bool compact:{false,true})for(U selector=0;selector<256;++selector) {
        Fixture f(compact,trace);f.m.byte(Fixture::profile+0x5EE,selector);
        f.m.byte(Fixture::profile+0x5EC,selector==0?0u:1u);f.m.byte(Fixture::profile+0x5ED,selector==0?1u:0u);
        f.run();f.normal(0);check(f.sites.empty(),"all selector bytes retain CMP/SBB selected disabled byte");
    }
    {Fixture f(true,trace);f.m.byte(Fixture::profile+0x296D4,1);f.run();f.normal(0);
        check(f.m.get(Fixture::entry+0x50)==0&&f.m.get(Fixture::entry+0x54)==0,"actual gate fast AL1 clears compact cache");}
}
void misses_and_live_state(bool trace) {
    for(bool compact:{false,true})for(bool nonempty:{false,true}) {
        Fixture f(compact,trace);f.nonempty=nonempty;f.m.put(Fixture::entry+(compact?0x54:0x4C),0);
        f.on_return=[](Fixture& x,const Entry&,Phase&){x.m.put(0x424F4B18,0x2468ACE0);};
        f.run();f.normal(compact&&!nonempty?0:f.result);
        check(f.m.get(Fixture::entry+(compact?0x50:0x8C))==(compact&&!nonempty?0:f.result),"miss publishes actual child result");
        check(f.m.get(Fixture::entry+(compact?0x54:0x4C))==0x2468ACE0,"miss reads fresh stamp after actual child mutation");
        check(f.sites.front()==(compact?0x413FE7D4u:0x413F3AA4u),"actual recovered reader reached");
    }
    {Fixture f(false,trace);f.m.put(Fixture::entry+0x4C,0);
        f.on_return=[](Fixture& x,const Entry&,Phase& p){p.gp[static_cast<U>(R::Esi)]=Fixture::redirected;x.m.put(Fixture::redirected+0x8C,0xAAAAAAAA);};
        f.run();f.normal(f.result);check(f.m.get(Fixture::entry+0x8C)==0x55667788&&f.m.get(Fixture::redirected+0x8C)==f.result,"larger publication follows actual returned ESI");}
    {Fixture f(false,trace);f.m.put(Fixture::entry+0x4C,0);
        f.on_return=[](Fixture& x,const Entry&,Phase& p){p.gp[static_cast<U>(R::Esp)]=0x7000;x.m.put(0x7000,0x1234ABCD);x.m.put(0x7004,x.parent.return_eip);};
        f.run();check(f.cpu.reg(R::Esp).read()==0x7014&&f.cpu.reg(R::Esi).read()==0x1234ABCD,"actual returned ESP controls POP and RET, no inferred convention fallback");}
    {Fixture f(false,trace);f.m.put(Fixture::entry+0x4C,0);
        f.on_return=[](Fixture& x,const Entry&,Phase&){x.m.put(Fixture::s-4,0xFEEDFACE);};
        f.run();check(f.cpu.reg(R::Esi).read()==0xFEEDFACE,"current returned savedESI bytes replace entry snapshot");}
    {Fixture f(true,trace);f.m.short_read=std::pair{Fixture::s+4,1u};f.m.short_count=0;f.m.put(Fixture::entry+0x54,0);f.run();f.normal(f.result);
        check(f.m.read_count[Fixture::s+4]==0,"compact unused first argument stays genuinely unavailable");}
}
void failures(bool trace) {
    for(bool compact:{false,true})for(U prefix=0;prefix<4;++prefix) {
        Fixture f(compact,trace);f.m.byte(Fixture::entry+0xB0,0);const U a=Fixture::entry+(compact?0x50:0x8C);
        f.m.put(a,0xA5A5A5A5);f.m.failed_write=std::pair{a,1u};f.m.write_prefix=prefix;
        rejected([&]{f.run();});const auto b=f.m.bind_bytes(a,4);for(U n=0;n<4;++n)check(b[n]==(n<prefix?0:0xA5),"disabled clear exact completed prefix");
        check(f.m.write_count[Fixture::entry+(compact?0x54:0x58)]==0,"first partial clear precedes second clear");
    }
    for(bool compact:{false,true}) {
        Fixture f(compact,trace);f.m.put(Fixture::entry+(compact?0x54:0x4C),0);f.throw_collect=compact;f.throw_reader=!compact;
        rejected([&]{f.run();});check(!f.sites.empty(),"native algorithm failure occurs at actual reached boundary");
        check(f.m.get(Fixture::entry+(compact?0x50:0x8C))==(compact?0x11223344u:0x55667788u),"failed child does not publish new cached result");
    }
    {Fixture f(false,trace);f.run();const auto writes=f.m.writes.size();rejected([&]{f.run();});check(f.m.writes.size()==writes,"closed cache entry cannot execute again");}
}
}
int main() {
    try {
        for(bool trace:{false,true}) { enabled_and_disabled(trace);misses_and_live_state(trace);failures(trace); }
        check(coverage.size()==67,"supplementary exact34+33 wrapper address coverage");
        std::ofstream output("feedback-cache-coverage.txt");for(U va:coverage)output<<std::hex<<va<<'\n';
        std::cout<<"feedback cache native: "<<checks<<" checks passed\n";return 0;
    } catch(const std::exception& e) { std::cerr<<"feedback cache after "<<checks<<": "<<e.what()<<'\n';return 1; }
}
