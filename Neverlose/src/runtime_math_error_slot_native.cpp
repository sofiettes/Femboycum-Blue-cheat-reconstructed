#include "fc/runtime_math_error_slot_native.hpp"
// FC_ERROR_SLOT_CONTEXT_SOURCE_INCLUDE_BEGIN
#include "fc/runtime_math_context_getter_native.hpp"
// FC_ERROR_SLOT_CONTEXT_SOURCE_INCLUDE_END
#include <array>
#include <bit>

#ifndef FC_RUNTIME_MATH_ERROR_SLOT_TRACE
#define FC_RUNTIME_MATH_ERROR_SLOT_TRACE(va,cpu,fp,conditions) ((void)0)
#endif

// FC_ERROR_SLOT_CONTEXT_SOURCE_OBSERVER_DECL_BEGIN
namespace fc {
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotSourceNativeComponents&);
} // namespace fc
// FC_ERROR_SLOT_CONTEXT_SOURCE_OBSERVER_DECL_END
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_OBSERVER_DECL_BEGIN
namespace fc {
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents&);
} // namespace fc
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_OBSERVER_DECL_END
namespace fc {
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary&, CandidateNativeAbiState&,
    CandidateNativeFpState&, CandidateNativeConditionState&,
    const RuntimeMathErrorContextNativeComponents&);
} // namespace fc
namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

[[noreturn]] void unsupported(const char* why) {
    throw UnsupportedCandidateNativeAbiPath(why);
}

class ErrorSlotCallerSource {
    const CandidateNativeCallBoundary entered;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& conditions;
    RuntimeMathErrorSlotNativeUnresolvedCallBindings* unresolved;
    // FC_ERROR_SLOT_CONTEXT_SOURCE_MODE_FIELD_BEGIN
    RuntimeMathErrorSlotSourceNativeComponents* source_components;
    // FC_ERROR_SLOT_CONTEXT_SOURCE_MODE_FIELD_END
    // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_MODE_FIELD_BEGIN
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents* fields_components = nullptr;
    const RuntimeMathErrorContextAllocationSourceNativeComponents* const allocation_components = nullptr;
    const RuntimeMathErrorContextNativeComponents* runtime_components = nullptr;
    // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_MODE_FIELD_END

    U g(R reg) { return cpu.reg(reg).read(); }
    void set(R reg,U value) { cpu.define_register(reg,value); }
    void copy(R destination,R source) { cpu.reg(destination)=cpu.reg(source); }
    U stack_word(U address) {
        const auto bytes=cpu.read_stack_bytes(address,4);
        if(bytes.size()!=4) unsupported("error-slot caller requires an actual DWORD stack operand");
        U value=0;
        for(U i=0;i<4;++i) value|=U(bytes[i])<<(8*i);
        return value;
    }
    void store_dword(U address,U captured_value) {
        std::array<std::uint8_t,4> bytes{};
        for(U i=0;i<4;++i) bytes[i]=std::uint8_t(captured_value>>(8*i));
        cpu.storage().write_bytes(address,bytes);
    }
    void logical(U value) {
        conditions.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    void arithmetic(U left,U right,U result,bool addition) {
        const bool carry=addition?W(left)+right>0xFFFFFFFFULL:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&0x80000000u)!=0):
            (((left^right)&(left^result)&0x80000000u)!=0);
        const U flags=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&0x80000000u)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
        conditions.apply({All,flags,0});
    }
    void subtract_one() {
        const U left=g(R::Eax),right=1,result=left-right;
        set(R::Eax,result);
        arithmetic(left,right,result,false);
    }

    // FC_ERROR_SLOT_CONTEXT_SOURCE_FORWARDING_HELPER_BEGIN
    void enter_slot_child(const CandidateNativeCallBoundary& call) {
        if(allocation_components) {
            resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,*allocation_components);
            return;
        }
        if(runtime_components) {
            resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,*runtime_components);
            return;
        }
        // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_FORWARDING_BEGIN
        if(fields_components) {
            resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,*fields_components);
            return;
        }
        // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_FORWARDING_END
        if(source_components) {
            resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,*source_components);
            return;
        }
        resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,*unresolved);
    }
    // FC_ERROR_SLOT_CONTEXT_SOURCE_FORWARDING_HELPER_END
