#include "fc/runtime_math_record_slot_native.hpp"
#include <bit>
#include <limits>

#ifndef FC_RUNTIME_MATH_RECORD_SLOT_TRACE
#define FC_RUNTIME_MATH_RECORD_SLOT_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using I=std::int32_t;
using S=std::int64_t;
using R=CandidateNativeRegister;
using Evidence=RuntimeMathRecordSlotNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class RecordSlotSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& unresolved;

    void set(R reg,U value) { cpu.define_register(reg,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("record-slot source requires a checked DWORD operand");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void multiply_frame_index() {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U address=saved_bp.read()+8u;
        const U bits=word(address,true);
        const S product=S(std::bit_cast<I>(bits))*S(0x18);
        const U result=static_cast<U>(product);
        const bool overflow=product<S(std::numeric_limits<I>::min())||
            product>S(std::numeric_limits<I>::max());
        set(R::Eax,result);
        conditions.apply({CF|OF,overflow?CF|OF:0,All&~(CF|OF)});
    }
    void add_base() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U left=saved_eax.read(),right=0x42528450u,result=left+right;
        const U flags=(W(left)+right>0xFFFFFFFFULL?CF:0)|
            (((~(left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        set(R::Eax,result);conditions.apply({All,flags,0});
    }
    void call_current_target(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),target=word(0x421B8D4Cu,false);
        const auto call=cpu.begin_call_with_captured_esp(site,6,sp);
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_indirect_call(Evidence::Indirect421b8d4c,target,joint.context());
        joint.complete();
    }

public:
    RecordSlotSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathRecordSlotNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("record-slot entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4202A185u;
        for(;;) {
            FC_RUNTIME_MATH_RECORD_SLOT_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4202A185u: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                const U value=saved_edi.read();
                set(R::Edi,value);pc=0x4202A187u;break;
            }
            case 0x4202A187u: { // push ebp
                push_register(R::Ebp);pc=0x4202A188u;break;
            }
            case 0x4202A188u: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4202A18Au;break;
            }
            case 0x4202A18Au: { // imul eax, dword ptr [ebp + 8], 0x18
                multiply_frame_index();pc=0x4202A18Eu;break;
            }
            case 0x4202A18Eu: { // add eax, 0x42528450
                add_base();pc=0x4202A193u;break;
            }
            case 0x4202A193u: { // push eax
                push_register(R::Eax);pc=0x4202A194u;break;
            }
            case 0x4202A194u: { // call dword ptr [0x421b8d4c]
                call_current_target(pc);pc=0x4202A19Au;break;
            }
            case 0x4202A19Au: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4202A19Bu;break;
            }
            case 0x4202A19Bu: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("record-slot source reached an unselected row");
            }
        }
    }
};
} // namespace

void apply_runtime_math_record_slot_4202a185_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& bindings) {
    RecordSlotSource(call,cpu,fp,conditions,bindings).run();
}
} // namespace fc
// FC_RECORD_SLOT_PAIR_BODY_BEGIN
#include "fc/runtime_math_record_slot_native.hpp"
#include <bit>
#include <limits>

#ifndef FC_RUNTIME_MATH_RECORD_SLOT_FOLLOWUP_TRACE
#define FC_RUNTIME_MATH_RECORD_SLOT_FOLLOWUP_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

namespace fc { namespace { namespace record_slot_followup {
using U=std::uint32_t;
using W=std::uint64_t;
using I=std::int32_t;
using S=std::int64_t;
using R=CandidateNativeRegister;
using Evidence=RuntimeMathRecordSlotNativeEvidenceCallee;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class RecordSlotFollowupSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& unresolved;

    void set(R reg,U value) { cpu.define_register(reg,value); }
    U word(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("record-slot source requires a checked DWORD operand");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void push_register(R source) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp)),saved_value(cpu.reg(source));
        const U sp=saved_sp.read(),value=saved_value.read();
        cpu.push_word_with_captured_esp(sp,value);
    }
    void multiply_frame_index() {
        const CandidateNativeDeferredWord saved_bp(cpu.reg(R::Ebp));
        const U address=saved_bp.read()+8u;
        const U bits=word(address,true);
        const S product=S(std::bit_cast<I>(bits))*S(0x18);
        const U result=static_cast<U>(product);
        const bool overflow=product<S(std::numeric_limits<I>::min())||
            product>S(std::numeric_limits<I>::max());
        set(R::Eax,result);
        conditions.apply({CF|OF,overflow?CF|OF:0,All&~(CF|OF)});
    }
    void add_base() {
        const CandidateNativeDeferredWord saved_eax(cpu.reg(R::Eax));
        const U left=saved_eax.read(),right=0x42528450u,result=left+right;
        const U flags=(W(left)+right>0xFFFFFFFFULL?CF:0)|
            (((~(left^right)&(left^result)&0x80000000u)!=0)?OF:0)|
            (result==0?ZF:0)|((result&0x80000000u)?SF:0)|
            ((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);
        set(R::Eax,result);conditions.apply({All,flags,0});
    }
    void call_current_target(U site) {
        const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
        const U sp=saved_sp.read(),target=word(0x421B8EC4u,false);
        const auto call=cpu.begin_call_with_captured_esp(site,6,sp);
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
        unresolved.unresolved_indirect_call(Evidence::Indirect421b8ec4,target,joint.context());
        joint.complete();
    }

public:
    RecordSlotFollowupSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathRecordSlotNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(unresolved) {
        (void)cpu.primitive_context(entered);
        if(cpu.reg(R::Esp).read()!=entered.entry_esp)
            unsupported("record-slot entry ESP differs from its issued CALL");
    }
    void run() {
        U pc=0x4202A19Cu;
        for(;;) {
            FC_RUNTIME_MATH_RECORD_SLOT_FOLLOWUP_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x4202A19Cu: { // mov edi, edi
                const CandidateNativeDeferredWord saved_edi(cpu.reg(R::Edi));
                const U value=saved_edi.read();
                set(R::Edi,value);pc=0x4202A19Eu;break;
            }
            case 0x4202A19Eu: { // push ebp
                push_register(R::Ebp);pc=0x4202A19Fu;break;
            }
            case 0x4202A19Fu: { // mov ebp, esp
                cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4202A1A1u;break;
            }
            case 0x4202A1A1u: { // imul eax, dword ptr [ebp + 8], 0x18
                multiply_frame_index();pc=0x4202A1A5u;break;
            }
            case 0x4202A1A5u: { // add eax, 0x42528450
                add_base();pc=0x4202A1AAu;break;
            }
            case 0x4202A1AAu: { // push eax
                push_register(R::Eax);pc=0x4202A1ABu;break;
            }
            case 0x4202A1ABu: { // call dword ptr [0x421b8ec4]
                call_current_target(pc);pc=0x4202A1B1u;break;
            }
            case 0x4202A1B1u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x4202A1B2u;break;
            }
            case 0x4202A1B2u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("record-slot source reached an unselected row");
            }
        }
    }
};
} } // source-local namespaces

void apply_runtime_math_record_slot_4202a19c_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathRecordSlotNativeUnresolvedCallBindings& bindings) {
    record_slot_followup::RecordSlotFollowupSource(call,cpu,fp,conditions,bindings).run();
}
} // namespace fc
// FC_RECORD_SLOT_PAIR_BODY_END
