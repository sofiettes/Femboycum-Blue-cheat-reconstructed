#include "fc/candidate_worker_leaves_native.hpp"
#include <vector>
namespace {
thread_local std::vector<std::uint32_t>* worker_leaf_trace;
void trace_worker_leaf(std::uint32_t va){if(worker_leaf_trace)worker_leaf_trace->push_back(va);}
}
#define FC_WORKER_LEAF_SOURCE_TRACE(va) trace_worker_leaf(va)
#define candidate_worker_condition_with_abi_ordinary fixture_only_worker_condition
#define candidate_actor_member_with_abi_ordinary fixture_only_actor_member
#include "../src/candidate_worker_leaves_native.cpp"
#undef candidate_worker_condition_with_abi_ordinary
#undef candidate_actor_member_with_abi_ordinary
#undef FC_WORKER_LEAF_SOURCE_TRACE
namespace fc::worker_leaf_tests {
void traced_condition(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,std::vector<std::uint32_t>& trace){
    worker_leaf_trace=&trace;try{fixture_only_worker_condition(call,abi);}catch(...){worker_leaf_trace=nullptr;throw;}worker_leaf_trace=nullptr;
}
void traced_member(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& abi,std::vector<std::uint32_t>& trace){
    worker_leaf_trace=&trace;try{fixture_only_actor_member(call,abi);}catch(...){worker_leaf_trace=nullptr;throw;}worker_leaf_trace=nullptr;
}
} // namespace fc::worker_leaf_tests
