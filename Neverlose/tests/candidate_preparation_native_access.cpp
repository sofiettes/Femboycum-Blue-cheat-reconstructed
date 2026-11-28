#include <vector>
namespace {thread_local std::vector<std::uint32_t>* preparation_trace;
void trace_preparation(std::uint32_t va){if(preparation_trace)preparation_trace->push_back(va);}}
#define FC_PREPARATION_NATIVE_SOURCE_TRACE(va) trace_preparation(va)
#define prepare_candidate_primitive_banks_with_abi_baseline_ordinary fixture_only_first_entry
#define select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary fixture_only_selector_entry
#include "../src/candidate_preparation_native.cpp"
#undef select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary
#undef prepare_candidate_primitive_banks_with_abi_baseline_ordinary
#undef FC_PREPARATION_NATIVE_SOURCE_TRACE
namespace fc::preparation_native_tests {
void first(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
 CandidateEntryCollectionEffects& common,CandidatePrimitivePreparationNativeComponents& components,
 WrapperInstructionOperands& operands,std::vector<std::uint32_t>& trace){
 preparation_trace=&trace;try{fixture_only_first_entry(call,abi,common,components,operands);}catch(...){preparation_trace=nullptr;throw;}preparation_trace=nullptr;
}
void selector(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
 CandidateEntryCollectionEffects& common,CandidateHistoryEntryNativeComponents& components,
 WrapperInstructionOperands& operands,std::vector<std::uint32_t>& trace){
 preparation_trace=&trace;try{fixture_only_selector_entry(call,abi,common,components,operands);}catch(...){preparation_trace=nullptr;throw;}preparation_trace=nullptr;
}
}
