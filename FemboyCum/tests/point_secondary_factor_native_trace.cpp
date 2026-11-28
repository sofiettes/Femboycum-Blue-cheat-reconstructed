#include "point_secondary_factor_native_test_access.hpp"
namespace fc::secondary_tests {
thread_local std::vector<std::uint32_t>* destination=nullptr;
thread_local Observer* observer=nullptr;
void row(std::uint32_t va,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags) {
    if(destination) destination->push_back(va);
    if(observer) (*observer)(va,cpu,fp,flags);
}
}
#define secondary_factor_4148c720_with_abi_ordinary fixture_only_secondary
#define FC_SECONDARY_SOURCE_TRACE(va,cpu,fp,flags) ::fc::secondary_tests::row(va,cpu,fp,flags)
#include "../src/point_secondary_factor_native.cpp"
namespace fc::secondary_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,
    CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& effects,
    WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,
    PointSecondaryFactorNativeOrigins origins,std::vector<std::uint32_t>& rows,Observer* watch) {
    destination=&rows;observer=watch;
    try { fixture_only_secondary(call,cpu,fp,flags,data,crt,effects,operands,backend,origins); }
    catch(...) { destination=nullptr;observer=nullptr;throw; }
    destination=nullptr;observer=nullptr;
}
}
