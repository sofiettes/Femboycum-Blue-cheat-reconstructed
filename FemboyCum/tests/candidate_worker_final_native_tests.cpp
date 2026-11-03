#include "candidate_worker_final_native_fixture.hpp"
#include "candidate_worker_final_native_literal_seeds.hpp"

namespace {
using Context=fc::CandidateNativePrimitiveCallContext;
struct ParentFixture final:NativeCase,fc::CandidateWorkerFinalNativeEffects,
    fc::CandidateWorkerFinalNativeData,fc::CandidatePrimitiveBankNativeEffects,
    fc::CandidateContextHistoryNativeEffects,fc::CandidateContextLookupNativeEffects,
    fc::CandidateContextGeneratorCalls {
    static constexpr U candidate=0xB00000u,entry_record=0xC00000u,context=0xD00000u,
        bank_entries=0xE10000u,shape=0xE20000u,bank_data=0xE30000u,
        index_table=0xF00000u,history=0xF10000u,entity=0xF20000u,entity_table=0xF21000u,
        parent_S=0x9004000u,worker_sp=parent_S+0x190Cu,cookie=0xC370C00Du;
    fc::CandidateContextGeneratorComponents generator{*this,*this};
    fc::CandidateWorkerFinalNativeComponents components{*this,*this,generator,*this,*this,*this,*this};
    U entry_candidate=candidate,entry_worker_sp=worker_sp;
    bool bind_entry_candidate=true,fail_entry_fs=false;
    std::optional<U> deny_write,partial_write;
    std::size_t partial_prefix{};
    U stack_coverage_begin=stack_begin;
    U entity_result{},engine_integer{},next_allocation=0x1100000u;
    std::vector<std::array<U,4>> copies;std::vector<std::array<U,3>> fills;
    std::vector<std::pair<double,double>> moduli;
    std::vector<U> entity_calls,initial_fs_queries;
    std::vector<std::string> diagnostics;
    std::vector<std::pair<U,std::vector<std::uint8_t>>> source_writes;
    std::optional<U> throw_site;
    ParentFixture(){
        seed_parent_bank_literals(*this);
        map(candidate,0x400);map(entry_record,0x7000);map(context,0x12000);
        map(bank_entries,64);map(shape,64);map(bank_data,0x4000,0xDC);
        map(index_table,0x100);map(history,0x100);map(entity,0x100);map(entity_table,0x100);
        map(0x7FFE0000u,0x1000);
        put(0x42262700u,cookie);put(0x424B004Cu,context);put(0x424F45B0u,context);
        put(0x424B1C74u,10);put(0x424F4B7Cu,0);put(context+0x10930u,0);put(context+0x4Cu,9);
        put(0x424B1C98u,index_table);putb(index_table+8u,1);putb(index_table+9u,1);
        put(context+4u,0);put(context+0xD0Cu,1);put(context+0xF3Cu,history);put(context+0xF40u,history+0x38u);put(context+0xF44u,history+0x38u);
        putb(history+1u,1);put(entity,entity_table);put(entity_table+0xCu,0xE17C000Cu);operands[0x4135F366u]=entity;
        put(context+0xCE0u,1);put(0x4223DC24u,0);
        put(candidate,actor);put(candidate+4u,entry_record);put(candidate+0x4Cu,0);put(candidate+0xDCu,0);
        put(entry_record+0xB0u,0);put(entry_record+0x38u,0);put(entry_record+0x68u,0);
        for(U offset:{0u,4u,8u,0xCu,0x1Cu,0x20u,0x24u,0x2Cu,0x30u,0x34u}){put(history+offset,0);put(context+0xF04u+offset,0);}
        putb(history+1u,1);
        process_inputs(3);put(actor+0x158u,0);put(0x42501CA8u,0x1A0u);put(actor+0x1A0u,0);put(0x42501CB0u,0x1A4u);put(actor+0x1A4u,bits(1));
        for(U i=0;i<3;++i){
            const U p=entry_record+0xC0u+i*48u;
            for(U n=0;n<12;++n)put(p+n*4u,0);
            put(p,bits(1));put(p+0x14u,bits(1));put(p+0x28u,bits(1));put(p+0x2Cu,bits(float(10+i*10)));
        }
        for(U i=0;i<3;++i)put(0x42077EA8u+i*4u,0);
        for(U n=0;n<12;++n)put(bank_entries+n*4u,bits((n==0||n==5||n==10)?1.0f:0.0f));
        put(bank_entries+0x30u,shape);put(bank_entries+0x34u,0);put(shape,0);
        for(U i=0;i<3;++i){put(shape+8u+i*4u,bits(-1));put(shape+0x14u+i*4u,bits(1));}put(shape+0x30u,bits(1));
        put(0x424B34F0u,bank_entries);put(0x424B34F4u,bank_entries+64u);put(0x424B34F8u,bank_entries+64u);
        for(U i=0;i<4;++i){const U d=candidate+0x13Cu+i*12u,p=bank_data+i*0x1000u;put(d,p);put(d+4u,p+80u);put(d+8u,p+80u);}
    }
    U tls_array_word_for_fs2c_load(U site)override{return NativeCase::tls_array_word_for_fs2c_load(site);}
    void write_bytes(U token,std::span<const std::uint8_t> bytes)override{
        source_writes.emplace_back(token,std::vector<std::uint8_t>(bytes.begin(),bytes.end()));
        if(deny_write&&token==*deny_write)throw Failure{};
        if(partial_write&&token==*partial_write){const auto destination_bytes=Case::bind_bytes(token,U(bytes.size()));std::memcpy(destination_bytes.data(),bytes.data(),partial_prefix);throw Failure{};}
        NativeCase::write_bytes(token,bytes);
    }
    U exception_chain_head_at_entry()override{initial_fs_queries.push_back(0);if(fail_entry_fs)throw Failure{};return NativeCase::entry_fs;}
    U integer_virtual34_from_target(const Entry& entry,U table_value,U target)override{return NativeCase::integer_virtual34_from_target(entry,table_value,target);}
    void actual_start(const Entry& entry){NativeCase::start(entry);if(throw_site==entry.native().call.instruction)throw Failure{};}
    void format_41bc0660(const Entry& entry)override{
        actual_start(entry);const auto bytes=entry.native().storage.read_bytes(arg(entry,0),16);
        diagnostics.emplace_back(reinterpret_cast<const char*>(bytes.data()));if(on_format)on_format();finish(entry);
    }
    void copy_4200c9a0(const Entry& entry)override{
        actual_start(entry);const U destination=arg(entry,0),source=arg(entry,1),count=arg(entry,2);
        copies.push_back({entry.native().call.instruction,destination,source,count});if(count>0x100000u)throw Failure{};
        if(count){const auto bytes=entry.native().storage.read_bytes(source,count);const std::vector<std::uint8_t> captured(bytes.begin(),bytes.end());entry.native().storage.write_bytes(destination,captured);}
        finish(entry,0,destination);
    }
    U fmod_42031040_binary32(const Entry& entry)override{
        actual_start(entry);const auto bytes=entry.stack_bytes(entry.reg(Reg::Esp).read()+4u,16);
        std::array<double,2> values;std::memcpy(values.data(),bytes.data(),16);moduli.emplace_back(values[0],values[1]);
        finish(entry,0,0xFA000000u+U(entry.native().call.phase.ordinal));return bits(static_cast<float>(std::fmod(values[0],values[1])));
    }
    U allocate_aligned_41da7bac(const Entry& entry)override{
        actual_start(entry);const U count=arg(entry,0),alignment=arg(entry,1);check(alignment==16u||alignment==32u,"actual bank allocator source alignment");
        const U result=next_allocation;next_allocation+=0x10000u;map(result,count,0xDC);finish(entry,0,result);return result;
    }
    void fill_4200cf20(const Entry& entry)override{
        actual_start(entry);const U destination=arg(entry,0),value=arg(entry,1),count=arg(entry,2);fills.push_back({destination,value,count});
        if(count){const std::vector<std::uint8_t> bytes(count,std::uint8_t(value));entry.native().storage.write_bytes(destination,bytes);}finish(entry,0,destination);
    }
    void dispose_aligned_41da7bf3(const Entry& entry)override{actual_start(entry);(void)arg(entry,0);(void)arg(entry,1);(void)arg(entry,2);finish(entry);}
    U engine_integer_virtual30_from_target(U,U,U,const Context& context_value)override{
        const Entry entry(context_value.call,*active);actual_start(entry);finish(entry,0,engine_integer);return engine_integer;
    }
    U entity_virtual0c_from_target(U receiver,U table_value,U target,U index_value,const Context& context_value)override{
        const Entry entry(context_value.call,*active);actual_start(entry);entity_calls.push_back(context_value.call.instruction);
        check(receiver==entity&&table_value==entity_table&&target==0xE17C000Cu&&arg(entry,0)==index_value,"real native lookup captures target after actual argument store");
        finish(entry,4,entity_result);return entity_result;
    }
    std::uint8_t actor_virtual278_al_from_target(U,U,U,const Context&)override{throw Failure{};}
    U actor_network_virtual28_from_target(U,U,U,const Context&)override{throw Failure{};}
    // Published generator remains a real linked source dependency. Its named
    // allocator/copy/fill/CRT primitives share the checked fixture provider.
    U allocate_41da7b7c_with_abi(const Entry& entry)override{
        actual_start(entry);const U count=arg(entry,0),result=next_allocation;next_allocation+=0x10000u;map(result,count,0xDC);finish(entry,0,result);return result;
    }
    void fill_4200cf20_with_abi(const Entry& entry)override{fill_4200cf20(entry);}
    void copy_4200c9a0_with_abi(const Entry& entry)override{copy_4200c9a0(entry);}
    void dispose_41da7be5_with_abi(const Entry& entry)override{actual_start(entry);(void)arg(entry,0);(void)arg(entry,1);finish(entry);}
    U fmod_42031040_binary32_with_abi(const Entry& entry)override{return fmod_42031040_binary32(entry);}
    U sin_420338d0_binary32_with_abi(double,const Context& context_value)override{const Entry entry(context_value.call,*active);return native_math(entry,false);}
    U cos_42030390_binary32_with_abi(double,const Context& context_value)override{const Entry entry(context_value.call,*active);return native_math(entry,true);}
    U entity_list_virtual0c_from_target(U,U,U,U)override{throw Failure{};}
    U entity_list_virtual10_from_target(U,U,U,U)override{throw Failure{};}
    std::uint8_t actor_virtual278_al_from_target(U,U,U)override{throw Failure{};}
    U actor_index_virtual28_from_target(U,U,U)override{throw Failure{};}
    U resource_virtual08_from_target(U,U,U,U)override{throw Failure{};}
    void surface_virtual10_from_target(U,U,U,U,U,U,U,U)override{throw Failure{};}
    void trace_virtual14_from_target(U,U,U,U,U,U,U)override{throw Failure{};}
    U fmod_42031040_binary32(double,double)override{throw Failure{};}
    void run_parent(U timing_word=64,std::function<void(Boundary&,Abi&)> alter={}){
        Abi abi(*this,{stack_coverage_begin,std::uint64_t(stack_begin)+stack_size,"authored complete parent and all joined child CPU stack"},*this,0x50415245u);active=&abi;
        abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);
        abi.define_register(Reg::Ebp,saved_bp);if(bind_entry_candidate)abi.define_register(Reg::Ecx,entry_candidate);abi.define_register(Reg::Esp,entry_worker_sp);
        abi.push_word(timing_word);auto call=abi.begin_call(0x414A5D1Du,5);if(alter)alter(call,abi);
        try{fc::prepare_candidate_worker_final_with_abi_ordinary(call,abi,*this,components,*this);}
        catch(...){if(on_failure)on_failure(abi);active=nullptr;throw;}
        last_esp=abi.reg(Reg::Esp).read();last_fs=abi.exception_chain_head();if(on_exit)on_exit(abi);active=nullptr;
    }
};

