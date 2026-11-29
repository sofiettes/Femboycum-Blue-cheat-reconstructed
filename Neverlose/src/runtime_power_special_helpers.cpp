#include "fc/runtime_power_special_helpers.hpp"
#include <array>
#include <bit>
#include <algorithm>

#ifndef FC_RUNTIME_POWER_SPECIAL_TRACE
#define FC_RUNTIME_POWER_SPECIAL_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
using Op = CandidateNativeFpOpcode;
using B = CandidateNativeFpBytes;
constexpr U CF=1, PF=4, AF=0x10, ZF=0x40, SF=0x80, OF=0x800;
constexpr U All=CF|PF|AF|ZF|SF|OF;
[[noreturn]] void special_unsupported(const char* reason) {
    throw UnsupportedCandidateNativeAbiPath(reason);
}
class RejectingPowerMathReporters final : public CandidateNativeMathReporterEffects {
public:
    void report_420454d7(const CandidateNativeMathReporterContext&) override {
        special_unsupported("closed power helpers reached an unexpected math reporter");
    }
    void report_42027064(const CandidateNativeMathReporterContext&) override {
        special_unsupported("closed power helpers reached an unexpected math reporter");
    }
};

class PowerSpecialSource {
    const CandidateNativeCallBoundary call;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    RuntimePowerSpecialNativeComponents& components;
    RejectingPowerMathReporters reporters;

    U g(R reg) { return cpu.reg(reg).read(); }
    void set(R reg,U value) { cpu.define_register(reg,value); }
    void copy(R destination,R source) { cpu.reg(destination)=cpu.reg(source); }
    static U mask(U width) { return width==32?0xFFFFFFFFu:(U(1)<<width)-1u; }
    U part(R reg,U width,U shift=0) {
        return (cpu.reg(reg).read_masked(mask(width)<<shift)>>shift)&mask(width);
    }
    void put(R reg,U value,U width,U shift=0) {
        if(width==32)set(reg,value);
        else cpu.reg(reg).write_masked(mask(width)<<shift,(value&mask(width))<<shift);
    }
    B capture(U token,U width,bool stack) {
        const auto input=stack?cpu.read_stack_bytes(token,width):cpu.storage().read_bytes(token,width);
        if(input.size()!=width)special_unsupported("closed power helper memory operand is short");
        B result{};result.size=static_cast<std::uint8_t>(width);
        std::copy_n(input.begin(),width,result.bytes.begin());return result;
    }
    static U word(const B& value) {
        U result=0;
        for(U n=0;n<value.size&&n<4;++n)result|=U(value.bytes[n])<<(n*8);
        return result;
    }
    U load(U token,U width,bool stack) { return word(capture(token,width,stack)); }
    void logical(U value,U width) {
        value&=mask(width);
        flags.apply({All&~AF,(value==0?ZF:0)|((value&(U(1)<<(width-1)))?SF:0)|
            ((std::popcount(value&255u)%2==0)?PF:0),AF});
    }
    void arithmetic(U a,U b,U result,bool addition,U width=32,U written=All) {
        const U m=mask(width),sign=U(1)<<(width-1);
        a&=m;b&=m;result&=m;
        const bool carry=addition?W(a)+b>m:a<b;
        const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&255u)%2==0)?PF:0);
        flags.apply({written,value&written,0});
    }
    U masked(R reg,U relevant,U shift=0) {
        return relevant?(cpu.reg(reg).read_masked(relevant<<shift)>>shift)&relevant:0u;
    }
    void and_to(R reg,U right,U width,U shift=0) {
        right&=mask(width);const U value=masked(reg,right,shift)&right;
        put(reg,value,width,shift);logical(value,width);
    }
    void negate(R reg) {
        const U old=g(reg),value=0u-old;set(reg,value);arithmetic(0,old,value,false);
    }
    void sbb_self(R reg) {
        const U carry=flags.read(CF)&CF,value=0u-carry;
        set(reg,value);arithmetic(0,carry,value,false);
    }
    void increment(R reg) {
        const U old=g(reg),value=old+1u;set(reg,value);
        arithmetic(old,1,value,true,32,All&~CF);
    }
    void fp_instruction(U site,Op opcode,U st=0,U token=0,U input=0,U output=0,bool stack=false) {
        CandidateNativeFpInstruction request{};request.opcode=opcode;
        request.logical_st_index=static_cast<std::uint8_t>(st);
        if(opcode!=Op::FnstswAx)request.origin=components.origins.origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;
        if(input||output)request.origin.memory_token=token;
        else request.origin.memory_token.reset();
        if(input){request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;
            request.captured_operand=capture(token,input,stack);}
        auto prepared=fp.prepare_instruction(request,components.numeric,flags);
        const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced) {
            const auto result=prepared.result_bytes();
            if(prepared.result_destination()==CandidateNativeFpResultDestination::LowAx) {
                if(result.size!=2)special_unsupported("closed power helper expected a two-byte AX result");
                put(R::Eax,word(result),16);
            } else if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand) {
                if(result.size!=output||!output)special_unsupported("closed power helper FP store extent differs from source");
                if(stack)cpu.write_stack_bytes(token,{result.bytes.data(),result.size});
                else cpu.storage().write_bytes(token,{result.bytes.data(),result.size});
            } else special_unsupported("closed power helper received an unrelated FP result role");
        }
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            special_unsupported("closed power helper delivered an FP exception; native continuation is not modeled");
    }
    void child(U site,U target) {
        const auto issued=cpu.begin_call(site,5);
        if(target==0x420447EFu)
            classify_runtime_math_420447ef_ordinary(issued,cpu,fp,flags,components.numeric,reporters);
        else if(target==0x42051533u)
            round_runtime_math_42051533_ordinary(issued,cpu,fp,flags,components.numeric,reporters,components.round_origins);
        else if(target==0x42049F50u)
            classify_runtime_power_input_42049f50_ordinary(issued,cpu,fp,flags,components);
        else if(target==0x42050E46u)
            classify_runtime_power_exponent_42050e46_ordinary(issued,cpu,fp,flags,components);
        else special_unsupported("closed power helper reached an unknown source child");
    }
