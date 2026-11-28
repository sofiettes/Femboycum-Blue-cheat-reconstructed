// Reuse authored Feedback/Cache/Reader/Selection data and exact native effects.
#define main unused_feedback_connected_policy_fixture
#include "feedback_policy_source_join_tests.cpp"
#undef main
#include "connected_feedback_policy_fixture.hpp"
namespace feedback_connected_policy_fixture {
using namespace policy_join_fixture;
void connected(){
 for(bool feedback:{false,true})cache_to_selection_using(feedback,
  [](Case& c,fc::CandidateFeedbackCachePolicyNativeComponents& prior){connected_feedback_policy_fixture::Policy source(prior);fc::read_target_feedback_cached_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,source.cache);},
  [](Case& c,Algorithms& effects,fc::CandidateFeedbackCachePolicyNativeComponents& prior,Bindings& operands){connected_feedback_policy_fixture::Policy source(prior);fc::prepare_candidate_feedback_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,c.common,effects,c.data,c.effects,c.effects,effects,source.cache,operands,c.backend);});
}
}
int main(){try{feedback_connected_policy_fixture::connected();std::cout<<"Feedback connected policy source: "<<selection_native_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"Feedback connected policy source: "<<e.what()<<'\n';return 1;}}
