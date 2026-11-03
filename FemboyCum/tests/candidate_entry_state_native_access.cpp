// Test-only direct access to the exact private translation-unit bodies.
// Rename its two public entries to avoid adding a production API or duplicate
// public symbols. The source file itself is included without arithmetic edits.
#define process_candidate_entry_matrices_with_abi_ordinary fixture_only_state_entry
#define candidate_entry_angle_vectors_with_native_entry_ordinary fixture_only_angle_entry
#include "../src/candidate_entry_state_native.cpp"
#undef process_candidate_entry_matrices_with_abi_ordinary
#undef candidate_entry_angle_vectors_with_native_entry_ordinary

namespace fc_native_state_tests {
void adjustment(const fc::CandidateNativeCallBoundary& call,std::uint32_t parent,
    fc::CandidateNativeAbiState& abi,fc::CandidateEntryCollectionEffects& common){
    fc::SimdBank bank;fc::client_adjustment_native(call,parent,abi,common,bank);
}
void basis(const fc::CandidateNativeCallBoundary& call,std::uint32_t parent,
    fc::CandidateNativeAbiState& abi,fc::CandidateEntryCollectionEffects& common,
    std::array<std::uint32_t,32>& lanes){
    fc::SimdBank bank;for(unsigned n=0;n<8;++n)std::memcpy(&bank.words[n],lanes.data()+4*n,16);
    fc::client_basis_native(call,parent,abi,common,bank);
    for(unsigned n=0;n<8;++n)std::memcpy(lanes.data()+4*n,&bank.words[n],16);
}
void tiny(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& abi,
    std::array<std::uint32_t,32>& lanes,bool absolute){
    fc::SimdBank bank;for(unsigned n=0;n<8;++n)std::memcpy(&bank.words[n],lanes.data()+4*n,16);
    if(absolute)fc::client_abs_native(call,abi,bank);else fc::client_sqrt_native(call,abi,bank);
    for(unsigned n=0;n<8;++n)std::memcpy(lanes.data()+4*n,&bank.words[n],16);
}
} // namespace fc_native_state_tests
