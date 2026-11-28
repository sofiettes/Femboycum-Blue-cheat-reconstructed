#include "fc/candidate_eligibility_native.hpp"
#include <vector>
namespace {
thread_local std::vector<std::uint32_t>* type_trace;
void trace_type(std::uint32_t va){if(type_trace)type_trace->push_back(va);}
}
#define FC_TYPE_SOURCE_TRACE(va) trace_type(va)
#define candidate_type_object_with_abi_baseline_ordinary fixture_only_type_entry
#include "../src/candidate_eligibility_native.cpp"
#undef candidate_type_object_with_abi_baseline_ordinary
#undef FC_TYPE_SOURCE_TRACE
namespace fc::type_native_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,
    CandidateEntryStateNativeData& data,std::vector<std::uint32_t>& trace) {
    type_trace=&trace;
    try{fixture_only_type_entry(call,abi,data);}catch(...){type_trace=nullptr;throw;}
    type_trace=nullptr;
}
}
