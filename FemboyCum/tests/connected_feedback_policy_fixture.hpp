#pragma once
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include "fc/candidate_history_shared_native.hpp"
#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/scalar_without_target_trace_native.hpp"
namespace connected_feedback_policy_fixture {
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;using U=std::uint32_t;
// These fixtures exercise History's sentinel or selection's early return.
// Every unreached nested native primitive is unavailable, with required source
// components still present. The full nested History/Scalar suites are separate.
struct Unreached final:fc::CandidateMatrixProcessorSharedNativeEffects,
 fc::CandidateAngleVectorsNativeEffects,fc::CandidateHistoryLookupSharedNativeEffects,
 fc::ScalarWithoutTargetTraceNativeEffects,fc::CandidateHistoryGeneratorSharedNativeEffects {
 [[noreturn]]static void unused(){throw fc::UnsupportedCandidateNativeAbiPath("outer policy acquired an unreached nested primitive");}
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
struct Policy {
 fc::TargetFeedbackReaderPolicyNativeComponents& previous;
 fc::TargetFeedbackUpdateSourceNativeComponents& prior_update;Unreached unused;
 fc::CandidateAngleVectorsNativeComponents angles;
 fc::CandidateMatrixProcessorSharedNativeComponents matrices;
 fc::CandidateEntryTestMatrixNativeComponents matrix_entry;
 fc::CandidateHistoryLookupSharedNativeComponents lookup_common;
 fc::CandidateHistoryGeneratorSharedNativeComponents generator;
 fc::CandidateHistoryLookupSourceNativeComponents lookup;
 fc::CandidateEntryTestConnectedNativeComponents entry;
 fc::CandidateHistoryConnectedNativeComponents history;
 fc::ScalarWithoutTargetTraceNativeComponents without;
 fc::PointScalarTraceNativeComponents scalar;
 fc::TargetFeedbackUpdateConnectedNativeComponents update;
 fc::TargetFeedbackReaderConnectedNativeComponents reader;
 fc::CandidateFeedbackCacheConnectedNativeComponents cache;
 explicit Policy(fc::CandidateFeedbackCachePolicyNativeComponents& old):previous(old.reader),prior_update(previous.update),
  angles{unused,prior_update.common.numeric,{}},
  matrices{prior_update.history.common.data,prior_update.history.common.crt,unused,prior_update.history.common.suppression,angles,prior_update.history.common.operands,prior_update.history.common.numeric},
  matrix_entry{prior_update.history.entry_test,matrices},lookup_common{prior_update.history.common.common,unused,prior_update.history.common.operands},
  generator{unused,prior_update.history.common.numeric,{}},lookup{lookup_common,generator},
  entry{matrix_entry,lookup},history{prior_update.history.common,entry},
  without{prior_update.scalar.common.common,prior_update.scalar.common.data,prior_update.scalar.common.crt,unused,prior_update.scalar.common.operands,prior_update.scalar.common.numeric},
  scalar{prior_update.scalar,without},update{prior_update.common,prior_update.bounds,history,scalar,prior_update.scalar_origins},
  reader{previous.source,previous.selection,update,previous.selection_origins,previous.update_origins},cache{old.common,old.compact,reader,old.reader_origins}{}
};
}