void early_exits_and_real_success(){
    ParentFixture early;early.put(0x424F45B0u,0);early.run_parent();
    check(early.actual_sites.empty()&&early.entity_calls.empty()&&early.copies.empty()&&early.getb(ParentFixture::candidate+0x138u)==0,
        "real parent null context path runs source probe/frame/context then exits before matrix helpers");
    check(early.last_esp==ParentFixture::worker_sp&&early.last_fs==NativeCase::entry_fs&&early.initial_fs_queries==std::vector<U>{0},"parent RET4 restores actual entryFS0 after the closed probe leaves FS0 untouched");
    ParentFixture full;full.on_exit=[&](Abi& abi){check(abi.reg(Reg::Ebp).read()==NativeCase::saved_bp&&abi.reg(Reg::Ebx).read()==NativeCase::saved_bx&&
        abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.reg(Reg::Edi).read()==NativeCase::saved_di,"real complete parent consumes its source saved GP cells");};
    full.run_parent();
    check(full.getb(ParentFixture::candidate+0x138u)==1&&full.last_esp==ParentFixture::worker_sp&&full.last_fs==NativeCase::entry_fs,"real parent and all closed child joins complete candidate ready store and RET4");
    check(full.entity_calls.size()==1&&full.copies.size()==4&&full.moduli.size()==3&&full.trig_calls.size()==24&&full.index_calls==4,
        "successful parent executes real context/index/lookup, four geometry/copy/State/bank passes and three classifier/fmod loops");
    for(U i=0;i<4;++i){
        const U output=ParentFixture::bank_data+i*0x1000u;
        check(full.get(ParentFixture::candidate+0x13Cu+i*12u+4u)==output+80u,"each real bank retains actual one-record active extent");
        check(full.get(output)==bits(1)&&full.get(output+0x14u)==bits(1)&&full.get(output+0x28u)==bits(1)&&full.get(output+0x2Cu)==bits(-4),
            "independent identity local/bone transform retains State-corrected Z in each real bank");
        check(full.copies[i][3]==144u,"metadata count3 limits source scratch copy to144 bytes");
    }
    check(full.get(ParentFixture::parent_S+0xD0u+144u)==0xC7C7C7C7u,"short source copy retains actual unwritten matrix scratch remainder");
}