public:
    PowerSpecialSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& conditions,
        RuntimePowerSpecialNativeComponents& bindings)
        :call(issued),cpu(c),fp(f),flags(conditions),components(bindings) {
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)special_unsupported("closed power helper entry ESP differs from its issued CALL");
    }
    void run(U pc) {
        for(;;) {
            FC_RUNTIME_POWER_SPECIAL_TRACE(pc,cpu,fp,flags);
            switch(pc) {
            case 0x42049F50u: { // mov edi, edi
                (void)0;
                pc=0x42049F52u;
                break;
            }
            case 0x42049F52u: { // push ebp
                cpu.push_word(g(R::Ebp));
                pc=0x42049F53u;
                break;
            }
            case 0x42049F53u: { // mov ebp, esp
                copy(R::Ebp,R::Esp);
                pc=0x42049F55u;
                break;
            }
            case 0x42049F55u: { // mov cx, word ptr [ebp + 0xe]
                put(R::Ecx,load(g(R::Ebp)+0xEu,2u,true),16u,0u);
                pc=0x42049F59u;
                break;
            }
            case 0x42049F59u: { // mov edx, 0x7ff0
                set(R::Edx,0x7FF0u);
                pc=0x42049F5Eu;
                break;
            }
            case 0x42049F5Eu: { // mov ax, cx
                put(R::Eax,part(R::Ecx,16u,0u),16u,0u);
                pc=0x42049F61u;
                break;
            }
            case 0x42049F61u: { // and ax, dx
                and_to(R::Eax,part(R::Edx,16u,0u),16u,0u);
                pc=0x42049F64u;
                break;
            }
            case 0x42049F64u: { // cmp ax, dx
                {const U left=part(R::Eax,16u,0u),right=part(R::Edx,16u,0u);arithmetic(left,right,left-right,false,16u);}
                pc=0x42049F67u;
                break;
            }
            case 0x42049F67u: { // jne 0x42049f9c
                pc=(flags.read(ZF)&ZF)==0?0x42049F9Cu:0x42049F69u;
                break;
            }
            case 0x42049F69u: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42049F69u,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42049F6Cu;
                break;
            }
            case 0x42049F6Cu: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42049F6Du;
                break;
            }
            case 0x42049F6Du: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42049F6Eu;
                break;
            }
            case 0x42049F6Eu: { // fstp qword ptr [esp]
                fp_instruction(0x42049F6Eu,Op::Fstp64,0u,g(R::Esp),0u,8u,true);
                pc=0x42049F71u;
                break;
            }
            case 0x42049F71u: { // call 0x420447ef
                child(0x42049F71u,0x420447EFu);
                pc=0x42049F76u;
                break;
            }
            case 0x42049F76u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42049F77u;
                break;
            }
            case 0x42049F77u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42049F78u;
                break;
            }
            case 0x42049F78u: { // sub eax, 1
                {const U left=g(R::Eax),right=0x1u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32u);}
                pc=0x42049F7Bu;
                break;
            }
            case 0x42049F7Bu: { // je 0x42049f95
                pc=(flags.read(ZF)&ZF)!=0?0x42049F95u:0x42049F7Du;
                break;
            }
            case 0x42049F7Du: { // sub eax, 1
                {const U left=g(R::Eax),right=0x1u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32u);}
                pc=0x42049F80u;
                break;
            }
            case 0x42049F80u: { // je 0x42049f90
                pc=(flags.read(ZF)&ZF)!=0?0x42049F90u:0x42049F82u;
                break;
            }
            case 0x42049F82u: { // sub eax, 1
                {const U left=g(R::Eax),right=0x1u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32u);}
                pc=0x42049F85u;
                break;
            }
            case 0x42049F85u: { // je 0x42049f8c
                pc=(flags.read(ZF)&ZF)!=0?0x42049F8Cu:0x42049F87u;
                break;
            }
            case 0x42049F87u: { // xor eax, eax
                set(R::Eax,0u);
                logical(0u,32u);
                pc=0x42049F89u;
                break;
            }
            case 0x42049F89u: { // inc eax
                increment(R::Eax);
                pc=0x42049F8Au;
                break;
            }
            case 0x42049F8Au: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049F8Bu;
                break;
            }
            case 0x42049F8Bu: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42049F8Cu: { // push 2
                cpu.push_word(0x2u);
                pc=0x42049F8Eu;
                break;
            }
            case 0x42049F8Eu: { // jmp 0x42049f92
                pc=0x42049F92u;
                break;
            }
            case 0x42049F90u: { // push 4
                cpu.push_word(0x4u);
                pc=0x42049F92u;
                break;
            }
            case 0x42049F92u: { // pop eax
                set(R::Eax,cpu.pop_word());
                pc=0x42049F93u;
                break;
            }
            case 0x42049F93u: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049F94u;
                break;
            }
            case 0x42049F94u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42049F95u: { // mov eax, 0x200
                set(R::Eax,0x200u);
                pc=0x42049F9Au;
                break;
            }
            case 0x42049F9Au: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049F9Bu;
                break;
            }
            case 0x42049F9Bu: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42049F9Cu: { // movzx ecx, cx
                set(R::Ecx,part(R::Ecx,16u,0u));
                pc=0x42049F9Fu;
                break;
            }
            case 0x42049F9Fu: { // and ecx, 0x8000
                and_to(R::Ecx,0x8000u,32u,0u);
                pc=0x42049FA5u;
                break;
            }
            case 0x42049FA5u: { // test ax, ax
                logical(part(R::Eax,16u,0u),16u);
                pc=0x42049FA8u;
                break;
            }
            case 0x42049FA8u: { // jne 0x42049fc8
                pc=(flags.read(ZF)&ZF)==0?0x42049FC8u:0x42049FAAu;
                break;
            }
            case 0x42049FAAu: { // test dword ptr [ebp + 0xc], 0xfffff
                logical(load(g(R::Ebp)+0xCu,4u,true)&0xFFFFFu,32u);
                pc=0x42049FB1u;
                break;
            }
            case 0x42049FB1u: { // jne 0x42049fb9
                pc=(flags.read(ZF)&ZF)==0?0x42049FB9u:0x42049FB3u;
                break;
            }
            case 0x42049FB3u: { // cmp dword ptr [ebp + 8], 0
                {const U left=load(g(R::Ebp)+0x8u,4u,true),right=0x0u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42049FB7u;
                break;
            }
            case 0x42049FB7u: { // je 0x42049fc8
                pc=(flags.read(ZF)&ZF)!=0?0x42049FC8u:0x42049FB9u;
                break;
            }
            case 0x42049FB9u: { // neg ecx
                negate(R::Ecx);
                pc=0x42049FBBu;
                break;
            }
            case 0x42049FBBu: { // sbb ecx, ecx
                sbb_self(R::Ecx);
                pc=0x42049FBDu;
                break;
            }
            case 0x42049FBDu: { // and ecx, 0xffffff90
                and_to(R::Ecx,0xFFFFFF90u,32u,0u);
                pc=0x42049FC0u;
                break;
            }
            case 0x42049FC0u: { // lea eax, [ecx + 0x80]
                set(R::Eax,g(R::Ecx)+0x80u);
                pc=0x42049FC6u;
                break;
            }
            case 0x42049FC6u: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049FC7u;
                break;
            }
            case 0x42049FC7u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42049FC8u: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42049FC8u,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42049FCBu;
                break;
            }
            case 0x42049FCBu: { // fldz
                fp_instruction(0x42049FCBu,Op::Fldz,0u,0u,0u,0u,false);
                pc=0x42049FCDu;
                break;
            }
            case 0x42049FCDu: { // fucompp
                fp_instruction(0x42049FCDu,Op::Fucompp,0u,0u,0u,0u,false);
                pc=0x42049FCFu;
                break;
            }
            case 0x42049FCFu: { // fnstsw ax
                fp_instruction(0x42049FCFu,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42049FD1u;
                break;
            }
            case 0x42049FD1u: { // test ah, 0x44
                logical(masked(R::Eax,0x44u,8u),8u);
                pc=0x42049FD4u;
                break;
            }
            case 0x42049FD4u: { // jp 0x42049fe2
                pc=(flags.read(PF)&PF)!=0?0x42049FE2u:0x42049FD6u;
                break;
            }
            case 0x42049FD6u: { // neg ecx
                negate(R::Ecx);
                pc=0x42049FD8u;
                break;
            }
            case 0x42049FD8u: { // sbb ecx, ecx
                sbb_self(R::Ecx);
                pc=0x42049FDAu;
                break;
            }
            case 0x42049FDAu: { // and ecx, 0xffffffe0
                and_to(R::Ecx,0xFFFFFFE0u,32u,0u);
                pc=0x42049FDDu;
                break;
            }
            case 0x42049FDDu: { // lea eax, [ecx + 0x40]
                set(R::Eax,g(R::Ecx)+0x40u);
                pc=0x42049FE0u;
                break;
            }
            case 0x42049FE0u: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049FE1u;
                break;
            }
            case 0x42049FE1u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42049FE2u: { // neg ecx
                negate(R::Ecx);
                pc=0x42049FE4u;
                break;
            }
            case 0x42049FE4u: { // sbb ecx, ecx
                sbb_self(R::Ecx);
                pc=0x42049FE6u;
                break;
            }
            case 0x42049FE6u: { // and ecx, 0xffffff08
                and_to(R::Ecx,0xFFFFFF08u,32u,0u);
                pc=0x42049FECu;
                break;
            }
            case 0x42049FECu: { // lea eax, [ecx + 0x100]
                set(R::Eax,g(R::Ecx)+0x100u);
                pc=0x42049FF2u;
                break;
            }
            case 0x42049FF2u: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42049FF3u;
                break;
            }
            case 0x42049FF3u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42050E46u: { // mov edi, edi
                (void)0;
                pc=0x42050E48u;
                break;
            }
            case 0x42050E48u: { // push ebp
                cpu.push_word(g(R::Ebp));
                pc=0x42050E49u;
                break;
            }
            case 0x42050E49u: { // mov ebp, esp
                copy(R::Ebp,R::Esp);
                pc=0x42050E4Bu;
                break;
            }
            case 0x42050E4Bu: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E4Cu;
                break;
            }
            case 0x42050E4Cu: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E4Du;
                break;
            }
            case 0x42050E4Du: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42050E4Du,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42050E50u;
                break;
            }
            case 0x42050E50u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E51u;
                break;
            }
            case 0x42050E51u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E52u;
                break;
            }
            case 0x42050E52u: { // fstp qword ptr [esp]
                fp_instruction(0x42050E52u,Op::Fstp64,0u,g(R::Esp),0u,8u,true);
                pc=0x42050E55u;
                break;
            }
            case 0x42050E55u: { // call 0x42049f50
                child(0x42050E55u,0x42049F50u);
                pc=0x42050E5Au;
                break;
            }
            case 0x42050E5Au: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E5Bu;
                break;
            }
            case 0x42050E5Bu: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E5Cu;
                break;
            }
            case 0x42050E5Cu: { // test al, 0x90
                logical(masked(R::Eax,0x90u,0u),8u);
                pc=0x42050E5Eu;
                break;
            }
            case 0x42050E5Eu: { // jne 0x42050eaa
                pc=(flags.read(ZF)&ZF)==0?0x42050EAAu:0x42050E60u;
                break;
            }
            case 0x42050E60u: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42050E60u,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42050E63u;
                break;
            }
            case 0x42050E63u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E64u;
                break;
            }
            case 0x42050E64u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E65u;
                break;
            }
            case 0x42050E65u: { // fstp qword ptr [esp]
                fp_instruction(0x42050E65u,Op::Fstp64,0u,g(R::Esp),0u,8u,true);
                pc=0x42050E68u;
                break;
            }
            case 0x42050E68u: { // call 0x42051533
                child(0x42050E68u,0x42051533u);
                pc=0x42050E6Du;
                break;
            }
            case 0x42050E6Du: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42050E6Du,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42050E70u;
                break;
            }
            case 0x42050E70u: { // fucom st(1)
                fp_instruction(0x42050E70u,Op::FucomSt,1u,0u,0u,0u,false);
                pc=0x42050E72u;
                break;
            }
            case 0x42050E72u: { // fnstsw ax
                fp_instruction(0x42050E72u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050E74u;
                break;
            }
            case 0x42050E74u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E75u;
                break;
            }
            case 0x42050E75u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E76u;
                break;
            }
            case 0x42050E76u: { // fstp st(1)
                fp_instruction(0x42050E76u,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050E78u;
                break;
            }
            case 0x42050E78u: { // test ah, 0x44
                logical(masked(R::Eax,0x44u,8u),8u);
                pc=0x42050E7Bu;
                break;
            }
            case 0x42050E7Bu: { // jp 0x42050ea8
                pc=(flags.read(PF)&PF)!=0?0x42050EA8u:0x42050E7Du;
                break;
            }
            case 0x42050E7Du: { // fmul qword ptr [0x420fd0b0]
                fp_instruction(0x42050E7Du,Op::Fmul64,0u,0x420FD0B0u,8u,0u,false);
                pc=0x42050E83u;
                break;
            }
            case 0x42050E83u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E84u;
                break;
            }
            case 0x42050E84u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050E85u;
                break;
            }
            case 0x42050E85u: { // fst qword ptr [ebp - 8]
                fp_instruction(0x42050E85u,Op::Fst64,0u,g(R::Ebp)+0xFFFFFFF8u,0u,8u,true);
                pc=0x42050E88u;
                break;
            }
            case 0x42050E88u: { // fstp qword ptr [esp]
                fp_instruction(0x42050E88u,Op::Fstp64,0u,g(R::Esp),0u,8u,true);
                pc=0x42050E8Bu;
                break;
            }
            case 0x42050E8Bu: { // call 0x42051533
                child(0x42050E8Bu,0x42051533u);
                pc=0x42050E90u;
                break;
            }
            case 0x42050E90u: { // fld qword ptr [ebp - 8]
                fp_instruction(0x42050E90u,Op::Fld64,0u,g(R::Ebp)+0xFFFFFFF8u,8u,0u,true);
                pc=0x42050E93u;
                break;
            }
            case 0x42050E93u: { // fucompp
                fp_instruction(0x42050E93u,Op::Fucompp,0u,0u,0u,0u,false);
                pc=0x42050E95u;
                break;
            }
            case 0x42050E95u: { // fnstsw ax
                fp_instruction(0x42050E95u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050E97u;
                break;
            }
            case 0x42050E97u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E98u;
                break;
            }
            case 0x42050E98u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050E99u;
                break;
            }
            case 0x42050E99u: { // test ah, 0x44
                logical(masked(R::Eax,0x44u,8u),8u);
                pc=0x42050E9Cu;
                break;
            }
            case 0x42050E9Cu: { // jp 0x42050ea3
                pc=(flags.read(PF)&PF)!=0?0x42050EA3u:0x42050E9Eu;
                break;
            }
            case 0x42050E9Eu: { // push 2
                cpu.push_word(0x2u);
                pc=0x42050EA0u;
                break;
            }
            case 0x42050EA0u: { // pop eax
                set(R::Eax,cpu.pop_word());
                pc=0x42050EA1u;
                break;
            }
            case 0x42050EA1u: { // leave
                copy(R::Esp,R::Ebp);
                set(R::Ebp,cpu.pop_word());
                pc=0x42050EA2u;
                break;
            }
            case 0x42050EA2u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42050EA3u: { // xor eax, eax
                set(R::Eax,0u);
                logical(0u,32u);
                pc=0x42050EA5u;
                break;
            }
            case 0x42050EA5u: { // inc eax
                increment(R::Eax);
                pc=0x42050EA6u;
                break;
            }
            case 0x42050EA6u: { // leave
                copy(R::Esp,R::Ebp);
                set(R::Ebp,cpu.pop_word());
                pc=0x42050EA7u;
                break;
            }
            case 0x42050EA7u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42050EA8u: { // fstp st(0)
                fp_instruction(0x42050EA8u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050EAAu;
                break;
            }
            case 0x42050EAAu: { // xor eax, eax
                set(R::Eax,0u);
                logical(0u,32u);
                pc=0x42050EACu;
                break;
            }
            case 0x42050EACu: { // leave
                copy(R::Esp,R::Ebp);
                set(R::Ebp,cpu.pop_word());
                pc=0x42050EADu;
                break;
            }
            case 0x42050EADu: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            case 0x42050EAEu: { // mov edi, edi
                (void)0;
                pc=0x42050EB0u;
                break;
            }
            case 0x42050EB0u: { // push ebp
                cpu.push_word(g(R::Ebp));
                pc=0x42050EB1u;
                break;
            }
            case 0x42050EB1u: { // mov ebp, esp
                copy(R::Ebp,R::Esp);
                pc=0x42050EB3u;
                break;
            }
            case 0x42050EB3u: { // fld qword ptr [ebp + 8]
                fp_instruction(0x42050EB3u,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);
                pc=0x42050EB6u;
                break;
            }
            case 0x42050EB6u: { // mov ecx, 0x7ff00000
                set(R::Ecx,0x7FF00000u);
                pc=0x42050EBBu;
                break;
            }
            case 0x42050EBBu: { // fabs
                fp_instruction(0x42050EBBu,Op::Fabs,0u,0u,0u,0u,false);
                pc=0x42050EBDu;
                break;
            }
            case 0x42050EBDu: { // mov eax, 0xfff00000
                set(R::Eax,0xFFF00000u);
                pc=0x42050EC2u;
                break;
            }
            case 0x42050EC2u: { // cmp dword ptr [ebp + 0x14], ecx
                {const U left=load(g(R::Ebp)+0x14u,4u,true),right=g(R::Ecx);arithmetic(left,right,left-right,false,32u);}
                pc=0x42050EC5u;
                break;
            }
            case 0x42050EC5u: { // jne 0x42050f02
                pc=(flags.read(ZF)&ZF)==0?0x42050F02u:0x42050EC7u;
                break;
            }
            case 0x42050EC7u: { // cmp dword ptr [ebp + 0x10], 0
                {const U left=load(g(R::Ebp)+0x10u,4u,true),right=0x0u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050ECBu;
                break;
            }
            case 0x42050ECBu: { // jne 0x42050f42
                pc=(flags.read(ZF)&ZF)==0?0x42050F42u:0x42050ECDu;
                break;
            }
            case 0x42050ECDu: { // fld1
                fp_instruction(0x42050ECDu,Op::Fld1,0u,0u,0u,0u,false);
                pc=0x42050ECFu;
                break;
            }
            case 0x42050ECFu: { // fcom st(1)
                fp_instruction(0x42050ECFu,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050ED1u;
                break;
            }
            case 0x42050ED1u: { // fnstsw ax
                fp_instruction(0x42050ED1u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050ED3u;
                break;
            }
            case 0x42050ED3u: { // test ah, 5
                logical(masked(R::Eax,0x5u,8u),8u);
                pc=0x42050ED6u;
                break;
            }
            case 0x42050ED6u: { // jp 0x42050ee7
                pc=(flags.read(PF)&PF)!=0?0x42050EE7u:0x42050ED8u;
                break;
            }
            case 0x42050ED8u: { // fstp st(1)
                fp_instruction(0x42050ED8u,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050EDAu;
                break;
            }
            case 0x42050EDAu: { // fstp st(0)
                fp_instruction(0x42050EDAu,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050EDCu;
                break;
            }
            case 0x42050EDCu: { // fld qword ptr [0x42166050]
                fp_instruction(0x42050EDCu,Op::Fld64,0u,0x42166050u,8u,0u,false);
                pc=0x42050EE2u;
                break;
            }
            case 0x42050EE2u: { // jmp 0x42050fd0
                pc=0x42050FD0u;
                break;
            }
            case 0x42050EE7u: { // fcom st(1)
                fp_instruction(0x42050EE7u,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050EE9u;
                break;
            }
            case 0x42050EE9u: { // fnstsw ax
                fp_instruction(0x42050EE9u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050EEBu;
                break;
            }
            case 0x42050EEBu: { // fstp st(1)
                fp_instruction(0x42050EEBu,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050EEDu;
                break;
            }
            case 0x42050EEDu: { // test ah, 0x41
                logical(masked(R::Eax,0x41u,8u),8u);
                pc=0x42050EF0u;
                break;
            }
            case 0x42050EF0u: { // mov eax, dword ptr [ebp + 0x18]
                set(R::Eax,load(g(R::Ebp)+0x18u,4u,true));
                pc=0x42050EF3u;
                break;
            }
            case 0x42050EF3u: { // jne 0x42050fd3
                pc=(flags.read(ZF)&ZF)==0?0x42050FD3u:0x42050EF9u;
                break;
            }
            case 0x42050EF9u: { // fstp st(0)
                fp_instruction(0x42050EF9u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050EFBu;
                break;
            }
            case 0x42050EFBu: { // fldz
                fp_instruction(0x42050EFBu,Op::Fldz,0u,0u,0u,0u,false);
                pc=0x42050EFDu;
                break;
            }
            case 0x42050EFDu: { // jmp 0x42050fd3
                pc=0x42050FD3u;
                break;
            }
            case 0x42050F02u: { // cmp dword ptr [ebp + 0x14], eax
                {const U left=load(g(R::Ebp)+0x14u,4u,true),right=g(R::Eax);arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F05u;
                break;
            }
            case 0x42050F05u: { // jne 0x42050f42
                pc=(flags.read(ZF)&ZF)==0?0x42050F42u:0x42050F07u;
                break;
            }
            case 0x42050F07u: { // cmp dword ptr [ebp + 0x10], 0
                {const U left=load(g(R::Ebp)+0x10u,4u,true),right=0x0u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F0Bu;
                break;
            }
            case 0x42050F0Bu: { // jne 0x42050f42
                pc=(flags.read(ZF)&ZF)==0?0x42050F42u:0x42050F0Du;
                break;
            }
            case 0x42050F0Du: { // fld1
                fp_instruction(0x42050F0Du,Op::Fld1,0u,0u,0u,0u,false);
                pc=0x42050F0Fu;
                break;
            }
            case 0x42050F0Fu: { // fcom st(1)
                fp_instruction(0x42050F0Fu,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050F11u;
                break;
            }
            case 0x42050F11u: { // fnstsw ax
                fp_instruction(0x42050F11u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050F13u;
                break;
            }
            case 0x42050F13u: { // test ah, 5
                logical(masked(R::Eax,0x5u,8u),8u);
                pc=0x42050F16u;
                break;
            }
            case 0x42050F16u: { // jp 0x42050f23
                pc=(flags.read(PF)&PF)!=0?0x42050F23u:0x42050F18u;
                break;
            }
            case 0x42050F18u: { // fstp st(1)
                fp_instruction(0x42050F18u,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050F1Au;
                break;
            }
            case 0x42050F1Au: { // fstp st(0)
                fp_instruction(0x42050F1Au,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050F1Cu;
                break;
            }
            case 0x42050F1Cu: { // fldz
                fp_instruction(0x42050F1Cu,Op::Fldz,0u,0u,0u,0u,false);
                pc=0x42050F1Eu;
                break;
            }
            case 0x42050F1Eu: { // jmp 0x42050fd0
                pc=0x42050FD0u;
                break;
            }
            case 0x42050F23u: { // fcom st(1)
                fp_instruction(0x42050F23u,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050F25u;
                break;
            }
            case 0x42050F25u: { // fnstsw ax
                fp_instruction(0x42050F25u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050F27u;
                break;
            }
            case 0x42050F27u: { // fstp st(1)
                fp_instruction(0x42050F27u,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050F29u;
                break;
            }
            case 0x42050F29u: { // test ah, 0x41
                logical(masked(R::Eax,0x41u,8u),8u);
                pc=0x42050F2Cu;
                break;
            }
            case 0x42050F2Cu: { // mov eax, dword ptr [ebp + 0x18]
                set(R::Eax,load(g(R::Ebp)+0x18u,4u,true));
                pc=0x42050F2Fu;
                break;
            }
            case 0x42050F2Fu: { // jne 0x42050fd3
                pc=(flags.read(ZF)&ZF)==0?0x42050FD3u:0x42050F35u;
                break;
            }
            case 0x42050F35u: { // fstp st(0)
                fp_instruction(0x42050F35u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050F37u;
                break;
            }
            case 0x42050F37u: { // fld qword ptr [0x42166050]
                fp_instruction(0x42050F37u,Op::Fld64,0u,0x42166050u,8u,0u,false);
                pc=0x42050F3Du;
                break;
            }
            case 0x42050F3Du: { // jmp 0x42050fd3
                pc=0x42050FD3u;
                break;
            }
            case 0x42050F42u: { // fstp st(0)
                fp_instruction(0x42050F42u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050F44u;
                break;
            }
            case 0x42050F44u: { // cmp dword ptr [ebp + 0xc], ecx
                {const U left=load(g(R::Ebp)+0xCu,4u,true),right=g(R::Ecx);arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F47u;
                break;
            }
            case 0x42050F47u: { // jne 0x42050f77
                pc=(flags.read(ZF)&ZF)==0?0x42050F77u:0x42050F49u;
                break;
            }
            case 0x42050F49u: { // cmp dword ptr [ebp + 8], 0
                {const U left=load(g(R::Ebp)+0x8u,4u,true),right=0x0u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F4Du;
                break;
            }
            case 0x42050F4Du: { // jne 0x42050fd5
                pc=(flags.read(ZF)&ZF)==0?0x42050FD5u:0x42050F53u;
                break;
            }
            case 0x42050F53u: { // fldz
                fp_instruction(0x42050F53u,Op::Fldz,0u,0u,0u,0u,false);
                pc=0x42050F55u;
                break;
            }
            case 0x42050F55u: { // fld qword ptr [ebp + 0x10]
                fp_instruction(0x42050F55u,Op::Fld64,0u,g(R::Ebp)+0x10u,8u,0u,true);
                pc=0x42050F58u;
                break;
            }
            case 0x42050F58u: { // fcom st(1)
                fp_instruction(0x42050F58u,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050F5Au;
                break;
            }
            case 0x42050F5Au: { // fnstsw ax
                fp_instruction(0x42050F5Au,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050F5Cu;
                break;
            }
            case 0x42050F5Cu: { // test ah, 0x41
                logical(masked(R::Eax,0x41u,8u),8u);
                pc=0x42050F5Fu;
                break;
            }
            case 0x42050F5Fu: { // je 0x42050ed8
                pc=(flags.read(ZF)&ZF)!=0?0x42050ED8u:0x42050F65u;
                break;
            }
            case 0x42050F65u: { // fcomp st(1)
                fp_instruction(0x42050F65u,Op::FcompSt,1u,0u,0u,0u,false);
                pc=0x42050F67u;
                break;
            }
            case 0x42050F67u: { // fnstsw ax
                fp_instruction(0x42050F67u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050F69u;
                break;
            }
            case 0x42050F69u: { // test ah, 5
                logical(masked(R::Eax,0x5u,8u),8u);
                pc=0x42050F6Cu;
                break;
            }
            case 0x42050F6Cu: { // mov eax, dword ptr [ebp + 0x18]
                set(R::Eax,load(g(R::Ebp)+0x18u,4u,true));
                pc=0x42050F6Fu;
                break;
            }
            case 0x42050F6Fu: { // jnp 0x42050fd3
                pc=(flags.read(PF)&PF)==0?0x42050FD3u:0x42050F71u;
                break;
            }
            case 0x42050F71u: { // fstp st(0)
                fp_instruction(0x42050F71u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050F73u;
                break;
            }
            case 0x42050F73u: { // fld1
                fp_instruction(0x42050F73u,Op::Fld1,0u,0u,0u,0u,false);
                pc=0x42050F75u;
                break;
            }
            case 0x42050F75u: { // jmp 0x42050fd3
                pc=0x42050FD3u;
                break;
            }
            case 0x42050F77u: { // cmp dword ptr [ebp + 0xc], eax
                {const U left=load(g(R::Ebp)+0xCu,4u,true),right=g(R::Eax);arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F7Au;
                break;
            }
            case 0x42050F7Au: { // jne 0x42050fd5
                pc=(flags.read(ZF)&ZF)==0?0x42050FD5u:0x42050F7Cu;
                break;
            }
            case 0x42050F7Cu: { // cmp dword ptr [ebp + 8], 0
                {const U left=load(g(R::Ebp)+0x8u,4u,true),right=0x0u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050F80u;
                break;
            }
            case 0x42050F80u: { // jne 0x42050fd5
                pc=(flags.read(ZF)&ZF)==0?0x42050FD5u:0x42050F82u;
                break;
            }
            case 0x42050F82u: { // fld qword ptr [ebp + 0x10]
                fp_instruction(0x42050F82u,Op::Fld64,0u,g(R::Ebp)+0x10u,8u,0u,true);
                pc=0x42050F85u;
                break;
            }
            case 0x42050F85u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050F86u;
                break;
            }
            case 0x42050F86u: { // push ecx
                cpu.push_word(g(R::Ecx));
                pc=0x42050F87u;
                break;
            }
            case 0x42050F87u: { // fstp qword ptr [esp]
                fp_instruction(0x42050F87u,Op::Fstp64,0u,g(R::Esp),0u,8u,true);
                pc=0x42050F8Au;
                break;
            }
            case 0x42050F8Au: { // call 0x42050e46
                child(0x42050F8Au,0x42050E46u);
                pc=0x42050F8Fu;
                break;
            }
            case 0x42050F8Fu: { // fldz
                fp_instruction(0x42050F8Fu,Op::Fldz,0u,0u,0u,0u,false);
                pc=0x42050F91u;
                break;
            }
            case 0x42050F91u: { // fld qword ptr [ebp + 0x10]
                fp_instruction(0x42050F91u,Op::Fld64,0u,g(R::Ebp)+0x10u,8u,0u,true);
                pc=0x42050F94u;
                break;
            }
            case 0x42050F94u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050F95u;
                break;
            }
            case 0x42050F95u: { // pop ecx
                set(R::Ecx,cpu.pop_word());
                pc=0x42050F96u;
                break;
            }
            case 0x42050F96u: { // fcom st(1)
                fp_instruction(0x42050F96u,Op::FcomSt,1u,0u,0u,0u,false);
                pc=0x42050F98u;
                break;
            }
            case 0x42050F98u: { // mov ecx, eax
                copy(R::Ecx,R::Eax);
                pc=0x42050F9Au;
                break;
            }
            case 0x42050F9Au: { // fnstsw ax
                fp_instruction(0x42050F9Au,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050F9Cu;
                break;
            }
            case 0x42050F9Cu: { // test ah, 0x41
                logical(masked(R::Eax,0x41u,8u),8u);
                pc=0x42050F9Fu;
                break;
            }
            case 0x42050F9Fu: { // jne 0x42050fb4
                pc=(flags.read(ZF)&ZF)==0?0x42050FB4u:0x42050FA1u;
                break;
            }
            case 0x42050FA1u: { // fstp st(1)
                fp_instruction(0x42050FA1u,Op::FstpSt,1u,0u,0u,0u,false);
                pc=0x42050FA3u;
                break;
            }
            case 0x42050FA3u: { // fstp st(0)
                fp_instruction(0x42050FA3u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050FA5u;
                break;
            }
            case 0x42050FA5u: { // fld qword ptr [0x42166050]
                fp_instruction(0x42050FA5u,Op::Fld64,0u,0x42166050u,8u,0u,false);
                pc=0x42050FABu;
                break;
            }
            case 0x42050FABu: { // cmp ecx, 1
                {const U left=g(R::Ecx),right=0x1u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050FAEu;
                break;
            }
            case 0x42050FAEu: { // jne 0x42050fd0
                pc=(flags.read(ZF)&ZF)==0?0x42050FD0u:0x42050FB0u;
                break;
            }
            case 0x42050FB0u: { // fchs
                fp_instruction(0x42050FB0u,Op::Fchs,0u,0u,0u,0u,false);
                pc=0x42050FB2u;
                break;
            }
            case 0x42050FB2u: { // jmp 0x42050fd0
                pc=0x42050FD0u;
                break;
            }
            case 0x42050FB4u: { // fcomp st(1)
                fp_instruction(0x42050FB4u,Op::FcompSt,1u,0u,0u,0u,false);
                pc=0x42050FB6u;
                break;
            }
            case 0x42050FB6u: { // fnstsw ax
                fp_instruction(0x42050FB6u,Op::FnstswAx,0u,0u,0u,0u,false);
                pc=0x42050FB8u;
                break;
            }
            case 0x42050FB8u: { // test ah, 5
                logical(masked(R::Eax,0x5u,8u),8u);
                pc=0x42050FBBu;
                break;
            }
            case 0x42050FBBu: { // jp 0x42050fcc
                pc=(flags.read(PF)&PF)!=0?0x42050FCCu:0x42050FBDu;
                break;
            }
            case 0x42050FBDu: { // cmp ecx, 1
                {const U left=g(R::Ecx),right=0x1u;arithmetic(left,right,left-right,false,32u);}
                pc=0x42050FC0u;
                break;
            }
            case 0x42050FC0u: { // jne 0x42050fd0
                pc=(flags.read(ZF)&ZF)==0?0x42050FD0u:0x42050FC2u;
                break;
            }
            case 0x42050FC2u: { // fstp st(0)
                fp_instruction(0x42050FC2u,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050FC4u;
                break;
            }
            case 0x42050FC4u: { // fld qword ptr [0x42166060]
                fp_instruction(0x42050FC4u,Op::Fld64,0u,0x42166060u,8u,0u,false);
                pc=0x42050FCAu;
                break;
            }
            case 0x42050FCAu: { // jmp 0x42050fd0
                pc=0x42050FD0u;
                break;
            }
            case 0x42050FCCu: { // fstp st(0)
                fp_instruction(0x42050FCCu,Op::FstpSt,0u,0u,0u,0u,false);
                pc=0x42050FCEu;
                break;
            }
            case 0x42050FCEu: { // fld1
                fp_instruction(0x42050FCEu,Op::Fld1,0u,0u,0u,0u,false);
                pc=0x42050FD0u;
                break;
            }
            case 0x42050FD0u: { // mov eax, dword ptr [ebp + 0x18]
                set(R::Eax,load(g(R::Ebp)+0x18u,4u,true));
                pc=0x42050FD3u;
                break;
            }
            case 0x42050FD3u: { // fstp qword ptr [eax]
                fp_instruction(0x42050FD3u,Op::Fstp64,0u,g(R::Eax),0u,8u,false);
                pc=0x42050FD5u;
                break;
            }
            case 0x42050FD5u: { // xor eax, eax
                set(R::Eax,0u);
                logical(0u,32u);
                pc=0x42050FD7u;
                break;
            }
            case 0x42050FD7u: { // pop ebp
                set(R::Ebp,cpu.pop_word());
                pc=0x42050FD8u;
                break;
            }
            case 0x42050FD8u: { // ret
                cpu.return_from_closed(call.return_eip,0);
                return;
            }
            default:special_unsupported("closed power helper reached an unsupported instruction");
            }
        }
    }
};
} // namespace

void classify_runtime_power_input_42049f50_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerSpecialNativeComponents& components) {
    PowerSpecialSource(call,cpu,fp,flags,components).run(0x42049F50u);
}
void classify_runtime_power_exponent_42050e46_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerSpecialNativeComponents& components) {
    PowerSpecialSource(call,cpu,fp,flags,components).run(0x42050E46u);
}
void evaluate_runtime_power_special_42050eae_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    RuntimePowerSpecialNativeComponents& components) {
    PowerSpecialSource(call,cpu,fp,flags,components).run(0x42050EAEu);
}
} // namespace fc
