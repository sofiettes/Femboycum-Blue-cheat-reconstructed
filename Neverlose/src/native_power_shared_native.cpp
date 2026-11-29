#include "fc/native_power_shared_native.hpp"
#include "runtime_power_vector_detail.hpp"
#include <algorithm>
#include <array>
#include <bit>

#ifndef FC_NATIVE_POWER_SHARED_TRACE
#define FC_NATIVE_POWER_SHARED_TRACE(pc,cpu,fp,flags) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
using B=CandidateNativeFpBytes;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
enum class Branch{E,NE,P,AE,B,A,BE,GE,G,LE};
[[noreturn]]void power_unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}

class PowerSource {
    CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;NativePowerSharedNativeComponents& c;
    // Only50970 and46331 are local callees; both are leaves. Root+one local
    // callee is the exact maximum for this selected main-source call graph.
    std::array<CandidateNativeCallBoundary,2> frames{};U depth=1;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U v){cpu.define_register(r,v);}
    static U mask(U width){return width==32?0xFFFFFFFFu:(U(1)<<width)-1u;}
    U part(R r,U width,U position){return(cpu.reg(r).read_masked(mask(width)<<position)>>position)&mask(width);}
    U masked(R r,U relevant,U position){return(cpu.reg(r).read_masked(relevant<<position)>>position)&relevant;}
    void put(R r,U width,U position,U value){cpu.reg(r).write_masked(mask(width)<<position,(value&mask(width))<<position);}
    B capture(U token,U count,bool stack){
        if(count>16)power_unsupported("power single-instruction capture is oversized");
        const auto input=stack?cpu.read_stack_bytes(token,count):cpu.storage().read_bytes(token,count);
        if(input.size()!=count)power_unsupported("power reached operand is short");
        B result{};result.size=static_cast<std::uint8_t>(count);
        std::copy_n(input.begin(),count,result.bytes.begin());return result;
    }
    U load(U token,U count,bool stack){const auto b=capture(token,count,stack);U v=0;for(U n=0;n<count;++n)v|=U(b.bytes[n])<<(8*n);return v;}
    void store(U token,U value,U count,bool stack){std::array<std::uint8_t,4>b{};for(U n=0;n<count;++n)b[n]=static_cast<std::uint8_t>(value>>(8*n));if(stack)cpu.write_stack_bytes(token,{b.data(),count});else cpu.storage().write_bytes(token,{b.data(),count});}
    void logical(U value,U width){value&=mask(width);flags.apply({All&~AF,(value==0?ZF:0)|((value&(U(1)<<(width-1)))?SF:0)|((std::popcount(value&255u)%2==0)?PF:0),AF});}
    void arithmetic(U left,U right,U value,bool addition,U width,U written=All){
        const U m=mask(width),sign=U(1)<<(width-1);left&=m;right&=m;value&=m;
        const bool carry=addition?W(left)+right>m:left<right;
        const bool overflow=addition?((~(left^right)&(left^value)&sign)!=0):(((left^right)&(left^value)&sign)!=0);
        const U result=(carry?CF:0)|(overflow?OF:0)|(value==0?ZF:0)|((value&sign)?SF:0)|((left^right^value)&AF)|((std::popcount(value&255u)%2==0)?PF:0);
        flags.apply({written,result&written,0});
    }
    void shift(R r,U width,U position,U amount,bool left,bool sign_extend){
        amount&=31;if(!amount)return;
        if(amount>=width)power_unsupported("power shift is outside its selected source form");
        const U m=mask(width),needed=(left?(m>>amount):(m<<amount))|(U(1)<<(left?width-amount:amount-1));
        const U old=masked(r,needed&m,position);
        U result=left?old<<amount:old>>amount;
        if(!left&&sign_extend&&(old&(U(1)<<(width-1))))result|=m^(m>>amount);
        result&=m;put(r,width,position,result);
        const U carry=left?(old>>(width-amount))&1u:(old>>(amount-1))&1u;
        U out=carry|(result==0?ZF:0)|((result&(U(1)<<(width-1)))?SF:0)|((std::popcount(result&255u)%2==0)?PF:0);
        if(amount==1&&left&&(((result>>(width-1))^carry)&1u))out|=OF;
        if(amount==1&&!left&&!sign_extend&&(old&(U(1)<<(width-1))))out|=OF;
        flags.apply({amount==1?All&~AF:All&~(AF|OF),out,amount==1?AF:AF|OF});
    }
    bool condition(Branch branch){switch(branch){
        case Branch::E:return flags.read(ZF)!=0;
        case Branch::NE:return flags.read(ZF)==0;
        case Branch::P:return flags.read(PF)!=0;
        case Branch::AE:return flags.read(CF)==0;
        case Branch::B:return flags.read(CF)!=0;
        case Branch::A:return flags.read(CF|ZF)==0;
        case Branch::BE:return flags.read(CF|ZF)!=0;
        case Branch::GE:{const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}
        case Branch::G:{const U f=flags.read(SF|OF|ZF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}
        case Branch::LE:{const U f=flags.read(SF|OF|ZF);return (f&ZF)||bool(f&SF)!=bool(f&OF);}
        }power_unsupported("unknown power integer condition");
    }
    void execute(const CandidateNativeFpInstruction& request,U output,bool stack,R gp_destination=R::Eax){
        auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){
            const auto b=prepared.result_bytes();switch(prepared.result_destination()){
            case CandidateNativeFpResultDestination::MemoryOperand:
                if(!request.origin.memory_token||b.size!=output||!output)power_unsupported("power prepared memory output has wrong extent/role");
                if(stack)cpu.write_stack_bytes(*request.origin.memory_token,{b.bytes.data(),b.size});else cpu.storage().write_bytes(*request.origin.memory_token,{b.bytes.data(),b.size});break;
            case CandidateNativeFpResultDestination::LowAx:
                if(b.size!=2)power_unsupported("power status output must be exactlyAX");
                put(R::Eax,16,0,U(b.bytes[0])|(U(b.bytes[1])<<8));break;
            case CandidateNativeFpResultDestination::FullGp32:{
                if(request.opcode!=Op::Cvtsd2si32||b.size!=4)power_unsupported("power unexpected GP result role");
                U value=0;for(U n=0;n<4;++n)value|=U(b.bytes[n])<<(8*n);set(gp_destination,value);break;
            }
            default:power_unsupported("power unexpected produced instruction result");
            }
        }
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)power_unsupported("power numerical exception delivered; OS continuation unavailable");
    }
    void x87(U site,Op opcode,U logical_st,U token,U input,U output,bool stack){
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.logical_st_index=static_cast<std::uint8_t>(logical_st);
        if(opcode!=Op::Wait&&opcode!=Op::Fnstcw&&opcode!=Op::FnstswAx&&opcode!=Op::Fldcw&&opcode!=Op::Stmxcsr)
            request.origin=c.origins.origin_for_x87_instruction(site);
        request.origin.evidence_instruction=site;
        if(input||output)request.origin.memory_token=token;else request.origin.memory_token.reset();
        if(opcode==Op::FucomipSt)request.x87_compare_status_profile=c.fucomip_profile;
        if(input){request.operand_kind=Kind::CapturedMemory;request.captured_operand=capture(token,input,stack);}
        execute(request,output,stack);
    }
    void sse_register(U site,Op opcode,U destination,U source,R gp_destination){
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);
        request.operand_kind=Kind::XmmRegister;request.origin.evidence_instruction=site;execute(request,0,false,gp_destination);
    }
    void sse_memory(U site,Op opcode,U destination,U token,U count,bool stack){
        // The legacy ADDPD memory forms consume aligned128-bit memory. Their
        // captured numeric backend cannot recover or validate this source EA.
        if(count==16&&(token&15u))power_unsupported("power legacy packed numerical memory is misaligned");
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.xmm_destination=static_cast<std::uint8_t>(destination);request.operand_kind=Kind::CapturedMemory;
        request.origin.evidence_instruction=site;request.origin.memory_token=token;request.captured_operand=capture(token,count,stack);execute(request,0,false);
    }
    void image(U site,CandidateNativeLargeFpOpcode opcode,U token){
        CandidateNativeLargeFpInstruction request{};request.opcode=opcode;request.layout=CandidateNativeX87ImageLayout::Protected32Operand32;
        request.origin.evidence_instruction=site;request.origin.memory_token=token;
        if(opcode==CandidateNativeLargeFpOpcode::FnsaveProtected32)request.captured_save_reserved=c.save_reserved;
        else{const auto input=cpu.storage().read_bytes(token,108);if(input.size()!=108)power_unsupported("power current FRSTOR image is short");CandidateNativeX87Image108 bytes{};std::copy_n(input.begin(),108,bytes.begin());request.captured_restore=bytes;}
        auto prepared=prepare_native_large_fp_instruction(fp,flags,request,c.large_numeric);
        const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto output=prepared.captured_output_bytes();if(!output||prepared.result_destination()!=CandidateNativeFpResultDestination::MemoryOperand)power_unsupported("power large-image output role is invalid");cpu.storage().write_bytes(token,*output);}
        commit_native_large_fp_instruction(fp,flags,prepared);
        if(completion!=CandidateNativeFpCompletion::Advanced)power_unsupported("power large-image continuation is outside source-join profile");
    }
    void internal(U site,U size){if(depth==frames.size())power_unsupported("power local source call exceeds proven depth");const auto call=cpu.begin_call(site,size);frames[depth++]=call;}
    bool returned(U& pc){if(!depth)power_unsupported("power source RET has no entered frame");const auto call=frames[depth-1];cpu.return_from_closed(call.return_eip,0);--depth;if(!depth)return true;pc=call.return_eip;return false;}
    void child(U site,U target){
        const auto call=cpu.begin_call(site,5);
        if(target==0x42050985u)set_runtime_power_control_42050985_ordinary(call,cpu,fp,flags,c.numeric);
        else if(target==0x420509B5u){RuntimePowerInputNativeComponents parts{c.numeric,c.origins};load_runtime_power_input_420509b5_ordinary(call,cpu,fp,flags,parts);}
        else if(target==0x42050EAEu){RuntimePowerSpecialNativeComponents parts{c.numeric,c.origins,c.round_origins};evaluate_runtime_power_special_42050eae_ordinary(call,cpu,fp,flags,parts);}
        else if(target==0x42050910u||target==0x42050927u){RuntimePowerReportNativeComponents parts{c.effects,c.numeric,c.origins};if(target==0x42050910u)report_runtime_power_42050910_ordinary(call,cpu,fp,flags,parts);else report_runtime_power_42050927_ordinary(call,cpu,fp,flags,parts);}
        else power_unsupported("power source CALL has unknown child");
    }
    void report_sse_tail(){
        const auto issued=cpu.begin_call(0x4204AE21,5);
        CandidateNativeOpaqueFpCall joint(issued,cpu,fp,flags);CandidateNativePrimitiveEntry entry(issued,cpu);
        c.effects.report_420454d7(entry,joint.context().entry_fp);joint.complete();
    }
