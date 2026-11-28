#include "fc/candidate_history_time_native.hpp"
#include <vector>
namespace { thread_local std::vector<std::uint32_t>* time_trace;void trace_time(std::uint32_t va){if(time_trace)time_trace->push_back(va);} }
#define FC_HISTORY_TIME_SOURCE_TRACE(va) trace_time(va)
#define candidate_history_time_with_abi_baseline_ordinary fixture_only_history_time_entry
#include "../src/candidate_history_time_native.cpp"
#undef candidate_history_time_with_abi_baseline_ordinary
#undef FC_HISTORY_TIME_SOURCE_TRACE
namespace fc::history_time_test {
void run(unsigned route,const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
 CandidateEntryCollectionEffects& common,CandidateHistoryTimeNativeComponents& components,WrapperInstructionOperands& operands,std::vector<std::uint32_t>& trace){
 time_trace=&trace;try{switch(route){case 0:time_native(call,abi,common,components,operands);break;case 1:controller_native(call,abi,common,components,operands);break;case 2:predicate_native(call,abi,common,components,operands);break;case 3:tick_native(call,abi,common,components,operands);break;default:throw UnsupportedCandidateNativeAbiPath("unknown authored Time entry selection");}}catch(...){time_trace=nullptr;throw;}time_trace=nullptr;
}
}
