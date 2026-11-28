#pragma once
#include "connected_feedback_policy_fixture.hpp"
#include "fc/scalar_primary_trace_native.hpp"
#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_feedback_bounds_native.hpp"
#include "fc/target_feedback_reader_native.hpp"

// Test-only required graph for Reader math corridors. Reached Bounds, Resource
// and Update primitives use the explicitly supplied effects. All other native
// effects reject; no completed policy, History, Time or Scalar result is supplied.
namespace reader_fmod_join {
using U=std::uint32_t;
using Entry=fc::CandidateNativePrimitiveEntry;
using View=fc::CandidateNativeFpReadView;
struct UnreachedPolicy final:fc::CandidateEntryTestSharedNativeEffects,
 fc::CandidateHistorySharedNativeEffects,fc::CandidateHistoryIndexSharedNativeEffects,
 fc::PointScalarNativeEffects,fc::ScalarPrimaryTraceNativeEffects,
 fc::TargetFeedbackSelectionNativeEffects,fc::TargetFeedbackUpdateNativeEffects,
 fc::CandidateActorResourceNativeEffects,fc::CandidateVectorRotationNativeEffects,
 fc::CandidateDirectionAnglesNativeEffects,fc::CandidateAngleNormalizationNativeEffects,
 fc::CandidateAngleDifferenceNativeEffects {
 [[noreturn]]static void unused(){throw fc::UnsupportedCandidateNativeAbiPath("reader math corridor acquired an unreached required policy primitive");}
 void adjust_history_index_413341e0(const Entry&,const View&)override{unused();}
 void find_history_4135f0e0(const Entry&,const View&)override{unused();}
 void time_414f2d80(const Entry&,const View&)override{unused();}
 void process_matrices_41b6d170(const Entry&,const View&)override{unused();}
 void formatter_41bc0660(const Entry&,const View&)override{unused();}
 void copy_4200c9a0(const Entry&,const View&)override{unused();}
 void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
 void entry_test_413ffe80(const Entry&,const View&)override{unused();}
 void construct_state_41b65ac0(const Entry&,const View&)override{unused();}
 void trace_primary_4136ffa0(const Entry&,const View&)override{unused();}
 void trace_without_target_4136f1d0(const Entry&,const View&)override{unused();}
 void target_gate_413724b0(const Entry&,const View&)override{unused();}
 void loss_41371d00(const Entry&,const View&)override{unused();}
 void factor_41370710(const Entry&,const View&)override{unused();}
 void pow_42032780(const Entry&,const View&)override{unused();}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unused();}
 void atan2_4202f7d0(const Entry&,const View&)override{unused();}
 void fmod_42031040(const Entry&,const View&)override{unused();}
 void history_413f3ac0(const Entry&,const View&)override{unused();}
 void bounds_412f6f30(const Entry&,const View&)override{unused();}
 void resource_41b68fe0(const Entry&,const View&)override{unused();}
 void scalar_4136df20(const Entry&,const View&)override{unused();}
 void sin_420338d0(const Entry&,const View&)override{unused();}
 void cos_42030390(const Entry&,const View&)override{unused();}
 void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_virtual278_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override{unused();}
 void engine_virtual30_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void surface_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
 void trace_virtual0c_from_target(const Entry&,const View&,U,U)override{unused();}
 void engine_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
 void initial_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void engine_virtual48_from_target(const Entry&,const View&,U,U)override{unused();}
 void trace_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
 void resource_virtual08_from_target(const Entry&,const View&,U,U)override{unused();}
};

