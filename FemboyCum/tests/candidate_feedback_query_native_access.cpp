#include "fc/candidate_feedback_query_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include <vector>
namespace {
thread_local std::vector<std::uint32_t>* query_trace;
void query_row(std::uint32_t va){if(query_trace)query_trace->push_back(va);}
}
#define FC_FEEDBACK_QUERY_SOURCE_TRACE(va) query_row(va)
#define query_candidate_feedback_with_abi_baseline_ordinary fixture_only_feedback_query
#include "../src/candidate_feedback_query_native.cpp"
#undef query_candidate_feedback_with_abi_baseline_ordinary
#undef FC_FEEDBACK_QUERY_SOURCE_TRACE
namespace fc::query_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& effects,
    WrapperInstructionOperands& operands,std::vector<std::uint32_t>& rows){
    query_trace=&rows;try{fixture_only_feedback_query(call,cpu,fp,conditions,common,effects,operands);}
    catch(...){query_trace=nullptr;throw;}query_trace=nullptr;
}
}
