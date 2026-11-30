#include "fc/runtime_math_error_code_map_native.hpp"
#include <bit>

#ifndef FC_RUNTIME_MATH_ERROR_CODE_MAP_TRACE
#define FC_RUNTIME_MATH_ERROR_CODE_MAP_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}
class ErrorCodeMapSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;

    void set(R destination,U value) { cpu.define_register(destination,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("error-code map requires an exact checked DWORD");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    U status(U result) {
        return (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
    }
    U arithmetic(U left,U right,U result,bool addition) {
        const bool carry=addition?W(left)+right>0xFFFFFFFFULL:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&0x80000000u)!=0):
            (((left^right)&(left^result)&0x80000000u)!=0);
        return status(result)|(carry?CF:0)|(overflow?OF:0)|((left^right^result)&AF);
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void push_literal(U value) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        cpu.push_word_with_captured_esp(saved_sp.read(),value);
    }
public:
    ErrorCodeMapSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("error-code map entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x42026FFDu;
        for(;;) {
            FC_RUNTIME_MATH_ERROR_CODE_MAP_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x42026FFDu: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                cpu.reg(R::Edi)=saved_edi;pc=0x42026FFFu;break;
            }
            case 0x42026FFFu: { // push ebp
                push_register(R::Ebp);pc=0x42027000u;break;
            }
            case 0x42027000u: { // mov ebp, esp
                const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
                cpu.reg(R::Ebp)=saved_sp;pc=0x42027002u;break;
            }
            case 0x42027002u: { // mov ecx, dword ptr [ebp + 8]
                const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
                set(R::Ecx,word(saved_bp.read()+8u,true));pc=0x42027005u;break;
            }
            case 0x42027005u: { // xor eax, eax
                set(R::Eax,0);conditions.apply({All&~AF,PF|ZF,AF});pc=0x42027007u;break;
            }
            case 0x42027007u: { // cmp ecx, dword ptr [eax*8 + 0x42165198]
                const CandidateNativeDeferredWord saved_left(cpu.reg(R::Ecx)),saved_index(cpu.reg(R::Eax));
                const U left=saved_left.read(),address=saved_index.read()*8u+0x42165198u;
                const U right=word(address,false);
                conditions.apply({All,arithmetic(left,right,left-right,false),0});pc=0x4202700Eu;break;
            }
            case 0x4202700Eu: { // je 0x42027037
                pc=(conditions.read(ZF)&ZF)!=0?0x42027037u:0x42027010u;break;
            }
            case 0x42027010u: { // inc eax; CF is preserved without acquisition
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U left=saved_eax.read(),result=left+1u;
                set(R::Eax,result);conditions.apply({All&~CF,arithmetic(left,1,result,true)&~CF,0});
                pc=0x42027011u;break;
            }
            case 0x42027011u: { // cmp eax, 0x2d
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U left=saved_eax.read();
                conditions.apply({All,arithmetic(left,45,left-45u,false),0});pc=0x42027014u;break;
            }
            case 0x42027014u: { // jb 0x42027007
                pc=(conditions.read(CF)&CF)!=0?0x42027007u:0x42027016u;break;
            }
            case 0x42027016u: { // lea eax, [ecx - 0x13]
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                set(R::Eax,saved_ecx.read()-0x13u);pc=0x42027019u;break;
            }
            case 0x42027019u: { // cmp eax, 0x11
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U left=saved_eax.read();
                conditions.apply({All,arithmetic(left,0x11,left-0x11u,false),0});pc=0x4202701Cu;break;
            }
            case 0x4202701Cu: { // ja 0x42027023
                pc=(conditions.read(CF|ZF)&(CF|ZF))==0?0x42027023u:0x4202701Eu;break;
            }
            case 0x4202701Eu: { // push 0xd
                push_literal(13);pc=0x42027020u;break;
            }
            case 0x42027020u: { // pop eax
                set(R::Eax,cpu.pop_word());pc=0x42027021u;break;
            }
            case 0x42027021u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42027022u;break;
            }
            case 0x42027022u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42027023u: { // lea eax, [ecx - 0xbc]
                const CandidateNativeDeferredWord saved_ecx(cpu.reg(R::Ecx));
                set(R::Eax,saved_ecx.read()-0xBCu);pc=0x42027029u;break;
            }
            case 0x42027029u: { // push 0xe
                push_literal(14);pc=0x4202702Bu;break;
            }
            case 0x4202702Bu: { // pop ecx
                set(R::Ecx,cpu.pop_word());pc=0x4202702Cu;break;
            }
            case 0x4202702Cu: { // cmp ecx, eax
                const CandidateNativeDeferredWord saved_left(cpu.reg(R::Ecx)),saved_right(cpu.reg(R::Eax));
                const U left=saved_left.read(),right=saved_right.read();
                conditions.apply({All,arithmetic(left,right,left-right,false),0});pc=0x4202702Eu;break;
            }
            case 0x4202702Eu: { // sbb eax, eax
                const U borrow=conditions.read(CF)&CF;
                set(R::Eax,0u-borrow);conditions.apply({All,borrow?(CF|PF|AF|SF):(PF|ZF),0});
                pc=0x42027030u;break;
            }
            case 0x42027030u: { // and eax, ecx
                const CandidateNativeDeferredWord saved_left(cpu.reg(R::Eax)),saved_right(cpu.reg(R::Ecx));
                const U right=saved_right.read(),result=saved_left.read_masked(right)&right;
                set(R::Eax,result);conditions.apply({All&~AF,status(result),AF});pc=0x42027032u;break;
            }
            case 0x42027032u: { // add eax, 8
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                const U left=saved_eax.read(),result=left+8u;
                set(R::Eax,result);conditions.apply({All,arithmetic(left,8,result,true),0});pc=0x42027035u;break;
            }
            case 0x42027035u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42027036u;break;
            }
            case 0x42027036u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42027037u: { // mov eax, dword ptr [eax*8 + 0x4216519c]
                const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
                set(R::Eax,word(saved_eax.read()*8u+0x4216519Cu,false));pc=0x4202703Eu;break;
            }
            case 0x4202703Eu: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4202703Fu;break;
            }
            case 0x4202703Fu: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default: unsupported("error-code map PC outside selected own body");
            }
        }
    }
};
} // namespace
void map_runtime_math_error_code_42026ffd_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions) {
    ErrorCodeMapSource(call,cpu,fp,conditions).run();
}
} // namespace fc
