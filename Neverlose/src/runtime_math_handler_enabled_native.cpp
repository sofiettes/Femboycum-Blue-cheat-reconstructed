#include "fc/runtime_math_handler_enabled_native.hpp"
#include "fc/candidate_native_fp.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_HANDLER_ENABLED_TRACE
#define FC_RUNTIME_MATH_HANDLER_ENABLED_TRACE(va,cpu,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class HandlerEnabledSource {
    const CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;
    CandidateNativeConditionState& flags;
    U word(U token){
        // The shared checked ABI enforces the exact four-byte read extent.
        const auto bytes=cpu.storage().read_bytes(token,4);
        U value=0;for(U n=0;n<4;++n)value|=U(bytes[n])<<(8*n);return value;
    }
    void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void rotate_edx_cl(){
        const CandidateNativeDeferredWord destination(cpu.reg(R::Edx));
        const CandidateNativeDeferredWord count(cpu.reg(R::Ecx));
        const U amount=count.read_masked(0x1Fu);
        // A masked zero count writes neither destination nor flags and does
        // not acquire an otherwise unavailable destination value.
        if(amount==0)return;
        const U value=destination.read(),result=std::rotr(value,int(amount));
        cpu.define_register(R::Edx,result);
        const U bits=((result&0x80000000u)?CF:0)|
            ((amount==1&&(((result>>31)^(result>>30))&1u))?OF:0);
        flags.apply({CF|(amount==1?OF:0),bits,amount==1?0u:OF});
    }
public:
    HandlerEnabledSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& cpu,
        CandidateNativeConditionState& flags):call(issued),cpu(cpu),flags(flags){
        (void)cpu.primitive_context(call);
        if(cpu.reg(R::Esp).read()!=call.entry_esp)
            throw UnsupportedCandidateNativeAbiPath("handler predicate entry ESP differs from its issued CALL");
    }
    void run(){U pc=0x42041D25u;for(;;){FC_RUNTIME_MATH_HANDLER_ENABLED_TRACE(pc,cpu,flags);switch(pc){
        case 0x42041D25u: { // mov ecx, dword ptr [0x42262700]
            cpu.define_register(R::Ecx,word(0x42262700u));pc=0x42041D2Bu;break;
        }
        case 0x42041D2Bu: { // mov edx, dword ptr [0x42528b00]
            cpu.define_register(R::Edx,word(0x42528B00u));pc=0x42041D31u;break;
        }
        case 0x42041D31u: { // and ecx, 0x1f
            const CandidateNativeDeferredWord left(cpu.reg(R::Ecx));const U value=left.read_masked(0x1Fu);
            cpu.define_register(R::Ecx,value);logical(value);pc=0x42041D34u;break;
        }
        case 0x42041D34u: { // xor edx, dword ptr [0x42262700]
            const CandidateNativeDeferredWord left(cpu.reg(R::Edx));const U token=0x42262700u;
            const U right=word(token),value=left.read()^right;
            cpu.define_register(R::Edx,value);logical(value);pc=0x42041D3Au;break;
        }
        case 0x42041D3Au: { // ror edx, cl
            rotate_edx_cl();pc=0x42041D3Cu;break;
        }
        case 0x42041D3Cu: { // test edx, edx
            const CandidateNativeDeferredWord left(cpu.reg(R::Edx));logical(left.read());pc=0x42041D3Eu;break;
        }
        case 0x42041D3Eu: { // setne al
            cpu.reg(R::Eax).write_masked(0xFFu,(flags.read(ZF)&ZF)==0?1u:0u);pc=0x42041D41u;break;
        }
        case 0x42041D41u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;
        }
        default:throw UnsupportedCandidateNativeAbiPath("handler predicate leaves its selected eight rows");
    }}}
};
} // namespace
void query_runtime_math_handler_enabled_42041d25_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeConditionState& conditions){
    HandlerEnabledSource(call,cpu,conditions).run();
}
} // namespace fc
