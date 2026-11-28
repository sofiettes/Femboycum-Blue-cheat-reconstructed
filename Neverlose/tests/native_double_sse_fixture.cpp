#include "native_double_sse_fixture.hpp"
#include <cstring>
#include <intrin.h>

namespace {
using U=std::uint32_t;using B=fc::CandidateNativeFpBytes;using F=fc::CandidateNativeFpField;
using K=fc::CandidateNativeFpFieldKey;using Op=fc::CandidateNativeFpOpcode;using Kind=fc::CandidateNativeFpOperandKind;
struct alignas(16) Image{std::array<std::uint8_t,512> bytes{};};
[[noreturn]]void reject(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
U word(const std::uint8_t* p){U v=0;for(U n=0;n<4;++n)v|=U(p[n])<<(8*n);return v;}
void put(std::uint8_t* p,U value){for(U n=0;n<4;++n)p[n]=std::uint8_t(value>>(8*n));}
B owned(const std::uint8_t* p,U count){B out{};out.size=std::uint8_t(count);for(U n=0;n<count;++n)out.bytes[n]=p[n];return out;}

// Each arm restores its scratch image, executes exactly one requested numeric
// instruction, captures output, and restores/captures the complete saved host.
// There is no C++ dispatch, CALL, unrelated SSE or x87 operation in that region.
extern "C" __declspec(noinline)void native_double_addsd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        addsd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_addsd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        addsd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_addsd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        addsd xmm0,qword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulsd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        mulsd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulsd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        mulsd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulsd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        mulsd xmm0,qword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_subsd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        subsd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_subsd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        subsd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_subsd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        subsd xmm0,qword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_divsd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        divsd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_divsd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        divsd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_divsd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        divsd xmm0,qword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_addpd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        addpd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_addpd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        addpd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_addpd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        addpd xmm0,xmmword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulpd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        mulpd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulpd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        mulpd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_mulpd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        mulpd xmm0,xmmword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_cvtdq2pd_self_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        cvtdq2pd xmm0,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_cvtdq2pd_distinct_machine(const void* input,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        fxrstor [eax]
        cvtdq2pd xmm1,xmm0
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_cvtdq2pd_memory_machine(const void* input,const void* operand,void* output,const void* saved,void* restored) {
    __asm {
        mov eax,input
        mov edx,operand
        fxrstor [eax]
        cvtdq2pd xmm0,qword ptr [edx]
        mov eax,output
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
        mov eax,restored
        fxsave [eax]
    }
}

extern "C" __declspec(noinline)void native_double_cvtsd2si32_register_machine(const void* input,void* output,U* integer_result,const void* saved,void* restored) {
    __asm {
        mov ecx,input
        fxrstor [ecx]
        cvtsd2si eax,xmm0
        mov ecx,integer_result
        mov dword ptr [ecx],eax
        mov ecx,output
        fxsave [ecx]
        mov ecx,saved
        fxrstor [ecx]
        mov ecx,restored
        fxsave [ecx]
    }
}

extern "C" __declspec(noinline)void native_double_cvtsd2si32_memory_machine(const void* input,const void* operand,void* output,U* integer_result,const void* saved,void* restored) {
    __asm {
        mov ecx,input
        mov edx,operand
        fxrstor [ecx]
        cvtsd2si eax,qword ptr [edx]
        mov ecx,integer_result
        mov dword ptr [ecx],eax
        mov ecx,output
        fxsave [ecx]
        mov ecx,saved
        fxrstor [ecx]
        mov ecx,restored
        fxsave [ecx]
    }
}
using RegisterMachine=void(*)(const void*,void*,const void*,void*);
using MemoryMachine=void(*)(const void*,const void*,void*,const void*,void*);
struct Machines{RegisterMachine self,distinct;MemoryMachine memory;};
const std::array<Machines,7> machines{{
    {native_double_addsd_self_machine,native_double_addsd_distinct_machine,native_double_addsd_memory_machine},
    {native_double_mulsd_self_machine,native_double_mulsd_distinct_machine,native_double_mulsd_memory_machine},
    {native_double_subsd_self_machine,native_double_subsd_distinct_machine,native_double_subsd_memory_machine},
    {native_double_divsd_self_machine,native_double_divsd_distinct_machine,native_double_divsd_memory_machine},
    {native_double_addpd_self_machine,native_double_addpd_distinct_machine,native_double_addpd_memory_machine},
    {native_double_mulpd_self_machine,native_double_mulpd_distinct_machine,native_double_mulpd_memory_machine},
    {native_double_cvtdq2pd_self_machine,native_double_cvtdq2pd_distinct_machine,native_double_cvtdq2pd_memory_machine},
}};
U operation_index(Op opcode){switch(opcode){case Op::Addsd:return 0;case Op::Mulsd:return 1;case Op::Subsd:return 2;case Op::Divsd:return 3;case Op::Addpd:return 4;case Op::Mulpd:return 5;case Op::Cvtdq2pd:return 6;case Op::Cvtsd2si32:return 7;default:reject("double SSE fixture does not implement this opcode");}}
NativeDoubleSseHostProfile observe_host(){
    NativeDoubleSseHostProfile p;int leaf[4]{};__cpuid(leaf,0);const U maximum=U(leaf[0]);
    std::memcpy(p.vendor.data(),&leaf[1],4);std::memcpy(p.vendor.data()+4,&leaf[3],4);std::memcpy(p.vendor.data()+8,&leaf[2],4);
    if(maximum<1)reject("double SSE fixture requires CPUID feature information");__cpuid(leaf,1);
    p.cpuid1_eax=U(leaf[0]);p.cpuid1_ecx=U(leaf[2]);p.cpuid1_edx=U(leaf[3]);
    const U base_family=(p.cpuid1_eax>>8)&15;p.family=base_family+(base_family==15?((p.cpuid1_eax>>20)&255):0);
    p.model=(p.cpuid1_eax>>4)&15;if(base_family==6||base_family==15)p.model|=((p.cpuid1_eax>>16)&15)<<4;p.stepping=p.cpuid1_eax&15;
    if((p.cpuid1_edx&(7u<<24))!=(7u<<24))reject("double SSE fixture requires actual FXSAVE/SSE/SSE2 support");
    Image host;_fxsave(host.bytes.data());const U mask=word(host.bytes.data()+28);p.mxcsr_mask=mask?mask:0xFFBFu;return p;
}
}
NativeDoubleSseFixture::NativeDoubleSseFixture():profile(observe_host()){}

fc::CandidateNativeFpInstructionEffects NativeDoubleSseFixture::prepare_instruction(
    const fc::CandidateNativeFpInstruction& r,const fc::CandidateNativeFpReadView& before){
    last_host_restored=false;
    const U operation=operation_index(r.opcode);const bool exact=operation==6,gp=operation==7;
    const bool packed=operation==4||operation==5;const bool memory=r.operand_kind==Kind::CapturedMemory;
    const U source_width=packed?16u:8u;
    if(r.xmm_destination>=8||r.xmm_source>=8||r.logical_st_index||
       (gp&&r.xmm_destination)||
       (memory&&(r.xmm_source||r.captured_operand.size!=source_width))||
       (!memory&&(r.operand_kind!=Kind::XmmRegister||r.captured_operand.size)))
        reject("double SSE fixture requires canonical registers and exact captured source widths");
    U csr=0;
    if(!exact){const B control=before.read_field({F::Mxcsr,0},0,4);if(control.size!=4)reject("double SSE fixture needs exactly MXCSR4");csr=word(control.bytes.data());
        if((csr&0x1F80u)!=0x1F80u||(csr&~0xFFFFu)||(csr&~profile.mxcsr_mask))reject("unmasked or unsupported virtual MXCSR rejected before scratch restore");}
    B left{},right{};
    if(!exact&&!gp){left=before.read_field({F::XmmRegister,r.xmm_destination},0,source_width);if(left.size!=source_width)reject("short double SSE destination source");}
    if(memory)right=r.captured_operand;
    else if(!exact&&!gp&&r.xmm_source==r.xmm_destination)right=left;
    else right=before.read_field({F::XmmRegister,r.xmm_source},0,source_width);
    if(right.size!=source_width)reject("short double SSE explicit source");

    Image host,input,output,restored;alignas(16) std::array<std::uint8_t,16> operand{};U integer_result=0;
    _fxsave(host.bytes.data());input=host;put(input.bytes.data()+24,exact?0x1F80u:csr);
    U arm=memory?2u:(!gp&&r.xmm_destination!=r.xmm_source?1u:0u);
    const U destination_offset=arm==1?176u:160u;
    if(!exact&&!gp)std::memcpy(input.bytes.data()+destination_offset,left.bytes.data(),source_width);
    if(memory)std::memcpy(operand.data(),right.bytes.data(),source_width);
    else std::memcpy(input.bytes.data()+160,right.bytes.data(),source_width);
    if(gp){if(memory)native_double_cvtsd2si32_memory_machine(input.bytes.data(),operand.data(),output.bytes.data(),&integer_result,host.bytes.data(),restored.bytes.data());
        else native_double_cvtsd2si32_register_machine(input.bytes.data(),output.bytes.data(),&integer_result,host.bytes.data(),restored.bytes.data());}
    else if(memory)machines[operation].memory(input.bytes.data(),operand.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else if(arm==0)machines[operation].self(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    else machines[operation].distinct(input.bytes.data(),output.bytes.data(),host.bytes.data(),restored.bytes.data());
    last_host_restored=std::memcmp(host.bytes.data(),restored.bytes.data(),512)==0;
    if(!last_host_restored)reject("double SSE machine arm failed complete saved host FX restore");++executions[operation][arm];
    fc::CandidateNativeFpInstructionEffects e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;
    if(gp){e.writeback=fc::CandidateNativeFpWriteback::Produced;e.result_destination=fc::CandidateNativeFpResultDestination::FullGp32;e.result=owned(reinterpret_cast<const std::uint8_t*>(&integer_result),4);}
    else e.writes[e.write_count++]={K{F::XmmRegister,r.xmm_destination},0,owned(output.bytes.data()+destination_offset,packed||exact?16u:8u)};
    if(!exact)e.writes[e.write_count++]={K{F::Mxcsr,0},0,owned(output.bytes.data()+24,4)};
    return e;
}
