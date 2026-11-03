#include "candidate_worker_leaves_native_fixture.hpp"
using namespace worker_leaf_fixture;
namespace {
constexpr U p=Backing::profile,a=Backing::actor;
void issued_entry(bool trace){
    for(bool getter:{false,true}){
        Case forged(trace,getter);forged.call.instruction+=1;
        caught<fc::UnsupportedCandidateNativeAbiPath>([&]{forged.run();});
        check(forged.storage.reads.empty()&&forged.storage.writes.empty(),"forged issued boundary has no own storage effects");
        check(forged.cpu.reg(R::Eax).read()==Case::ax_seed,"forged call precedes source GP assignments");
        Case wrong(trace,getter);wrong.cpu.define_register(R::Esp,wrong.call.entry_esp-4);
        caught<fc::UnsupportedCandidateNativeAbiPath>([&]{wrong.run();});
        check(wrong.storage.reads.empty()&&wrong.cpu.reg(R::Eax).read()==Case::ax_seed,"physical ESP guard precedes source reads/register effects");
        for(U position:std::array<U,4>{0x17FCu,0x1800u,0x1804u,0x18FCu}){
            Case f(trace,getter,true,false,position);f.run();f.cleanup();
            check(f.call.pre_call_esp==position&&f.call.entry_esp==position-4,"actual five-byte caller CALL has no argument pushes");
            auto next=f.cpu.begin_call(0x414A8061u,5);check(next.phase.ordinal==f.call.phase.ordinal+1,"closed leaf consumes exactly its existing call, no hidden ordinal");
        }
    }
}
void lazy_incoming_GP(bool trace){
    Case missing(trace,false,false);missing.storage.byte(p+0xC7C,1);missing.run();missing.cleanup();
    check(missing.cpu.reg(R::Eax).read_masked(0xFFu)==1,"early AL succeeds with wholly unavailable original EAX");
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)missing.cpu.reg(R::Eax).read();});
    check(missing.inputs.gp_reads.empty(),"unbound upper bits have no calling-convention fallback");
    Case partial(trace,false,false);partial.cpu.reg(R::Eax).write_masked(0xFFFFu,0xBEEFu);partial.storage.byte(p+0xC7C,2);partial.run();
    check(partial.cpu.reg(R::Eax).read_masked(0xFFFFu)==0xBE01u,"AL assignment preserves actual known AH independently of unavailable high16");
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)partial.cpu.reg(R::Eax).read();});
    Case deferred(trace,false,false,true);deferred.storage.byte(p+0xC7C,1);deferred.run();deferred.cleanup();
    check(deferred.inputs.gp_reads.size()==1&&deferred.inputs.gp_reads[0].second==R::Esp,"entry/control acquires returned actual ESP only, not unused GP");
    auto held=deferred.cpu.reg(R::Eax);deferred.cpu.define_register(R::Eax,0);
    check(held.read()==0xA1B2C301u&&deferred.cpu.reg(R::Eax).read()==0,"retained partial output acquires original immutable actual phase");
    check(deferred.inputs.gp_reads.size()==2&&deferred.inputs.gp_reads.back().second==R::Eax&&deferred.inputs.gp_reads.back().first==*deferred.inputs.phase,"preserved high24 asks exact named formatter normal-return phase once");
    Case unavailable(trace,false,false,true);unavailable.inputs.values.erase(R::Eax);unavailable.storage.byte(p+0xC7C,1);unavailable.run();
    check(unavailable.cpu.reg(R::Eax).read_masked(0xFFu)==1&&unavailable.inputs.gp_reads.size()==1,"missing actual high24 does not affect completed AL-only child/caller");
    caught<Failure>([&]{(void)unavailable.cpu.reg(R::Eax).read();});
    Case getter(trace,true,false,true);getter.run();getter.cleanup();check(getter.cpu.reg(R::Eax).read()==0x12345678u,"getter overwrites unavailable incoming actual EAX");
    check(getter.inputs.gp_reads.size()==2&&getter.inputs.gp_reads[1].second==R::Ecx,"getter consumes full actual ECX only in addition to control ESP");
    for(R reg:std::array<R,4>{R::Ebx,R::Esi,R::Edi,R::Ebp}){
        Case f(trace);f.cpu.define_register(reg,0xFEED1234u);f.run();check(f.cpu.reg(reg).read()==0xFEED1234u,"unwritten full GP state retained without save/restore overlay");
    }
}
void first_CMP_SBB(bool trace){
    struct Sample{U selector,expected;};
    constexpr std::array<Sample,4> samples{{{0,0xC7C},{1,0xC7D},{2,0xC7D},{0xFF,0xC7D}}};
    for(auto s:samples)for(U selected:std::array<U,2>{1,0x80}){
        Case f(trace);f.storage.byte(p+0xC7E,s.selector);f.storage.byte(p+s.expected,selected);f.run();f.condition(0xA1B2C301u,p,s.expected);
        check(f.storage.reads.size()==4&&f.storage.reads[2]==std::pair{p+s.expected,1u},"unsigned first carry chooses exact live byte, early RET skips all later groups");
        check(!f.storage.occurrences.contains(0x4223F42Cu),"early true does not acquire bypass global");
    }
}
void global_bypass(bool trace){
    for(U bypass:std::array<U,4>{0,1,2,0xFF}){
        Case f(trace);f.storage.byte(0x4223F42Cu,bypass);f.storage.byte(p+0xB8C,0);f.storage.put(a+0x190,1);f.run();f.condition(0,p,bypass?0xC7Cu:3u);
        check(f.storage.occurrences.contains(p+0xB48)==(bypass==0),"nonzero global skips first actor loads without acquiring a typed actor");
        check(f.storage.occurrences.contains(p+0xB8E)==(bypass!=0),"first actor mismatch rejects before second selector, bypass reaches it");
    }
}
void first_actor_and_full_index(bool trace){
    for(U index:std::array<U,2>{0,255})for(U value:std::array<U,5>{0,1,2,3,0xFFFFFFFFu}){
        Case f(trace);f.storage.byte(a+0x18C,index);const U cell=index==0?a+0x184u:a+0x580u;f.storage.put(cell,value);f.storage.byte(p+0xB8C,0);
        f.run();f.condition(0,p,index);
        check(f.storage.occurrences[cell]==1,"full zero-extended byte index selects literal original DWORD extent");
        check(f.storage.occurrences.contains(p+0xB8E)==(value==2),"first actor comparison requires exact full DWORD2");
    }
}
void second_CMP_SBB(bool trace){
    struct Sample{U selector,expected;};constexpr std::array<Sample,4> samples{{{0,0xB8C},{1,0xB8D},{2,0xB8D},{0xFF,0xB8D}}};
    for(auto s:samples)for(U selected:std::array<U,2>{0,7}){
        Case f(trace);f.storage.byte(0x4223F42Cu,1);f.storage.byte(p+0xB8E,s.selector);f.storage.byte(p+0xB8C,0);f.storage.byte(p+0xB8D,0);f.storage.byte(p+s.expected,selected);
        f.run();f.condition(selected?0x70000101u:0u,selected?3u:p,0xC7C);
        check(f.storage.occurrences[p+s.expected]==1,"second unsigned carry chooses sourceB8C/B8D actual byte");
        check(f.storage.occurrences.contains(p+0xB48)==(selected!=0),"second selected zero skips fresh actor group and full-XORs result");
    }
}
void late_SETE_bits(bool trace){
    for(U actor:std::array<U,3>{a,0x700003CCu,0u})for(U index:std::array<U,2>{0,255})for(U value:std::array<U,3>{2,1,0xFFFFFFFFu}){
        Case f(trace);f.storage.byte(0x4223F42Cu,0xFF);f.storage.put(p+0xB48,actor);f.storage.byte(actor+0x18C,index);
        f.storage.put(actor+(index==0?0x184u:0x580u),value);f.run();
        const U expected=(actor&0xFFFFFF00u)|(value==2?1u:0u);f.condition(expected,index,0xC7C);
        check((f.cpu.reg(R::Eax).read_masked(0xFFu)!=0)==(value==2),"actual caller AL predicate independent from preserved high24");
        if(actor!=0&&value!=2)check(expected!=0&&f.cpu.reg(R::Eax).read_masked(0xFFu)==0,"late false preserves nonzero actual actor high bits");
    }
}
void fresh_read_occurrences(bool trace){
    Case f(trace);f.run();f.condition(0x70000101u,3,3);
    const std::vector<std::pair<U,U>> expected{{0x424F639Cu,4},{p+0xC7E,1},{p+0xC7C,1},{0x4223F42Cu,1},
        {p+0xB48,4},{a+0x18C,1},{a+0x190,4},{p+0xB8E,1},{p+0xB8C,1},
        {p+0xB48,4},{a+0x18C,1},{a+0x190,4},{f.call.entry_esp,4}};
    check(f.storage.reads==expected,"all12 actual load occurrences and actualRET retain exact source order/width");
    check(f.storage.occurrences[p+0xB48]==2&&f.storage.occurrences[a+0x18C]==2&&f.storage.occurrences[a+0x190]==2,"fresh second actor/index/array loads are not memoized");
}
void every_read_failure_prefix(bool trace){
    struct Site{U address,occurrence,width,ax,cx,dx,va;};
    const std::array<Site,12> sites{{
        {0x424F639Cu,1,4,Case::ax_seed,0x11223344u,Case::dx_seed,0x414F2240u},
        {p+0xC7E,1,1,Case::ax_seed,p,Case::dx_seed,0x414F2246u},
        {p+0xC7C,1,1,0xA1B2C301u,p,0xC7C,0x414F2257u},
        {0x4223F42Cu,1,1,0xA1B2C301u,p,0xC7C,0x414F225Eu},
        {p+0xB48,1,4,0xA1B2C301u,p,0xC7C,0x414F2267u},
        {a+0x18C,1,1,a,p,0xC7C,0x414F226Du},
        {a+0x190,1,4,a,p,3,0x414F2274u},
        {p+0xB8E,1,1,a,p,3,0x414F227Eu},
        {p+0xB8C,1,1,0xB8C,p,3,0x414F228Du},
        {p+0xB48,2,4,0xB8C,p,3,0x414F2293u},
        {a+0x18C,2,1,a,p,3,0x414F2299u},
        {a+0x190,2,4,a,3,3,0x414F22A0u}}};
    for(U i=0;i<sites.size();++i){const auto s=sites[i];
        for(U failure=0;failure<=s.width;++failure){
            Case f(trace);f.cpu.define_register(R::Ecx,0x11223344u);f.cpu.define_register(R::Edx,Case::dx_seed);
            if(failure==s.width)f.storage.missing=std::pair{s.address,s.occurrence};
            else{f.storage.short_at=std::pair{s.address,s.occurrence};f.storage.short_count=failure;}
            caught<std::exception>([&]{f.run();});
            check(f.cpu.reg(R::Esp).read()==f.call.entry_esp&&f.storage.writes.empty(),"failed direct read has no invented RET/cleanup/memory publication");
            check(f.cpu.reg(R::Eax).read()==s.ax&&f.cpu.reg(R::Ecx).read()==s.cx&&f.cpu.reg(R::Edx).read()==s.dx,"each failed load retains exact preceding current GP assignments");
            check(f.storage.reads.size()==W(i)+1&&f.storage.reads.back()==std::pair{s.address,s.width},"missing/short site stops at exact reached occurrence and width");
            check(f.inputs.fs_reads==0&&f.inputs.stack_reads==0&&f.inputs.gp_reads.empty(),"read failure requires no logical result/FS/opaque phase");
            if(trace)check(f.reached.back()==s.va,"supplementary failure trace ends at exact original load row");
            (void)f.cpu.primitive_context(f.call);
        }
    }
    for(U done=0;done<5;++done){
        Case f(trace,true);if(done==4)f.storage.missing=std::pair{0xE960u,1u};else{f.storage.short_at=std::pair{0xE960u,1u};f.storage.short_count=done;}
        caught<std::exception>([&]{f.run();});check(f.cpu.reg(R::Eax).read()==Case::ax_seed&&f.cpu.reg(R::Esp).read()==f.call.entry_esp,"getter failed full load precedes EAX publication/RET");
        check(f.storage.reads.size()==1&&f.storage.reads[0]==std::pair{0xE960u,4u},"thirteenth direct read has exact requested DWORD extent");
    }
}
void getter_addresses_and_demand(bool trace){
    struct Sample{U cx,address,value;};
    constexpr std::array<Sample,6> samples{{{0x5000,0xE960,0},{0,0x9960,0xFFFFFFFFu},{0xFFFF8000u,0x1960,0x11223344u},
        {0xFFFFFFFFu,0x995F,0x80ABCDEFu},{0x5001,0xE961,0x12345678u},{0xFFFF66A0u,0,0xDEADC0DEu}}};
    for(auto s:samples){Case f(trace,true,false);f.cpu.define_register(R::Ecx,s.cx);f.storage.put(s.address,s.value);f.run();f.cleanup();
        check(f.cpu.reg(R::Eax).read()==s.value&&f.cpu.reg(R::Ecx).read()==s.cx,"full getter data and unchanged actual ECX");
        check(f.storage.reads[0]==std::pair{s.address,4u},"literal independent getter address oracle covers zero/unaligned/32bit wrapping");
    }
    Case missing(trace,true,false,true);missing.inputs.values.erase(R::Ecx);caught<Failure>([&]{missing.run();});
    check(missing.storage.reads.empty()&&missing.cpu.reg(R::Esp).read()==missing.call.entry_esp,"missing full actual ECX fails before getter storage load");
    Case partial(trace,true,false,true);partial.cpu.reg(R::Ecx).write_masked(0xFFu,0x22);partial.inputs.values.erase(R::Ecx);caught<Failure>([&]{partial.run();});
    check(partial.cpu.reg(R::Ecx).read_masked(0xFFu)==0x22&&partial.storage.reads.empty(),"partial known ECX cannot stand in for full address input");
}
void coherent_CALL_aliases(bool trace){
    Case getter(trace,true);getter.cpu.define_register(R::Ecx,getter.call.entry_esp-0x9960u);getter.run();getter.cleanup();
    check(getter.cpu.reg(R::Eax).read()==0x414A8066u&&getter.storage.reads==std::vector<std::pair<U,U>>{{getter.call.entry_esp,4},{getter.call.entry_esp,4}},"getter object load andRET consume same actual CALL word");
    Case condition(trace);const U profile=condition.call.entry_esp-0xC7Eu;condition.storage.put(0x424F639Cu,profile);condition.storage.byte(condition.call.entry_esp-1,9);condition.run();condition.condition(0xA1B2C301u,profile,0xC7D);
    check(condition.storage.reads[1]==std::pair{condition.call.entry_esp,1u},"selector byte sees actual postCALL F3, not pristine authored profile input");
    Case outside(trace,true);outside.cpu.define_register(R::Ecx,0);outside.storage.put(0x9960,0x76543210u);outside.run();outside.cleanup();
    check(outside.cpu.reg(R::Eax).read()==0x76543210u,"actual object read outside CPU stack envelope remains valid object storage");
}
void actual_RET_prefixes(bool trace){
    for(U route=0;route<4;++route)for(U failure=0;failure<6;++failure){
        Case f(trace,route==3);U output=route==3?0x12345678u:0x70000101u;U ret=route==3?0x41B70936u:0x414F22ABu;
        if(route==0){f.storage.byte(p+0xC7C,1);output=0xA1B2C301u;ret=0x414F225Du;}
        if(route==1){f.storage.put(a+0x190,0);output=0;ret=0x414F22AEu;}
        if(failure==5)f.storage.put(f.call.entry_esp,0x12345678u);
        else if(failure==4)f.storage.missing=std::pair{f.call.entry_esp,1u};
        else{f.storage.short_at=std::pair{f.call.entry_esp,1u};f.storage.short_count=failure;}
        caught<std::exception>([&]{f.run();});
        check(f.cpu.reg(R::Eax).read()==output&&f.cpu.reg(R::Esp).read()==f.call.entry_esp,"failed/wrong actualRET follows completed GP output and leaves physicalESP unadvanced");
        check(f.inputs.fs_reads==0&&f.storage.writes.empty(),"read-denied return retains initial write-only CALL without invented saves/FS0/cleanup");
        if(trace)check(f.reached.back()==ret,"each of four rawRET sites checked after exact source prefix");
        (void)f.cpu.primitive_context(f.call);
    }
}
void actual_callers_and_coverage(bool trace){
    Case late_false(trace);late_false.storage.byte(0x4223F42Cu,1);late_false.storage.put(a+0x190,1);late_false.run();
    check(late_false.cpu.reg(R::Eax).read()!=0&&late_false.cpu.reg(R::Eax).read_masked(0xFFu)==0,"corroborated414A72F3 TEST AL has false result even with nonzero fullEAX");
    check(late_false.call.return_eip==0x414A72F3u&&late_false.call.instruction+5==late_false.call.return_eip,"condition call/TEST boundary uses exact original five bytes");
    for(U object:std::array<U,3>{0,0x70000000u,0x70000100u}){
        Case f(trace,true);f.storage.put(0xE960,object);if(object)f.storage.byte(object+0x109,object==0x70000000u?0u:7u);f.run();
        const U returned=f.cpu.reg(R::Eax).read();bool result=false;
        if(returned!=0)result=f.cpu.storage().read_bytes(returned+0x109u,1)[0]!=0;
        check(result==(object==0x70000100u),"corroborated getter caller TEST-fullEAX then actual returned+109 byte predicate");
        check(f.call.return_eip==0x414A8066u,"getter exact five-byte CALL return joins TEST EAX");
        if(object==0)check(!f.storage.occurrences.contains(0x109u),"null getter result caller skips later byte read");
    }
}
} // namespace
int main(){try{
    for(bool trace:{false,true}){
        issued_entry(trace);lazy_incoming_GP(trace);first_CMP_SBB(trace);global_bypass(trace);first_actor_and_full_index(trace);
        second_CMP_SBB(trace);late_SETE_bits(trace);fresh_read_occurrences(trace);every_read_failure_prefix(trace);
        getter_addresses_and_demand(trace);coherent_CALL_aliases(trace);actual_RET_prefixes(trace);actual_callers_and_coverage(trace);
    }
    check(rows.size()==28,"supplementary renamed source reaches all28 selected original instructions");
    check(public_entries==traced_entries,"all authored behavioral cases repeat separately through public and supplementary source entries");
    std::ofstream output("worker-leaf-native-coverage.json");output<<"{\"rows\":[";bool comma=false;
    for(U va:rows){if(comma)output<<',';output<<va;comma=true;}
    output<<"],\"public_entries\":"<<public_entries<<",\"traced_entries\":"<<traced_entries<<",\"fixture_groups\":13}\n";
    output.close();check(bool(output),"write supplementary coverage record");
    std::cout<<"candidate worker leaves native: "<<checks<<" checks passed; rows "<<rows.size()<<" public "<<public_entries<<" traced "<<traced_entries<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"worker leaves after "<<checks<<": "<<e.what()<<'\n';return 1;}}
