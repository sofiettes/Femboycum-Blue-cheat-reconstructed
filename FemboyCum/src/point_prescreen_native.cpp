#include "fc/point_prescreen_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_PRESCREEN_SOURCE_TRACE
#define FC_PRESCREEN_SOURCE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t; using W=std::uint64_t; using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
enum class Algorithm {Header,Footer,Atexit,Pow};
class PrescreenSource {
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu; CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags; CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt; PointScalarArmorNativeEffects& armor_effects;
    PointPrescreenNativeEffects& effects; WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& backend; PointPrescreenNativeOrigins origins;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    U load(U address,U count,bool stack){
        const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);
        if(bytes.size()!=count)unsupported("prescreen short source load");
        U value=0;for(U n=0;n<count;++n)value|=U(bytes[n])<<(n*8u);return value;
    }
    void store(U address,U value,U count,bool stack){
        std::array<std::uint8_t,4> bytes{};for(U n=0;n<count;++n)bytes[n]=static_cast<std::uint8_t>(value>>(n*8u));
        if(stack)cpu.write_stack_bytes(address,{bytes.data(),count});else cpu.storage().write_bytes(address,{bytes.data(),count});
    }
    void arithmetic(U a,U b,U out,bool addition,U width=32){
        const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);
        a&=mask;b&=mask;out&=mask;
        const bool carry=addition?W(a)+b>mask:a<b;
        const bool overflow=addition?((~(a^b)&(a^out)&sign)!=0):(((a^b)&(a^out)&sign)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&sign)?SF:0)|(((a^b^out)&0x10u)?AF:0)|((std::popcount(out&0xFFu)%2==0)?PF:0);
        flags.apply({All,value,0});
    }
    void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
    void logical(U value){flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
    void add(R r,U value){const U a=g(r),out=a+value;set(r,out);arithmetic(a,value,out,true);}
    void sub(R r,U value){const U a=g(r),out=a-value;set(r,out);arithmetic(a,value,out,false);}
    bool equal(){return flags.read(ZF)!=0;}
    bool above(){return flags.read(CF|ZF)==0;}
    bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}
    using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
    using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
    static Key xmm(U n){return {Field::XmmRegister,static_cast<std::uint8_t>(n)};}
    CandidateNativeFpBytes captured(U address,U count,bool stack){
        const auto borrowed=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);
        if(borrowed.size()!=count)unsupported("prescreen short FP memory input");
        CandidateNativeFpBytes bytes{};bytes.size=static_cast<std::uint8_t>(count);
        for(U n=0;n<count;++n)bytes.bytes[n]=borrowed[n];return bytes;
    }
    void scalar_load(U address,U destination,bool stack){
        const auto low=captured(address,4,stack);std::array<std::uint8_t,16> bytes{};
        for(U n=0;n<4;++n)bytes[n]=low.bytes[n];fp.write_field(xmm(destination),0,bytes);
    }
    void scalar_store(U address,U source,U count=4){const auto bytes=fp.read_field(xmm(source),0,count);cpu.write_stack_bytes(address,{bytes.bytes.data(),count});}
    void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false){
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;
        request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
        if(kind==Kind::CapturedMemory){request.captured_operand=captured(token,4,stack);request.origin.memory_token=token;}
        if(kind==Kind::CapturedSigned32){request.captured_operand.size=4;for(U n=0;n<4;++n)request.captured_operand.bytes[n]=static_cast<std::uint8_t>(token>>(n*8u));}
        if(opcode==Op::Fstp32||opcode==Op::Fld32){request.origin=opcode==Op::Fstp32?origins.pow_result_store:origins.direct_result_load;request.origin.evidence_instruction=site;request.origin.memory_token=token;}
        auto prepared=fp.prepare_instruction(request,backend,flags);
        const auto completion=prepared.completion();
        if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){
            const auto bytes=prepared.result_bytes();cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});
        }
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("prescreen FP exception delivered; native OS continuation is outside source scope");
    }
    void invoke(Algorithm algorithm,U site){
        const auto call=cpu.begin_call(site,5);CandidateNativeOpaqueFpCall guard(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);
        const auto& before=guard.context().entry_fp;
        switch(algorithm){case Algorithm::Header:crt.thread_header_41da7c6a(entry,before);break;case Algorithm::Footer:crt.thread_footer_41da7ce4(entry,before);break;case Algorithm::Atexit:armor_effects.register_atexit_41da7e9b(entry,before);break;case Algorithm::Pow:effects.runtime_pow_42032780(entry,before);break;}
        guard.complete();
    }
    void property(U site){const auto call=cpu.begin_call(site,5);lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);}
    void adjustment(U site){const auto call=cpu.begin_call(site,5);adjust_point_scalar_41370d00_with_abi_ordinary(call,cpu,fp,flags,data,crt,armor_effects,operands,backend,origins.adjusted_result_load);}
