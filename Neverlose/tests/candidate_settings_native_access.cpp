#include "fc/candidate_settings_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <vector>
namespace fc::settings_native_tests {
thread_local std::vector<std::uint32_t>* active{};
void row(std::uint32_t va){if(!active)throw std::runtime_error("missing Settings trace sink");active->push_back(va);}
}
#define prepare_candidate_settings_with_abi_baseline_ordinary settings_native_traced_entry
#define FC_SETTINGS_SOURCE_TRACE(va) ::fc::settings_native_tests::row(va)
#include "../src/candidate_settings_native.cpp"
#undef FC_SETTINGS_SOURCE_TRACE
#undef prepare_candidate_settings_with_abi_baseline_ordinary
namespace fc::settings_native_tests {
void traced(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions,CandidateNativeMathReporterEffects& reporters,
    CandidateEntryStateNativeData& data,CandidateSettingsNativeTerminalEffects& terminals,
    std::vector<std::uint32_t>& rows){
    struct Reset{~Reset(){active=nullptr;}}reset;active=&rows;
    settings_native_traced_entry(call,cpu,fp,conditions,instructions,reporters,data,terminals);
}
}
