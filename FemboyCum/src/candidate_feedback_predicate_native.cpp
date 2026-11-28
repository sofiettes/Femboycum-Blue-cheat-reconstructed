#include "fc/candidate_feedback_predicate_native.hpp"
#include <array>
#ifndef FC_FEEDBACK_PREDICATE_NATIVE_TRACE
#define FC_FEEDBACK_PREDICATE_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc {
namespace {
using U=std::uint32_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using O=CandidateNativeFpOpcode;
CandidateNativeFpBytes predicate_capture(CandidateNativeAbiState& cpu,U address,U count){
    const auto b=cpu.storage().read_bytes(address,count);
    if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("feedback predicate short memory operand");
    CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);
    for(U n=0;n<count;++n)out.bytes[n]=b[n];return out;
}
void predicate_numeric(U site,O opcode,U address,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateNativeFpInstructionBackend& backend){
    CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;
    request.origin.memory_token=address;request.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;
    request.captured_operand=predicate_capture(cpu,address,4);
    auto prepared=fp.prepare_instruction(request,backend,flags);const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
    if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
        throw UnsupportedCandidateNativeAbiPath("feedback predicate FP exception delivered; native OS continuation unavailable");
}
}
void candidate_feedback_predicate_413353e0_with_abi_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateNativeFpInstructionBackend& backend){
    (void)cpu.primitive_context(parent);
    if(cpu.reg(R::Esp).read()!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("predicate entry ESP differs from issued CALL");
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353E0u,cpu,fp,flags);
    const auto input=predicate_capture(cpu,cpu.reg(R::Ecx).read()+0xF64u,4);
    std::array<std::uint8_t,16> scalar{};for(U n=0;n<4;++n)scalar[n]=input.bytes[n];
    fp.write_field({F::XmmRegister,0},0,scalar);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353E8u,cpu,fp,flags);
    const auto pointer=predicate_capture(cpu,0x4223CA04u,4);U address=0;
    for(U n=0;n<4;++n)address|=U(pointer.bytes[n])<<(n*8u);cpu.define_register(R::Eax,address);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353EDu,cpu,fp,flags);
    predicate_numeric(0x413353EDu,O::Subss,cpu.reg(R::Eax).read(),cpu,fp,flags,backend);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353F1u,cpu,fp,flags);
    const auto mask=predicate_capture(cpu,0x4205A540u,16),before=fp.read_field({F::XmmRegister,0},0,16);
    std::array<std::uint8_t,16> out{};for(U n=0;n<16;++n)out[n]=static_cast<std::uint8_t>(mask.bytes[n]&before.bytes[n]);
    fp.write_field({F::XmmRegister,0},0,out);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353F8u,cpu,fp,flags);
    predicate_numeric(0x413353F8u,O::Ucomiss,0x4205AC84u,cpu,fp,flags,backend);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x413353FFu,cpu,fp,flags);
    cpu.reg(R::Eax).write_masked(0xFFu,flags.read(0x41u)==0?1u:0u);
    FC_FEEDBACK_PREDICATE_NATIVE_TRACE(0x41335402u,cpu,fp,flags);
    cpu.return_from_closed(parent.return_eip,4);
}
}