void entry_validation_and_probe_data(){
    for(bool forged:{false,true}){
        ParentFixture f;std::vector<std::uint8_t> before;std::size_t writes{};
        f.on_failure=[&](Abi&){check(f.snapshot(NativeCase::stack_begin,NativeCase::stack_size)==before&&f.source_writes.size()==writes&&f.actual_sites.empty(),
            "wrong physical ESP or forged issued call fails before any parent source write or primitive");};
        caught<std::runtime_error>([&]{f.run_parent(64,[&](Boundary& call,Abi& abi){
            if(forged)++call.return_eip;else abi.reg(Reg::Esp)+=4u;
            before=f.snapshot(NativeCase::stack_begin,NativeCase::stack_size);writes=f.source_writes.size();
        });});
    }
    ParentFixture real;real.put(0x424F45B0u,0);real.run_parent();
    const auto find_write=[&](U token,U word){
        for(std::size_t i=0;i<real.source_writes.size();++i){const auto& [address,bytes]=real.source_writes[i];
            if(address==token&&bytes.size()==4){U value;std::memcpy(&value,bytes.data(),4);if(value==word)return i;}}
        return real.source_writes.size();
    };
    const auto save=find_write(ParentFixture::parent_S+0x18E8u,ParentFixture::candidate);
    const auto moved=find_write(ParentFixture::parent_S-4u,0x41478543u);
    const auto frame=find_write(ParentFixture::parent_S+0x18D8u,ParentFixture::parent_S+0x1900u);
    const auto admin=find_write(ParentFixture::parent_S+0x18E8u,0xFFFFFFFFu);
    check(save<moved&&moved<frame&&frame<admin,"real probe saves candidateECX and relocates originalRET before parent frame stores reuse its savedECX cell");
    check(real.get(ParentFixture::parent_S+0x18DCu)==ParentFixture::parent_S&&real.initial_fs_queries==std::vector<U>{0}&&real.actual_sites.empty(),
        "closed probe derives actual parent frame and leaves entryFS0 live without an opaque snapshot");
    check(std::find(real.live_reads.begin(),real.live_reads.end(),std::pair{ParentFixture::parent_S,4u})!=real.live_reads.end()&&
        std::find(real.live_reads.begin(),real.live_reads.end(),std::pair{ParentFixture::parent_S-0x1000u,4u})!=real.live_reads.end(),
        "joined source probe consumes both actual page bases including below the final parent frame");
    ParentFixture changed;changed.map(0xB10000u,0x400);changed.put(0xB1004Cu,1);changed.entry_candidate=0xB10000u;
    changed.run_parent();
    check(changed.copies.empty()&&changed.get(ParentFixture::parent_S-4u)==1&&changed.getb(ParentFixture::candidate+0x138u)==0,
        "actual incoming candidateECX survives real probe save/restore and selects the native context index");
    ParentFixture shifted;shifted.put(0x424F45B0u,0);shifted.entry_worker_sp+=0x100u;shifted.run_parent();
    const U shifted_s=ParentFixture::parent_S+0x100u;
    check(shifted.get(shifted_s+0x18D8u)==shifted.entry_worker_sp-12u&&shifted.get(shifted_s+0x18DCu)==shifted_s&&
        shifted.last_esp==shifted.entry_worker_sp&&shifted.last_fs==NativeCase::entry_fs,
        "actual callerESP derives shifted parent frame and BP through complete source probe and RET4");
    ParentFixture redirected;redirected.put(0x42508430u,Case::engine);redirected.put(Case::table+0x34u,0xAABBCCDDu);redirected.convar_result=1;
    const U bp=ParentFixture::parent_S+0x1C00u;
    redirected.put(bp-12u,0x11111111u);redirected.put(bp-8u,0x22222222u);redirected.put(bp-4u,0x33333333u);
    redirected.put(bp,0x44444444u);redirected.put(bp+4u,0x414A5D22u);
    redirected.after_phase=[&](NativeCase::Snapshot& returned){if(returned.call.instruction==0x41B8AD9Cu)returned.gp[3]=bp;};
    redirected.on_exit=[&](Abi& abi){check(abi.reg(Reg::Esi).read()==0x11111111u&&abi.reg(Reg::Edi).read()==0x22222222u&&
        abi.reg(Reg::Ebx).read()==0x33333333u&&abi.reg(Reg::Ebp).read()==0x44444444u,
        "parent source POPs consume actual BP returned by a real primitive rather than a fabricated probe result");};
    redirected.run_parent();
    check(redirected.get(ParentFixture::parent_S+0x18D8u)==ParentFixture::parent_S+0x1900u&&
        redirected.last_esp==bp+12u&&redirected.last_fs==NativeCase::entry_fs,
        "actual later primitive redirects parent epilogue while the closed probe frame prefix and saved entryFS0 stay source owned");
    ParentFixture head;head.fail_entry_fs=true;head.on_failure=[&](Abi& abi){
        check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S&&abi.reg(Reg::Esi).read()==ParentFixture::parent_S,
            "missing entryFS0 leaves actual closed-probe result readable rather than poisoning an invented opaque phase");};
    caught<Failure>([&]{head.run_parent();});
    check(head.get(ParentFixture::parent_S+0x18D8u)==ParentFixture::parent_S+0x1900u&&
        head.get(ParentFixture::parent_S+0x18DCu)==ParentFixture::parent_S&&head.get(ParentFixture::parent_S+0x18E0u)==0xC7C7C7C7u&&head.actual_sites.empty(),
        "missing actual entryFS0 fails after complete probe and earlier admin stores before FS0 capture/install");
    ParentFixture missing;missing.bind_entry_candidate=false;missing.on_failure=[&](Abi& abi){
        check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S+0x18ECu&&abi.reg(Reg::Eax).read()==0x18F0u,
            "unbound incomingECX fails at real probe PUSH before any probe stack transition or frame assumption");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{missing.run_parent();});
    check(missing.get(ParentFixture::parent_S+0x18ECu)==0x41478543u&&missing.get(ParentFixture::parent_S+0x18D8u)==0xC7C7C7C7u&&missing.initial_fs_queries.empty(),
        "unbound actual candidate retains only real parent prefix and probe CALL before source ECX use");
    for(bool short_value:{false,true}){
        ParentFixture page;if(short_value)page.short_read=ParentFixture::parent_S-0x1000u;else page.missing_read=ParentFixture::parent_S-0x1000u;
        page.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S+0x18E8u&&
            abi.reg(Reg::Eax).read()==ParentFixture::parent_S-0x1000u&&abi.reg(Reg::Ecx).read()==ParentFixture::parent_S-4u,
            "missing/short below-frame page retains real probe savedESP/current page/target before POP or return relocation");};
        caught<std::runtime_error>([&]{page.run_parent();});
        check(page.get(ParentFixture::parent_S+0x18E8u)==ParentFixture::candidate&&page.get(ParentFixture::parent_S+0x18E0u)==0xC7C7C7C7u&&
            page.initial_fs_queries.empty()&&page.actual_sites.empty(),"page failure retains probe ECX save and prior source bytes with no parent frame or primitive fallback");
    }
    for(bool partial:{false,true}){
        ParentFixture store;if(partial){store.partial_write=ParentFixture::parent_S-4u;store.partial_prefix=2;}
        else store.deny_write=ParentFixture::parent_S-4u;
        store.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S-4u&&abi.reg(Reg::Eax).read()==0x41478543u&&
            abi.reg(Reg::Ecx).read()==ParentFixture::candidate,"failed relocatedRET store retains actual restoredECX and XCHGESP/EAX before realRET");};
        caught<Failure>([&]{store.run_parent();});
        check(store.get(ParentFixture::parent_S-4u)==(partial?0xC7C78543u:0xC7C7C7C7u)&&store.get(ParentFixture::parent_S+0x18D8u)==0xC7C7C7C7u,
            "read-only or partial relocatedRET retains actual completed bytes before parent frame writes");
    }
    ParentFixture coverage;coverage.stack_coverage_begin=ParentFixture::parent_S-4u;
    coverage.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S+0x18E8u&&
        abi.reg(Reg::Eax).read()==ParentFixture::parent_S-0x1000u&&abi.reg(Reg::Ecx).read()==ParentFixture::parent_S-4u,
        "insufficient joined envelope fails at real below-frame page consumption after prior source probe prefix");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{coverage.run_parent();});
    check(coverage.live_reads.back()==std::pair{ParentFixture::parent_S,4u}&&coverage.get(ParentFixture::parent_S+0x18E0u)==0xC7C7C7C7u,
        "coverage guard rejects below-frame page before unchecked backing acquisition or parent frame install");
    for(bool missing_phase:{false,true}){
        ParentFixture phase;phase.put(0x42508430u,Case::engine);phase.put(Case::table+0x34u,0xAABBCCDDu);phase.convar_result=1;
        const U reused=ParentFixture::parent_S+0x18ECu,head_word=0xFA701234u;
        if(missing_phase)phase.missing_stack=reused;
        phase.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B8AD9Cu){
            const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(head_word);entry.native().storage.write_bytes(reused,bytes);}};
        phase.after_phase=[&](NativeCase::Snapshot& returned){if(returned.call.instruction==0x41B8AD9Cu)returned.gp[1]=ParentFixture::parent_S+12u;};
        if(missing_phase){phase.on_failure=[&](Abi& abi){check(abi.reg(Reg::Esp).read()==ParentFixture::parent_S&&abi.reg(Reg::Eax).read()==1&&
            abi.reg(Reg::Esi).read()==ParentFixture::parent_S+12u,"missing actual post-primitive stack retains current phase GP before FS0 restore or POPs");};
            caught<fc::UnsupportedCandidateNativeAbiPath>([&]{phase.run_parent();});}
        else{phase.run_parent();check(phase.last_fs==head_word&&phase.last_esp==ParentFixture::worker_sp,
            "real primitive can reuse the consumed original probeRET cell and redirected ESI reloads its actual phase bytes for FS0 restore");}
        check(phase.actual_sites==std::vector<U>{0x41B8AD9Cu}&&std::any_of(phase.stack_reads.begin(),phase.stack_reads.end(),[&](auto request){
            return request==std::array<U,3>{0x41B8AD9Cu,reused,4u};}),"source-owned probe creates no opaque snapshot and later shared storage loads belong to actual virtual34 phase");
        check(std::none_of(phase.gp_reads.begin(),phase.gp_reads.end(),[](auto query){return query.first==0x4147853Eu;}),
            "later source GP consumption never acquires fabricated post-probe snapshots");
    }

}