public:
    ErrorSlotCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathErrorSlotNativeUnresolvedCallBindings& unresolved)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(&unresolved),source_components(nullptr) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("error-slot caller entry ESP differs from issued CALL");
    }

    // FC_ERROR_SLOT_CONTEXT_SOURCE_SOURCE_CONSTRUCTOR_BEGIN
    ErrorSlotCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathErrorSlotSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(nullptr),source_components(&components) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("error-slot caller entry ESP differs from issued CALL");
    }
    // FC_ERROR_SLOT_CONTEXT_SOURCE_SOURCE_CONSTRUCTOR_END
    // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_CONSTRUCTOR_BEGIN
    ErrorSlotCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        RuntimeMathErrorSlotContextFieldsSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(nullptr),
         source_components(nullptr),fields_components(&components) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("error-slot caller entry ESP differs from issued CALL");
    }
    // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_CONSTRUCTOR_END
    ErrorSlotCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(nullptr),
         source_components(nullptr),runtime_components(&components) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("error-slot caller entry ESP differs from issued CALL");
    }
    ErrorSlotCallerSource(const CandidateNativeCallBoundary& call,
        CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& conditions,
        const RuntimeMathErrorContextAllocationSourceNativeComponents& components)
        :entered(call),cpu(cpu),fp(fp),conditions(conditions),unresolved(nullptr),
         source_components(nullptr),allocation_components(&components),runtime_components(&components.context_calls) {
        (void)cpu.primitive_context(entered);
        if(g(R::Esp)!=entered.entry_esp)
            unsupported("error-slot caller entry ESP differs from issued CALL");
    }
    void run(U pc) {
        for(;;) {
            FC_RUNTIME_MATH_ERROR_SLOT_TRACE(pc,cpu,fp,conditions);
            switch(pc) {
            case 0x42027255u: { // mov edi, edi
                copy(R::Edi,R::Edi);pc=0x42027257u;break;
            }
            case 0x42027257u: { // push ebp
                const CandidateNativeDeferredWord captured_esp(cpu.reg(R::Esp)),
                    captured_ebp(cpu.reg(R::Ebp));
                const U esp=captured_esp.read(),value=captured_ebp.read();
                cpu.push_word_with_captured_esp(esp,value);pc=0x42027258u;break;
            }
            case 0x42027258u: { // mov ebp, esp
                copy(R::Ebp,R::Esp);pc=0x4202725Au;break;
            }
            case 0x4202725Au: { // mov eax, dword ptr [ebp + 8]
                const U address=g(R::Ebp)+8u;
                set(R::Eax,stack_word(address));pc=0x4202725Du;break;
            }
            case 0x4202725Du: { // sub eax, 1
                subtract_one();pc=0x42027260u;break;
            }
            case 0x42027260u: { // je 0x42027279
                pc=(conditions.read(ZF)&ZF)?0x42027279u:0x42027262u;break;
            }
            case 0x42027262u: { // sub eax, 1
                subtract_one();pc=0x42027265u;break;
            }
            case 0x42027265u: { // je 0x4202726c
                pc=(conditions.read(ZF)&ZF)?0x4202726Cu:0x42027267u;break;
            }
            case 0x42027267u: { // sub eax, 1
                subtract_one();pc=0x4202726Au;break;
            }
            case 0x4202726Au: { // jne 0x42027284
                pc=(conditions.read(ZF)&ZF)?0x4202726Cu:0x42027284u;break;
            }
            case 0x4202726Cu: { // call 0x42026fb4
                const auto call=cpu.begin_call(pc,5);
                enter_slot_child(call);
                pc=0x42027271u;break;
            }
            case 0x42027271u: { // mov dword ptr [eax], 0x22
                const U address=g(R::Eax);
                store_dword(address,0x22u);pc=0x42027277u;break;
            }
            case 0x42027277u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42027278u;break;
            }
            case 0x42027278u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42027279u: { // call 0x42026fb4
                const auto call=cpu.begin_call(pc,5);
                enter_slot_child(call);
                pc=0x4202727Eu;break;
            }
            case 0x4202727Eu: { // mov dword ptr [eax], 0x21
                const U address=g(R::Eax);
                store_dword(address,0x21u);pc=0x42027284u;break;
            }
            case 0x42027284u: { // pop ebp
                set(R::Ebp,cpu.pop_word());pc=0x42027285u;break;
            }
            case 0x42027285u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42026FB4u: { // call 0x4203dc15
                const auto call=cpu.begin_call(pc,5);
                if(allocation_components) {
                    resolve_runtime_math_context_4203dc15_ordinary(call,cpu,fp,conditions,*allocation_components);
                    pc=0x42026FB9u;break;
                }
                if(runtime_components) {
                    resolve_runtime_math_context_4203dc15_ordinary(
                        call,cpu,fp,conditions,*runtime_components);
                    pc=0x42026FB9u;break;
                }
                // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_DIRECT_CHILD_BEGIN
                if(fields_components) {
                    resolve_runtime_math_context_4203dc15_ordinary(
                        call,cpu,fp,conditions,fields_components->context_getter);
                    pc=0x42026FB9u;break;
                }
                // FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_DIRECT_CHILD_END
                // FC_ERROR_SLOT_CONTEXT_SOURCE_DIRECT_CHILD_BEGIN
                if(source_components) {
                    resolve_runtime_math_context_4203dc15_ordinary(
                        call,cpu,fp,conditions,source_components->context_getter);
                    pc=0x42026FB9u;break;
                }
                // FC_ERROR_SLOT_CONTEXT_SOURCE_DIRECT_CHILD_END
                CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
                unresolved->unresolved_call_4203dc15(joint.context());
                joint.complete();pc=0x42026FB9u;break;
            }
            case 0x42026FB9u: { // test eax, eax
                const U captured=g(R::Eax);
                logical(captured);pc=0x42026FBBu;break;
            }
            case 0x42026FBBu: { // jne 0x42026fc3
                pc=(conditions.read(ZF)&ZF)?0x42026FBDu:0x42026FC3u;break;
            }
            case 0x42026FBDu: { // mov eax, 0x424adf20
                set(R::Eax,0x424ADF20u);pc=0x42026FC2u;break;
            }
            case 0x42026FC2u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            case 0x42026FC3u: { // add eax, 0x10
                const U left=g(R::Eax),right=0x10u,result=left+right;
                set(R::Eax,result);arithmetic(left,right,result,true);
                pc=0x42026FC6u;break;
            }
            case 0x42026FC6u: { // ret
                cpu.return_from_closed(entered.return_eip,0);return;
            }
            default:
                unsupported("error-slot caller reached an unselected source row");
            }
        }
    }
};
} // namespace

void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotNativeUnresolvedCallBindings& bindings) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,bindings).run(0x42026FB4u);
}

void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotNativeUnresolvedCallBindings& bindings) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,bindings).run(0x42027255u);
}
// FC_ERROR_SLOT_CONTEXT_SOURCE_OVERLOADS_BEGIN
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42026FB4u);
}

void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42027255u);
}
// FC_ERROR_SLOT_CONTEXT_SOURCE_OVERLOADS_END
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_OVERLOADS_BEGIN
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42026FB4u);
}

void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    RuntimeMathErrorSlotContextFieldsSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42027255u);
}
// FC_ERROR_SLOT_CONTEXT_FIELDS_SOURCE_OVERLOADS_END
void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42026FB4u);
}
void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42027255u);
}

void resolve_runtime_math_error_slot_42026fb4_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42026FB4u);
}

void set_runtime_math_error_code_42027255_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextAllocationSourceNativeComponents& components) {
    ErrorSlotCallerSource(call,cpu,fp,conditions,components).run(0x42027255u);
}
} // namespace fc
