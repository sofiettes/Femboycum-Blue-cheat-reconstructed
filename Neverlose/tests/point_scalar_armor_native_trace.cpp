#include "point_scalar_armor_native_test_access.hpp"
namespace fc::armor_tests {
thread_local std::vector<std::uint32_t>* destination=nullptr;
thread_local Observer* observer=nullptr;
void row(std::uint32_t va,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags){if(destination)destination->push_back(va);if(observer)(*observer)(va,cpu,fp,flags);}
}
#define armor_predicate_4136cc20_with_abi_ordinary fixture_only_armor
#define FC_ARMOR_SOURCE_TRACE(va,cpu,fp,flags) ::fc::armor_tests::row(va,cpu,fp,flags)
#include "../src/point_scalar_armor_native.cpp"
namespace fc::armor_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& effects,WrapperInstructionOperands& operands,std::vector<std::uint32_t>& rows,Observer* watch){
 destination=&rows;observer=watch;
 try{fixture_only_armor(call,cpu,fp,flags,data,crt,effects,operands);destination=nullptr;observer=nullptr;}
 catch(...){destination=nullptr;observer=nullptr;throw;}
}
}