void context_index_lookup_and_generator_joins(){
    ParentFixture negative;negative.put(ParentFixture::context+0x4Cu,12);negative.run_parent();
    check(negative.entity_calls.empty()&&negative.copies.empty()&&negative.getb(ParentFixture::candidate+0x138u)==0,"native index below minus1 exits before lookup and matrix work");
    ParentFixture exact;exact.put(ParentFixture::context+0x4Cu,11);exact.put(ParentFixture::context+0xF04u+0x24u,bits(0.25f));exact.run_parent();
    check(exact.entity_calls.size()==1&&exact.get(ParentFixture::parent_S+0xA8u)==bits(0.25f)&&exact.getb(ParentFixture::candidate+0x138u)==1,
        "exact minus1 reaches real nonpositive native lookup then actual context-F04 fallback");
    ParentFixture generated;generated.put(ParentFixture::context+0xF40u,ParentFixture::history);generated.run_parent();
    check(std::any_of(generated.frame_calls.begin(),generated.frame_calls.end(),[](auto frame){return frame[0]==0x41343200u;})&&
        generated.getb(ParentFixture::candidate+0x138u)==1,"real native lookup enters published generator source and its actual early RET before fallback parent completion");
    ParentFixture aliased;aliased.put(0x42508430u,Case::engine);aliased.put(Case::table+0x34u,0xAABBCCDDu);
    aliased.map(0x41488EF0u,0x20u);aliased.put(0x41488EFCu,0);
    bool saw_limit=false;
    aliased.before_actual=[&](const Entry& entry){
        if(entry.native().call.instruction==0x41B8AD9Cu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0x41478585u);entry.native().storage.write_bytes(ParentFixture::parent_S+12u,bytes);}
        if(entry.native().call.instruction==0x4135F393u){saw_limit=true;check(entry.reg(Reg::Ebp).read()==ParentFixture::context,
            "index consumes delta argument after parent frame8 store aliases its already pushed cell");}
    };
    aliased.after_phase=[&](NativeCase::Snapshot& phase){if(phase.call.instruction==0x41B8AD9Cu)phase.gp[4]=ParentFixture::parent_S+12u;};
    aliased.throw_site=0x4135F393u;caught<Failure>([&]{aliased.run_parent();});
    bool saw_delta=false,saw_context_after=false;
    for(const auto& [token,bytes]:aliased.source_writes)if(token==ParentFixture::parent_S+8u&&bytes.size()==4){U value;std::memcpy(&value,bytes.data(),4);
        if(value==1)saw_delta=true;else if(saw_delta&&value==ParentFixture::context)saw_context_after=true;}
    check(saw_limit&&saw_delta&&saw_context_after,"real index PUSH/store alias retains source order without typed arguments or post-frame overlays");
}

