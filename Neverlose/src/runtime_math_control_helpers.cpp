#include "fc/runtime_math_control_helpers.hpp"
#include <algorithm>
#include <bit>

#ifndef FC_RUNTIME_MATH_CONTROL_TRACE
#define FC_RUNTIME_MATH_CONTROL_TRACE(va,cpu,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using B=CandidateNativeFpBytes;using EnvOp=CandidateNativeEnvFpOpcode;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class MathControlSource {
    const CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;
    CandidateNativeConditionState& flags;
    // Integer-only entries have neither state nor components in their context.
    CandidateNativeFpState* fp=nullptr;RuntimeMathControlNativeComponents* components=nullptr;
    U g(R reg){return cpu.reg(reg).read();}
    void set(R reg,U value){cpu.define_register(reg,value);}
    void copy(R destination,R source){cpu.reg(destination)=cpu.reg(source);}
    static U mask(U width){return width==32?0xFFFFFFFFu:(U(1)<<width)-1u;}
    U part(R reg,U width){return cpu.reg(reg).read_masked(mask(width))&mask(width);}
    void put(R reg,U value,U width){cpu.reg(reg).write_masked(mask(width),value&mask(width));}
    U load(U token,U width,bool stack){const auto bytes=stack?cpu.read_stack_bytes(token,width):cpu.storage().read_bytes(token,width);
        if(bytes.size()!=width)unsupported("math control helper source operand is short");
        U value=0;for(U n=0;n<width;++n)value|=U(bytes[n])<<(8*n);return value;}
    void store(U token,U value,U width,bool stack){std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<width;++n)bytes[n]=std::uint8_t(value>>(8*n));
        if(stack)cpu.write_stack_bytes(token,{bytes.data(),width});else cpu.storage().write_bytes(token,{bytes.data(),width});}
    void logical(U value,U width){value&=mask(width);flags.apply({All&~AF,(value==0?ZF:0)|((value&(U(1)<<(width-1)))?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void arithmetic(U left,U right,U result,bool addition,U width){const U m=mask(width),sign=U(1)<<(width-1);left&=m;right&=m;result&=m;
        const bool carry=addition?W(left)+right>m:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((left^right^result)&AF)|((std::popcount(result&255u)%2==0)?PF:0);
        flags.apply({All,value,0});}
    void and_to(R reg,U right,U width){right&=mask(width);const U value=cpu.reg(reg).read_masked(right)&right;
        put(reg,value,width);logical(value,width);}
    void or_to(R reg,U right,U width){right&=mask(width);const U value=(cpu.reg(reg).read_masked((~right)&mask(width))|right)&mask(width);
        put(reg,value,width);logical(value,width);}
    void shift(R reg,U count,bool left){const U old=cpu.reg(reg).read_masked(left?0xFFFFFFFFu>>(count-1):0xFFFFFFFFu<<(count-1));
        const U value=left?old<<count:old>>count;set(reg,value);
        const U unknown=AF|(count==1?0u:OF);
        const bool overflow=count==1&&(left?((old^value)&0x80000000u)!=0:(old&0x80000000u)!=0);
        flags.apply({All&~unknown,((old>>(left?32u-count:count-1))&1u)|(overflow?OF:0)|(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),unknown});}
    bool signed_ge(){const U value=flags.read(SF|OF);return bool(value&SF)==bool(value&OF);}
    RuntimeMathControlNativeComponents& parts(){if(!components)unsupported("integer math control entry reached an FP-only source row");return *components;}
    CandidateNativeFpState& fp_state(){if(!fp)unsupported("integer math control entry reached an FP-only source row");return *fp;}
    void repeat_stores(){if(parts().abi_profile!=RuntimeMathControlNativeAbiProfile::FlatWin32DfClear)
            unsupported("math control REP requires warranted flat ES stack alias and DF-clear ABI");
        while(g(R::Ecx)!=0){const U count=g(R::Ecx),destination=g(R::Edi),value=g(R::Eax);
            // ES:EDI uses checked stack aliases only under the explicit profile.
            // A failing element retains its completed byte prefix and does not
            // advance either register. STOS/REP leave arithmetic flags alone.
            store(destination,value,4,true);set(R::Edi,destination+4u);set(R::Ecx,count-1u);}}
    void environment_instruction(U site,bool loading,U token){auto& c=parts();
        CandidateNativeEnvFpInstruction request{};request.opcode=loading?EnvOp::FldenvProtected32:EnvOp::FnstenvProtected32;
        request.layout=CandidateNativeEnvFpLayout::Protected32Operand32;request.profile=c.environment_profile;request.evidence_instruction=site;
        if(request.profile!=CandidateNativeEnvFpProfile::MaskedCoherentSupplied)
            unsupported("math control environment source profile is unsupported or unwarranted");
        if(loading){const auto bytes=cpu.read_stack_bytes(token,28);
            if(bytes.size()!=28)unsupported("math control FLDENV source image is short");
            CandidateNativeX87Environment28 image{};std::copy_n(bytes.begin(),28,image.begin());request.captured_load=image;
        }else{if(!c.fnstenv_420443d6)unsupported("math control FNSTENV has no genuine supplied save observation");
            request.captured_save=*c.fnstenv_420443d6;}
        auto& state=fp_state();auto prepared=prepare_native_environment_fp_instruction(state,flags,request,c.environment);
        if(prepared.completion()!=CandidateNativeFpCompletion::Advanced||prepared.delivery())
            unsupported("math control environment completion differs from the selected source profile");
        const auto output=prepared.captured_output();
        if(loading){if(prepared.writeback()!=CandidateNativeFpWriteback::None||
                prepared.result_destination()!=CandidateNativeFpResultDestination::None||output)
                unsupported("math control FLDENV produced an unrelated external result");
        }else{if(prepared.writeback()!=CandidateNativeFpWriteback::Produced||
                prepared.result_destination()!=CandidateNativeFpResultDestination::MemoryOperand||!output)
                unsupported("math control FNSTENV omitted its required store plan");
            U at=0;while(at<28){if(output->byte_writes[at]==0){++at;continue;}
                const U first=at;while(at<28&&output->byte_writes[at]==0xFFu)++at;
                if(first==at)unsupported("math control FNSTENV returned a partial-bit store mask");
                cpu.write_stack_bytes(token+first,{output->bytes.data()+first,at-first});
                (void)prepared.completion();}
        }
        commit_native_environment_fp_instruction(state,flags,prepared);
        // A coherent loaded pending cause is not delivered by a synthetic WAIT.
    }
    void stmxcsr_instruction(U site,U token){auto& c=parts();auto& state=fp_state();
        CandidateNativeFpInstruction request{};request.opcode=CandidateNativeFpOpcode::Stmxcsr;
        request.origin.evidence_instruction=site;request.origin.memory_token=token;
        auto prepared=state.prepare_instruction(request,c.stmxcsr,flags);
        if(prepared.completion()!=CandidateNativeFpCompletion::Advanced||prepared.writeback()!=CandidateNativeFpWriteback::Produced||
            prepared.result_destination()!=CandidateNativeFpResultDestination::MemoryOperand)
            unsupported("math control STMXCSR effect differs from a single memory store");
        const B output=prepared.result_bytes();if(output.size!=4)unsupported("math control STMXCSR output is not four bytes");
        cpu.write_stack_bytes(token,{output.bytes.data(),4});state.commit_instruction(prepared,flags);
    }
    void validate_entry(){(void)cpu.primitive_context(call);if(g(R::Esp)!=call.entry_esp)
            unsupported("math control helper entry ESP differs from its issued CALL");}
public:
    MathControlSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags)
        :call(issued),cpu(cpu),flags(flags){validate_entry();}
    MathControlSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathControlNativeComponents& c)
        :call(issued),cpu(cpu),flags(flags),fp(&fp),components(&c){validate_entry();}
    void run(U pc){for(;;){FC_RUNTIME_MATH_CONTROL_TRACE(pc,cpu,flags);switch(pc){
        case 0x42043495u: { // call 0x420443c2
            {const auto issued=cpu.begin_call(pc,5);query_runtime_math_control_420443c2_ordinary(issued,cpu,fp_state(),flags,parts());}pc=0x4204349Au;break;
        }
        case 0x4204349Au: { // push eax
            cpu.push_word(g(R::Eax));pc=0x4204349Bu;break;
        }
        case 0x4204349Bu: { // call 0x420444d7
            {const auto issued=cpu.begin_call(pc,5);match_runtime_rounding_fields_420444d7_ordinary(issued,cpu,flags);}pc=0x420434A0u;break;
        }
        case 0x420434A0u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420434A1u;break;
        }
        case 0x420434A1u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x420443C2u: { // mov edi, edi
            (void)0;pc=0x420443C4u;break;
        }
        case 0x420443C4u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x420443C5u;break;
        }
        case 0x420443C5u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x420443C7u;break;
        }
        case 0x420443C7u: { // sub esp, 0x20
            {const U left=g(R::Esp),right=0x20u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x420443CAu;break;
        }
        case 0x420443CAu: { // push esi
            cpu.push_word(g(R::Esi));pc=0x420443CBu;break;
        }
        case 0x420443CBu: { // push edi
            cpu.push_word(g(R::Edi));pc=0x420443CCu;break;
        }
        case 0x420443CCu: { // push 7
            cpu.push_word(0x7u);pc=0x420443CEu;break;
        }
        case 0x420443CEu: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420443CFu;break;
        }
        case 0x420443CFu: { // xor eax, eax
            set(R::Eax,0u);logical(0u,32u);pc=0x420443D1u;break;
        }
        case 0x420443D1u: { // lea edi, [ebp - 0x20]
            set(R::Edi,g(R::Ebp)+0xFFFFFFE0u);pc=0x420443D4u;break;
        }
        case 0x420443D4u: { // rep stosd dword ptr es:[edi], eax
            repeat_stores();pc=0x420443D6u;break;
        }
        case 0x420443D6u: { // fnstenv [ebp - 0x20]
            environment_instruction(pc,false,g(R::Ebp)+0xFFFFFFE0u);pc=0x420443D9u;break;
        }
        case 0x420443D9u: { // fldenv [ebp - 0x20]
            environment_instruction(pc,true,g(R::Ebp)+0xFFFFFFE0u);pc=0x420443DCu;break;
        }
        case 0x420443DCu: { // mov eax, dword ptr [ebp - 0x20]
            set(R::Eax,load(g(R::Ebp)+0xFFFFFFE0u,4u,true));pc=0x420443DFu;break;
        }
        case 0x420443DFu: { // and eax, 0x1f3f
            and_to(R::Eax,0x1F3Fu,32u);pc=0x420443E4u;break;
        }
        case 0x420443E4u: { // push eax
            cpu.push_word(g(R::Eax));pc=0x420443E5u;break;
        }
        case 0x420443E5u: { // call 0x420444f9
            {const auto issued=cpu.begin_call(pc,5);translate_runtime_x87_control_420444f9_ordinary(issued,cpu,flags);}pc=0x420443EAu;break;
        }
        case 0x420443EAu: { // cmp dword ptr [0x42523914], 1
            {const U left=load(0u+0x42523914u,4u,false),right=0x1u;arithmetic(left,right,left-right,false,32u);}pc=0x420443F1u;break;
        }
        case 0x420443F1u: { // mov esi, eax
            copy(R::Esi,R::Eax);pc=0x420443F3u;break;
        }
        case 0x420443F3u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420443F4u;break;
        }
        case 0x420443F4u: { // jge 0x420443fa
            pc=signed_ge()?0x420443FAu:0x420443F6u;break;
        }
        case 0x420443F6u: { // xor ecx, ecx
            set(R::Ecx,0u);logical(0u,32u);pc=0x420443F8u;break;
        }
        case 0x420443F8u: { // jmp 0x42044407
            pc=0x42044407u;break;
        }
        case 0x420443FAu: { // stmxcsr dword ptr [ebp - 4]
            stmxcsr_instruction(pc,g(R::Ebp)+0xFFFFFFFCu);pc=0x420443FEu;break;
        }
        case 0x420443FEu: { // mov ecx, dword ptr [ebp - 4]
            set(R::Ecx,load(g(R::Ebp)+0xFFFFFFFCu,4u,true));pc=0x42044401u;break;
        }
        case 0x42044401u: { // and ecx, 0xffc0
            and_to(R::Ecx,0xFFC0u,32u);pc=0x42044407u;break;
        }
        case 0x42044407u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x42044408u;break;
        }
        case 0x42044408u: { // call 0x420445a6
            {const auto issued=cpu.begin_call(pc,5);translate_runtime_sse_control_420445a6_ordinary(issued,cpu,flags);}pc=0x4204440Du;break;
        }
        case 0x4204440Du: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x4204440Eu;break;
        }
        case 0x4204440Eu: { // mov edx, eax
            copy(R::Edx,R::Eax);pc=0x42044410u;break;
        }
        case 0x42044410u: { // mov ecx, eax
            copy(R::Ecx,R::Eax);pc=0x42044412u;break;
        }
        case 0x42044412u: { // and edx, 0x3f
            and_to(R::Edx,0x3Fu,32u);pc=0x42044415u;break;
        }
        case 0x42044415u: { // and ecx, 0xffffff00
            and_to(R::Ecx,0xFFFFFF00u,32u);pc=0x4204441Bu;break;
        }
        case 0x4204441Bu: { // shl edx, 2
            shift(R::Edx,2u,true);pc=0x4204441Eu;break;
        }
        case 0x4204441Eu: { // or edx, ecx
            or_to(R::Edx,g(R::Ecx),32u);pc=0x42044420u;break;
        }
        case 0x42044420u: { // mov ecx, esi
            copy(R::Ecx,R::Esi);pc=0x42044422u;break;
        }
        case 0x42044422u: { // shl edx, 6
            shift(R::Edx,6u,true);pc=0x42044425u;break;
        }
        case 0x42044425u: { // and ecx, 0x3f
            and_to(R::Ecx,0x3Fu,32u);pc=0x42044428u;break;
        }
        case 0x42044428u: { // or edx, ecx
            or_to(R::Edx,g(R::Ecx),32u);pc=0x4204442Au;break;
        }
        case 0x4204442Au: { // mov ecx, esi
            copy(R::Ecx,R::Esi);pc=0x4204442Cu;break;
        }
        case 0x4204442Cu: { // shl edx, 2
            shift(R::Edx,2u,true);pc=0x4204442Fu;break;
        }
        case 0x4204442Fu: { // and ecx, 0x300
            and_to(R::Ecx,0x300u,32u);pc=0x42044435u;break;
        }
        case 0x42044435u: { // or edx, ecx
            or_to(R::Edx,g(R::Ecx),32u);pc=0x42044437u;break;
        }
        case 0x42044437u: { // shl edx, 0xe
            shift(R::Edx,14u,true);pc=0x4204443Au;break;
        }
        case 0x4204443Au: { // or eax, edx
            or_to(R::Eax,g(R::Edx),32u);pc=0x4204443Cu;break;
        }
        case 0x4204443Cu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x4204443Du;break;
        }
        case 0x4204443Du: { // or eax, esi
            or_to(R::Eax,g(R::Esi),32u);pc=0x4204443Fu;break;
        }
        case 0x4204443Fu: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x42044440u;break;
        }
        case 0x42044440u: { // leave
            copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x42044441u;break;
        }
        case 0x42044441u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x420444D7u: { // mov edi, edi
            (void)0;pc=0x420444D9u;break;
        }
        case 0x420444D9u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x420444DAu;break;
        }
        case 0x420444DAu: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x420444DCu;break;
        }
        case 0x420444DCu: { // mov ecx, dword ptr [ebp + 8]
            set(R::Ecx,load(g(R::Ebp)+0x8u,4u,true));pc=0x420444DFu;break;
        }
        case 0x420444DFu: { // mov edx, 0x300
            set(R::Edx,0x300u);pc=0x420444E4u;break;
        }
        case 0x420444E4u: { // mov eax, ecx
            copy(R::Eax,R::Ecx);pc=0x420444E6u;break;
        }
        case 0x420444E6u: { // shr ecx, 0x16
            shift(R::Ecx,22u,false);pc=0x420444E9u;break;
        }
        case 0x420444E9u: { // shr eax, 0xe
            shift(R::Eax,14u,false);pc=0x420444ECu;break;
        }
        case 0x420444ECu: { // and ecx, edx
            and_to(R::Ecx,g(R::Edx),32u);pc=0x420444EEu;break;
        }
        case 0x420444EEu: { // and eax, edx
            and_to(R::Eax,g(R::Edx),32u);pc=0x420444F0u;break;
        }
        case 0x420444F0u: { // cmp eax, ecx
            {const U left=g(R::Eax),right=g(R::Ecx);arithmetic(left,right,left-right,false,32u);}pc=0x420444F2u;break;
        }
        case 0x420444F2u: { // je 0x420444f7
            pc=(flags.read(ZF)&ZF)!=0?0x420444F7u:0x420444F4u;break;
        }
        case 0x420444F4u: { // or eax, 0xffffffff
            or_to(R::Eax,0xFFFFFFFFu,32u);pc=0x420444F7u;break;
        }
        case 0x420444F7u: { // pop ebp
            set(R::Ebp,cpu.pop_word());pc=0x420444F8u;break;
        }
        case 0x420444F8u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x420444F9u: { // mov edi, edi
            (void)0;pc=0x420444FBu;break;
        }
        case 0x420444FBu: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x420444FCu;break;
        }
        case 0x420444FCu: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x420444FEu;break;
        }
        case 0x420444FEu: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420444FFu;break;
        }
        case 0x420444FFu: { // push ebx
            cpu.push_word(g(R::Ebx));pc=0x42044500u;break;
        }
        case 0x42044500u: { // push esi
            cpu.push_word(g(R::Esi));pc=0x42044501u;break;
        }
        case 0x42044501u: { // push edi
            cpu.push_word(g(R::Edi));pc=0x42044502u;break;
        }
        case 0x42044502u: { // mov edi, dword ptr [ebp + 8]
            set(R::Edi,load(g(R::Ebp)+0x8u,4u,true));pc=0x42044505u;break;
        }
        case 0x42044505u: { // mov edx, 0x1000
            set(R::Edx,0x1000u);pc=0x4204450Au;break;
        }
        case 0x4204450Au: { // movzx eax, di
            set(R::Eax,part(R::Edi,16u));pc=0x4204450Du;break;
        }
        case 0x4204450Du: { // mov ebx, eax
            copy(R::Ebx,R::Eax);pc=0x4204450Fu;break;
        }
        case 0x4204450Fu: { // mov dword ptr [ebp - 4], edx
            store(g(R::Ebp)+0xFFFFFFFCu,g(R::Edx),4u,true);pc=0x42044512u;break;
        }
        case 0x42044512u: { // and ebx, edx
            and_to(R::Ebx,g(R::Edx),32u);pc=0x42044514u;break;
        }
        case 0x42044514u: { // mov ecx, eax
            copy(R::Ecx,R::Eax);pc=0x42044516u;break;
        }
        case 0x42044516u: { // shl ebx, 2
            shift(R::Ebx,2u,true);pc=0x42044519u;break;
        }
        case 0x42044519u: { // mov edx, 0x200
            set(R::Edx,0x200u);pc=0x4204451Eu;break;
        }
        case 0x4204451Eu: { // push 0
            cpu.push_word(0x0u);pc=0x42044520u;break;
        }
        case 0x42044520u: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x42044521u;break;
        }
        case 0x42044521u: { // and ecx, 0x300
            and_to(R::Ecx,0x300u,32u);pc=0x42044527u;break;
        }
        case 0x42044527u: { // je 0x42044532
            pc=(flags.read(ZF)&ZF)!=0?0x42044532u:0x42044529u;break;
        }
        case 0x42044529u: { // cmp ecx, edx
            {const U left=g(R::Ecx),right=g(R::Edx);arithmetic(left,right,left-right,false,32u);}pc=0x4204452Bu;break;
        }
        case 0x4204452Bu: { // je 0x42044539
            pc=(flags.read(ZF)&ZF)!=0?0x42044539u:0x4204452Du;break;
        }
        case 0x4204452Du: { // mov dword ptr [ebp - 4], esi
            store(g(R::Ebp)+0xFFFFFFFCu,g(R::Esi),4u,true);pc=0x42044530u;break;
        }
        case 0x42044530u: { // jmp 0x42044539
            pc=0x42044539u;break;
        }
        case 0x42044532u: { // mov dword ptr [ebp - 4], 0x2000
            store(g(R::Ebp)+0xFFFFFFFCu,0x2000u,4u,true);pc=0x42044539u;break;
        }
        case 0x42044539u: { // mov ecx, 0xc00
            set(R::Ecx,0xC00u);pc=0x4204453Eu;break;
        }
        case 0x4204453Eu: { // and eax, ecx
            and_to(R::Eax,g(R::Ecx),32u);pc=0x42044540u;break;
        }
        case 0x42044540u: { // je 0x42044564
            pc=(flags.read(ZF)&ZF)!=0?0x42044564u:0x42044542u;break;
        }
        case 0x42044542u: { // cmp eax, 0x400
            {const U left=g(R::Eax),right=0x400u;arithmetic(left,right,left-right,false,32u);}pc=0x42044547u;break;
        }
        case 0x42044547u: { // je 0x4204455f
            pc=(flags.read(ZF)&ZF)!=0?0x4204455Fu:0x42044549u;break;
        }
        case 0x42044549u: { // cmp eax, 0x800
            {const U left=g(R::Eax),right=0x800u;arithmetic(left,right,left-right,false,32u);}pc=0x4204454Eu;break;
        }
        case 0x4204454Eu: { // je 0x4204455b
            pc=(flags.read(ZF)&ZF)!=0?0x4204455Bu:0x42044550u;break;
        }
        case 0x42044550u: { // cmp eax, ecx
            {const U left=g(R::Eax),right=g(R::Ecx);arithmetic(left,right,left-right,false,32u);}pc=0x42044552u;break;
        }
        case 0x42044552u: { // jne 0x42044564
            pc=(flags.read(ZF)&ZF)==0?0x42044564u:0x42044554u;break;
        }
        case 0x42044554u: { // mov esi, 0x300
            set(R::Esi,0x300u);pc=0x42044559u;break;
        }
        case 0x42044559u: { // jmp 0x42044564
            pc=0x42044564u;break;
        }
        case 0x4204455Bu: { // mov esi, edx
            copy(R::Esi,R::Edx);pc=0x4204455Du;break;
        }
        case 0x4204455Du: { // jmp 0x42044564
            pc=0x42044564u;break;
        }
        case 0x4204455Fu: { // mov esi, 0x100
            set(R::Esi,0x100u);pc=0x42044564u;break;
        }
        case 0x42044564u: { // mov edx, edi
            copy(R::Edx,R::Edi);pc=0x42044566u;break;
        }
        case 0x42044566u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x42044568u;break;
        }
        case 0x42044568u: { // and eax, 0x10
            and_to(R::Eax,0x10u,32u);pc=0x4204456Bu;break;
        }
        case 0x4204456Bu: { // shr edx, 2
            shift(R::Edx,2u,false);pc=0x4204456Eu;break;
        }
        case 0x4204456Eu: { // and edx, 8
            and_to(R::Edx,0x8u,32u);pc=0x42044571u;break;
        }
        case 0x42044571u: { // mov ecx, edi
            copy(R::Ecx,R::Edi);pc=0x42044573u;break;
        }
        case 0x42044573u: { // or edx, eax
            or_to(R::Edx,g(R::Eax),32u);pc=0x42044575u;break;
        }
        case 0x42044575u: { // and ecx, 2
            and_to(R::Ecx,0x2u,32u);pc=0x42044578u;break;
        }
        case 0x42044578u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x4204457Au;break;
        }
        case 0x4204457Au: { // shr edx, 2
            shift(R::Edx,2u,false);pc=0x4204457Du;break;
        }
        case 0x4204457Du: { // and eax, 8
            and_to(R::Eax,0x8u,32u);pc=0x42044580u;break;
        }
        case 0x42044580u: { // shl ecx, 3
            shift(R::Ecx,3u,true);pc=0x42044583u;break;
        }
        case 0x42044583u: { // or edx, eax
            or_to(R::Edx,g(R::Eax),32u);pc=0x42044585u;break;
        }
        case 0x42044585u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x42044587u;break;
        }
        case 0x42044587u: { // and eax, 4
            and_to(R::Eax,0x4u,32u);pc=0x4204458Au;break;
        }
        case 0x4204458Au: { // shr edx, 1
            shift(R::Edx,1u,false);pc=0x4204458Cu;break;
        }
        case 0x4204458Cu: { // or eax, ecx
            or_to(R::Eax,g(R::Ecx),32u);pc=0x4204458Eu;break;
        }
        case 0x4204458Eu: { // and edi, 1
            and_to(R::Edi,0x1u,32u);pc=0x42044591u;break;
        }
        case 0x42044591u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x42044593u;break;
        }
        case 0x42044593u: { // shl edi, 4
            shift(R::Edi,4u,true);pc=0x42044596u;break;
        }
        case 0x42044596u: { // or eax, edx
            or_to(R::Eax,g(R::Edx),32u);pc=0x42044598u;break;
        }
        case 0x42044598u: { // or eax, edi
            or_to(R::Eax,g(R::Edi),32u);pc=0x4204459Au;break;
        }
        case 0x4204459Au: { // or eax, ebx
            or_to(R::Eax,g(R::Ebx),32u);pc=0x4204459Cu;break;
        }
        case 0x4204459Cu: { // or eax, dword ptr [ebp - 4]
            {const CandidateNativeDeferredWord left(cpu.reg(R::Eax));const U token=g(R::Ebp)+0xFFFFFFFCu;
            const U right=load(token,4u,true),value=left.read_masked(~right)|right;
            set(R::Eax,value);logical(value,32u);}pc=0x4204459Fu;break;
        }
        case 0x4204459Fu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x420445A0u;break;
        }
        case 0x420445A0u: { // or eax, esi
            or_to(R::Eax,g(R::Esi),32u);pc=0x420445A2u;break;
        }
        case 0x420445A2u: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x420445A3u;break;
        }
        case 0x420445A3u: { // pop ebx
            set(R::Ebx,cpu.pop_word());pc=0x420445A4u;break;
        }
        case 0x420445A4u: { // leave
            copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x420445A5u;break;
        }
        case 0x420445A5u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x420445A6u: { // mov edi, edi
            (void)0;pc=0x420445A8u;break;
        }
        case 0x420445A8u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x420445A9u;break;
        }
        case 0x420445A9u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x420445ABu;break;
        }
        case 0x420445ABu: { // push ebx
            cpu.push_word(g(R::Ebx));pc=0x420445ACu;break;
        }
        case 0x420445ACu: { // push esi
            cpu.push_word(g(R::Esi));pc=0x420445ADu;break;
        }
        case 0x420445ADu: { // mov edx, 0x8040
            set(R::Edx,0x8040u);pc=0x420445B2u;break;
        }
        case 0x420445B2u: { // xor esi, esi
            set(R::Esi,0u);logical(0u,32u);pc=0x420445B4u;break;
        }
        case 0x420445B4u: { // push edi
            cpu.push_word(g(R::Edi));pc=0x420445B5u;break;
        }
        case 0x420445B5u: { // mov edi, dword ptr [ebp + 8]
            set(R::Edi,load(g(R::Ebp)+0x8u,4u,true));pc=0x420445B8u;break;
        }
        case 0x420445B8u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x420445BAu;break;
        }
        case 0x420445BAu: { // and eax, edx
            and_to(R::Eax,g(R::Edx),32u);pc=0x420445BCu;break;
        }
        case 0x420445BCu: { // lea ecx, [edx - 0x40]
            set(R::Ecx,g(R::Edx)+0xFFFFFFC0u);pc=0x420445BFu;break;
        }
        case 0x420445BFu: { // cmp ax, cx
            {const U left=part(R::Eax,16u),right=part(R::Ecx,16u);arithmetic(left,right,left-right,false,16u);}pc=0x420445C2u;break;
        }
        case 0x420445C2u: { // jne 0x420445cb
            pc=(flags.read(ZF)&ZF)==0?0x420445CBu:0x420445C4u;break;
        }
        case 0x420445C4u: { // mov ebx, 0xc00
            set(R::Ebx,0xC00u);pc=0x420445C9u;break;
        }
        case 0x420445C9u: { // jmp 0x420445e4
            pc=0x420445E4u;break;
        }
        case 0x420445CBu: { // cmp ax, 0x40
            {const U left=part(R::Eax,16u),right=0x40u;arithmetic(left,right,left-right,false,16u);}pc=0x420445CFu;break;
        }
        case 0x420445CFu: { // jne 0x420445d8
            pc=(flags.read(ZF)&ZF)==0?0x420445D8u:0x420445D1u;break;
        }
        case 0x420445D1u: { // mov ebx, 0x800
            set(R::Ebx,0x800u);pc=0x420445D6u;break;
        }
        case 0x420445D6u: { // jmp 0x420445e4
            pc=0x420445E4u;break;
        }
        case 0x420445D8u: { // mov ebx, 0x400
            set(R::Ebx,0x400u);pc=0x420445DDu;break;
        }
        case 0x420445DDu: { // cmp ax, dx
            {const U left=part(R::Eax,16u),right=part(R::Edx,16u);arithmetic(left,right,left-right,false,16u);}pc=0x420445E0u;break;
        }
        case 0x420445E0u: { // je 0x420445e4
            pc=(flags.read(ZF)&ZF)!=0?0x420445E4u:0x420445E2u;break;
        }
        case 0x420445E2u: { // mov ebx, esi
            copy(R::Ebx,R::Esi);pc=0x420445E4u;break;
        }
        case 0x420445E4u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x420445E6u;break;
        }
        case 0x420445E6u: { // mov ecx, 0x6000
            set(R::Ecx,0x6000u);pc=0x420445EBu;break;
        }
        case 0x420445EBu: { // and eax, ecx
            and_to(R::Eax,g(R::Ecx),32u);pc=0x420445EDu;break;
        }
        case 0x420445EDu: { // je 0x42044614
            pc=(flags.read(ZF)&ZF)!=0?0x42044614u:0x420445EFu;break;
        }
        case 0x420445EFu: { // cmp eax, 0x2000
            {const U left=g(R::Eax),right=0x2000u;arithmetic(left,right,left-right,false,32u);}pc=0x420445F4u;break;
        }
        case 0x420445F4u: { // je 0x4204460f
            pc=(flags.read(ZF)&ZF)!=0?0x4204460Fu:0x420445F6u;break;
        }
        case 0x420445F6u: { // cmp eax, 0x4000
            {const U left=g(R::Eax),right=0x4000u;arithmetic(left,right,left-right,false,32u);}pc=0x420445FBu;break;
        }
        case 0x420445FBu: { // je 0x42044608
            pc=(flags.read(ZF)&ZF)!=0?0x42044608u:0x420445FDu;break;
        }
        case 0x420445FDu: { // cmp eax, ecx
            {const U left=g(R::Eax),right=g(R::Ecx);arithmetic(left,right,left-right,false,32u);}pc=0x420445FFu;break;
        }
        case 0x420445FFu: { // jne 0x42044614
            pc=(flags.read(ZF)&ZF)==0?0x42044614u:0x42044601u;break;
        }
        case 0x42044601u: { // mov esi, 0x300
            set(R::Esi,0x300u);pc=0x42044606u;break;
        }
        case 0x42044606u: { // jmp 0x42044614
            pc=0x42044614u;break;
        }
        case 0x42044608u: { // mov esi, 0x200
            set(R::Esi,0x200u);pc=0x4204460Du;break;
        }
        case 0x4204460Du: { // jmp 0x42044614
            pc=0x42044614u;break;
        }
        case 0x4204460Fu: { // mov esi, 0x100
            set(R::Esi,0x100u);pc=0x42044614u;break;
        }
        case 0x42044614u: { // mov edx, edi
            copy(R::Edx,R::Edi);pc=0x42044616u;break;
        }
        case 0x42044616u: { // mov ecx, 0x400
            set(R::Ecx,0x400u);pc=0x4204461Bu;break;
        }
        case 0x4204461Bu: { // shr edx, 2
            shift(R::Edx,2u,false);pc=0x4204461Eu;break;
        }
        case 0x4204461Eu: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x42044620u;break;
        }
        case 0x42044620u: { // and eax, 0x800
            and_to(R::Eax,0x800u,32u);pc=0x42044625u;break;
        }
        case 0x42044625u: { // and edx, ecx
            and_to(R::Edx,g(R::Ecx),32u);pc=0x42044627u;break;
        }
        case 0x42044627u: { // or edx, eax
            or_to(R::Edx,g(R::Eax),32u);pc=0x42044629u;break;
        }
        case 0x42044629u: { // mov eax, edi
            copy(R::Eax,R::Edi);pc=0x4204462Bu;break;
        }
        case 0x4204462Bu: { // and eax, ecx
            and_to(R::Eax,g(R::Ecx),32u);pc=0x4204462Du;break;
        }
        case 0x4204462Du: { // shr edx, 2
            shift(R::Edx,2u,false);pc=0x42044630u;break;
        }
        case 0x42044630u: { // or eax, edx
            or_to(R::Eax,g(R::Edx),32u);pc=0x42044632u;break;
        }
        case 0x42044632u: { // mov ecx, edi
            copy(R::Ecx,R::Edi);pc=0x42044634u;break;
        }
        case 0x42044634u: { // shr eax, 2
            shift(R::Eax,2u,false);pc=0x42044637u;break;
        }
        case 0x42044637u: { // and ecx, 0x200
            and_to(R::Ecx,0x200u,32u);pc=0x4204463Du;break;
        }
        case 0x4204463Du: { // or eax, ecx
            or_to(R::Eax,g(R::Ecx),32u);pc=0x4204463Fu;break;
        }
        case 0x4204463Fu: { // and edi, 0x180
            and_to(R::Edi,0x180u,32u);pc=0x42044645u;break;
        }
        case 0x42044645u: { // shr eax, 3
            shift(R::Eax,3u,false);pc=0x42044648u;break;
        }
        case 0x42044648u: { // or eax, edi
            or_to(R::Eax,g(R::Edi),32u);pc=0x4204464Au;break;
        }
        case 0x4204464Au: { // shr eax, 3
            shift(R::Eax,3u,false);pc=0x4204464Du;break;
        }
        case 0x4204464Du: { // or eax, ebx
            or_to(R::Eax,g(R::Ebx),32u);pc=0x4204464Fu;break;
        }
        case 0x4204464Fu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x42044650u;break;
        }
        case 0x42044650u: { // or eax, esi
            or_to(R::Eax,g(R::Esi),32u);pc=0x42044652u;break;
        }
        case 0x42044652u: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x42044653u;break;
        }
        case 0x42044653u: { // pop ebx
            set(R::Ebx,cpu.pop_word());pc=0x42044654u;break;
        }
        case 0x42044654u: { // pop ebp
            set(R::Ebp,cpu.pop_word());pc=0x42044655u;break;
        }
        case 0x42044655u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        default:unsupported("math control helper reached an unselected source row");
    }}}
};
} // namespace
void translate_runtime_x87_control_420444f9_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){MathControlSource(call,cpu,flags).run(0x420444F9);}
void translate_runtime_sse_control_420445a6_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){MathControlSource(call,cpu,flags).run(0x420445A6);}
void match_runtime_rounding_fields_420444d7_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeConditionState& flags){MathControlSource(call,cpu,flags).run(0x420444D7);}
void query_runtime_math_control_420443c2_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathControlNativeComponents& c){MathControlSource(call,cpu,fp,flags,c).run(0x420443C2);}
void query_runtime_rounding_mode_42043495_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathControlNativeComponents& c){MathControlSource(call,cpu,fp,flags,c).run(0x42043495);}
} // namespace fc
