#include "point_scalar_adjustment_native_test_access.hpp"
namespace fc::adjustment_tests {
thread_local std::vector<std::uint32_t>* destination=nullptr;thread_local Observer* observer=nullptr;
void row(std::uint32_t va,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags){if(destination)destination->push_back(va);if(observer)(*observer)(va,cpu,fp,flags);}
}
#define adjust_point_scalar_41370d00_with_abi_ordinary fixture_only_adjustment
#define FC_ADJUSTMENT_SOURCE_TRACE(va,cpu,fp,flags) ::fc::adjustment_tests::row(va,cpu,fp,flags)
#include "../src/point_scalar_adjustment_native.cpp"
namespace fc::adjustment_tests {
void traced(const CandidateNativeCallBoundary& c,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& effects,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,CandidateNativeFpInstructionOrigin origin,std::vector<std::uint32_t>& rows,Observer* watch){destination=&rows;observer=watch;try{fixture_only_adjustment(c,cpu,fp,flags,data,crt,effects,operands,backend,origin);destination=nullptr;observer=nullptr;}catch(...){destination=nullptr;observer=nullptr;throw;}}
}
