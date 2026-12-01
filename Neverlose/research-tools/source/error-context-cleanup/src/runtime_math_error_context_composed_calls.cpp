#include "runtime_math_error_context_composed_calls.hpp"
#include "fc/runtime_math_error_code_map_native.hpp"
#include "fc/runtime_math_context_allocation_mode_native.hpp"
#include "fc/runtime_math_exception_frame_native.hpp"

namespace fc { namespace FC_COMPOSED_CONTEXT_DETAIL_NAMESPACE {
namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
[[noreturn]] void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
U direct_evidence(U site){
    switch(site){
    case 0x42025F6Du:return 0x42025FA2u;
    case 0x42025FA9u:return 0x41E02A10u;
    case 0x42025FB4u:return 0x4202A185u;
    case 0x42025FC4u:return 0x4202605Eu;
    case 0x42025FD6u:return 0x42025FF0u;
    case 0x42025FF2u:return 0x4202A19Cu;
    case 0x42026FB4u:return 0x4203DC15u;
    case 0x4202726Cu:return 0x42026FB4u;
    case 0x42027279u:return 0x42026FB4u;
    case 0x4203D860u:return 0x42026FFDu;
    case 0x4203D868u:return 0x42026FB4u;
    case 0x4203DC2Cu:return 0x4203FA50u;
    case 0x4203DC48u:return 0x4203FA8Fu;
    case 0x4203DC5Du:return 0x42040C56u;
    case 0x4203DC73u:return 0x4203FA8Fu;
    case 0x4203DC82u:return 0x4203FA8Fu;
    case 0x4203DC94u:return 0x4203FA8Fu;
    case 0x4203DC9Au:return 0x4203D838u;
    case 0x4203DCA8u:return 0x4203DE01u;
    case 0x4203DCAFu:return 0x4203D838u;
    case 0x4203DDC8u:return 0x4204C998u;
    case 0x4203DDE7u:return 0x4204CA19u;
    case 0x4203DDF9u:return 0x4204C91Bu;
    case 0x4203DE6Au:return 0x4203DF67u;
    case 0x4203DE93u:return 0x4203DFB9u;
    case 0x4203DFC0u:return 0x41E02A10u;
    case 0x4203DFCAu:return 0x4202A185u;
    case 0x4203DFE2u:return 0x4203DDB6u;
    case 0x4203DFF0u:return 0x4203E007u;
    case 0x4203E00Cu:return 0x4202A19Cu;
    case 0x42040C7Au:return 0x4204C914u;
    case 0x42040C84u:return 0x42025F67u;
    case 0x42040CA3u:return 0x42026FB4u;
    case 0x4204D033u:return 0x4203D838u;
    case 0x4204D045u:return 0x4203D838u;
    case 0x4204D057u:return 0x4203D838u;
    case 0x4204D069u:return 0x4203D838u;
    case 0x4204D07Bu:return 0x4203D838u;
    case 0x4204D08Du:return 0x4203D838u;
    case 0x4204D09Fu:return 0x4203D838u;
    case 0x4204D0B1u:return 0x4203D838u;
    case 0x4204D0C3u:return 0x4203D838u;
    case 0x4204D0D5u:return 0x4203D838u;
    case 0x4204D0E7u:return 0x4203D838u;
    case 0x4204D0F9u:return 0x4203D838u;
    case 0x4204D10Bu:return 0x4203D838u;
    case 0x4204D349u:return 0x4203D838u;
    case 0x4204D35Bu:return 0x4203D838u;
    case 0x4204D36Du:return 0x4203D838u;
    case 0x4204D37Fu:return 0x4203D838u;
    case 0x4204D391u:return 0x4203D838u;
    case 0x4204D429u:return 0x4204D775u;
    case 0x4204D434u:return 0x4204D775u;
    case 0x4204D43Fu:return 0x4204D775u;
    case 0x4204D44Au:return 0x4204D775u;
    case 0x4204D458u:return 0x4204D775u;
    case 0x4204D463u:return 0x4203D838u;
    case 0x4204D46Eu:return 0x4203D838u;
    case 0x4204D479u:return 0x4203D838u;
    case 0x4204D487u:return 0x4204D775u;
    case 0x4204D495u:return 0x4204D775u;
    case 0x4204D4A6u:return 0x4204D775u;
    case 0x4204D4B4u:return 0x4204D775u;
    case 0x4204D4C2u:return 0x4204D775u;
    case 0x4204D4CDu:return 0x4203D838u;
    case 0x4204D4D8u:return 0x4203D838u;
    case 0x4204D4E3u:return 0x4203D838u;
    case 0x4204D4EEu:return 0x4203D838u;
    case 0x4204D789u:return 0x4203D838u;
    case 0x4204CA52u:return 0x4203D838u;
    case 0x4204CA5Du:return 0x4204D016u;
    case 0x4204CA74u:return 0x4203D838u;
    case 0x4204CA7Fu:return 0x4204D331u;
    case 0x4204CA89u:return 0x4203D838u;
    case 0x4204CA94u:return 0x4203D838u;
    case 0x4204CAB6u:return 0x4203D838u;
    case 0x4204CAC9u:return 0x4203D838u;
    case 0x4204CAD7u:return 0x4203D838u;
    case 0x4204CAE2u:return 0x4203D838u;
    case 0x4204CAF0u:return 0x4204CBB3u;
    case 0x4204CB1Au:return 0x4203D838u;
    case 0x4204CB21u:return 0x4203D838u;
    case 0x4204CB3Eu:return 0x4203D838u;
    case 0x4204CB56u:return 0x4203D838u;
    case 0x4204CBD4u:return 0x4204D415u;
    case 0x4204CBDAu:return 0x4203D838u;
    default:unsupported("unselected composed direct CALL site");
    }
}
U indirect_length(U site){
    switch(site){
    case 0x42025F7Du:return 6u;
    case 0x42025F83u:return 2u;
    case 0x4202A194u:return 6u;
    case 0x4202A1ABu:return 6u;
    case 0x4203D84Eu:return 6u;
    case 0x4203D859u:return 6u;
    case 0x4203DC19u:return 6u;
    case 0x4203DCBBu:return 6u;
    case 0x42040C97u:return 6u;
    default:unsupported("unselected composed indirect CALL site");
    }
}
} // namespace
void call_direct(U site,U evidence,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions,const RuntimeMathErrorContextComposedSourceNativeComponents& components){
    const U expected=direct_evidence(site);
    if(evidence!=expected)unsupported("composed direct callee evidence differs from original CALL");
    const CandidateNativeDeferredWord saved_sp(cpu.reg(R::Esp));
    const U sp=saved_sp.read();const auto call=cpu.begin_call_with_captured_esp(site,5,sp);
    switch(site){
    case 0x42025FA9u:
    case 0x4203DFC0u:
        apply_runtime_math_exception_frame_41e02a10_ordinary(call,cpu,fp,conditions);return;
    case 0x42040C84u:
        handle_runtime_math_allocation_42025f67_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42025F6Du:
        get_runtime_math_allocation_handler_42025fa2_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42025FD6u:
        finish_runtime_math_handler_lookup_42025ff0_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42025FC4u:
        decode_runtime_math_handler_4202605e_ordinary(call,cpu,fp,conditions);return;
    case 0x4202726Cu:
    case 0x42027279u:
    case 0x4203D868u:
    case 0x42040CA3u:
        resolve_runtime_math_error_slot_42026fb4_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203D860u:
        map_runtime_math_error_code_42026ffd_ordinary(call,cpu,fp,conditions);return;
    case 0x42025FB4u:
    case 0x4203DFCAu:
        apply_runtime_math_indexed_enter_4202a185_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42025FF2u:
    case 0x4203E00Cu:
        apply_runtime_math_indexed_leave_4202a19c_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DC9Au:
    case 0x4203DCAFu:
    case 0x4204D033u:
    case 0x4204D045u:
    case 0x4204D057u:
    case 0x4204D069u:
    case 0x4204D07Bu:
    case 0x4204D08Du:
    case 0x4204D09Fu:
    case 0x4204D0B1u:
    case 0x4204D0C3u:
    case 0x4204D0D5u:
    case 0x4204D0E7u:
    case 0x4204D0F9u:
    case 0x4204D10Bu:
    case 0x4204D349u:
    case 0x4204D35Bu:
    case 0x4204D36Du:
    case 0x4204D37Fu:
    case 0x4204D391u:
    case 0x4204D463u:
    case 0x4204D46Eu:
    case 0x4204D479u:
    case 0x4204D4CDu:
    case 0x4204D4D8u:
    case 0x4204D4E3u:
    case 0x4204D4EEu:
    case 0x4204D789u:
    case 0x4204CA52u:
    case 0x4204CA74u:
    case 0x4204CA89u:
    case 0x4204CA94u:
    case 0x4204CAB6u:
    case 0x4204CAC9u:
    case 0x4204CAD7u:
    case 0x4204CAE2u:
    case 0x4204CB1Au:
    case 0x4204CB21u:
    case 0x4204CB3Eu:
    case 0x4204CB56u:
    case 0x4204CBDAu:
        apply_runtime_math_context_storage_release_4203d838_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42026FB4u:
        resolve_runtime_math_context_4203dc15_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DFE2u:
        apply_runtime_math_context_link_4203ddb6_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DCA8u:
        apply_runtime_math_context_fields_4203de01_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DE93u:
        apply_runtime_math_context_record_4203dfb9_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DFF0u:
        finish_runtime_math_context_record_4203e007_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DC5Du:
        allocate_runtime_math_context_42040c56_ordinary(call,cpu,fp,conditions,components);return;
    case 0x42040C7Au:
        query_runtime_math_allocation_mode_4204c914_ordinary(call,cpu,fp,conditions);return;
    case 0x4204D429u:
    case 0x4204D434u:
    case 0x4204D43Fu:
    case 0x4204D44Au:
    case 0x4204D458u:
    case 0x4204D487u:
    case 0x4204D495u:
    case 0x4204D4A6u:
    case 0x4204D4B4u:
    case 0x4204D4C2u:
        apply_runtime_math_context_range_4204d775_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4203DDE7u:
        apply_runtime_math_context_nested_cleanup_4204ca19_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4204CAF0u:
        apply_runtime_math_reference_block_cleanup_4204cbb3_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4204CA5Du:
        apply_runtime_math_context_cleanup_4204d016_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4204CA7Fu:
        apply_runtime_math_context_cleanup_4204d331_ordinary(call,cpu,fp,conditions,components);return;
    case 0x4204CBD4u:
        apply_runtime_math_context_range_cleanup_4204d415_ordinary(call,cpu,fp,conditions,components);return;
    default:break;
    }
    // Only the eight original actual direct sites can reach this
    // branch. No reconstructed child is completed as an opaque return.
    CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
    components.actual_calls.unresolved_direct_call(expected,joint.context());joint.complete();
}
void call_indirect_captured(U site,U length,U captured_sp,U target,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    const RuntimeMathErrorContextComposedSourceNativeComponents& components){
    if(length!=indirect_length(site))unsupported("composed indirect CALL length differs from original bytes");
    // The node captures ESP and its target descriptor/memory before entry.
    // This dispatcher makes no additional GP or target-memory acquisition.
    const auto call=cpu.begin_call_with_captured_esp(site,length,captured_sp);
    CandidateNativeOpaqueFpCall joint(call,cpu,fp,conditions);
    components.actual_calls.unresolved_indirect_call(target,joint.context());joint.complete();
}
} } // namespace fc::detail
