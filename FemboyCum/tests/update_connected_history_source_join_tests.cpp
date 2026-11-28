// Reuse authored Update/Bounds/Scalar primitive data. This suite checks the
// required connected History route's sentinel return; the separate connected
// History fixture exercises EntryTest, lookup, index and all five matrices.
#define main unused_update_source_connected_fixture
#include "target_feedback_update_source_native_tests.cpp"
#undef main
#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/scalar_without_target_trace_native.hpp"
#include "connected_feedback_policy_fixture.hpp"
namespace update_connected_history_fixture {
using namespace update_source_native_fixture;
struct Unreached final:fc::CandidateMatrixProcessorSharedNativeEffects,
    fc::CandidateAngleVectorsNativeEffects,fc::CandidateHistoryLookupSharedNativeEffects,
    fc::ScalarWithoutTargetTraceNativeEffects,fc::CandidateHistoryGeneratorSharedNativeEffects {
 [[noreturn]]static void unused(){throw Failure("sentinel History acquired an unreached nested dependency");}
 void formatter_41bc0660(const Entry&,const View&)override{unused();}
 void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void client_adjustment_from_target(const Entry&,const View&,U)override{unused();}
 void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
 void index_error_41da8d0d(const Entry&,const View&)override{unused();}
 void sin_420338d0(const Entry&,const View&)override{unused();}
 void cos_42030390(const Entry&,const View&)override{unused();}
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_network_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void generate_history_41343200(const Entry&,const View&)override{unused();}
 void entity_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
 void entity_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void entity_network_virtual24_from_target(const Entry&,const View&,U,U)override{unused();}
 void body_check_41b6ff10(const Entry&,const View&)override{unused();}
 void filter_virtual00_from_target(const Entry&,const View&,U,U)override{unused();}
 void engine_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unused();}
 void grow_history_4134e3e0(const Entry&,const View&)override{unused();}
 void fill_4200cf20(const Entry&,const View&)override{unused();}
 void movement_4146b2e0(const Entry&,const View&)override{unused();}
 void fmod_42031040(const Entry&,const View&)override{unused();}
};
void connected(){
 for(bool positive:{false,true}){
  Case c(false);SourceCase source(c,positive);connected_feedback_policy_fixture::Unreached unused;
  fc::CandidateAngleVectorsNativeComponents angles{unused,source.numeric,{}};
  fc::CandidateMatrixProcessorSharedNativeComponents matrices{c.resource_data,c.effects,unused,c.effects,angles,source.bindings,source.numeric};
  fc::CandidateEntryTestMatrixNativeComponents matrix_entry{source.entry,matrices};
  fc::CandidateHistoryLookupSharedNativeComponents lookup_common{c.common,unused,source.bindings};
  fc::CandidateHistoryGeneratorSharedNativeComponents generator_common{unused,source.numeric,{}};
  fc::CandidateHistoryGrowthSharedNativeComponents growth{unused};
  fc::CandidateHistoryGeneratorSourceNativeComponents generator{generator_common,growth};
  fc::CandidateHistoryLookupSourceNativeComponents lookup{lookup_common,generator};
  fc::CandidateEntryTestConnectedNativeComponents entry{matrix_entry,lookup};
  fc::CandidateHistoryConnectedNativeComponents history{source.history_common,entry};
  fc::ScalarWithoutTargetTraceNativeComponents without{c.common,c.resource_data,c.effects,unused,source.bindings,source.numeric};
  fc::PointScalarTraceNativeComponents traces{source.scalar,without};
  connected_feedback_policy_fixture::GateNumeric gate_numeric(source.numeric);
  fc::PointScalarTargetGateSharedNativeComponents gate{unused,gate_numeric,{}};
  fc::PointScalarFactorSharedNativeComponents factor{c.common,c.resource_data,c.effects,unused,source.bindings,source.numeric};
  fc::PointScalarLossSharedNativeComponents loss_common{c.common,unused,source.bindings,source.numeric};
  fc::PointScalarExitSharedNativeComponents exit{c.common,unused,source.bindings,gate_numeric,source.primary};
  fc::CandidateRelationSharedNativeComponents relation{c.common,c.resource_data,c.effects,unused,source.bindings};
  fc::PointScalarLossSourceNativeComponents loss{loss_common,exit,relation};
  fc::PointScalarConnectedNativeComponents scalar{traces,gate,factor,{},loss,{}};
  fc::TargetFeedbackUpdateConnectedNativeComponents components{source.common,source.bounds,history,scalar,source.components.scalar_origins};
  source.bindings.missing_primary=!positive;
  connected_feedback_policy_fixture::enable_real_target_gate(source,unused,gate);
  fc::update_target_feedback_413fd8f0_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,components,c.origins);
  c.normal();
  check(c.scalar_count==0&&c.bounds_count==0,"connected Update never enters whole child calculation callbacks");
  check(source.primary_count==U(positive)&&source.gate_count==0,"required positive Scalar enters recovered Primary/Gate while zero route stays lazy");
  check(U(std::count_if(source.numeric.requests.begin(),source.numeric.requests.end(),[](const Request& r){return r.origin.evidence_instruction==0x413725F6;}))==U(positive)&&unused.gate_pow_calls==U(positive),"positive Scalar reaches genuine Gate pow/FSTP while zero leaves the entire child lazy");
  check(source.bounds_parents.size()==(positive?2u:5u),"connected History route retains all negative bounds fallbacks");
  check(c.m.peek(Case::entry+0x48)==(positive?2u:1u),"physical scalar returns produce the literal final update action");
  check(source.bindings.sites==(positive?std::vector<U>{0x412F701E,0x412F701E,0x413700B2}:std::vector<U>{0x412F701E,0x412F701E,0x412F701E,0x412F701E,0x412F701E}),"sentinel History leaves all unreached entry/lookup/matrix operands lazy");
 }
}
}
int main(){try{update_connected_history_fixture::connected();std::cout<<"Update connected History route: "<<update_native_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Update connected History route: "<<e.what()<<'\n';return 1;}}