public:
    PowerSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& flags,NativePowerSharedNativeComponents& c)
        :cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(call);if(g(R::Esp)!=call.entry_esp)power_unsupported("power entry ESP differs from issued CALL");frames[0]=call;}
    void run(){U pc=0x42032780;for(;;){FC_NATIVE_POWER_SHARED_TRACE(pc,cpu,fp,flags);switch(pc){
        case 0x42032780u: { // cmp dword ptr [0x42528b28], 0
            {const U left=load((0x42528B28u),4u,false),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x42032787u;break;
        }
        case 0x42032787u: { // je 0x42046164
            pc=condition(Branch::E)?0x42046164u:0x4203278Du;break;
        }
        case 0x4203278Du: { // sub esp, 8
            {const U left=g(R::Esp),right=0x8u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x42032790u;break;
        }
        case 0x42032790u: { // stmxcsr dword ptr [esp + 4]
            x87(pc,Op::Stmxcsr,0u,(g(R::Esp) + 0x4u),0u,4u,true);pc=0x42032795u;break;
        }
        case 0x42032795u: { // mov eax, dword ptr [esp + 4]
            set(R::Eax,load((g(R::Esp) + 0x4u),4u,true));pc=0x42032799u;break;
        }
        case 0x42032799u: { // and eax, 0x7f80
            {const U right=0x7F80u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4203279Eu;break;
        }
        case 0x4203279Eu: { // cmp eax, 0x1f80
            {const U left=g(R::Eax),right=0x1F80u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x420327A3u;break;
        }
        case 0x420327A3u: { // jne 0x420327b4
            pc=condition(Branch::NE)?0x420327B4u:0x420327A5u;break;
        }
        case 0x420327A5u: { // fnstcw word ptr [esp]
            x87(pc,Op::Fnstcw,0u,(g(R::Esp)),0u,2u,true);pc=0x420327A8u;break;
        }
        case 0x420327A8u: { // mov ax, word ptr [esp]
            put(R::Eax,16u,0u,load((g(R::Esp)),2u,true));pc=0x420327ACu;break;
        }
        case 0x420327ACu: { // and ax, 0x7f
            {const U right=0x7Fu,left=masked(R::Eax,right,0u),result=(left&right)&mask(16u);put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x420327B0u;break;
        }
        case 0x420327B0u: { // cmp ax, 0x7f
            {const U left=part(R::Eax,16u,0u),right=0x7Fu,result=(left-right)&mask(16u);arithmetic(left,right,result,false,16u);}pc=0x420327B4u;break;
        }
        case 0x420327B4u: { // lea esp, [esp + 8]
            set(R::Esp,(g(R::Esp) + 0x8u));pc=0x420327B8u;break;
        }
        case 0x420327B8u: { // jne 0x42046164
            pc=condition(Branch::NE)?0x42046164u:0x420327BEu;break;
        }
        case 0x420327BEu: { // jmp 0x4204a629
            pc=0x4204A629u;break;
        }
        case 0x42046164u: { // lea edx, [esp + 0xc]
            set(R::Edx,(g(R::Esp) + 0xCu));pc=0x42046168u;break;
        }
        case 0x42046168u: { // call 0x420509b5
            child(pc,0x420509B5u);pc=0x4204616Du;break;
        }
        case 0x4204616Du: { // mov ecx, eax
            cpu.reg(R::Ecx)=cpu.reg(R::Eax);pc=0x4204616Fu;break;
        }
        case 0x4204616Fu: { // push eax
            cpu.push_word(g(R::Eax));pc=0x42046170u;break;
        }
        case 0x42046170u: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42046171u;break;
        }
        case 0x42046171u: { // fnstcw word ptr [esp]
            x87(pc,Op::Fnstcw,0u,(g(R::Esp)),0u,2u,true);pc=0x42046174u;break;
        }
        case 0x42046174u: { // cmp word ptr [esp], 0x27f
            {const U left=load((g(R::Esp)),2u,true),right=0x27Fu,result=(left-right)&mask(16u);arithmetic(left,right,result,false,16u);}pc=0x4204617Au;break;
        }
        case 0x4204617Au: { // je 0x42046181
            pc=condition(Branch::E)?0x42046181u:0x4204617Cu;break;
        }
        case 0x4204617Cu: { // call 0x42050985
            child(pc,0x42050985u);pc=0x42046181u;break;
        }
        case 0x42046181u: { // and ecx, 0x7ff00000
            {const U right=0x7FF00000u,left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x42046187u;break;
        }
        case 0x42046187u: { // lea edx, [esp + 8]
            set(R::Edx,(g(R::Esp) + 0x8u));pc=0x4204618Bu;break;
        }
        case 0x4204618Bu: { // cmp ecx, 0x7ff00000
            {const U left=g(R::Ecx),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x42046191u;break;
        }
        case 0x42046191u: { // je 0x42046233
            pc=condition(Branch::E)?0x42046233u:0x42046197u;break;
        }
        case 0x42046197u: { // call 0x420509b5
            child(pc,0x420509B5u);pc=0x4204619Cu;break;
        }
        case 0x4204619Cu: { // je 0x4204622f
            pc=condition(Branch::E)?0x4204622Fu:0x420461A2u;break;
        }
        case 0x420461A2u: { // test eax, 0x7ff00000
            {const U right=0x7FF00000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);logical(result,32u);}pc=0x420461A7u;break;
        }
        case 0x420461A7u: { // je 0x420462a2
            pc=condition(Branch::E)?0x420462A2u:0x420461ADu;break;
        }
        case 0x420461ADu: { // mov cl, byte ptr [esp + 0xf]
            put(R::Ecx,8u,0u,load((g(R::Esp) + 0xFu),1u,true));pc=0x420461B1u;break;
        }
        case 0x420461B1u: { // and cl, 0x80
            {const U right=0x80u,left=masked(R::Ecx,right,0u),result=(left&right)&mask(8u);put(R::Ecx,8u,0u,result);logical(result,8u);}pc=0x420461B4u;break;
        }
        case 0x420461B4u: { // jne 0x4204630c
            pc=condition(Branch::NE)?0x4204630Cu:0x420461BAu;break;
        }
        case 0x420461BAu: { // fyl2x
            x87(pc,Op::Fyl2x,0u,0u,0u,0u,false);pc=0x420461BCu;break;
        }
        case 0x420461BCu: { // call 0x42050970
            internal(pc,5u);pc=0x42050970u;break;
        }
        case 0x420461C1u: { // cmp cl, 1
            {const U left=part(R::Ecx,8u,0u),right=0x1u,result=(left-right)&mask(8u);arithmetic(left,right,result,false,8u);}pc=0x420461C4u;break;
        }
        case 0x420461C4u: { // jne 0x420461c8
            pc=condition(Branch::NE)?0x420461C8u:0x420461C6u;break;
        }
        case 0x420461C6u: { // fchs
            x87(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x420461C8u;break;
        }
        case 0x420461C8u: { // cmp dword ptr [0x42528b58], 0
            {const U left=load((0x42528B58u),4u,false),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x420461CFu;break;
        }
        case 0x420461CFu: { // jne 0x42050a0e
            pc=condition(Branch::NE)?0x42050A0Eu:0x420461D5u;break;
        }
        case 0x420461D5u: { // lea ecx, [0x42166980]
            set(R::Ecx,(0x42166980u));pc=0x420461DBu;break;
        }
        case 0x420461DBu: { // mov edx, 0x1d
            set(R::Edx,0x1Du);pc=0x420461E0u;break;
        }
        case 0x420461E0u: { // jmp 0x42050a59
            pc=0x42050A59u;break;
        }
        case 0x420461E5u: { // cmp dword ptr [0x42528b58], 0
            {const U left=load((0x42528B58u),4u,false),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x420461ECu;break;
        }
        case 0x420461ECu: { // jne 0x42050a0e
            pc=condition(Branch::NE)?0x42050A0Eu:0x420461F2u;break;
        }
        case 0x420461F2u: { // lea ecx, [0x42166980]
            set(R::Ecx,(0x42166980u));pc=0x420461F8u;break;
        }
        case 0x420461F8u: { // mov edx, 0x1d
            set(R::Edx,0x1Du);pc=0x420461FDu;break;
        }
        case 0x420461FDu: { // call 0x42050910
            child(pc,0x42050910u);pc=0x42046202u;break;
        }
        case 0x42046202u: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x42046203u;break;
        }
        case 0x42046203u: { // ret
            if(returned(pc))return;break;
        }
        case 0x42046204u: { // lea edx, [esp + 8]
            set(R::Edx,(g(R::Esp) + 0x8u));pc=0x42046208u;break;
        }
        case 0x42046208u: { // call 0x420509b5
            child(pc,0x420509B5u);pc=0x4204620Du;break;
        }
        case 0x4204620Du: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x4204620Fu;break;
        }
        case 0x4204620Fu: { // fucompi st(1)
            x87(pc,Op::FucomipSt,1u,0u,0u,0u,false);pc=0x42046211u;break;
        }
        case 0x42046211u: { // jp 0x42046218
            pc=condition(Branch::P)?0x42046218u:0x42046213u;break;
        }
        case 0x42046213u: { // je 0x42046223
            pc=condition(Branch::E)?0x42046223u:0x42046215u;break;
        }
        case 0x42046215u: { // inc ecx
            {const U old=g(R::Ecx),result=(old+1u)&mask(32u);set(R::Ecx,result);arithmetic(old,1u,result,true,32u,All&~CF);}pc=0x42046216u;break;
        }
        case 0x42046216u: { // jmp 0x42046249
            pc=0x42046249u;break;
        }
        case 0x42046218u: { // fxch st(1)
            x87(pc,Op::FxchSt,1u,0u,0u,0u,false);pc=0x4204621Au;break;
        }
        case 0x4204621Au: { // fxam
            x87(pc,Op::Fxam,0u,0u,0u,0u,false);pc=0x4204621Cu;break;
        }
        case 0x4204621Cu: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204621Du;break;
        }
        case 0x4204621Du: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x4204621Fu;break;
        }
        case 0x4204621Fu: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42046220u;break;
        }
        case 0x42046220u: { // sahf
            flags.apply({CF|PF|AF|ZF|SF,(cpu.reg(R::Eax).read_masked(0xD500u)>>8)&0xD5u,0});pc=0x42046221u;break;
        }
        case 0x42046221u: { // jne 0x4204622b
            pc=condition(Branch::NE)?0x4204622Bu:0x42046223u;break;
        }
        case 0x42046223u: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42046225u;break;
        }
        case 0x42046225u: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42046227u;break;
        }
        case 0x42046227u: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x42046229u;break;
        }
        case 0x42046229u: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x4204622Au;break;
        }
        case 0x4204622Au: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204622Bu: { // faddp st(1)
            x87(pc,Op::FaddpSt,1u,0u,0u,0u,false);pc=0x4204622Du;break;
        }
        case 0x4204622Du: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x4204622Eu;break;
        }
        case 0x4204622Eu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204622Fu: { // xor ecx, ecx
            set(R::Ecx,0u);logical(0u,32u);pc=0x42046231u;break;
        }
        case 0x42046231u: { // jmp 0x42046249
            pc=0x42046249u;break;
        }
        case 0x42046233u: { // xor ecx, ecx
            set(R::Ecx,0u);logical(0u,32u);pc=0x42046235u;break;
        }
        case 0x42046235u: { // and eax, 0xfffff
            {const U right=0xFFFFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204623Au;break;
        }
        case 0x4204623Au: { // or eax, dword ptr [esp + 0x10]
            {const U right=load((g(R::Esp) + 0x10u),4u,true),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204623Eu;break;
        }
        case 0x4204623Eu: { // jne 0x42046204
            pc=condition(Branch::NE)?0x42046204u:0x42046240u;break;
        }
        case 0x42046240u: { // lea edx, [esp + 8]
            set(R::Edx,(g(R::Esp) + 0x8u));pc=0x42046244u;break;
        }
        case 0x42046244u: { // call 0x420509b5
            child(pc,0x420509B5u);pc=0x42046249u;break;
        }
        case 0x42046249u: { // mov eax, dword ptr [esp + 0xc]
            set(R::Eax,load((g(R::Esp) + 0xCu),4u,true));pc=0x4204624Du;break;
        }
        case 0x4204624Du: { // mov edx, eax
            cpu.reg(R::Edx)=cpu.reg(R::Eax);pc=0x4204624Fu;break;
        }
        case 0x4204624Fu: { // and eax, 0x7ff00000
            {const U right=0x7FF00000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x42046254u;break;
        }
        case 0x42046254u: { // and edx, 0xfffff
            {const U right=0xFFFFFu,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204625Au;break;
        }
        case 0x4204625Au: { // cmp eax, 0x7ff00000
            {const U left=g(R::Eax),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204625Fu;break;
        }
        case 0x4204625Fu: { // jne 0x42046267
            pc=condition(Branch::NE)?0x42046267u:0x42046261u;break;
        }
        case 0x42046261u: { // or edx, dword ptr [esp + 8]
            {const U right=load((g(R::Esp) + 0x8u),4u,true),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x42046265u;break;
        }
        case 0x42046265u: { // jne 0x42046218
            pc=condition(Branch::NE)?0x42046218u:0x42046267u;break;
        }
        case 0x42046267u: { // test ecx, ecx
            {const U right=g(R::Ecx),left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);logical(result,32u);}pc=0x42046269u;break;
        }
        case 0x42046269u: { // jne 0x4204622b
            pc=condition(Branch::NE)?0x4204622Bu:0x4204626Bu;break;
        }
        case 0x4204626Bu: { // sub esp, 0x74
            {const U left=g(R::Esp),right=0x74u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204626Eu;break;
        }
        case 0x4204626Eu: { // mov ecx, esp
            cpu.reg(R::Ecx)=cpu.reg(R::Esp);pc=0x42046270u;break;
        }
        case 0x42046270u: { // push ecx
            cpu.push_word(g(R::Ecx));pc=0x42046271u;break;
        }
        case 0x42046271u: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x42046274u;break;
        }
        case 0x42046274u: { // fstp qword ptr [esp]
            x87(pc,Op::Fstp64,0u,(g(R::Esp)),0u,8u,true);pc=0x42046277u;break;
        }
        case 0x42046277u: { // fstp qword ptr [esp + 8]
            x87(pc,Op::Fstp64,0u,(g(R::Esp) + 0x8u),0u,8u,true);pc=0x4204627Bu;break;
        }
        case 0x4204627Bu: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204627Cu;break;
        }
        case 0x4204627Cu: { // fnsave dword ptr [ecx + 8]
            image(pc,CandidateNativeLargeFpOpcode::FnsaveProtected32,(g(R::Ecx) + 0x8u));pc=0x4204627Fu;break;
        }
        case 0x4204627Fu: { // call 0x42050eae
            child(pc,0x42050EAEu);pc=0x42046284u;break;
        }
        case 0x42046284u: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x42046287u;break;
        }
        case 0x42046287u: { // pop ecx
            set(R::Ecx,cpu.pop_word());pc=0x42046288u;break;
        }
        case 0x42046288u: { // frstor dword ptr [ecx + 8]
            image(pc,CandidateNativeLargeFpOpcode::FrstorProtected32,(g(R::Ecx) + 0x8u));pc=0x4204628Bu;break;
        }
        case 0x4204628Bu: { // fld qword ptr [ecx]
            x87(pc,Op::Fld64,0u,(g(R::Ecx)),8u,0u,false);pc=0x4204628Du;break;
        }
        case 0x4204628Du: { // add esp, 0x74
            {const U left=g(R::Esp),right=0x74u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x42046290u;break;
        }
        case 0x42046290u: { // test eax, eax
            {const U right=g(R::Eax),left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);logical(result,32u);}pc=0x42046292u;break;
        }
        case 0x42046292u: { // je 0x42050a0e
            pc=condition(Branch::E)?0x42050A0Eu:0x42046298u;break;
        }
        case 0x42046298u: { // mov eax, 1
            set(R::Eax,0x1u);pc=0x4204629Du;break;
        }
        case 0x4204629Du: { // jmp 0x420461e5
            pc=0x420461E5u;break;
        }
        case 0x420462A2u: { // mov eax, dword ptr [esp + 0xc]
            set(R::Eax,load((g(R::Esp) + 0xCu),4u,true));pc=0x420462A6u;break;
        }
        case 0x420462A6u: { // and eax, 0xfffff
            {const U right=0xFFFFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x420462ABu;break;
        }
        case 0x420462ABu: { // or eax, dword ptr [esp + 8]
            {const U right=load((g(R::Esp) + 0x8u),4u,true),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x420462AFu;break;
        }
        case 0x420462AFu: { // jne 0x420461ad
            pc=condition(Branch::NE)?0x420461ADu:0x420462B5u;break;
        }
        case 0x420462B5u: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x420462B7u;break;
        }
        case 0x420462B7u: { // mov eax, dword ptr [esp + 0x14]
            set(R::Eax,load((g(R::Esp) + 0x14u),4u,true));pc=0x420462BBu;break;
        }
        case 0x420462BBu: { // and eax, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x420462C0u;break;
        }
        case 0x420462C0u: { // or eax, dword ptr [esp + 0x10]
            {const U right=load((g(R::Esp) + 0x10u),4u,true),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x420462C4u;break;
        }
        case 0x420462C4u: { // je 0x42046303
            pc=condition(Branch::E)?0x42046303u:0x420462C6u;break;
        }
        case 0x420462C6u: { // call 0x42046331
            internal(pc,5u);pc=0x42046331u;break;
        }
        case 0x420462CBu: { // mov ch, byte ptr [esp + 0xf]
            put(R::Ecx,8u,8u,load((g(R::Esp) + 0xFu),1u,true));pc=0x420462CFu;break;
        }
        case 0x420462CFu: { // shr ch, 7
            shift(R::Ecx,8u,8u,7u,false,false);pc=0x420462D2u;break;
        }
        case 0x420462D2u: { // test dword ptr [esp + 0x17], 0x80
            {const U right=0x80u,left=load((g(R::Esp) + 0x17u),4u,true),result=(left&right)&mask(32u);logical(result,32u);}pc=0x420462DAu;break;
        }
        case 0x420462DAu: { // je 0x420462f2
            pc=condition(Branch::E)?0x420462F2u:0x420462DCu;break;
        }
        case 0x420462DCu: { // fld xword ptr [0x4216c010]
            x87(pc,Op::Fld80,0u,(0x4216C010u),10u,0u,false);pc=0x420462E2u;break;
        }
        case 0x420462E2u: { // test ch, cl
            {const U right=part(R::Ecx,8u,0u),left=masked(R::Ecx,right,8u),result=(left&right)&mask(8u);logical(result,8u);}pc=0x420462E4u;break;
        }
        case 0x420462E4u: { // je 0x420462e8
            pc=condition(Branch::E)?0x420462E8u:0x420462E6u;break;
        }
        case 0x420462E6u: { // fchs
            x87(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x420462E8u;break;
        }
        case 0x420462E8u: { // mov eax, 2
            set(R::Eax,0x2u);pc=0x420462EDu;break;
        }
        case 0x420462EDu: { // jmp 0x420461e5
            pc=0x420461E5u;break;
        }
        case 0x420462F2u: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x420462F4u;break;
        }
        case 0x420462F4u: { // test ch, cl
            {const U right=part(R::Ecx,8u,0u),left=masked(R::Ecx,right,8u),result=(left&right)&mask(8u);logical(result,8u);}pc=0x420462F6u;break;
        }
        case 0x420462F6u: { // je 0x42050a0e
            pc=condition(Branch::E)?0x42050A0Eu:0x420462FCu;break;
        }
        case 0x420462FCu: { // fchs
            x87(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x420462FEu;break;
        }
        case 0x420462FEu: { // jmp 0x42050a0e
            pc=0x42050A0Eu;break;
        }
        case 0x42046303u: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42046305u;break;
        }
        case 0x42046305u: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x42046307u;break;
        }
        case 0x42046307u: { // jmp 0x42050a0e
            pc=0x42050A0Eu;break;
        }
        case 0x4204630Cu: { // fld st(1)
            x87(pc,Op::FldSt,1u,0u,0u,0u,false);pc=0x4204630Eu;break;
        }
        case 0x4204630Eu: { // call 0x42046331
            internal(pc,5u);pc=0x42046331u;break;
        }
        case 0x42046313u: { // fchs
            x87(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x42046315u;break;
        }
        case 0x42046315u: { // test cl, cl
            {const U right=part(R::Ecx,8u,0u),left=masked(R::Ecx,right,0u),result=(left&right)&mask(8u);logical(result,8u);}pc=0x42046317u;break;
        }
        case 0x42046317u: { // jne 0x420461ba
            pc=condition(Branch::NE)?0x420461BAu:0x4204631Du;break;
        }
        case 0x4204631Du: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x4204631Fu;break;
        }
        case 0x4204631Fu: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42046321u;break;
        }
        case 0x42046321u: { // fld xword ptr [0x4216bf80]
            x87(pc,Op::Fld80,0u,(0x4216BF80u),10u,0u,false);pc=0x42046327u;break;
        }
        case 0x42046327u: { // mov eax, 1
            set(R::Eax,0x1u);pc=0x4204632Cu;break;
        }
        case 0x4204632Cu: { // jmp 0x420461e5
            pc=0x420461E5u;break;
        }
        case 0x42046331u: { // fld st(0)
            x87(pc,Op::FldSt,0u,0u,0u,0u,false);pc=0x42046333u;break;
        }
        case 0x42046333u: { // frndint
            x87(pc,Op::Frndint,0u,0u,0u,0u,false);pc=0x42046335u;break;
        }
        case 0x42046335u: { // fcomp st(1)
            x87(pc,Op::FcompSt,1u,0u,0u,0u,false);pc=0x42046337u;break;
        }
        case 0x42046337u: { // mov cl, 0
            put(R::Ecx,8u,0u,0x0u);pc=0x42046339u;break;
        }
        case 0x42046339u: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204633Au;break;
        }
        case 0x4204633Au: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x4204633Cu;break;
        }
        case 0x4204633Cu: { // sahf
            flags.apply({CF|PF|AF|ZF|SF,(cpu.reg(R::Eax).read_masked(0xD500u)>>8)&0xD5u,0});pc=0x4204633Du;break;
        }
        case 0x4204633Du: { // jne 0x42046356
            pc=condition(Branch::NE)?0x42046356u:0x4204633Fu;break;
        }
        case 0x4204633Fu: { // fmul qword ptr [0x42166984]
            x87(pc,Op::Fmul64,0u,(0x42166984u),8u,0u,false);pc=0x42046345u;break;
        }
        case 0x42046345u: { // inc cl
            {const U old=part(R::Ecx,8u,0u),result=(old+1u)&mask(8u);put(R::Ecx,8u,0u,result);arithmetic(old,1u,result,true,8u,All&~CF);}pc=0x42046347u;break;
        }
        case 0x42046347u: { // fld st(0)
            x87(pc,Op::FldSt,0u,0u,0u,0u,false);pc=0x42046349u;break;
        }
        case 0x42046349u: { // frndint
            x87(pc,Op::Frndint,0u,0u,0u,0u,false);pc=0x4204634Bu;break;
        }
        case 0x4204634Bu: { // fcompp
            x87(pc,Op::Fcompp,0u,0u,0u,0u,false);pc=0x4204634Du;break;
        }
        case 0x4204634Du: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x4204634Eu;break;
        }
        case 0x4204634Eu: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42046350u;break;
        }
        case 0x42046350u: { // sahf
            flags.apply({CF|PF|AF|ZF|SF,(cpu.reg(R::Eax).read_masked(0xD500u)>>8)&0xD5u,0});pc=0x42046351u;break;
        }
        case 0x42046351u: { // jne 0x42046355
            pc=condition(Branch::NE)?0x42046355u:0x42046353u;break;
        }
        case 0x42046353u: { // inc cl
            {const U old=part(R::Ecx,8u,0u),result=(old+1u)&mask(8u);put(R::Ecx,8u,0u,result);arithmetic(old,1u,result,true,8u,All&~CF);}pc=0x42046355u;break;
        }
        case 0x42046355u: { // ret
            if(returned(pc))return;break;
        }
        case 0x42046356u: { // fstp st(0)
            x87(pc,Op::FstpSt,0u,0u,0u,0u,false);pc=0x42046358u;break;
        }
        case 0x42046358u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204A65Au: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A65Fu;break;
        }
        case 0x4204A65Fu: { // add eax, 1
            {const U left=g(R::Eax),right=0x1u,result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A662u;break;
        }
        case 0x4204A662u: { // and eax, 0x1fe
            {const U right=0x1FEu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A667u;break;
        }
        case 0x4204A667u: { // mulsd xmm7, qword ptr [eax*4 + 0x42166990]
            sse_memory(pc,Op::Mulsd,7u,(g(R::Eax) * 4u + 0x42166990u),8u,false);pc=0x4204A670u;break;
        }
        case 0x4204A679u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A67Bu;break;
        }
        case 0x4204A684u: { // mov edx, 0x7fef
            set(R::Edx,0x7FEFu);pc=0x4204A689u;break;
        }
        case 0x4204A689u: { // sub edx, ecx
            {const U left=g(R::Edx),right=g(R::Ecx),result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204A68Bu;break;
        }
        case 0x4204A68Bu: { // sub ecx, 0x10
            {const U left=g(R::Ecx),right=0x10u,result=(left-right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,false,32u);}pc=0x4204A68Eu;break;
        }
        case 0x4204A68Eu: { // or ecx, edx
            {const U right=g(R::Edx),left=masked(R::Ecx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204A690u;break;
        }
        case 0x4204A690u: { // cmp ecx, 0x80000000
            {const U left=g(R::Ecx),right=0x80000000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A696u;break;
        }
        case 0x4204A696u: { // jae 0x4204a977
            pc=condition(Branch::AE)?0x4204A977u:0x4204A69Cu;break;
        }
        case 0x4204A69Cu: { // mov ecx, 0
            set(R::Ecx,0x0u);pc=0x4204A6A1u;break;
        }
        case 0x4204A6A1u: { // mov edx, 0x3fe7f
            set(R::Edx,0x3FE7Fu);pc=0x4204A6A6u;break;
        }
        case 0x4204A6B3u: { // cvtdq2pd xmm0, xmm0
            sse_register(pc,Op::Cvtdq2pd,0u,0u,R::Eax);pc=0x4204A6B7u;break;
        }
        case 0x4204A6D5u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A6DAu;break;
        }
        case 0x4204A6DAu: { // add eax, 1
            {const U left=g(R::Eax),right=0x1u,result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A6DDu;break;
        }
        case 0x4204A6DDu: { // and eax, 0x1fe
            {const U right=0x1FEu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A6E2u;break;
        }
        case 0x4204A6E2u: { // mulsd xmm3, qword ptr [eax*4 + 0x421675b0]
            sse_memory(pc,Op::Mulsd,3u,(g(R::Eax) * 4u + 0x421675B0u),8u,false);pc=0x4204A6EBu;break;
        }
        case 0x4204A6EBu: { // mulsd xmm5, qword ptr [eax*4 + 0x421675b0]
            sse_memory(pc,Op::Mulsd,5u,(g(R::Eax) * 4u + 0x421675B0u),8u,false);pc=0x4204A6F4u;break;
        }
        case 0x4204A6F4u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A6F6u;break;
        }
        case 0x4204A6F6u: { // addpd xmm6, xmmword ptr [eax*4 + 0x421679c0]
            sse_memory(pc,Op::Addpd,6u,(g(R::Eax) * 4u + 0x421679C0u),16u,false);pc=0x4204A6FFu;break;
        }
        case 0x4204A707u: { // addsd xmm6, xmm0
            sse_register(pc,Op::Addsd,6u,0u,R::Eax);pc=0x4204A70Bu;break;
        }
        case 0x4204A725u: { // subsd xmm4, xmm1
            sse_register(pc,Op::Subsd,4u,1u,R::Eax);pc=0x4204A729u;break;
        }
        case 0x4204A731u: { // and eax, 0x1ff
            {const U right=0x1FFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A736u;break;
        }
        case 0x4204A736u: { // add eax, 1
            {const U left=g(R::Eax),right=0x1u,result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A739u;break;
        }
        case 0x4204A739u: { // and eax, 0x3fe
            {const U right=0x3FEu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A73Eu;break;
        }
        case 0x4204A73Eu: { // mulsd xmm5, qword ptr [eax*4 + 0x421681d0]
            sse_memory(pc,Op::Mulsd,5u,(g(R::Eax) * 4u + 0x421681D0u),8u,false);pc=0x4204A747u;break;
        }
        case 0x4204A747u: { // mulsd xmm2, qword ptr [eax*4 + 0x421681d0]
            sse_memory(pc,Op::Mulsd,2u,(g(R::Eax) * 4u + 0x421681D0u),8u,false);pc=0x4204A750u;break;
        }
        case 0x4204A750u: { // addpd xmm6, xmmword ptr [eax*8 + 0x421689e0]
            sse_memory(pc,Op::Addpd,6u,(g(R::Eax) * 8u + 0x421689E0u),16u,false);pc=0x4204A759u;break;
        }
        case 0x4204A75Du: { // subsd xmm5, xmm0
            sse_register(pc,Op::Subsd,5u,0u,R::Eax);pc=0x4204A761u;break;
        }
        case 0x4204A761u: { // addsd xmm7, xmm2
            sse_register(pc,Op::Addsd,7u,2u,R::Eax);pc=0x4204A765u;break;
        }
        case 0x4204A769u: { // mulsd xmm0, xmm1
            sse_register(pc,Op::Mulsd,0u,1u,R::Eax);pc=0x4204A76Du;break;
        }
        case 0x4204A76Du: { // mulsd xmm1, xmm5
            sse_register(pc,Op::Mulsd,1u,5u,R::Eax);pc=0x4204A771u;break;
        }
        case 0x4204A771u: { // mulsd xmm3, xmm4
            sse_register(pc,Op::Mulsd,3u,4u,R::Eax);pc=0x4204A775u;break;
        }
        case 0x4204A775u: { // subsd xmm2, xmm0
            sse_register(pc,Op::Subsd,2u,0u,R::Eax);pc=0x4204A779u;break;
        }
        case 0x4204A779u: { // mulsd xmm4, xmm5
            sse_register(pc,Op::Mulsd,4u,5u,R::Eax);pc=0x4204A77Du;break;
        }
        case 0x4204A781u: { // subsd xmm2, xmm1
            sse_register(pc,Op::Subsd,2u,1u,R::Eax);pc=0x4204A785u;break;
        }
        case 0x4204A785u: { // addsd xmm6, xmm7
            sse_register(pc,Op::Addsd,6u,7u,R::Eax);pc=0x4204A789u;break;
        }
        case 0x4204A794u: { // subsd xmm2, xmm3
            sse_register(pc,Op::Subsd,2u,3u,R::Eax);pc=0x4204A798u;break;
        }
        case 0x4204A798u: { // subsd xmm0, xmm6
            sse_register(pc,Op::Subsd,0u,6u,R::Eax);pc=0x4204A79Cu;break;
        }
        case 0x4204A7A9u: { // subsd xmm2, xmm4
            sse_register(pc,Op::Subsd,2u,4u,R::Eax);pc=0x4204A7ADu;break;
        }
        case 0x4204A7B1u: { // addsd xmm0, xmm7
            sse_register(pc,Op::Addsd,0u,7u,R::Eax);pc=0x4204A7B5u;break;
        }
        case 0x4204A7B5u: { // subsd xmm7, xmm2
            sse_register(pc,Op::Subsd,7u,2u,R::Eax);pc=0x4204A7B9u;break;
        }
        case 0x4204A7B9u: { // subsd xmm6, xmm2
            sse_register(pc,Op::Subsd,6u,2u,R::Eax);pc=0x4204A7BDu;break;
        }
        case 0x4204A7C1u: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A7C6u;break;
        }
        case 0x4204A7C6u: { // cmp eax, 0x7ff0
            {const U left=g(R::Eax),right=0x7FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A7CBu;break;
        }
        case 0x4204A7CBu: { // jae 0x4204ace8
            pc=condition(Branch::AE)?0x4204ACE8u:0x4204A7D1u;break;
        }
        case 0x4204A7D1u: { // and edx, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204A7D7u;break;
        }
        case 0x4204A7D7u: { // sub eax, 0x3ff0
            {const U left=g(R::Eax),right=0x3FF0u,result=(left-right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,false,32u);}pc=0x4204A7DCu;break;
        }
        case 0x4204A7DCu: { // add eax, edx
            {const U left=g(R::Eax),right=g(R::Edx),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A7DEu;break;
        }
        case 0x4204A7DEu: { // mov edx, 0x40a0
            set(R::Edx,0x40A0u);pc=0x4204A7E3u;break;
        }
        case 0x4204A7E3u: { // sub edx, eax
            {const U left=g(R::Edx),right=g(R::Eax),result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204A7E5u;break;
        }
        case 0x4204A7E5u: { // sub eax, 0x3c70
            {const U left=g(R::Eax),right=0x3C70u,result=(left-right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,false,32u);}pc=0x4204A7EAu;break;
        }
        case 0x4204A7EAu: { // or edx, eax
            {const U right=g(R::Eax),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204A7ECu;break;
        }
        case 0x4204A7ECu: { // cmp edx, 0x80000000
            {const U left=g(R::Edx),right=0x80000000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A7F2u;break;
        }
        case 0x4204A7F2u: { // jae 0x4204b0aa
            pc=condition(Branch::AE)?0x4204B0AAu:0x4204A7F8u;break;
        }
        case 0x4204A7F8u: { // subsd xmm4, xmm6
            sse_register(pc,Op::Subsd,4u,6u,R::Eax);pc=0x4204A7FCu;break;
        }
        case 0x4204A7FCu: { // subsd xmm2, xmm4
            sse_register(pc,Op::Subsd,2u,4u,R::Eax);pc=0x4204A800u;break;
        }
        case 0x4204A810u: { // subsd xmm0, xmm2
            sse_register(pc,Op::Subsd,0u,2u,R::Eax);pc=0x4204A814u;break;
        }
        case 0x4204A818u: { // mov edx, 0x4060
            set(R::Edx,0x4060u);pc=0x4204A81Du;break;
        }
        case 0x4204A826u: { // mulsd xmm3, xmm4
            sse_register(pc,Op::Mulsd,3u,4u,R::Eax);pc=0x4204A82Au;break;
        }
        case 0x4204A82Au: { // subsd xmm6, xmm4
            sse_register(pc,Op::Subsd,6u,4u,R::Eax);pc=0x4204A82Eu;break;
        }
        case 0x4204A82Eu: { // subsd xmm1, xmm5
            sse_register(pc,Op::Subsd,1u,5u,R::Eax);pc=0x4204A832u;break;
        }
        case 0x4204A832u: { // mulsd xmm3, xmm2
            sse_register(pc,Op::Mulsd,3u,2u,R::Eax);pc=0x4204A836u;break;
        }
        case 0x4204A836u: { // mulsd xmm5, xmm6
            sse_register(pc,Op::Mulsd,5u,6u,R::Eax);pc=0x4204A83Au;break;
        }
        case 0x4204A842u: { // mulsd xmm4, xmm1
            sse_register(pc,Op::Mulsd,4u,1u,R::Eax);pc=0x4204A846u;break;
        }
        case 0x4204A846u: { // cvtsd2si eax, xmm3
            sse_register(pc,Op::Cvtsd2si32,0u,3u,R::Eax);pc=0x4204A84Au;break;
        }
        case 0x4204A84Au: { // mulsd xmm6, xmm1
            sse_register(pc,Op::Mulsd,6u,1u,R::Eax);pc=0x4204A84Eu;break;
        }
        case 0x4204A856u: { // addsd xmm5, xmm4
            sse_register(pc,Op::Addsd,5u,4u,R::Eax);pc=0x4204A85Au;break;
        }
        case 0x4204A85Fu: { // addsd xmm5, xmm6
            sse_register(pc,Op::Addsd,5u,6u,R::Eax);pc=0x4204A863u;break;
        }
        case 0x4204A863u: { // mov edx, 0x1ff7f
            set(R::Edx,0x1FF7Fu);pc=0x4204A868u;break;
        }
        case 0x4204A868u: { // sub edx, eax
            {const U left=g(R::Edx),right=g(R::Eax),result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204A86Au;break;
        }
        case 0x4204A86Au: { // add eax, 0x1e1ff
            {const U left=g(R::Eax),right=0x1E1FFu,result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A86Fu;break;
        }
        case 0x4204A86Fu: { // or edx, eax
            {const U right=g(R::Eax),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204A871u;break;
        }
        case 0x4204A871u: { // sub eax, 0x1e1ff
            {const U left=g(R::Eax),right=0x1E1FFu,result=(left-right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,false,32u);}pc=0x4204A876u;break;
        }
        case 0x4204A876u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A879u;break;
        }
        case 0x4204A879u: { // jle 0x4204ae2e
            pc=condition(Branch::LE)?0x4204AE2Eu:0x4204A87Fu;break;
        }
        case 0x4204A87Fu: { // add ecx, eax
            {const U left=g(R::Ecx),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,true,32u);}pc=0x4204A881u;break;
        }
        case 0x4204A881u: { // and eax, 0x7f
            {const U right=0x7Fu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A884u;break;
        }
        case 0x4204A884u: { // and ecx, 0xffffff80
            {const U right=0xFFFFFF80u,left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204A887u;break;
        }
        case 0x4204A887u: { // add ecx, 0x1ff80
            {const U left=g(R::Ecx),right=0x1FF80u,result=(left+right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,true,32u);}pc=0x4204A88Du;break;
        }
        case 0x4204A88Du: { // addsd xmm4, xmm0
            sse_register(pc,Op::Addsd,4u,0u,R::Eax);pc=0x4204A891u;break;
        }
        case 0x4204A895u: { // addsd xmm3, qword ptr [0x4216aa80]
            sse_memory(pc,Op::Addsd,3u,(0x4216AA80u),8u,false);pc=0x4204A89Du;break;
        }
        case 0x4204A89Du: { // mulpd xmm2, xmm7
            sse_register(pc,Op::Mulpd,2u,7u,R::Eax);pc=0x4204A8A1u;break;
        }
        case 0x4204A8A1u: { // subsd xmm3, qword ptr [0x4216aa80]
            sse_memory(pc,Op::Subsd,3u,(0x4216AA80u),8u,false);pc=0x4204A8A9u;break;
        }
        case 0x4204A8A9u: { // mulpd xmm7, xmm7
            sse_register(pc,Op::Mulpd,7u,7u,R::Eax);pc=0x4204A8ADu;break;
        }
        case 0x4204A8ADu: { // subsd xmm0, xmm3
            sse_register(pc,Op::Subsd,0u,3u,R::Eax);pc=0x4204A8B1u;break;
        }
        case 0x4204A8B1u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A8B3u;break;
        }
        case 0x4204A8B3u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A8B5u;break;
        }
        case 0x4204A8B5u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A8B7u;break;
        }
        case 0x4204A8B7u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204A8B9u;break;
        }
        case 0x4204A8C9u: { // mulpd xmm1, xmm7
            sse_register(pc,Op::Mulpd,1u,7u,R::Eax);pc=0x4204A8CDu;break;
        }
        case 0x4204A8CDu: { // addpd xmm2, xmm1
            sse_register(pc,Op::Addpd,2u,1u,R::Eax);pc=0x4204A8D1u;break;
        }
        case 0x4204A8D6u: { // mulsd xmm2, xmm7
            sse_register(pc,Op::Mulsd,2u,7u,R::Eax);pc=0x4204A8DAu;break;
        }
        case 0x4204A8DEu: { // mov edx, 0x3f80
            set(R::Edx,0x3F80u);pc=0x4204A8E3u;break;
        }
        case 0x4204A8E3u: { // addsd xmm2, xmm1
            sse_register(pc,Op::Addsd,2u,1u,R::Eax);pc=0x4204A8E7u;break;
        }
        case 0x4204A8ECu: { // addsd xmm2, xmm4
            sse_register(pc,Op::Addsd,2u,4u,R::Eax);pc=0x4204A8F0u;break;
        }
        case 0x4204A8FCu: { // mulsd xmm2, qword ptr [esp + 0xc]
            sse_memory(pc,Op::Mulsd,2u,(g(R::Esp) + 0xCu),8u,true);pc=0x4204A902u;break;
        }
        case 0x4204A902u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204A906u;break;
        }
        case 0x4204A918u: { // addsd xmm5, xmm2
            sse_register(pc,Op::Addsd,5u,2u,R::Eax);pc=0x4204A91Cu;break;
        }
        case 0x4204A91Cu: { // mulpd xmm3, xmm1
            sse_register(pc,Op::Mulpd,3u,1u,R::Eax);pc=0x4204A920u;break;
        }
        case 0x4204A920u: { // addsd xmm0, xmm5
            sse_register(pc,Op::Addsd,0u,5u,R::Eax);pc=0x4204A924u;break;
        }
        case 0x4204A928u: { // mulpd xmm6, xmm0
            sse_register(pc,Op::Mulpd,6u,0u,R::Eax);pc=0x4204A92Cu;break;
        }
        case 0x4204A92Cu: { // mulsd xmm4, xmm0
            sse_register(pc,Op::Mulsd,4u,0u,R::Eax);pc=0x4204A930u;break;
        }
        case 0x4204A930u: { // mulpd xmm0, xmm0
            sse_register(pc,Op::Mulpd,0u,0u,R::Eax);pc=0x4204A934u;break;
        }
        case 0x4204A934u: { // addpd xmm7, xmm6
            sse_register(pc,Op::Addpd,7u,6u,R::Eax);pc=0x4204A938u;break;
        }
        case 0x4204A938u: { // mulpd xmm7, xmm0
            sse_register(pc,Op::Mulpd,7u,0u,R::Eax);pc=0x4204A93Cu;break;
        }
        case 0x4204A93Cu: { // mulsd xmm0, xmm3
            sse_register(pc,Op::Mulsd,0u,3u,R::Eax);pc=0x4204A940u;break;
        }
        case 0x4204A945u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204A949u;break;
        }
        case 0x4204A94Eu: { // mulsd xmm6, xmm3
            sse_register(pc,Op::Mulsd,6u,3u,R::Eax);pc=0x4204A952u;break;
        }
        case 0x4204A952u: { // mulsd xmm4, xmm3
            sse_register(pc,Op::Mulsd,4u,3u,R::Eax);pc=0x4204A956u;break;
        }
        case 0x4204A956u: { // addsd xmm0, xmm5
            sse_register(pc,Op::Addsd,0u,5u,R::Eax);pc=0x4204A95Au;break;
        }
        case 0x4204A95Au: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204A95Du;break;
        }
        case 0x4204A95Du: { // addsd xmm0, xmm6
            sse_register(pc,Op::Addsd,0u,6u,R::Eax);pc=0x4204A961u;break;
        }
        case 0x4204A961u: { // addsd xmm0, xmm4
            sse_register(pc,Op::Addsd,0u,4u,R::Eax);pc=0x4204A965u;break;
        }
        case 0x4204A965u: { // addsd xmm0, xmm3
            sse_register(pc,Op::Addsd,0u,3u,R::Eax);pc=0x4204A969u;break;
        }
        case 0x4204A96Fu: { // fld qword ptr [esp + 4]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x4u),8u,0u,true);pc=0x4204A973u;break;
        }
        case 0x4204A973u: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204A976u;break;
        }
        case 0x4204A976u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204A99Au: { // cmp ecx, 0x7ff00000
            {const U left=g(R::Ecx),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A9A0u;break;
        }
        case 0x4204A9A0u: { // jae 0x4204aa80
            pc=condition(Branch::AE)?0x4204AA80u:0x4204A9A6u;break;
        }
        case 0x4204A9A6u: { // or eax, ecx
            {const U right=g(R::Ecx),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204A9A8u;break;
        }
        case 0x4204A9A8u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A9ABu;break;
        }
        case 0x4204A9ABu: { // je 0x4204ada5
            pc=condition(Branch::E)?0x4204ADA5u:0x4204A9B1u;break;
        }
        case 0x4204A9B1u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A9B4u;break;
        }
        case 0x4204A9B4u: { // jge 0x4204aabf
            pc=condition(Branch::GE)?0x4204AABFu:0x4204A9BAu;break;
        }
        case 0x4204A9BAu: { // neg edx
            {const U old=g(R::Edx),result=0u-old;set(R::Edx,result);arithmetic(0u,old,result,false,32u);}pc=0x4204A9BCu;break;
        }
        case 0x4204A9BCu: { // add edx, 0x7fef
            {const U left=g(R::Edx),right=0x7FEFu,result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204A9C2u;break;
        }
        case 0x4204A9CBu: { // mov ecx, 0x3f3
            set(R::Ecx,0x3F3u);pc=0x4204A9D0u;break;
        }
        case 0x4204A9F1u: { // mov ecx, edx
            cpu.reg(R::Ecx)=cpu.reg(R::Edx);pc=0x4204A9F3u;break;
        }
        case 0x4204A9F3u: { // and edx, 0x7fff
            {const U right=0x7FFFu,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204A9F9u;break;
        }
        case 0x4204A9F9u: { // cmp edx, 0x7ff0
            {const U left=g(R::Edx),right=0x7FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204A9FFu;break;
        }
        case 0x4204A9FFu: { // jae 0x4204aba8
            pc=condition(Branch::AE)?0x4204ABA8u:0x4204AA05u;break;
        }
        case 0x4204AA05u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AA0Au;break;
        }
        case 0x4204AA0Au: { // cmp eax, 0xff
            {const U left=g(R::Eax),right=0xFFu,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AA0Fu;break;
        }
        case 0x4204AA0Fu: { // jne 0x4204aca1
            pc=condition(Branch::NE)?0x4204ACA1u:0x4204AA15u;break;
        }
        case 0x4204AA21u: { // mov ecx, 0x3f4
            set(R::Ecx,0x3F4u);pc=0x4204AA26u;break;
        }
        case 0x4204AA4Fu: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AA54u;break;
        }
        case 0x4204AA54u: { // mov ecx, 0x3ff01
            set(R::Ecx,0x3FF01u);pc=0x4204AA59u;break;
        }
        case 0x4204AA59u: { // add ecx, eax
            {const U left=g(R::Ecx),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AA5Bu;break;
        }
        case 0x4204AA5Bu: { // and ecx, 0x40000
            {const U right=0x40000u,left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204AA61u;break;
        }
        case 0x4204AA61u: { // cmp edx, 0x10
            {const U left=g(R::Edx),right=0x10u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AA64u;break;
        }
        case 0x4204AA64u: { // jb 0x4204aac4
            pc=condition(Branch::B)?0x4204AAC4u:0x4204AA66u;break;
        }
        case 0x4204AA66u: { // mov edx, 0xbfe7f
            set(R::Edx,0xBFE7Fu);pc=0x4204AA6Bu;break;
        }
        case 0x4204AA7Bu: { // jmp 0x4204a6a6
            pc=0x4204A6A6u;break;
        }
        case 0x4204AA99u: { // mov ecx, eax
            cpu.reg(R::Ecx)=cpu.reg(R::Eax);pc=0x4204AA9Bu;break;
        }
        case 0x4204AA9Bu: { // and eax, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AAA0u;break;
        }
        case 0x4204AAA0u: { // cmp eax, 0x7ff00000
            {const U left=g(R::Eax),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AAA5u;break;
        }
        case 0x4204AAA5u: { // jb 0x4204ad1d
            pc=condition(Branch::B)?0x4204AD1Du:0x4204AAABu;break;
        }
        case 0x4204AAABu: { // ja 0x4204ac8f
            pc=condition(Branch::A)?0x4204AC8Fu:0x4204AAB1u;break;
        }
        case 0x4204AAB1u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AAB4u;break;
        }
        case 0x4204AAB4u: { // ja 0x4204ac8f
            pc=condition(Branch::A)?0x4204AC8Fu:0x4204AABAu;break;
        }
        case 0x4204AABAu: { // jmp 0x4204ad1d
            pc=0x4204AD1Du;break;
        }
        case 0x4204AABFu: { // mov ecx, 0
            set(R::Ecx,0x0u);pc=0x4204AAC4u;break;
        }
        case 0x4204AAC8u: { // mov eax, 0x43f0
            set(R::Eax,0x43F0u);pc=0x4204AACDu;break;
        }
        case 0x4204AAE2u: { // mulsd xmm0, xmm4
            sse_register(pc,Op::Mulsd,0u,4u,R::Eax);pc=0x4204AAE6u;break;
        }
        case 0x4204AAF3u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AAF6u;break;
        }
        case 0x4204AAF6u: { // je 0x4204ab4a
            pc=condition(Branch::E)?0x4204AB4Au:0x4204AAF8u;break;
        }
        case 0x4204AB16u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AB1Bu;break;
        }
        case 0x4204AB1Bu: { // add eax, 1
            {const U left=g(R::Eax),right=0x1u,result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AB1Eu;break;
        }
        case 0x4204AB1Eu: { // and eax, 0x1fe
            {const U right=0x1FEu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AB23u;break;
        }
        case 0x4204AB23u: { // mulsd xmm7, qword ptr [eax*4 + 0x42166990]
            sse_memory(pc,Op::Mulsd,7u,(g(R::Eax) * 4u + 0x42166990u),8u,false);pc=0x4204AB2Cu;break;
        }
        case 0x4204AB35u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AB37u;break;
        }
        case 0x4204AB40u: { // mov edx, 0x43e7f
            set(R::Edx,0x43E7Fu);pc=0x4204AB45u;break;
        }
        case 0x4204AB45u: { // jmp 0x4204a6a6
            pc=0x4204A6A6u;break;
        }
        case 0x4204AB4Au: { // mov edx, eax
            cpu.reg(R::Edx)=cpu.reg(R::Eax);pc=0x4204AB4Cu;break;
        }
        case 0x4204AB4Cu: { // and edx, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AB52u;break;
        }
        case 0x4204AB52u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AB55u;break;
        }
        case 0x4204AB55u: { // jne 0x4204aaf8
            pc=condition(Branch::NE)?0x4204AAF8u:0x4204AB57u;break;
        }
        case 0x4204AB57u: { // mov edx, dword ptr [esp + 0x10]
            set(R::Edx,load((g(R::Esp) + 0x10u),4u,true));pc=0x4204AB5Bu;break;
        }
        case 0x4204AB5Bu: { // and edx, 0x80000000
            {const U right=0x80000000u,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AB61u;break;
        }
        case 0x4204AB61u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AB64u;break;
        }
        case 0x4204AB64u: { // je 0x4204ab97
            pc=condition(Branch::E)?0x4204AB97u:0x4204AB66u;break;
        }
        case 0x4204AB66u: { // shl ecx, 0xd
            shift(R::Ecx,32u,0u,13u,true,false);pc=0x4204AB69u;break;
        }
        case 0x4204AB69u: { // and eax, ecx
            {const U right=g(R::Ecx),left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AB6Bu;break;
        }
        case 0x4204AB6Bu: { // mov edx, 0x7ff00000
            set(R::Edx,0x7FF00000u);pc=0x4204AB70u;break;
        }
        case 0x4204AB70u: { // or edx, eax
            {const U right=g(R::Eax),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AB72u;break;
        }
        case 0x4204AB89u: { // divsd xmm1, xmm2
            sse_register(pc,Op::Divsd,1u,2u,R::Eax);pc=0x4204AB8Du;break;
        }
        case 0x4204AB8Du: { // mov edx, 0x1b
            set(R::Edx,0x1Bu);pc=0x4204AB92u;break;
        }
        case 0x4204AB92u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204AB97u: { // shl ecx, 0xd
            shift(R::Ecx,32u,0u,13u,true,false);pc=0x4204AB9Au;break;
        }
        case 0x4204AB9Au: { // and eax, ecx
            {const U right=g(R::Ecx),left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AB9Cu;break;
        }
        case 0x4204AB9Cu: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AB9Fu;break;
        }
        case 0x4204AB9Fu: { // jne 0x4204ac49
            pc=condition(Branch::NE)?0x4204AC49u:0x4204ABA5u;break;
        }
        case 0x4204ABA5u: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204ABA7u;break;
        }
        case 0x4204ABA7u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204ABC0u: { // and ecx, 0xff
            {const U right=0xFFu,left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204ABC6u;break;
        }
        case 0x4204ABC6u: { // cmp ecx, 0xff
            {const U left=g(R::Ecx),right=0xFFu,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ABCCu;break;
        }
        case 0x4204ABCCu: { // jne 0x4204ac8f
            pc=condition(Branch::NE)?0x4204AC8Fu:0x4204ABD2u;break;
        }
        case 0x4204ABD7u: { // and ecx, 0x8000
            {const U right=0x8000u,left=masked(R::Ecx,right,0u),result=(left&right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204ABDDu;break;
        }
        case 0x4204ABDDu: { // cmp ecx, 0
            {const U left=g(R::Ecx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ABE0u;break;
        }
        case 0x4204ABE0u: { // je 0x4204ac73
            pc=condition(Branch::E)?0x4204AC73u:0x4204ABE6u;break;
        }
        case 0x4204ABE6u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204ABEBu;break;
        }
        case 0x4204ABEBu: { // cmp eax, 0xff
            {const U left=g(R::Eax),right=0xFFu,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ABF0u;break;
        }
        case 0x4204ABF0u: { // jne 0x4204ac57
            pc=condition(Branch::NE)?0x4204AC57u:0x4204ABF2u;break;
        }
        case 0x4204ABFEu: { // mov ecx, 0x3f4
            set(R::Ecx,0x3F4u);pc=0x4204AC03u;break;
        }
        case 0x4204AC28u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AC2Du;break;
        }
        case 0x4204AC2Du: { // cmp eax, 0xff
            {const U left=g(R::Eax),right=0xFFu,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AC32u;break;
        }
        case 0x4204AC32u: { // je 0x4204ac57
            pc=condition(Branch::E)?0x4204AC57u:0x4204AC34u;break;
        }
        case 0x4204AC3Fu: { // and eax, 0x8000
            {const U right=0x8000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AC44u;break;
        }
        case 0x4204AC44u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AC47u;break;
        }
        case 0x4204AC47u: { // je 0x4204ac50
            pc=condition(Branch::E)?0x4204AC50u:0x4204AC49u;break;
        }
        case 0x4204AC49u: { // fld qword ptr [0x4216ab10]
            x87(pc,Op::Fld64,0u,(0x4216AB10u),8u,0u,false);pc=0x4204AC4Fu;break;
        }
        case 0x4204AC4Fu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AC50u: { // fld qword ptr [0x4216ab08]
            x87(pc,Op::Fld64,0u,(0x4216AB08u),8u,0u,false);pc=0x4204AC56u;break;
        }
        case 0x4204AC56u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AC62u: { // and eax, 0x8000
            {const U right=0x8000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AC67u;break;
        }
        case 0x4204AC67u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AC6Au;break;
        }
        case 0x4204AC6Au: { // je 0x4204ad8f
            pc=condition(Branch::E)?0x4204AD8Fu:0x4204AC70u;break;
        }
        case 0x4204AC70u: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204AC72u;break;
        }
        case 0x4204AC72u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AC7Eu: { // and eax, 0x8000
            {const U right=0x8000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AC83u;break;
        }
        case 0x4204AC83u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AC86u;break;
        }
        case 0x4204AC86u: { // je 0x4204ad8f
            pc=condition(Branch::E)?0x4204AD8Fu:0x4204AC8Cu;break;
        }
        case 0x4204AC8Cu: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204AC8Eu;break;
        }
        case 0x4204AC8Eu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AC8Fu: { // addsd xmm4, xmm4
            sse_register(pc,Op::Addsd,4u,4u,R::Eax);pc=0x4204AC93u;break;
        }
        case 0x4204AC97u: { // mov edx, 0x3ee
            set(R::Edx,0x3EEu);pc=0x4204AC9Cu;break;
        }
        case 0x4204AC9Cu: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204ACB4u: { // and edx, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204ACBAu;break;
        }
        case 0x4204ACBAu: { // or eax, edx
            {const U right=g(R::Edx),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204ACBCu;break;
        }
        case 0x4204ACBCu: { // mov ecx, 0
            set(R::Ecx,0x0u);pc=0x4204ACC1u;break;
        }
        case 0x4204ACC1u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ACC4u;break;
        }
        case 0x4204ACC4u: { // je 0x4204ab4a
            pc=condition(Branch::E)?0x4204AB4Au:0x4204ACCAu;break;
        }
        case 0x4204ACDAu: { // mulsd xmm1, xmm1
            sse_register(pc,Op::Mulsd,1u,1u,R::Eax);pc=0x4204ACDEu;break;
        }
        case 0x4204ACDEu: { // mov edx, 0x1c
            set(R::Edx,0x1Cu);pc=0x4204ACE3u;break;
        }
        case 0x4204ACE3u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204ACF8u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ACFBu;break;
        }
        case 0x4204ACFBu: { // jne 0x4204ad1d
            pc=condition(Branch::NE)?0x4204AD1Du:0x4204ACFDu;break;
        }
        case 0x4204AD06u: { // cmp edx, 0x3ff00000
            {const U left=g(R::Edx),right=0x3FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD0Cu;break;
        }
        case 0x4204AD0Cu: { // je 0x4204adfb
            pc=condition(Branch::E)?0x4204ADFBu:0x4204AD12u;break;
        }
        case 0x4204AD12u: { // cmp edx, 0xbff00000
            {const U left=g(R::Edx),right=0xBFF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD18u;break;
        }
        case 0x4204AD18u: { // jne 0x4204ad1d
            pc=condition(Branch::NE)?0x4204AD1Du:0x4204AD1Au;break;
        }
        case 0x4204AD1Au: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x4204AD1Cu;break;
        }
        case 0x4204AD1Cu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AD35u: { // and eax, 0xff
            {const U right=0xFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AD3Au;break;
        }
        case 0x4204AD3Au: { // cmp eax, 0xff
            {const U left=g(R::Eax),right=0xFFu,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD3Fu;break;
        }
        case 0x4204AD3Fu: { // jne 0x4204ad96
            pc=condition(Branch::NE)?0x4204AD96u:0x4204AD41u;break;
        }
        case 0x4204AD4Cu: { // and eax, 0x8000
            {const U right=0x8000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AD51u;break;
        }
        case 0x4204AD51u: { // xor ecx, 0xbff00000
            {const U right=0xBFF00000u,left=g(R::Ecx),result=(left^right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204AD57u;break;
        }
        case 0x4204AD57u: { // or edx, ecx
            {const U right=g(R::Ecx),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AD59u;break;
        }
        case 0x4204AD59u: { // cmp edx, 0
            {const U left=g(R::Edx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD5Cu;break;
        }
        case 0x4204AD5Cu: { // je 0x4204adfb
            pc=condition(Branch::E)?0x4204ADFBu:0x4204AD62u;break;
        }
        case 0x4204AD62u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD65u;break;
        }
        case 0x4204AD65u: { // je 0x4204ad7b
            pc=condition(Branch::E)?0x4204AD7Bu:0x4204AD67u;break;
        }
        case 0x4204AD6Cu: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AD71u;break;
        }
        case 0x4204AD71u: { // cmp eax, 0x3ff0
            {const U left=g(R::Eax),right=0x3FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD76u;break;
        }
        case 0x4204AD76u: { // jb 0x4204ad8f
            pc=condition(Branch::B)?0x4204AD8Fu:0x4204AD78u;break;
        }
        case 0x4204AD78u: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204AD7Au;break;
        }
        case 0x4204AD7Au: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AD80u: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AD85u;break;
        }
        case 0x4204AD85u: { // cmp eax, 0x3ff0
            {const U left=g(R::Eax),right=0x3FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AD8Au;break;
        }
        case 0x4204AD8Au: { // jae 0x4204ad8f
            pc=condition(Branch::AE)?0x4204AD8Fu:0x4204AD8Cu;break;
        }
        case 0x4204AD8Cu: { // fldz
            x87(pc,Op::Fldz,0u,0u,0u,0u,false);pc=0x4204AD8Eu;break;
        }
        case 0x4204AD8Eu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AD8Fu: { // fld qword ptr [0x4216ab00]
            x87(pc,Op::Fld64,0u,(0x4216AB00u),8u,0u,false);pc=0x4204AD95u;break;
        }
        case 0x4204AD95u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AD96u: { // addsd xmm2, xmm2
            sse_register(pc,Op::Addsd,2u,2u,R::Eax);pc=0x4204AD9Au;break;
        }
        case 0x4204AD9Eu: { // mov edx, 0x3ee
            set(R::Edx,0x3EEu);pc=0x4204ADA3u;break;
        }
        case 0x4204ADA3u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204ADB2u: { // and edx, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204ADB8u;break;
        }
        case 0x4204ADB8u: { // mov ecx, eax
            cpu.reg(R::Ecx)=cpu.reg(R::Eax);pc=0x4204ADBAu;break;
        }
        case 0x4204ADBAu: { // or eax, edx
            {const U right=g(R::Edx),left=masked(R::Eax,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204ADBCu;break;
        }
        case 0x4204ADC4u: { // mov edx, 0x1a
            set(R::Edx,0x1Au);pc=0x4204ADC9u;break;
        }
        case 0x4204ADC9u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ADCCu;break;
        }
        case 0x4204ADCCu: { // je 0x4204adfe
            pc=condition(Branch::E)?0x4204ADFEu:0x4204ADCEu;break;
        }
        case 0x4204ADD2u: { // mov edx, 0x1d
            set(R::Edx,0x1Du);pc=0x4204ADD7u;break;
        }
        case 0x4204ADD7u: { // and eax, 0x7fffffff
            {const U right=0x7FFFFFFFu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204ADDCu;break;
        }
        case 0x4204ADDCu: { // cmp eax, 0x7ff00000
            {const U left=g(R::Eax),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ADE1u;break;
        }
        case 0x4204ADE1u: { // ja 0x4204adfe
            pc=condition(Branch::A)?0x4204ADFEu:0x4204ADE3u;break;
        }
        case 0x4204ADE3u: { // jb 0x4204adea
            pc=condition(Branch::B)?0x4204ADEAu:0x4204ADE5u;break;
        }
        case 0x4204ADE5u: { // cmp ecx, 0
            {const U left=g(R::Ecx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204ADE8u;break;
        }
        case 0x4204ADE8u: { // ja 0x4204adfe
            pc=condition(Branch::A)?0x4204ADFEu:0x4204ADEAu;break;
        }
        case 0x4204ADEAu: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204ADEDu;break;
        }
        case 0x4204ADF3u: { // fld qword ptr [esp + 4]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x4u),8u,0u,true);pc=0x4204ADF7u;break;
        }
        case 0x4204ADF7u: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204ADFAu;break;
        }
        case 0x4204ADFAu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204ADFBu: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x4204ADFDu;break;
        }
        case 0x4204ADFDu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204ADFEu: { // sub esp, 0x1c
            {const U left=g(R::Esp),right=0x1Cu,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204AE01u;break;
        }
        case 0x4204AE07u: { // mov dword ptr [esp + 0xc], edx
            store((g(R::Esp) + 0xCu),g(R::Edx),4u,true);pc=0x4204AE0Bu;break;
        }
        case 0x4204AE0Bu: { // mov edx, esp
            cpu.reg(R::Edx)=cpu.reg(R::Esp);pc=0x4204AE0Du;break;
        }
        case 0x4204AE0Du: { // add edx, 0x10
            {const U left=g(R::Edx),right=0x10u,result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE10u;break;
        }
        case 0x4204AE10u: { // mov dword ptr [esp + 8], edx
            store((g(R::Esp) + 0x8u),g(R::Edx),4u,true);pc=0x4204AE14u;break;
        }
        case 0x4204AE14u: { // add edx, 0x18
            {const U left=g(R::Edx),right=0x18u,result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE17u;break;
        }
        case 0x4204AE17u: { // mov dword ptr [esp + 4], edx
            store((g(R::Esp) + 0x4u),g(R::Edx),4u,true);pc=0x4204AE1Bu;break;
        }
        case 0x4204AE1Bu: { // sub edx, 8
            {const U left=g(R::Edx),right=0x8u,result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204AE1Eu;break;
        }
        case 0x4204AE1Eu: { // mov dword ptr [esp], edx
            store((g(R::Esp)),g(R::Edx),4u,true);pc=0x4204AE21u;break;
        }
        case 0x4204AE21u: { // call 0x420454d7
            report_sse_tail();pc=0x4204AE26u;break;
        }
        case 0x4204AE26u: { // fld qword ptr [esp + 0x10]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x10u),8u,0u,true);pc=0x4204AE2Au;break;
        }
        case 0x4204AE2Au: { // add esp, 0x1c
            {const U left=g(R::Esp),right=0x1Cu,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE2Du;break;
        }
        case 0x4204AE2Du: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204AE2Eu: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AE31u;break;
        }
        case 0x4204AE31u: { // jle 0x4204ae5b
            pc=condition(Branch::LE)?0x4204AE5Bu:0x4204AE33u;break;
        }
        case 0x4204AE33u: { // cmp eax, 0x40000
            {const U left=g(R::Eax),right=0x40000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AE38u;break;
        }
        case 0x4204AE38u: { // jae 0x4204b07a
            pc=condition(Branch::AE)?0x4204B07Au:0x4204AE3Eu;break;
        }
        case 0x4204AE3Eu: { // push esi
            cpu.push_word(g(R::Esi));pc=0x4204AE3Fu;break;
        }
        case 0x4204AE3Fu: { // mov edx, eax
            cpu.reg(R::Edx)=cpu.reg(R::Eax);pc=0x4204AE41u;break;
        }
        case 0x4204AE41u: { // and eax, 0x7f
            {const U right=0x7Fu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AE44u;break;
        }
        case 0x4204AE44u: { // add ecx, 0x3ff00
            {const U left=g(R::Ecx),right=0x3FF00u,result=(left+right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE4Au;break;
        }
        case 0x4204AE4Au: { // sub edx, 0x80
            {const U left=g(R::Edx),right=0x80u,result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204AE50u;break;
        }
        case 0x4204AE50u: { // and edx, 0xffffff80
            {const U right=0xFFFFFF80u,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AE53u;break;
        }
        case 0x4204AE53u: { // push edi
            cpu.push_word(g(R::Edi));pc=0x4204AE54u;break;
        }
        case 0x4204AE54u: { // mov edi, 0x3ff0
            set(R::Edi,0x3FF0u);pc=0x4204AE59u;break;
        }
        case 0x4204AE59u: { // jmp 0x4204ae81
            pc=0x4204AE81u;break;
        }
        case 0x4204AE5Bu: { // cmp eax, 0xfffc0200
            {const U left=g(R::Eax),right=0xFFFC0200u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AE60u;break;
        }
        case 0x4204AE60u: { // jle 0x4204b057
            pc=condition(Branch::LE)?0x4204B057u:0x4204AE66u;break;
        }
        case 0x4204AE66u: { // push esi
            cpu.push_word(g(R::Esi));pc=0x4204AE67u;break;
        }
        case 0x4204AE67u: { // mov edx, eax
            cpu.reg(R::Edx)=cpu.reg(R::Eax);pc=0x4204AE69u;break;
        }
        case 0x4204AE69u: { // and eax, 0x7f
            {const U right=0x7Fu,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AE6Cu;break;
        }
        case 0x4204AE6Cu: { // add ecx, 0x80
            {const U left=g(R::Ecx),right=0x80u,result=(left+right)&mask(32u);set(R::Ecx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE72u;break;
        }
        case 0x4204AE72u: { // and edx, 0xffffff80
            {const U right=0xFFFFFF80u,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204AE75u;break;
        }
        case 0x4204AE75u: { // add edx, 0x3fe80
            {const U left=g(R::Edx),right=0x3FE80u,result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AE7Bu;break;
        }
        case 0x4204AE7Bu: { // push edi
            cpu.push_word(g(R::Edi));pc=0x4204AE7Cu;break;
        }
        case 0x4204AE7Cu: { // mov edi, 0
            set(R::Edi,0x0u);pc=0x4204AE81u;break;
        }
        case 0x4204AE81u: { // addsd xmm4, xmm0
            sse_register(pc,Op::Addsd,4u,0u,R::Eax);pc=0x4204AE85u;break;
        }
        case 0x4204AE89u: { // addsd xmm3, qword ptr [0x4216aa80]
            sse_memory(pc,Op::Addsd,3u,(0x4216AA80u),8u,false);pc=0x4204AE91u;break;
        }
        case 0x4204AE91u: { // mov esi, edx
            cpu.reg(R::Esi)=cpu.reg(R::Edx);pc=0x4204AE93u;break;
        }
        case 0x4204AE93u: { // sub esi, 0x1ff80
            {const U left=g(R::Esi),right=0x1FF80u,result=(left-right)&mask(32u);set(R::Esi,result);arithmetic(left,right,result,false,32u);}pc=0x4204AE99u;break;
        }
        case 0x4204AE99u: { // mulpd xmm2, xmm7
            sse_register(pc,Op::Mulpd,2u,7u,R::Eax);pc=0x4204AE9Du;break;
        }
        case 0x4204AE9Du: { // subsd xmm3, qword ptr [0x4216aa80]
            sse_memory(pc,Op::Subsd,3u,(0x4216AA80u),8u,false);pc=0x4204AEA5u;break;
        }
        case 0x4204AEA5u: { // mulpd xmm7, xmm7
            sse_register(pc,Op::Mulpd,7u,7u,R::Eax);pc=0x4204AEA9u;break;
        }
        case 0x4204AEA9u: { // subsd xmm0, xmm3
            sse_register(pc,Op::Subsd,0u,3u,R::Eax);pc=0x4204AEADu;break;
        }
        case 0x4204AEADu: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEAFu;break;
        }
        case 0x4204AEAFu: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEB1u;break;
        }
        case 0x4204AEB1u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEB3u;break;
        }
        case 0x4204AEB3u: { // add eax, eax
            {const U left=g(R::Eax),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEB5u;break;
        }
        case 0x4204AEC5u: { // mulpd xmm1, xmm7
            sse_register(pc,Op::Mulpd,1u,7u,R::Eax);pc=0x4204AEC9u;break;
        }
        case 0x4204AEC9u: { // addpd xmm2, xmm1
            sse_register(pc,Op::Addpd,2u,1u,R::Eax);pc=0x4204AECDu;break;
        }
        case 0x4204AED2u: { // mulsd xmm2, xmm7
            sse_register(pc,Op::Mulsd,2u,7u,R::Eax);pc=0x4204AED6u;break;
        }
        case 0x4204AED6u: { // addsd xmm2, xmm1
            sse_register(pc,Op::Addsd,2u,1u,R::Eax);pc=0x4204AEDAu;break;
        }
        case 0x4204AEDAu: { // addsd xmm2, xmm4
            sse_register(pc,Op::Addsd,2u,4u,R::Eax);pc=0x4204AEDEu;break;
        }
        case 0x4204AEEAu: { // sub edx, 0x1ff80
            {const U left=g(R::Edx),right=0x1FF80u,result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204AEF0u;break;
        }
        case 0x4204AEF0u: { // neg edx
            {const U old=g(R::Edx),result=0u-old;set(R::Edx,result);arithmetic(0u,old,result,false,32u);}pc=0x4204AEF2u;break;
        }
        case 0x4204AEF2u: { // sar edx, 7
            shift(R::Edx,32u,0u,7u,false,true);pc=0x4204AEF5u;break;
        }
        case 0x4204AEF5u: { // add edx, 2
            {const U left=g(R::Edx),right=0x2u,result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEF8u;break;
        }
        case 0x4204AEF8u: { // mov eax, edx
            cpu.reg(R::Eax)=cpu.reg(R::Edx);pc=0x4204AEFAu;break;
        }
        case 0x4204AEFAu: { // and eax, 0x20
            {const U right=0x20u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AEFDu;break;
        }
        case 0x4204AEFDu: { // add edx, eax
            {const U left=g(R::Edx),right=g(R::Eax),result=(left+right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,true,32u);}pc=0x4204AEFFu;break;
        }
        case 0x4204AF03u: { // mov eax, 0x3f80
            set(R::Eax,0x3F80u);pc=0x4204AF08u;break;
        }
        case 0x4204AF0Du: { // mulsd xmm2, qword ptr [esp + 0x14]
            sse_memory(pc,Op::Mulsd,2u,(g(R::Esp) + 0x14u),8u,true);pc=0x4204AF13u;break;
        }
        case 0x4204AF13u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204AF17u;break;
        }
        case 0x4204AF29u: { // addsd xmm5, xmm2
            sse_register(pc,Op::Addsd,5u,2u,R::Eax);pc=0x4204AF2Du;break;
        }
        case 0x4204AF2Du: { // mulpd xmm3, xmm1
            sse_register(pc,Op::Mulpd,3u,1u,R::Eax);pc=0x4204AF31u;break;
        }
        case 0x4204AF31u: { // addsd xmm0, xmm5
            sse_register(pc,Op::Addsd,0u,5u,R::Eax);pc=0x4204AF35u;break;
        }
        case 0x4204AF39u: { // mulpd xmm6, xmm0
            sse_register(pc,Op::Mulpd,6u,0u,R::Eax);pc=0x4204AF3Du;break;
        }
        case 0x4204AF3Du: { // mulsd xmm4, xmm0
            sse_register(pc,Op::Mulsd,4u,0u,R::Eax);pc=0x4204AF41u;break;
        }
        case 0x4204AF41u: { // mulpd xmm0, xmm0
            sse_register(pc,Op::Mulpd,0u,0u,R::Eax);pc=0x4204AF45u;break;
        }
        case 0x4204AF45u: { // addpd xmm7, xmm6
            sse_register(pc,Op::Addpd,7u,6u,R::Eax);pc=0x4204AF49u;break;
        }
        case 0x4204AF49u: { // mulpd xmm7, xmm0
            sse_register(pc,Op::Mulpd,7u,0u,R::Eax);pc=0x4204AF4Du;break;
        }
        case 0x4204AF4Du: { // mulsd xmm0, xmm3
            sse_register(pc,Op::Mulsd,0u,3u,R::Eax);pc=0x4204AF51u;break;
        }
        case 0x4204AF56u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204AF5Au;break;
        }
        case 0x4204AF5Fu: { // mulsd xmm6, xmm3
            sse_register(pc,Op::Mulsd,6u,3u,R::Eax);pc=0x4204AF63u;break;
        }
        case 0x4204AF63u: { // mulsd xmm4, xmm3
            sse_register(pc,Op::Mulsd,4u,3u,R::Eax);pc=0x4204AF67u;break;
        }
        case 0x4204AF7Cu: { // addsd xmm0, xmm5
            sse_register(pc,Op::Addsd,0u,5u,R::Eax);pc=0x4204AF80u;break;
        }
        case 0x4204AF80u: { // addsd xmm0, xmm6
            sse_register(pc,Op::Addsd,0u,6u,R::Eax);pc=0x4204AF84u;break;
        }
        case 0x4204AF88u: { // addsd xmm0, xmm4
            sse_register(pc,Op::Addsd,0u,4u,R::Eax);pc=0x4204AF8Cu;break;
        }
        case 0x4204AF98u: { // subsd xmm3, xmm1
            sse_register(pc,Op::Subsd,3u,1u,R::Eax);pc=0x4204AF9Cu;break;
        }
        case 0x4204AFA0u: { // addsd xmm1, xmm0
            sse_register(pc,Op::Addsd,1u,0u,R::Eax);pc=0x4204AFA4u;break;
        }
        case 0x4204AFADu: { // pop edi
            set(R::Edi,cpu.pop_word());pc=0x4204AFAEu;break;
        }
        case 0x4204AFAEu: { // subsd xmm2, xmm1
            sse_register(pc,Op::Subsd,2u,1u,R::Eax);pc=0x4204AFB2u;break;
        }
        case 0x4204AFB2u: { // addsd xmm0, xmm2
            sse_register(pc,Op::Addsd,0u,2u,R::Eax);pc=0x4204AFB6u;break;
        }
        case 0x4204AFB6u: { // addsd xmm0, xmm3
            sse_register(pc,Op::Addsd,0u,3u,R::Eax);pc=0x4204AFBAu;break;
        }
        case 0x4204AFBAu: { // cmp esi, 0
            {const U left=g(R::Esi),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AFBDu;break;
        }
        case 0x4204AFBDu: { // jg 0x4204b00d
            pc=condition(Branch::G)?0x4204B00Du:0x4204AFBFu;break;
        }
        case 0x4204AFBFu: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x4204AFC0u;break;
        }
        case 0x4204AFC0u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204AFC4u;break;
        }
        case 0x4204AFC4u: { // mulsd xmm1, xmm7
            sse_register(pc,Op::Mulsd,1u,7u,R::Eax);pc=0x4204AFC8u;break;
        }
        case 0x4204AFC8u: { // addsd xmm0, xmm1
            sse_register(pc,Op::Addsd,0u,1u,R::Eax);pc=0x4204AFCCu;break;
        }
        case 0x4204AFCCu: { // mulsd xmm6, xmm0
            sse_register(pc,Op::Mulsd,6u,0u,R::Eax);pc=0x4204AFD0u;break;
        }
        case 0x4204AFD0u: { // addsd xmm0, xmm6
            sse_register(pc,Op::Addsd,0u,6u,R::Eax);pc=0x4204AFD4u;break;
        }
        case 0x4204AFD9u: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204AFDEu;break;
        }
        case 0x4204AFDEu: { // mov edx, 0x18
            set(R::Edx,0x18u);pc=0x4204AFE3u;break;
        }
        case 0x4204AFE3u: { // cmp eax, 0x7ff0
            {const U left=g(R::Eax),right=0x7FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AFE8u;break;
        }
        case 0x4204AFE8u: { // je 0x4204adfe
            pc=condition(Branch::E)?0x4204ADFEu:0x4204AFEEu;break;
        }
        case 0x4204AFEEu: { // mov edx, 0x19
            set(R::Edx,0x19u);pc=0x4204AFF3u;break;
        }
        case 0x4204AFF3u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204AFF6u;break;
        }
        case 0x4204AFF6u: { // je 0x4204adfe
            pc=condition(Branch::E)?0x4204ADFEu:0x4204AFFCu;break;
        }
        case 0x4204AFFCu: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204AFFFu;break;
        }
        case 0x4204B005u: { // fld qword ptr [esp + 4]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x4u),8u,0u,true);pc=0x4204B009u;break;
        }
        case 0x4204B009u: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204B00Cu;break;
        }
        case 0x4204B00Cu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204B00Du: { // pop esi
            set(R::Esi,cpu.pop_word());pc=0x4204B00Eu;break;
        }
        case 0x4204B00Eu: { // addsd xmm0, xmm1
            sse_register(pc,Op::Addsd,0u,1u,R::Eax);pc=0x4204B012u;break;
        }
        case 0x4204B012u: { // mulsd xmm0, xmm7
            sse_register(pc,Op::Mulsd,0u,7u,R::Eax);pc=0x4204B016u;break;
        }
        case 0x4204B016u: { // mulsd xmm6, xmm0
            sse_register(pc,Op::Mulsd,6u,0u,R::Eax);pc=0x4204B01Au;break;
        }
        case 0x4204B01Au: { // addsd xmm0, xmm6
            sse_register(pc,Op::Addsd,0u,6u,R::Eax);pc=0x4204B01Eu;break;
        }
        case 0x4204B023u: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204B028u;break;
        }
        case 0x4204B028u: { // mov edx, 0x18
            set(R::Edx,0x18u);pc=0x4204B02Du;break;
        }
        case 0x4204B02Du: { // cmp eax, 0x7ff0
            {const U left=g(R::Eax),right=0x7FF0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B032u;break;
        }
        case 0x4204B032u: { // je 0x4204adfe
            pc=condition(Branch::E)?0x4204ADFEu:0x4204B038u;break;
        }
        case 0x4204B038u: { // mov edx, 0x19
            set(R::Edx,0x19u);pc=0x4204B03Du;break;
        }
        case 0x4204B03Du: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B040u;break;
        }
        case 0x4204B040u: { // je 0x4204adfe
            pc=condition(Branch::E)?0x4204ADFEu:0x4204B046u;break;
        }
        case 0x4204B046u: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204B049u;break;
        }
        case 0x4204B04Fu: { // fld qword ptr [esp + 4]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x4u),8u,0u,true);pc=0x4204B053u;break;
        }
        case 0x4204B053u: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204B056u;break;
        }
        case 0x4204B056u: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204B063u: { // mulsd xmm0, xmm0
            sse_register(pc,Op::Mulsd,0u,0u,R::Eax);pc=0x4204B067u;break;
        }
        case 0x4204B070u: { // mov edx, 0x19
            set(R::Edx,0x19u);pc=0x4204B075u;break;
        }
        case 0x4204B075u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204B07Au: { // mov edx, 0x18
            set(R::Edx,0x18u);pc=0x4204B07Fu;break;
        }
        case 0x4204B07Fu: { // cmp ecx, 0
            {const U left=g(R::Ecx),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B082u;break;
        }
        case 0x4204B082u: { // je 0x4204b099
            pc=condition(Branch::E)?0x4204B099u:0x4204B084u;break;
        }
        case 0x4204B08Cu: { // mulsd xmm0, qword ptr [0x4216ab20]
            sse_memory(pc,Op::Mulsd,0u,(0x4216AB20u),8u,false);pc=0x4204B094u;break;
        }
        case 0x4204B094u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204B0A1u: { // mulsd xmm0, xmm0
            sse_register(pc,Op::Mulsd,0u,0u,R::Eax);pc=0x4204B0A5u;break;
        }
        case 0x4204B0A5u: { // jmp 0x4204adfe
            pc=0x4204ADFEu;break;
        }
        case 0x4204B0AFu: { // mulpd xmm4, xmm6
            sse_register(pc,Op::Mulpd,4u,6u,R::Eax);pc=0x4204B0B3u;break;
        }
        case 0x4204B0B8u: { // and eax, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204B0BDu;break;
        }
        case 0x4204B0BDu: { // mov edx, 0x40a0
            set(R::Edx,0x40A0u);pc=0x4204B0C2u;break;
        }
        case 0x4204B0C2u: { // sub edx, eax
            {const U left=g(R::Edx),right=g(R::Eax),result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204B0C4u;break;
        }
        case 0x4204B0C4u: { // sub eax, 0x3c70
            {const U left=g(R::Eax),right=0x3C70u,result=(left-right)&mask(32u);set(R::Eax,result);arithmetic(left,right,result,false,32u);}pc=0x4204B0C9u;break;
        }
        case 0x4204B0C9u: { // or edx, eax
            {const U right=g(R::Eax),left=masked(R::Edx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204B0CBu;break;
        }
        case 0x4204B0CBu: { // cmp edx, 0x80000000
            {const U left=g(R::Edx),right=0x80000000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B0D1u;break;
        }
        case 0x4204B0D1u: { // jb 0x4204a7f8
            pc=condition(Branch::B)?0x4204A7F8u:0x4204B0D7u;break;
        }
        case 0x4204B0D7u: { // cmp eax, 0x80000000
            {const U left=g(R::Eax),right=0x80000000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B0DCu;break;
        }
        case 0x4204B0DCu: { // jb 0x4204b0fe
            pc=condition(Branch::B)?0x4204B0FEu:0x4204B0DEu;break;
        }
        case 0x4204B0DEu: { // or ecx, 0x1ff80
            {const U right=0x1FF80u,left=masked(R::Ecx,(~right)&mask(32u),0u),result=(left|right)&mask(32u);set(R::Ecx,result);logical(result,32u);}pc=0x4204B0E4u;break;
        }
        case 0x4204B0EDu: { // sub esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x4204B0F0u;break;
        }
        case 0x4204B0F6u: { // fld qword ptr [esp + 4]
            x87(pc,Op::Fld64,0u,(g(R::Esp) + 0x4u),8u,0u,true);pc=0x4204B0FAu;break;
        }
        case 0x4204B0FAu: { // add esp, 0x10
            {const U left=g(R::Esp),right=0x10u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204B0FDu;break;
        }
        case 0x4204B0FDu: { // ret
            if(returned(pc))return;break;
        }
        case 0x4204B109u: { // and edx, 0x7ff0
            {const U right=0x7FF0u,left=masked(R::Edx,right,0u),result=(left&right)&mask(32u);set(R::Edx,result);logical(result,32u);}pc=0x4204B10Fu;break;
        }
        case 0x4204B10Fu: { // sub edx, 0x3ff0
            {const U left=g(R::Edx),right=0x3FF0u,result=(left-right)&mask(32u);set(R::Edx,result);arithmetic(left,right,result,false,32u);}pc=0x4204B115u;break;
        }
        case 0x4204B11Au: { // xor eax, edx
            {const U right=g(R::Edx),left=g(R::Eax),result=(left^right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204B11Cu;break;
        }
        case 0x4204B11Cu: { // and eax, 0x8000
            {const U right=0x8000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x4204B121u;break;
        }
        case 0x4204B121u: { // cmp eax, 0
            {const U left=g(R::Eax),right=0x0u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x4204B124u;break;
        }
        case 0x4204B124u: { // jne 0x4204b057
            pc=condition(Branch::NE)?0x4204B057u:0x4204B12Au;break;
        }
        case 0x4204B12Au: { // jmp 0x4204b07a
            pc=0x4204B07Au;break;
        }
        case 0x42050970u: { // fld st(0)
            x87(pc,Op::FldSt,0u,0u,0u,0u,false);pc=0x42050972u;break;
        }
        case 0x42050972u: { // frndint
            x87(pc,Op::Frndint,0u,0u,0u,0u,false);pc=0x42050974u;break;
        }
        case 0x42050974u: { // fsubr st(1), st(0)
            x87(pc,Op::FsubrSt,1u,0u,0u,0u,false);pc=0x42050976u;break;
        }
        case 0x42050976u: { // fxch st(1)
            x87(pc,Op::FxchSt,1u,0u,0u,0u,false);pc=0x42050978u;break;
        }
        case 0x42050978u: { // fchs
            x87(pc,Op::Fchs,0u,0u,0u,0u,false);pc=0x4205097Au;break;
        }
        case 0x4205097Au: { // f2xm1
            x87(pc,Op::F2xm1,0u,0u,0u,0u,false);pc=0x4205097Cu;break;
        }
        case 0x4205097Cu: { // fld1
            x87(pc,Op::Fld1,0u,0u,0u,0u,false);pc=0x4205097Eu;break;
        }
        case 0x4205097Eu: { // faddp st(1)
            x87(pc,Op::FaddpSt,1u,0u,0u,0u,false);pc=0x42050980u;break;
        }
        case 0x42050980u: { // fscale
            x87(pc,Op::Fscale,0u,0u,0u,0u,false);pc=0x42050982u;break;
        }
        case 0x42050982u: { // fstp st(1)
            x87(pc,Op::FstpSt,1u,0u,0u,0u,false);pc=0x42050984u;break;
        }
        case 0x42050984u: { // ret
            if(returned(pc))return;break;
        }
        case 0x42050A0Eu: { // cmp word ptr [esp], 0x27f
            {const U left=load((g(R::Esp)),2u,true),right=0x27Fu,result=(left-right)&mask(16u);arithmetic(left,right,result,false,16u);}pc=0x42050A14u;break;
        }
        case 0x42050A14u: { // je 0x42050a19
            pc=condition(Branch::E)?0x42050A19u:0x42050A16u;break;
        }
        case 0x42050A16u: { // fldcw word ptr [esp]
            x87(pc,Op::Fldcw,0u,(g(R::Esp)),2u,0u,true);pc=0x42050A19u;break;
        }
        case 0x42050A19u: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x42050A1Au;break;
        }
        case 0x42050A1Au: { // ret
            if(returned(pc))return;break;
        }
        case 0x42050A59u: { // sub esp, 8
            {const U left=g(R::Esp),right=0x8u,result=(left-right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,false,32u);}pc=0x42050A5Cu;break;
        }
        case 0x42050A5Cu: { // fst qword ptr [esp]
            x87(pc,Op::Fst64,0u,(g(R::Esp)),0u,8u,true);pc=0x42050A5Fu;break;
        }
        case 0x42050A5Fu: { // mov eax, dword ptr [esp + 4]
            set(R::Eax,load((g(R::Esp) + 0x4u),4u,true));pc=0x42050A63u;break;
        }
        case 0x42050A63u: { // add esp, 8
            {const U left=g(R::Esp),right=0x8u,result=(left+right)&mask(32u);set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x42050A66u;break;
        }
        case 0x42050A66u: { // and eax, 0x7ff00000
            {const U right=0x7FF00000u,left=masked(R::Eax,right,0u),result=(left&right)&mask(32u);set(R::Eax,result);logical(result,32u);}pc=0x42050A6Bu;break;
        }
        case 0x42050A6Bu: { // je 0x42050aaa
            pc=condition(Branch::E)?0x42050AAAu:0x42050A6Du;break;
        }
        case 0x42050A6Du: { // cmp eax, 0x7ff00000
            {const U left=g(R::Eax),right=0x7FF00000u,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x42050A72u;break;
        }
        case 0x42050A72u: { // je 0x42050ad3
            pc=condition(Branch::E)?0x42050AD3u:0x42050A74u;break;
        }
        case 0x42050A74u: { // mov ax, word ptr [esp]
            put(R::Eax,16u,0u,load((g(R::Esp)),2u,true));pc=0x42050A78u;break;
        }
        case 0x42050A78u: { // cmp ax, 0x27f
            {const U left=part(R::Eax,16u,0u),right=0x27Fu,result=(left-right)&mask(16u);arithmetic(left,right,result,false,16u);}pc=0x42050A7Cu;break;
        }
        case 0x42050A7Cu: { // je 0x42050aa8
            pc=condition(Branch::E)?0x42050AA8u:0x42050A7Eu;break;
        }
        case 0x42050A7Eu: { // and ax, 0x20
            {const U right=0x20u,left=masked(R::Eax,right,0u),result=(left&right)&mask(16u);put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x42050A82u;break;
        }
        case 0x42050A82u: { // jne 0x42050aa5
            pc=condition(Branch::NE)?0x42050AA5u:0x42050A84u;break;
        }
        case 0x42050A84u: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42050A85u;break;
        }
        case 0x42050A85u: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42050A87u;break;
        }
        case 0x42050A87u: { // and ax, 0x20
            {const U right=0x20u,left=masked(R::Eax,right,0u),result=(left&right)&mask(16u);put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x42050A8Bu;break;
        }
        case 0x42050A8Bu: { // je 0x42050aa5
            pc=condition(Branch::E)?0x42050AA5u:0x42050A8Du;break;
        }
        case 0x42050A8Du: { // mov eax, 8
            set(R::Eax,0x8u);pc=0x42050A92u;break;
        }
        case 0x42050A92u: { // cmp edx, 0x1d
            {const U left=g(R::Edx),right=0x1Du,result=(left-right)&mask(32u);arithmetic(left,right,result,false,32u);}pc=0x42050A95u;break;
        }
        case 0x42050A95u: { // je 0x42050a9e
            pc=condition(Branch::E)?0x42050A9Eu:0x42050A97u;break;
        }
        case 0x42050A97u: { // call 0x42050927
            child(pc,0x42050927u);pc=0x42050A9Cu;break;
        }
        case 0x42050A9Cu: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x42050A9Du;break;
        }
        case 0x42050A9Du: { // ret
            if(returned(pc))return;break;
        }
        case 0x42050A9Eu: { // call 0x42050910
            child(pc,0x42050910u);pc=0x42050AA3u;break;
        }
        case 0x42050AA3u: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x42050AA4u;break;
        }
        case 0x42050AA4u: { // ret
            if(returned(pc))return;break;
        }
        case 0x42050AA5u: { // fldcw word ptr [esp]
            x87(pc,Op::Fldcw,0u,(g(R::Esp)),2u,0u,true);pc=0x42050AA8u;break;
        }
        case 0x42050AA8u: { // pop edx
            set(R::Edx,cpu.pop_word());pc=0x42050AA9u;break;
        }
        case 0x42050AA9u: { // ret
            if(returned(pc))return;break;
        }
        case 0x42050AAAu: { // fld qword ptr [0x4216bfec]
            x87(pc,Op::Fld64,0u,(0x4216BFECu),8u,0u,false);pc=0x42050AB0u;break;
        }
        case 0x42050AB0u: { // fxch st(1)
            x87(pc,Op::FxchSt,1u,0u,0u,0u,false);pc=0x42050AB2u;break;
        }
        case 0x42050AB2u: { // fscale
            x87(pc,Op::Fscale,0u,0u,0u,0u,false);pc=0x42050AB4u;break;
        }
        case 0x42050AB4u: { // fstp st(1)
            x87(pc,Op::FstpSt,1u,0u,0u,0u,false);pc=0x42050AB6u;break;
        }
        case 0x42050AB6u: { // fld st(0)
            x87(pc,Op::FldSt,0u,0u,0u,0u,false);pc=0x42050AB8u;break;
        }
        case 0x42050AB8u: { // fabs
            x87(pc,Op::Fabs,0u,0u,0u,0u,false);pc=0x42050ABAu;break;
        }
        case 0x42050ABAu: { // fcomp qword ptr [0x4216bfdc]
            x87(pc,Op::Fcomp64,0u,(0x4216BFDCu),8u,0u,false);pc=0x42050AC0u;break;
        }
        case 0x42050AC0u: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42050AC1u;break;
        }
        case 0x42050AC1u: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42050AC3u;break;
        }
        case 0x42050AC3u: { // sahf
            flags.apply({CF|PF|AF|ZF|SF,(cpu.reg(R::Eax).read_masked(0xD500u)>>8)&0xD5u,0});pc=0x42050AC4u;break;
        }
        case 0x42050AC4u: { // mov eax, 4
            set(R::Eax,0x4u);pc=0x42050AC9u;break;
        }
        case 0x42050AC9u: { // jae 0x42050a92
            pc=condition(Branch::AE)?0x42050A92u:0x42050ACBu;break;
        }
        case 0x42050ACBu: { // fmul qword ptr [0x4216bffc]
            x87(pc,Op::Fmul64,0u,(0x4216BFFCu),8u,0u,false);pc=0x42050AD1u;break;
        }
        case 0x42050AD1u: { // jmp 0x42050a92
            pc=0x42050A92u;break;
        }
        case 0x42050AD3u: { // fld qword ptr [0x4216bfe4]
            x87(pc,Op::Fld64,0u,(0x4216BFE4u),8u,0u,false);pc=0x42050AD9u;break;
        }
        case 0x42050AD9u: { // fxch st(1)
            x87(pc,Op::FxchSt,1u,0u,0u,0u,false);pc=0x42050ADBu;break;
        }
        case 0x42050ADBu: { // fscale
            x87(pc,Op::Fscale,0u,0u,0u,0u,false);pc=0x42050ADDu;break;
        }
        case 0x42050ADDu: { // fstp st(1)
            x87(pc,Op::FstpSt,1u,0u,0u,0u,false);pc=0x42050ADFu;break;
        }
        case 0x42050ADFu: { // fld st(0)
            x87(pc,Op::FldSt,0u,0u,0u,0u,false);pc=0x42050AE1u;break;
        }
        case 0x42050AE1u: { // fabs
            x87(pc,Op::Fabs,0u,0u,0u,0u,false);pc=0x42050AE3u;break;
        }
        case 0x42050AE3u: { // fcomp qword ptr [0x4216bfd4]
            x87(pc,Op::Fcomp64,0u,(0x4216BFD4u),8u,0u,false);pc=0x42050AE9u;break;
        }
        case 0x42050AE9u: { // wait
            x87(pc,Op::Wait,0u,0u,0u,0u,false);pc=0x42050AEAu;break;
        }
        case 0x42050AEAu: { // fnstsw ax
            x87(pc,Op::FnstswAx,0u,0u,0u,0u,false);pc=0x42050AECu;break;
        }
        case 0x42050AECu: { // sahf
            flags.apply({CF|PF|AF|ZF|SF,(cpu.reg(R::Eax).read_masked(0xD500u)>>8)&0xD5u,0});pc=0x42050AEDu;break;
        }
        case 0x42050AEDu: { // mov eax, 3
            set(R::Eax,0x3u);pc=0x42050AF2u;break;
        }
        case 0x42050AF2u: { // jbe 0x42050a92
            pc=condition(Branch::BE)?0x42050A92u:0x42050AF4u;break;
        }
        case 0x42050AF4u: { // fmul qword ptr [0x4216bff4]
            x87(pc,Op::Fmul64,0u,(0x4216BFF4u),8u,0u,false);pc=0x42050AFAu;break;
        }
        case 0x42050AFAu: { // jmp 0x42050a92
            pc=0x42050A92u;break;
        }
        default:
            // Exactly207 source-owned raw vector rows are delegated without a
            // native CALL or an extra ABI frame. Unknown PCs reject there.
            pc=detail::step_runtime_power_vector_source(pc,cpu,fp);break;
        }}}
};
} // namespace
void evaluate_native_power_42032780_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    NativePowerSharedNativeComponents& components){PowerSource(call,cpu,fp,flags,components).run();}
} // namespace fc