public:
    PrescreenSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& c,CandidateNativeFpState& f,CandidateNativeConditionState& conditions,CandidateEntryStateNativeData& d,CandidateResourceCrtNativeEffects& runtime,PointScalarArmorNativeEffects& armor,PointPrescreenNativeEffects& e,WrapperInstructionOperands& o,CandidateNativeFpInstructionBackend& b,PointPrescreenNativeOrigins locations):parent(call),cpu(c),fp(f),flags(conditions),data(d),crt(runtime),armor_effects(armor),effects(e),operands(o),backend(b),origins(locations){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("prescreen entry ESP differs from issued CALL");
    }
    void run(){
        goto L414793D0;
L414793D0: FC_PRESCREEN_SOURCE_TRACE(0x414793D0u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
        goto L414793D1;
L414793D1: FC_PRESCREEN_SOURCE_TRACE(0x414793D1u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        goto L414793D3;
L414793D3: FC_PRESCREEN_SOURCE_TRACE(0x414793D3u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
        goto L414793D4;
L414793D4: FC_PRESCREEN_SOURCE_TRACE(0x414793D4u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
        goto L414793D5;
L414793D5: FC_PRESCREEN_SOURCE_TRACE(0x414793D5u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
        goto L414793D6;
L414793D6: FC_PRESCREEN_SOURCE_TRACE(0x414793D6u,cpu,fp,flags); /* sub esp, 0x24 */ sub(R::Esp,0x24u);
        goto L414793D9;
L414793D9: FC_PRESCREEN_SOURCE_TRACE(0x414793D9u,cpu,fp,flags); /* mov edi, ecx */ cpu.reg(R::Edi)=cpu.reg(R::Ecx);
        goto L414793DB;
L414793DB: FC_PRESCREEN_SOURCE_TRACE(0x414793DBu,cpu,fp,flags); /* mov dword ptr [ebp - 0x1c], esp */ store((g(R::Ebp)+0xFFFFFFE4u),g(R::Esp),4u,true);
        goto L414793DE;
L414793DE: FC_PRESCREEN_SOURCE_TRACE(0x414793DEu,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0xffffffff */ store((g(R::Ebp)+0xFFFFFFF0u),0xFFFFFFFFu,4u,true);
        goto L414793E5;
L414793E5: FC_PRESCREEN_SOURCE_TRACE(0x414793E5u,cpu,fp,flags); /* lea eax, [ebp - 0x18] */ set(R::Eax,(g(R::Ebp)+0xFFFFFFE8u));
        goto L414793E8;
L414793E8: FC_PRESCREEN_SOURCE_TRACE(0x414793E8u,cpu,fp,flags); /* mov dword ptr [ebp - 0x14], 0x414b4950 */ store((g(R::Ebp)+0xFFFFFFECu),0x414B4950u,4u,true);
        goto L414793EF;
L414793EF: FC_PRESCREEN_SOURCE_TRACE(0x414793EFu,cpu,fp,flags); /* mov ecx, dword ptr fs:[0] */ set(R::Ecx,cpu.exception_chain_head());
        goto L414793F6;
L414793F6: FC_PRESCREEN_SOURCE_TRACE(0x414793F6u,cpu,fp,flags); /* mov dword ptr [ebp - 0x18], ecx */ store((g(R::Ebp)+0xFFFFFFE8u),g(R::Ecx),4u,true);
        goto L414793F9;
L414793F9: FC_PRESCREEN_SOURCE_TRACE(0x414793F9u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
        goto L414793FF;
L414793FF: FC_PRESCREEN_SOURCE_TRACE(0x414793FFu,cpu,fp,flags); /* mov eax, dword ptr [0x424afd68] */ set(R::Eax,load((0x424AFD68u),4u,false));
        goto L41479404;
L41479404: FC_PRESCREEN_SOURCE_TRACE(0x41479404u,cpu,fp,flags); /* mov edx, dword ptr [eax] */ set(R::Edx,load((g(R::Eax)),4u,false));
        goto L41479406;
L41479406: FC_PRESCREEN_SOURCE_TRACE(0x41479406u,cpu,fp,flags); /* test edx, edx */ logical(g(R::Edx)&g(R::Edx));
        goto L41479408;
L41479408: FC_PRESCREEN_SOURCE_TRACE(0x41479408u,cpu,fp,flags); /* je 0x4147943d */ if(equal())goto L4147943D;goto L4147940A;
L4147940A: FC_PRESCREEN_SOURCE_TRACE(0x4147940Au,cpu,fp,flags); /* cmp edx, 0x3ffff */ compare(g(R::Edx),0x3FFFFu,32);
        goto L41479410;
L41479410: FC_PRESCREEN_SOURCE_TRACE(0x41479410u,cpu,fp,flags); /* ja 0x4147943d */ if(above())goto L4147943D;unsupported("prescreen opaque guard rejected at41479410");
L4147943D: FC_PRESCREEN_SOURCE_TRACE(0x4147943Du,cpu,fp,flags); /* mov eax, dword ptr [0x42518540] */ set(R::Eax,load((0x42518540u),4u,false));
        goto L41479442;
L41479442: FC_PRESCREEN_SOURCE_TRACE(0x41479442u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,data.tls_array_word_for_fs2c_load(0x41479442u));
        goto L41479449;
L41479449: FC_PRESCREEN_SOURCE_TRACE(0x41479449u,cpu,fp,flags); /* mov eax, dword ptr [ecx + eax*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Eax)*0x4u),4u,false));
        goto L4147944C;
L4147944C: FC_PRESCREEN_SOURCE_TRACE(0x4147944Cu,cpu,fp,flags); /* mov esi, dword ptr [eax + 8] */ set(R::Esi,load((g(R::Eax)+0x8u),4u,false));
        goto L41479452;
L41479452: FC_PRESCREEN_SOURCE_TRACE(0x41479452u,cpu,fp,flags); /* cmp dword ptr [0x424fd7ac], esi */ {const U left=load((0x424FD7ACu),4u,false);const U right=g(R::Esi);compare(left,right,32);}
        goto L41479458;
L41479458: FC_PRESCREEN_SOURCE_TRACE(0x41479458u,cpu,fp,flags); /* jg 0x41479578 */ if(greater())goto L41479578;goto L4147945E;
L4147945E: FC_PRESCREEN_SOURCE_TRACE(0x4147945Eu,cpu,fp,flags); /* mov eax, dword ptr [0x424f4b24] */ set(R::Eax,load((0x424F4B24u),4u,false));
        goto L41479463;
L41479463: FC_PRESCREEN_SOURCE_TRACE(0x41479463u,cpu,fp,flags); /* movss xmm1, dword ptr [eax + edx] */ scalar_load((g(R::Eax)+g(R::Edx)),1,false);
        goto L41479468;
L41479468: FC_PRESCREEN_SOURCE_TRACE(0x41479468u,cpu,fp,flags); /* movss xmm0, dword ptr [eax + edx + 4] */ scalar_load((g(R::Eax)+g(R::Edx)+0x4u),0,false);
        goto L4147946E;
L4147946E: FC_PRESCREEN_SOURCE_TRACE(0x4147946Eu,cpu,fp,flags); /* subss xmm1, dword ptr [edi + 8] */ numeric(0x4147946Eu,Op::Subss,1u,0u,Kind::CapturedMemory,(g(R::Edi)+0x8u),false);
        goto L41479473;
L41479473: FC_PRESCREEN_SOURCE_TRACE(0x41479473u,cpu,fp,flags); /* subss xmm0, dword ptr [edi + 0xc] */ numeric(0x41479473u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Edi)+0xCu),false);
        goto L41479478;
L41479478: FC_PRESCREEN_SOURCE_TRACE(0x41479478u,cpu,fp,flags); /* movss xmm2, dword ptr [eax + edx + 8] */ scalar_load((g(R::Eax)+g(R::Edx)+0x8u),2,false);
        goto L4147947E;
L4147947E: FC_PRESCREEN_SOURCE_TRACE(0x4147947Eu,cpu,fp,flags); /* subss xmm2, dword ptr [edi + 0x10] */ numeric(0x4147947Eu,Op::Subss,2u,0u,Kind::CapturedMemory,(g(R::Edi)+0x10u),false);
        goto L41479483;
L41479483: FC_PRESCREEN_SOURCE_TRACE(0x41479483u,cpu,fp,flags); /* mulss xmm1, xmm1 */ numeric(0x41479483u,Op::Mulss,1u,1u,Kind::XmmRegister,0u,false);
        goto L41479487;
L41479487: FC_PRESCREEN_SOURCE_TRACE(0x41479487u,cpu,fp,flags); /* mulss xmm0, xmm0 */ numeric(0x41479487u,Op::Mulss,0u,0u,Kind::XmmRegister,0u,false);
        goto L4147948B;
L4147948B: FC_PRESCREEN_SOURCE_TRACE(0x4147948Bu,cpu,fp,flags); /* addss xmm0, xmm1 */ numeric(0x4147948Bu,Op::Addss,0u,1u,Kind::XmmRegister,0u,false);
        goto L4147948F;
L4147948F: FC_PRESCREEN_SOURCE_TRACE(0x4147948Fu,cpu,fp,flags); /* mulss xmm2, xmm2 */ numeric(0x4147948Fu,Op::Mulss,2u,2u,Kind::XmmRegister,0u,false);
        goto L41479493;
L41479493: FC_PRESCREEN_SOURCE_TRACE(0x41479493u,cpu,fp,flags); /* addss xmm2, xmm0 */ numeric(0x41479493u,Op::Addss,2u,0u,Kind::XmmRegister,0u,false);
        goto L41479497;
L41479497: FC_PRESCREEN_SOURCE_TRACE(0x41479497u,cpu,fp,flags); /* xorps xmm0, xmm0 */ {std::array<std::uint8_t,16> zero{};fp.write_field(xmm(0u),0,zero);}
        goto L4147949A;
L4147949A: FC_PRESCREEN_SOURCE_TRACE(0x4147949Au,cpu,fp,flags); /* sqrtss xmm0, xmm2 */ numeric(0x4147949Au,Op::Sqrtss,0u,2u,Kind::XmmRegister,0u,false);
        goto L4147949E;
L4147949E: FC_PRESCREEN_SOURCE_TRACE(0x4147949Eu,cpu,fp,flags); /* mov eax, dword ptr [0x42505204] */ set(R::Eax,load((0x42505204u),4u,false));
        goto L414794A3;
L414794A3: FC_PRESCREEN_SOURCE_TRACE(0x414794A3u,cpu,fp,flags); /* xorps xmm1, xmm1 */ {std::array<std::uint8_t,16> zero{};fp.write_field(xmm(1u),0,zero);}
        goto L414794A6;
L414794A6: FC_PRESCREEN_SOURCE_TRACE(0x414794A6u,cpu,fp,flags); /* cvtsi2ss xmm1, dword ptr [eax + 0xf0] */ numeric(0x414794A6u,Op::Cvtsi2ss,1u,0u,Kind::CapturedSigned32,load((g(R::Eax)+0xF0u),4u,false),false);
        goto L414794AE;
L414794AE: FC_PRESCREEN_SOURCE_TRACE(0x414794AEu,cpu,fp,flags); /* movss dword ptr [ebp - 0x20], xmm1 */ scalar_store((g(R::Ebp)+0xFFFFFFE0u),1u);
        goto L414794B3;
L414794B3: FC_PRESCREEN_SOURCE_TRACE(0x414794B3u,cpu,fp,flags); /* movss xmm1, dword ptr [eax + 0x110] */ scalar_load((g(R::Eax)+0x110u),1,false);
        goto L414794BB;
L414794BB: FC_PRESCREEN_SOURCE_TRACE(0x414794BBu,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206db50] */ numeric(0x414794BBu,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206DB50u),false);
        goto L414794C3;
L414794C3: FC_PRESCREEN_SOURCE_TRACE(0x414794C3u,cpu,fp,flags); /* addss xmm0, dword ptr [0x42077fb0] */ numeric(0x414794C3u,Op::Addss,0u,0u,Kind::CapturedMemory,(0x42077FB0u),false);
        goto L414794CB;
L414794CB: FC_PRESCREEN_SOURCE_TRACE(0x414794CBu,cpu,fp,flags); /* sub esp, 0x10 */ sub(R::Esp,0x10u);
        goto L414794CE;
L414794CE: FC_PRESCREEN_SOURCE_TRACE(0x414794CEu,cpu,fp,flags); /* cvtss2sd xmm1, xmm1 */ numeric(0x414794CEu,Op::Cvtss2sd,1u,1u,Kind::XmmRegister,0u,false);
        goto L414794D2;
L414794D2: FC_PRESCREEN_SOURCE_TRACE(0x414794D2u,cpu,fp,flags); /* movsd qword ptr [esp], xmm1 */ scalar_store((g(R::Esp)),1u,8u);
        goto L414794D7;
L414794D7: FC_PRESCREEN_SOURCE_TRACE(0x414794D7u,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x414794D7u,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false);
        goto L414794DB;
L414794DB: FC_PRESCREEN_SOURCE_TRACE(0x414794DBu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ scalar_store((g(R::Esp)+0x8u),0u,8u);
        goto L414794E1;
L414794E1: FC_PRESCREEN_SOURCE_TRACE(0x414794E1u,cpu,fp,flags); /* call 0x42032780 */ invoke(Algorithm::Pow,0x414794E1u);
        goto L414794E6;
L414794E6: FC_PRESCREEN_SOURCE_TRACE(0x414794E6u,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x20] */ scalar_load((g(R::Ebp)+0xFFFFFFE0u),1,true);
        goto L414794EB;
L414794EB: FC_PRESCREEN_SOURCE_TRACE(0x414794EBu,cpu,fp,flags); /* add esp, 0x10 */ add(R::Esp,0x10u);
        goto L414794EE;
L414794EE: FC_PRESCREEN_SOURCE_TRACE(0x414794EEu,cpu,fp,flags); /* fstp dword ptr [ebp - 0x30] */ numeric(0x414794EEu,Op::Fstp32,0u,0u,Kind::None,(g(R::Ebp)+0xFFFFFFD0u),true);
        goto L414794F1;
L414794F1: FC_PRESCREEN_SOURCE_TRACE(0x414794F1u,cpu,fp,flags); /* mulss xmm1, dword ptr [ebp - 0x30] */ numeric(0x414794F1u,Op::Mulss,1u,0u,Kind::CapturedMemory,(g(R::Ebp)+0xFFFFFFD0u),true);
        goto L414794F6;
L414794F6: FC_PRESCREEN_SOURCE_TRACE(0x414794F6u,cpu,fp,flags); /* mov ebx, dword ptr [0x425051e0] */ set(R::Ebx,load((0x425051E0u),4u,false));
        goto L414794FC;
L414794FC: FC_PRESCREEN_SOURCE_TRACE(0x414794FCu,cpu,fp,flags); /* cmp dword ptr [0x424b03b4], esi */ {const U left=load((0x424B03B4u),4u,false);const U right=g(R::Esi);compare(left,right,32);}
        goto L41479502;
L41479502: FC_PRESCREEN_SOURCE_TRACE(0x41479502u,cpu,fp,flags); /* jg 0x41479622 */ if(greater())goto L41479622;goto L41479508;
L41479508: FC_PRESCREEN_SOURCE_TRACE(0x41479508u,cpu,fp,flags); /* mov eax, dword ptr [0x424b0028] */ set(R::Eax,load((0x424B0028u),4u,false));
        goto L4147950D;
L4147950D: FC_PRESCREEN_SOURCE_TRACE(0x4147950Du,cpu,fp,flags); /* cmp word ptr [eax + ebx], 0x1f */ compare(load((g(R::Eax)+g(R::Ebx)),2u,false),0x1Fu,16);
        goto L41479512;
L41479512: FC_PRESCREEN_SOURCE_TRACE(0x41479512u,cpu,fp,flags); /* jne 0x41479527 */ if(!equal())goto L41479527;goto L41479514;
L41479514: FC_PRESCREEN_SOURCE_TRACE(0x41479514u,cpu,fp,flags); /* mov eax, dword ptr [ebp - 0x18] */ set(R::Eax,load((g(R::Ebp)+0xFFFFFFE8u),4u,true));
        goto L41479517;
L41479517: FC_PRESCREEN_SOURCE_TRACE(0x41479517u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
        goto L4147951D;
L4147951D: FC_PRESCREEN_SOURCE_TRACE(0x4147951Du,cpu,fp,flags); /* movss dword ptr [ebp - 0x2c], xmm1 */ scalar_store((g(R::Ebp)+0xFFFFFFD4u),1u);
        goto L41479522;
L41479522: FC_PRESCREEN_SOURCE_TRACE(0x41479522u,cpu,fp,flags); /* fld dword ptr [ebp - 0x2c] */ numeric(0x41479522u,Op::Fld32,0u,0u,Kind::CapturedMemory,(g(R::Ebp)+0xFFFFFFD4u),true);
        goto L41479525;
L41479525: FC_PRESCREEN_SOURCE_TRACE(0x41479525u,cpu,fp,flags); /* jmp 0x4147956e */ goto L4147956E;
L41479527: FC_PRESCREEN_SOURCE_TRACE(0x41479527u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
        goto L4147952A;
L4147952A: FC_PRESCREEN_SOURCE_TRACE(0x4147952Au,cpu,fp,flags); /* mov ecx, dword ptr [0x42505204] */ set(R::Ecx,load((0x42505204u),4u,false));
        goto L41479530;
L41479530: FC_PRESCREEN_SOURCE_TRACE(0x41479530u,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + 0xf8] */ scalar_load((g(R::Ecx)+0xF8u),0,false);
        goto L41479538;
L41479538: FC_PRESCREEN_SOURCE_TRACE(0x41479538u,cpu,fp,flags); /* mulss xmm1, dword ptr [edi + eax*4 + 0x20] */ numeric(0x41479538u,Op::Mulss,1u,0u,Kind::CapturedMemory,(g(R::Edi)+g(R::Eax)*0x4u+0x20u),false);
        goto L4147953E;
L4147953E: FC_PRESCREEN_SOURCE_TRACE(0x4147953Eu,cpu,fp,flags); /* mov ecx, dword ptr [edi] */ set(R::Ecx,load((g(R::Edi)),4u,false));
        goto L41479540;
L41479540: FC_PRESCREEN_SOURCE_TRACE(0x41479540u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0xffffffff */ store((g(R::Ebp)+0xFFFFFFF0u),0xFFFFFFFFu,4u,true);
        goto L41479547;
L41479547: FC_PRESCREEN_SOURCE_TRACE(0x41479547u,cpu,fp,flags); /* sub esp, 0x10 */ sub(R::Esp,0x10u);
        goto L4147954A;
L4147954A: FC_PRESCREEN_SOURCE_TRACE(0x4147954Au,cpu,fp,flags); /* mov dword ptr [esp + 0xc], eax */ store((g(R::Esp)+0xCu),g(R::Eax),4u,true);
        goto L4147954E;
L4147954E: FC_PRESCREEN_SOURCE_TRACE(0x4147954Eu,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm0 */ scalar_store((g(R::Esp)+0x8u),0u);
        goto L41479554;
L41479554: FC_PRESCREEN_SOURCE_TRACE(0x41479554u,cpu,fp,flags); /* movss dword ptr [esp + 4], xmm1 */ scalar_store((g(R::Esp)+0x4u),1u);
        goto L4147955A;
L4147955A: FC_PRESCREEN_SOURCE_TRACE(0x4147955Au,cpu,fp,flags); /* mov dword ptr [esp], ecx */ store((g(R::Esp)),g(R::Ecx),4u,true);
        goto L4147955D;
L4147955D: FC_PRESCREEN_SOURCE_TRACE(0x4147955Du,cpu,fp,flags); /* call 0x41370d00 */ adjustment(0x4147955Du);
        goto L41479562;
L41479562: FC_PRESCREEN_SOURCE_TRACE(0x41479562u,cpu,fp,flags); /* add esp, 0x10 */ add(R::Esp,0x10u);
        goto L41479565;
L41479565: FC_PRESCREEN_SOURCE_TRACE(0x41479565u,cpu,fp,flags); /* mov eax, dword ptr [ebp - 0x18] */ set(R::Eax,load((g(R::Ebp)+0xFFFFFFE8u),4u,true));
        goto L41479568;
L41479568: FC_PRESCREEN_SOURCE_TRACE(0x41479568u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
        goto L4147956E;
L4147956E: FC_PRESCREEN_SOURCE_TRACE(0x4147956Eu,cpu,fp,flags); /* add esp, 0x24 */ add(R::Esp,0x24u);
        goto L41479571;
L41479571: FC_PRESCREEN_SOURCE_TRACE(0x41479571u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
        goto L41479572;
L41479572: FC_PRESCREEN_SOURCE_TRACE(0x41479572u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
        goto L41479573;
L41479573: FC_PRESCREEN_SOURCE_TRACE(0x41479573u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
        goto L41479574;
L41479574: FC_PRESCREEN_SOURCE_TRACE(0x41479574u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
        goto L41479575;
L41479575: FC_PRESCREEN_SOURCE_TRACE(0x41479575u,cpu,fp,flags); /* ret 4 */ cpu.return_from_closed(parent.return_eip,4);return;
L41479578: FC_PRESCREEN_SOURCE_TRACE(0x41479578u,cpu,fp,flags); /* mov dword ptr [ebp - 0x20], edx */ store((g(R::Ebp)+0xFFFFFFE0u),g(R::Edx),4u,true);
        goto L4147957B;
L4147957B: FC_PRESCREEN_SOURCE_TRACE(0x4147957Bu,cpu,fp,flags); /* mov dword ptr [ebp - 0x24], edi */ store((g(R::Ebp)+0xFFFFFFDCu),g(R::Edi),4u,true);
        goto L4147957E;
L4147957E: FC_PRESCREEN_SOURCE_TRACE(0x4147957Eu,cpu,fp,flags); /* push 0x424fd7ac */ cpu.push_word(0x424FD7ACu);
        goto L41479583;
L41479583: FC_PRESCREEN_SOURCE_TRACE(0x41479583u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41479583u);
        goto L41479588;
L41479588: FC_PRESCREEN_SOURCE_TRACE(0x41479588u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L4147958B;
L4147958B: FC_PRESCREEN_SOURCE_TRACE(0x4147958Bu,cpu,fp,flags); /* cmp dword ptr [0x424fd7ac], -1 */ compare(load((0x424FD7ACu),4u,false),0xFFFFFFFFu,32);
        goto L41479592;
L41479592: FC_PRESCREEN_SOURCE_TRACE(0x41479592u,cpu,fp,flags); /* mov eax, dword ptr [0x42518540] */ set(R::Eax,load((0x42518540u),4u,false));
        goto L41479597;
L41479597: FC_PRESCREEN_SOURCE_TRACE(0x41479597u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,data.tls_array_word_for_fs2c_load(0x41479597u));
        goto L4147959E;
L4147959E: FC_PRESCREEN_SOURCE_TRACE(0x4147959Eu,cpu,fp,flags); /* mov eax, dword ptr [ecx + eax*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Eax)*0x4u),4u,false));
        goto L414795A1;
L414795A1: FC_PRESCREEN_SOURCE_TRACE(0x414795A1u,cpu,fp,flags); /* mov esi, dword ptr [eax + 8] */ set(R::Esi,load((g(R::Eax)+0x8u),4u,false));
        goto L414795A7;
L414795A7: FC_PRESCREEN_SOURCE_TRACE(0x414795A7u,cpu,fp,flags); /* jne 0x41479617 */ if(!equal())goto L41479617;goto L414795A9;
L414795A9: FC_PRESCREEN_SOURCE_TRACE(0x414795A9u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], esi */ {const U left=load((0x424B1C50u),4u,false);const U right=g(R::Esi);compare(left,right,32);}
        goto L414795AF;
L414795AF: FC_PRESCREEN_SOURCE_TRACE(0x414795AFu,cpu,fp,flags); /* jg 0x414796e8 */ if(greater())goto L414796E8;goto L414795B5;
L414795B5: FC_PRESCREEN_SOURCE_TRACE(0x414795B5u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 0 */ store((g(R::Ebp)+0xFFFFFFF0u),0x0u,4u,true);
        goto L414795BC;
L414795BC: FC_PRESCREEN_SOURCE_TRACE(0x414795BCu,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
        goto L414795C1;
L414795C1: FC_PRESCREEN_SOURCE_TRACE(0x414795C1u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
        goto L414795C3;
L414795C3: FC_PRESCREEN_SOURCE_TRACE(0x414795C3u,cpu,fp,flags); /* push 0xa07b2cb7 */ cpu.push_word(0xA07B2CB7u);
        goto L414795C8;
L414795C8: FC_PRESCREEN_SOURCE_TRACE(0x414795C8u,cpu,fp,flags); /* push 0x66a47c54 */ cpu.push_word(0x66A47C54u);
        goto L414795CD;
L414795CD: FC_PRESCREEN_SOURCE_TRACE(0x414795CDu,cpu,fp,flags); /* call 0x41b89800 */ property(0x414795CDu);
        goto L414795D2;
L414795D2: FC_PRESCREEN_SOURCE_TRACE(0x414795D2u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
        goto L414795D8;
L414795D8: FC_PRESCREEN_SOURCE_TRACE(0x414795D8u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ compare(g(R::Ecx),0xFFFEDEFEu,32);
        goto L414795DE;
L414795DE: FC_PRESCREEN_SOURCE_TRACE(0x414795DEu,cpu,fp,flags); /* ja 0x414795f0 */ if(above())goto L414795F0;unsupported("prescreen opaque guard rejected at414795DE");
L414795F0: FC_PRESCREEN_SOURCE_TRACE(0x414795F0u,cpu,fp,flags); /* mov dword ptr [0x424f4b24], eax */ store((0x424F4B24u),g(R::Eax),4u,false);
        goto L414795F5;
L414795F5: FC_PRESCREEN_SOURCE_TRACE(0x414795F5u,cpu,fp,flags); /* push 0x424fd7ac */ cpu.push_word(0x424FD7ACu);
        goto L414795FA;
L414795FA: FC_PRESCREEN_SOURCE_TRACE(0x414795FAu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x414795FAu);
        goto L414795FF;
L414795FF: FC_PRESCREEN_SOURCE_TRACE(0x414795FFu,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L41479602;
L41479602: FC_PRESCREEN_SOURCE_TRACE(0x41479602u,cpu,fp,flags); /* mov eax, dword ptr [0x42518540] */ set(R::Eax,load((0x42518540u),4u,false));
        goto L41479607;
L41479607: FC_PRESCREEN_SOURCE_TRACE(0x41479607u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,data.tls_array_word_for_fs2c_load(0x41479607u));
        goto L4147960E;
L4147960E: FC_PRESCREEN_SOURCE_TRACE(0x4147960Eu,cpu,fp,flags); /* mov eax, dword ptr [ecx + eax*4] */ set(R::Eax,load((g(R::Ecx)+g(R::Eax)*0x4u),4u,false));
        goto L41479611;
L41479611: FC_PRESCREEN_SOURCE_TRACE(0x41479611u,cpu,fp,flags); /* mov esi, dword ptr [eax + 8] */ set(R::Esi,load((g(R::Eax)+0x8u),4u,false));
        goto L41479617;
L41479617: FC_PRESCREEN_SOURCE_TRACE(0x41479617u,cpu,fp,flags); /* mov edi, dword ptr [ebp - 0x24] */ set(R::Edi,load((g(R::Ebp)+0xFFFFFFDCu),4u,true));
        goto L4147961A;
L4147961A: FC_PRESCREEN_SOURCE_TRACE(0x4147961Au,cpu,fp,flags); /* mov edx, dword ptr [ebp - 0x20] */ set(R::Edx,load((g(R::Ebp)+0xFFFFFFE0u),4u,true));
        goto L4147961D;
L4147961D: FC_PRESCREEN_SOURCE_TRACE(0x4147961Du,cpu,fp,flags); /* jmp 0x4147945e */ goto L4147945E;
L41479622: FC_PRESCREEN_SOURCE_TRACE(0x41479622u,cpu,fp,flags); /* push 0x424b03b4 */ cpu.push_word(0x424B03B4u);
        goto L41479627;
L41479627: FC_PRESCREEN_SOURCE_TRACE(0x41479627u,cpu,fp,flags); /* movss dword ptr [ebp - 0x20], xmm1 */ scalar_store((g(R::Ebp)+0xFFFFFFE0u),1u);
        goto L4147962C;
L4147962C: FC_PRESCREEN_SOURCE_TRACE(0x4147962Cu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x4147962Cu);
        goto L41479631;
L41479631: FC_PRESCREEN_SOURCE_TRACE(0x41479631u,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x20] */ scalar_load((g(R::Ebp)+0xFFFFFFE0u),1,true);
        goto L41479636;
L41479636: FC_PRESCREEN_SOURCE_TRACE(0x41479636u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L41479639;
L41479639: FC_PRESCREEN_SOURCE_TRACE(0x41479639u,cpu,fp,flags); /* cmp dword ptr [0x424b03b4], -1 */ compare(load((0x424B03B4u),4u,false),0xFFFFFFFFu,32);
        goto L41479640;
L41479640: FC_PRESCREEN_SOURCE_TRACE(0x41479640u,cpu,fp,flags); /* jne 0x41479508 */ if(!equal())goto L41479508;goto L41479646;
L41479646: FC_PRESCREEN_SOURCE_TRACE(0x41479646u,cpu,fp,flags); /* mov dword ptr [ebp - 0x28], ebx */ store((g(R::Ebp)+0xFFFFFFD8u),g(R::Ebx),4u,true);
        goto L41479649;
L41479649: FC_PRESCREEN_SOURCE_TRACE(0x41479649u,cpu,fp,flags); /* mov dword ptr [ebp - 0x24], edi */ store((g(R::Ebp)+0xFFFFFFDCu),g(R::Edi),4u,true);
        goto L4147964C;
L4147964C: FC_PRESCREEN_SOURCE_TRACE(0x4147964Cu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
        goto L41479651;
L41479651: FC_PRESCREEN_SOURCE_TRACE(0x41479651u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
        goto L41479657;
L41479657: FC_PRESCREEN_SOURCE_TRACE(0x41479657u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,data.tls_array_word_for_fs2c_load(0x41479657u));
        goto L4147965E;
L4147965E: FC_PRESCREEN_SOURCE_TRACE(0x4147965Eu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
        goto L41479661;
L41479661: FC_PRESCREEN_SOURCE_TRACE(0x41479661u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax);const U right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
        goto L41479667;
L41479667: FC_PRESCREEN_SOURCE_TRACE(0x41479667u,cpu,fp,flags); /* jg 0x4147973f */ if(greater())goto L4147973F;goto L4147966D;
L4147966D: FC_PRESCREEN_SOURCE_TRACE(0x4147966Du,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 1 */ store((g(R::Ebp)+0xFFFFFFF0u),0x1u,4u,true);
        goto L41479674;
L41479674: FC_PRESCREEN_SOURCE_TRACE(0x41479674u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
        goto L41479679;
L41479679: FC_PRESCREEN_SOURCE_TRACE(0x41479679u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
        goto L4147967B;
L4147967B: FC_PRESCREEN_SOURCE_TRACE(0x4147967Bu,cpu,fp,flags); /* push 0xe443550a */ cpu.push_word(0xE443550Au);
        goto L41479680;
L41479680: FC_PRESCREEN_SOURCE_TRACE(0x41479680u,cpu,fp,flags); /* push 0xa6703ee9 */ cpu.push_word(0xA6703EE9u);
        goto L41479685;
L41479685: FC_PRESCREEN_SOURCE_TRACE(0x41479685u,cpu,fp,flags); /* call 0x41b89800 */ property(0x41479685u);
        goto L4147968A;
L4147968A: FC_PRESCREEN_SOURCE_TRACE(0x4147968Au,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
        goto L41479690;
L41479690: FC_PRESCREEN_SOURCE_TRACE(0x41479690u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ compare(g(R::Ecx),0xFFFEDEFEu,32);
        goto L41479696;
L41479696: FC_PRESCREEN_SOURCE_TRACE(0x41479696u,cpu,fp,flags); /* ja 0x414796c6 */ if(above())goto L414796C6;unsupported("prescreen opaque guard rejected at41479696");
L414796C6: FC_PRESCREEN_SOURCE_TRACE(0x414796C6u,cpu,fp,flags); /* mov dword ptr [0x424b0028], eax */ store((0x424B0028u),g(R::Eax),4u,false);
        goto L414796CB;
L414796CB: FC_PRESCREEN_SOURCE_TRACE(0x414796CBu,cpu,fp,flags); /* push 0x424b03b4 */ cpu.push_word(0x424B03B4u);
        goto L414796D0;
L414796D0: FC_PRESCREEN_SOURCE_TRACE(0x414796D0u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x414796D0u);
        goto L414796D5;
L414796D5: FC_PRESCREEN_SOURCE_TRACE(0x414796D5u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L414796D8;
L414796D8: FC_PRESCREEN_SOURCE_TRACE(0x414796D8u,cpu,fp,flags); /* mov edi, dword ptr [ebp - 0x24] */ set(R::Edi,load((g(R::Ebp)+0xFFFFFFDCu),4u,true));
        goto L414796DB;
L414796DB: FC_PRESCREEN_SOURCE_TRACE(0x414796DBu,cpu,fp,flags); /* movss xmm1, dword ptr [ebp - 0x20] */ scalar_load((g(R::Ebp)+0xFFFFFFE0u),1,true);
        goto L414796E0;
L414796E0: FC_PRESCREEN_SOURCE_TRACE(0x414796E0u,cpu,fp,flags); /* mov ebx, dword ptr [ebp - 0x28] */ set(R::Ebx,load((g(R::Ebp)+0xFFFFFFD8u),4u,true));
        goto L414796E3;
L414796E3: FC_PRESCREEN_SOURCE_TRACE(0x414796E3u,cpu,fp,flags); /* jmp 0x41479508 */ goto L41479508;
L414796E8: FC_PRESCREEN_SOURCE_TRACE(0x414796E8u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
        goto L414796ED;
L414796ED: FC_PRESCREEN_SOURCE_TRACE(0x414796EDu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x414796EDu);
        goto L414796F2;
L414796F2: FC_PRESCREEN_SOURCE_TRACE(0x414796F2u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L414796F5;
L414796F5: FC_PRESCREEN_SOURCE_TRACE(0x414796F5u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ compare(load((0x424B1C50u),4u,false),0xFFFFFFFFu,32);
        goto L414796FC;
L414796FC: FC_PRESCREEN_SOURCE_TRACE(0x414796FCu,cpu,fp,flags); /* jne 0x414795b5 */ if(!equal())goto L414795B5;goto L41479702;
L41479702: FC_PRESCREEN_SOURCE_TRACE(0x41479702u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
        goto L4147970C;
L4147970C: FC_PRESCREEN_SOURCE_TRACE(0x4147970Cu,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
        goto L41479716;
L41479716: FC_PRESCREEN_SOURCE_TRACE(0x41479716u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
        goto L41479720;
L41479720: FC_PRESCREEN_SOURCE_TRACE(0x41479720u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
        goto L41479725;
L41479725: FC_PRESCREEN_SOURCE_TRACE(0x41479725u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41479725u);
        goto L4147972A;
L4147972A: FC_PRESCREEN_SOURCE_TRACE(0x4147972Au,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L4147972D;
L4147972D: FC_PRESCREEN_SOURCE_TRACE(0x4147972Du,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
        goto L41479732;
L41479732: FC_PRESCREEN_SOURCE_TRACE(0x41479732u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41479732u);
        goto L41479737;
L41479737: FC_PRESCREEN_SOURCE_TRACE(0x41479737u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L4147973A;
L4147973A: FC_PRESCREEN_SOURCE_TRACE(0x4147973Au,cpu,fp,flags); /* jmp 0x414795b5 */ goto L414795B5;
L4147973F: FC_PRESCREEN_SOURCE_TRACE(0x4147973Fu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
        goto L41479744;
L41479744: FC_PRESCREEN_SOURCE_TRACE(0x41479744u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41479744u);
        goto L41479749;
L41479749: FC_PRESCREEN_SOURCE_TRACE(0x41479749u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L4147974C;
L4147974C: FC_PRESCREEN_SOURCE_TRACE(0x4147974Cu,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ compare(load((0x424B1C50u),4u,false),0xFFFFFFFFu,32);
        goto L41479753;
L41479753: FC_PRESCREEN_SOURCE_TRACE(0x41479753u,cpu,fp,flags); /* jne 0x4147966d */ if(!equal())goto L4147966D;goto L41479759;
L41479759: FC_PRESCREEN_SOURCE_TRACE(0x41479759u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
        goto L41479763;
L41479763: FC_PRESCREEN_SOURCE_TRACE(0x41479763u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
        goto L4147976D;
L4147976D: FC_PRESCREEN_SOURCE_TRACE(0x4147976Du,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
        goto L41479777;
L41479777: FC_PRESCREEN_SOURCE_TRACE(0x41479777u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
        goto L4147977C;
L4147977C: FC_PRESCREEN_SOURCE_TRACE(0x4147977Cu,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x4147977Cu);
        goto L41479781;
L41479781: FC_PRESCREEN_SOURCE_TRACE(0x41479781u,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L41479784;
L41479784: FC_PRESCREEN_SOURCE_TRACE(0x41479784u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
        goto L41479789;
L41479789: FC_PRESCREEN_SOURCE_TRACE(0x41479789u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41479789u);
        goto L4147978E;
L4147978E: FC_PRESCREEN_SOURCE_TRACE(0x4147978Eu,cpu,fp,flags); /* add esp, 4 */ add(R::Esp,0x4u);
        goto L41479791;
L41479791: FC_PRESCREEN_SOURCE_TRACE(0x41479791u,cpu,fp,flags); /* mov dword ptr [ebp - 0x10], 1 */ store((g(R::Ebp)+0xFFFFFFF0u),0x1u,4u,true);
        goto L41479798;
L41479798: FC_PRESCREEN_SOURCE_TRACE(0x41479798u,cpu,fp,flags); /* jmp 0x4147966d */ goto L4147966D;
    }
};
} // namespace
void prescreen_point_414793d0_with_abi_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor,PointPrescreenNativeEffects& effects,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,PointPrescreenNativeOrigins origins){PrescreenSource(parent,cpu,fp,flags,data,crt,armor,effects,operands,backend,origins).run();}
} // namespace fc
