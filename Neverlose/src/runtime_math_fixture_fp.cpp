#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <intrin.h>

namespace fc {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using F = CandidateNativeFpField;
using K = CandidateNativeFpFieldKey;
using B = CandidateNativeFpBytes;
using O = CandidateNativeFpOpcode;
using E = CandidateNativeFpInstructionEffects;
constexpr K cw{F::X87ControlWord,0}, sw{F::X87StatusWord,0}, tw{F::X87TagWord,0}, mx{F::Mxcsr,0};
[[noreturn]] void reject(const char* why) { throw UnsupportedCandidateNativeAbiPath(why); }
B bytes(const void* p, U count) {
    B b{}; b.size=static_cast<std::uint8_t>(count); std::memcpy(b.bytes.data(),p,count); return b;
}
B integer(W value,U count) {
    B b{}; b.size=static_cast<std::uint8_t>(count);
    for(U n=0;n<count;++n) b.bytes[n]=static_cast<std::uint8_t>(value>>(8*n)); return b;
}
W number(B b) { W n=0; for(U i=0;i<b.size;++i) n|=W(b.bytes[i])<<(8*i); return n; }
U read(const CandidateNativeFpReadView& v,K k,U count) { return static_cast<U>(number(v.read_field(k,0,count))); }
void field(E& e,K k,B b) { e.writes[e.write_count++]={k,0,b}; }
void output(E& e,B b,CandidateNativeFpResultDestination d=CandidateNativeFpResultDestination::MemoryOperand) {
    e.writeback=CandidateNativeFpWriteback::Produced; e.result_destination=d; e.result=b;
}
struct alignas(16) Image { std::array<std::uint8_t,512> data{}; };
U get(const Image& i,U offset,U count) {
    U v=0; for(U j=0;j<count;++j) v|=U(i.data[offset+j])<<(8*j); return v;
}
void put(Image& i,U offset,U value,U count) {
    for(U j=0;j<count;++j) i.data[offset+j]=static_cast<std::uint8_t>(value>>(8*j));
}
U classification(const std::uint8_t* raw) {
    W significand=0; for(U n=0;n<8;++n) significand|=W(raw[n])<<(8*n);
    const U exponent=(U(raw[8])|(U(raw[9])<<8))&0x7FFF;
    if(!exponent && !significand) return 1; // zero
    if(exponent==0x7FFF || !exponent || !(significand>>63)) return 2; // special
    return 0; // finite normal
}
E advanced() { E e{}; e.completion=CandidateNativeFpCompletion::Advanced; return e; }
E delivered(const CandidateNativeFpInstruction& i,U status,U control) {
    auto e=advanced(); e.completion=CandidateNativeFpCompletion::ExceptionDelivered;
    const U pending=status&~control&0x3F;
    e.delivery=CandidateNativeFpDelivery{16,static_cast<std::uint16_t>(status),0,pending,i.origin,{}};
    e.pending_x87_causes_after=static_cast<std::uint16_t>(pending); return e;
}
bool numeric(O op) {
    return op==O::Fld64 || op==O::Fst64 || op==O::Fstp64 || op==O::Fstp32 || op==O::Frndint ||
        op==O::FxchSt || op==O::FaddSt || op==O::FucomSt || op==O::FstpSt;
}
void numeric_environment(E& e,bool memory_operand) {
    for(F f : {F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector})
        e.unbound_environment_fields[e.unbound_environment_count++]={f,0};
    if(memory_operand) for(F f : {F::X87DataPointer,F::X87DataSelector})
        e.unbound_environment_fields[e.unbound_environment_count++]={f,0};
}
bool scalar_opcode(O op) {
    return op==O::Cvtsi2ss || op==O::Mulss || op==O::Cvtss2sd || op==O::Cvttss2si;
}
E scalar_instruction(const CandidateNativeFpInstruction& i,const CandidateNativeFpReadView& before) {
    // These new SSE requests never materialize x87 state or preserved XMM runs.
    const U supplied_mxcsr=read(before,mx,4);
    if((supplied_mxcsr&0x1F80u)!=0x1F80u) reject("scalar fixture requires masked SSE exceptions");
    B left{},right{}; U signed_bits=0;
    if(i.opcode==O::Cvtsi2ss) {
        if(i.operand_kind!=CandidateNativeFpOperandKind::CapturedSigned32 || i.captured_operand.size!=4)
            reject("scalar CVTSI2SS requires captured signed32");
        signed_bits=static_cast<U>(number(i.captured_operand));
    } else {
        if(i.operand_kind==CandidateNativeFpOperandKind::XmmRegister)
            right=before.read_field({F::XmmRegister,i.xmm_source},0,4);
        else if(i.operand_kind==CandidateNativeFpOperandKind::CapturedMemory && i.captured_operand.size==4)
            right=i.captured_operand;
        else reject("scalar SSE requires low32 register or captured memory4");
        if(i.opcode==O::Mulss)left=before.read_field({F::XmmRegister,i.xmm_destination},0,4);
    }
    Image host,image,after; _fxsave(host.data.data()); image=host;
    const U supported=get(host,28,4);
    if(supplied_mxcsr&~supported)reject("scalar fixture MXCSR unsupported by actual host");
    put(image,24,supplied_mxcsr,4);
    // Internal scratch placeholders are never emitted as source state.
    std::fill_n(image.data.data()+160,32,std::uint8_t{});
    if(left.size)std::memcpy(image.data.data()+160,left.bytes.data(),4);
    if(right.size)std::memcpy(image.data.data()+176,right.bytes.data(),4);
    auto* input=image.data.data();auto* result=after.data.data();auto* saved=host.data.data();U gp_result=0;
    __asm { mov eax,input }
    __asm { fxrstor [eax] }
    switch(i.opcode) {
    case O::Cvtsi2ss: __asm { mov eax,signed_bits }
        __asm { cvtsi2ss xmm0,eax } break;
    case O::Mulss: __asm { mulss xmm0,xmm1 } break;
    case O::Cvtss2sd: __asm { cvtss2sd xmm0,xmm1 } break;
    case O::Cvttss2si: __asm { cvttss2si eax,xmm1 }
        __asm { mov gp_result,eax } break;
    default: break;
    }
    __asm { mov eax,result }
    __asm { fxsave [eax] }
    __asm { mov eax,saved }
    __asm { fxrstor [eax] }
    auto e=advanced();field(e,mx,integer(get(after,24,4),4));
    if(i.opcode==O::Cvttss2si)output(e,integer(gp_result,4),CandidateNativeFpResultDestination::FullGp32);
    else field(e,{F::XmmRegister,i.xmm_destination},bytes(after.data.data()+160,i.opcode==O::Cvtss2sd?8u:4u));
    return e;
}
} // namespace

