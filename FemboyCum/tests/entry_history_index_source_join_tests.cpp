// Reuse authored primitive data; the standalone EntryTest suite is not run here.
#define main unused_entry_history_index_suite
#include "candidate_entry_test_shared_native_tests.cpp"
#undef main
namespace entry_index_join_fixture {
using namespace entry_test_shared_fixture;
struct IndexEffects final:fc::CandidateHistoryIndexSharedNativeEffects {
    void engine_virtual30_from_target(const Entry&,const View&,U,U)override {
        throw Failure("cached source index must not issue engine virtual30");
    }
};
struct Bindings final:fc::WrapperInstructionOperands {
    U instruction_operand_word(U)override {throw Failure("cached source index must not acquire interface input");}
};
void connected() {
    for(U target:{0u,3u})for(U flag:{0u,1u,0xFEu}) {
        Case c(false);IndexEffects effects;Bindings operands;
        constexpr U owner=0xA0000;
        c.m.map(owner,0x1000);c.m.put(0x424B1C98,owner);
        c.m.put(Case::record+0x3C,target);c.m.put(0x424F45B0+target*4,Case::context);
        if(target){c.m.map(Case::context+target*0x10940+0x10930,4);c.m.put(Case::context+target*0x10940+0x10930,0);}
        c.m.raw(owner+target*68+8,1)[0]=1;
        c.m.raw(owner+target*68+9,1)[0]=std::uint8_t(flag);
        c.index_result=flag?1:0;
        fc::CandidateHistoryIndexSharedNativeComponents index{c.common,effects,operands};
        fc::CandidateEntryTestSourceNativeComponents source{c.components,index};
        fc::candidate_entry_test_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,source);
        c.normal();
        check(std::count(c.calls.begin(),c.calls.end(),0x414002A4u)==0,"required EntryTest child route avoids the completed index callback");
        check(std::count(c.calls.begin(),c.calls.end(),0x414002B8u)==1&&c.process_count==5&&c.copy_count==5,"source index result feeds actual lookup and all five physical matrix banks");
        check(c.cpu.reg(R::Eax).read_masked(0xFF)==1&&c.m.peek(Case::record+0xB4)==10,"connected source retains native true AL and current generation publication");
    }
}
}
int main(){try{entry_index_join_fixture::connected();std::cout<<"entry/history-index source join: "<<entry_test_shared_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"entry/history-index source join: "<<e.what()<<'\n';return 1;}}