void copy_domains_and_actual_failures(){
    ParentFixture zero;zero.put(Case::model+0x9Cu,0);
    for(U i=0;i<3;++i)for(U n=0;n<12;++n)zero.put(ParentFixture::parent_S+0xD0u+i*48u+n*4u,zero.get(ParentFixture::entry_record+0xC0u+i*48u+n*4u));
    zero.missing_read=ParentFixture::entry_record+0xC0u;zero.run_parent();
    check(zero.copies.size()==4&&std::all_of(zero.copies.begin(),zero.copies.end(),[](auto copy){return copy[3]==0;}),"zero signed metadata count produces four actual zero-byte copy calls");
    for(U i=0;i<4;++i)check(zero.get(ParentFixture::bank_data+i*0x1000u+0x2Cu)==bits(10),"unwritten actual scratch matrix feeds real bank when State count is nonpositive");
    ParentFixture wrapped;wrapped.put(Case::model+0x9Cu,0xFFFFFFFFu);
    caught<Failure>([&]{wrapped.run_parent();});check(wrapped.copies.size()==1&&wrapped.copies.front()[3]==0xFFFFFFD0u&&wrapped.trig_calls.empty(),
        "negative metadata count reaches actual wrapped48-byte copy length before backend failure");
    ParentFixture format;format.put(0x424F4AE8u,0);format.throw_site=0x41478C19u;
    caught<Failure>([&]{format.run_parent();});
    check(format.get(ParentFixture::parent_S-20u)==0x41478C1Eu&&format.get(ParentFixture::parent_S+0xA4u)==bits(1)&&format.copies.empty(),
        "formatter failure follows exact source argument/CALL stores and completed State-field prefix");
    ParentFixture repaired;repaired.put(0x424F4AE8u,0);repaired.on_format=[&]{repaired.put(0x424F4AE8u,0x180);};repaired.run_parent();
    check(repaired.diagnostics==std::vector<std::string>{"%s %s %s is 0\n"}&&repaired.getb(ParentFixture::candidate+0x138u)==1,
        "actual formatter mutation of missing property is reloaded before real helper graph continues");
    for(U site:{0x41478CEEu,0x41478DEDu,0x41478D70u}){
        ParentFixture failure;failure.throw_site=site;failure.on_failure=[&](Abi& abi){caught<fc::UnsupportedCandidateNativeAbiPath>([&]{(void)abi.reg(Reg::Ebp).read();});};
        caught<Failure>([&]{failure.run_parent();});
        check(failure.actual_sites.back()==site&&failure.getb(ParentFixture::candidate+0x138u)==0,"copy/fmod actual throw poisons phase after own source CALL and before ready flag");
        if(site==0x41478CEEu)check(failure.trig_calls.empty()&&failure.moduli.empty(),"first copy failure precedes native State and bank");
        else check(failure.get(ParentFixture::bank_data+0x2Cu)==bits(-4)&&failure.trig_calls.size()==6,"later actual failure retains completed first real State/bank output");
        if(site==0x41478D70u)check(failure.get(ParentFixture::parent_S-20u)==0x41478D75u&&failure.get(ParentFixture::parent_S+0x98u)==0xC7C7C7C7u,
            "fmod failure keeps both stored doubles and CALL word before unreached FSTP32 spill");
    }
}

