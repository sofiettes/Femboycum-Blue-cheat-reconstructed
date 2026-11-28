// Reuse authored primitive data; its standalone selection suite is not run.
#pragma push_macro("main")
#undef main
#define main unused_native_selection_suite
#include "target_feedback_selection_native_tests.cpp"
#pragma pop_macro("main")
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
#include "fc/candidate_entity_handle_native.hpp"
#include "fc/candidate_direction_angles_native.hpp"
#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_feedback_native.hpp"
#include "fc/candidate_feedback_bounds_native.hpp"
#include "fc/candidate_history_shared_native.hpp"
#include "fc/scalar_primary_trace_native.hpp"
#include "fc/candidate_entry_test_shared_native.hpp"

namespace policy_join_fixture {
using namespace selection_native_fixture;
struct Bindings final:fc::WrapperInstructionOperands {
    std::vector<U> sites;
    U instruction_operand_word(U site)override{
        sites.push_back(site);check(site==0x413FEA3C||site==0x41B72A98,"connected query/reader requests its actual interface operand");return 0x310000;
    }
};
struct Algorithms final:fc::CandidateFeedbackQueryNativeEffects,fc::CandidateEntityHandleNativeEffects,
    fc::TargetFeedbackReaderNativeEffects,fc::TargetFeedbackCompactNativeEffects,
    fc::CandidateFeedbackCachedReaderNativeEffects,fc::TargetFeedbackCollectionNativeEffects,
    fc::CandidatePointerInsertNativeEffects,fc::TargetFeedbackUpdateNativeEffects,
    fc::CandidateDirectionAnglesNativeEffects,fc::PointPrescreenNativeEffects,fc::CandidateActorResourceNativeEffects,
    fc::CandidateFeedbackBoundsNativeEffects,fc::CandidateVectorRotationNativeEffects,
    fc::CandidateHistorySharedNativeEffects,fc::PointScalarNativeEffects,fc::ScalarPrimaryTraceNativeEffects,
    fc::CandidateEntryTestSharedNativeEffects,fc::CandidateHistoryIndexSharedNativeEffects {
    Case& c;U queries{};explicit Algorithms(Case& value):c(value){}
    [[noreturn]]static void unused(){throw Failure("connected policy route reached an unused complete-child algorithm");}
    void complete(const Entry& entry,const View& before,U cleanup,U result){
        const auto call=entry.native().call;
        Phase phase;for(U n=0;n<8;++n)phase.gp[n]=entry.reg(R(n)).read();
        phase.gp[U(R::Esp)]=call.entry_esp+4+cleanup;phase.gp[U(R::Eax)]=result;phase.fs=0xABCD1234;
        FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));
        phase.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(phase));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
    }
    void virtual20_from_target(const Entry& entry,const View& before,U table,U target)override{
        const auto call=entry.native().call;++queries;
        check((call.instruction==0x413FEA7C||call.instruction==0x41B72AD1)&&table==0x311000&&target==0x312000,"source captures exact query table/target before actual CALL");
        check(c.arg(entry,0)==call.return_eip&&c.arg(entry,4)==3,"connected query has real continuation and target formal");
        if(call.instruction==0x41B72AD1){const std::array<std::uint8_t,1> value{0};entry.native().storage.write_bytes(c.arg(entry,8)+0x13C,value);}
        complete(entry,before,8,0);
    }
    void virtual28_from_target(const Entry& entry,const View& before,U table,U target)override{
        check(entry.native().call.instruction==0x41B72AC8&&table==0x313000&&target==0x314000,"native query obtains actual object index through its real virtual28");
        complete(entry,before,0,3);
    }
    void runtime_pow_42032780(const Entry&,const View&)override{unused();}
    void virtual10_from_target(const Entry&,const View&,U,U)override{unused();}
    void selection_41348a60(const Entry&,const View&)override{unused();}
    void predicate_413353e0(const Entry&,const View&)override{unused();}
    void update_413fd8f0(const Entry&,const View&)override{unused();}
    void grow_insert_412f0f50(const Entry&,const View&)override{unused();}
    void append_41335240(const Entry&,const View&)override{unused();}
    void destroy_412a25c0(const Entry&,const View&)override{unused();}
    void runtime_fmod_42031040(const Entry&,const View&)override{unused();}
    void runtime_atan2_4202f7d0(const Entry&,const View&)override{unused();}
    void collect_414c3840(const Entry&,const View&)override{unused();}
    void release_41da7be5(const Entry&,const View&)override{unused();}
    void terminal_42028cef(const Entry&,const View&)override{unused();}
    void reader_413fe970(const Entry&,const View&)override{unused();}
    void atan2_4202f7d0(const Entry&,const View&)override{unused();}
    void fmod_42031040(const Entry&,const View&)override{unused();}
    void grow_412f0f50(const Entry&,const View&)override{unused();}
    void allocate_41da7b7c(const Entry&,const View&)override{unused();}
    void copy_4200c9a0(const Entry&,const View&)override{unused();}
    void length_failure_412a24c0(const Entry&,const View&)override{unused();}
    void invalid_header_42028cef(const Entry&,const View&)override{unused();}
    void history_413f3ac0(const Entry&,const View&)override{unused();}
    void bounds_412f6f30(const Entry&,const View&)override{unused();}
    void resource_41b68fe0(const Entry&,const View&)override{unused();}
    void resource_virtual08_from_target(const Entry&,const View&,U,U)override{unused();}
    void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
    void scalar_4136df20(const Entry&,const View&)override{unused();}
    void trace_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
    void engine_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
    void adjust_history_index_413341e0(const Entry&,const View&)override{unused();}
    void find_history_4135f0e0(const Entry&,const View&)override{unused();}
    void integer_virtual34_from_target(const Entry&,const View&,U,U)override{unused();}
    void engine_virtual30_from_target(const Entry&,const View&,U,U)override{unused();}
    void object_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
    void model_info_virtual80_from_target(const Entry&,const View&,U,U)override{unused();}
    void model_virtual20_from_target(const Entry&,const View&,U,U)override{unused();}
    void sin_420338d0(const Entry&,const View&)override{unused();}
    void cos_42030390(const Entry&,const View&)override{unused();}
    void entry_test_413ffe80(const Entry&,const View&)override{unused();}
    void time_414f2d80(const Entry&,const View&)override{unused();}
    void construct_state_41b65ac0(const Entry&,const View&)override{unused();}
    void process_matrices_41b6d170(const Entry&,const View&)override{unused();}
    void formatter_41bc0660(const Entry&,const View&)override{unused();}
    void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
    void actor_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
    void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
    void trace_primary_4136ffa0(const Entry&,const View&)override{unused();}
    void trace_without_target_4136f1d0(const Entry&,const View&)override{unused();}
    void target_gate_413724b0(const Entry&,const View&)override{unused();}
    void loss_41371d00(const Entry&,const View&)override{unused();}
    void factor_41370710(const Entry&,const View&)override{unused();}
    void pow_42032780(const Entry&,const View&)override{unused();}
    void actor_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
    void surface_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
    void trace_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
    void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unused();}
};
template<class Read,class Feedback>void cache_to_selection_using(bool feedback_stage,Read read,Feedback feedback) {
    Case c(false,0x6000,feedback_stage?0x41400000u:0x414AB6CAu);Algorithms unused(c);Bindings operands;
    constexpr U entry=0x210000,profile=0x220000,owner=0x230000,reason=0x240000;
    for(U n=0;n<0x100;++n)c.m.byte(entry+n,0);
    for(U n=0;n<0x1000;++n)c.m.byte(profile+n,0);
    for(U n=0;n<0x1200;++n)c.m.byte(owner+n,0);
    c.cpu.define_register(R::Ecx,entry);c.m.put(c.q,Case::object);c.m.put(c.q+4,3);c.m.put(c.q+8,0x11112222);
    c.m.byte(entry+0xB0,0x20);c.m.put(entry+0x4C,999);c.m.put(entry+0x74,bits(90));c.m.put(entry+0x78,bits(-90));
    c.m.byte(profile+0x5EC,1);c.m.byte(profile+0x8BC,1);c.m.put(owner+0x1144,3);
    c.m.put(0x424F639C,profile);c.m.put(0x424B1C98,owner);c.m.put(0x424F4B18,1000);
    c.m.put(0x310000,0x311000);c.m.put(0x311020,0x312000);c.m.put(reason,0xA5A5A5A5);
    fc::CandidatePointerInsertNativeComponents growth{unused};
    fc::TargetFeedbackCollectionNativeComponents collection{c.data,c.effects,c.effects,unused,c.backend,{}};
    fc::TargetFeedbackCompactNativeComponents compact{collection,unused,growth};
    fc::TargetFeedbackReaderNativeComponents reader_common{c.common,c.data,c.effects,c.effects,unused,unused,unused,unused,operands,c.backend};
    fc::TargetFeedbackReaderBaselineNativeComponents reader_source{reader_common,compact};
    fc::CandidateDirectionAnglesNativeComponents unused_direction{unused,c.backend,{}};
    fc::CandidateActorResourceNativeComponents unused_resource{c.common,c.data,c.effects,unused,operands};
    fc::TargetFeedbackUpdateNativeComponents update{c.common,unused,c.effects,unused_direction,operands,c.backend,unused_resource};
    fc::CandidateVectorRotationNativeComponents rotation{unused,c.backend,{}};
    fc::CandidateFeedbackBoundsNativeComponents bounds{c.common,c.data,c.effects,c.effects,unused,rotation,operands,c.backend};
    fc::CandidateHistorySharedNativeComponents history{c.common,c.data,c.effects,c.effects,unused,operands,c.backend};
    fc::CandidateHistoryIndexSharedNativeComponents history_index{c.common,unused,operands};
    fc::CandidateEntryTestSharedNativeComponents entry_common{c.common,c.data,c.effects,unused,operands,c.backend};
    fc::CandidateEntryTestSourceNativeComponents entry_source{entry_common,history_index};
    fc::CandidateHistorySourceNativeComponents history_source{history,entry_source};
    fc::PointScalarNativeComponents scalar{c.common,c.data,c.effects,unused,c.effects,operands,c.backend};
    fc::ScalarPrimaryTraceNativeComponents primary{c.common,unused,operands,c.backend};
    fc::PointScalarSourceNativeComponents scalar_source{scalar,primary};
    fc::TargetFeedbackUpdateSourceNativeComponents update_source{update,bounds,history_source,scalar_source,{}};
    fc::TargetFeedbackReaderPolicyNativeComponents reader{reader_source,c.components,update_source,c.origins,{}};
    fc::CandidateFeedbackCacheNativeComponents cache_common{c.data,c.effects,c.effects,unused,unused};
    fc::CandidateFeedbackCachePolicyNativeComponents cache{cache_common,compact,reader,{}};
    constexpr U candidate=0x250000;
    if(feedback_stage){
        for(U n=0;n<0x100;++n)c.m.byte(candidate+n,0);
        c.m.put(candidate,Case::object);c.m.put(candidate+4,entry);c.m.put(candidate+0x4C,3);c.m.put(candidate+0x58,0);
        c.m.put(Case::object+8,0x313000);c.m.put(0x313028,0x314000);c.cpu.define_register(R::Ecx,candidate);c.m.put(c.q,0x11112222);
        feedback(c,unused,cache,operands);
        check(c.cpu.reg(R::Esp).read()==c.q+4,"actual Feedback owns RET4 after both required cache source calls");
        check(c.m.peek(candidate+0xE0)==0&&c.m.peek(candidate+0xDC)==1&&c.m.peek(candidate+0xE4)==0,"Feedback publishes actual compact zero, selection1 and reader reason0");
        check(c.m.cells.at(candidate+0x19)==0&&c.m.peek(entry+0xB0)==0x20,"actual zero-mask qualification precedes source cache policy");
    }else{
        read(c,cache);
        check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.reg(R::Eax).read()==1,"actual cache reader selection chain retains raw EAX and physical RET12");
    }
    check(c.m.peek(entry+0x8C)==1&&c.m.peek(entry+0x4C)==1000&&c.m.peek(entry+0x58)==0,"cache publishes actual source selection result and current stamp");
    check(unused.queries==(feedback_stage?2u:1u)&&operands.sites==(feedback_stage?std::vector<U>{0x41B72A98,0x413FEA3C}:std::vector<U>{0x413FEA3C}),"query and reader retain their actual interface acquisition order");
    check(c.cpu.exception_chain_head()==(feedback_stage?0xABCD1234u:Case::entry_fs),"reader restores its actual saved FS0; Feedback retains the real query-returned phase");
    check(!c.calls.empty()&&std::count(c.calls.begin(),c.calls.end(),0x413491B5u)==1,"selection reaches its actual engine virtual instead of completed selection callback");
}
void cache_to_selection(bool feedback_stage=false){cache_to_selection_using(feedback_stage,
 [](Case& c,fc::CandidateFeedbackCachePolicyNativeComponents& cache){fc::read_target_feedback_cached_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,cache);},
 [](Case& c,Algorithms& effects,fc::CandidateFeedbackCachePolicyNativeComponents& cache,Bindings& operands){fc::prepare_candidate_feedback_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,c.common,effects,c.data,c.effects,c.effects,effects,cache,operands,c.backend);});}
}
int main(){try{policy_join_fixture::cache_to_selection();policy_join_fixture::cache_to_selection(true);std::cout<<"feedback policy source joins: "<<selection_native_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"policy join: "<<e.what()<<'\n';return 1;}}
