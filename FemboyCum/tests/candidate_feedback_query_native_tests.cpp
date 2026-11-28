#include "candidate_feedback_query_native_fixture.hpp"
using namespace query_fixture;
namespace {
bool gp_requested(const Case& f,W phase,R reg){return std::any_of(f.inputs.gp_reads.begin(),f.inputs.gp_reads.end(),[&](auto x){return x.phase==phase&&x.reg==reg;});}
void complete_prefix_and_output(bool trace){
    Case f(trace);f.run();f.normal();
    const std::vector<Event> writes{{f.p-4,4,1},{f.p-8,4,1},{f.t+8,4,1},{f.t,4,1},{f.t+4,4,1},
        {f.t-4,4,1},{f.t-4,4,2},{f.t-8,4,1},{f.t-0xC,4,1},{f.output+0x13C,1,1},{f.t-4,4,3}};
    check(f.storage.writes==writes,"full literal prefix, two argument PUSHes and three real CALL words in source order");
    check(f.storage.get(f.t)==0x20&&f.storage.get(f.t+8)==(Case::cookie^f.t)&&f.storage.get(f.t+4)==Case::engine,"physical guard/cookie/runtime locals remain actual bytes");
    check(f.cpu.read_stack_bytes(f.cpu.reg(R::Esp).read()+0x144,1)[0]==0x73,"actual later parent byte read observes output memory at A+13C");
    check(f.storage.bind_bytes(f.output+0x13B,1)[0]==0xA5&&f.storage.bind_bytes(f.output+0x13D,1)[0]==0xA5,"no invented output record extent or zero initialization");
    check(f.cpu.reg(R::Eax).read()!=f.output&&f.cpu.reg(R::Eax).read()!=0x73,"output memory is not replaced by EAX pointer or byte result");
    check(f.inputs.fs_reads.empty()&&f.fp_inputs.reads.empty(),"query never acquires unused FS0 or numerical FP fields");
    check(f.flags.read(All)==0x14,"literal final ADD ESP,C produces independent normal-frame condition oracle");
    auto next=f.cpu.begin_call(0x414A8061,5);check(next.phase.ordinal==5,"outer, two virtuals, cookie consume four actual issued calls only");
}
void lazy_registers_and_zero_rotates(bool trace){
    Case f(trace);f.first.gp[static_cast<U>(R::Ebx)].reset();f.first.gp[static_cast<U>(R::Ebp)].reset();f.first.gp[static_cast<U>(R::Ecx)].reset();f.first.gp[static_cast<U>(R::Edx)].reset();
    f.second.gp[static_cast<U>(R::Eax)].reset();f.run();f.normal();
    check(!gp_requested(f,2,R::Ebx)&&!gp_requested(f,2,R::Ebp)&&!gp_requested(f,2,R::Ecx)&&!gp_requested(f,2,R::Edx),"unconsumed first-phase GP stays unavailable without fallback");
    check(!gp_requested(f,3,R::Eax)&&!gp_requested(f,3,R::Edi),"late MOV EAX,SI and physical POPs overwrite unused second-phase words");
    for(U mask:std::array<U,3>{1,2,4}){
        Case missing(trace,0x3000,false,false,mask);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{missing.run();});
        check(missing.calls.empty()&&missing.fp_inputs.reads.empty(),"missing entry GP fails before any actual primitive/FP demand");
        if(mask==1)check(missing.storage.writes.empty()&&missing.common.calls==0,"full DI demand at first PUSH, no prior prefix");
        if(mask==2)check(missing.storage.writes==std::vector<Event>{{missing.p-4,4,1}}&&missing.common.calls==0,"full SI demand at second PUSH after actual DI save");
        if(mask==4)check(missing.common.calls==1&&missing.operands.calls.size()==1&&missing.storage.get(missing.t+4)==Case::engine,"zero-count ECX rotate does not acquire missing full address before actual AC2 load");
    }
    Case partial(trace,0x3000,false,false,1);partial.cpu.reg(R::Edi).write_masked(0xFFFF,0x1234);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{partial.run();});
    check(partial.storage.writes.empty(),"partial saved DI cannot supply full physical PUSH");
    Case no_result(trace);no_result.first.gp[static_cast<U>(R::Eax)].reset();rejected<Failure>([&]{no_result.run();});
    check(no_result.calls.size()==1&&no_result.cpu.reg(R::Esp).read()==no_result.t-4,"first result missing only after physical output-pointer PUSH");
    check(no_result.storage.get(no_result.t-4)==no_result.output&&!no_result.storage.read_count.contains(Case::table2+0x20),"second target not read before missing EAX PUSH");
    Case no_pointer(trace);no_pointer.first.gp[static_cast<U>(R::Esi)].reset();rejected<Failure>([&]{no_pointer.run();});
    check(no_pointer.calls.size()==1&&!gp_requested(no_pointer,2,R::Esp)&&!gp_requested(no_pointer,2,R::Eax),"SI consumed before physical push control/result input, no eager phase materialization");
}
void live_guard_and_runtime_inputs(bool trace){
    for(auto parts:std::array<std::array<U,5>,4>{{{{0x20,0,0,0,0}},{{0xFFFFFFFFu,0x21,0,0,0}},{{1,2,3,4,0x16}},{{0x80000000u,0x80000020u,0,0,0}}}}){
        Case f(trace);const std::array<U,5> offsets{0xA8,0xA4,0xB8,0xBC,0x64};
        for(U i=0;i<5;++i)f.storage.put(f.common.page+offsets[i],parts[i]);f.run();f.normal();
        const std::array<U,6> order{0x42262700u,f.common.page+0xA8,f.common.page+0xA4,f.common.page+0xB8,f.common.page+0xBC,f.common.page+0x64};
        check(f.storage.reads.size()>=6,"all initial data loads reached");for(U i=0;i<6;++i)check(f.storage.reads[i].address==order[i]&&f.storage.reads[i].width==4,"five fresh live page fields have literal sum order/extent");
    }
    for(U sum:std::array<U,4>{0,0x1F,0x21,0xFFFFFFFFu}){
        Case f(trace);f.storage.put(f.common.page+0xA8,sum);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
        check(f.calls.empty()&&f.operands.calls.empty()&&f.cpu.reg(R::Esp).read()==f.t,"guard mismatch stops after real prefix before runtime MOV");
        check(f.storage.get(f.t)==0x20&&f.cpu.reg(R::Edx).read()==sum&&f.cpu.reg(R::Esi).read()==f.output,"folded local and actual guard/input fields preserved");
        if(trace)check(f.reached.back()==0x41B72A6E,"guard unsupported at actual JE rather than forced branch");
    }
    Case no_page(trace);no_page.common.missing=true;rejected<Failure>([&]{no_page.run();});
    check(no_page.storage.writes.size()==3&&no_page.storage.reads.size()==1,"missing hook retains two saves and cookie, no rawFS30 fallback");
    Case no_interface(trace);no_interface.operands.missing=true;rejected<Failure>([&]{no_interface.run();});
    check(no_interface.calls.empty()&&no_interface.storage.get(no_interface.t)==0x20&&no_interface.cpu.reg(R::Eax).read()==0x20,"missing runtime binding fails at surviving MOV after actual guard");
}
void captured_targets_and_receiver(bool trace){
    Case f(trace);f.expected_table1=f.t-0x2C;f.expected_target1=0xCAFEBABE;
    f.storage.put(Case::object+8,f.expected_table1);f.storage.put(f.t-4,f.expected_target1);
    f.on_first=[](Case& c,const Entry& e){check(word(e.stack_bytes(e.native().call.entry_esp,4))==0x41B72ACB,"CALL overwrote target alias only after capture");c.first.gp[static_cast<U>(R::Edi)]=0x65000;c.expected_receiver2=0x65000;c.expected_table2=0x75000;checked_put(e,0x65000,0x75000);checked_put(e,0x75020,Case::target2);};
    f.run();f.normal();check(f.calls[0].target==0xCAFEBABE&&f.calls[0].receiver==Case::object+8,"first target captured after receiver ADD, before CALL store");
    check(f.calls[1].receiver==0x65000,"second virtual consumes actual first-returned DI rather than runtime seed");
    check(f.held_entry_di&&f.held_entry_di->read()==Case::engine,"immutable first primitive entry retains original source DI after current changes");
    Case wrap(trace);wrap.cpu.define_register(R::Ecx,0xFFFFFFF8u);wrap.expected_receiver1=0;wrap.storage.put(0,Case::table1);wrap.run();wrap.normal();
    check(wrap.calls[0].receiver==0,"actual ECX+8 wraps with no receiver null fallback");
}
void second_target_after_arguments(bool trace){
    for(U slot:std::array<U,3>{4,8,0xC}){
        Case f(trace);f.expected_table2=f.t-slot-0x20;f.storage.put(Case::engine,f.expected_table2);
        if(slot==4)f.expected_target2=f.output;else if(slot==8)f.expected_target2=*f.first.gp[static_cast<U>(R::Eax)];else{f.expected_target2=0xBADC0FFE;f.storage.put(f.t-slot,f.expected_target2);}
        f.run();f.normal();check(f.calls[1].target==f.expected_target2,"second target reads both actual PUSH writes but precedes own return write");
        if(slot==0xC)check(f.storage.get(f.t-0xC)==0x41B72AD4,"actual second CALL replaced captured target-alias cell afterward");
    }
}
void output_memory_and_partial_primitive_writes(bool trace){
    Case f(trace);f.on_second=[](Case&,const Entry& e){const U out=word(e.stack_bytes(e.native().call.entry_esp+8,4));checked_put(e,out+0x10,0xAABBCCDD);};
    f.run();f.normal();check(f.storage.get(f.output+0x10)==0xAABBCCDD&&f.cpu.read_stack_bytes(f.q+0x144,1)[0]==0x73,"real output mutations remain full shared memory, not a byte copyback extent");
    for(U done=0;done<4;++done){
        Case partial(trace);partial.on_second=[done](Case& c,const Entry& e){c.storage.failed_write=std::pair{c.output+0x20,1u};c.storage.write_prefix=done;checked_put(e,c.output+0x20,0x10203040);};
        rejected<Failure>([&]{partial.run();});partial.poisoned();
        const auto expected=bytes(0x10203040);for(U i=0;i<4;++i)check(partial.storage.bind_bytes(partial.output+0x20+i,1)[0]==(i<done?expected[i]:0xA5),"partial actual output prefix survives uncertain primitive failure");
        check(partial.storage.bind_bytes(partial.output+0x13C,1)[0]==0x73&&partial.storage.get(partial.t-0xC)==0x41B72AD4,"earlier output and actual CALL prefix retained with no guessed epilogue");
    }
}
void current_phase_and_FP_metadata(bool trace){
    Case f(trace);f.observe_fp=true;auto initial=f.fp.snapshot_view();
    f.second.gp[static_cast<U>(R::Ebp)]=0xB00B1234;f.second.gp[static_cast<U>(R::Ebx)]=0xBEEFF00D;
    f.on_second=[](Case& c,const Entry& e){checked_put(e,c.t+0xC,0x11112222);checked_put(e,c.t+0x10,0x33334444);};
    f.run();check(f.cpu.reg(R::Esp).read()==f.q&&f.cpu.reg(R::Esi).read()==0x11112222&&f.cpu.reg(R::Edi).read()==0x33334444,"actual mutable save cells determine physical POP outputs");
    check(f.cpu.reg(R::Eax).read()==0x31415926&&f.cpu.reg(R::Ebp).read()==0xB00B1234&&f.cpu.reg(R::Ebx).read()==0xBEEFF00D,"unsaved current BP/BX and SI-before-POP EAX use latest actual phase");
    check(f.cpu.exception_chain_head()==f.second.fs&&f.inputs.fs_reads==std::vector<W>{3},"query carries actual second-returned FS0 without acquisition/restoration");
    auto current=f.fp.read_field({Field::XmmRegister,0},0,4);auto old=initial->read_field({Field::XmmRegister,0},0,4);
    check(word({current.bytes.data(),current.size})==f.second.fp_word&&word({old.bytes.data(),old.size})==f.fp_inputs.initial,"current FP phase and retained entry snapshot remain distinct");
    check(std::all_of(f.fp_inputs.reads.begin(),f.fp_inputs.reads.end(),[](auto r){return r.offset==0&&r.count==4&&r.key.field==Field::XmmRegister&&r.key.index==0;}),"immutable FP views never acquire unrelated x87 or upper lanes");
    Case lazy(trace);lazy.second.gp[static_cast<U>(R::Esi)].reset();lazy.second.gp[static_cast<U>(R::Eax)].reset();lazy.run();
    check(lazy.cpu.reg(R::Esi).read()==Case::old_si&&!gp_requested(lazy,3,R::Esi)&&!gp_requested(lazy,3,R::Eax),"MOV EAX,SI copies deferred metadata without unnecessary acquisition before physical POP");
    rejected<Failure>([&]{(void)lazy.cpu.reg(R::Eax).read();});
}
void changed_physical_frame(bool trace){
    Case f(trace);const U moved=f.t+0x20;f.first.gp[static_cast<U>(R::Esp)]=moved;f.second.gp[static_cast<U>(R::Esp)]=moved;
    f.on_second=[moved](Case& c,const Entry& e){
        const U out=word(e.stack_bytes(e.native().call.entry_esp+8,4));check(out==c.output,"redirected frame still receives actual source output pointer");
        checked_put(e,out+4,Case::cookie^moved);checked_put(e,out+8,0x01234567);checked_put(e,out+0xC,0x89ABCDEF);checked_put(e,out+0x10,c.call.return_eip);
    };
    f.run();check(f.cpu.reg(R::Esp).read()==f.q+0x20&&f.cpu.reg(R::Esi).read()==0x01234567&&f.cpu.reg(R::Edi).read()==0x89ABCDEF,"current returned SP selects actual late cookie, POPs and RET4 without initial-frame repair");
    check(f.storage.get(f.p)==0x41B72AD4&&f.storage.get(f.q+0x18)==f.call.return_eip,"old outer RET may be overwritten while actual new reached RET is checked");
    check(f.calls[1].entry==moved-0xC&&f.cpu.reg(R::Eax).read()==0x31415926,"second arguments/CALL and return metadata use changed physical frame");
    Case outside(trace);outside.second.gp[static_cast<U>(R::Esp)]=0x80000;outside.on_second=[](Case&,const Entry& e){checked_put(e,0x80008,Case::cookie^0x80000u);checked_put(e,0x8000C,1);};
    rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{outside.run();});
    check(outside.calls.size()==2&&outside.cpu.reg(R::Esp).read()==0x80000,"mapped object backing cannot replace CPU-stack envelope at late cookie read");
    if(trace)check(outside.reached.back()==0x41B72AD4,"outside-stack late read fails at actual source site");
}
void direct_input_failure_prefixes(bool trace){
    const std::array<U,9> addresses{0x42262700,0x800A8,0x800A4,0x800B8,0x800BC,0x80064,Case::object+8,Case::table1+0x28,Case::engine};
    for(U i=0;i<addresses.size();++i)for(U done=0;done<5;++done){
        Case f(trace);if(done==4)f.storage.missing_read=std::pair{addresses[i],1u};else{f.storage.short_read=std::pair{addresses[i],1u};f.storage.short_count=done;}
        rejected<std::exception>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==f.t,"missing checked source data retains current allocated frame");
        check(f.calls.size()==(i==8?1u:0u),"every input stops before next actual primitive");
        check(f.storage.reads.back().address==addresses[i]&&f.storage.reads.back().width==4,"missing/short direct data requested exact DWORD at reached stage");
        check(f.common.other==0,"source failure never asks a whole helper/frame result");
    }
    for(U done=0;done<5;++done){
        Case f(trace,0x3000,false,true);if(done==4)f.storage.missing_read=std::pair{f.q-4,1u};else{f.storage.short_read=std::pair{f.q-4,1u};f.storage.short_count=done;}
        rejected<std::exception>([&]{f.run();});check(f.calls.empty()&&f.operands.calls.empty()&&f.storage.reads.back().address==f.q-4,"actual unavailable incoming argument fails only after five page reads");
        if(trace)check(f.reached.back()==0x41B72A41,"argument failure at reached source MOV");
    }
    for(U done=0;done<5;++done){
        Case f(trace);if(done==4)f.storage.missing_read=std::pair{Case::table2+0x20,1u};else{f.storage.short_read=std::pair{Case::table2+0x20,1u};f.storage.short_count=done;}
        rejected<std::exception>([&]{f.run();});check(f.calls.size()==1&&f.cpu.reg(R::Esp).read()==f.t-8,"second target miss occurs after both physical argument PUSHes");
        check(f.storage.get(f.t-4)==f.output&&f.storage.get(f.t-8)==0x76543210,"argument prefix survives target load failure without second CALL word");
    }
}
void late_stack_and_cookie_failures(bool trace){
    for(U site=0;site<4;++site)for(U done=0;done<5;++done){
        Case f(trace);const U address=f.t+(site==0?8u:site==1?0xCu:site==2?0x10u:0x14u);
        if(done==4)f.inputs.missing_stack=std::pair{W(3),address};else{f.inputs.short_stack=std::pair{W(3),address};f.inputs.short_count=done;}
        rejected<std::exception>([&]{f.run();});check(f.calls.size()==2,"late cookie/POP/RET failure retains both completed actual primitive effects");
        const U expected=site==0?f.t:site==1?f.t+0xCu:site==2?f.t+0x10u:f.t+0x14u;
        check(f.cpu.reg(R::Esp).read()==expected,"failed reached stack read performs no subsequent POP/RET cleanup");
        if(site==0)check(f.storage.write_count[f.t-4]==2,"missing cookie cell occurs before cookie CALL write");
        else check(f.storage.write_count[f.t-4]==3,"POP/RET failures follow real cookie CALL prefix");
    }
    for(bool global:{false,true}){
        Case f(trace);f.on_second=[global](Case& c,const Entry& e){if(global)checked_put(e,0x42262700,Case::cookie+1);else checked_put(e,c.t+8,0);};
        rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});
        check(f.cpu.reg(R::Esp).read()==f.t-4&&f.storage.get(f.t-4)==0x41B72ADFu,"real cookie mismatch stops after same-issued CALL, no normal tail");
        check(f.flags.read(All)==(global?0x95u:1u),"cookie mismatch retains literal current CMP flags on failure prefix");
    }
    Case bad_ret(trace);bad_ret.on_second=[](Case& c,const Entry& e){checked_put(e,c.p,0x11223344);};
    rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{bad_ret.run();});check(bad_ret.cpu.reg(R::Esp).read()==bad_ret.p&&bad_ret.cpu.reg(R::Esi).read()==Case::old_si,"actual wrong RET follows completed POPs and leaves ESP unadvanced");
}
void source_write_prefixes(bool trace){
    struct Site{U offset,occurrence,va,value,prior;bool use_prior;};
    const std::array<Site,10> sites{{{0x10,1,0x41B72A10,Case::old_di,0,false},{0xC,1,0x41B72A11,Case::old_si,0,false},
        {8,1,0x41B72A1C,0,0,false},{0,1,0x41B72A68,0x20,0,false},{4,1,0x41B72ABA,Case::engine,0,false},
        {U(0)-4,1,0x41B72AC8,0x41B72ACB,0,false},{U(0)-4,2,0x41B72ACF,0,0x41B72ACB,true},
        {U(0)-8,1,0x41B72AD0,0x76543210,0,false},{U(0)-0xC,1,0x41B72AD1,0x41B72AD4,0,false},
        {U(0)-4,3,0x41B72ADA,0x41B72ADF,0,true}}};
    for(auto s:sites)for(U done=0;done<4;++done){
        Case f(trace);const U address=f.t+s.offset;f.storage.failed_write=std::pair{address,s.occurrence};f.storage.write_prefix=done;
        const U before=s.use_prior?(s.occurrence==3?f.output:s.prior):f.storage.get(address);
        const U value=s.va==0x41B72A1C?(Case::cookie^f.t):(s.va==0x41B72ACF?f.output:s.value);
        const auto old=bytes(before),written=bytes(value);rejected<Failure>([&]{f.run();});
        check(f.storage.writes.back().address==address&&f.storage.writes.back().width==4,"source write failure occurs at exact physical DWORD");
        for(U i=0;i<4;++i)check(f.storage.bind_bytes(address+i,1)[0]==(i<done?written[i]:old[i]),"source partial write retains actual prior bytes after exact committed prefix");
        if(trace)check(f.reached.back()==s.va,"partial source write ends on exact reached instruction");
    }
}
void primitive_failure_coordination(bool trace){
    for(bool second:{false,true}){
        Case f(trace);auto fail=[](Case& c,const Entry& e){checked_put(e,c.output+0x30,0xABCD1234);throw Failure{};};
        if(second)f.on_second=fail;else f.on_first=fail;
        rejected<Failure>([&]{f.run();});f.poisoned();check(f.storage.get(f.output+0x30)==0xABCD1234,"checked primitive mutation precedes joint poison and survives");
        check(f.calls.size()==(second?2u:1u),"uncertain primitive failure has no later virtual or cookie fallback");
    }
}
void alignment_wrap_and_boundary_identity(bool trace){
    for(U residue=0;residue<16;++residue){Case f(trace,0x3000+residue);f.run();f.normal();check(f.cpu.read_stack_bytes(f.q+0x144,1)[0]==0x73,"every alignment preserves literal unaligned-capable stack/output addresses");}
    for(U q:std::array<U,3>{0,4,0xFFFFFFF8u}){Case f(trace,q,true);f.run();f.normal();check(f.cpu.read_stack_bytes(q+0x144,1)[0]==0x73,"32bit wrapping query frame/arguments/return and actual output memory");}
    for(U which=0;which<4;++which){
        Case f(trace);if(which==0)++f.call.phase.ordinal;else if(which==1)++f.call.instruction;else if(which==2)++f.call.return_eip;else f.cpu.define_register(R::Esp,f.p-4);
        rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});check(f.storage.writes.empty()&&f.storage.reads.empty()&&f.common.calls==0&&f.calls.empty()&&f.fp_inputs.reads.empty(),"forged identity or physicalESP fails before own source/primitive effects");
    }
    Case expired(trace);expired.run();const auto writes=expired.storage.writes.size();rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{expired.run();});check(expired.storage.writes.size()==writes,"already consumed issued boundary cannot replay a closed query");
}
}
int main(){try{
    for(bool trace:{false,true}){
        complete_prefix_and_output(trace);lazy_registers_and_zero_rotates(trace);live_guard_and_runtime_inputs(trace);captured_targets_and_receiver(trace);
        second_target_after_arguments(trace);output_memory_and_partial_primitive_writes(trace);current_phase_and_FP_metadata(trace);changed_physical_frame(trace);
        direct_input_failure_prefixes(trace);late_stack_and_cookie_failures(trace);source_write_prefixes(trace);primitive_failure_coordination(trace);alignment_wrap_and_boundary_identity(trace);
    }
    check(rows.size()==74,"supplementary source reaches complete selected74 rows");check(public_entries==trace_entries,"all meaningful public cases separately repeat in trace route");
    std::ofstream out("feedback-query-native-coverage.json");out<<"{\"rows\":[";bool comma=false;for(U va:rows){if(comma)out<<',';out<<va;comma=true;}
    out<<"],\"public_entries\":"<<public_entries<<",\"trace_entries\":"<<trace_entries<<",\"fixture_groups\":13}\n";out.close();check(bool(out),"coverage output written");
    std::cout<<"candidate feedback query native: "<<checks<<" checks passed; rows "<<rows.size()<<" public "<<public_entries<<" trace "<<trace_entries<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"query after "<<checks<<": "<<e.what()<<'\n';return 1;}}