void actual_bank_and_return_aliases(){
    ParentFixture scaled;scaled.put(Case::actor+0x1A4u,bits(2));scaled.run_parent();
    for(U i=0;i<4;++i){const U output=ParentFixture::bank_data+i*0x1000u;
        check(scaled.get(output)==bits(0.5f)&&scaled.get(output+0x14u)==bits(0.5f)&&scaled.get(output+0x28u)==bits(0.5f)&&scaled.get(output+0x2Cu)==bits(-2),
            "real Scale2 and bank reciprocal/column path produce independent half-basis and translated Z");}
    ParentFixture loop;loop.put(ParentFixture::candidate+0x148u+4u,ParentFixture::bank_data+0x1000u);
    loop.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41343D7Du){
        const auto put=[&](U token,U value){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(value);entry.native().storage.write_bytes(token,bytes);};
        put(entry.native().call.entry_esp+0xACu,ParentFixture::candidate+0x200u);put(ParentFixture::parent_S+0x4Cu,0xFFFFFFFCu);
    }};loop.run_parent();
    check(loop.copies.size()==2&&loop.moduli.size()==1&&loop.fills.size()==1&&loop.getb(ParentFixture::candidate+0x138u)==1,
        "actual bank fill mutates live parent counter so complete source exits after one later loop");
    check(loop.get(ParentFixture::parent_S+0xCu)==ParentFixture::candidate+0x20Cu&&loop.get(ParentFixture::parent_S+0x4Cu)==0xFFFFFFFCu,
        "parent increments actual bank-restored BX and rereads aliased frame4C rather than a typed destination or fixed loop");
    ParentFixture changed;bool immutable=false;changed.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41478CEEu){
        const U original=entry.reg(Reg::Edi).read();changed.active->define_register(Reg::Edi,0xDEAD0000u);
        immutable=entry.reg(Reg::Edi).read()==original;check(original==ParentFixture::parent_S+0xD0u,"actual copy entry snapshots incoming matrix pointer before later live GP change");
    }};
    caught<fc::UnsupportedCandidateEntryStatePath>([&]{changed.run_parent();});
    check(immutable&&changed.copies.size()==1&&changed.trig_calls.empty()&&changed.get(ParentFixture::parent_S-12u)==0xDEAD0000u,
        "immutable primitive entry preserves incoming GP while actual changed returned DI drives following native State argument");
    ParentFixture wrong;wrong.put(0x42508430u,Case::engine);wrong.put(Case::table+0x34u,0xAABBCCDDu);wrong.before_actual=[&](const Entry& entry){if(entry.native().call.instruction==0x41B8AD9Cu){
        const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(0xBAD0BAD0u);entry.native().storage.write_bytes(ParentFixture::parent_S+0x1904u,bytes);
    }};wrong.put(0x424F45B0u,0);bool saw=false;
    wrong.on_failure=[&](Abi& abi){saw=true;check(abi.reg(Reg::Ebp).read()==NativeCase::saved_bp&&abi.reg(Reg::Esi).read()==NativeCase::saved_si&&abi.exception_chain_head()==NativeCase::entry_fs,
        "wrong parent closed RET is checked after completed GP POPs and actual FS0 restoration");};
    caught<fc::UnsupportedCandidateNativeAbiPath>([&]{wrong.run_parent();});check(saw,"parent closed return alias has no invented successful cleanup");
}
}

int main(){try{
    check(std::fegetround()==FE_TONEAREST,"nearest/even required");check((_mm_getcsr()&0xFFC0u)==0x1F80u,"strict masked gradual SSE2 required");
    early_exits_and_real_success();entry_validation_and_probe_data();context_index_lookup_and_generator_joins();
    copy_domains_and_actual_failures();actual_bank_and_return_aliases();
    std::cout<<"candidate worker final native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate worker final native after "<<checks<<": "<<e.what()<<'\n';return 1;}
catch(...){std::cerr<<"candidate worker final native after "<<checks<<": unexpected actual failure\n";return 1;}}
