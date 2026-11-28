#include "target_feedback_reader_native_test_access.hpp"
namespace fc::feedback_reader_tests {
thread_local std::vector<std::uint32_t>* destination=nullptr;
thread_local Observer* observer=nullptr;
void row(std::uint32_t va,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags) {
    if(destination)destination->push_back(va);
    if(observer)(*observer)(va,cpu,fp,flags);
}
}
#define read_target_feedback_reader_with_abi_baseline_ordinary fixture_only_feedback_reader
#define FC_READER_NATIVE_TRACE(va,cpu,fp,flags) ::fc::feedback_reader_tests::row(va,cpu,fp,flags)
#include "../src/target_feedback_reader_native.cpp"
namespace fc::feedback_reader_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& flags,TargetFeedbackReaderNativeComponents& components,
    TargetFeedbackReaderNativeOrigins origins,std::vector<std::uint32_t>& rows,Observer* watch) {
    destination=&rows;observer=watch;
    try { fixture_only_feedback_reader(call,cpu,fp,flags,components,origins); }
    catch(...) { destination=nullptr;observer=nullptr;throw; }
    destination=nullptr;observer=nullptr;
}
}
