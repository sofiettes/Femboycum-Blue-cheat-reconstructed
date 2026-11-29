#include "fc/runtime_power_report_helpers.hpp"
#include <algorithm>
#include <array>
#include <bit>

#ifndef FC_RUNTIME_POWER_REPORT_TRACE
#define FC_RUNTIME_POWER_REPORT_TRACE(va,cpu,fp,flags) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
using Op = CandidateNativeFpOpcode;
constexpr U CF=1, PF=4, AF=0x10, ZF=0x40, SF=0x80, OF=0x800, All=0x8D5;

[[noreturn]] void unsupported(const char* reason) {
    throw UnsupportedCandidateNativeAbiPath(reason);
}
class PowerReportSource {
    const CandidateNativeCallBoundary call;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    RuntimePowerReportNativeComponents& c;

    U g(R r) { return cpu.reg(r).read(); }
    void set(R r,U value) { cpu.define_register(r,value); }
    CandidateNativeFpBytes capture(U token,U count) {
        const auto input=cpu.read_stack_bytes(token,count);
        if(input.size()!=count || count>16) unsupported("power reporter operand has an incorrect extent");
        CandidateNativeFpBytes value{};
        value.size=static_cast<std::uint8_t>(count);
        std::copy_n(input.begin(),count,value.bytes.begin());
        return value;
    }
    U load(U token,U count) {
        const auto b=capture(token,count);
        U value=0;
        for(U k=0;k<count;++k) value|=U(b.bytes[k])<<(k*8);
        return value;
    }
    void store(U token,U value) {
        std::array<std::uint8_t,4> bytes{};
        for(U k=0;k<4;++k) bytes[k]=static_cast<std::uint8_t>(value>>(k*8));
        cpu.write_stack_bytes(token,bytes);
    }
    U arithmetic(U left,U right,bool addition,U width=32) {
        const U mask=width==32 ? 0xFFFFFFFFu : 0xFFFFu;
        const U sign=U(1)<<(width-1);
        left&=mask; right&=mask;
        const U result=(addition?left+right:left-right)&mask;
        const bool carry=addition ? W(left)+right>mask : left<right;
        const bool overflow=addition ? ((~(left^right)&(left^result)&sign)!=0)
                                     : (((left^right)&(left^result)&sign)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&sign)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&255u)%2==0)?PF:0),0});
        return result;
    }
    void instruction(U site,Op opcode,U token,U input,U output) {
        CandidateNativeFpInstruction request{};
        request.opcode=opcode;
        if(opcode!=Op::Fldcw) request.origin=c.origins.origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;
        request.origin.memory_token=token;
        if(input) {
            request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;
            request.captured_operand=capture(token,input);
        }
        auto prepared=fp.prepare_instruction(request,c.numeric,flags);
        const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced) {
            const auto result=prepared.result_bytes();
            if(!output || prepared.result_destination()!=CandidateNativeFpResultDestination::MemoryOperand ||
                result.size!=output) unsupported("power reporter prepared output has an incorrect destination or extent");
            cpu.write_stack_bytes(token,{result.bytes.data(),result.size});
        }
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            unsupported("power reporter FP exception delivered; native continuation is not modeled");
    }
    void report() {
        const auto nested=cpu.begin_call(0x4205094B,5);
        CandidateNativeOpaqueFpCall joint(nested,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(nested,cpu);
        c.effects.report_42051423(entry,joint.context().entry_fp);
        joint.complete();
    }
public:
    PowerReportSource(const CandidateNativeCallBoundary& entered,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& flags,RuntimePowerReportNativeComponents& c)
        :call(entered),cpu(cpu),fp(fp),flags(flags),c(c) {
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp) unsupported("power reporter entry ESP differs from its issued CALL");
    }
    void run(U pc) { for(;;) {
        FC_RUNTIME_POWER_REPORT_TRACE(pc,cpu,fp,flags);
        switch(pc) {
        case 0x42050910: cpu.push_word(g(R::Ebp));pc=0x42050911;break;
        case 0x42050911: set(R::Ebp,g(R::Esp));pc=0x42050913;break;
        case 0x42050913: set(R::Esp,arithmetic(g(R::Esp),0xFFFFFFE0u,true));pc=0x42050916;break;
        case 0x42050916: store(g(R::Ebp)-0x20u,g(R::Eax));pc=0x42050919;break;
        case 0x42050919: set(R::Eax,load(g(R::Ebp)+0x18u,4));pc=0x4205091C;break;
        case 0x4205091C: store(g(R::Ebp)-0x10u,g(R::Eax));pc=0x4205091F;break;
        case 0x4205091F: set(R::Eax,load(g(R::Ebp)+0x1Cu,4));pc=0x42050922;break;
        case 0x42050922: store(g(R::Ebp)-0x0Cu,g(R::Eax));pc=0x42050925;break;
        case 0x42050925: pc=0x42050930;break;
        case 0x42050927: cpu.push_word(g(R::Ebp));pc=0x42050928;break;
        case 0x42050928: set(R::Ebp,g(R::Esp));pc=0x4205092A;break;
        case 0x4205092A: set(R::Esp,arithmetic(g(R::Esp),0xFFFFFFE0u,true));pc=0x4205092D;break;
        case 0x4205092D: store(g(R::Ebp)-0x20u,g(R::Eax));pc=0x42050930;break;
        case 0x42050930: instruction(pc,Op::Fstp64,g(R::Ebp)-8u,0,8);pc=0x42050933;break;
        case 0x42050933: store(g(R::Ebp)-0x1Cu,g(R::Ecx));pc=0x42050936;break;
        case 0x42050936: set(R::Eax,load(g(R::Ebp)+0x10u,4));pc=0x42050939;break;
        case 0x42050939: set(R::Ecx,load(g(R::Ebp)+0x14u,4));pc=0x4205093C;break;
        case 0x4205093C: store(g(R::Ebp)-0x18u,g(R::Eax));pc=0x4205093F;break;
        case 0x4205093F: store(g(R::Ebp)-0x14u,g(R::Ecx));pc=0x42050942;break;
        case 0x42050942: set(R::Eax,g(R::Ebp)+8u);pc=0x42050945;break;
        case 0x42050945: set(R::Ecx,g(R::Ebp)-0x20u);pc=0x42050948;break;
        case 0x42050948: cpu.push_word(g(R::Eax));pc=0x42050949;break;
        case 0x42050949: cpu.push_word(g(R::Ecx));pc=0x4205094A;break;
        case 0x4205094A: cpu.push_word(g(R::Edx));pc=0x4205094B;break;
        case 0x4205094B: report();pc=0x42050950;break;
        case 0x42050950: set(R::Esp,arithmetic(g(R::Esp),12u,true));pc=0x42050953;break;
        case 0x42050953: instruction(pc,Op::Fld64,g(R::Ebp)-8u,8,0);pc=0x42050956;break;
        case 0x42050956: (void)arithmetic(load(g(R::Ebp)+8u,2),0x027Fu,false,16);pc=0x4205095C;break;
        case 0x4205095C: pc=(flags.read(ZF)&ZF)?0x42050961u:0x4205095Eu;break;
        case 0x4205095E: instruction(pc,Op::Fldcw,g(R::Ebp)+8u,2,0);pc=0x42050961;break;
        case 0x42050961: set(R::Esp,g(R::Ebp));set(R::Ebp,cpu.pop_word());pc=0x42050962;break;
        case 0x42050962: cpu.return_from_closed(call.return_eip,0);return;
        default: unsupported("power reporter reached an unselected continuation");
        }
    }}
};
} // namespace
void report_runtime_power_42050910_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerReportNativeComponents& c) { PowerReportSource(call,cpu,fp,flags,c).run(0x42050910); }
void report_runtime_power_42050927_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerReportNativeComponents& c) { PowerReportSource(call,cpu,fp,flags,c).run(0x42050927); }
} // namespace fc
