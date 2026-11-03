#include "fc/candidate_history_native.hpp"
#include <vector>
namespace {thread_local std::vector<std::uint32_t>* history_trace;void trace_history(std::uint32_t va){if(history_trace)history_trace->push_back(va);}}
#define FC_HISTORY_SOURCE_TRACE(va) trace_history(va)
#define prepare_candidate_history_entry_with_abi_baseline_ordinary fixture_only_history_entry
#include "../src/candidate_history_native.cpp"
#undef prepare_candidate_history_entry_with_abi_baseline_ordinary
#undef FC_HISTORY_SOURCE_TRACE
namespace fc::history_native_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
 CandidateEntryCollectionEffects& common,CandidateHistoryEntryNativeComponents& components,
 WrapperInstructionOperands& operands,std::vector<std::uint32_t>& trace){
 history_trace=&trace;
 try{fixture_only_history_entry(call,abi,common,components,operands);}catch(...){history_trace=nullptr;throw;}
 history_trace=nullptr;
}
}
