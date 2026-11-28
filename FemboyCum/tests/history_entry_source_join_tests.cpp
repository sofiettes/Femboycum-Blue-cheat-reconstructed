// Reuse authored actual-call data; the standalone EntryTest suite is not run.
#define main unused_history_entry_fixture_suite
#include "candidate_entry_test_shared_native_tests.cpp"
#undef main
#include "fc/candidate_history_shared_native.hpp"
namespace history_entry_join_fixture {
using namespace entry_test_shared_fixture;
struct Unused final:fc::CandidateHistorySharedNativeEffects,
    fc::CandidateHistorySuppressionNativeEffects,fc::CandidateHistoryIndexSharedNativeEffects {
    [[noreturn]]static void unused(){throw Failure("history/entry source join reached an unused complete-child boundary");}
    void entry_test_413ffe80(const Entry&,const View&)override{unused();}
    void time_414f2d80(const Entry&,const View&)override{unused();}
    void construct_state_41b65ac0(const Entry&,const View&)override{unused();}
    void process_matrices_41b6d170(const Entry&,const View&)override{unused();}
    void formatter_41bc0660(const Entry&,const View&)override{unused();}
    void copy_4200c9a0(const Entry&,const View&)override{unused();}
    void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
    void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
    void actor_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
    void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
    void virtual34_from_target(const Entry&,const View&,U,U)override{unused();}
    void engine_virtual30_from_target(const Entry&,const View&,U,U)override{unused();}
};
void connected() {
    for(U scenario=0;scenario<18;++scenario) {
        const U residue=scenario<16?scenario:0;
        const U q=0x6000+residue;Case c(false,q);Unused unused;
        const U frame=((q-20)&~15u)-0x110;
        c.frame=frame-0x120;c.index_result=1;
        c.m.put(Case::record+0xB4,0xFFFFFFFF);c.m.put(0x42508430,0);
        c.m.put(frame+0xF0,bits(3));c.m.put(frame+0xF4,0xAABBCCF7);
        c.cpu.define_register(R::Esp,q);c.m.put(q,bits(9));c.m.put(q+4,1);
        const auto call=c.cpu.begin_call(0x413FD942,5);
        fc::CandidateHistoryIndexSharedNativeComponents index{c.common,unused,c.operands};
        fc::CandidateEntryTestSourceNativeComponents entry{c.components,index};
        fc::CandidateHistorySharedNativeComponents common{c.common,c.data,c.effects,unused,unused,c.operands,c.numeric};
        fc::CandidateHistorySourceNativeComponents source{common,entry};
        if(scenario==16)c.on_return=[](Primitive kind,const Entry& e,Phase& p){if(kind==Primitive::Process&&e.native().call.instruction==0x41400980)p.gp[U(R::Eax)].reset();};
        if(scenario==17){c.throw_site=0x41400980;rejected([&]{fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,c.cpu,c.fp,c.flags,source);},"actual nested matrix primitive failure escapes both recovered callers");check(c.m.peek(Case::record+0xBC)==0x76543210,"nested primitive failure retains its checked publication prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"nested primitive failure poisons shared CPU");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"nested primitive failure poisons shared FP");rejected([&]{(void)c.flags.read(1);},"nested primitive failure poisons shared conditions");continue;}
        fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(call,c.cpu,c.fp,c.flags,source);
        c.normal();
        check(c.cpu.reg(R::Eax).read()==Case::fs,"outer History returns its current saved FS0 word after real child return");
        check(c.m.peek(frame+0xF4)==0xAABBCC00&&c.m.peek(frame+0xF0)==bits(3),"History source preserves supplied high bytes and uses its actual input pair");
        check(c.copy_count==5&&c.process_count==5&&c.m.peek(Case::record+0xB4)==10,"real EntryTest source completes all five banks and publishes its generation");
        check(std::count(c.calls.begin(),c.calls.end(),0x414002A4u)==0&&std::count(c.calls.begin(),c.calls.end(),0x414002B8u)==1,"History->EntryTest->index source feeds actual lookup without either completed helper callback");
        check(c.operands.sites==std::vector<U>{0x41400188},"only real EntryTest interface acquisition is reached before History return");
        if(scenario==16)check(std::none_of(c.inputs.reads.begin(),c.inputs.reads.end(),[](const auto& r){return r[0]==0x41400980&&r[1]==U(R::Eax);}),"native AL-only true return and History TEST do not acquire unavailable upper EAX");
    }
}
}
int main(){try{history_entry_join_fixture::connected();std::cout<<"history/entry source join: "<<entry_test_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"history/entry source join: "<<e.what()<<'\n';return 1;}}
