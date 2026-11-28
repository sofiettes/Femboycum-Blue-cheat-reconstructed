#pragma once
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include "fc/candidate_history_shared_native.hpp"
#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/candidate_history_generator_shared_native.hpp"
#include "fc/candidate_history_growth_shared_native.hpp"
#include "fc/scalar_without_target_trace_native.hpp"
#include "fc/point_scalar_target_gate_shared_native.hpp"
#include "fc/point_scalar_factor_shared_native.hpp"
#include "fc/point_scalar_loss_shared_native.hpp"
#include "fc/point_scalar_exit_shared_native.hpp"
#include "fc/candidate_relation_shared_native.hpp"
#include <bit>
#include <functional>
#include "native_rsqrtps_fixture.hpp"
#include "native_cmple_fixture.hpp"
namespace connected_feedback_policy_fixture {
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;using U=std::uint32_t;
// These fixtures exercise History's sentinel or selection's early return.
// Every unreached nested native primitive is unavailable, with required source
// components still present. The full nested History/Scalar suites are separate.
struct Unreached final:fc::CandidateMatrixProcessorSharedNativeEffects,
 fc::CandidateAngleVectorsNativeEffects,fc::CandidateHistoryLookupSharedNativeEffects,
 fc::ScalarWithoutTargetTraceNativeEffects,fc::CandidateHistoryGeneratorSharedNativeEffects,
 fc::CandidateHistoryGrowthSharedNativeEffects,
 fc::PointScalarTargetGateSharedNativeEffects,fc::PointScalarFactorSharedNativeEffects,
 fc::PointScalarLossSharedNativeEffects,fc::PointScalarExitSharedNativeEffects,
 fc::CandidateRelationSharedNativeEffects {
 [[noreturn]]static void unused(){throw fc::UnsupportedCandidateNativeAbiPath("outer policy acquired an unreached nested primitive");}
 std::function<void(const Entry&,const View&)> gate_pow;
 U gate_pow_calls{};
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
 void allocate_41da7b7c(const Entry&,const View&)override{unused();}
 void copy_4200c9a0(const Entry&,const View&)override{unused();}
 void dispose_41da7be5(const Entry&,const View&)override{unused();}
 void terminal_runtime_412a24c0(const Entry&,const View&)override{unused();}
 void terminal_runtime_412a3500(const Entry&,const View&)override{unused();}
 void terminal_runtime_42028cef(const Entry&,const View&)override{unused();}
 void pow_42032780(const Entry& e,const View& v)override{if(!gate_pow)unused();++gate_pow_calls;gate_pow(e,v);}
 void integer_virtual34_from_target(const Entry&,const View&,U,U)override{unused();}
 void network_virtual24_from_target(const Entry&,const View&,U,U)override{unused();}
 void index_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void find_variable_virtual40_from_target(const Entry&,const View&,U,U)override{unused();}
 void float_virtual30_from_target(const Entry&,const View&,U,U)override{unused();}
 void relation_41b70a30(const Entry&,const View&)override{unused();}
 void find_exit_413715b0(const Entry&,const View&)override{unused();}
 void trace_virtual00_from_target(const Entry&,const View&,U,U)override{unused();}
 void surface_virtual14_from_target(const Entry&,const View&,U,U)override{unused();}
 void contents_virtual00_from_target(const Entry&,const View&,U,U)override{unused();}
 void class_virtual08_from_target(const Entry&,const View&,U,U)override{unused();}
 void client_check_from_target(const Entry&,const View&,U)override{unused();}
};
struct GateNumeric final:fc::CandidateNativeFpInstructionBackend {
 fc::CandidateNativeFpInstructionBackend& common;NativeRsqrtpsFixture reciprocal;NativeCmpLeFixture le;
 explicit GateNumeric(fc::CandidateNativeFpInstructionBackend& c):common(c){}
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const fc::CandidateNativeFpInstruction& r,const View& v)override{
  if(r.opcode==fc::CandidateNativeFpOpcode::Rsqrtps)return reciprocal.prepare_instruction(r,v);
  if(r.opcode==fc::CandidateNativeFpOpcode::CmpLePs||r.opcode==fc::CandidateNativeFpOpcode::CmpLeSs)return le.prepare_instruction(r,v);
  return common.prepare_instruction(r,v);
 }
};
struct Policy {
 fc::TargetFeedbackReaderPolicyNativeComponents& previous;
 fc::TargetFeedbackUpdateSourceNativeComponents& prior_update;Unreached unused;
 fc::CandidateAngleVectorsNativeComponents angles;
 fc::CandidateMatrixProcessorSharedNativeComponents matrices;
 fc::CandidateEntryTestMatrixNativeComponents matrix_entry;
 fc::CandidateHistoryLookupSharedNativeComponents lookup_common;
 fc::CandidateHistoryGeneratorSharedNativeComponents generator_common;
 fc::CandidateHistoryGrowthSharedNativeComponents growth;
 fc::CandidateHistoryGeneratorSourceNativeComponents generator;
 fc::CandidateHistoryLookupSourceNativeComponents lookup;
 fc::CandidateEntryTestConnectedNativeComponents entry;
 fc::CandidateHistoryConnectedNativeComponents history;
 fc::ScalarWithoutTargetTraceNativeComponents without;
 fc::PointScalarTraceNativeComponents traces;
 GateNumeric gate_numeric;
 fc::PointScalarTargetGateSharedNativeComponents gate;
 fc::PointScalarFactorSharedNativeComponents factor;
 fc::PointScalarLossSharedNativeComponents loss_common;
 fc::PointScalarExitSharedNativeComponents exit;
 fc::CandidateRelationSharedNativeComponents relation;
 fc::PointScalarLossSourceNativeComponents loss;
 fc::PointScalarConnectedNativeComponents scalar;
 fc::TargetFeedbackUpdateConnectedNativeComponents update;
 fc::TargetFeedbackReaderConnectedNativeComponents reader;
 fc::CandidateFeedbackCacheConnectedNativeComponents cache;
 explicit Policy(fc::CandidateFeedbackCachePolicyNativeComponents& old):previous(old.reader),prior_update(previous.update),
  angles{unused,prior_update.common.numeric,{}},
  matrices{prior_update.history.common.data,prior_update.history.common.crt,unused,prior_update.history.common.suppression,angles,prior_update.history.common.operands,prior_update.history.common.numeric},
  matrix_entry{prior_update.history.entry_test,matrices},lookup_common{prior_update.history.common.common,unused,prior_update.history.common.operands},
  generator_common{unused,prior_update.history.common.numeric,{}},growth{unused},generator{generator_common,growth},lookup{lookup_common,generator},
  entry{matrix_entry,lookup},history{prior_update.history.common,entry},
  without{prior_update.scalar.common.common,prior_update.scalar.common.data,prior_update.scalar.common.crt,unused,prior_update.scalar.common.operands,prior_update.scalar.common.numeric},
  traces{prior_update.scalar,without},gate_numeric{prior_update.scalar.common.numeric},gate{unused,gate_numeric,{}},
  factor{prior_update.scalar.common.common,prior_update.scalar.common.data,prior_update.scalar.common.crt,unused,prior_update.scalar.common.operands,prior_update.scalar.common.numeric},
  loss_common{prior_update.scalar.common.common,unused,prior_update.scalar.common.operands,prior_update.scalar.common.numeric},
  exit{prior_update.scalar.common.common,unused,prior_update.scalar.common.operands,gate_numeric,prior_update.scalar.primary},relation{prior_update.scalar.common.common,prior_update.scalar.common.data,prior_update.scalar.common.crt,unused,prior_update.scalar.common.operands},loss{loss_common,exit,relation},
  scalar{traces,gate,factor,{},loss,{}},update{prior_update.common,prior_update.bounds,history,scalar,prior_update.scalar_origins},
  reader{previous.source,previous.selection,update,previous.selection_origins,previous.update_origins},cache{old.common,old.compact,reader,old.reader_origins}{}
};
// Authored engine effects update current resource storage. Exact native pow
// supplies ST0; Gate112 owns the FSTP, decision and physical RET32.
template<class Bridge>void enable_real_target_gate(Bridge& source,Unreached& effects,fc::PointScalarTargetGateSharedNativeComponents& gate){
 source.c.m.put(0x4205A554,std::bit_cast<U>(1.f));source.c.m.put(0x4206DB50,0x3B03126F);
 for(U n=0;n<4;++n){source.c.m.put(0x4206CE60+n*4,0xBF000000);source.c.m.put(0x4206CE70+n*4,0xC0400000);source.c.m.put(0x4206CE80+n*4,0x00800000);source.c.m.put(0x4205A540+n*4,0x7FFFFFFF);}
 auto& origin=gate.origins.result_store;origin.virtual_instruction=0x74700000u;
 origin.code_selector=std::uint16_t{0x43};origin.data_selector=std::uint16_t{0x3B};origin.x87_opcode=std::uint16_t{0x15D};
 source.on_engine_return=[&source](const Entry& e,auto&,auto&){
  source.c.store(e,Bridge::scalar_data+0xF0,0);
 };
 effects.gate_pow=[&source](const Entry& e,const View& v){
  if(e.native().call.instruction!=0x413725F1||e.native().call.return_eip!=0x413725F6||source.c.arg64(e,0)!=1.)throw fc::UnsupportedCandidateNativeAbiPath("unexpected physical target-gate pow formals");
  source.algorithms.finish(e,v,0xAABBCCDD,0);
  // This supplies only the exact native pow return phase. Gate's FSTP and
  // current-context arithmetic still own the result and Boolean decision.
  return_float(source.c.fpin.phases.at(e.native().call.phase.ordinal),std::bit_cast<U>(1.f));
 };
}
}
