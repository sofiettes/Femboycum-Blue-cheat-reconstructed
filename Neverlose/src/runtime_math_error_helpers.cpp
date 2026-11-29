#include "fc/runtime_math_error_helpers.hpp"
#include <algorithm>
#include <bit>

#ifndef FC_RUNTIME_MATH_ERROR_TRACE
#define FC_RUNTIME_MATH_ERROR_TRACE(va,cpu,fp,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using B=CandidateNativeFpBytes;using Op=CandidateNativeFpOpcode;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class MathErrorSource {
    const CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;RuntimeMathErrorNativeComponents& c;
    U g(R reg){return cpu.reg(reg).read();}
    void set(R reg,U value){cpu.define_register(reg,value);}
    void copy(R destination,R source){cpu.reg(destination)=cpu.reg(source);}
    static U mask(U width){return width==32?0xFFFFFFFFu:(U(1)<<width)-1u;}
    U part(R reg,U width,U shift=0){return (cpu.reg(reg).read_masked(mask(width)<<shift)>>shift)&mask(width);}
    void put(R reg,U value,U width,U shift=0){cpu.reg(reg).write_masked(mask(width)<<shift,(value&mask(width))<<shift);}
    U masked(R reg,U relevant,U shift=0){return (cpu.reg(reg).read_masked(relevant<<shift)>>shift)&relevant;}
    B capture(U token,U width,bool stack){const auto bytes=stack?cpu.read_stack_bytes(token,width):cpu.storage().read_bytes(token,width);
        if(bytes.size()!=width)unsupported("math error helper source operand is short");B value{};value.size=std::uint8_t(width);std::copy_n(bytes.begin(),width,value.bytes.begin());return value;}
    static U word(const B& value){U out=0;for(U n=0;n<value.size&&n<4;++n)out|=U(value.bytes[n])<<(8*n);return out;}
    U load(U token,U width,bool stack){return word(capture(token,width,stack));}
    void store(U token,U value,U width,bool stack){std::array<std::uint8_t,4> bytes{};for(U n=0;n<width;++n)bytes[n]=std::uint8_t(value>>(8*n));
        if(stack)cpu.write_stack_bytes(token,{bytes.data(),width});else cpu.storage().write_bytes(token,{bytes.data(),width});}
    void logical(U value,U width){value&=mask(width);flags.apply({All&~AF,(value==0?ZF:0)|((value&(U(1)<<(width-1)))?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void arithmetic(U left,U right,U result,bool addition,U width=32,U written=All){const U m=mask(width),sign=U(1)<<(width-1);left&=m;right&=m;result&=m;
        const bool carry=addition?W(left)+right>m:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((left^right^result)&AF)|((std::popcount(result&255u)%2==0)?PF:0);
        flags.apply({written,value&written,0});}
    void and_to(R reg,U right,U width,U shift){right&=mask(width);const U value=masked(reg,right,shift)&right;
        put(reg,value,width,shift);logical(value,width);}
    void or_to(R reg,U right,U width,U shift){right&=mask(width);const U value=masked(reg,(~right)&mask(width),shift)|right;
        put(reg,value,width,shift);logical(value,width);}
    void increment(R reg,bool addition){const U old=g(reg),value=addition?old+1u:old-1u;set(reg,value);arithmetic(old,1u,value,addition,32,All&~CF);}
    void shift_four(R reg,bool left){const U old=cpu.reg(reg).read_masked(left?0x1FFFFFFFu:0xFFFFFFF8u),value=left?old<<4:old>>4;set(reg,value);
        flags.apply({All&~(AF|OF),((old>>(left?28u:3u))&1u)|(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF|OF});}
    void fp_instruction(U site,Op opcode,U st,U token,U input,U output,bool stack){CandidateNativeFpInstruction request{};request.opcode=opcode;request.logical_st_index=std::uint8_t(st);
        if(opcode==Op::Wait){if(c.waits){constexpr std::array<U,7> sites{0x42044988,0x4204498E,0x4204499A,0x4204499B,0x420449AC,0x420449BA,0x420449C5};
            for(U n=0;n<sites.size();++n)if(site==sites[n])request.origin=c.waits->instructions[n];}}
        else if(opcode!=Op::FnstswAx)request.origin=c.origins.origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;
        if(input||output)request.origin.memory_token=token;
        else if(opcode!=Op::Wait)request.origin.memory_token.reset();
        if(input){request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;request.captured_operand=capture(token,input,stack);}
        auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const B value=prepared.result_bytes();
            if(prepared.result_destination()==CandidateNativeFpResultDestination::LowAx){if(value.size!=2)unsupported("math error helper status result is not AX");put(R::Eax,word(value),16);}
            else if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand){if(!output||value.size!=output)unsupported("math error helper numeric store extent differs from source");
                if(stack)cpu.write_stack_bytes(token,{value.bytes.data(),value.size});else cpu.storage().write_bytes(token,{value.bytes.data(),value.size});}
            else unsupported("math error helper numeric output role differs from source");}
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("math error helper FP exception delivered; native continuation is outside source scope");}
    void child(U site){const auto issued=cpu.begin_call(site,5);rewrite_runtime_math_exponent_420447c2_ordinary(issued,cpu,fp,flags,c);}
public:
    MathErrorSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathErrorNativeComponents& c)
        :call(issued),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(call);if(g(R::Esp)!=call.entry_esp)unsupported("math error helper entry ESP differs from its issued CALL");}
    void run(U pc){for(;;){FC_RUNTIME_MATH_ERROR_TRACE(pc,cpu,fp,flags);switch(pc){
        case 0x420447C2u: { // mov edi, edi
            (void)0;pc=0x420447C4u;break;
        }
        case 0x420447C4u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x420447C5u;break;
        }
        case 0x420447C5u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x420447C7u;break;
        }
        case 0x420447C7u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420447C8u;break;
        }
        case 0x420447C8u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420447C9u;break;
        }
        case 0x420447C9u: { // mov ecx, dword ptr [ebp + 0x10]
            set(R::Ecx,load(g(R::Ebp)+0x10u,4u,true));pc=0x420447CCu;break;
        }
        case 0x420447CCu: { // movzx eax, word ptr [ebp + 0xe]
            set(R::Eax,load(g(R::Ebp)+0xEu,2u,true));pc=0x420447D0u;break;
        }
        case 0x420447D0u: { // fld qword ptr [ebp + 8]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);pc=0x420447D3u;break;
        }
        case 0x420447D3u: { // and eax, 0x800f
            and_to(R::Eax,0x800Fu,32u,0u);pc=0x420447D8u;break;
        }
        case 0x420447D8u: { // fstp qword ptr [ebp - 8]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ebp)+0xFFFFFFF8u,0u,8u,true);pc=0x420447DBu;break;
        }
        case 0x420447DBu: { // lea ecx, [ecx + 0x3fe]
            set(R::Ecx,g(R::Ecx)+0x3FEu);pc=0x420447E1u;break;
        }
        case 0x420447E1u: { // shl ecx, 4
            shift_four(R::Ecx,true);pc=0x420447E4u;break;
        }
        case 0x420447E4u: { // or ecx, eax
            or_to(R::Ecx,g(R::Eax),32u,0u);pc=0x420447E6u;break;
        }
        case 0x420447E6u: { // mov word ptr [ebp - 2], cx
            store(g(R::Ebp)+0xFFFFFFFEu,part(R::Ecx,16u,0u),2u,true);pc=0x420447EAu;break;
        }
        case 0x420447EAu: { // fld qword ptr [ebp - 8]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0xFFFFFFF8u,8u,0u,true);pc=0x420447EDu;break;
        }
        case 0x420447EDu: { // leave
            copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x420447EEu;break;
        }
        case 0x420447EEu: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x42044852u: { // mov edi, edi
            (void)0;pc=0x42044854u;break;
        }
        case 0x42044854u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x42044855u;break;
        }
        case 0x42044855u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x42044857u;break;
        }
        case 0x42044857u: { // fld qword ptr [ebp + 8]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);pc=0x4204485Au;break;
        }
        case 0x4204485Au: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204485Cu;break;
        }
        case 0x4204485Cu: { // fucom st(1)
            fp_instruction(pc,Op::FucomSt,1u,0u,0u,0u,false);pc=0x4204485Eu;break;
        }
        case 0x4204485Eu: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42044860u;break;
        }
        case 0x42044860u: { // push esi
            cpu.push_word(g(R::Esi));pc=0x42044861u;break;
        }
        case 0x42044861u: { // test ah, 0x44
            {const U right=0x44u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x42044864u;break;
        }
        case 0x42044864u: { // jp 0x4204486f
            pc=(flags.read(PF)&PF)!=0?0x4204486Fu:0x42044866u;break;
        }
        case 0x42044866u: { // fstp st(1)
            fp_instruction(pc,Op::FstpSt,1u,0u,0u,0u,false);pc=0x42044868u;break;
        }
        case 0x42044868u: { // xor esi, esi
            set(R::Esi,0u);logical(0u,32u);pc=0x4204486Au;break;
        }
        case 0x4204486Au: { // jmp 0x4204491c
            pc=0x4204491Cu;break;
        }
        case 0x4204486Fu: { // push edi
            cpu.push_word(g(R::Edi));pc=0x42044870u;break;
        }
        case 0x42044870u: { // mov di, word ptr [ebp + 0xe]
            put(R::Edi,load(g(R::Ebp)+0xEu,2u,true),16u,0u);pc=0x42044874u;break;
        }
        case 0x42044874u: { // movzx eax, di
            set(R::Eax,part(R::Edi,16u,0u));pc=0x42044877u;break;
        }
        case 0x42044877u: { // test eax, 0x7ff0
            {const U right=0x7FF0u;logical(masked(R::Eax,right,0u)&right,32u);}pc=0x4204487Cu;break;
        }
        case 0x4204487Cu: { // jne 0x420448f8
            pc=(flags.read(ZF)&ZF)==0?0x420448F8u:0x4204487Eu;break;
        }
        case 0x4204487Eu: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x42044881u;break;
        }
        case 0x42044881u: { // mov edx, dword ptr [ebp + 8]
            set(R::Edx,load(g(R::Ebp)+0x8u,4u,true));pc=0x42044884u;break;
        }
        case 0x42044884u: { // test ecx, 0xfffff
            {const U right=0xFFFFFu;logical(masked(R::Ecx,right,0u)&right,32u);}pc=0x4204488Au;break;
        }
        case 0x4204488Au: { // jne 0x42044890
            pc=(flags.read(ZF)&ZF)==0?0x42044890u:0x4204488Cu;break;
        }
        case 0x4204488Cu: { // test edx, edx
            {const U right=g(R::Edx);logical(masked(R::Edx,right,0u)&right,32u);}pc=0x4204488Eu;break;
        }
        case 0x4204488Eu: { // je 0x420448f8
            pc=(flags.read(ZF)&ZF)!=0?0x420448F8u:0x42044890u;break;
        }
        case 0x42044890u: { // fcompp
            fp_instruction(pc,Op::Fcompp,0u,0u,0u,0u,false);pc=0x42044892u;break;
        }
        case 0x42044892u: { // mov esi, 0xfffffc03
            set(R::Esi,0xFFFFFC03u);pc=0x42044897u;break;
        }
        case 0x42044897u: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42044899u;break;
        }
        case 0x42044899u: { // push ebx
            cpu.push_word(g(R::Ebx));pc=0x4204489Au;break;
        }
        case 0x4204489Au: { // xor ebx, ebx
            set(R::Ebx,0u);logical(0u,32u);pc=0x4204489Cu;break;
        }
        case 0x4204489Cu: { // test ah, 0x41
            {const U right=0x41u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x4204489Fu;break;
        }
        case 0x4204489Fu: { // jne 0x420448a2
            pc=(flags.read(ZF)&ZF)==0?0x420448A2u:0x420448A1u;break;
        }
        case 0x420448A1u: { // inc ebx
            increment(R::Ebx,true);pc=0x420448A2u;break;
        }
        case 0x420448A2u: { // test byte ptr [ebp + 0xe], 0x10
            {const U right=0x10u;logical(load(g(R::Ebp)+0xEu,1u,true)&right,8u);}pc=0x420448A6u;break;
        }
        case 0x420448A6u: { // jne 0x420448c7
            pc=(flags.read(ZF)&ZF)==0?0x420448C7u:0x420448A8u;break;
        }
        case 0x420448A8u: { // add ecx, ecx
            {const U left=g(R::Ecx),right=g(R::Ecx),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true);}pc=0x420448AAu;break;
        }
        case 0x420448AAu: { // mov dword ptr [ebp + 0xc], ecx
            store(g(R::Ebp)+0xCu,g(R::Ecx),4u,true);pc=0x420448ADu;break;
        }
        case 0x420448ADu: { // test edx, edx
            {const U right=g(R::Edx);logical(masked(R::Edx,right,0u)&right,32u);}pc=0x420448AFu;break;
        }
        case 0x420448AFu: { // jns 0x420448b7
            pc=(flags.read(SF)&SF)==0?0x420448B7u:0x420448B1u;break;
        }
        case 0x420448B1u: { // or ecx, 1
            or_to(R::Ecx,0x1u,32u,0u);pc=0x420448B4u;break;
        }
        case 0x420448B4u: { // mov dword ptr [ebp + 0xc], ecx
            store(g(R::Ebp)+0xCu,g(R::Ecx),4u,true);pc=0x420448B7u;break;
        }
        case 0x420448B7u: { // add edx, edx
            {const U left=g(R::Edx),right=g(R::Edx),result=left+right;set(R::Edx,result);arithmetic(left,right,result,true);}pc=0x420448B9u;break;
        }
        case 0x420448B9u: { // dec esi
            increment(R::Esi,false);pc=0x420448BAu;break;
        }
        case 0x420448BAu: { // test byte ptr [ebp + 0xe], 0x10
            {const U right=0x10u;logical(load(g(R::Ebp)+0xEu,1u,true)&right,8u);}pc=0x420448BEu;break;
        }
        case 0x420448BEu: { // je 0x420448a8
            pc=(flags.read(ZF)&ZF)!=0?0x420448A8u:0x420448C0u;break;
        }
        case 0x420448C0u: { // mov di, word ptr [ebp + 0xe]
            put(R::Edi,load(g(R::Ebp)+0xEu,2u,true),16u,0u);pc=0x420448C4u;break;
        }
        case 0x420448C4u: { // mov dword ptr [ebp + 8], edx
            store(g(R::Ebp)+0x8u,g(R::Edx),4u,true);pc=0x420448C7u;break;
        }
        case 0x420448C7u: { // mov eax, 0xffef
            set(R::Eax,0xFFEFu);pc=0x420448CCu;break;
        }
        case 0x420448CCu: { // and di, ax
            and_to(R::Edi,part(R::Eax,16u,0u),16u,0u);pc=0x420448CFu;break;
        }
        case 0x420448CFu: { // test ebx, ebx
            {const U right=g(R::Ebx);logical(masked(R::Ebx,right,0u)&right,32u);}pc=0x420448D1u;break;
        }
        case 0x420448D1u: { // movzx eax, di
            set(R::Eax,part(R::Edi,16u,0u));pc=0x420448D4u;break;
        }
        case 0x420448D4u: { // mov word ptr [ebp + 0xe], di
            store(g(R::Ebp)+0xEu,part(R::Edi,16u,0u),2u,true);pc=0x420448D8u;break;
        }
        case 0x420448D8u: { // pop ebx
            set(R::Ebx,cpu.pop_word());pc=0x420448D9u;break;
        }
        case 0x420448D9u: { // je 0x420448e4
            pc=(flags.read(ZF)&ZF)!=0?0x420448E4u:0x420448DBu;break;
        }
        case 0x420448DBu: { // or eax, 0x8000
            or_to(R::Eax,0x8000u,32u,0u);pc=0x420448E0u;break;
        }
        case 0x420448E0u: { // mov word ptr [ebp + 0xe], ax
            store(g(R::Ebp)+0xEu,part(R::Eax,16u,0u),2u,true);pc=0x420448E4u;break;
        }
        case 0x420448E4u: { // fld qword ptr [ebp + 8]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0x8u,8u,0u,true);pc=0x420448E7u;break;
        }
        case 0x420448E7u: { // push 0
            cpu.push_word(0x0u);pc=0x420448E9u;break;
        }
        case 0x420448E9u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420448EAu;break;
        }
        case 0x420448EAu: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420448EBu;break;
        }
        case 0x420448EBu: { // fstp qword ptr [esp]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Esp),0u,8u,true);pc=0x420448EEu;break;
        }
        case 0x420448EEu: { // call 0x420447c2
            child(pc);pc=0x420448F3u;break;
        }
        case 0x420448F3u: { // add esp, 0xc
            {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true);}pc=0x420448F6u;break;
        }
        case 0x420448F6u: { // jmp 0x4204491b
            pc=0x4204491Bu;break;
        }
        case 0x420448F8u: { // push 0
            cpu.push_word(0x0u);pc=0x420448FAu;break;
        }
        case 0x420448FAu: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420448FBu;break;
        }
        case 0x420448FBu: { // fstp st(0)
            fp_instruction(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x420448FDu;break;
        }
        case 0x420448FDu: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420448FEu;break;
        }
        case 0x420448FEu: { // fstp qword ptr [esp]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Esp),0u,8u,true);pc=0x42044901u;break;
        }
        case 0x42044901u: { // call 0x420447c2
            child(pc);pc=0x42044906u;break;
        }
        case 0x42044906u: { // movzx esi, di
            set(R::Esi,part(R::Edi,16u,0u));pc=0x42044909u;break;
        }
        case 0x42044909u: { // add esp, 0xc
            {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true);}pc=0x4204490Cu;break;
        }
        case 0x4204490Cu: { // shr esi, 4
            shift_four(R::Esi,false);pc=0x4204490Fu;break;
        }
        case 0x4204490Fu: { // and esi, 0x7ff
            and_to(R::Esi,0x7FFu,32u,0u);pc=0x42044915u;break;
        }
        case 0x42044915u: { // sub esi, 0x3fe
            {const U left=g(R::Esi),right=0x3FEu,result=left-right;set(R::Esi,result);arithmetic(left,right,result,false);}pc=0x4204491Bu;break;
        }
        case 0x4204491Bu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x4204491Cu;break;
        }
        case 0x4204491Cu: { // mov eax, dword ptr [ebp + 0x10]
            set(R::Eax,load(g(R::Ebp)+0x10u,4u,true));pc=0x4204491Fu;break;
        }
        case 0x4204491Fu: { // mov dword ptr [eax], esi
            store(g(R::Eax),g(R::Esi),4u,false);pc=0x42044921u;break;
        }
        case 0x42044921u: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x42044922u;break;
        }
        case 0x42044922u: { // pop ebp
            set(R::Ebp,cpu.pop_word());pc=0x42044923u;break;
        }
        case 0x42044923u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        case 0x4204496Fu: { // mov edi, edi
            (void)0;pc=0x42044971u;break;
        }
        case 0x42044971u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x42044972u;break;
        }
        case 0x42044972u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x42044974u;break;
        }
        case 0x42044974u: { // mov ecx, dword ptr [ebp + 8]
            set(R::Ecx,load(g(R::Ebp)+0x8u,4u,true));pc=0x42044977u;break;
        }
        case 0x42044977u: { // sub esp, 0xc
            {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false);}pc=0x4204497Au;break;
        }
        case 0x4204497Au: { // test cl, 1
            {const U right=0x1u;logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x4204497Du;break;
        }
        case 0x4204497Du: { // je 0x42044989
            pc=(flags.read(ZF)&ZF)!=0?0x42044989u:0x4204497Fu;break;
        }
        case 0x4204497Fu: { // fld xword ptr [0x42166068]
            fp_instruction(pc,Op::Fld80,0u,0u+0x42166068u,10u,0u,false);pc=0x42044985u;break;
        }
        case 0x42044985u: { // fistp dword ptr [ebp - 4]
            fp_instruction(pc,Op::Fistp32,0u,g(R::Ebp)+0xFFFFFFFCu,0u,4u,true);pc=0x42044988u;break;
        }
        case 0x42044988u: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42044989u;break;
        }
        case 0x42044989u: { // test cl, 8
            {const U right=0x8u;logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x4204498Cu;break;
        }
        case 0x4204498Cu: { // je 0x4204499e
            pc=(flags.read(ZF)&ZF)!=0?0x4204499Eu:0x4204498Eu;break;
        }
        case 0x4204498Eu: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204498Fu;break;
        }
        case 0x4204498Fu: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42044991u;break;
        }
        case 0x42044991u: { // fld xword ptr [0x42166068]
            fp_instruction(pc,Op::Fld80,0u,0u+0x42166068u,10u,0u,false);pc=0x42044997u;break;
        }
        case 0x42044997u: { // fstp qword ptr [ebp - 0xc]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ebp)+0xFFFFFFF4u,0u,8u,true);pc=0x4204499Au;break;
        }
        case 0x4204499Au: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204499Bu;break;
        }
        case 0x4204499Bu: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204499Cu;break;
        }
        case 0x4204499Cu: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x4204499Eu;break;
        }
        case 0x4204499Eu: { // test cl, 0x10
            {const U right=0x10u;logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x420449A1u;break;
        }
        case 0x420449A1u: { // je 0x420449ad
            pc=(flags.read(ZF)&ZF)!=0?0x420449ADu:0x420449A3u;break;
        }
        case 0x420449A3u: { // fld xword ptr [0x42166074]
            fp_instruction(pc,Op::Fld80,0u,0u+0x42166074u,10u,0u,false);pc=0x420449A9u;break;
        }
        case 0x420449A9u: { // fstp qword ptr [ebp - 0xc]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ebp)+0xFFFFFFF4u,0u,8u,true);pc=0x420449ACu;break;
        }
        case 0x420449ACu: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x420449ADu;break;
        }
        case 0x420449ADu: { // test cl, 4
            {const U right=0x4u;logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x420449B0u;break;
        }
        case 0x420449B0u: { // je 0x420449bb
            pc=(flags.read(ZF)&ZF)!=0?0x420449BBu:0x420449B2u;break;
        }
        case 0x420449B2u: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x420449B4u;break;
        }
        case 0x420449B4u: { // fld1
            fp_instruction(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x420449B6u;break;
        }
        case 0x420449B6u: { // fdivrp st(1)
            fp_instruction(pc,Op::FdivrpSt,1u,0u,0u,0u,false);pc=0x420449B8u;break;
        }
        case 0x420449B8u: { // fstp st(0)
            fp_instruction(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x420449BAu;break;
        }
        case 0x420449BAu: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x420449BBu;break;
        }
        case 0x420449BBu: { // test cl, 0x20
            {const U right=0x20u;logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x420449BEu;break;
        }
        case 0x420449BEu: { // je 0x420449c6
            pc=(flags.read(ZF)&ZF)!=0?0x420449C6u:0x420449C0u;break;
        }
        case 0x420449C0u: { // fldpi
            fp_instruction(pc,Op::Fldpi,0u,0u,0u,0u,false);pc=0x420449C2u;break;
        }
        case 0x420449C2u: { // fstp qword ptr [ebp - 0xc]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ebp)+0xFFFFFFF4u,0u,8u,true);pc=0x420449C5u;break;
        }
        case 0x420449C5u: { // wait
            fp_instruction(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x420449C6u;break;
        }
        case 0x420449C6u: { // leave
            copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x420449C7u;break;
        }
        case 0x420449C7u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        default:unsupported("math error helper reached an unselected source row");
    }}}
};
} // namespace
void raise_runtime_math_status_4204496f_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathErrorNativeComponents& c){MathErrorSource(call,cpu,fp,flags,c).run(0x4204496F);}
void decompose_runtime_math_value_42044852_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathErrorNativeComponents& c){MathErrorSource(call,cpu,fp,flags,c).run(0x42044852);}
void rewrite_runtime_math_exponent_420447c2_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathErrorNativeComponents& c){MathErrorSource(call,cpu,fp,flags,c).run(0x420447C2);}
} // namespace fc
