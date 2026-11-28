#pragma once
#include "fc/candidate_native_fp.hpp"
#include <cstddef>
// Authored I386 one-instruction adapter. Full masked x87 controls and coherent
// no-pending input are required. Host memory/environment pointers never escape.
// Virtual environment fields are supplied only from genuine request origins;
// missing fields become explicitly unbound. No original body executes here.
class NativeRaw80Fixture final:public fc::CandidateNativeFpInstructionBackend {
public:
    std::size_t loads{},stores{};bool last_host_restored{};
    fc::CandidateNativeFpInstructionEffects prepare_instruction(
        const fc::CandidateNativeFpInstruction&,const fc::CandidateNativeFpReadView&)override;
};