struct RequiredPolicy {
 UnreachedPolicy unused;
 connected_feedback_policy_fixture::Unreached nested;
 fc::CandidateAngleVectorsNativeComponents angles;
 fc::CandidateMatrixProcessorSharedNativeComponents matrices;
 fc::CandidateHistoryIndexSharedNativeComponents index;
 fc::CandidateEntryTestSharedNativeComponents entry_common;
 fc::CandidateEntryTestSourceNativeComponents entry_source;
 fc::CandidateEntryTestMatrixNativeComponents entry_matrix;
 fc::CandidateHistoryLookupSharedNativeComponents lookup_common;
 fc::CandidateHistoryGeneratorSharedNativeComponents generator_common;
 fc::CandidateHistoryGrowthSharedNativeComponents growth;
 fc::CandidateHistoryGeneratorSourceNativeComponents generator;
 fc::CandidateHistoryLookupSourceNativeComponents lookup;
 fc::CandidateEntryTestConnectedNativeComponents entry;
 fc::CandidateHistorySharedNativeComponents history_common;
 fc::CandidateHistoryConnectedNativeComponents history;
 fc::ScalarPrimaryTraceNativeComponents primary;
 fc::PointScalarNativeComponents scalar_common;
 fc::PointScalarSourceNativeComponents scalar_source;
 fc::ScalarWithoutTargetTraceNativeComponents without;
 fc::PointScalarTraceNativeComponents traces;
 connected_feedback_policy_fixture::GateNumeric gate_numeric;
 fc::PointScalarTargetGateSharedNativeComponents gate;
 fc::PointScalarFactorSharedNativeComponents factor;
 fc::PointScalarLossSharedNativeComponents loss_common;
 fc::PointScalarExitSharedNativeComponents exit;
 fc::CandidateRelationSharedNativeComponents relation;
 fc::PointScalarLossSourceNativeComponents loss;
 fc::PointScalarConnectedNativeComponents scalar;
 fc::CandidateVectorRotationNativeComponents rotation;
 fc::CandidateFeedbackBoundsNativeComponents bounds;
 fc::CandidateActorResourceNativeComponents resource;
 fc::CandidateDirectionAnglesNativeComponents direction;
 fc::CandidateAngleNormalizationNativeComponents normalization;
 fc::CandidateAngleDifferenceNativeComponents difference;
 fc::TargetFeedbackSelectionNativeComponents selection;
 fc::TargetFeedbackUpdateNativeComponents update_common;
 fc::TargetFeedbackUpdateConnectedNativeComponents update;
 fc::TargetFeedbackReaderConnectedNativeComponents components;
 explicit RequiredPolicy(fc::TargetFeedbackReaderBaselineNativeComponents& source,
  fc::CandidateHistorySuppressionNativeEffects& suppression,
  fc::CandidateFeedbackBoundsNativeEffects& bounds_effects,
  fc::CandidateActorResourceNativeEffects& resource_effects,
  fc::TargetFeedbackUpdateNativeEffects& update_effects)
  :angles{nested,source.common.backend,{}},
   matrices{source.common.data,source.common.crt,nested,suppression,angles,source.common.operands,source.common.backend},
   index{source.common.common,unused,source.common.operands},
   entry_common{source.common.common,source.common.data,source.common.crt,unused,source.common.operands,source.common.backend},
   entry_source{entry_common,index},entry_matrix{entry_source,matrices},
   lookup_common{source.common.common,nested,source.common.operands},
   generator_common{nested,source.common.backend,{}},growth{nested},generator{generator_common,growth},lookup{lookup_common,generator},
   entry{entry_matrix,lookup},history_common{source.common.common,source.common.data,source.common.crt,suppression,unused,source.common.operands,source.common.backend},history{history_common,entry},
   primary{source.common.common,unused,source.common.operands,source.common.backend},
   scalar_common{source.common.common,source.common.data,source.common.crt,unused,source.common.property_effects,source.common.operands,source.common.backend},scalar_source{scalar_common,primary},
   without{source.common.common,source.common.data,source.common.crt,nested,source.common.operands,source.common.backend},traces{scalar_source,without},gate_numeric{source.common.backend},gate{nested,gate_numeric,{}},
   factor{source.common.common,source.common.data,source.common.crt,nested,source.common.operands,source.common.backend},
   loss_common{source.common.common,nested,source.common.operands,source.common.backend},exit{source.common.common,nested,source.common.operands,gate_numeric,primary},
   relation{source.common.common,source.common.data,source.common.crt,nested,source.common.operands},loss{loss_common,exit,relation},scalar{traces,gate,factor,{},loss,{}},
   rotation{unused,source.common.backend,{}},bounds{source.common.common,source.common.data,source.common.crt,source.common.property_effects,bounds_effects,rotation,source.common.operands,source.common.backend},
   resource{source.common.common,source.common.data,source.common.crt,resource_effects,source.common.operands},direction{unused,source.common.backend,{}},normalization{unused,source.common.backend,{}},difference{unused,source.common.backend,{}},
   selection{source.common.common,source.common.data,source.common.crt,source.common.property_effects,unused,suppression,angles,normalization,difference,direction,source.common.operands,source.common.backend},
   update_common{source.common.common,update_effects,suppression,direction,source.common.operands,source.common.backend,resource},update{update_common,bounds,history,scalar,{}},components{source,selection,update,{},{}}{}
};
}
