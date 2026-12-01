#include "fc/runtime_math_context_allocation_mode_native.hpp"
#ifndef FC_RUNTIME_MATH_CONTEXT_ALLOCATION_MODE_TRACE
#define FC_RUNTIME_MATH_CONTEXT_ALLOCATION_MODE_TRACE(va,cpu,fp,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
class AllocationModeSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
public:
    AllocationModeSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& conditions)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            throw UnsupportedCandidateNativeAbiPath("allocation-mode entry ESP differs from its actual CALL");
    }
    void run() {
        U pc=0x4204C914u;
        for(;;) {
            FC_RUNTIME_MATH_CONTEXT_ALLOCATION_MODE_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4204C914u: { // mov eax, dword ptr [0x42528b50]
                const auto bytes=cpu.storage().read_bytes(0x42528B50u,4);
                if(bytes.size()!=4)
                    throw UnsupportedCandidateNativeAbiPath("allocation-mode source requires an exact checked DWORD");
                U value=0;
                for(U i=0;i<4;++i)value|=U(bytes[i])<<(8*i);
                cpu.define_register(R::Eax,value);pc=0x4204C919u;break;
            }
            case 0x4204C919u: { // nop
                pc=0x4204C91Au;break;
            }
            case 0x4204C91Au: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                throw UnsupportedCandidateNativeAbiPath("allocation-mode PC outside original three rows");
            }
        }
    }
};
} // namespace
void query_runtime_math_allocation_mode_4204c914_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions) {
    AllocationModeSource(call,cpu,fp,conditions).run();
}
} // namespace fc
