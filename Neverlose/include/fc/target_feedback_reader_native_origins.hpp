#pragma once
#include "fc/candidate_native_fp.hpp"
#include <array>
namespace fc {
struct TargetFeedbackReaderNativeOrigins {
    // Genuine metadata for reached FSTP32 sites, in source order:
    // 413FEE48,413FEF77,413FF043,413FF1E2,413FF29F,413FF3B3,
    // 413FF431,413FF4FC,413FF5D4,413FF691. Unbound metadata stays unbound.
    std::array<CandidateNativeFpInstructionOrigin,10> result_stores{};
};
}
