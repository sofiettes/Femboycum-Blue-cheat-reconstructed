#include "candidate_resource_native_fixture.hpp"
namespace {
thread_local std::vector<std::uint32_t>* resource_trace;
thread_local fc::resource_tests::Observer* resource_observer;
void resource_row(std::uint32_t va,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeConditionState& flags){
    if(resource_trace)resource_trace->push_back(va);
    if(resource_observer)(*resource_observer)(va,cpu,flags);
}
}
#define FC_RESOURCE_SOURCE_TRACE(va,cpu,flags) resource_row(va,cpu,flags)
#define acquire_resource_41b6c670_with_abi_baseline_ordinary fixture_only_resource53
#include "../src/candidate_resource_native.cpp"
#undef acquire_resource_41b6c670_with_abi_baseline_ordinary
#undef FC_RESOURCE_SOURCE_TRACE
namespace fc::resource_tests {
void traced(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& effects,
    WrapperInstructionOperands& operands,std::vector<std::uint32_t>& rows,Observer* observer){
    resource_trace=&rows;resource_observer=observer;
    try{fixture_only_resource53(parent,cpu,fp,flags,data,effects,operands);}
    catch(...){resource_trace=nullptr;resource_observer=nullptr;throw;}
    resource_trace=nullptr;resource_observer=nullptr;
}
}
