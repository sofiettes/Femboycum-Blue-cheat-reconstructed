#include "candidate_feedback_cache_native_test_access.hpp"
namespace fc::feedback_cache_tests {
thread_local std::vector<std::uint32_t>* destination=nullptr;
thread_local Observer* observer=nullptr;
void row(std::uint32_t va,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags) {
    if(destination)destination->push_back(va);
    if(observer)(*observer)(va,cpu,fp,flags);
}
}
#define read_candidate_feedback_compact_cached_with_abi_ordinary fixture_only_compact_cache
#define read_target_feedback_cached_with_abi_ordinary fixture_only_larger_cache
#define read_candidate_feedback_compact_cached_with_abi_baseline_ordinary fixture_only_compact_cache_baseline
#define read_target_feedback_cached_with_abi_baseline_ordinary fixture_only_larger_cache_baseline
#define FC_FEEDBACK_CACHE_SOURCE_TRACE(va,cpu,fp,flags) ::fc::feedback_cache_tests::row(va,cpu,fp,flags)
#include "../src/candidate_feedback_cache_native.cpp"
namespace fc::feedback_cache_tests {
void traced(bool compact,const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackCacheNativeComponents& components,
    std::vector<std::uint32_t>& rows,Observer* watch) {
    destination=&rows;observer=watch;
    try {
        if(compact)fixture_only_compact_cache(call,cpu,fp,flags,components);
        else fixture_only_larger_cache(call,cpu,fp,flags,components);
    } catch(...) { destination=nullptr;observer=nullptr;throw; }
    destination=nullptr;observer=nullptr;
}
}
