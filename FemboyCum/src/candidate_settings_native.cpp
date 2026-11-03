#include "fc/candidate_settings_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <bit>
#include <cstring>

#ifndef FC_SETTINGS_SOURCE_TRACE
#define FC_SETTINGS_SOURCE_TRACE(va) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using O=CandidateNativeFpOpcode;using Field=CandidateNativeFpField;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
CandidateNativeFpBytes encoded(W value,U n){
    if(n>8)unsupported("Settings integer output too wide");
    CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(n);
    for(U i=0;i<n;++i)out.bytes[i]=static_cast<std::uint8_t>(value>>(i*8u));
    return out;
}
W decoded(CandidateNativeFpBytes value){
    if(value.size>8)unsupported("Settings integer input too wide");
    W out{};for(U i=0;i<value.size;++i)out|=W(value.bytes[i])<<(i*8u);return out;
}
std::span<const std::uint8_t> view(const CandidateNativeFpBytes& b){return{b.bytes.data(),b.size};}
class SettingsSource {
public:
    SettingsSource(const CandidateNativeCallBoundary& entered,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
        CandidateNativeFpInstructionBackend& instructions,CandidateNativeMathReporterEffects& reporters,
        CandidateEntryStateNativeData& data,CandidateSettingsNativeTerminalEffects& terminals)
        :call(entered),cpu(cpu),fp(fp),flags(conditions),instructions(instructions),reporters(reporters),data(data),terminals(terminals){
        (void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)unsupported("Settings entry ESP disagrees with issued CALL");
    }
    void run();
private:
    CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateNativeFpInstructionBackend& instructions;
    CandidateNativeMathReporterEffects& reporters;CandidateEntryStateNativeData& data;
    CandidateSettingsNativeTerminalEffects& terminals;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    void copy(R to,R from){cpu.reg(to)=cpu.reg(from);}
    CandidateNativeFpBytes load(U address,U count,bool stack){
        const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);
        if(bytes.size()!=count||count>16)unsupported("Settings consumed input has wrong extent");
        CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);
        std::memcpy(out.bytes.data(),bytes.data(),count);return out;
    }
    U word(U address,U count,bool stack){return static_cast<U>(decoded(load(address,count,stack)));}
    void store(U address,CandidateNativeFpBytes bytes,bool stack){
        if(stack)cpu.write_stack_bytes(address,view(bytes));else cpu.storage().write_bytes(address,view(bytes));
    }
    void put(U address,U value,U count,bool stack){store(address,encoded(value,count),stack);}
    void arithmetic(U left,U right,U result,U width,bool addition,bool preserve_cf=false){
        const W mask=width==32?0xFFFFFFFFull:((W(1)<<width)-1);const U sign=U(1)<<(width-1);
        left&=static_cast<U>(mask);right&=static_cast<U>(mask);result&=static_cast<U>(mask);
        const bool cf=addition?W(left)+right>mask:W(left)<W(right);
        const bool of=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        const U value=(cf?CF:0)|(of?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|
            (((left^right^result)&0x10)?AF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        flags.apply({preserve_cf?All&~CF:All,value,0});
    }
    void logical(U result,U width){
        const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1);result&=mask;
        const U value=(result==0?ZF:0)|((result&(U(1)<<(width-1)))?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        flags.apply({All&~AF,value,AF});
    }
    void cmp(U left,U right,U width){arithmetic(left,right,left-right,width,false);}
    void add(R r,U right){const U left=g(r),out=left+right;set(r,out);arithmetic(left,right,out,32,true);}
    void sub(R r,U right){const U left=g(r),out=left-right;set(r,out);arithmetic(left,right,out,32,false);}
    void imul(R r,U left,U right){
        const auto a=std::bit_cast<std::int32_t>(left),b=std::bit_cast<std::int32_t>(right);
        const std::int64_t product=std::int64_t(a)*b;const U low=static_cast<U>(product);set(r,low);
        const bool overflow=product!=std::int64_t(std::bit_cast<std::int32_t>(low));
        flags.apply({CF|OF,overflow?CF|OF:0,All&~(CF|OF)});
    }
    bool condition(const char* code){
        if(std::strcmp(code,"je")==0||std::strcmp(code,"cmove")==0)return(flags.read(ZF)&ZF)!=0;
        if(std::strcmp(code,"jne")==0||std::strcmp(code,"cmovne")==0)return(flags.read(ZF)&ZF)==0;
        if(std::strcmp(code,"jb")==0)return(flags.read(CF)&CF)!=0;
        if(std::strcmp(code,"jae")==0)return(flags.read(CF)&CF)==0;
        if(std::strcmp(code,"jl")==0||std::strcmp(code,"cmovl")==0){const U f=flags.read(SF|OF);return bool(f&SF)!=bool(f&OF);}
        if(std::strcmp(code,"cmovge")==0){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}
        if(std::strcmp(code,"jg")==0){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}
        if(std::strcmp(code,"jle")==0){const U f=flags.read(ZF|SF|OF);return(f&ZF)||bool(f&SF)!=bool(f&OF);}
        unsupported("unknown selected Settings condition");
    }
    CandidateNativeFpFieldKey xmm(U index){return{Field::XmmRegister,static_cast<std::uint8_t>(index)};}
    void xload(U reg,CandidateNativeFpBytes bytes,bool clear_upper){
        fp.write_field(xmm(reg),0,view(bytes));
        if(clear_upper){CandidateNativeFpBytes zeros{};zeros.size=static_cast<std::uint8_t>(16-bytes.size);fp.write_field(xmm(reg),bytes.size,view(zeros));}
    }
    void xzero(U reg){CandidateNativeFpBytes zeros{};zeros.size=16;fp.write_field(xmm(reg),0,view(zeros));}
    void operation(U site,O opcode,CandidateNativeFpOperandKind kind=CandidateNativeFpOperandKind::None,
        U destination=0,U source=0,CandidateNativeFpBytes operand={},std::optional<U> address={},bool stack=false){
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;
        request.origin.memory_token=address;request.xmm_destination=static_cast<std::uint8_t>(destination);
        request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;request.captured_operand=operand;
        auto prepared=fp.prepare_instruction(request,instructions,flags);
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){
            const auto result=prepared.result_bytes();
            if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand){
                if(!address)unsupported("Settings FP store lacks actual destination");store(*address,result,stack);
            }else if(prepared.result_destination()==CandidateNativeFpResultDestination::FullGp32){
                if(result.size!=4)unsupported("Settings full GP FP result is not4 bytes");set(R::Eax,static_cast<U>(decoded(result)));
            }else unsupported("Settings FP output has unexpected destination");
        }
        const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            unsupported("Settings delivered FP exception; native OS continuation unmodeled");
    }
    [[noreturn]]void terminal(U site){
        const auto child=cpu.begin_call(site,5);
        CandidateNativeOpaqueFpCall guard(child,cpu,fp,flags);
        const CandidateNativePrimitiveEntry entry(child,cpu);
        terminals.index_error_412af300_with_native_entry(entry);
        guard.fail();unsupported("Settings nonreturning index-error primitive returned normally");
    }
};

