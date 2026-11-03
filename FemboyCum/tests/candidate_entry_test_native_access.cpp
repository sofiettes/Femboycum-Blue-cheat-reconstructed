#include "fc/candidate_entry_test_native.hpp"
#include <vector>
namespace {thread_local std::vector<std::uint32_t>* entry_trace;void trace_entry(std::uint32_t va){if(entry_trace)entry_trace->push_back(va);}}
#define FC_ENTRY_TEST_SOURCE_TRACE(va) trace_entry(va)
#define candidate_entry_test_with_abi_baseline_ordinary fixture_only_entry_test_entry
#include "../src/candidate_entry_test_native.cpp"
#undef candidate_entry_test_with_abi_baseline_ordinary
#undef FC_ENTRY_TEST_SOURCE_TRACE
namespace fc::entry_test_native_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
 CandidateEntryCollectionEffects& common,CandidateEntryTestNativeComponents& components,
 WrapperInstructionOperands& operands,std::vector<std::uint32_t>& trace){
 entry_trace=&trace;
 try{fixture_only_entry_test_entry(call,abi,common,components,operands);}catch(...){entry_trace=nullptr;throw;}
 entry_trace=nullptr;
}
}