CandidateNativeFpInstructionEffects RuntimeMathFixtureFp::prepare_instruction(
    const CandidateNativeFpInstruction& i,const CandidateNativeFpReadView& before) {
    instructions.push_back(i.origin.evidence_instruction);
    auto e=advanced(); const auto op=i.opcode;
    if(scalar_opcode(op))return scalar_instruction(i,before);
    if(op==O::Stmxcsr) { output(e,before.read_field(mx,0,4)); return e; }
    if(op==O::Fnstcw) { output(e,before.read_field(cw,0,2)); return e; }
    if(op==O::FnstswAx) { output(e,before.read_field(sw,0,2),CandidateNativeFpResultDestination::LowAx); return e; }

    const bool sse=op==O::Addsd || op==O::CmpNlePd || op==O::Ucomisd;
    if(!sse && op!=O::Wait && op!=O::Fldcw && !numeric(op)) reject("fixture FP opcode outside authored binding");
    U control=0,status=0,tags=0,top=0;
    if(!sse) {
        control=read(before,cw,2); status=read(before,sw,2);
        if(status&~control&0x3F) return delivered(i,status,control);
        if(op==O::Wait) return e;
        if(numeric(op) && (control&0x3F)!=0x3F)
            reject("fixture numeric x87 binding requires all exception masks");
        if(op==O::Fldcw && i.captured_operand.size!=2) reject("fixture FLDCW missing exact two bytes");
    }

    Image host,image,after; _fxsave(host.data.data()); image=host;
    std::array<bool,8> changed{};
    if(sse) {
        const U value=read(before,mx,4),mask=get(host,28,4);
        if((value&0x1F80)!=0x1F80) reject("fixture SSE binding requires all exception masks");
        if(value&~mask) reject("fixture MXCSR bits not supported by this authored host binding");
        put(image,24,value,4);
        const auto left=before.read_field({F::XmmRegister,i.xmm_destination},0,16);
        std::memcpy(image.data.data()+160,left.bytes.data(),16);
        B right{};
        if(i.operand_kind==CandidateNativeFpOperandKind::XmmRegister)
            right=before.read_field({F::XmmRegister,i.xmm_source},0,16);
        else if(i.operand_kind==CandidateNativeFpOperandKind::CapturedMemory && i.captured_operand.size==16)
            right=i.captured_operand;
        else reject("fixture SSE missing exact second operand");
        std::memcpy(image.data.data()+176,right.bytes.data(),16);
    } else {
        put(image,0,control,2); put(image,2,status,2);
        if(numeric(op)) {
            tags=read(before,tw,2); top=(status>>11)&7;
            U compressed=0; for(U n=0;n<8;++n) if(((tags>>(n*2))&3)!=3) compressed|=1u<<n;
            put(image,4,compressed,1);
            auto use=[&](U logical) {
                const U physical=(top+logical)&7;
                if(((tags>>(physical*2))&3)==3) reject("fixture requires a supplied nonempty consumed x87 register");
                const auto raw=before.read_field({F::X87PhysicalRegister,static_cast<std::uint8_t>(physical)},0,10);
                if(classification(raw.bytes.data())!=((tags>>(physical*2))&3))
                    reject("fixture full x87 tag does not match consumed raw80 classification");
                std::memcpy(image.data.data()+32+logical*16,raw.bytes.data(),10);
            };
            if(op==O::Fld64) {
                const U physical=(top+7)&7;
                if(((tags>>(physical*2))&3)!=3) reject("fixture FLD stack overflow path is outside binding");
                if(i.captured_operand.size!=8) reject("fixture FLD64 missing exact bytes");
                changed[physical]=true;
            } else {
                use(0);
                if(op==O::FxchSt || op==O::FaddSt || op==O::FucomSt) {
                    if(i.logical_st_index!=1) reject("fixture binary x87 opcode requires ST1"); use(1);
                }
                if(op==O::Frndint || op==O::FaddSt) changed[top]=true;
                if(op==O::FxchSt) changed[top]=changed[(top+1)&7]=true;
                if(op==O::FstpSt) {
                    if(i.logical_st_index>1) reject("fixture FSTP ST index outside body graph");
                    changed[(top+i.logical_st_index)&7]=true;
                }
            }
        }
    }
    auto* input_image=image.data.data(); auto* output_image=after.data.data(); auto* saved=host.data.data();
    const auto* operand=i.captured_operand.bytes.data();
    std::array<std::uint8_t,8> result{}; auto* result_pointer=result.data(); U condition_bits=0;
    // No C++ calls/allocation occur between the two FXRSTOR instructions.
    // FXSAVE is nonwaiting, so a newly pending x87 cause is never delivered by
    // a hidden trailing WAIT in the binding. Host environment is restored.
    __asm {
        mov eax,input_image
        fxrstor [eax]
    }
    switch(op) {
    case O::Fldcw: __asm { mov eax,operand }
        __asm { fldcw word ptr [eax] } break;
    case O::Fld64: __asm { mov eax,operand }
        __asm { fld qword ptr [eax] } break;
    case O::Fst64: __asm { mov eax,result_pointer }
        __asm { fst qword ptr [eax] } break;
    case O::Fstp64: __asm { mov eax,result_pointer }
        __asm { fstp qword ptr [eax] } break;
    case O::Fstp32: __asm { mov eax,result_pointer }
        __asm { fstp dword ptr [eax] } break;
    case O::Frndint: __asm { frndint } break;
    case O::FxchSt: __asm { fxch st(1) } break;
    case O::FaddSt: __asm { fadd st,st(1) } break;
    case O::FucomSt: __asm { fucom st(1) } break;
    case O::FstpSt:
        if(i.logical_st_index==0) { __asm { fstp st(0) } }
        else { __asm { fstp st(1) } } break;
    case O::Addsd: __asm { addsd xmm0,xmm1 } break;
    case O::CmpNlePd: __asm { cmpnlepd xmm0,xmm1 } break;
    case O::Ucomisd: __asm {
            ucomisd xmm0,xmm1
            pushfd
            pop eax
            mov condition_bits,eax
        } break;
    default: break;
    }
    __asm {
        mov eax,output_image
        fxsave [eax]
        mov eax,saved
        fxrstor [eax]
    }

    if(sse) {
        field(e,mx,integer(get(after,24,4),4));
        if(op==O::Ucomisd) e.conditions={0x8D5,condition_bits&0x8D5,0};
        else field(e,{F::XmmRegister,i.xmm_destination},bytes(after.data.data()+160,16));
        return e;
    }
    if(op==O::Fldcw) {
        field(e,cw,integer(get(after,0,2),2)); field(e,sw,integer(get(after,2,2),2));
        e.pending_x87_causes_after=static_cast<std::uint16_t>(get(after,2,2)&~get(after,0,2)&0x3F); return e;
    }
    const U new_status=get(after,2,2),new_top=(new_status>>11)&7,compressed=get(after,4,1);
    U new_tags=tags;
    for(U physical=0;physical<8;++physical) {
        if(!(compressed&(1u<<physical))) new_tags=(new_tags&~(3u<<(physical*2)))|(3u<<(physical*2));
        else if(changed[physical]) {
            const U logical=(physical+8-new_top)&7;
            const auto* raw=after.data.data()+32+logical*16;
            new_tags=(new_tags&~(3u<<(physical*2)))|(classification(raw)<<(physical*2));
            field(e,{F::X87PhysicalRegister,static_cast<std::uint8_t>(physical)},bytes(raw,10));
        }
    }
    field(e,sw,integer(new_status,2)); field(e,tw,integer(new_tags,2));
    e.detected_x87_causes=static_cast<std::uint16_t>((new_status&~status)&0x3F);
    e.pending_x87_causes_after=static_cast<std::uint16_t>(new_status&~control&0x3F);
    if(op==O::Fst64 || op==O::Fstp64) output(e,bytes(result.data(),8));
    if(op==O::Fstp32) output(e,bytes(result.data(),4));
    numeric_environment(e,i.origin.memory_token.has_value()); return e;
}
} // namespace fc