void SettingsSource::run(){
    U pc=0x4149DFE0u;
    for(;;){
        FC_SETTINGS_SOURCE_TRACE(pc);
        switch(pc){
        case 0x4149DFE0u: { // push ebp
            cpu.push_word(g(R::Ebp));
            pc=0x4149DFE1u;
            break;
        }
        case 0x4149DFE1u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);
            pc=0x4149DFE3u;
            break;
        }
        case 0x4149DFE3u: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc=0x4149DFE4u;
            break;
        }
        case 0x4149DFE4u: { // push edi
            cpu.push_word(g(R::Edi));
            pc=0x4149DFE5u;
            break;
        }
        case 0x4149DFE5u: { // push esi
            cpu.push_word(g(R::Esi));
            pc=0x4149DFE6u;
            break;
        }
        case 0x4149DFE6u: { // sub esp, 0x3c
            sub(R::Esp,0x3Cu);
            pc=0x4149DFE9u;
            break;
        }
        case 0x4149DFE9u: { // mov edi, ecx
            copy(R::Edi,R::Ecx);
            pc=0x4149DFEBu;
            break;
        }
        case 0x4149DFEBu: { // mov dword ptr [ebp - 0x1c], esp
            const U address=(g(R::Ebp)+0xFFFFFFE4u);
            const U value=g(R::Esp);
            put(address,value,4u,true);
            pc=0x4149DFEEu;
            break;
        }
        case 0x4149DFEEu: { // mov dword ptr [ebp - 0x10], 0xffffffff
            const U address=(g(R::Ebp)+0xFFFFFFF0u);
            const U value=0xFFFFFFFFu;
            put(address,value,4u,true);
            pc=0x4149DFF5u;
            break;
        }
        case 0x4149DFF5u: { // lea eax, [ebp - 0x18]
            set(R::Eax,(g(R::Ebp)+0xFFFFFFE8u));
            pc=0x4149DFF8u;
            break;
        }
        case 0x4149DFF8u: { // mov dword ptr [ebp - 0x14], 0x414b4910
            const U address=(g(R::Ebp)+0xFFFFFFECu);
            const U value=0x414B4910u;
            put(address,value,4u,true);
            pc=0x4149DFFFu;
            break;
        }
        case 0x4149DFFFu: { // mov ecx, dword ptr fs:[0]
            set(R::Ecx,cpu.exception_chain_head());
            pc=0x4149E006u;
            break;
        }
        case 0x4149E006u: { // mov dword ptr [ebp - 0x18], ecx
            const U address=(g(R::Ebp)+0xFFFFFFE8u);
            const U value=g(R::Ecx);
            put(address,value,4u,true);
            pc=0x4149E009u;
            break;
        }
        case 0x4149E009u: { // mov dword ptr fs:[0], eax
            cpu.define_exception_chain_head(g(R::Eax));
            pc=0x4149E00Fu;
            break;
        }
        case 0x4149E00Fu: { // mov ebx, dword ptr [0x424f639c]
            set(R::Ebx,word((0x424F639Cu),4u,false));
            pc=0x4149E015u;
            break;
        }
        case 0x4149E015u: { // mov eax, dword ptr [ebx + 0x5d64]
            set(R::Eax,word((g(R::Ebx)+0x5D64u),4u,false));
            pc=0x4149E01Bu;
            break;
        }
        case 0x4149E01Bu: { // mov eax, dword ptr [eax + 0x2cc]
            set(R::Eax,word((g(R::Eax)+0x2CCu),4u,false));
            pc=0x4149E021u;
            break;
        }
        case 0x4149E021u: { // cmp eax, 0x10
            const U left=g(R::Eax);
            const U right=0x10u;
            cmp(left,right,32u);
            pc=0x4149E024u;
            break;
        }
        case 0x4149E024u: { // jae 0x4149e36f
            pc=condition("jae")?0x4149E36Fu:0x4149E02Au;
            break;
        }
        case 0x4149E02Au: { // mov dword ptr [ebp - 0x20], eax
            const U address=(g(R::Ebp)+0xFFFFFFE0u);
            const U value=g(R::Eax);
            put(address,value,4u,true);
            pc=0x4149E02Du;
            break;
        }
        case 0x4149E02Du: { // mov eax, dword ptr [ebx + 0x1012c]
            set(R::Eax,word((g(R::Ebx)+0x1012Cu),4u,false));
            pc=0x4149E033u;
            break;
        }
        case 0x4149E033u: { // mov eax, dword ptr [eax + 0x2cc]
            set(R::Eax,word((g(R::Eax)+0x2CCu),4u,false));
            pc=0x4149E039u;
            break;
        }
        case 0x4149E039u: { // mov dword ptr [ebp - 0x40], eax
            const U address=(g(R::Ebp)+0xFFFFFFC0u);
            const U value=g(R::Eax);
            put(address,value,4u,true);
            pc=0x4149E03Cu;
            break;
        }
        case 0x4149E03Cu: { // cmp eax, 0x10
            const U left=g(R::Eax);
            const U right=0x10u;
            cmp(left,right,32u);
            pc=0x4149E03Fu;
            break;
        }
        case 0x4149E03Fu: { // jae 0x4149e374
            pc=condition("jae")?0x4149E374u:0x4149E045u;
            break;
        }
        case 0x4149E045u: { // mov esi, dword ptr [0x425051e0]
            set(R::Esi,word((0x425051E0u),4u,false));
            pc=0x4149E04Bu;
            break;
        }
        case 0x4149E04Bu: { // mov eax, dword ptr [0x424b03b4]
            set(R::Eax,word((0x424B03B4u),4u,false));
            pc=0x4149E050u;
            break;
        }
        case 0x4149E050u: { // mov ecx, dword ptr [0x42518540]
            set(R::Ecx,word((0x42518540u),4u,false));
            pc=0x4149E056u;
            break;
        }
        case 0x4149E056u: { // mov edx, dword ptr fs:[0x2c]
            set(R::Edx,data.tls_array_word_for_fs2c_load(0x4149E056u));
            pc=0x4149E05Du;
            break;
        }
        case 0x4149E05Du: { // mov ecx, dword ptr [edx + ecx*4]
            set(R::Ecx,word((g(R::Edx)+g(R::Ecx)*4u),4u,false));
            pc=0x4149E060u;
            break;
        }
        case 0x4149E060u: { // cmp eax, dword ptr [ecx + 8]
            const U left=g(R::Eax);
            const U right=word((g(R::Ecx)+0x8u),4u,false);
            cmp(left,right,32u);
            pc=0x4149E066u;
            break;
        }
        case 0x4149E066u: { // mov dword ptr [ebp - 0x2c], ebx
            const U address=(g(R::Ebp)+0xFFFFFFD4u);
            const U value=g(R::Ebx);
            put(address,value,4u,true);
            pc=0x4149E069u;
            break;
        }
        case 0x4149E069u: { // jg 0x4149e379
            if(condition("jg"))unsupported("Settings reaches unselected cold initializer");
            pc=0x4149E06Fu;
            break;
        }
        case 0x4149E06Fu: { // lea edx, [ebx + 0x5dd0]
            set(R::Edx,(g(R::Ebx)+0x5DD0u));
            pc=0x4149E075u;
            break;
        }
        case 0x4149E075u: { // mov eax, dword ptr [0x424b0028]
            set(R::Eax,word((0x424B0028u),4u,false));
            pc=0x4149E07Au;
            break;
        }
        case 0x4149E07Au: { // movzx eax, word ptr [eax + esi]
            set(R::Eax,word((g(R::Eax)+g(R::Esi)*1u),2u,false));
            pc=0x4149E07Eu;
            break;
        }
        case 0x4149E07Eu: { // mov word ptr [ebp - 0x28], ax
            const U address=(g(R::Ebp)+0xFFFFFFD8u);
            const U value=cpu.reg(R::Eax).read_masked(0xFFFFu);
            put(address,value,2u,true);
            pc=0x4149E082u;
            break;
        }
        case 0x4149E082u: { // cmp ax, 0x1f
            const U left=cpu.reg(R::Eax).read_masked(0xFFFFu);
            const U right=0x1Fu;
            cmp(left,right,16u);
            pc=0x4149E086u;
            break;
        }
        case 0x4149E086u: { // jne 0x4149e0ac
            pc=condition("jne")?0x4149E0ACu:0x4149E088u;
            break;
        }
        case 0x4149E088u: { // mov eax, dword ptr [edi + 0x50]
            set(R::Eax,word((g(R::Edi)+0x50u),4u,false));
            pc=0x4149E08Bu;
            break;
        }
        case 0x4149E08Bu: { // cmp eax, 2
            const U left=g(R::Eax);
            const U right=0x2u;
            cmp(left,right,32u);
            pc=0x4149E08Eu;
            break;
        }
        case 0x4149E08Eu: { // mov ecx, 1
            set(R::Ecx,0x1u);
            pc=0x4149E093u;
            break;
        }
        case 0x4149E093u: { // cmovge ecx, eax
            if(condition("cmovge"))copy(R::Ecx,R::Eax);
            pc=0x4149E096u;
            break;
        }
        case 0x4149E096u: { // cmp ecx, 0x64
            const U left=g(R::Ecx);
            const U right=0x64u;
            cmp(left,right,32u);
            pc=0x4149E099u;
            break;
        }
        case 0x4149E099u: { // mov eax, 0x64
            set(R::Eax,0x64u);
            pc=0x4149E09Eu;
            break;
        }
        case 0x4149E09Eu: { // cmovl eax, ecx
            if(condition("cmovl"))copy(R::Eax,R::Ecx);
            pc=0x4149E0A1u;
            break;
        }
        case 0x4149E0A1u: { // add eax, 5
            add(R::Eax,0x5u);
            pc=0x4149E0A4u;
            break;
        }
        case 0x4149E0A4u: { // mov esi, dword ptr [ebp - 0x20]
            set(R::Esi,word((g(R::Ebp)+0xFFFFFFE0u),4u,true));
            pc=0x4149E0A7u;
            break;
        }
        case 0x4149E0A7u: { // jmp 0x4149e1bc
            pc=0x4149E1BCu;
            break;
        }
        case 0x4149E0ACu: { // mov esi, dword ptr [ebp - 0x20]
            set(R::Esi,word((g(R::Ebp)+0xFFFFFFE0u),4u,true));
            pc=0x4149E0AFu;
            break;
        }
        case 0x4149E0AFu: { // imul eax, esi, 0xa30
            const U left=g(R::Esi);
            const U right=0xA30u;
            imul(R::Eax,left,right);
            pc=0x4149E0B5u;
            break;
        }
        case 0x4149E0B5u: { // lea ecx, [edx + eax]
            set(R::Ecx,(g(R::Edx)+g(R::Eax)*1u));
            pc=0x4149E0B8u;
            break;
        }
        case 0x4149E0B8u: { // movzx eax, byte ptr [edx + eax + 0x7fc]
            set(R::Eax,word((g(R::Edx)+g(R::Eax)*1u+0x7FCu),1u,false));
            pc=0x4149E0C0u;
            break;
        }
        case 0x4149E0C0u: { // mov ecx, dword ptr [ecx + eax*4 + 0x7f4]
            set(R::Ecx,word((g(R::Ecx)+g(R::Eax)*4u+0x7F4u),4u,false));
            pc=0x4149E0C7u;
            break;
        }
        case 0x4149E0C7u: { // cmp ecx, 0x65
            const U left=g(R::Ecx);
            const U right=0x65u;
            cmp(left,right,32u);
            pc=0x4149E0CAu;
            break;
        }
        case 0x4149E0CAu: { // jl 0x4149e0d9
            pc=condition("jl")?0x4149E0D9u:0x4149E0CCu;
            break;
        }
        case 0x4149E0CCu: { // mov eax, dword ptr [edi + 0x50]
            set(R::Eax,word((g(R::Edi)+0x50u),4u,false));
            pc=0x4149E0CFu;
            break;
        }
        case 0x4149E0CFu: { // add eax, ecx
            add(R::Eax,g(R::Ecx));
            pc=0x4149E0D1u;
            break;
        }
        case 0x4149E0D1u: { // add eax, -0x64
            add(R::Eax,0xFFFFFF9Cu);
            pc=0x4149E0D4u;
            break;
        }
        case 0x4149E0D4u: { // jmp 0x4149e1bc
            pc=0x4149E1BCu;
            break;
        }
        case 0x4149E0D9u: { // cmp ecx, 0x64
            const U left=g(R::Ecx);
            const U right=0x64u;
            cmp(left,right,32u);
            pc=0x4149E0DCu;
            break;
        }
        case 0x4149E0DCu: { // jne 0x4149e0f9
            pc=condition("jne")?0x4149E0F9u:0x4149E0DEu;
            break;
        }
        case 0x4149E0DEu: { // mov eax, dword ptr [edi + 0x50]
            set(R::Eax,word((g(R::Edi)+0x50u),4u,false));
            pc=0x4149E0E1u;
            break;
        }
        case 0x4149E0E1u: { // cmp eax, 6
            const U left=g(R::Eax);
            const U right=0x6u;
            cmp(left,right,32u);
            pc=0x4149E0E4u;
            break;
        }
        case 0x4149E0E4u: { // mov ecx, 5
            set(R::Ecx,0x5u);
            pc=0x4149E0E9u;
            break;
        }
        case 0x4149E0E9u: { // cmovge ecx, eax
            if(condition("cmovge"))copy(R::Ecx,R::Eax);
            pc=0x4149E0ECu;
            break;
        }
        case 0x4149E0ECu: { // cmp ecx, 0x64
            const U left=g(R::Ecx);
            const U right=0x64u;
            cmp(left,right,32u);
            pc=0x4149E0EFu;
            break;
        }
        case 0x4149E0EFu: { // mov eax, 0x64
            set(R::Eax,0x64u);
            pc=0x4149E0F4u;
            break;
        }
        case 0x4149E0F4u: { // jmp 0x4149e1b9
            pc=0x4149E1B9u;
            break;
        }
        case 0x4149E0F9u: { // test ecx, ecx
            const U left=g(R::Ecx);
            const U right=g(R::Ecx);
            logical(left&right,32u);
            pc=0x4149E0FBu;
            break;
        }
        case 0x4149E0FBu: { // jg 0x4149e1b1
            pc=condition("jg")?0x4149E1B1u:0x4149E101u;
            break;
        }
        case 0x4149E101u: { // mov eax, dword ptr [edi + 0x50]
            set(R::Eax,word((g(R::Edi)+0x50u),4u,false));
            pc=0x4149E104u;
            break;
        }
        case 0x4149E104u: { // cmp eax, 0xa
            const U left=g(R::Eax);
            const U right=0xAu;
            cmp(left,right,32u);
            pc=0x4149E107u;
            break;
        }
        case 0x4149E107u: { // mov ecx, 9
            set(R::Ecx,0x9u);
            pc=0x4149E10Cu;
            break;
        }
        case 0x4149E10Cu: { // cmovge ecx, eax
            if(condition("cmovge"))copy(R::Ecx,R::Eax);
            pc=0x4149E10Fu;
            break;
        }
        case 0x4149E10Fu: { // mov dword ptr [ebp - 0x34], ecx
            const U address=(g(R::Ebp)+0xFFFFFFCCu);
            const U value=g(R::Ecx);
            put(address,value,4u,true);
            pc=0x4149E112u;
            break;
        }
        case 0x4149E112u: { // mov eax, dword ptr [0x42505204]
            set(R::Eax,word((0x42505204u),4u,false));
            pc=0x4149E117u;
            break;
        }
        case 0x4149E117u: { // movss xmm1, dword ptr [eax + 0xdc]
            xload(1u,load((g(R::Eax)+0xDCu),4u,false),true);
            pc=0x4149E11Fu;
            break;
        }
        case 0x4149E11Fu: { // mov eax, dword ptr [0x425051e0]
            set(R::Eax,word((0x425051E0u),4u,false));
            pc=0x4149E124u;
            break;
        }
        case 0x4149E124u: { // mov dword ptr [ebp - 0x38], eax
            const U address=(g(R::Ebp)+0xFFFFFFC8u);
            const U value=g(R::Eax);
            put(address,value,4u,true);
            pc=0x4149E127u;
            break;
        }
        case 0x4149E127u: { // mov eax, dword ptr [0x42518540]
            set(R::Eax,word((0x42518540u),4u,false));
            pc=0x4149E12Cu;
            break;
        }
        case 0x4149E12Cu: { // mov ecx, dword ptr fs:[0x2c]
            set(R::Ecx,data.tls_array_word_for_fs2c_load(0x4149E12Cu));
            pc=0x4149E133u;
            break;
        }
        case 0x4149E133u: { // mov eax, dword ptr [ecx + eax*4]
            set(R::Eax,word((g(R::Ecx)+g(R::Eax)*4u),4u,false));
            pc=0x4149E136u;
            break;
        }
        case 0x4149E136u: { // mov ecx, dword ptr [0x424b03b4]
            set(R::Ecx,word((0x424B03B4u),4u,false));
            pc=0x4149E13Cu;
            break;
        }
        case 0x4149E13Cu: { // cmp ecx, dword ptr [eax + 8]
            const U left=g(R::Ecx);
            const U right=word((g(R::Eax)+0x8u),4u,false);
            cmp(left,right,32u);
            pc=0x4149E142u;
            break;
        }
        case 0x4149E142u: { // mov dword ptr [ebp - 0x3c], edx
            const U address=(g(R::Ebp)+0xFFFFFFC4u);
            const U value=g(R::Edx);
            put(address,value,4u,true);
            pc=0x4149E145u;
            break;
        }
        case 0x4149E145u: { // jg 0x4149e42a
            if(condition("jg"))unsupported("Settings reaches unselected cold initializer");
            pc=0x4149E14Bu;
            break;
        }
        case 0x4149E14Bu: { // mov eax, dword ptr [ebp - 0x34]
            set(R::Eax,word((g(R::Ebp)+0xFFFFFFCCu),4u,true));
            pc=0x4149E14Eu;
            break;
        }
        case 0x4149E14Eu: { // inc eax
            const U left=g(R::Eax);
            set(R::Eax,left+1u);
            arithmetic(left,1u,left+1u,32,true,true);
            pc=0x4149E14Fu;
            break;
        }
        case 0x4149E14Fu: { // cvtsi2ss xmm0, eax
            operation(0x4149E14Fu,O::Cvtsi2ss,CandidateNativeFpOperandKind::CapturedSigned32,0u,0u,encoded(g(R::Eax),4));
            pc=0x4149E153u;
            break;
        }
        case 0x4149E153u: { // mulss xmm1, dword ptr [0x4206db5c]
            const U address=(0x4206DB5Cu);
            const auto captured=load(address,4,false);
            operation(0x4149E153u,O::Mulss,CandidateNativeFpOperandKind::CapturedMemory,1u,0u,captured,address,false);
            pc=0x4149E15Bu;
            break;
        }
        case 0x4149E15Bu: { // mulss xmm1, xmm0
            operation(0x4149E15Bu,O::Mulss,CandidateNativeFpOperandKind::XmmRegister,1u,0u,{});
            pc=0x4149E15Fu;
            break;
        }
        case 0x4149E15Fu: { // cvttss2si eax, xmm1
            operation(0x4149E15Fu,O::Cvttss2si,CandidateNativeFpOperandKind::XmmRegister,0u,1u,{});
            pc=0x4149E163u;
            break;
        }
        case 0x4149E163u: { // mov ecx, dword ptr [0x424b0028]
            set(R::Ecx,word((0x424B0028u),4u,false));
            pc=0x4149E169u;
            break;
        }
        case 0x4149E169u: { // mov edx, dword ptr [ebp - 0x38]
            set(R::Edx,word((g(R::Ebp)+0xFFFFFFC8u),4u,true));
            pc=0x4149E16Cu;
            break;
        }
        case 0x4149E16Cu: { // movzx ecx, word ptr [ecx + edx]
            set(R::Ecx,word((g(R::Ecx)+g(R::Edx)*1u),2u,false));
            pc=0x4149E170u;
            break;
        }
        case 0x4149E170u: { // cmp ecx, 0x28
            const U left=g(R::Ecx);
            const U right=0x28u;
            cmp(left,right,32u);
            pc=0x4149E173u;
            break;
        }
        case 0x4149E173u: { // je 0x4149e184
            pc=condition("je")?0x4149E184u:0x4149E175u;
            break;
        }
        case 0x4149E175u: { // cmp ecx, 9
            const U left=g(R::Ecx);
            const U right=0x9u;
            cmp(left,right,32u);
            pc=0x4149E178u;
            break;
        }
        case 0x4149E178u: { // jne 0x4149e18f
            pc=condition("jne")?0x4149E18Fu:0x4149E17Au;
            break;
        }
        case 0x4149E17Au: { // cmp eax, 0x69
            const U left=g(R::Eax);
            const U right=0x69u;
            cmp(left,right,32u);
            pc=0x4149E17Du;
            break;
        }
        case 0x4149E17Du: { // mov ecx, 0x69
            set(R::Ecx,0x69u);
            pc=0x4149E182u;
            break;
        }
        case 0x4149E182u: { // jmp 0x4149e18c
            pc=0x4149E18Cu;
            break;
        }
        case 0x4149E184u: { // cmp eax, 0x46
            const U left=g(R::Eax);
            const U right=0x46u;
            cmp(left,right,32u);
            pc=0x4149E187u;
            break;
        }
        case 0x4149E187u: { // mov ecx, 0x46
            set(R::Ecx,0x46u);
            pc=0x4149E18Cu;
            break;
        }
        case 0x4149E18Cu: { // cmovge eax, ecx
            if(condition("cmovge"))copy(R::Eax,R::Ecx);
            pc=0x4149E18Fu;
            break;
        }
        case 0x4149E18Fu: { // mov ecx, dword ptr [0x42505204]
            set(R::Ecx,word((0x42505204u),4u,false));
            pc=0x4149E195u;
            break;
        }
        case 0x4149E195u: { // mov edx, dword ptr [ecx + 0xf0]
            set(R::Edx,word((g(R::Ecx)+0xF0u),4u,false));
            pc=0x4149E19Bu;
            break;
        }
        case 0x4149E19Bu: { // add edx, -5
            add(R::Edx,0xFFFFFFFBu);
            pc=0x4149E19Eu;
            break;
        }
        case 0x4149E19Eu: { // cmp eax, 2
            const U left=g(R::Eax);
            const U right=0x2u;
            cmp(left,right,32u);
            pc=0x4149E1A1u;
            break;
        }
        case 0x4149E1A1u: { // mov ecx, 1
            set(R::Ecx,0x1u);
            pc=0x4149E1A6u;
            break;
        }
        case 0x4149E1A6u: { // cmovge ecx, eax
            if(condition("cmovge"))copy(R::Ecx,R::Eax);
            pc=0x4149E1A9u;
            break;
        }
        case 0x4149E1A9u: { // cmp edx, eax
            const U left=g(R::Edx);
            const U right=g(R::Eax);
            cmp(left,right,32u);
            pc=0x4149E1ABu;
            break;
        }
        case 0x4149E1ABu: { // cmovl ecx, edx
            if(condition("cmovl"))copy(R::Ecx,R::Edx);
            pc=0x4149E1AEu;
            break;
        }
        case 0x4149E1AEu: { // mov edx, dword ptr [ebp - 0x3c]
            set(R::Edx,word((g(R::Ebp)+0xFFFFFFC4u),4u,true));
            pc=0x4149E1B1u;
            break;
        }
        case 0x4149E1B1u: { // mov eax, dword ptr [edi + 0x50]
            set(R::Eax,word((g(R::Edi)+0x50u),4u,false));
            pc=0x4149E1B4u;
            break;
        }
        case 0x4149E1B4u: { // add eax, 5
            add(R::Eax,0x5u);
            pc=0x4149E1B7u;
            break;
        }
        case 0x4149E1B7u: { // cmp ecx, eax
            const U left=g(R::Ecx);
            const U right=g(R::Eax);
            cmp(left,right,32u);
            pc=0x4149E1B9u;
            break;
        }
        case 0x4149E1B9u: { // cmovl eax, ecx
            if(condition("cmovl"))copy(R::Eax,R::Ecx);
            pc=0x4149E1BCu;
            break;
        }
        case 0x4149E1BCu: { // mov dword ptr [edi + 0x54], eax
            const U address=(g(R::Edi)+0x54u);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E1BFu;
            break;
        }
        case 0x4149E1BFu: { // imul ecx, esi, 0xa30
            const U left=g(R::Esi);
            const U right=0xA30u;
            imul(R::Ecx,left,right);
            pc=0x4149E1C5u;
            break;
        }
        case 0x4149E1C5u: { // lea ebx, [edx + ecx]
            set(R::Ebx,(g(R::Edx)+g(R::Ecx)*1u));
            pc=0x4149E1C8u;
            break;
        }
        case 0x4149E1C8u: { // movzx eax, byte ptr [edx + ecx + 0x5cc]
            set(R::Eax,word((g(R::Edx)+g(R::Ecx)*1u+0x5CCu),1u,false));
            pc=0x4149E1D0u;
            break;
        }
        case 0x4149E1D0u: { // mov eax, dword ptr [ebx + eax*4 + 0x5c4]
            set(R::Eax,word((g(R::Ebx)+g(R::Eax)*4u+0x5C4u),4u,false));
            pc=0x4149E1D7u;
            break;
        }
        case 0x4149E1D7u: { // mov dword ptr [edi + 0x60], eax
            const U address=(g(R::Edi)+0x60u);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E1DAu;
            break;
        }
        case 0x4149E1DAu: { // movzx esi, byte ptr [edx + ecx + 0x18c]
            set(R::Esi,word((g(R::Edx)+g(R::Ecx)*1u+0x18Cu),1u,false));
            pc=0x4149E1E2u;
            break;
        }
        case 0x4149E1E2u: { // mov esi, dword ptr [ebx + esi*4 + 0x184]
            set(R::Esi,word((g(R::Ebx)+g(R::Esi)*4u+0x184u),4u,false));
            pc=0x4149E1E9u;
            break;
        }
        case 0x4149E1E9u: { // mov dword ptr [edi + 0x58], esi
            const U address=(g(R::Edi)+0x58u);
            const U value=g(R::Esi);
            put(address,value,4u,false);
            pc=0x4149E1ECu;
            break;
        }
        case 0x4149E1ECu: { // movzx ecx, byte ptr [edx + ecx + 0x294]
            set(R::Ecx,word((g(R::Edx)+g(R::Ecx)*1u+0x294u),1u,false));
            pc=0x4149E1F4u;
            break;
        }
        case 0x4149E1F4u: { // mov ecx, dword ptr [ebx + ecx*4 + 0x28c]
            set(R::Ecx,word((g(R::Ebx)+g(R::Ecx)*4u+0x28Cu),4u,false));
            pc=0x4149E1FBu;
            break;
        }
        case 0x4149E1FBu: { // mov dword ptr [edi + 0x5c], ecx
            const U address=(g(R::Edi)+0x5Cu);
            const U value=g(R::Ecx);
            put(address,value,4u,false);
            pc=0x4149E1FEu;
            break;
        }
        case 0x4149E1FEu: { // mov ecx, dword ptr [0x425008cc]
            set(R::Ecx,word((0x425008CCu),4u,false));
            pc=0x4149E204u;
            break;
        }
        case 0x4149E204u: { // cmp ecx, dword ptr [0x425057f8]
            const U left=g(R::Ecx);
            const U right=word((0x425057F8u),4u,false);
            cmp(left,right,32u);
            pc=0x4149E20Au;
            break;
        }
        case 0x4149E20Au: { // jne 0x4149e272
            pc=condition("jne")?0x4149E272u:0x4149E20Cu;
            break;
        }
        case 0x4149E20Cu: { // cmp byte ptr [0x42500974], 0
            const U left=word((0x42500974u),1u,false);
            const U right=0x0u;
            cmp(left,right,8u);
            pc=0x4149E213u;
            break;
        }
        case 0x4149E213u: { // mov ebx, dword ptr [ebp - 0x2c]
            set(R::Ebx,word((g(R::Ebp)+0xFFFFFFD4u),4u,true));
            pc=0x4149E216u;
            break;
        }
        case 0x4149E216u: { // je 0x4149e275
            pc=condition("je")?0x4149E275u:0x4149E218u;
            break;
        }
        case 0x4149E218u: { // cmp byte ptr [0x42501cb4], 0
            const U left=word((0x42501CB4u),1u,false);
            const U right=0x0u;
            cmp(left,right,8u);
            pc=0x4149E21Fu;
            break;
        }
        case 0x4149E21Fu: { // je 0x4149e275
            pc=condition("je")?0x4149E275u:0x4149E221u;
            break;
        }
        case 0x4149E221u: { // mov ecx, dword ptr [0x424f639c]
            set(R::Ecx,word((0x424F639Cu),4u,false));
            pc=0x4149E227u;
            break;
        }
        case 0x4149E227u: { // mov edx, dword ptr [ecx + 0x5d64]
            set(R::Edx,word((g(R::Ecx)+0x5D64u),4u,false));
            pc=0x4149E22Du;
            break;
        }
        case 0x4149E22Du: { // mov edx, dword ptr [edx + 0x2cc]
            set(R::Edx,word((g(R::Edx)+0x2CCu),4u,false));
            pc=0x4149E233u;
            break;
        }
        case 0x4149E233u: { // cmp edx, 0x10
            const U left=g(R::Edx);
            const U right=0x10u;
            cmp(left,right,32u);
            pc=0x4149E236u;
            break;
        }
        case 0x4149E236u: { // jae 0x4149e41e
            pc=condition("jae")?0x4149E41Eu:0x4149E23Cu;
            break;
        }
        case 0x4149E23Cu: { // imul edx, edx, 0xa30
            const U left=g(R::Edx);
            const U right=0xA30u;
            imul(R::Edx,left,right);
            pc=0x4149E242u;
            break;
        }
        case 0x4149E242u: { // lea esi, [ecx + edx]
            set(R::Esi,(g(R::Ecx)+g(R::Edx)*1u));
            pc=0x4149E245u;
            break;
        }
        case 0x4149E245u: { // movzx ecx, byte ptr [ecx + edx + 0x64b4]
            set(R::Ecx,word((g(R::Ecx)+g(R::Edx)*1u+0x64B4u),1u,false));
            pc=0x4149E24Du;
            break;
        }
        case 0x4149E24Du: { // mov ecx, dword ptr [esi + ecx*4 + 0x64ac]
            set(R::Ecx,word((g(R::Esi)+g(R::Ecx)*4u+0x64ACu),4u,false));
            pc=0x4149E254u;
            break;
        }
        case 0x4149E254u: { // xorps xmm0, xmm0
            xzero(0u);
            pc=0x4149E257u;
            break;
        }
        case 0x4149E257u: { // cvtsi2ss xmm0, eax
            operation(0x4149E257u,O::Cvtsi2ss,CandidateNativeFpOperandKind::CapturedSigned32,0u,0u,encoded(g(R::Eax),4));
            pc=0x4149E25Bu;
            break;
        }
        case 0x4149E25Bu: { // mulss xmm0, dword ptr [0x4205a518]
            const U address=(0x4205A518u);
            const auto captured=load(address,4,false);
            operation(0x4149E25Bu,O::Mulss,CandidateNativeFpOperandKind::CapturedMemory,0u,0u,captured,address,false);
            pc=0x4149E263u;
            break;
        }
        case 0x4149E263u: { // cvttss2si eax, xmm0
            operation(0x4149E263u,O::Cvttss2si,CandidateNativeFpOperandKind::XmmRegister,0u,0u,{});
            pc=0x4149E267u;
            break;
        }
        case 0x4149E267u: { // cmp ecx, -1
            const U left=g(R::Ecx);
            const U right=0xFFFFFFFFu;
            cmp(left,right,32u);
            pc=0x4149E26Au;
            break;
        }
        case 0x4149E26Au: { // cmovne eax, ecx
            if(condition("cmovne"))copy(R::Eax,R::Ecx);
            pc=0x4149E26Du;
            break;
        }
        case 0x4149E26Du: { // mov dword ptr [edi + 0x60], eax
            const U address=(g(R::Edi)+0x60u);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E270u;
            break;
        }
        case 0x4149E270u: { // jmp 0x4149e275
            pc=0x4149E275u;
            break;
        }
        case 0x4149E272u: { // mov ebx, dword ptr [ebp - 0x2c]
            set(R::Ebx,word((g(R::Ebp)+0xFFFFFFD4u),4u,true));
            pc=0x4149E275u;
            break;
        }
        case 0x4149E275u: { // add ebx, 0x10198
            add(R::Ebx,0x10198u);
            pc=0x4149E27Bu;
            break;
        }
        case 0x4149E27Bu: { // test eax, eax
            const U left=g(R::Eax);
            const U right=g(R::Eax);
            logical(left&right,32u);
            pc=0x4149E27Du;
            break;
        }
        case 0x4149E27Du: { // jle 0x4149e299
            pc=condition("jle")?0x4149E299u:0x4149E27Fu;
            break;
        }
        case 0x4149E27Fu: { // cmp eax, 0x64
            const U left=g(R::Eax);
            const U right=0x64u;
            cmp(left,right,32u);
            pc=0x4149E282u;
            break;
        }
        case 0x4149E282u: { // jb 0x4149e2ab
            pc=condition("jb")?0x4149E2ABu:0x4149E284u;
            break;
        }
        case 0x4149E284u: { // mov dword ptr [edi + 0x60], 0x64
            const U address=(g(R::Edi)+0x60u);
            const U value=0x64u;
            put(address,value,4u,false);
            pc=0x4149E28Bu;
            break;
        }
        case 0x4149E28Bu: { // mov dword ptr [edi + 0x64], 0x80
            const U address=(g(R::Edi)+0x64u);
            const U value=0x80u;
            put(address,value,4u,false);
            pc=0x4149E292u;
            break;
        }
        case 0x4149E292u: { // mov eax, 0x20
            set(R::Eax,0x20u);
            pc=0x4149E297u;
            break;
        }
        case 0x4149E297u: { // jmp 0x4149e30b
            pc=0x4149E30Bu;
            break;
        }
        case 0x4149E299u: { // mov dword ptr [edi + 0x60], 0
            const U address=(g(R::Edi)+0x60u);
            const U value=0x0u;
            put(address,value,4u,false);
            pc=0x4149E2A0u;
            break;
        }
        case 0x4149E2A0u: { // mov dword ptr [edi + 0x64], 0
            const U address=(g(R::Edi)+0x64u);
            const U value=0x0u;
            put(address,value,4u,false);
            pc=0x4149E2A7u;
            break;
        }
        case 0x4149E2A7u: { // xor eax, eax
            set(R::Eax,0);
            logical(0,32);
            pc=0x4149E2A9u;
            break;
        }
        case 0x4149E2A9u: { // jmp 0x4149e30b
            pc=0x4149E30Bu;
            break;
        }
        case 0x4149E2ABu: { // xorps xmm1, xmm1
            xzero(1u);
            pc=0x4149E2AEu;
            break;
        }
        case 0x4149E2AEu: { // cvtsi2ss xmm1, eax
            operation(0x4149E2AEu,O::Cvtsi2ss,CandidateNativeFpOperandKind::CapturedSigned32,1u,0u,encoded(g(R::Eax),4));
            pc=0x4149E2B2u;
            break;
        }
        case 0x4149E2B2u: { // movss dword ptr [ebp - 0x20], xmm1
            const U address=(g(R::Ebp)+0xFFFFFFE0u);
            const auto captured=fp.read_field(xmm(1u),0,4u);
            store(address,captured,true);
            pc=0x4149E2B7u;
            break;
        }
        case 0x4149E2B7u: { // movss xmm0, dword ptr [0x42074ce0]
            xload(0u,load((0x42074CE0u),4u,false),true);
            pc=0x4149E2BFu;
            break;
        }
        case 0x4149E2BFu: { // mulss xmm0, xmm1
            operation(0x4149E2BFu,O::Mulss,CandidateNativeFpOperandKind::XmmRegister,0u,1u,{});
            pc=0x4149E2C3u;
            break;
        }
        case 0x4149E2C3u: { // sub esp, 8
            sub(R::Esp,0x8u);
            pc=0x4149E2C6u;
            break;
        }
        case 0x4149E2C6u: { // cvtss2sd xmm0, xmm0
            operation(0x4149E2C6u,O::Cvtss2sd,CandidateNativeFpOperandKind::XmmRegister,0u,0u,{});
            pc=0x4149E2CAu;
            break;
        }
        case 0x4149E2CAu: { // movsd qword ptr [esp], xmm0
            const U address=(g(R::Esp));
            const auto captured=fp.read_field(xmm(0u),0,8u);
            store(address,captured,true);
            pc=0x4149E2CFu;
            break;
        }
        case 0x4149E2CFu: { // call 0x42030090
            const auto child=cpu.begin_call(0x4149E2CFu,5);
            evaluate_runtime_math_42030090_ordinary(child,cpu,fp,flags,instructions,reporters);
            pc=0x4149E2D4u;
            break;
        }
        case 0x4149E2D4u: { // add esp, 8
            add(R::Esp,0x8u);
            pc=0x4149E2D7u;
            break;
        }
        case 0x4149E2D7u: { // fstp dword ptr [ebp - 0x44]
            const U address=(g(R::Ebp)+0xFFFFFFBCu);
            operation(0x4149E2D7u,O::Fstp32,CandidateNativeFpOperandKind::None,0,0,{},address,true);
            pc=0x4149E2DAu;
            break;
        }
        case 0x4149E2DAu: { // cvttss2si eax, dword ptr [ebp - 0x44]
            const U address=(g(R::Ebp)+0xFFFFFFBCu);
            const auto captured=load(address,4,true);
            operation(0x4149E2DAu,O::Cvttss2si,CandidateNativeFpOperandKind::CapturedMemory,0u,0u,captured,address,true);
            pc=0x4149E2DFu;
            break;
        }
        case 0x4149E2DFu: { // mov dword ptr [edi + 0x64], eax
            const U address=(g(R::Edi)+0x64u);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E2E2u;
            break;
        }
        case 0x4149E2E2u: { // movss xmm0, dword ptr [ebp - 0x20]
            xload(0u,load((g(R::Ebp)+0xFFFFFFE0u),4u,true),true);
            pc=0x4149E2E7u;
            break;
        }
        case 0x4149E2E7u: { // mulss xmm0, dword ptr [0x42078010]
            const U address=(0x42078010u);
            const auto captured=load(address,4,false);
            operation(0x4149E2E7u,O::Mulss,CandidateNativeFpOperandKind::CapturedMemory,0u,0u,captured,address,false);
            pc=0x4149E2EFu;
            break;
        }
        case 0x4149E2EFu: { // sub esp, 8
            sub(R::Esp,0x8u);
            pc=0x4149E2F2u;
            break;
        }
        case 0x4149E2F2u: { // cvtss2sd xmm0, xmm0
            operation(0x4149E2F2u,O::Cvtss2sd,CandidateNativeFpOperandKind::XmmRegister,0u,0u,{});
            pc=0x4149E2F6u;
            break;
        }
        case 0x4149E2F6u: { // movsd qword ptr [esp], xmm0
            const U address=(g(R::Esp));
            const auto captured=fp.read_field(xmm(0u),0,8u);
            store(address,captured,true);
            pc=0x4149E2FBu;
            break;
        }
        case 0x4149E2FBu: { // call 0x42030090
            const auto child=cpu.begin_call(0x4149E2FBu,5);
            evaluate_runtime_math_42030090_ordinary(child,cpu,fp,flags,instructions,reporters);
            pc=0x4149E300u;
            break;
        }
        case 0x4149E300u: { // add esp, 8
            add(R::Esp,0x8u);
            pc=0x4149E303u;
            break;
        }
        case 0x4149E303u: { // fstp dword ptr [ebp - 0x48]
            const U address=(g(R::Ebp)+0xFFFFFFB8u);
            operation(0x4149E303u,O::Fstp32,CandidateNativeFpOperandKind::None,0,0,{},address,true);
            pc=0x4149E306u;
            break;
        }
        case 0x4149E306u: { // cvttss2si eax, dword ptr [ebp - 0x48]
            const U address=(g(R::Ebp)+0xFFFFFFB8u);
            const auto captured=load(address,4,true);
            operation(0x4149E306u,O::Cvttss2si,CandidateNativeFpOperandKind::CapturedMemory,0u,0u,captured,address,true);
            pc=0x4149E30Bu;
            break;
        }
        case 0x4149E30Bu: { // imul ecx, dword ptr [ebp - 0x40], 0x5d8
            const U left=word((g(R::Ebp)+0xFFFFFFC0u),4u,true);
            const U right=0x5D8u;
            imul(R::Ecx,left,right);
            pc=0x4149E312u;
            break;
        }
        case 0x4149E312u: { // lea edx, [ebx + ecx]
            set(R::Edx,(g(R::Ebx)+g(R::Ecx)*1u));
            pc=0x4149E315u;
            break;
        }
        case 0x4149E315u: { // mov dword ptr [edi + 0x68], eax
            const U address=(g(R::Edi)+0x68u);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E318u;
            break;
        }
        case 0x4149E318u: { // movzx eax, byte ptr [ebx + ecx + 0x594]
            set(R::Eax,word((g(R::Ebx)+g(R::Ecx)*1u+0x594u),1u,false));
            pc=0x4149E320u;
            break;
        }
        case 0x4149E320u: { // mov eax, dword ptr [edx + eax*4 + 0x58c]
            set(R::Eax,word((g(R::Edx)+g(R::Eax)*4u+0x58Cu),4u,false));
            pc=0x4149E327u;
            break;
        }
        case 0x4149E327u: { // mov dword ptr [edi + 0xcc], eax
            const U address=(g(R::Edi)+0xCCu);
            const U value=g(R::Eax);
            put(address,value,4u,false);
            pc=0x4149E32Du;
            break;
        }
        case 0x4149E32Du: { // mov byte ptr [edi + 0xcb], 0
            const U address=(g(R::Edi)+0xCBu);
            const U value=0x0u;
            put(address,value,1u,false);
            pc=0x4149E334u;
            break;
        }
        case 0x4149E334u: { // cmp word ptr [ebp - 0x28], 0x1f
            const U left=word((g(R::Ebp)+0xFFFFFFD8u),2u,true);
            const U right=0x1Fu;
            cmp(left,right,16u);
            pc=0x4149E339u;
            break;
        }
        case 0x4149E339u: { // jne 0x4149e344
            pc=condition("jne")?0x4149E344u:0x4149E33Bu;
            break;
        }
        case 0x4149E33Bu: { // mov byte ptr [edi + 0xcb], 1
            const U address=(g(R::Edi)+0xCBu);
            const U value=0x1u;
            put(address,value,1u,false);
            pc=0x4149E342u;
            break;
        }
        case 0x4149E342u: { // jmp 0x4149e35e
            pc=0x4149E35Eu;
            break;
        }
        case 0x4149E344u: { // movzx ecx, byte ptr [ebx + ecx + 0x48c]
            set(R::Ecx,word((g(R::Ebx)+g(R::Ecx)*1u+0x48Cu),1u,false));
            pc=0x4149E34Cu;
            break;
        }
        case 0x4149E34Cu: { // cmp dword ptr [edx + ecx*4 + 0x484], 2
            const U left=word((g(R::Edx)+g(R::Ecx)*4u+0x484u),4u,false);
            const U right=0x2u;
            cmp(left,right,32u);
            pc=0x4149E354u;
            break;
        }
        case 0x4149E354u: { // je 0x4149e33b
            pc=condition("je")?0x4149E33Bu:0x4149E356u;
            break;
        }
        case 0x4149E356u: { // and eax, 0x3f
            const U left=g(R::Eax);
            const U right=0x3Fu;
            const U result=left&right;
            set(R::Eax,result);
            logical(result,32);
            pc=0x4149E359u;
            break;
        }
        case 0x4149E359u: { // cmp eax, 0x3f
            const U left=g(R::Eax);
            const U right=0x3Fu;
            cmp(left,right,32u);
            pc=0x4149E35Cu;
            break;
        }
        case 0x4149E35Cu: { // je 0x4149e33b
            pc=condition("je")?0x4149E33Bu:0x4149E35Eu;
            break;
        }
        case 0x4149E35Eu: { // mov eax, dword ptr [ebp - 0x18]
            set(R::Eax,word((g(R::Ebp)+0xFFFFFFE8u),4u,true));
            pc=0x4149E361u;
            break;
        }
        case 0x4149E361u: { // mov dword ptr fs:[0], eax
            cpu.define_exception_chain_head(g(R::Eax));
            pc=0x4149E367u;
            break;
        }
        case 0x4149E367u: { // add esp, 0x3c
            add(R::Esp,0x3Cu);
            pc=0x4149E36Au;
            break;
        }
        case 0x4149E36Au: { // pop esi
            set(R::Esi,cpu.pop_word());
            pc=0x4149E36Bu;
            break;
        }
        case 0x4149E36Bu: { // pop edi
            set(R::Edi,cpu.pop_word());
            pc=0x4149E36Cu;
            break;
        }
        case 0x4149E36Cu: { // pop ebx
            set(R::Ebx,cpu.pop_word());
            pc=0x4149E36Du;
            break;
        }
        case 0x4149E36Du: { // pop ebp
            set(R::Ebp,cpu.pop_word());
            pc=0x4149E36Eu;
            break;
        }
        case 0x4149E36Eu: { // ret 
            cpu.return_from_closed(call.return_eip,0);
            return;
        }
        case 0x4149E36Fu: { // call 0x412af300
            terminal(0x4149E36Fu);
        }
        case 0x4149E374u: { // call 0x412af300
            terminal(0x4149E374u);
        }
        case 0x4149E41Eu: { // mov dword ptr [ebp - 0x10], 0xffffffff
            const U address=(g(R::Ebp)+0xFFFFFFF0u);
            const U value=0xFFFFFFFFu;
            put(address,value,4u,true);
            pc=0x4149E425u;
            break;
        }
        case 0x4149E425u: { // call 0x412af300
            terminal(0x4149E425u);
        }
        default:unsupported("Settings leaves its selected source CFG");
        }
    }
}
} // namespace
void prepare_candidate_settings_with_abi_baseline_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions,CandidateNativeMathReporterEffects& reporters,
    CandidateEntryStateNativeData& data,CandidateSettingsNativeTerminalEffects& terminals){
    SettingsSource(call,cpu,fp,conditions,instructions,reporters,data,terminals).run();
}
} // namespace fc
