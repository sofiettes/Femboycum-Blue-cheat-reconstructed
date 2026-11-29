#include "fc/runtime_power_fp_helpers.hpp"
#include <array>
#include <bit>
#include <algorithm>

#ifndef FC_RUNTIME_POWER_FP_HELPER_TRACE
#define FC_RUNTIME_POWER_FP_HELPER_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Op=CandidateNativeFpOpcode;using Bytes=CandidateNativeFpBytes;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void power_helper_unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class PowerFpHelperSource {
    const CandidateNativeCallBoundary call;
    CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    CandidateNativeFpInstructionBackend& numeric;
    const RuntimePowerInputNativeOrigins* origins;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U v){cpu.define_register(r,v);}
    Bytes capture(U token,U n,bool stack){
        const auto input=stack?cpu.read_stack_bytes(token,n):cpu.storage().read_bytes(token,n);
        if(input.size()!=n||n>16)power_helper_unsupported("power helper input has an incorrect captured extent");
        Bytes b{};b.size=static_cast<std::uint8_t>(n);std::copy_n(input.begin(),n,b.bytes.begin());return b;
    }
    U load(U token,U n,bool stack){const auto b=capture(token,n,stack);U out=0;for(U k=0;k<n;++k)out|=U(b.bytes[k])<<(k*8);return out;}
    void store(U token,U value,U n){std::array<std::uint8_t,4>b{};for(U k=0;k<n;++k)b[k]=std::uint8_t(value>>(k*8));cpu.write_stack_bytes(token,{b.data(),n});}
    void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void arithmetic(U left,U right,U value,bool addition){
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^value)&0x80000000u)!=0):(((left^right)&(left^value)&0x80000000u)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((left^right^value)&AF)|((std::popcount(value&255u)%2==0)?PF:0),0});
    }
    void shift_result(R destination,U old,U value){set(destination,value);flags.apply({All&~(AF|OF),((old>>21)&1u)|(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF|OF});}
    void instruction(U site,Op opcode,U token,U n,bool stack){
        CandidateNativeFpInstruction request{};request.opcode=opcode;
        if(origins)request.origin=origins->origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;request.origin.memory_token=token;
        request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;
        request.captured_operand=capture(token,n,stack);
        auto prepared=fp.prepare_instruction(request,numeric,flags);
        const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            power_helper_unsupported("power helper FP exception delivered; native continuation is not modeled");
    }
public:
    PowerFpHelperSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& conditions,
        CandidateNativeFpInstructionBackend& backend,const RuntimePowerInputNativeOrigins* metadata)
        :call(issued),cpu(c),fp(f),flags(conditions),numeric(backend),origins(metadata){
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)power_helper_unsupported("power helper entry ESP disagrees with its issued CALL");
    }
    void run(U pc){for(;;){
        FC_RUNTIME_POWER_FP_HELPER_TRACE(pc,cpu,fp,flags);
        switch(pc){
        case 0x42050985: set(R::Edx,load(g(R::Esp)+4u,4,true));pc=0x42050989;break;
        case 0x42050989: {const U value=g(R::Edx)&0x300u;set(R::Edx,value);logical(value);}pc=0x4205098F;break;
        case 0x4205098F: {const U value=g(R::Edx)|0x7Fu;set(R::Edx,value);logical(value);}pc=0x42050992;break;
        case 0x42050992: store(g(R::Esp)+6u,g(R::Edx),2);pc=0x42050997;break;
        case 0x42050997: instruction(pc,Op::Fldcw,g(R::Esp)+6u,2,true);pc=0x4205099B;break;
        case 0x4205099B: cpu.return_from_closed(call.return_eip,0);return;
        case 0x420509B5: set(R::Eax,load(g(R::Edx)+4u,4,false));pc=0x420509B8;break;
        case 0x420509B8: {const U value=g(R::Eax)&0x7FF00000u;set(R::Eax,value);logical(value);}pc=0x420509BD;break;
        case 0x420509BD: {const U left=g(R::Eax);arithmetic(left,0x7FF00000u,left-0x7FF00000u,false);}pc=0x420509C2;break;
        case 0x420509C2: pc=(flags.read(ZF)&ZF)?0x420509C7u:0x420509C4u;break;
        case 0x420509C4: instruction(pc,Op::Fld64,g(R::Edx),8,false);pc=0x420509C6;break;
        case 0x420509C6: cpu.return_from_closed(call.return_eip,0);return;
        case 0x420509C7: set(R::Eax,load(g(R::Edx)+4u,4,false));pc=0x420509CA;break;
        case 0x420509CA: {const U old=g(R::Esp),value=old-10u;set(R::Esp,value);arithmetic(old,10u,value,false);}pc=0x420509CD;break;
        case 0x420509CD: {const U value=g(R::Eax)|0x7FFF0000u;set(R::Eax,value);logical(value);}pc=0x420509D2;break;
        case 0x420509D2: store(g(R::Esp)+6u,g(R::Eax),4);pc=0x420509D6;break;
        case 0x420509D6: set(R::Eax,load(g(R::Edx)+4u,4,false));pc=0x420509D9;break;
        case 0x420509D9: set(R::Ecx,load(g(R::Edx),4,false));pc=0x420509DB;break;
        case 0x420509DB: {const U old=g(R::Eax),value=(old<<11)|(g(R::Ecx)>>21);shift_result(R::Eax,old,value);}pc=0x420509DF;break;
        case 0x420509DF: {const U old=g(R::Ecx);shift_result(R::Ecx,old,old<<11);}pc=0x420509E2;break;
        case 0x420509E2: store(g(R::Esp)+4u,g(R::Eax),4);pc=0x420509E6;break;
        case 0x420509E6: store(g(R::Esp),g(R::Ecx),4);pc=0x420509E9;break;
        case 0x420509E9: instruction(pc,Op::Fld80,g(R::Esp),10,true);pc=0x420509EC;break;
        case 0x420509EC: {const U old=g(R::Esp),value=old+10u;set(R::Esp,value);arithmetic(old,10u,value,true);}pc=0x420509EF;break;
        case 0x420509EF: logical(0);pc=0x420509F4;break; // TEST EAX,0 needs no EAX bits.
        case 0x420509F4: set(R::Eax,load(g(R::Edx)+4u,4,false));pc=0x420509F7;break;
        case 0x420509F7: cpu.return_from_closed(call.return_eip,0);return;
        default: power_helper_unsupported("power helper reached an unselected continuation");
        }
    }}
};
} // namespace
void set_runtime_power_control_42050985_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateNativeFpInstructionBackend& numeric){PowerFpHelperSource(call,cpu,fp,flags,numeric,nullptr).run(0x42050985);}
void load_runtime_power_input_420509b5_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerInputNativeComponents& components){PowerFpHelperSource(call,cpu,fp,flags,components.numeric,&components.origins).run(0x420509B5);}
} // namespace fc
