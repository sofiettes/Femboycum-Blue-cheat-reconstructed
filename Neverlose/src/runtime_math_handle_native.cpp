#include "fc/runtime_math_handle_native.hpp"
#include <algorithm>
#include <bit>

#ifndef FC_RUNTIME_MATH_HANDLE_TRACE
#define FC_RUNTIME_MATH_HANDLE_TRACE(va,cpu,fp,conditions) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using B=CandidateNativeFpBytes;using Op=CandidateNativeFpOpcode;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class MathHandleSource {
    const CandidateNativeCallBoundary call;CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;CandidateNativeConditionState& flags;RuntimeMathHandleNativeComponents& c;
    U g(R reg){return cpu.reg(reg).read();}
    void set(R reg,U value){cpu.define_register(reg,value);}
    void copy(R destination,R source){cpu.reg(destination)=cpu.reg(source);}
    static U mask(U width){return width==32?0xFFFFFFFFu:(U(1)<<width)-1u;}
    U part(R reg,U width,U shift){return (cpu.reg(reg).read_masked(mask(width)<<shift)>>shift)&mask(width);}
    void put(R reg,U value,U width,U shift){cpu.reg(reg).write_masked(mask(width)<<shift,(value&mask(width))<<shift);}
    U masked(R reg,U relevant,U shift){return (cpu.reg(reg).read_masked(relevant<<shift)>>shift)&relevant;}
    B capture(U token,U width,bool stack){const auto bytes=stack?cpu.read_stack_bytes(token,width):cpu.storage().read_bytes(token,width);
        if(bytes.size()!=width)unsupported("math handle source operand is short");B value{};value.size=std::uint8_t(width);
        std::copy_n(bytes.begin(),width,value.bytes.begin());return value;}
    static U word(const B& value){U out=0;for(U n=0;n<value.size&&n<4;++n)out|=U(value.bytes[n])<<(8*n);return out;}
    U load(U token,U width,bool stack){return word(capture(token,width,stack));}
    void store(U token,U value,U width,bool stack){std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<width;++n)bytes[n]=std::uint8_t(value>>(8*n));
        if(stack)cpu.write_stack_bytes(token,{bytes.data(),width});else cpu.storage().write_bytes(token,{bytes.data(),width});}
    void logical(U value,U width){value&=mask(width);flags.apply({All&~AF,(value==0?ZF:0)|((value&(U(1)<<(width-1)))?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void arithmetic(U left,U right,U result,bool addition,U width,U carry=0,U written=All){const U m=mask(width),sign=U(1)<<(width-1);left&=m;right&=m;result&=m;
        const bool cf=addition?W(left)+right+carry>m:left<right;
        const bool of=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        const U value=(cf?CF:0)|(of?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((left^right^result)&AF)|((std::popcount(result&255u)%2==0)?PF:0);
        flags.apply({written,value&written,0});}
    void and_to(R reg,U right,U width,U shift){right&=mask(width);const U value=masked(reg,right,shift)&right;
        put(reg,value,width,shift);logical(value,width);}
    void or_to(R reg,U right,U width,U shift){right&=mask(width);const U value=masked(reg,(~right)&mask(width),shift)|right;
        put(reg,value,width,shift);logical(value,width);}
    void increment(R reg){const U old=g(reg),value=old+1u;set(reg,value);arithmetic(old,1u,value,true,32u,0u,All&~CF);}
    void shift_flags(U old,U value,U count){const U unknown=AF|(count==1?0u:OF);
        flags.apply({All&~unknown,((old>>(count-1))&1u)|((count==1&&(old&0x80000000u))?OF:0u)|
            (value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),unknown});}
    void shift_right(R reg,U count){const U old=cpu.reg(reg).read_masked(0xFFFFFFFFu<<(count-1)),value=old>>count;
        set(reg,value);shift_flags(old,value,count);}
    bool signed_ge(){const U value=flags.read(SF|OF);return bool(value&SF)==bool(value&OF);}
    void fp_instruction(U site,Op opcode,U st,U token,U input,U output,bool stack){CandidateNativeFpInstruction request{};
        request.opcode=opcode;request.logical_st_index=std::uint8_t(st);
        if(opcode!=Op::FnstswAx)request.origin=c.origins.origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;
        if(input||output)request.origin.memory_token=token;else request.origin.memory_token.reset();
        if(input){request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;request.captured_operand=capture(token,input,stack);}
        auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const B value=prepared.result_bytes();
            if(prepared.result_destination()==CandidateNativeFpResultDestination::LowAx){
                if(value.size!=2)unsupported("math handle status output is not AX");put(R::Eax,word(value),16,0);
            }else if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand){
                if(!output||value.size!=output)unsupported("math handle numeric output has an incorrect extent");
                if(stack)cpu.write_stack_bytes(token,{value.bytes.data(),value.size});else cpu.storage().write_bytes(token,{value.bytes.data(),value.size});
            }else unsupported("math handle numeric output has an unrelated role");}
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            unsupported("math handle FP exception delivered; native continuation is outside ordinary source scope");
    }
public:
    MathHandleSource(const CandidateNativeCallBoundary& issued,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathHandleNativeComponents& c)
        :call(issued),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(call);
        if(g(R::Esp)!=call.entry_esp)unsupported("math handle entry ESP differs from its issued CALL");}
    void run(U pc){for(;;){FC_RUNTIME_MATH_HANDLE_TRACE(pc,cpu,fp,flags);switch(pc){
        case 0x42027286u: { // mov edi, edi
            (void)0;pc=0x42027288u;break;
        }
        case 0x42027288u: { // push ebp
            cpu.push_word(g(R::Ebp));pc=0x42027289u;break;
        }
        case 0x42027289u: { // mov ebp, esp
            copy(R::Ebp,R::Esp);pc=0x4202728Bu;break;
        }
        case 0x4202728Bu: { // sub esp, 0x20
            {const U left=g(R::Esp),right=0x20u,carry=0u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32u,carry);}pc=0x4202728Eu;break;
        }
        case 0x4202728Eu: { // xor ecx, ecx
            set(R::Ecx,0u);logical(0u,32u);pc=0x42027290u;break;
        }
        case 0x42027290u: { // inc ecx
            increment(R::Ecx);pc=0x42027291u;break;
        }
        case 0x42027291u: { // push ebx
            cpu.push_word(g(R::Ebx));pc=0x42027292u;break;
        }
        case 0x42027292u: { // mov ebx, dword ptr [ebp + 8]
            set(R::Ebx,load(g(R::Ebp)+0x8u,4u,true));pc=0x42027295u;break;
        }
        case 0x42027295u: { // push esi
            cpu.push_word(g(R::Esi));pc=0x42027296u;break;
        }
        case 0x42027296u: { // mov esi, ebx
            copy(R::Esi,R::Ebx);pc=0x42027298u;break;
        }
        case 0x42027298u: { // and esi, 0x1f
            and_to(R::Esi,0x1Fu,32u,0u);pc=0x4202729Bu;break;
        }
        case 0x4202729Bu: { // test bl, 8
            {const U right=0x8u;logical(masked(R::Ebx,right,0u)&right,8u);}pc=0x4202729Eu;break;
        }
        case 0x4202729Eu: { // je 0x420272b4
            pc=(flags.read(ZF)&ZF)!=0?0x420272B4u:0x420272A0u;break;
        }
        case 0x420272A0u: { // test byte ptr [ebp + 0x10], cl
            {const U right=part(R::Ecx,8u,0u);logical(load(g(R::Ebp)+0x10u,1u,true)&right,8u);}pc=0x420272A3u;break;
        }
        case 0x420272A3u: { // je 0x420272b4
            pc=(flags.read(ZF)&ZF)!=0?0x420272B4u:0x420272A5u;break;
        }
        case 0x420272A5u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420272A6u;break;
        }
        case 0x420272A6u: { // call 0x4204496f
            {const auto issued=cpu.begin_call(pc,5);raise_runtime_math_status_4204496f_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420272ABu;break;
        }
        case 0x420272ABu: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420272ACu;break;
        }
        case 0x420272ACu: { // and esi, 0xfffffff7
            and_to(R::Esi,0xFFFFFFF7u,32u,0u);pc=0x420272AFu;break;
        }
        case 0x420272AFu: { // jmp 0x420274e5
            pc=0x420274E5u;break;
        }
        case 0x420272B4u: { // mov eax, ebx
            copy(R::Eax,R::Ebx);pc=0x420272B6u;break;
        }
        case 0x420272B6u: { // and eax, dword ptr [ebp + 0x10]
            {const CandidateNativeDeferredWord left(cpu.reg(R::Eax));const U token=g(R::Ebp)+0x10u;
            const U right=load(token,4u,true),value=left.read_masked(right)&right;
            set(R::Eax,value);logical(value,32u);}pc=0x420272B9u;break;
        }
        case 0x420272B9u: { // test al, 4
            {const U right=0x4u;logical(masked(R::Eax,right,0u)&right,8u);}pc=0x420272BBu;break;
        }
        case 0x420272BBu: { // je 0x420272cd
            pc=(flags.read(ZF)&ZF)!=0?0x420272CDu:0x420272BDu;break;
        }
        case 0x420272BDu: { // push 4
            cpu.push_word(0x4u);pc=0x420272BFu;break;
        }
        case 0x420272BFu: { // call 0x4204496f
            {const auto issued=cpu.begin_call(pc,5);raise_runtime_math_status_4204496f_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420272C4u;break;
        }
        case 0x420272C4u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420272C5u;break;
        }
        case 0x420272C5u: { // and esi, 0xfffffffb
            and_to(R::Esi,0xFFFFFFFBu,32u,0u);pc=0x420272C8u;break;
        }
        case 0x420272C8u: { // jmp 0x420274e5
            pc=0x420274E5u;break;
        }
        case 0x420272CDu: { // test cl, bl
            {const U right=part(R::Ebx,8u,0u);logical(masked(R::Ecx,right,0u)&right,8u);}pc=0x420272CFu;break;
        }
        case 0x420272CFu: { // je 0x4202736f
            pc=(flags.read(ZF)&ZF)!=0?0x4202736Fu:0x420272D5u;break;
        }
        case 0x420272D5u: { // test byte ptr [ebp + 0x10], 8
            {const U right=0x8u;logical(load(g(R::Ebp)+0x10u,1u,true)&right,8u);}pc=0x420272D9u;break;
        }
        case 0x420272D9u: { // je 0x4202736f
            pc=(flags.read(ZF)&ZF)!=0?0x4202736Fu:0x420272DFu;break;
        }
        case 0x420272DFu: { // push 8
            cpu.push_word(0x8u);pc=0x420272E1u;break;
        }
        case 0x420272E1u: { // call 0x4204496f
            {const auto issued=cpu.begin_call(pc,5);raise_runtime_math_status_4204496f_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420272E6u;break;
        }
        case 0x420272E6u: { // mov eax, dword ptr [ebp + 0x10]
            set(R::Eax,load(g(R::Ebp)+0x10u,4u,true));pc=0x420272E9u;break;
        }
        case 0x420272E9u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420272EAu;break;
        }
        case 0x420272EAu: { // mov ecx, 0xc00
            set(R::Ecx,0xC00u);pc=0x420272EFu;break;
        }
        case 0x420272EFu: { // and eax, ecx
            and_to(R::Eax,g(R::Ecx),32u,0u);pc=0x420272F1u;break;
        }
        case 0x420272F1u: { // je 0x42027347
            pc=(flags.read(ZF)&ZF)!=0?0x42027347u:0x420272F3u;break;
        }
        case 0x420272F3u: { // cmp eax, 0x400
            {const U left=g(R::Eax),right=0x400u,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x420272F8u;break;
        }
        case 0x420272F8u: { // je 0x42027331
            pc=(flags.read(ZF)&ZF)!=0?0x42027331u:0x420272FAu;break;
        }
        case 0x420272FAu: { // cmp eax, 0x800
            {const U left=g(R::Eax),right=0x800u,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x420272FFu;break;
        }
        case 0x420272FFu: { // je 0x4202731b
            pc=(flags.read(ZF)&ZF)!=0?0x4202731Bu:0x42027301u;break;
        }
        case 0x42027301u: { // cmp eax, ecx
            {const U left=g(R::Eax),right=g(R::Ecx),carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x42027303u;break;
        }
        case 0x42027303u: { // jne 0x42027367
            pc=(flags.read(ZF)&ZF)==0?0x42027367u:0x42027305u;break;
        }
        case 0x42027305u: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x42027308u;break;
        }
        case 0x42027308u: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4202730Au;break;
        }
        case 0x4202730Au: { // fcomp qword ptr [ecx]
            fp_instruction(pc,Op::Fcomp64,0u,g(R::Ecx),8u,0u,false);pc=0x4202730Cu;break;
        }
        case 0x4202730Cu: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x4202730Eu;break;
        }
        case 0x4202730Eu: { // fld qword ptr [0x42166058]
            fp_instruction(pc,Op::Fld64,0u,0u+0x42166058u,8u,0u,false);pc=0x42027314u;break;
        }
        case 0x42027314u: { // test ah, 5
            {const U right=0x5u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x42027317u;break;
        }
        case 0x42027317u: { // jnp 0x42027365
            pc=(flags.read(PF)&PF)==0?0x42027365u:0x42027319u;break;
        }
        case 0x42027319u: { // jmp 0x42027363
            pc=0x42027363u;break;
        }
        case 0x4202731Bu: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x4202731Eu;break;
        }
        case 0x4202731Eu: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x42027320u;break;
        }
        case 0x42027320u: { // fcomp qword ptr [ecx]
            fp_instruction(pc,Op::Fcomp64,0u,g(R::Ecx),8u,0u,false);pc=0x42027322u;break;
        }
        case 0x42027322u: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42027324u;break;
        }
        case 0x42027324u: { // test ah, 5
            {const U right=0x5u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x42027327u;break;
        }
        case 0x42027327u: { // jnp 0x42027355
            pc=(flags.read(PF)&PF)==0?0x42027355u:0x42027329u;break;
        }
        case 0x42027329u: { // fld qword ptr [0x42166058]
            fp_instruction(pc,Op::Fld64,0u,0u+0x42166058u,8u,0u,false);pc=0x4202732Fu;break;
        }
        case 0x4202732Fu: { // jmp 0x42027363
            pc=0x42027363u;break;
        }
        case 0x42027331u: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x42027334u;break;
        }
        case 0x42027334u: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x42027336u;break;
        }
        case 0x42027336u: { // fcomp qword ptr [ecx]
            fp_instruction(pc,Op::Fcomp64,0u,g(R::Ecx),8u,0u,false);pc=0x42027338u;break;
        }
        case 0x42027338u: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x4202733Au;break;
        }
        case 0x4202733Au: { // test ah, 5
            {const U right=0x5u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x4202733Du;break;
        }
        case 0x4202733Du: { // jp 0x4202735d
            pc=(flags.read(PF)&PF)!=0?0x4202735Du:0x4202733Fu;break;
        }
        case 0x4202733Fu: { // fld qword ptr [0x42166058]
            fp_instruction(pc,Op::Fld64,0u,0u+0x42166058u,8u,0u,false);pc=0x42027345u;break;
        }
        case 0x42027345u: { // jmp 0x42027365
            pc=0x42027365u;break;
        }
        case 0x42027347u: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x4202734Au;break;
        }
        case 0x4202734Au: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4202734Cu;break;
        }
        case 0x4202734Cu: { // fcomp qword ptr [ecx]
            fp_instruction(pc,Op::Fcomp64,0u,g(R::Ecx),8u,0u,false);pc=0x4202734Eu;break;
        }
        case 0x4202734Eu: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42027350u;break;
        }
        case 0x42027350u: { // test ah, 5
            {const U right=0x5u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x42027353u;break;
        }
        case 0x42027353u: { // jp 0x4202735d
            pc=(flags.read(PF)&PF)!=0?0x4202735Du:0x42027355u;break;
        }
        case 0x42027355u: { // fld qword ptr [0x42166050]
            fp_instruction(pc,Op::Fld64,0u,0u+0x42166050u,8u,0u,false);pc=0x4202735Bu;break;
        }
        case 0x4202735Bu: { // jmp 0x42027365
            pc=0x42027365u;break;
        }
        case 0x4202735Du: { // fld qword ptr [0x42166050]
            fp_instruction(pc,Op::Fld64,0u,0u+0x42166050u,8u,0u,false);pc=0x42027363u;break;
        }
        case 0x42027363u: { // fchs
            fp_instruction(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x42027365u;break;
        }
        case 0x42027365u: { // fstp qword ptr [ecx]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ecx),0u,8u,false);pc=0x42027367u;break;
        }
        case 0x42027367u: { // and esi, 0xfffffffe
            and_to(R::Esi,0xFFFFFFFEu,32u,0u);pc=0x4202736Au;break;
        }
        case 0x4202736Au: { // jmp 0x420274e5
            pc=0x420274E5u;break;
        }
        case 0x4202736Fu: { // test bl, 2
            {const U right=0x2u;logical(masked(R::Ebx,right,0u)&right,8u);}pc=0x42027372u;break;
        }
        case 0x42027372u: { // je 0x420274e5
            pc=(flags.read(ZF)&ZF)!=0?0x420274E5u:0x42027378u;break;
        }
        case 0x42027378u: { // test byte ptr [ebp + 0x10], 0x10
            {const U right=0x10u;logical(load(g(R::Ebp)+0x10u,1u,true)&right,8u);}pc=0x4202737Cu;break;
        }
        case 0x4202737Cu: { // je 0x420274e5
            pc=(flags.read(ZF)&ZF)!=0?0x420274E5u:0x42027382u;break;
        }
        case 0x42027382u: { // mov eax, dword ptr [ebp + 0xc]
            set(R::Eax,load(g(R::Ebp)+0xCu,4u,true));pc=0x42027385u;break;
        }
        case 0x42027385u: { // push edi
            cpu.push_word(g(R::Edi));pc=0x42027386u;break;
        }
        case 0x42027386u: { // mov edi, ebx
            copy(R::Edi,R::Ebx);pc=0x42027388u;break;
        }
        case 0x42027388u: { // shr edi, 4
            shift_right(R::Edi,4u);pc=0x4202738Bu;break;
        }
        case 0x4202738Bu: { // fld qword ptr [eax]
            fp_instruction(pc,Op::Fld64,0u,g(R::Eax),8u,0u,false);pc=0x4202738Du;break;
        }
        case 0x4202738Du: { // and edi, ecx
            and_to(R::Edi,g(R::Ecx),32u,0u);pc=0x4202738Fu;break;
        }
        case 0x4202738Fu: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x42027391u;break;
        }
        case 0x42027391u: { // fucomp st(1)
            fp_instruction(pc,Op::FucompSt,1u,0u,0u,0u,false);pc=0x42027393u;break;
        }
        case 0x42027393u: { // mov dword ptr [ebp - 8], edi
            store(g(R::Ebp)+0xFFFFFFF8u,g(R::Edi),4u,true);pc=0x42027396u;break;
        }
        case 0x42027396u: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42027398u;break;
        }
        case 0x42027398u: { // test ah, 0x44
            {const U right=0x44u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x4202739Bu;break;
        }
        case 0x4202739Bu: { // jnp 0x420274d7
            pc=(flags.read(PF)&PF)==0?0x420274D7u:0x420273A1u;break;
        }
        case 0x420273A1u: { // lea eax, [ebp - 0x14]
            set(R::Eax,g(R::Ebp)+0xFFFFFFECu);pc=0x420273A4u;break;
        }
        case 0x420273A4u: { // push eax
            cpu.push_word(g(R::Eax));pc=0x420273A5u;break;
        }
        case 0x420273A5u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420273A6u;break;
        }
        case 0x420273A6u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x420273A7u;break;
        }
        case 0x420273A7u: { // fstp qword ptr [esp]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Esp),0u,8u,true);pc=0x420273AAu;break;
        }
        case 0x420273AAu: { // call 0x42044852
            {const auto issued=cpu.begin_call(pc,5);decompose_runtime_math_value_42044852_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420273AFu;break;
        }
        case 0x420273AFu: { // mov edx, dword ptr [ebp - 0x14]
            set(R::Edx,load(g(R::Ebp)+0xFFFFFFECu,4u,true));pc=0x420273B2u;break;
        }
        case 0x420273B2u: { // add esp, 0xc
            {const U left=g(R::Esp),right=0xCu,carry=0u,result=left+right+carry;set(R::Esp,result);arithmetic(left,right,result,true,32u,carry);}pc=0x420273B5u;break;
        }
        case 0x420273B5u: { // add edx, 0xfffffa00
            {const U left=g(R::Edx),right=0xFFFFFA00u,carry=0u,result=left+right+carry;set(R::Edx,result);arithmetic(left,right,result,true,32u,carry);}pc=0x420273BBu;break;
        }
        case 0x420273BBu: { // fst qword ptr [ebp - 0x20]
            fp_instruction(pc,Op::Fst64,0u,g(R::Ebp)+0xFFFFFFE0u,0u,8u,true);pc=0x420273BEu;break;
        }
        case 0x420273BEu: { // fldz
            fp_instruction(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x420273C0u;break;
        }
        case 0x420273C0u: { // cmp edx, 0xfffffbce
            {const U left=g(R::Edx),right=0xFFFFFBCEu,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x420273C6u;break;
        }
        case 0x420273C6u: { // jge 0x420273d2
            pc=signed_ge()?0x420273D2u:0x420273C8u;break;
        }
        case 0x420273C8u: { // xor eax, eax
            set(R::Eax,0u);logical(0u,32u);pc=0x420273CAu;break;
        }
        case 0x420273CAu: { // fmulp st(1)
            fp_instruction(pc,Op::FmulpSt,1u,0u,0u,0u,false);pc=0x420273CCu;break;
        }
        case 0x420273CCu: { // inc eax
            increment(R::Eax);pc=0x420273CDu;break;
        }
        case 0x420273CDu: { // jmp 0x420274cc
            pc=0x420274CCu;break;
        }
        case 0x420273D2u: { // fcompp
            fp_instruction(pc,Op::Fcompp,0u,0u,0u,0u,false);pc=0x420273D4u;break;
        }
        case 0x420273D4u: { // fnstsw ax
            fp_instruction(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x420273D6u;break;
        }
        case 0x420273D6u: { // test ah, 0x41
            {const U right=0x41u;logical(masked(R::Eax,right,8u)&right,8u);}pc=0x420273D9u;break;
        }
        case 0x420273D9u: { // jne 0x420273e8
            pc=(flags.read(ZF)&ZF)==0?0x420273E8u:0x420273DBu;break;
        }
        case 0x420273DBu: { // mov dword ptr [ebp - 0xc], 1
            store(g(R::Ebp)+0xFFFFFFF4u,0x1u,4u,true);pc=0x420273E2u;break;
        }
        case 0x420273E2u: { // mov byte ptr [ebp - 1], 1
            store(g(R::Ebp)+0xFFFFFFFFu,0x1u,1u,true);pc=0x420273E6u;break;
        }
        case 0x420273E6u: { // jmp 0x420273f1
            pc=0x420273F1u;break;
        }
        case 0x420273E8u: { // and dword ptr [ebp - 0xc], 0
            {const U token=g(R::Ebp)+0xFFFFFFF4u,left=load(token,4u,true),right=0x0u,value=left&right;
            store(token,value,4u,true);logical(value,32u);}pc=0x420273ECu;break;
        }
        case 0x420273ECu: { // xor al, al
            put(R::Eax,0u,8u,0u);logical(0u,8u);pc=0x420273EEu;break;
        }
        case 0x420273EEu: { // mov byte ptr [ebp - 1], al
            store(g(R::Ebp)+0xFFFFFFFFu,part(R::Eax,8u,0u),1u,true);pc=0x420273F1u;break;
        }
        case 0x420273F1u: { // mov eax, dword ptr [ebp - 0x1a]
            set(R::Eax,load(g(R::Ebp)+0xFFFFFFE6u,4u,true));pc=0x420273F4u;break;
        }
        case 0x420273F4u: { // mov ecx, 0xfffffc03
            set(R::Ecx,0xFFFFFC03u);pc=0x420273F9u;break;
        }
        case 0x420273F9u: { // and eax, 0xf
            and_to(R::Eax,0xFu,32u,0u);pc=0x420273FCu;break;
        }
        case 0x420273FCu: { // or eax, 0x10
            or_to(R::Eax,0x10u,32u,0u);pc=0x420273FFu;break;
        }
        case 0x420273FFu: { // mov word ptr [ebp - 0x1a], ax
            store(g(R::Ebp)+0xFFFFFFE6u,part(R::Eax,16u,0u),2u,true);pc=0x42027403u;break;
        }
        case 0x42027403u: { // xor ah, ah
            put(R::Eax,0u,8u,8u);logical(0u,8u);pc=0x42027405u;break;
        }
        case 0x42027405u: { // xor al, al
            put(R::Eax,0u,8u,0u);logical(0u,8u);pc=0x42027407u;break;
        }
        case 0x42027407u: { // mov byte ptr [ebp - 3], ah
            store(g(R::Ebp)+0xFFFFFFFDu,part(R::Eax,8u,8u),1u,true);pc=0x4202740Au;break;
        }
        case 0x4202740Au: { // mov byte ptr [ebp - 2], al
            store(g(R::Ebp)+0xFFFFFFFEu,part(R::Eax,8u,0u),1u,true);pc=0x4202740Du;break;
        }
        case 0x4202740Du: { // cmp edx, ecx
            {const U left=g(R::Edx),right=g(R::Ecx),carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x4202740Fu;break;
        }
        case 0x4202740Fu: { // jge 0x4202745a
            pc=signed_ge()?0x4202745Au:0x42027411u;break;
        }
        case 0x42027411u: { // mov dword ptr [ebp - 8], edi
            store(g(R::Ebp)+0xFFFFFFF8u,g(R::Edi),4u,true);pc=0x42027414u;break;
        }
        case 0x42027414u: { // sub ecx, edx
            {const U left=g(R::Ecx),right=g(R::Edx),carry=0u,result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32u,carry);}pc=0x42027416u;break;
        }
        case 0x42027416u: { // mov edi, dword ptr [ebp - 0x20]
            set(R::Edi,load(g(R::Ebp)+0xFFFFFFE0u,4u,true));pc=0x42027419u;break;
        }
        case 0x42027419u: { // mov ebx, dword ptr [ebp - 8]
            set(R::Ebx,load(g(R::Ebp)+0xFFFFFFF8u,4u,true));pc=0x4202741Cu;break;
        }
        case 0x4202741Cu: { // mov edx, edi
            copy(R::Edx,R::Edi);pc=0x4202741Eu;break;
        }
        case 0x4202741Eu: { // and edx, 1
            and_to(R::Edx,0x1u,32u,0u);pc=0x42027421u;break;
        }
        case 0x42027421u: { // je 0x42027428
            pc=(flags.read(ZF)&ZF)!=0?0x42027428u:0x42027423u;break;
        }
        case 0x42027423u: { // test ebx, ebx
            {const U right=g(R::Ebx);logical(masked(R::Ebx,right,0u)&right,32u);}pc=0x42027425u;break;
        }
        case 0x42027425u: { // jne 0x42027428
            pc=(flags.read(ZF)&ZF)==0?0x42027428u:0x42027427u;break;
        }
        case 0x42027427u: { // inc ebx
            increment(R::Ebx);pc=0x42027428u;break;
        }
        case 0x42027428u: { // test al, al
            {const U right=part(R::Eax,8u,0u);logical(masked(R::Eax,right,0u)&right,8u);}pc=0x4202742Au;break;
        }
        case 0x4202742Au: { // je 0x4202742e
            pc=(flags.read(ZF)&ZF)!=0?0x4202742Eu:0x4202742Cu;break;
        }
        case 0x4202742Cu: { // mov ah, 1
            put(R::Eax,0x1u,8u,8u);pc=0x4202742Eu;break;
        }
        case 0x4202742Eu: { // shr edi, 1
            shift_right(R::Edi,1u);pc=0x42027430u;break;
        }
        case 0x42027430u: { // mov al, dl
            put(R::Eax,part(R::Edx,8u,0u),8u,0u);pc=0x42027432u;break;
        }
        case 0x42027432u: { // test byte ptr [ebp - 0x1c], 1
            {const U right=0x1u;logical(load(g(R::Ebp)+0xFFFFFFE4u,1u,true)&right,8u);}pc=0x42027436u;break;
        }
        case 0x42027436u: { // mov dword ptr [ebp - 0x20], edi
            store(g(R::Ebp)+0xFFFFFFE0u,g(R::Edi),4u,true);pc=0x42027439u;break;
        }
        case 0x42027439u: { // je 0x42027444
            pc=(flags.read(ZF)&ZF)!=0?0x42027444u:0x4202743Bu;break;
        }
        case 0x4202743Bu: { // or edi, 0x80000000
            or_to(R::Edi,0x80000000u,32u,0u);pc=0x42027441u;break;
        }
        case 0x42027441u: { // mov dword ptr [ebp - 0x20], edi
            store(g(R::Ebp)+0xFFFFFFE0u,g(R::Edi),4u,true);pc=0x42027444u;break;
        }
        case 0x42027444u: { // shr dword ptr [ebp - 0x1c], 1
            {const U token=g(R::Ebp)+0xFFFFFFE4u,old=load(token,4u,true),value=old>>1;store(token,value,4u,true);shift_flags(old,value,1u);}pc=0x42027447u;break;
        }
        case 0x42027447u: { // sub ecx, 1
            {const U left=g(R::Ecx),right=0x1u,carry=0u,result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32u,carry);}pc=0x4202744Au;break;
        }
        case 0x4202744Au: { // jne 0x4202741c
            pc=(flags.read(ZF)&ZF)==0?0x4202741Cu:0x4202744Cu;break;
        }
        case 0x4202744Cu: { // mov dword ptr [ebp - 8], ebx
            store(g(R::Ebp)+0xFFFFFFF8u,g(R::Ebx),4u,true);pc=0x4202744Fu;break;
        }
        case 0x4202744Fu: { // mov ebx, dword ptr [ebp + 8]
            set(R::Ebx,load(g(R::Ebp)+0x8u,4u,true));pc=0x42027452u;break;
        }
        case 0x42027452u: { // mov byte ptr [ebp - 3], ah
            store(g(R::Ebp)+0xFFFFFFFDu,part(R::Eax,8u,8u),1u,true);pc=0x42027455u;break;
        }
        case 0x42027455u: { // mov byte ptr [ebp - 2], al
            store(g(R::Ebp)+0xFFFFFFFEu,part(R::Eax,8u,0u),1u,true);pc=0x42027458u;break;
        }
        case 0x42027458u: { // jmp 0x4202745d
            pc=0x4202745Du;break;
        }
        case 0x4202745Au: { // mov edi, dword ptr [ebp - 0x20]
            set(R::Edi,load(g(R::Ebp)+0xFFFFFFE0u,4u,true));pc=0x4202745Du;break;
        }
        case 0x4202745Du: { // cmp dword ptr [ebp - 0xc], 0
            {const U left=load(g(R::Ebp)+0xFFFFFFF4u,4u,true),right=0x0u,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x42027461u;break;
        }
        case 0x42027461u: { // fld qword ptr [ebp - 0x20]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0xFFFFFFE0u,8u,0u,true);pc=0x42027464u;break;
        }
        case 0x42027464u: { // je 0x42027473
            pc=(flags.read(ZF)&ZF)!=0?0x42027473u:0x42027466u;break;
        }
        case 0x42027466u: { // fchs
            fp_instruction(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x42027468u;break;
        }
        case 0x42027468u: { // fst qword ptr [ebp - 0x10]
            fp_instruction(pc,Op::Fst64,0u,g(R::Ebp)+0xFFFFFFF0u,0u,8u,true);pc=0x4202746Bu;break;
        }
        case 0x4202746Bu: { // fst qword ptr [ebp - 0x20]
            fp_instruction(pc,Op::Fst64,0u,g(R::Ebp)+0xFFFFFFE0u,0u,8u,true);pc=0x4202746Eu;break;
        }
        case 0x4202746Eu: { // mov edi, dword ptr [ebp - 0x20]
            set(R::Edi,load(g(R::Ebp)+0xFFFFFFE0u,4u,true));pc=0x42027471u;break;
        }
        case 0x42027471u: { // jmp 0x42027476
            pc=0x42027476u;break;
        }
        case 0x42027473u: { // fst qword ptr [ebp - 0x10]
            fp_instruction(pc,Op::Fst64,0u,g(R::Ebp)+0xFFFFFFF0u,0u,8u,true);pc=0x42027476u;break;
        }
        case 0x42027476u: { // test al, al
            {const U right=part(R::Eax,8u,0u);logical(masked(R::Eax,right,0u)&right,8u);}pc=0x42027478u;break;
        }
        case 0x42027478u: { // jne 0x4202747e
            pc=(flags.read(ZF)&ZF)==0?0x4202747Eu:0x4202747Au;break;
        }
        case 0x4202747Au: { // test ah, ah
            {const U right=part(R::Eax,8u,8u);logical(masked(R::Eax,right,8u)&right,8u);}pc=0x4202747Cu;break;
        }
        case 0x4202747Cu: { // je 0x420274c9
            pc=(flags.read(ZF)&ZF)!=0?0x420274C9u:0x4202747Eu;break;
        }
        case 0x4202747Eu: { // fstp st(0)
            fp_instruction(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42027480u;break;
        }
        case 0x42027480u: { // call 0x42043495
            {const auto issued=cpu.begin_call(pc,5);query_runtime_rounding_mode_42043495_ordinary(issued,cpu,fp,flags,c.control);}pc=0x42027485u;break;
        }
        case 0x42027485u: { // test eax, eax
            {const U right=g(R::Eax);logical(masked(R::Eax,right,0u)&right,32u);}pc=0x42027487u;break;
        }
        case 0x42027487u: { // je 0x420274a5
            pc=(flags.read(ZF)&ZF)!=0?0x420274A5u:0x42027489u;break;
        }
        case 0x42027489u: { // cmp eax, 0x100
            {const U left=g(R::Eax),right=0x100u,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x4202748Eu;break;
        }
        case 0x4202748Eu: { // je 0x4202749e
            pc=(flags.read(ZF)&ZF)!=0?0x4202749Eu:0x42027490u;break;
        }
        case 0x42027490u: { // cmp eax, 0x200
            {const U left=g(R::Eax),right=0x200u,carry=0u,result=left-right;arithmetic(left,right,result,false,32u,carry);}pc=0x42027495u;break;
        }
        case 0x42027495u: { // jne 0x420274c6
            pc=(flags.read(ZF)&ZF)==0?0x420274C6u:0x42027497u;break;
        }
        case 0x42027497u: { // mov al, byte ptr [ebp - 1]
            put(R::Eax,load(g(R::Ebp)+0xFFFFFFFFu,1u,true),8u,0u);pc=0x4202749Au;break;
        }
        case 0x4202749Au: { // xor al, 1
            {const U value=part(R::Eax,8u,0u)^0x1u;put(R::Eax,value,8u,0u);logical(value,8u);}pc=0x4202749Cu;break;
        }
        case 0x4202749Cu: { // jmp 0x420274a1
            pc=0x420274A1u;break;
        }
        case 0x4202749Eu: { // mov al, byte ptr [ebp - 1]
            put(R::Eax,load(g(R::Ebp)+0xFFFFFFFFu,1u,true),8u,0u);pc=0x420274A1u;break;
        }
        case 0x420274A1u: { // test al, al
            {const U right=part(R::Eax,8u,0u);logical(masked(R::Eax,right,0u)&right,8u);}pc=0x420274A3u;break;
        }
        case 0x420274A3u: { // jmp 0x420274b5
            pc=0x420274B5u;break;
        }
        case 0x420274A5u: { // cmp byte ptr [ebp - 2], 0
            {const U left=load(g(R::Ebp)+0xFFFFFFFEu,1u,true),right=0x0u,carry=0u,result=left-right;arithmetic(left,right,result,false,8u,carry);}pc=0x420274A9u;break;
        }
        case 0x420274A9u: { // je 0x420274c6
            pc=(flags.read(ZF)&ZF)!=0?0x420274C6u:0x420274ABu;break;
        }
        case 0x420274ABu: { // cmp byte ptr [ebp - 3], 0
            {const U left=load(g(R::Ebp)+0xFFFFFFFDu,1u,true),right=0x0u,carry=0u,result=left-right;arithmetic(left,right,result,false,8u,carry);}pc=0x420274AFu;break;
        }
        case 0x420274AFu: { // jne 0x420274b7
            pc=(flags.read(ZF)&ZF)==0?0x420274B7u:0x420274B1u;break;
        }
        case 0x420274B1u: { // test byte ptr [ebp - 0x20], 1
            {const U right=0x1u;logical(load(g(R::Ebp)+0xFFFFFFE0u,1u,true)&right,8u);}pc=0x420274B5u;break;
        }
        case 0x420274B5u: { // je 0x420274c6
            pc=(flags.read(ZF)&ZF)!=0?0x420274C6u:0x420274B7u;break;
        }
        case 0x420274B7u: { // add edi, 1
            {const U left=g(R::Edi),right=0x1u,carry=0u,result=left+right+carry;set(R::Edi,result);arithmetic(left,right,result,true,32u,carry);}pc=0x420274BAu;break;
        }
        case 0x420274BAu: { // mov dword ptr [ebp - 0x20], edi
            store(g(R::Ebp)+0xFFFFFFE0u,g(R::Edi),4u,true);pc=0x420274BDu;break;
        }
        case 0x420274BDu: { // adc dword ptr [ebp - 0x1c], 0
            {const U carry=(flags.read(CF)&CF)!=0?1u:0u,token=g(R::Ebp)+0xFFFFFFE4u;
            const U left=load(token,4u,true),right=0x0u,result=left+right+carry;
            store(token,result,4u,true);arithmetic(left,right,result,true,32u,carry);}pc=0x420274C1u;break;
        }
        case 0x420274C1u: { // fld qword ptr [ebp - 0x20]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0xFFFFFFE0u,8u,0u,true);pc=0x420274C4u;break;
        }
        case 0x420274C4u: { // jmp 0x420274c9
            pc=0x420274C9u;break;
        }
        case 0x420274C6u: { // fld qword ptr [ebp - 0x10]
            fp_instruction(pc,Op::Fld64,0u,g(R::Ebp)+0xFFFFFFF0u,8u,0u,true);pc=0x420274C9u;break;
        }
        case 0x420274C9u: { // mov eax, dword ptr [ebp - 8]
            set(R::Eax,load(g(R::Ebp)+0xFFFFFFF8u,4u,true));pc=0x420274CCu;break;
        }
        case 0x420274CCu: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx,load(g(R::Ebp)+0xCu,4u,true));pc=0x420274CFu;break;
        }
        case 0x420274CFu: { // fstp qword ptr [ecx]
            fp_instruction(pc,Op::Fstp64,0u,g(R::Ecx),0u,8u,false);pc=0x420274D1u;break;
        }
        case 0x420274D1u: { // test eax, eax
            {const U right=g(R::Eax);logical(masked(R::Eax,right,0u)&right,32u);}pc=0x420274D3u;break;
        }
        case 0x420274D3u: { // je 0x420274e1
            pc=(flags.read(ZF)&ZF)!=0?0x420274E1u:0x420274D5u;break;
        }
        case 0x420274D5u: { // jmp 0x420274d9
            pc=0x420274D9u;break;
        }
        case 0x420274D7u: { // fstp st(0)
            fp_instruction(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x420274D9u;break;
        }
        case 0x420274D9u: { // push 0x10
            cpu.push_word(0x10u);pc=0x420274DBu;break;
        }
        case 0x420274DBu: { // call 0x4204496f
            {const auto issued=cpu.begin_call(pc,5);raise_runtime_math_status_4204496f_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420274E0u;break;
        }
        case 0x420274E0u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420274E1u;break;
        }
        case 0x420274E1u: { // and esi, 0xfffffffd
            and_to(R::Esi,0xFFFFFFFDu,32u,0u);pc=0x420274E4u;break;
        }
        case 0x420274E4u: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x420274E5u;break;
        }
        case 0x420274E5u: { // test bl, 0x10
            {const U right=0x10u;logical(masked(R::Ebx,right,0u)&right,8u);}pc=0x420274E8u;break;
        }
        case 0x420274E8u: { // je 0x420274fb
            pc=(flags.read(ZF)&ZF)!=0?0x420274FBu:0x420274EAu;break;
        }
        case 0x420274EAu: { // test byte ptr [ebp + 0x10], 0x20
            {const U right=0x20u;logical(load(g(R::Ebp)+0x10u,1u,true)&right,8u);}pc=0x420274EEu;break;
        }
        case 0x420274EEu: { // je 0x420274fb
            pc=(flags.read(ZF)&ZF)!=0?0x420274FBu:0x420274F0u;break;
        }
        case 0x420274F0u: { // push 0x20
            cpu.push_word(0x20u);pc=0x420274F2u;break;
        }
        case 0x420274F2u: { // call 0x4204496f
            {const auto issued=cpu.begin_call(pc,5);raise_runtime_math_status_4204496f_ordinary(issued,cpu,fp,flags,c.error);}pc=0x420274F7u;break;
        }
        case 0x420274F7u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x420274F8u;break;
        }
        case 0x420274F8u: { // and esi, 0xffffffef
            and_to(R::Esi,0xFFFFFFEFu,32u,0u);pc=0x420274FBu;break;
        }
        case 0x420274FBu: { // xor eax, eax
            set(R::Eax,0u);logical(0u,32u);pc=0x420274FDu;break;
        }
        case 0x420274FDu: { // test esi, esi
            {const U right=g(R::Esi);logical(masked(R::Esi,right,0u)&right,32u);}pc=0x420274FFu;break;
        }
        case 0x420274FFu: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x42027500u;break;
        }
        case 0x42027500u: { // sete al
            put(R::Eax,(flags.read(ZF)&ZF)!=0?1u:0u,8u,0u);pc=0x42027503u;break;
        }
        case 0x42027503u: { // pop ebx
            set(R::Ebx,cpu.pop_word());pc=0x42027504u;break;
        }
        case 0x42027504u: { // leave
            copy(R::Esp,R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x42027505u;break;
        }
        case 0x42027505u: { // ret
            cpu.return_from_closed(call.return_eip,0);return;break;
        }
        default:unsupported("math handle reached an unselected source row");
    }}}
};
} // namespace
void handle_runtime_math_result_42027286_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,RuntimeMathHandleNativeComponents& c){MathHandleSource(call,cpu,fp,flags,c).run(0x42027286u);}
} // namespace fc
