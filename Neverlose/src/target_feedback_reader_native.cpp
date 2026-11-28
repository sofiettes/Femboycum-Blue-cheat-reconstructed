#include "fc/target_feedback_reader_native.hpp"
#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_native_leaf.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
#include "fc/candidate_feedback_predicate_native.hpp"
#include "fc/candidate_feedback_vector_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/native_fmod_shared_native.hpp"
#include <array>
#include <bit>
#ifndef FC_READER_NATIVE_TRACE
#define FC_READER_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Virtual20,Selection,Predicate,Update,Grow,Append,Destroy,Fmod,Atan2,Collect,Release,Terminal,Header,Footer,Atexit};
class ReaderSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;TargetFeedbackReaderNativeComponents& c;TargetFeedbackReaderNativeOrigins origins;
 TargetFeedbackReaderBaselineNativeComponents* baseline;
 TargetFeedbackReaderPolicyNativeComponents* policy;
 TargetFeedbackReaderConnectedNativeComponents* connected;
 NativeFmodSharedNativeComponents* fmod_source;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("reader short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
 void store(U a,U value,U n,bool stack){std::array<std::uint8_t,4> bytes{};for(U i=0;i<n;++i)bytes[i]=static_cast<std::uint8_t>(value>>(i*8));if(stack)cpu.write_stack_bytes(a,{bytes.data(),n});else cpu.storage().write_bytes(a,{bytes.data(),n});}
 void arithmetic(U a,U b,U result,bool addition,U width=32,U borrow=0,U written=All){const U mask=width==32?0xFFFFFFFFu:((U(1)<<width)-1),sign=U(1)<<(width-1);a&=mask;b&=mask;result&=mask;const bool carry=addition?W(a)+b>mask:W(a)<W(b)+borrow;const bool overflow=addition?((~(a^b)&(a^result)&sign)!=0):(((a^b)&(a^result)&sign)!=0);const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|((a^b^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({written,value&written,0});}
 void compare(U a,U b,U width){arithmetic(a,b,a-b,false,width);}
 void logical(U value,U width=32){value&=width==32?0xFFFFFFFFu:((U(1)<<width)-1);const U sign=U(1)<<(width-1);flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});}
 void add(R r,U right){const U left=g(r),result=left+right;set(r,result);arithmetic(left,right,result,true);}
 void sub(R r,U right){const U left=g(r),result=left-right;set(r,result);arithmetic(left,right,result,false);}
 void change_one(R r,bool addition){const U left=g(r),result=addition?left+1:left-1;set(r,result);arithmetic(left,1,result,addition,32,0,All&~CF);}
 void shift(R r,U count,bool arithmetic_right){const U before=g(r);const U result=arithmetic_right?std::bit_cast<U>(std::bit_cast<std::int32_t>(before)>>count):before<<count;set(r,result);const U carry=(before>>(arithmetic_right?count-1:32-count))&1;const U bits=carry|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&0xFFu)%2==0)?PF:0);flags.apply({CF|PF|ZF|SF,bits,AF|OF});}
 void rotate(R r,U count,bool left){count&=31;if(!count)return;const U value=g(r),result=left?std::rotl(value,static_cast<int>(count)):std::rotr(value,static_cast<int>(count));set(r,result);flags.apply({CF,left?(result&1u):((result>>31)&1u),OF});}
 bool equal(){return flags.read(ZF)!=0;}bool above(){return flags.read(CF|ZF)==0;}bool below(){return flags.read(CF)!=0;}bool below_equal(){return flags.read(CF|ZF)!=0;}bool sign(){return flags.read(SF)!=0;}bool greater(){const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}bool greater_equal(){const U f=flags.read(SF|OF);return bool(f&SF)==bool(f&OF);}bool less_equal(){const U f=flags.read(ZF|SF|OF);return bool(f&ZF)||bool(f&SF)!=bool(f&OF);}
 static Key xmm(U index){return {Field::XmmRegister,static_cast<std::uint8_t>(index)};}
 static void aligned(U address){if(address&15u)unsupported("reader legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("reader short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);std::array<std::uint8_t,16> result{};for(U lane=0;lane<4;++lane){const auto& in=lane<2?left:right;const U selected=(control>>(lane*2))&3u;for(U b=0;b<4;++b)result[lane*4+b]=in.bytes[selected*4+b];}fp.write_field(xmm(destination),0,result);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedMemory){request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}
  if(opcode==Op::Fstp32){constexpr std::array<U,10> sites{0x413FEE48,0x413FEF77,0x413FF043,0x413FF1E2,0x413FF29F,0x413FF3B3,0x413FF431,0x413FF4FC,0x413FF5D4,0x413FF691};for(U n=0;n<sites.size();++n)if(site==sites[n])request.origin=origins.result_stores[n];request.origin.evidence_instruction=site;request.origin.memory_token=token;}
  auto prepared=fp.prepare_instruction(request,c.backend,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("reader FP exception delivered; native OS continuation unavailable");}
 void invoke(Algorithm algorithm,U site,U table=0,U target=0){const auto child=cpu.begin_call(site,algorithm==Algorithm::Virtual20?3u:5u);
 if(algorithm==Algorithm::Collect&&baseline){TargetFeedbackCollectionBaselineNativeComponents source{baseline->compact.collection,baseline->compact.growth};if(fmod_source)collect_target_feedback_414c3840_with_abi_ordinary(child,cpu,fp,flags,source,*fmod_source);else collect_target_feedback_414c3840_with_abi_ordinary(child,cpu,fp,flags,source);return;}
 if(algorithm==Algorithm::Grow&&baseline){insert_candidate_entry_pointer_with_abi_ordinary(child,cpu,fp,flags,baseline->compact.growth);return;}
 if(algorithm==Algorithm::Predicate&&baseline){candidate_feedback_predicate_413353e0_with_abi_ordinary(child,cpu,fp,flags,c.backend);return;}
 if(algorithm==Algorithm::Append&&baseline){append_candidate_entry_pointer_with_abi_ordinary(child,cpu,fp,flags,baseline->compact.growth);return;}
 if(algorithm==Algorithm::Destroy&&baseline){destroy_candidate_entry_pointer_vector_with_abi_ordinary(child,cpu,fp,flags,baseline->compact.growth);return;}
 if(algorithm==Algorithm::Selection&&connected){if(fmod_source)select_feedback_heading_41348a60_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->selection,*fmod_source,connected->selection_origins);else select_feedback_heading_41348a60_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->selection,connected->selection_origins);return;}
 if(algorithm==Algorithm::Update&&connected){if(fmod_source)update_target_feedback_413fd8f0_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->update,*fmod_source,connected->update_origins);else update_target_feedback_413fd8f0_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->update,connected->update_origins);return;}
 if(algorithm==Algorithm::Selection&&policy){select_feedback_heading_41348a60_with_abi_baseline_ordinary(child,cpu,fp,flags,policy->selection,policy->selection_origins);return;}
 if(algorithm==Algorithm::Update&&policy){update_target_feedback_413fd8f0_with_abi_baseline_ordinary(child,cpu,fp,flags,policy->update,policy->update_origins);return;}
 if(algorithm==Algorithm::Fmod&&fmod_source){evaluate_native_fmod_42031040_with_abi_ordinary(child,cpu,fp,flags,*fmod_source);return;}
 CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);CandidateNativePrimitiveEntry entry(child,cpu);const auto& before=joint.context().entry_fp;auto& allocations=baseline?baseline->compact.allocation:c.compact_effects;switch(algorithm){
 case Algorithm::Virtual20:c.query_effects.virtual20_from_target(entry,before,table,target);break;
 case Algorithm::Selection:c.effects.selection_41348a60(entry,before);break;
 case Algorithm::Predicate:c.effects.predicate_413353e0(entry,before);break;
 case Algorithm::Update:c.effects.update_413fd8f0(entry,before);break;
 case Algorithm::Grow:c.effects.grow_insert_412f0f50(entry,before);break;
 case Algorithm::Append:c.effects.append_41335240(entry,before);break;
 case Algorithm::Destroy:c.effects.destroy_412a25c0(entry,before);break;
 case Algorithm::Fmod:c.effects.runtime_fmod_42031040(entry,before);break;
 case Algorithm::Atan2:c.effects.runtime_atan2_4202f7d0(entry,before);break;
 case Algorithm::Collect:c.compact_effects.collect_414c3840(entry,before);break;
 case Algorithm::Release:allocations.release_41da7be5(entry,before);break;
 case Algorithm::Terminal:allocations.terminal_42028cef(entry,before);unsupported("reader terminal allocation algorithm returned");
 case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
 case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
 case Algorithm::Atexit:c.property_effects.register_atexit_41da7e9b(entry,before);break;
 }joint.complete();}
 void gate(U site){const auto child=cpu.begin_call(site,5);candidate_feedback_gate_41b71c70_with_abi_ordinary(child,cpu,fp,flags,c.data,c.crt,c.property_effects);}
 void compact(U site){const auto child=cpu.begin_call(site,5);if(baseline){if(fmod_source)read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,baseline->compact,*fmod_source);else read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,baseline->compact);}else read_target_feedback_compact_413fe770_with_abi_ordinary(child,cpu,fp,flags,c.compact_effects);}
 void context(U site){const auto child=cpu.begin_call(site,5);flags.apply({0,0,All});candidate_context_with_abi_ordinary(child,cpu);}
 void classify(U site){const auto child=cpu.begin_call(site,5);candidate_context_float_classification_with_abi_ordinary(child,cpu,flags);}
 void entity(U site){const auto child=cpu.begin_call(site,5);query_candidate_entity_handle_with_shared_fp_baseline_ordinary(child,cpu,fp,flags,c.common,c.entity_effects,c.operands);}
 void property(U site){const auto child=cpu.begin_call(site,5);lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);}
public:
 ReaderSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderNativeComponents& components,TargetFeedbackReaderNativeOrigins origins,TargetFeedbackReaderBaselineNativeComponents* source_baseline,TargetFeedbackReaderPolicyNativeComponents* source_policy,TargetFeedbackReaderConnectedNativeComponents* source_connected,NativeFmodSharedNativeComponents* source_fmod):parent(call),cpu(cpu),fp(fp),flags(flags),c(components),origins(origins),baseline(source_baseline),policy(source_policy),connected(source_connected),fmod_source(source_fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("reader entry ESP differs from issued CALL");}
 void run(){goto L413FE970;
L413FE970: FC_READER_NATIVE_TRACE(0x413FE970u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413FE971;
L413FE971: FC_READER_NATIVE_TRACE(0x413FE971u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L413FE973;
L413FE973: FC_READER_NATIVE_TRACE(0x413FE973u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FE974;
L413FE974: FC_READER_NATIVE_TRACE(0x413FE974u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FE975;
L413FE975: FC_READER_NATIVE_TRACE(0x413FE975u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413FE976;
L413FE976: FC_READER_NATIVE_TRACE(0x413FE976u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=(g(R::Esp))&(0xFFFFFFF0u);set(R::Esp,result);logical(result,32);}
 goto L413FE979;
L413FE979: FC_READER_NATIVE_TRACE(0x413FE979u,cpu,fp,flags); /* sub esp, 0x220 */ {const U left=g(R::Esp),right=0x220u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FE97F;
L413FE97F: FC_READER_NATIVE_TRACE(0x413FE97Fu,cpu,fp,flags); /* mov esi, esp */ cpu.reg(R::Esi)=cpu.reg(R::Esp);
 goto L413FE981;
L413FE981: FC_READER_NATIVE_TRACE(0x413FE981u,cpu,fp,flags); /* mov dword ptr [esi + 0x208], ebp */ store((g(R::Esi)+0x208u),g(R::Ebp),4u,true);
 goto L413FE987;
L413FE987: FC_READER_NATIVE_TRACE(0x413FE987u,cpu,fp,flags); /* mov edi, ecx */ cpu.reg(R::Edi)=cpu.reg(R::Ecx);
 goto L413FE989;
L413FE989: FC_READER_NATIVE_TRACE(0x413FE989u,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 0x14] */ set(R::Ebx,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FE98C;
L413FE98C: FC_READER_NATIVE_TRACE(0x413FE98Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x20c], esp */ store((g(R::Esi)+0x20Cu),g(R::Esp),4u,true);
 goto L413FE992;
L413FE992: FC_READER_NATIVE_TRACE(0x413FE992u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 0xffffffff */ store((g(R::Esi)+0x218u),0xFFFFFFFFu,4u,true);
 goto L413FE99C;
L413FE99C: FC_READER_NATIVE_TRACE(0x413FE99Cu,cpu,fp,flags); /* lea eax, [esi + 0x210] */ set(R::Eax,(g(R::Esi)+0x210u));
 goto L413FE9A2;
L413FE9A2: FC_READER_NATIVE_TRACE(0x413FE9A2u,cpu,fp,flags); /* mov dword ptr [esi + 0x214], 0x413f69a0 */ store((g(R::Esi)+0x214u),0x413F69A0u,4u,true);
 goto L413FE9AC;
L413FE9AC: FC_READER_NATIVE_TRACE(0x413FE9ACu,cpu,fp,flags); /* mov ecx, dword ptr fs:[0] */ set(R::Ecx,cpu.exception_chain_head());
 goto L413FE9B3;
L413FE9B3: FC_READER_NATIVE_TRACE(0x413FE9B3u,cpu,fp,flags); /* mov dword ptr [esi + 0x210], ecx */ store((g(R::Esi)+0x210u),g(R::Ecx),4u,true);
 goto L413FE9B9;
L413FE9B9: FC_READER_NATIVE_TRACE(0x413FE9B9u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L413FE9BF;
L413FE9BF: FC_READER_NATIVE_TRACE(0x413FE9BFu,cpu,fp,flags); /* mov dword ptr [ebx], 0 */ store((g(R::Ebx)),0x0u,4u,false);
 goto L413FE9C5;
L413FE9C5: FC_READER_NATIVE_TRACE(0x413FE9C5u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L413FE9CB;
L413FE9CB: FC_READER_NATIVE_TRACE(0x413FE9CBu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L413FE9D1;
L413FE9D1: FC_READER_NATIVE_TRACE(0x413FE9D1u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE9D7;
L413FE9D7: FC_READER_NATIVE_TRACE(0x413FE9D7u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE9DD;
L413FE9DD: FC_READER_NATIVE_TRACE(0x413FE9DDu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE9E3;
L413FE9E3: FC_READER_NATIVE_TRACE(0x413FE9E3u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FE9E6;
L413FE9E6: FC_READER_NATIVE_TRACE(0x413FE9E6u,cpu,fp,flags); /* mov eax, 0x906ac006 */ set(R::Eax,0x906AC006u);
 goto L413FE9EB;
L413FE9EB: FC_READER_NATIVE_TRACE(0x413FE9EBu,cpu,fp,flags); /* ror edx, 0x20 */ rotate(R::Edx,0x20u,false);
 goto L413FE9EE;
L413FE9EE: FC_READER_NATIVE_TRACE(0x413FE9EEu,cpu,fp,flags); /* add eax, 0x32a33bb1 */ {const U left=g(R::Eax),right=0x32A33BB1u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE9F3;
L413FE9F3: FC_READER_NATIVE_TRACE(0x413FE9F3u,cpu,fp,flags); /* ror eax, 0x15 */ rotate(R::Eax,0x15u,false);
 goto L413FE9F6;
L413FE9F6: FC_READER_NATIVE_TRACE(0x413FE9F6u,cpu,fp,flags); /* ror eax, 0x14 */ rotate(R::Eax,0x14u,false);
 goto L413FE9F9;
L413FE9F9: FC_READER_NATIVE_TRACE(0x413FE9F9u,cpu,fp,flags); /* add eax, 0x63ef47bf */ {const U left=g(R::Eax),right=0x63EF47BFu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FE9FE;
L413FE9FE: FC_READER_NATIVE_TRACE(0x413FE9FEu,cpu,fp,flags); /* rol eax, 0xc */ rotate(R::Eax,0xCu,true);
 goto L413FEA01;
L413FEA01: FC_READER_NATIVE_TRACE(0x413FEA01u,cpu,fp,flags); /* xor eax, 0xcebc3dd */ {const U result=(g(R::Eax))^(0xCEBC3DDu);set(R::Eax,result);logical(result,32);}
 goto L413FEA06;
L413FEA06: FC_READER_NATIVE_TRACE(0x413FEA06u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA07;
L413FEA07: FC_READER_NATIVE_TRACE(0x413FEA07u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA08;
L413FEA08: FC_READER_NATIVE_TRACE(0x413FEA08u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA09;
L413FEA09: FC_READER_NATIVE_TRACE(0x413FEA09u,cpu,fp,flags); /* mov dword ptr [esi + 0xb0], eax */ store((g(R::Esi)+0xB0u),g(R::Eax),4u,true);
 goto L413FEA0F;
L413FEA0F: FC_READER_NATIVE_TRACE(0x413FEA0Fu,cpu,fp,flags); /* cmp dword ptr [esi + 0xb0], ecx */ {const U left=load((g(R::Esi)+0xB0u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L413FEA15;
L413FEA15: FC_READER_NATIVE_TRACE(0x413FEA15u,cpu,fp,flags); /* je 0x413fea3b */ if(!(equal()))unsupported("reader opaque alternative at413FEA15");goto L413FEA3B;
L413FEA3B: FC_READER_NATIVE_TRACE(0x413FEA3Bu,cpu,fp,flags); /* mov eax, 0x62bb6fbc */ set(R::Eax,c.operands.instruction_operand_word(0x413FEA3Cu));
 goto L413FEA40;
L413FEA40: FC_READER_NATIVE_TRACE(0x413FEA40u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA41;
L413FEA41: FC_READER_NATIVE_TRACE(0x413FEA41u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA42;
L413FEA42: FC_READER_NATIVE_TRACE(0x413FEA42u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA43;
L413FEA43: FC_READER_NATIVE_TRACE(0x413FEA43u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA44;
L413FEA44: FC_READER_NATIVE_TRACE(0x413FEA44u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA45;
L413FEA45: FC_READER_NATIVE_TRACE(0x413FEA45u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA46;
L413FEA46: FC_READER_NATIVE_TRACE(0x413FEA46u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA47;
L413FEA47: FC_READER_NATIVE_TRACE(0x413FEA47u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA48;
L413FEA48: FC_READER_NATIVE_TRACE(0x413FEA48u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA49;
L413FEA49: FC_READER_NATIVE_TRACE(0x413FEA49u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4A;
L413FEA4A: FC_READER_NATIVE_TRACE(0x413FEA4Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4B;
L413FEA4B: FC_READER_NATIVE_TRACE(0x413FEA4Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4C;
L413FEA4C: FC_READER_NATIVE_TRACE(0x413FEA4Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4D;
L413FEA4D: FC_READER_NATIVE_TRACE(0x413FEA4Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4E;
L413FEA4E: FC_READER_NATIVE_TRACE(0x413FEA4Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA4F;
L413FEA4F: FC_READER_NATIVE_TRACE(0x413FEA4Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA50;
L413FEA50: FC_READER_NATIVE_TRACE(0x413FEA50u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA51;
L413FEA51: FC_READER_NATIVE_TRACE(0x413FEA51u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA52;
L413FEA52: FC_READER_NATIVE_TRACE(0x413FEA52u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA53;
L413FEA53: FC_READER_NATIVE_TRACE(0x413FEA53u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA54;
L413FEA54: FC_READER_NATIVE_TRACE(0x413FEA54u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA55;
L413FEA55: FC_READER_NATIVE_TRACE(0x413FEA55u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA56;
L413FEA56: FC_READER_NATIVE_TRACE(0x413FEA56u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA57;
L413FEA57: FC_READER_NATIVE_TRACE(0x413FEA57u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA58;
L413FEA58: FC_READER_NATIVE_TRACE(0x413FEA58u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA59;
L413FEA59: FC_READER_NATIVE_TRACE(0x413FEA59u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA5A;
L413FEA5A: FC_READER_NATIVE_TRACE(0x413FEA5Au,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA5B;
L413FEA5B: FC_READER_NATIVE_TRACE(0x413FEA5Bu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA5C;
L413FEA5C: FC_READER_NATIVE_TRACE(0x413FEA5Cu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA5D;
L413FEA5D: FC_READER_NATIVE_TRACE(0x413FEA5Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L413FEA5E;
L413FEA5E: FC_READER_NATIVE_TRACE(0x413FEA5Eu,cpu,fp,flags); /* mov dword ptr [esi + 0xb0], eax */ store((g(R::Esi)+0xB0u),g(R::Eax),4u,true);
 goto L413FEA64;
L413FEA64: FC_READER_NATIVE_TRACE(0x413FEA64u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0xb0] */ set(R::Ecx,load((g(R::Esi)+0xB0u),4u,true));
 goto L413FEA6A;
L413FEA6A: FC_READER_NATIVE_TRACE(0x413FEA6Au,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L413FEA6C;
L413FEA6C: FC_READER_NATIVE_TRACE(0x413FEA6Cu,cpu,fp,flags); /* lea edx, [esi + 0xb0] */ set(R::Edx,(g(R::Esi)+0xB0u));
 goto L413FEA72;
L413FEA72: FC_READER_NATIVE_TRACE(0x413FEA72u,cpu,fp,flags); /* mov dword ptr [esp + 4], edx */ store((g(R::Esp)+0x4u),g(R::Edx),4u,true);
 goto L413FEA76;
L413FEA76: FC_READER_NATIVE_TRACE(0x413FEA76u,cpu,fp,flags); /* mov edx, dword ptr [ebp + 0xc] */ set(R::Edx,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FEA79;
L413FEA79: FC_READER_NATIVE_TRACE(0x413FEA79u,cpu,fp,flags); /* mov dword ptr [esp], edx */ store((g(R::Esp)),g(R::Edx),4u,true);
 goto L413FEA7C;
L413FEA7C: FC_READER_NATIVE_TRACE(0x413FEA7Cu,cpu,fp,flags); /* call dword ptr [eax + 0x20] */ {const U table=g(R::Eax),target=load(table+0x20,4,false);invoke(Algorithm::Virtual20,0x413FEA7Cu,table,target);}
 goto L413FEA7F;
L413FEA7F: FC_READER_NATIVE_TRACE(0x413FEA7Fu,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FEA82;
L413FEA82: FC_READER_NATIVE_TRACE(0x413FEA82u,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FEA84;
L413FEA84: FC_READER_NATIVE_TRACE(0x413FEA84u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FEA86;
L413FEA86: FC_READER_NATIVE_TRACE(0x413FEA86u,cpu,fp,flags); /* je 0x413fea95 */ if(equal())goto L413FEA95;goto L413FEA88;
L413FEA88: FC_READER_NATIVE_TRACE(0x413FEA88u,cpu,fp,flags); /* cmp byte ptr [esi + 0x1ec], 0 */ {const U left=load((g(R::Esi)+0x1ECu),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FEA8F;
L413FEA8F: FC_READER_NATIVE_TRACE(0x413FEA8Fu,cpu,fp,flags); /* jne 0x413ffb6d */ if(!equal())goto L413FFB6D;goto L413FEA95;
L413FEA95: FC_READER_NATIVE_TRACE(0x413FEA95u,cpu,fp,flags); /* test byte ptr [edi + 0xb0], 0x40 */ {const U left=load((g(R::Edi)+0xB0u),1u,false),right=0x40u;logical(left&right,8);}
 goto L413FEA9C;
L413FEA9C: FC_READER_NATIVE_TRACE(0x413FEA9Cu,cpu,fp,flags); /* je 0x413feac7 */ if(equal())goto L413FEAC7;goto L413FEA9E;
L413FEA9E: FC_READER_NATIVE_TRACE(0x413FEA9Eu,cpu,fp,flags); /* mov eax, dword ptr [0x424f639c] */ set(R::Eax,load((0x424F639Cu),4u,false));
 goto L413FEAA3;
L413FEAA3: FC_READER_NATIVE_TRACE(0x413FEAA3u,cpu,fp,flags); /* cmp byte ptr [eax + 0x5ee], 1 */ {const U left=load((g(R::Eax)+0x5EEu),1u,false),right=0x1u;compare(left,right,8);}
 goto L413FEAAA;
L413FEAAA: FC_READER_NATIVE_TRACE(0x413FEAAAu,cpu,fp,flags); /* mov ecx, 0x5ed */ set(R::Ecx,0x5EDu);
 goto L413FEAAF;
L413FEAAF: FC_READER_NATIVE_TRACE(0x413FEAAFu,cpu,fp,flags); /* sbb ecx, 0 */ {const U borrow=flags.read(CF)?1u:0u,left=g(R::Ecx),right=0x0u,result=left-right-borrow;set(R::Ecx,result);arithmetic(left,right,result,false,32,borrow);}
 goto L413FEAB2;
L413FEAB2: FC_READER_NATIVE_TRACE(0x413FEAB2u,cpu,fp,flags); /* cmp byte ptr [eax + ecx], 0 */ {const U left=load((g(R::Eax)+g(R::Ecx)),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FEAB6;
L413FEAB6: FC_READER_NATIVE_TRACE(0x413FEAB6u,cpu,fp,flags); /* je 0x413feac7 */ if(equal())goto L413FEAC7;goto L413FEAB8;
L413FEAB8: FC_READER_NATIVE_TRACE(0x413FEAB8u,cpu,fp,flags); /* call 0x41b71c70 */ gate(0x413FEAB8u);
 goto L413FEABD;
L413FEABD: FC_READER_NATIVE_TRACE(0x413FEABDu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FEABF;
L413FEABF: FC_READER_NATIVE_TRACE(0x413FEABFu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FEAC1;
L413FEAC1: FC_READER_NATIVE_TRACE(0x413FEAC1u,cpu,fp,flags); /* je 0x413fecac */ if(equal())goto L413FECAC;goto L413FEAC7;
L413FEAC7: FC_READER_NATIVE_TRACE(0x413FEAC7u,cpu,fp,flags); /* mov dword ptr [edi + 0x50], 0 */ store((g(R::Edi)+0x50u),0x0u,4u,false);
 goto L413FEACE;
L413FEACE: FC_READER_NATIVE_TRACE(0x413FEACEu,cpu,fp,flags); /* mov dword ptr [edi + 0x54], 0 */ store((g(R::Edi)+0x54u),0x0u,4u,false);
 goto L413FEAD5;
L413FEAD5: FC_READER_NATIVE_TRACE(0x413FEAD5u,cpu,fp,flags); /* mov eax, dword ptr [0x424f639c] */ set(R::Eax,load((0x424F639Cu),4u,false));
 goto L413FEADA;
L413FEADA: FC_READER_NATIVE_TRACE(0x413FEADAu,cpu,fp,flags); /* cmp byte ptr [eax + 0x8be], 1 */ {const U left=load((g(R::Eax)+0x8BEu),1u,false),right=0x1u;compare(left,right,8);}
 goto L413FEAE1;
L413FEAE1: FC_READER_NATIVE_TRACE(0x413FEAE1u,cpu,fp,flags); /* mov ecx, 0x8bd */ set(R::Ecx,0x8BDu);
 goto L413FEAE6;
L413FEAE6: FC_READER_NATIVE_TRACE(0x413FEAE6u,cpu,fp,flags); /* sbb ecx, 0 */ {const U borrow=flags.read(CF)?1u:0u,left=g(R::Ecx),right=0x0u,result=left-right-borrow;set(R::Ecx,result);arithmetic(left,right,result,false,32,borrow);}
 goto L413FEAE9;
L413FEAE9: FC_READER_NATIVE_TRACE(0x413FEAE9u,cpu,fp,flags); /* cmp byte ptr [eax + ecx], 0 */ {const U left=load((g(R::Eax)+g(R::Ecx)),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FEAED;
L413FEAED: FC_READER_NATIVE_TRACE(0x413FEAEDu,cpu,fp,flags); /* je 0x413feb27 */ if(equal())goto L413FEB27;goto L413FEAEF;
L413FEAEF: FC_READER_NATIVE_TRACE(0x413FEAEFu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c98] */ set(R::Eax,load((0x424B1C98u),4u,false));
 goto L413FEAF4;
L413FEAF4: FC_READER_NATIVE_TRACE(0x413FEAF4u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FEAF7;
L413FEAF7: FC_READER_NATIVE_TRACE(0x413FEAF7u,cpu,fp,flags); /* cmp dword ptr [eax + 0x1144], ecx */ {const U left=load((g(R::Eax)+0x1144u),4u,false),right=g(R::Ecx);compare(left,right,32);}
 goto L413FEAFD;
L413FEAFD: FC_READER_NATIVE_TRACE(0x413FEAFDu,cpu,fp,flags); /* jne 0x413feb27 */ if(!equal())goto L413FEB27;goto L413FEAFF;
L413FEAFF: FC_READER_NATIVE_TRACE(0x413FEAFFu,cpu,fp,flags); /* movss xmm0, dword ptr [edi + 0x74] */ xmm_load((g(R::Edi)+0x74u),0,4u,false,false);
 goto L413FEB04;
L413FEB04: FC_READER_NATIVE_TRACE(0x413FEB04u,cpu,fp,flags); /* movss xmm1, dword ptr [edi + 0x78] */ xmm_load((g(R::Edi)+0x78u),1,4u,false,false);
 goto L413FEB09;
L413FEB09: FC_READER_NATIVE_TRACE(0x413FEB09u,cpu,fp,flags); /* movss dword ptr [esp + 8], xmm1 */ xmm_store((g(R::Esp)+0x8u),1,4u,true,false);
 goto L413FEB0F;
L413FEB0F: FC_READER_NATIVE_TRACE(0x413FEB0Fu,cpu,fp,flags); /* movss dword ptr [esp + 4], xmm0 */ xmm_store((g(R::Esp)+0x4u),0,4u,true,false);
 goto L413FEB15;
L413FEB15: FC_READER_NATIVE_TRACE(0x413FEB15u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L413FEB18;
L413FEB18: FC_READER_NATIVE_TRACE(0x413FEB18u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEB1B;
L413FEB1B: FC_READER_NATIVE_TRACE(0x413FEB1Bu,cpu,fp,flags); /* call 0x41348a60 */ invoke(Algorithm::Selection,0x413FEB1Bu);
 goto L413FEB20;
L413FEB20: FC_READER_NATIVE_TRACE(0x413FEB20u,cpu,fp,flags); /* mov edx, eax */ cpu.reg(R::Edx)=cpu.reg(R::Eax);
 goto L413FEB22;
L413FEB22: FC_READER_NATIVE_TRACE(0x413FEB22u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FEB27: FC_READER_NATIVE_TRACE(0x413FEB27u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0xc] */ set(R::Eax,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FEB2A;
L413FEB2A: FC_READER_NATIVE_TRACE(0x413FEB2Au,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEB2D;
L413FEB2D: FC_READER_NATIVE_TRACE(0x413FEB2Du,cpu,fp,flags); /* call 0x41343b20 */ context(0x413FEB2Du);
 goto L413FEB32;
L413FEB32: FC_READER_NATIVE_TRACE(0x413FEB32u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413FEB34;
L413FEB34: FC_READER_NATIVE_TRACE(0x413FEB34u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L413FEB37;
L413FEB37: FC_READER_NATIVE_TRACE(0x413FEB37u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FEB39;
L413FEB39: FC_READER_NATIVE_TRACE(0x413FEB39u,cpu,fp,flags); /* je 0x413feb77 */ if(equal())goto L413FEB77;goto L413FEB3B;
L413FEB3B: FC_READER_NATIVE_TRACE(0x413FEB3Bu,cpu,fp,flags); /* cmp byte ptr [edi + 0xa5], 0 */ {const U left=load((g(R::Edi)+0xA5u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FEB42;
L413FEB42: FC_READER_NATIVE_TRACE(0x413FEB42u,cpu,fp,flags); /* jne 0x413feb77 */ if(!equal())goto L413FEB77;goto L413FEB44;
L413FEB44: FC_READER_NATIVE_TRACE(0x413FEB44u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L413FEB47;
L413FEB47: FC_READER_NATIVE_TRACE(0x413FEB47u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEB4A;
L413FEB4A: FC_READER_NATIVE_TRACE(0x413FEB4Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FEB4D;
L413FEB4D: FC_READER_NATIVE_TRACE(0x413FEB4Du,cpu,fp,flags); /* call 0x413353e0 */ invoke(Algorithm::Predicate,0x413FEB4Du);
 goto L413FEB52;
L413FEB52: FC_READER_NATIVE_TRACE(0x413FEB52u,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FEB55;
L413FEB55: FC_READER_NATIVE_TRACE(0x413FEB55u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L413FEB57;
L413FEB57: FC_READER_NATIVE_TRACE(0x413FEB57u,cpu,fp,flags); /* je 0x413feb75 */ if(equal())goto L413FEB75;goto L413FEB59;
L413FEB59: FC_READER_NATIVE_TRACE(0x413FEB59u,cpu,fp,flags); /* mov cl, 1 */ cpu.reg(R::Ecx).write_masked(0xFFu,0x1u);
 goto L413FEB5B;
L413FEB5B: FC_READER_NATIVE_TRACE(0x413FEB5Bu,cpu,fp,flags); /* test byte ptr [edi + 0xb0], 4 */ {const U left=load((g(R::Edi)+0xB0u),1u,false),right=0x4u;logical(left&right,8);}
 goto L413FEB62;
L413FEB62: FC_READER_NATIVE_TRACE(0x413FEB62u,cpu,fp,flags); /* je 0x413feb77 */ if(equal())goto L413FEB77;goto L413FEB64;
L413FEB64: FC_READER_NATIVE_TRACE(0x413FEB64u,cpu,fp,flags); /* mov dword ptr [ebx], 1 */ store((g(R::Ebx)),0x1u,4u,false);
 goto L413FEB6A;
L413FEB6A: FC_READER_NATIVE_TRACE(0x413FEB6Au,cpu,fp,flags); /* mov edx, dword ptr [edi + 0x90] */ set(R::Edx,load((g(R::Edi)+0x90u),4u,false));
 goto L413FEB70;
L413FEB70: FC_READER_NATIVE_TRACE(0x413FEB70u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FEB75: FC_READER_NATIVE_TRACE(0x413FEB75u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413FEB77;
L413FEB77: FC_READER_NATIVE_TRACE(0x413FEB77u,cpu,fp,flags); /* mov eax, dword ptr [0x424afd68] */ set(R::Eax,load((0x424AFD68u),4u,false));
 goto L413FEB7C;
L413FEB7C: FC_READER_NATIVE_TRACE(0x413FEB7Cu,cpu,fp,flags); /* mov ebx, dword ptr [eax] */ set(R::Ebx,load((g(R::Eax)),4u,false));
 goto L413FEB7E;
L413FEB7E: FC_READER_NATIVE_TRACE(0x413FEB7Eu,cpu,fp,flags); /* test ebx, ebx */ {const U left=g(R::Ebx),right=g(R::Ebx);logical(left&right,32);}
 goto L413FEB80;
L413FEB80: FC_READER_NATIVE_TRACE(0x413FEB80u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ecx */ store((g(R::Esi)+0x60u),g(R::Ecx),4u,true);
 goto L413FEB83;
L413FEB83: FC_READER_NATIVE_TRACE(0x413FEB83u,cpu,fp,flags); /* je 0x413feba7 */ if(equal())goto L413FEBA7;goto L413FEB85;
L413FEB85: FC_READER_NATIVE_TRACE(0x413FEB85u,cpu,fp,flags); /* cmp ebx, 0x3ffff */ {const U left=g(R::Ebx),right=0x3FFFFu;compare(left,right,32);}
 goto L413FEB8B;
L413FEB8B: FC_READER_NATIVE_TRACE(0x413FEB8Bu,cpu,fp,flags); /* ja 0x413feba7 */ if(!(above()))unsupported("reader opaque alternative at413FEB8B");goto L413FEBA7;
L413FEBA7: FC_READER_NATIVE_TRACE(0x413FEBA7u,cpu,fp,flags); /* mov eax, dword ptr [0x424fd7a8] */ set(R::Eax,load((0x424FD7A8u),4u,false));
 goto L413FEBAC;
L413FEBAC: FC_READER_NATIVE_TRACE(0x413FEBACu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L413FEBB2;
L413FEBB2: FC_READER_NATIVE_TRACE(0x413FEBB2u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413FEBB2u));
 goto L413FEBB9;
L413FEBB9: FC_READER_NATIVE_TRACE(0x413FEBB9u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L413FEBBC;
L413FEBBC: FC_READER_NATIVE_TRACE(0x413FEBBCu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L413FEBC2;
L413FEBC2: FC_READER_NATIVE_TRACE(0x413FEBC2u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], edi */ store((g(R::Esi)+0x10u),g(R::Edi),4u,true);
 goto L413FEBC5;
L413FEBC5: FC_READER_NATIVE_TRACE(0x413FEBC5u,cpu,fp,flags); /* jg 0x413ffb85 */ if(greater())goto L413FFB85;goto L413FEBCB;
L413FEBCB: FC_READER_NATIVE_TRACE(0x413FEBCBu,cpu,fp,flags); /* add ebx, dword ptr [0x424b0020] */ {const U left=g(R::Ebx),right=load((0x424B0020u),4u,false),result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32);}
 goto L413FEBD1;
L413FEBD1: FC_READER_NATIVE_TRACE(0x413FEBD1u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 0xffffffff */ store((g(R::Esi)+0x218u),0xFFFFFFFFu,4u,true);
 goto L413FEBDB;
L413FEBDB: FC_READER_NATIVE_TRACE(0x413FEBDBu,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L413FEBDD;
L413FEBDD: FC_READER_NATIVE_TRACE(0x413FEBDDu,cpu,fp,flags); /* call 0x413130e0 */ entity(0x413FEBDDu);
 goto L413FEBE2;
L413FEBE2: FC_READER_NATIVE_TRACE(0x413FEBE2u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FEBE4;
L413FEBE4: FC_READER_NATIVE_TRACE(0x413FEBE4u,cpu,fp,flags); /* je 0x413feca5 */ if(equal())goto L413FECA5;goto L413FEBEA;
L413FEBEA: FC_READER_NATIVE_TRACE(0x413FEBEAu,cpu,fp,flags); /* test byte ptr [edi + 0xb0], 1 */ {const U left=load((g(R::Edi)+0xB0u),1u,false),right=0x1u;logical(left&right,8);}
 goto L413FEBF1;
L413FEBF1: FC_READER_NATIVE_TRACE(0x413FEBF1u,cpu,fp,flags); /* jne 0x413ff0df */ if(!equal())goto L413FF0DF;goto L413FEBF7;
L413FEBF7: FC_READER_NATIVE_TRACE(0x413FEBF7u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0x10] */ set(R::Ecx,load((g(R::Ebp)+0x10u),4u,true));
 goto L413FEBFA;
L413FEBFA: FC_READER_NATIVE_TRACE(0x413FEBFAu,cpu,fp,flags); /* mov dword ptr [esp + 8], ecx */ store((g(R::Esp)+0x8u),g(R::Ecx),4u,true);
 goto L413FEBFE;
L413FEBFE: FC_READER_NATIVE_TRACE(0x413FEBFEu,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L413FEC02;
L413FEC02: FC_READER_NATIVE_TRACE(0x413FEC02u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 8] */ set(R::Eax,load((g(R::Ebp)+0x8u),4u,true));
 goto L413FEC05;
L413FEC05: FC_READER_NATIVE_TRACE(0x413FEC05u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEC08;
L413FEC08: FC_READER_NATIVE_TRACE(0x413FEC08u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FEC0A;
L413FEC0A: FC_READER_NATIVE_TRACE(0x413FEC0Au,cpu,fp,flags); /* call 0x413fd8f0 */ invoke(Algorithm::Update,0x413FEC0Au);
 goto L413FEC0F;
L413FEC0F: FC_READER_NATIVE_TRACE(0x413FEC0Fu,cpu,fp,flags); /* sub esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FEC12;
L413FEC12: FC_READER_NATIVE_TRACE(0x413FEC12u,cpu,fp,flags); /* cmp dword ptr [edi + 0x48], 0 */ {const U left=load((g(R::Edi)+0x48u),4u,false),right=0x0u;compare(left,right,32);}
 goto L413FEC16;
L413FEC16: FC_READER_NATIVE_TRACE(0x413FEC16u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0x14] */ set(R::Eax,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FEC19;
L413FEC19: FC_READER_NATIVE_TRACE(0x413FEC19u,cpu,fp,flags); /* je 0x413fedab */ if(equal())goto L413FEDAB;goto L413FEC1F;
L413FEC1F: FC_READER_NATIVE_TRACE(0x413FEC1Fu,cpu,fp,flags); /* lea edx, [edi + 0x48] */ set(R::Edx,(g(R::Edi)+0x48u));
 goto L413FEC22;
L413FEC22: FC_READER_NATIVE_TRACE(0x413FEC22u,cpu,fp,flags); /* mov dword ptr [eax], 5 */ store((g(R::Eax)),0x5u,4u,false);
 goto L413FEC28;
L413FEC28: FC_READER_NATIVE_TRACE(0x413FEC28u,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0 */ store((g(R::Esi)+0x24u),0x0u,4u,true);
 goto L413FEC2F;
L413FEC2F: FC_READER_NATIVE_TRACE(0x413FEC2Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x28], 0 */ store((g(R::Esi)+0x28u),0x0u,4u,true);
 goto L413FEC36;
L413FEC36: FC_READER_NATIVE_TRACE(0x413FEC36u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], 0 */ store((g(R::Esi)+0x2Cu),0x0u,4u,true);
 goto L413FEC3D;
L413FEC3D: FC_READER_NATIVE_TRACE(0x413FEC3Du,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FEC40;
L413FEC40: FC_READER_NATIVE_TRACE(0x413FEC40u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L413FEC42;
L413FEC42: FC_READER_NATIVE_TRACE(0x413FEC42u,cpu,fp,flags); /* shl eax, 6 */ shift(R::Eax,0x6u,false);
 goto L413FEC45;
L413FEC45: FC_READER_NATIVE_TRACE(0x413FEC45u,cpu,fp,flags); /* lea ecx, [eax + ecx*4] */ set(R::Ecx,(g(R::Eax)+g(R::Ecx)*0x4u));
 goto L413FEC48;
L413FEC48: FC_READER_NATIVE_TRACE(0x413FEC48u,cpu,fp,flags); /* add ecx, dword ptr [0x424b1c98] */ {const U left=g(R::Ecx),right=load((0x424B1C98u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FEC4E;
L413FEC4E: FC_READER_NATIVE_TRACE(0x413FEC4Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 1 */ store((g(R::Esi)+0x218u),0x1u,4u,true);
 goto L413FEC58;
L413FEC58: FC_READER_NATIVE_TRACE(0x413FEC58u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L413FEC5B;
L413FEC5B: FC_READER_NATIVE_TRACE(0x413FEC5Bu,cpu,fp,flags); /* mov dword ptr [esp + 8], edx */ store((g(R::Esp)+0x8u),g(R::Edx),4u,true);
 goto L413FEC5F;
L413FEC5F: FC_READER_NATIVE_TRACE(0x413FEC5Fu,cpu,fp,flags); /* mov dword ptr [esp + 4], edi */ store((g(R::Esp)+0x4u),g(R::Edi),4u,true);
 goto L413FEC63;
L413FEC63: FC_READER_NATIVE_TRACE(0x413FEC63u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FEC66;
L413FEC66: FC_READER_NATIVE_TRACE(0x413FEC66u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEC69;
L413FEC69: FC_READER_NATIVE_TRACE(0x413FEC69u,cpu,fp,flags); /* call 0x414c3840 */ invoke(Algorithm::Collect,0x413FEC69u);
 goto L413FEC6E;
L413FEC6E: FC_READER_NATIVE_TRACE(0x413FEC6Eu,cpu,fp,flags); /* sub esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FEC71;
L413FEC71: FC_READER_NATIVE_TRACE(0x413FEC71u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x24] */ set(R::Eax,load((g(R::Esi)+0x24u),4u,true));
 goto L413FEC74;
L413FEC74: FC_READER_NATIVE_TRACE(0x413FEC74u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x28] */ set(R::Edi,load((g(R::Esi)+0x28u),4u,true));
 goto L413FEC77;
L413FEC77: FC_READER_NATIVE_TRACE(0x413FEC77u,cpu,fp,flags); /* cmp eax, edi */ {const U left=g(R::Eax),right=g(R::Edi);compare(left,right,32);}
 goto L413FEC79;
L413FEC79: FC_READER_NATIVE_TRACE(0x413FEC79u,cpu,fp,flags); /* je 0x413fed5c */ if(equal())goto L413FED5C;goto L413FEC7F;
L413FEC7F: FC_READER_NATIVE_TRACE(0x413FEC7Fu,cpu,fp,flags); /* mov ebx, eax */ cpu.reg(R::Ebx)=cpu.reg(R::Eax);
 goto L413FEC81;
L413FEC81: FC_READER_NATIVE_TRACE(0x413FEC81u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L413FEC90;
L413FEC90: FC_READER_NATIVE_TRACE(0x413FEC90u,cpu,fp,flags); /* mov ecx, dword ptr [ebx] */ set(R::Ecx,load((g(R::Ebx)),4u,false));
 goto L413FEC92;
L413FEC92: FC_READER_NATIVE_TRACE(0x413FEC92u,cpu,fp,flags); /* mov edx, dword ptr [ecx + 0x14] */ set(R::Edx,load((g(R::Ecx)+0x14u),4u,false));
 goto L413FEC95;
L413FEC95: FC_READER_NATIVE_TRACE(0x413FEC95u,cpu,fp,flags); /* test edx, edx */ {const U left=g(R::Edx),right=g(R::Edx);logical(left&right,32);}
 goto L413FEC97;
L413FEC97: FC_READER_NATIVE_TRACE(0x413FEC97u,cpu,fp,flags); /* jne 0x413fece9 */ if(!equal())goto L413FECE9;goto L413FEC99;
L413FEC99: FC_READER_NATIVE_TRACE(0x413FEC99u,cpu,fp,flags); /* add ebx, 4 */ {const U left=g(R::Ebx),right=0x4u,result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32);}
 goto L413FEC9C;
L413FEC9C: FC_READER_NATIVE_TRACE(0x413FEC9Cu,cpu,fp,flags); /* cmp ebx, edi */ {const U left=g(R::Ebx),right=g(R::Edi);compare(left,right,32);}
 goto L413FEC9E;
L413FEC9E: FC_READER_NATIVE_TRACE(0x413FEC9Eu,cpu,fp,flags); /* jne 0x413fec90 */ if(!equal())goto L413FEC90;goto L413FECA0;
L413FECA0: FC_READER_NATIVE_TRACE(0x413FECA0u,cpu,fp,flags); /* jmp 0x413fed5c */ goto L413FED5C;
L413FECA5: FC_READER_NATIVE_TRACE(0x413FECA5u,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FECA7;
L413FECA7: FC_READER_NATIVE_TRACE(0x413FECA7u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FECAC: FC_READER_NATIVE_TRACE(0x413FECACu,cpu,fp,flags); /* mov eax, dword ptr [edi + 0x54] */ set(R::Eax,load((g(R::Edi)+0x54u),4u,false));
 goto L413FECAF;
L413FECAF: FC_READER_NATIVE_TRACE(0x413FECAFu,cpu,fp,flags); /* cmp eax, dword ptr [0x424f4b18] */ {const U left=g(R::Eax),right=load((0x424F4B18u),4u,false);compare(left,right,32);}
 goto L413FECB5;
L413FECB5: FC_READER_NATIVE_TRACE(0x413FECB5u,cpu,fp,flags); /* jne 0x413fecbc */ if(!equal())goto L413FECBC;goto L413FECB7;
L413FECB7: FC_READER_NATIVE_TRACE(0x413FECB7u,cpu,fp,flags); /* mov eax, dword ptr [edi + 0x50] */ set(R::Eax,load((g(R::Edi)+0x50u),4u,false));
 goto L413FECBA;
L413FECBA: FC_READER_NATIVE_TRACE(0x413FECBAu,cpu,fp,flags); /* jmp 0x413fecdb */ goto L413FECDB;
L413FECBC: FC_READER_NATIVE_TRACE(0x413FECBCu,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0xc] */ set(R::Eax,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FECBF;
L413FECBF: FC_READER_NATIVE_TRACE(0x413FECBFu,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L413FECC3;
L413FECC3: FC_READER_NATIVE_TRACE(0x413FECC3u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FECC5;
L413FECC5: FC_READER_NATIVE_TRACE(0x413FECC5u,cpu,fp,flags); /* call 0x413fe770 */ compact(0x413FECC5u);
 goto L413FECCA;
L413FECCA: FC_READER_NATIVE_TRACE(0x413FECCAu,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FECCD;
L413FECCD: FC_READER_NATIVE_TRACE(0x413FECCDu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FECCF;
L413FECCF: FC_READER_NATIVE_TRACE(0x413FECCFu,cpu,fp,flags); /* mov dword ptr [edi + 0x50], eax */ store((g(R::Edi)+0x50u),g(R::Eax),4u,false);
 goto L413FECD2;
L413FECD2: FC_READER_NATIVE_TRACE(0x413FECD2u,cpu,fp,flags); /* mov ecx, dword ptr [0x424f4b18] */ set(R::Ecx,load((0x424F4B18u),4u,false));
 goto L413FECD8;
L413FECD8: FC_READER_NATIVE_TRACE(0x413FECD8u,cpu,fp,flags); /* mov dword ptr [edi + 0x54], ecx */ store((g(R::Edi)+0x54u),g(R::Ecx),4u,false);
 goto L413FECDB;
L413FECDB: FC_READER_NATIVE_TRACE(0x413FECDBu,cpu,fp,flags); /* cmp eax, 1 */ {const U left=g(R::Eax),right=0x1u;compare(left,right,32);}
 goto L413FECDE;
L413FECDE: FC_READER_NATIVE_TRACE(0x413FECDEu,cpu,fp,flags); /* jne 0x413fead5 */ if(!equal())goto L413FEAD5;goto L413FECE4;
L413FECE4: FC_READER_NATIVE_TRACE(0x413FECE4u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FECE9: FC_READER_NATIVE_TRACE(0x413FECE9u,cpu,fp,flags); /* cmp ebx, edi */ {const U left=g(R::Ebx),right=g(R::Edi);compare(left,right,32);}
 goto L413FECEB;
L413FECEB: FC_READER_NATIVE_TRACE(0x413FECEBu,cpu,fp,flags); /* je 0x413fed5c */ if(equal())goto L413FED5C;goto L413FECED;
L413FECED: FC_READER_NATIVE_TRACE(0x413FECEDu,cpu,fp,flags); /* movzx ebx, byte ptr [ecx + 0x28] */ set(R::Ebx,load((g(R::Ecx)+0x28u),1u,false));
 goto L413FECF1;
L413FECF1: FC_READER_NATIVE_TRACE(0x413FECF1u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x14] */ set(R::Edi,load((g(R::Esi)+0x14u),4u,true));
 goto L413FECF4;
L413FECF4: FC_READER_NATIVE_TRACE(0x413FECF4u,cpu,fp,flags); /* mov edi, dword ptr [edi] */ set(R::Edi,load((g(R::Edi)),4u,false));
 goto L413FECF6;
L413FECF6: FC_READER_NATIVE_TRACE(0x413FECF6u,cpu,fp,flags); /* mov byte ptr [esi + 0x4c], bl */ store((g(R::Esi)+0x4Cu),(cpu.reg(R::Ebx).read_masked(0xFFu)),1u,true);
 goto L413FECF9;
L413FECF9: FC_READER_NATIVE_TRACE(0x413FECF9u,cpu,fp,flags); /* test bl, bl */ {const U left=(cpu.reg(R::Ebx).read_masked(0xFFu)),right=(cpu.reg(R::Ebx).read_masked(0xFFu));logical(left&right,8);}
 goto L413FECFB;
L413FECFB: FC_READER_NATIVE_TRACE(0x413FECFBu,cpu,fp,flags); /* mov ebx, edi */ cpu.reg(R::Ebx)=cpu.reg(R::Edi);
 goto L413FECFD;
L413FECFD: FC_READER_NATIVE_TRACE(0x413FECFDu,cpu,fp,flags); /* je 0x413fed0d */ if(equal())goto L413FED0D;goto L413FECFF;
L413FECFF: FC_READER_NATIVE_TRACE(0x413FECFFu,cpu,fp,flags); /* cmp dword ptr [ecx + 0x2c], ebx */ {const U left=load((g(R::Ecx)+0x2Cu),4u,false),right=g(R::Ebx);compare(left,right,32);}
 goto L413FED02;
L413FED02: FC_READER_NATIVE_TRACE(0x413FED02u,cpu,fp,flags); /* jne 0x413fed0d */ if(!equal())goto L413FED0D;goto L413FED04;
L413FED04: FC_READER_NATIVE_TRACE(0x413FED04u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413FED06;
L413FED06: FC_READER_NATIVE_TRACE(0x413FED06u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x10] */ set(R::Edi,load((g(R::Esi)+0x10u),4u,true));
 goto L413FED09;
L413FED09: FC_READER_NATIVE_TRACE(0x413FED09u,cpu,fp,flags); /* mov edx, ebx */ cpu.reg(R::Edx)=cpu.reg(R::Ebx);
 goto L413FED0B;
L413FED0B: FC_READER_NATIVE_TRACE(0x413FED0Bu,cpu,fp,flags); /* jmp 0x413fed66 */ goto L413FED66;
L413FED0D: FC_READER_NATIVE_TRACE(0x413FED0Du,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ebx */ store((g(R::Esi)+0x30u),g(R::Ebx),4u,true);
 goto L413FED10;
L413FED10: FC_READER_NATIVE_TRACE(0x413FED10u,cpu,fp,flags); /* cmp dword ptr [ecx + 0xc], ebx */ {const U left=load((g(R::Ecx)+0xCu),4u,false),right=g(R::Ebx);compare(left,right,32);}
 goto L413FED13;
L413FED13: FC_READER_NATIVE_TRACE(0x413FED13u,cpu,fp,flags); /* jne 0x413fed36 */ if(!equal())goto L413FED36;goto L413FED15;
L413FED15: FC_READER_NATIVE_TRACE(0x413FED15u,cpu,fp,flags); /* and edx, 0xfffffffe */ {const U result=(g(R::Edx))&(0xFFFFFFFEu);set(R::Edx,result);logical(result,32);}
 goto L413FED18;
L413FED18: FC_READER_NATIVE_TRACE(0x413FED18u,cpu,fp,flags); /* cmp edx, 4 */ {const U left=g(R::Edx),right=0x4u;compare(left,right,32);}
 goto L413FED1B;
L413FED1B: FC_READER_NATIVE_TRACE(0x413FED1Bu,cpu,fp,flags); /* je 0x413fed36 */ if(equal())goto L413FED36;goto L413FED1D;
L413FED1D: FC_READER_NATIVE_TRACE(0x413FED1Du,cpu,fp,flags); /* cmp byte ptr [esi + 0x4c], 0 */ {const U left=load((g(R::Esi)+0x4Cu),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FED21;
L413FED21: FC_READER_NATIVE_TRACE(0x413FED21u,cpu,fp,flags); /* je 0x413fed2b */ if(equal())goto L413FED2B;goto L413FED23;
L413FED23: FC_READER_NATIVE_TRACE(0x413FED23u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x30] */ set(R::Edx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FED26;
L413FED26: FC_READER_NATIVE_TRACE(0x413FED26u,cpu,fp,flags); /* cmp dword ptr [ecx + 0x2c], edx */ {const U left=load((g(R::Ecx)+0x2Cu),4u,false),right=g(R::Edx);compare(left,right,32);}
 goto L413FED29;
L413FED29: FC_READER_NATIVE_TRACE(0x413FED29u,cpu,fp,flags); /* jne 0x413fed36 */ if(!equal())goto L413FED36;goto L413FED2B;
L413FED2B: FC_READER_NATIVE_TRACE(0x413FED2Bu,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0x14] */ set(R::Ecx,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FED2E;
L413FED2E: FC_READER_NATIVE_TRACE(0x413FED2Eu,cpu,fp,flags); /* mov dword ptr [ecx], 7 */ store((g(R::Ecx)),0x7u,4u,false);
 goto L413FED34;
L413FED34: FC_READER_NATIVE_TRACE(0x413FED34u,cpu,fp,flags); /* jmp 0x413fed5c */ goto L413FED5C;
L413FED36: FC_READER_NATIVE_TRACE(0x413FED36u,cpu,fp,flags); /* mov edx, dword ptr [ecx + 0x3c] */ set(R::Edx,load((g(R::Ecx)+0x3Cu),4u,false));
 goto L413FED39;
L413FED39: FC_READER_NATIVE_TRACE(0x413FED39u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 0x40] */ set(R::Ecx,load((g(R::Ecx)+0x40u),4u,false));
 goto L413FED3C;
L413FED3C: FC_READER_NATIVE_TRACE(0x413FED3Cu,cpu,fp,flags); /* sub ecx, edx */ {const U left=g(R::Ecx),right=g(R::Edx),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L413FED3E;
L413FED3E: FC_READER_NATIVE_TRACE(0x413FED3Eu,cpu,fp,flags); /* cmp ecx, 8 */ {const U left=g(R::Ecx),right=0x8u;compare(left,right,32);}
 goto L413FED41;
L413FED41: FC_READER_NATIVE_TRACE(0x413FED41u,cpu,fp,flags); /* jne 0x413ff9bf */ if(!equal())goto L413FF9BF;goto L413FED47;
L413FED47: FC_READER_NATIVE_TRACE(0x413FED47u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FED4A;
L413FED4A: FC_READER_NATIVE_TRACE(0x413FED4Au,cpu,fp,flags); /* cmp dword ptr [edx + 4], ecx */ {const U left=load((g(R::Edx)+0x4u),4u,false),right=g(R::Ecx);compare(left,right,32);}
 goto L413FED4D;
L413FED4D: FC_READER_NATIVE_TRACE(0x413FED4Du,cpu,fp,flags); /* jne 0x413ff9bf */ if(!equal())goto L413FF9BF;goto L413FED53;
L413FED53: FC_READER_NATIVE_TRACE(0x413FED53u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0x14] */ set(R::Ecx,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FED56;
L413FED56: FC_READER_NATIVE_TRACE(0x413FED56u,cpu,fp,flags); /* mov dword ptr [ecx], 8 */ store((g(R::Ecx)),0x8u,4u,false);
 goto L413FED5C;
L413FED5C: FC_READER_NATIVE_TRACE(0x413FED5Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L413FED5F;
L413FED5F: FC_READER_NATIVE_TRACE(0x413FED5Fu,cpu,fp,flags); /* mov edx, dword ptr [ecx] */ set(R::Edx,load((g(R::Ecx)),4u,false));
 goto L413FED61;
L413FED61: FC_READER_NATIVE_TRACE(0x413FED61u,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413FED63;
L413FED63: FC_READER_NATIVE_TRACE(0x413FED63u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x10] */ set(R::Edi,load((g(R::Esi)+0x10u),4u,true));
 goto L413FED66;
L413FED66: FC_READER_NATIVE_TRACE(0x413FED66u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FED68;
L413FED68: FC_READER_NATIVE_TRACE(0x413FED68u,cpu,fp,flags); /* je 0x413feda3 */ if(equal())goto L413FEDA3;goto L413FED6A;
L413FED6A: FC_READER_NATIVE_TRACE(0x413FED6Au,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ecx */ store((g(R::Esi)+0x30u),g(R::Ecx),4u,true);
 goto L413FED6D;
L413FED6D: FC_READER_NATIVE_TRACE(0x413FED6Du,cpu,fp,flags); /* mov ebx, edx */ cpu.reg(R::Ebx)=cpu.reg(R::Edx);
 goto L413FED6F;
L413FED6F: FC_READER_NATIVE_TRACE(0x413FED6Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x2c] */ set(R::Ecx,load((g(R::Esi)+0x2Cu),4u,true));
 goto L413FED72;
L413FED72: FC_READER_NATIVE_TRACE(0x413FED72u,cpu,fp,flags); /* sub ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L413FED74;
L413FED74: FC_READER_NATIVE_TRACE(0x413FED74u,cpu,fp,flags); /* cmp ecx, 0x1000 */ {const U left=g(R::Ecx),right=0x1000u;compare(left,right,32);}
 goto L413FED7A;
L413FED7A: FC_READER_NATIVE_TRACE(0x413FED7Au,cpu,fp,flags); /* jb 0x413fed92 */ if(below())goto L413FED92;goto L413FED7C;
L413FED7C: FC_READER_NATIVE_TRACE(0x413FED7Cu,cpu,fp,flags); /* mov edx, dword ptr [eax - 4] */ set(R::Edx,load((g(R::Eax)+0xFFFFFFFCu),4u,false));
 goto L413FED7F;
L413FED7F: FC_READER_NATIVE_TRACE(0x413FED7Fu,cpu,fp,flags); /* add eax, -4 */ {const U left=g(R::Eax),right=0xFFFFFFFCu,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FED82;
L413FED82: FC_READER_NATIVE_TRACE(0x413FED82u,cpu,fp,flags); /* sub eax, edx */ {const U left=g(R::Eax),right=g(R::Edx),result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FED84;
L413FED84: FC_READER_NATIVE_TRACE(0x413FED84u,cpu,fp,flags); /* cmp eax, 0x20 */ {const U left=g(R::Eax),right=0x20u;compare(left,right,32);}
 goto L413FED87;
L413FED87: FC_READER_NATIVE_TRACE(0x413FED87u,cpu,fp,flags); /* jae 0x413ffc2a */ if(!below())goto L413FFC2A;goto L413FED8D;
L413FED8D: FC_READER_NATIVE_TRACE(0x413FED8Du,cpu,fp,flags); /* add ecx, 0x23 */ {const U left=g(R::Ecx),right=0x23u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FED90;
L413FED90: FC_READER_NATIVE_TRACE(0x413FED90u,cpu,fp,flags); /* mov eax, edx */ cpu.reg(R::Eax)=cpu.reg(R::Edx);
 goto L413FED92;
L413FED92: FC_READER_NATIVE_TRACE(0x413FED92u,cpu,fp,flags); /* mov dword ptr [esp + 4], ecx */ store((g(R::Esp)+0x4u),g(R::Ecx),4u,true);
 goto L413FED96;
L413FED96: FC_READER_NATIVE_TRACE(0x413FED96u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FED99;
L413FED99: FC_READER_NATIVE_TRACE(0x413FED99u,cpu,fp,flags); /* call 0x41da7be5 */ invoke(Algorithm::Release,0x413FED99u);
 goto L413FED9E;
L413FED9E: FC_READER_NATIVE_TRACE(0x413FED9Eu,cpu,fp,flags); /* mov edx, ebx */ cpu.reg(R::Edx)=cpu.reg(R::Ebx);
 goto L413FEDA0;
L413FEDA0: FC_READER_NATIVE_TRACE(0x413FEDA0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FEDA3;
L413FEDA3: FC_READER_NATIVE_TRACE(0x413FEDA3u,cpu,fp,flags); /* test cl, cl */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=(cpu.reg(R::Ecx).read_masked(0xFFu));logical(left&right,8);}
 goto L413FEDA5;
L413FEDA5: FC_READER_NATIVE_TRACE(0x413FEDA5u,cpu,fp,flags); /* je 0x413ffb6d */ if(equal())goto L413FFB6D;goto L413FEDAB;
L413FEDAB: FC_READER_NATIVE_TRACE(0x413FEDABu,cpu,fp,flags); /* cmp byte ptr [esi + 0x60], 0 */ {const U left=load((g(R::Esi)+0x60u),1u,true),right=0x0u;compare(left,right,8);}
 goto L413FEDAF;
L413FEDAF: FC_READER_NATIVE_TRACE(0x413FEDAFu,cpu,fp,flags); /* je 0x413ff0df */ if(equal())goto L413FF0DF;goto L413FEDB5;
L413FEDB5: FC_READER_NATIVE_TRACE(0x413FEDB5u,cpu,fp,flags); /* movsd xmm0, qword ptr [edi + 0x18] */ xmm_load((g(R::Edi)+0x18u),0,8u,false,false);
 goto L413FEDBA;
L413FEDBA: FC_READER_NATIVE_TRACE(0x413FEDBAu,cpu,fp,flags); /* mulps xmm0, xmm0 */ numeric(0x413FEDBAu,Op::Mulps,0u,0u,Kind::XmmRegister,0u,false,16u);
 goto L413FEDBD;
L413FEDBD: FC_READER_NATIVE_TRACE(0x413FEDBDu,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FEDC0;
L413FEDC0: FC_READER_NATIVE_TRACE(0x413FEDC0u,cpu,fp,flags); /* shufps xmm1, xmm0, 0x55 */ shuffle(1,0,0x55u);
 goto L413FEDC4;
L413FEDC4: FC_READER_NATIVE_TRACE(0x413FEDC4u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FEDC4u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FEDC8;
L413FEDC8: FC_READER_NATIVE_TRACE(0x413FEDC8u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FEDCB;
L413FEDCB: FC_READER_NATIVE_TRACE(0x413FEDCBu,cpu,fp,flags); /* sqrtss xmm0, xmm1 */ numeric(0x413FEDCBu,Op::Sqrtss,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FEDCF;
L413FEDCF: FC_READER_NATIVE_TRACE(0x413FEDCFu,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4205a9f8] */ numeric(0x413FEDCFu,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4205A9F8u),false,4u);
 goto L413FEDD6;
L413FEDD6: FC_READER_NATIVE_TRACE(0x413FEDD6u,cpu,fp,flags); /* jbe 0x413ff0df */ if(below_equal())goto L413FF0DF;goto L413FEDDC;
L413FEDDC: FC_READER_NATIVE_TRACE(0x413FEDDCu,cpu,fp,flags); /* test byte ptr [edi + 0x80], 1 */ {const U left=load((g(R::Edi)+0x80u),1u,false),right=0x1u;logical(left&right,8);}
 goto L413FEDE3;
L413FEDE3: FC_READER_NATIVE_TRACE(0x413FEDE3u,cpu,fp,flags); /* je 0x413ff0df */ if(equal())goto L413FF0DF;goto L413FEDE9;
L413FEDE9: FC_READER_NATIVE_TRACE(0x413FEDE9u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L413FEDEC;
L413FEDEC: FC_READER_NATIVE_TRACE(0x413FEDECu,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x100c] */ set(R::Eax,load((g(R::Eax)+0x100Cu),4u,false));
 goto L413FEDF2;
L413FEDF2: FC_READER_NATIVE_TRACE(0x413FEDF2u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], eax */ store((g(R::Esi)+0x60u),g(R::Eax),4u,true);
 goto L413FEDF5;
L413FEDF5: FC_READER_NATIVE_TRACE(0x413FEDF5u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L413FEDF7;
L413FEDF7: FC_READER_NATIVE_TRACE(0x413FEDF7u,cpu,fp,flags); /* jle 0x413ff0df */ if(less_equal())goto L413FF0DF;goto L413FEDFD;
L413FEDFD: FC_READER_NATIVE_TRACE(0x413FEDFDu,cpu,fp,flags); /* mov ecx, dword ptr [0x4223dc24] */ set(R::Ecx,load((0x4223DC24u),4u,false));
 goto L413FEE03;
L413FEE03: FC_READER_NATIVE_TRACE(0x413FEE03u,cpu,fp,flags); /* lea ecx, [ecx + ecx*4] */ set(R::Ecx,(g(R::Ecx)+g(R::Ecx)*0x4u));
 goto L413FEE06;
L413FEE06: FC_READER_NATIVE_TRACE(0x413FEE06u,cpu,fp,flags); /* mov dword ptr [esi + 0x84], ecx */ store((g(R::Esi)+0x84u),g(R::Ecx),4u,true);
 goto L413FEE0C;
L413FEE0C: FC_READER_NATIVE_TRACE(0x413FEE0Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FEE0F;
L413FEE0F: FC_READER_NATIVE_TRACE(0x413FEE0Fu,cpu,fp,flags); /* mov ebx, dword ptr [ecx + 0x1008] */ set(R::Ebx,load((g(R::Ecx)+0x1008u),4u,false));
 goto L413FEE15;
L413FEE15: FC_READER_NATIVE_TRACE(0x413FEE15u,cpu,fp,flags); /* add ecx, 0xf68 */ {const U left=g(R::Ecx),right=0xF68u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FEE1B;
L413FEE1B: FC_READER_NATIVE_TRACE(0x413FEE1Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ecx */ store((g(R::Esi)+0x30u),g(R::Ecx),4u,true);
 goto L413FEE1E;
L413FEE1E: FC_READER_NATIVE_TRACE(0x413FEE1Eu,cpu,fp,flags); /* dec ebx */ change_one(R::Ebx,false);
 goto L413FEE1F;
L413FEE1F: FC_READER_NATIVE_TRACE(0x413FEE1Fu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FEE21;
L413FEE21: FC_READER_NATIVE_TRACE(0x413FEE21u,cpu,fp,flags); /* jmp 0x413feecc */ goto L413FEECC;
L413FEE26: FC_READER_NATIVE_TRACE(0x413FEE26u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FEE29;
L413FEE29: FC_READER_NATIVE_TRACE(0x413FEE29u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FEE31;
L413FEE31: FC_READER_NATIVE_TRACE(0x413FEE31u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FEE37;
L413FEE37: FC_READER_NATIVE_TRACE(0x413FEE37u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FEE3A;
L413FEE3A: FC_READER_NATIVE_TRACE(0x413FEE3Au,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FEE3Au,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FEE3E;
L413FEE3E: FC_READER_NATIVE_TRACE(0x413FEE3Eu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FEE43;
L413FEE43: FC_READER_NATIVE_TRACE(0x413FEE43u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FEE43u);
 goto L413FEE48;
L413FEE48: FC_READER_NATIVE_TRACE(0x413FEE48u,cpu,fp,flags); /* fstp dword ptr [esi + 0xa4] */ numeric(0x413FEE48u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0xA4u),true);
 goto L413FEE4E;
L413FEE4E: FC_READER_NATIVE_TRACE(0x413FEE4Eu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0xa4] */ xmm_load((g(R::Esi)+0xA4u),0,4u,true,false);
 goto L413FEE56;
L413FEE56: FC_READER_NATIVE_TRACE(0x413FEE56u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FEE59;
L413FEE59: FC_READER_NATIVE_TRACE(0x413FEE59u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd0] */ numeric(0x413FEE59u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD0u),false,4u);
 goto L413FEE61;
L413FEE61: FC_READER_NATIVE_TRACE(0x413FEE61u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FEE69;
L413FEE69: FC_READER_NATIVE_TRACE(0x413FEE69u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FEE69u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FEE6E;
L413FEE6E: FC_READER_NATIVE_TRACE(0x413FEE6Eu,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FEE71;
L413FEE71: FC_READER_NATIVE_TRACE(0x413FEE71u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FEE74;
L413FEE74: FC_READER_NATIVE_TRACE(0x413FEE74u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FEE77;
L413FEE77: FC_READER_NATIVE_TRACE(0x413FEE77u,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413FEE7A;
L413FEE7A: FC_READER_NATIVE_TRACE(0x413FEE7Au,cpu,fp,flags); /* addss xmm0, dword ptr [0x4206cdd8] */ numeric(0x413FEE7Au,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L413FEE82;
L413FEE82: FC_READER_NATIVE_TRACE(0x413FEE82u,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FEE85;
L413FEE85: FC_READER_NATIVE_TRACE(0x413FEE85u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4206cddc] */ xmm_load((0x4206CDDCu),3,4u,false,false);
 goto L413FEE8D;
L413FEE8D: FC_READER_NATIVE_TRACE(0x413FEE8Du,cpu,fp,flags); /* cmpltss xmm1, xmm3 */ numeric(0x413FEE8Du,Op::CmpLtSs,1u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FEE92;
L413FEE92: FC_READER_NATIVE_TRACE(0x413FEE92u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FEE95;
L413FEE95: FC_READER_NATIVE_TRACE(0x413FEE95u,cpu,fp,flags); /* andnps xmm1, xmm2 */ bit_register(1,2,Bits::AndNot);
 goto L413FEE98;
L413FEE98: FC_READER_NATIVE_TRACE(0x413FEE98u,cpu,fp,flags); /* orps xmm1, xmm0 */ bit_register(1,0,Bits::Or);
 goto L413FEE9B;
L413FEE9B: FC_READER_NATIVE_TRACE(0x413FEE9Bu,cpu,fp,flags); /* andps xmm1, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),1,Bits::And,false);
 goto L413FEEA2;
L413FEEA2: FC_READER_NATIVE_TRACE(0x413FEEA2u,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4206cde0] */ numeric(0x413FEEA2u,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4206CDE0u),false,4u);
 goto L413FEEA9;
L413FEEA9: FC_READER_NATIVE_TRACE(0x413FEEA9u,cpu,fp,flags); /* jbe 0x413ffa5d */ if(below_equal())goto L413FFA5D;goto L413FEEAF;
L413FEEAF: FC_READER_NATIVE_TRACE(0x413FEEAFu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L413FEEB2;
L413FEEB2: FC_READER_NATIVE_TRACE(0x413FEEB2u,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x100c] */ set(R::Eax,load((g(R::Eax)+0x100Cu),4u,false));
 goto L413FEEB8;
L413FEEB8: FC_READER_NATIVE_TRACE(0x413FEEB8u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], eax */ store((g(R::Esi)+0x60u),g(R::Eax),4u,true);
 goto L413FEEBB;
L413FEEBB: FC_READER_NATIVE_TRACE(0x413FEEBBu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x4c] */ set(R::Edx,load((g(R::Esi)+0x4Cu),4u,true));
 goto L413FEEBE;
L413FEEBE: FC_READER_NATIVE_TRACE(0x413FEEBEu,cpu,fp,flags); /* inc edx */ change_one(R::Edx,true);
 goto L413FEEBF;
L413FEEBF: FC_READER_NATIVE_TRACE(0x413FEEBFu,cpu,fp,flags); /* dec ebx */ change_one(R::Ebx,false);
 goto L413FEEC0;
L413FEEC0: FC_READER_NATIVE_TRACE(0x413FEEC0u,cpu,fp,flags); /* cmp edx, dword ptr [esi + 0x60] */ {const U left=g(R::Edx),right=load((g(R::Esi)+0x60u),4u,true);compare(left,right,32);}
 goto L413FEEC3;
L413FEEC3: FC_READER_NATIVE_TRACE(0x413FEEC3u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x10] */ set(R::Edi,load((g(R::Esi)+0x10u),4u,true));
 goto L413FEEC6;
L413FEEC6: FC_READER_NATIVE_TRACE(0x413FEEC6u,cpu,fp,flags); /* jge 0x413ff0df */ if(greater_equal())goto L413FF0DF;goto L413FEECC;
L413FEECC: FC_READER_NATIVE_TRACE(0x413FEECCu,cpu,fp,flags); /* mov ecx, ebx */ cpu.reg(R::Ecx)=cpu.reg(R::Ebx);
 goto L413FEECE;
L413FEECE: FC_READER_NATIVE_TRACE(0x413FEECEu,cpu,fp,flags); /* and ecx, 7 */ {const U result=(g(R::Ecx))&(0x7u);set(R::Ecx,result);logical(result,32);}
 goto L413FEED1;
L413FEED1: FC_READER_NATIVE_TRACE(0x413FEED1u,cpu,fp,flags); /* lea eax, [ecx + ecx*4] */ set(R::Eax,(g(R::Ecx)+g(R::Ecx)*0x4u));
 goto L413FEED4;
L413FEED4: FC_READER_NATIVE_TRACE(0x413FEED4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x30] */ set(R::Ecx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FEED7;
L413FEED7: FC_READER_NATIVE_TRACE(0x413FEED7u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], eax */ store((g(R::Esi)+0x14u),g(R::Eax),4u,true);
 goto L413FEEDA;
L413FEEDA: FC_READER_NATIVE_TRACE(0x413FEEDAu,cpu,fp,flags); /* mov ecx, dword ptr [ecx + eax*4 + 4] */ set(R::Ecx,load((g(R::Ecx)+g(R::Eax)*0x4u+0x4u),4u,false));
 goto L413FEEDE;
L413FEEDE: FC_READER_NATIVE_TRACE(0x413FEEDEu,cpu,fp,flags); /* cmp ecx, dword ptr [edi + 0x84] */ {const U left=g(R::Ecx),right=load((g(R::Edi)+0x84u),4u,false);compare(left,right,32);}
 goto L413FEEE4;
L413FEEE4: FC_READER_NATIVE_TRACE(0x413FEEE4u,cpu,fp,flags); /* jg 0x413feebe */ if(greater())goto L413FEEBE;goto L413FEEE6;
L413FEEE6: FC_READER_NATIVE_TRACE(0x413FEEE6u,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], edx */ store((g(R::Esi)+0x4Cu),g(R::Edx),4u,true);
 goto L413FEEE9;
L413FEEE9: FC_READER_NATIVE_TRACE(0x413FEEE9u,cpu,fp,flags); /* mov edx, dword ptr [0x424f4b7c] */ set(R::Edx,load((0x424F4B7Cu),4u,false));
 goto L413FEEEF;
L413FEEEF: FC_READER_NATIVE_TRACE(0x413FEEEFu,cpu,fp,flags); /* sub edx, ecx */ {const U left=g(R::Edx),right=g(R::Ecx),result=left-right;set(R::Edx,result);arithmetic(left,right,result,false,32);}
 goto L413FEEF1;
L413FEEF1: FC_READER_NATIVE_TRACE(0x413FEEF1u,cpu,fp,flags); /* mov ecx, edx */ cpu.reg(R::Ecx)=cpu.reg(R::Edx);
 goto L413FEEF3;
L413FEEF3: FC_READER_NATIVE_TRACE(0x413FEEF3u,cpu,fp,flags); /* neg ecx */ {const U before=g(R::Ecx),result=0u-before;set(R::Ecx,result);arithmetic(0,before,result,false);}
 goto L413FEEF5;
L413FEEF5: FC_READER_NATIVE_TRACE(0x413FEEF5u,cpu,fp,flags); /* cmovs ecx, edx */ if(sign())set(R::Ecx,g(R::Edx));
 goto L413FEEF8;
L413FEEF8: FC_READER_NATIVE_TRACE(0x413FEEF8u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x4c] */ set(R::Edx,load((g(R::Esi)+0x4Cu),4u,true));
 goto L413FEEFB;
L413FEEFB: FC_READER_NATIVE_TRACE(0x413FEEFBu,cpu,fp,flags); /* cmp ecx, dword ptr [esi + 0x84] */ {const U left=g(R::Ecx),right=load((g(R::Esi)+0x84u),4u,true);compare(left,right,32);}
 goto L413FEF01;
L413FEF01: FC_READER_NATIVE_TRACE(0x413FEF01u,cpu,fp,flags); /* jg 0x413feebe */ if(greater())goto L413FEEBE;goto L413FEF03;
L413FEF03: FC_READER_NATIVE_TRACE(0x413FEF03u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,true));
 goto L413FEF06;
L413FEF06: FC_READER_NATIVE_TRACE(0x413FEF06u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L413FEF09;
L413FEF09: FC_READER_NATIVE_TRACE(0x413FEF09u,cpu,fp,flags); /* lea eax, [eax + ecx*4] */ set(R::Eax,(g(R::Eax)+g(R::Ecx)*0x4u));
 goto L413FEF0C;
L413FEF0C: FC_READER_NATIVE_TRACE(0x413FEF0Cu,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L413FEF0E;
L413FEF0E: FC_READER_NATIVE_TRACE(0x413FEF0Eu,cpu,fp,flags); /* movss xmm0, dword ptr [eax] */ xmm_load((g(R::Eax)),0,4u,false,false);
 goto L413FEF12;
L413FEF12: FC_READER_NATIVE_TRACE(0x413FEF12u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L413FEF15;
L413FEF15: FC_READER_NATIVE_TRACE(0x413FEF15u,cpu,fp,flags); /* subss xmm0, dword ptr [eax + 0x68] */ numeric(0x413FEF15u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Eax)+0x68u),false,4u);
 goto L413FEF1A;
L413FEF1A: FC_READER_NATIVE_TRACE(0x413FEF1Au,cpu,fp,flags); /* movss dword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,4u,true,false);
 goto L413FEF1F;
L413FEF1F: FC_READER_NATIVE_TRACE(0x413FEF1Fu,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm0 */ xmm_store((g(R::Esi)+0x24u),0,4u,true,false);
 goto L413FEF24;
L413FEF24: FC_READER_NATIVE_TRACE(0x413FEF24u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FEF27;
L413FEF27: FC_READER_NATIVE_TRACE(0x413FEF27u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEF2A;
L413FEF2A: FC_READER_NATIVE_TRACE(0x413FEF2Au,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FEF2Au);
 goto L413FEF2F;
L413FEF2F: FC_READER_NATIVE_TRACE(0x413FEF2Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,4u,true,false);
 goto L413FEF34;
L413FEF34: FC_READER_NATIVE_TRACE(0x413FEF34u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FEF38;
L413FEF38: FC_READER_NATIVE_TRACE(0x413FEF38u,cpu,fp,flags); /* je 0x413fef55 */ if(equal())goto L413FEF55;goto L413FEF3A;
L413FEF3A: FC_READER_NATIVE_TRACE(0x413FEF3Au,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm0 */ xmm_store((g(R::Esi)+0x24u),0,4u,true,false);
 goto L413FEF3F;
L413FEF3F: FC_READER_NATIVE_TRACE(0x413FEF3Fu,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FEF42;
L413FEF42: FC_READER_NATIVE_TRACE(0x413FEF42u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEF45;
L413FEF45: FC_READER_NATIVE_TRACE(0x413FEF45u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FEF45u);
 goto L413FEF4A;
L413FEF4A: FC_READER_NATIVE_TRACE(0x413FEF4Au,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),1,4u,true,false);
 goto L413FEF4F;
L413FEF4F: FC_READER_NATIVE_TRACE(0x413FEF4Fu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FEF53;
L413FEF53: FC_READER_NATIVE_TRACE(0x413FEF53u,cpu,fp,flags); /* jne 0x413fef58 */ if(!equal())goto L413FEF58;goto L413FEF55;
L413FEF55: FC_READER_NATIVE_TRACE(0x413FEF55u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FEF58;
L413FEF58: FC_READER_NATIVE_TRACE(0x413FEF58u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FEF60;
L413FEF60: FC_READER_NATIVE_TRACE(0x413FEF60u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FEF66;
L413FEF66: FC_READER_NATIVE_TRACE(0x413FEF66u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FEF69;
L413FEF69: FC_READER_NATIVE_TRACE(0x413FEF69u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FEF69u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FEF6D;
L413FEF6D: FC_READER_NATIVE_TRACE(0x413FEF6Du,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FEF72;
L413FEF72: FC_READER_NATIVE_TRACE(0x413FEF72u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FEF72u);
 goto L413FEF77;
L413FEF77: FC_READER_NATIVE_TRACE(0x413FEF77u,cpu,fp,flags); /* fstp dword ptr [esi + 0xac] */ numeric(0x413FEF77u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0xACu),true);
 goto L413FEF7D;
L413FEF7D: FC_READER_NATIVE_TRACE(0x413FEF7Du,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0xac] */ xmm_load((g(R::Esi)+0xACu),0,4u,true,false);
 goto L413FEF85;
L413FEF85: FC_READER_NATIVE_TRACE(0x413FEF85u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FEF88;
L413FEF88: FC_READER_NATIVE_TRACE(0x413FEF88u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd0] */ numeric(0x413FEF88u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD0u),false,4u);
 goto L413FEF90;
L413FEF90: FC_READER_NATIVE_TRACE(0x413FEF90u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FEF98;
L413FEF98: FC_READER_NATIVE_TRACE(0x413FEF98u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FEF98u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FEF9D;
L413FEF9D: FC_READER_NATIVE_TRACE(0x413FEF9Du,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FEFA0;
L413FEFA0: FC_READER_NATIVE_TRACE(0x413FEFA0u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FEFA3;
L413FEFA3: FC_READER_NATIVE_TRACE(0x413FEFA3u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FEFA6;
L413FEFA6: FC_READER_NATIVE_TRACE(0x413FEFA6u,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413FEFA9;
L413FEFA9: FC_READER_NATIVE_TRACE(0x413FEFA9u,cpu,fp,flags); /* addss xmm0, dword ptr [0x4206cdd8] */ numeric(0x413FEFA9u,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L413FEFB1;
L413FEFB1: FC_READER_NATIVE_TRACE(0x413FEFB1u,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FEFB4;
L413FEFB4: FC_READER_NATIVE_TRACE(0x413FEFB4u,cpu,fp,flags); /* movss xmm3, dword ptr [0x4206cddc] */ xmm_load((0x4206CDDCu),3,4u,false,false);
 goto L413FEFBC;
L413FEFBC: FC_READER_NATIVE_TRACE(0x413FEFBCu,cpu,fp,flags); /* cmpltss xmm1, xmm3 */ numeric(0x413FEFBCu,Op::CmpLtSs,1u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FEFC1;
L413FEFC1: FC_READER_NATIVE_TRACE(0x413FEFC1u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FEFC4;
L413FEFC4: FC_READER_NATIVE_TRACE(0x413FEFC4u,cpu,fp,flags); /* andnps xmm1, xmm2 */ bit_register(1,2,Bits::AndNot);
 goto L413FEFC7;
L413FEFC7: FC_READER_NATIVE_TRACE(0x413FEFC7u,cpu,fp,flags); /* orps xmm1, xmm0 */ bit_register(1,0,Bits::Or);
 goto L413FEFCA;
L413FEFCA: FC_READER_NATIVE_TRACE(0x413FEFCAu,cpu,fp,flags); /* andps xmm1, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),1,Bits::And,false);
 goto L413FEFD1;
L413FEFD1: FC_READER_NATIVE_TRACE(0x413FEFD1u,cpu,fp,flags); /* ucomiss xmm1, dword ptr [0x4206cde0] */ numeric(0x413FEFD1u,Op::Ucomiss,1u,0u,Kind::CapturedMemory,(0x4206CDE0u),false,4u);
 goto L413FEFD8;
L413FEFD8: FC_READER_NATIVE_TRACE(0x413FEFD8u,cpu,fp,flags); /* jbe 0x413ffa45 */ if(below_equal())goto L413FFA45;goto L413FEFDE;
L413FEFDE: FC_READER_NATIVE_TRACE(0x413FEFDEu,cpu,fp,flags); /* movss xmm0, dword ptr [edi] */ xmm_load((g(R::Edi)),0,4u,false,false);
 goto L413FEFE2;
L413FEFE2: FC_READER_NATIVE_TRACE(0x413FEFE2u,cpu,fp,flags); /* addss xmm0, xmm3 */ numeric(0x413FEFE2u,Op::Addss,0u,3u,Kind::XmmRegister,0u,false,4u);
 goto L413FEFE6;
L413FEFE6: FC_READER_NATIVE_TRACE(0x413FEFE6u,cpu,fp,flags); /* movss dword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,4u,true,false);
 goto L413FEFEB;
L413FEFEB: FC_READER_NATIVE_TRACE(0x413FEFEBu,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm0 */ xmm_store((g(R::Esi)+0x24u),0,4u,true,false);
 goto L413FEFF0;
L413FEFF0: FC_READER_NATIVE_TRACE(0x413FEFF0u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FEFF3;
L413FEFF3: FC_READER_NATIVE_TRACE(0x413FEFF3u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FEFF6;
L413FEFF6: FC_READER_NATIVE_TRACE(0x413FEFF6u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FEFF6u);
 goto L413FEFFB;
L413FEFFB: FC_READER_NATIVE_TRACE(0x413FEFFBu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,4u,true,false);
 goto L413FF000;
L413FF000: FC_READER_NATIVE_TRACE(0x413FF000u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF004;
L413FF004: FC_READER_NATIVE_TRACE(0x413FF004u,cpu,fp,flags); /* je 0x413ff021 */ if(equal())goto L413FF021;goto L413FF006;
L413FF006: FC_READER_NATIVE_TRACE(0x413FF006u,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm0 */ xmm_store((g(R::Esi)+0x24u),0,4u,true,false);
 goto L413FF00B;
L413FF00B: FC_READER_NATIVE_TRACE(0x413FF00Bu,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FF00E;
L413FF00E: FC_READER_NATIVE_TRACE(0x413FF00Eu,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF011;
L413FF011: FC_READER_NATIVE_TRACE(0x413FF011u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF011u);
 goto L413FF016;
L413FF016: FC_READER_NATIVE_TRACE(0x413FF016u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),1,4u,true,false);
 goto L413FF01B;
L413FF01B: FC_READER_NATIVE_TRACE(0x413FF01Bu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF01F;
L413FF01F: FC_READER_NATIVE_TRACE(0x413FF01Fu,cpu,fp,flags); /* jne 0x413ff024 */ if(!equal())goto L413FF024;goto L413FF021;
L413FF021: FC_READER_NATIVE_TRACE(0x413FF021u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF024;
L413FF024: FC_READER_NATIVE_TRACE(0x413FF024u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF02C;
L413FF02C: FC_READER_NATIVE_TRACE(0x413FF02Cu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF032;
L413FF032: FC_READER_NATIVE_TRACE(0x413FF032u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF035;
L413FF035: FC_READER_NATIVE_TRACE(0x413FF035u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF035u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF039;
L413FF039: FC_READER_NATIVE_TRACE(0x413FF039u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF03E;
L413FF03E: FC_READER_NATIVE_TRACE(0x413FF03Eu,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF03Eu);
 goto L413FF043;
L413FF043: FC_READER_NATIVE_TRACE(0x413FF043u,cpu,fp,flags); /* fstp dword ptr [esi + 0xa8] */ numeric(0x413FF043u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0xA8u),true);
 goto L413FF049;
L413FF049: FC_READER_NATIVE_TRACE(0x413FF049u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0xa8] */ xmm_load((g(R::Esi)+0xA8u),0,4u,true,false);
 goto L413FF051;
L413FF051: FC_READER_NATIVE_TRACE(0x413FF051u,cpu,fp,flags); /* movaps xmm1, xmm0 */ fp.copy_field(xmm(1),0,xmm(0),0,16);
 goto L413FF054;
L413FF054: FC_READER_NATIVE_TRACE(0x413FF054u,cpu,fp,flags); /* addss xmm1, dword ptr [0x4206cdd0] */ numeric(0x413FF054u,Op::Addss,1u,0u,Kind::CapturedMemory,(0x4206CDD0u),false,4u);
 goto L413FF05C;
L413FF05C: FC_READER_NATIVE_TRACE(0x413FF05Cu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FF064;
L413FF064: FC_READER_NATIVE_TRACE(0x413FF064u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FF064u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF069;
L413FF069: FC_READER_NATIVE_TRACE(0x413FF069u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF06C;
L413FF06C: FC_READER_NATIVE_TRACE(0x413FF06Cu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF06F;
L413FF06F: FC_READER_NATIVE_TRACE(0x413FF06Fu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF072;
L413FF072: FC_READER_NATIVE_TRACE(0x413FF072u,cpu,fp,flags); /* movaps xmm0, xmm2 */ fp.copy_field(xmm(0),0,xmm(2),0,16);
 goto L413FF075;
L413FF075: FC_READER_NATIVE_TRACE(0x413FF075u,cpu,fp,flags); /* addss xmm0, dword ptr [0x4206cdd8] */ numeric(0x413FF075u,Op::Addss,0u,0u,Kind::CapturedMemory,(0x4206CDD8u),false,4u);
 goto L413FF07D;
L413FF07D: FC_READER_NATIVE_TRACE(0x413FF07Du,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FF080;
L413FF080: FC_READER_NATIVE_TRACE(0x413FF080u,cpu,fp,flags); /* cmpltss xmm1, dword ptr [0x4206cddc] */ numeric(0x413FF080u,Op::CmpLtSs,1u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF089;
L413FF089: FC_READER_NATIVE_TRACE(0x413FF089u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FF08C;
L413FF08C: FC_READER_NATIVE_TRACE(0x413FF08Cu,cpu,fp,flags); /* andnps xmm1, xmm2 */ bit_register(1,2,Bits::AndNot);
 goto L413FF08F;
L413FF08F: FC_READER_NATIVE_TRACE(0x413FF08Fu,cpu,fp,flags); /* orps xmm1, xmm0 */ bit_register(1,0,Bits::Or);
 goto L413FF092;
L413FF092: FC_READER_NATIVE_TRACE(0x413FF092u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L413FF095;
L413FF095: FC_READER_NATIVE_TRACE(0x413FF095u,cpu,fp,flags); /* subss xmm1, dword ptr [eax + 0x68] */ numeric(0x413FF095u,Op::Subss,1u,0u,Kind::CapturedMemory,(g(R::Eax)+0x68u),false,4u);
 goto L413FF09A;
L413FF09A: FC_READER_NATIVE_TRACE(0x413FF09Au,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x60], xmm1 */ xmm_store((g(R::Esi)+0x60u),1,16u,true,true);
 goto L413FF09E;
L413FF09E: FC_READER_NATIVE_TRACE(0x413FF09Eu,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm1 */ xmm_store((g(R::Esi)+0x24u),1,4u,true,false);
 goto L413FF0A3;
L413FF0A3: FC_READER_NATIVE_TRACE(0x413FF0A3u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FF0A6;
L413FF0A6: FC_READER_NATIVE_TRACE(0x413FF0A6u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF0A9;
L413FF0A9: FC_READER_NATIVE_TRACE(0x413FF0A9u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF0A9u);
 goto L413FF0AE;
L413FF0AE: FC_READER_NATIVE_TRACE(0x413FF0AEu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,16u,true,true);
 goto L413FF0B2;
L413FF0B2: FC_READER_NATIVE_TRACE(0x413FF0B2u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF0B6;
L413FF0B6: FC_READER_NATIVE_TRACE(0x413FF0B6u,cpu,fp,flags); /* je 0x413fee26 */ if(equal())goto L413FEE26;goto L413FF0BC;
L413FF0BC: FC_READER_NATIVE_TRACE(0x413FF0BCu,cpu,fp,flags); /* movss dword ptr [esi + 0x24], xmm0 */ xmm_store((g(R::Esi)+0x24u),0,4u,true,false);
 goto L413FF0C1;
L413FF0C1: FC_READER_NATIVE_TRACE(0x413FF0C1u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FF0C4;
L413FF0C4: FC_READER_NATIVE_TRACE(0x413FF0C4u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF0C7;
L413FF0C7: FC_READER_NATIVE_TRACE(0x413FF0C7u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF0C7u);
 goto L413FF0CC;
L413FF0CC: FC_READER_NATIVE_TRACE(0x413FF0CCu,cpu,fp,flags); /* movaps xmm1, xmmword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),1,16u,true,true);
 goto L413FF0D0;
L413FF0D0: FC_READER_NATIVE_TRACE(0x413FF0D0u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF0D4;
L413FF0D4: FC_READER_NATIVE_TRACE(0x413FF0D4u,cpu,fp,flags); /* je 0x413fee26 */ if(equal())goto L413FEE26;goto L413FF0DA;
L413FF0DA: FC_READER_NATIVE_TRACE(0x413FF0DAu,cpu,fp,flags); /* jmp 0x413fee29 */ goto L413FEE29;
L413FF0DF: FC_READER_NATIVE_TRACE(0x413FF0DFu,cpu,fp,flags); /* mov dword ptr [esi + 0x24], 0 */ store((g(R::Esi)+0x24u),0x0u,4u,true);
 goto L413FF0E6;
L413FF0E6: FC_READER_NATIVE_TRACE(0x413FF0E6u,cpu,fp,flags); /* mov dword ptr [esi + 0x28], 0 */ store((g(R::Esi)+0x28u),0x0u,4u,true);
 goto L413FF0ED;
L413FF0ED: FC_READER_NATIVE_TRACE(0x413FF0EDu,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], 0 */ store((g(R::Esi)+0x2Cu),0x0u,4u,true);
 goto L413FF0F4;
L413FF0F4: FC_READER_NATIVE_TRACE(0x413FF0F4u,cpu,fp,flags); /* mov ecx, dword ptr [ebp + 0xc] */ set(R::Ecx,load((g(R::Ebp)+0xCu),4u,true));
 goto L413FF0F7;
L413FF0F7: FC_READER_NATIVE_TRACE(0x413FF0F7u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L413FF0F9;
L413FF0F9: FC_READER_NATIVE_TRACE(0x413FF0F9u,cpu,fp,flags); /* shl eax, 6 */ shift(R::Eax,0x6u,false);
 goto L413FF0FC;
L413FF0FC: FC_READER_NATIVE_TRACE(0x413FF0FCu,cpu,fp,flags); /* lea ecx, [eax + ecx*4] */ set(R::Ecx,(g(R::Eax)+g(R::Ecx)*0x4u));
 goto L413FF0FF;
L413FF0FF: FC_READER_NATIVE_TRACE(0x413FF0FFu,cpu,fp,flags); /* add ecx, dword ptr [0x424b1c98] */ {const U left=g(R::Ecx),right=load((0x424B1C98u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FF105;
L413FF105: FC_READER_NATIVE_TRACE(0x413FF105u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 2 */ store((g(R::Esi)+0x218u),0x2u,4u,true);
 goto L413FF10F;
L413FF10F: FC_READER_NATIVE_TRACE(0x413FF10Fu,cpu,fp,flags); /* mov dword ptr [esp + 4], edi */ store((g(R::Esp)+0x4u),g(R::Edi),4u,true);
 goto L413FF113;
L413FF113: FC_READER_NATIVE_TRACE(0x413FF113u,cpu,fp,flags); /* lea eax, [esi + 0x24] */ set(R::Eax,(g(R::Esi)+0x24u));
 goto L413FF116;
L413FF116: FC_READER_NATIVE_TRACE(0x413FF116u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF119;
L413FF119: FC_READER_NATIVE_TRACE(0x413FF119u,cpu,fp,flags); /* mov dword ptr [esp + 8], 0 */ store((g(R::Esp)+0x8u),0x0u,4u,true);
 goto L413FF121;
L413FF121: FC_READER_NATIVE_TRACE(0x413FF121u,cpu,fp,flags); /* call 0x414c3840 */ invoke(Algorithm::Collect,0x413FF121u);
 goto L413FF126;
L413FF126: FC_READER_NATIVE_TRACE(0x413FF126u,cpu,fp,flags); /* sub esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF129;
L413FF129: FC_READER_NATIVE_TRACE(0x413FF129u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x24] */ set(R::Ecx,load((g(R::Esi)+0x24u),4u,true));
 goto L413FF12C;
L413FF12C: FC_READER_NATIVE_TRACE(0x413FF12Cu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x28] */ set(R::Eax,load((g(R::Esi)+0x28u),4u,true));
 goto L413FF12F;
L413FF12F: FC_READER_NATIVE_TRACE(0x413FF12Fu,cpu,fp,flags); /* cmp ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax);compare(left,right,32);}
 goto L413FF131;
L413FF131: FC_READER_NATIVE_TRACE(0x413FF131u,cpu,fp,flags); /* mov edx, dword ptr [ebp + 0x14] */ set(R::Edx,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FF134;
L413FF134: FC_READER_NATIVE_TRACE(0x413FF134u,cpu,fp,flags); /* je 0x413ff168 */ if(equal())goto L413FF168;goto L413FF136;
L413FF136: FC_READER_NATIVE_TRACE(0x413FF136u,cpu,fp,flags); /* mov dword ptr [edx], 6 */ store((g(R::Edx)),0x6u,4u,false);
 goto L413FF13C;
L413FF13C: FC_READER_NATIVE_TRACE(0x413FF13Cu,cpu,fp,flags); /* mov edx, ecx */ cpu.reg(R::Edx)=cpu.reg(R::Ecx);
 goto L413FF13E;
L413FF13E: FC_READER_NATIVE_TRACE(0x413FF13Eu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x10] */ set(R::Ebx,load((g(R::Esi)+0x10u),4u,true));
 goto L413FF141;
L413FF141: FC_READER_NATIVE_TRACE(0x413FF141u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L413FF150;
L413FF150: FC_READER_NATIVE_TRACE(0x413FF150u,cpu,fp,flags); /* mov edi, dword ptr [edx] */ set(R::Edi,load((g(R::Edx)),4u,false));
 goto L413FF152;
L413FF152: FC_READER_NATIVE_TRACE(0x413FF152u,cpu,fp,flags); /* cmp dword ptr [edi + 0x14], 0 */ {const U left=load((g(R::Edi)+0x14u),4u,false),right=0x0u;compare(left,right,32);}
 goto L413FF156;
L413FF156: FC_READER_NATIVE_TRACE(0x413FF156u,cpu,fp,flags); /* jne 0x413ff712 */ if(!equal())goto L413FF712;goto L413FF15C;
L413FF15C: FC_READER_NATIVE_TRACE(0x413FF15Cu,cpu,fp,flags); /* add edx, 4 */ {const U left=g(R::Edx),right=0x4u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FF15F;
L413FF15F: FC_READER_NATIVE_TRACE(0x413FF15Fu,cpu,fp,flags); /* cmp edx, eax */ {const U left=g(R::Edx),right=g(R::Eax);compare(left,right,32);}
 goto L413FF161;
L413FF161: FC_READER_NATIVE_TRACE(0x413FF161u,cpu,fp,flags); /* jne 0x413ff150 */ if(!equal())goto L413FF150;goto L413FF163;
L413FF163: FC_READER_NATIVE_TRACE(0x413FF163u,cpu,fp,flags); /* jmp 0x413ff724 */ goto L413FF724;
L413FF168: FC_READER_NATIVE_TRACE(0x413FF168u,cpu,fp,flags); /* mov dword ptr [edx], 4 */ store((g(R::Edx)),0x4u,4u,false);
 goto L413FF16E;
L413FF16E: FC_READER_NATIVE_TRACE(0x413FF16Eu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x10] */ set(R::Ebx,load((g(R::Esi)+0x10u),4u,true));
 goto L413FF171;
L413FF171: FC_READER_NATIVE_TRACE(0x413FF171u,cpu,fp,flags); /* test byte ptr [ebx + 0xb0], 1 */ {const U left=load((g(R::Ebx)+0xB0u),1u,false),right=0x1u;logical(left&right,8);}
 goto L413FF178;
L413FF178: FC_READER_NATIVE_TRACE(0x413FF178u,cpu,fp,flags); /* je 0x413ff31d */ if(equal())goto L413FF31D;goto L413FF17E;
L413FF17E: FC_READER_NATIVE_TRACE(0x413FF17Eu,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x74] */ xmm_load((g(R::Ebx)+0x74u),0,4u,false,false);
 goto L413FF183;
L413FF183: FC_READER_NATIVE_TRACE(0x413FF183u,cpu,fp,flags); /* subss xmm0, dword ptr [ebx + 0x70] */ numeric(0x413FF183u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0x70u),false,4u);
 goto L413FF188;
L413FF188: FC_READER_NATIVE_TRACE(0x413FF188u,cpu,fp,flags); /* movss dword ptr [esi + 0x50], xmm0 */ xmm_store((g(R::Esi)+0x50u),0,4u,true,false);
 goto L413FF18D;
L413FF18D: FC_READER_NATIVE_TRACE(0x413FF18Du,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF192;
L413FF192: FC_READER_NATIVE_TRACE(0x413FF192u,cpu,fp,flags); /* lea edi, [esi + 0x18] */ set(R::Edi,(g(R::Esi)+0x18u));
 goto L413FF195;
L413FF195: FC_READER_NATIVE_TRACE(0x413FF195u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF198;
L413FF198: FC_READER_NATIVE_TRACE(0x413FF198u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF198u);
 goto L413FF19D;
L413FF19D: FC_READER_NATIVE_TRACE(0x413FF19Du,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),0,4u,true,false);
 goto L413FF1A2;
L413FF1A2: FC_READER_NATIVE_TRACE(0x413FF1A2u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF1A6;
L413FF1A6: FC_READER_NATIVE_TRACE(0x413FF1A6u,cpu,fp,flags); /* je 0x413ff1c0 */ if(equal())goto L413FF1C0;goto L413FF1A8;
L413FF1A8: FC_READER_NATIVE_TRACE(0x413FF1A8u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF1AD;
L413FF1AD: FC_READER_NATIVE_TRACE(0x413FF1ADu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF1B0;
L413FF1B0: FC_READER_NATIVE_TRACE(0x413FF1B0u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF1B0u);
 goto L413FF1B5;
L413FF1B5: FC_READER_NATIVE_TRACE(0x413FF1B5u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),1,4u,true,false);
 goto L413FF1BA;
L413FF1BA: FC_READER_NATIVE_TRACE(0x413FF1BAu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF1BE;
L413FF1BE: FC_READER_NATIVE_TRACE(0x413FF1BEu,cpu,fp,flags); /* jne 0x413ff1c3 */ if(!equal())goto L413FF1C3;goto L413FF1C0;
L413FF1C0: FC_READER_NATIVE_TRACE(0x413FF1C0u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF1C3;
L413FF1C3: FC_READER_NATIVE_TRACE(0x413FF1C3u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF1CB;
L413FF1CB: FC_READER_NATIVE_TRACE(0x413FF1CBu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF1D1;
L413FF1D1: FC_READER_NATIVE_TRACE(0x413FF1D1u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF1D4;
L413FF1D4: FC_READER_NATIVE_TRACE(0x413FF1D4u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF1D4u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF1D8;
L413FF1D8: FC_READER_NATIVE_TRACE(0x413FF1D8u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF1DD;
L413FF1DD: FC_READER_NATIVE_TRACE(0x413FF1DDu,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF1DDu);
 goto L413FF1E2;
L413FF1E2: FC_READER_NATIVE_TRACE(0x413FF1E2u,cpu,fp,flags); /* fstp dword ptr [esi + 0xa0] */ numeric(0x413FF1E2u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0xA0u),true);
 goto L413FF1E8;
L413FF1E8: FC_READER_NATIVE_TRACE(0x413FF1E8u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0xa0] */ xmm_load((g(R::Esi)+0xA0u),1,4u,true,false);
 goto L413FF1F0;
L413FF1F0: FC_READER_NATIVE_TRACE(0x413FF1F0u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),2,4u,false,false);
 goto L413FF1F8;
L413FF1F8: FC_READER_NATIVE_TRACE(0x413FF1F8u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x413FF1F8u,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF1FC;
L413FF1FC: FC_READER_NATIVE_TRACE(0x413FF1FCu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),0,4u,false,false);
 goto L413FF204;
L413FF204: FC_READER_NATIVE_TRACE(0x413FF204u,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x413FF204u,Op::CmpLtSs,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF209;
L413FF209: FC_READER_NATIVE_TRACE(0x413FF209u,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF20C;
L413FF20C: FC_READER_NATIVE_TRACE(0x413FF20Cu,cpu,fp,flags); /* andnps xmm0, xmm1 */ bit_register(0,1,Bits::AndNot);
 goto L413FF20F;
L413FF20F: FC_READER_NATIVE_TRACE(0x413FF20Fu,cpu,fp,flags); /* orps xmm0, xmm2 */ bit_register(0,2,Bits::Or);
 goto L413FF212;
L413FF212: FC_READER_NATIVE_TRACE(0x413FF212u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FF21A;
L413FF21A: FC_READER_NATIVE_TRACE(0x413FF21Au,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF21Au,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF21E;
L413FF21E: FC_READER_NATIVE_TRACE(0x413FF21Eu,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FF221;
L413FF221: FC_READER_NATIVE_TRACE(0x413FF221u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x413FF221u,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF22A;
L413FF22A: FC_READER_NATIVE_TRACE(0x413FF22Au,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF22D;
L413FF22D: FC_READER_NATIVE_TRACE(0x413FF22Du,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF230;
L413FF230: FC_READER_NATIVE_TRACE(0x413FF230u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF233;
L413FF233: FC_READER_NATIVE_TRACE(0x413FF233u,cpu,fp,flags); /* andps xmm2, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),2,Bits::And,false);
 goto L413FF23A;
L413FF23A: FC_READER_NATIVE_TRACE(0x413FF23Au,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x30], xmm2 */ xmm_store((g(R::Esi)+0x30u),2,16u,true,true);
 goto L413FF23E;
L413FF23E: FC_READER_NATIVE_TRACE(0x413FF23Eu,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x78] */ xmm_load((g(R::Ebx)+0x78u),0,4u,false,false);
 goto L413FF243;
L413FF243: FC_READER_NATIVE_TRACE(0x413FF243u,cpu,fp,flags); /* subss xmm0, dword ptr [ebx + 0x70] */ numeric(0x413FF243u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0x70u),false,4u);
 goto L413FF248;
L413FF248: FC_READER_NATIVE_TRACE(0x413FF248u,cpu,fp,flags); /* movss dword ptr [esi + 0x50], xmm0 */ xmm_store((g(R::Esi)+0x50u),0,4u,true,false);
 goto L413FF24D;
L413FF24D: FC_READER_NATIVE_TRACE(0x413FF24Du,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF252;
L413FF252: FC_READER_NATIVE_TRACE(0x413FF252u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF255;
L413FF255: FC_READER_NATIVE_TRACE(0x413FF255u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF255u);
 goto L413FF25A;
L413FF25A: FC_READER_NATIVE_TRACE(0x413FF25Au,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),0,4u,true,false);
 goto L413FF25F;
L413FF25F: FC_READER_NATIVE_TRACE(0x413FF25Fu,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF263;
L413FF263: FC_READER_NATIVE_TRACE(0x413FF263u,cpu,fp,flags); /* je 0x413ff27d */ if(equal())goto L413FF27D;goto L413FF265;
L413FF265: FC_READER_NATIVE_TRACE(0x413FF265u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF26A;
L413FF26A: FC_READER_NATIVE_TRACE(0x413FF26Au,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF26D;
L413FF26D: FC_READER_NATIVE_TRACE(0x413FF26Du,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF26Du);
 goto L413FF272;
L413FF272: FC_READER_NATIVE_TRACE(0x413FF272u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),1,4u,true,false);
 goto L413FF277;
L413FF277: FC_READER_NATIVE_TRACE(0x413FF277u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF27B;
L413FF27B: FC_READER_NATIVE_TRACE(0x413FF27Bu,cpu,fp,flags); /* jne 0x413ff280 */ if(!equal())goto L413FF280;goto L413FF27D;
L413FF27D: FC_READER_NATIVE_TRACE(0x413FF27Du,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF280;
L413FF280: FC_READER_NATIVE_TRACE(0x413FF280u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF288;
L413FF288: FC_READER_NATIVE_TRACE(0x413FF288u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF28E;
L413FF28E: FC_READER_NATIVE_TRACE(0x413FF28Eu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF291;
L413FF291: FC_READER_NATIVE_TRACE(0x413FF291u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF291u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF295;
L413FF295: FC_READER_NATIVE_TRACE(0x413FF295u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF29A;
L413FF29A: FC_READER_NATIVE_TRACE(0x413FF29Au,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF29Au);
 goto L413FF29F;
L413FF29F: FC_READER_NATIVE_TRACE(0x413FF29Fu,cpu,fp,flags); /* fstp dword ptr [esi + 0x9c] */ numeric(0x413FF29Fu,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x9Cu),true);
 goto L413FF2A5;
L413FF2A5: FC_READER_NATIVE_TRACE(0x413FF2A5u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x9c] */ xmm_load((g(R::Esi)+0x9Cu),0,4u,true,false);
 goto L413FF2AD;
L413FF2AD: FC_READER_NATIVE_TRACE(0x413FF2ADu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),1,4u,false,false);
 goto L413FF2B5;
L413FF2B5: FC_READER_NATIVE_TRACE(0x413FF2B5u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF2B5u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF2B9;
L413FF2B9: FC_READER_NATIVE_TRACE(0x413FF2B9u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FF2C1;
L413FF2C1: FC_READER_NATIVE_TRACE(0x413FF2C1u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FF2C1u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF2C6;
L413FF2C6: FC_READER_NATIVE_TRACE(0x413FF2C6u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF2C9;
L413FF2C9: FC_READER_NATIVE_TRACE(0x413FF2C9u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF2CC;
L413FF2CC: FC_READER_NATIVE_TRACE(0x413FF2CCu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF2CF;
L413FF2CF: FC_READER_NATIVE_TRACE(0x413FF2CFu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),0,4u,false,false);
 goto L413FF2D7;
L413FF2D7: FC_READER_NATIVE_TRACE(0x413FF2D7u,cpu,fp,flags); /* addss xmm0, xmm2 */ numeric(0x413FF2D7u,Op::Addss,0u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FF2DB;
L413FF2DB: FC_READER_NATIVE_TRACE(0x413FF2DBu,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FF2DE;
L413FF2DE: FC_READER_NATIVE_TRACE(0x413FF2DEu,cpu,fp,flags); /* cmpltss xmm1, dword ptr [0x4206cddc] */ numeric(0x413FF2DEu,Op::CmpLtSs,1u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF2E7;
L413FF2E7: FC_READER_NATIVE_TRACE(0x413FF2E7u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FF2EA;
L413FF2EA: FC_READER_NATIVE_TRACE(0x413FF2EAu,cpu,fp,flags); /* andnps xmm1, xmm2 */ bit_register(1,2,Bits::AndNot);
 goto L413FF2ED;
L413FF2ED: FC_READER_NATIVE_TRACE(0x413FF2EDu,cpu,fp,flags); /* orps xmm1, xmm0 */ bit_register(1,0,Bits::Or);
 goto L413FF2F0;
L413FF2F0: FC_READER_NATIVE_TRACE(0x413FF2F0u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),0,16u,false,true);
 goto L413FF2F7;
L413FF2F7: FC_READER_NATIVE_TRACE(0x413FF2F7u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L413FF2FA;
L413FF2FA: FC_READER_NATIVE_TRACE(0x413FF2FAu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esi + 0x30] */ xmm_load((g(R::Esi)+0x30u),3,16u,true,true);
 goto L413FF2FE;
L413FF2FE: FC_READER_NATIVE_TRACE(0x413FF2FEu,cpu,fp,flags); /* movaps xmm2, xmm3 */ fp.copy_field(xmm(2),0,xmm(3),0,16);
 goto L413FF301;
L413FF301: FC_READER_NATIVE_TRACE(0x413FF301u,cpu,fp,flags); /* subss xmm2, xmm1 */ numeric(0x413FF301u,Op::Subss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF305;
L413FF305: FC_READER_NATIVE_TRACE(0x413FF305u,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF307;
L413FF307: FC_READER_NATIVE_TRACE(0x413FF307u,cpu,fp,flags); /* ucomiss xmm3, xmm1 */ numeric(0x413FF307u,Op::Ucomiss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF30A;
L413FF30A: FC_READER_NATIVE_TRACE(0x413FF30Au,cpu,fp,flags); /* setbe al */ cpu.reg(R::Eax).write_masked(0xFFu,(below_equal()?1u:0u));
 goto L413FF30D;
L413FF30D: FC_READER_NATIVE_TRACE(0x413FF30Du,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF310;
L413FF310: FC_READER_NATIVE_TRACE(0x413FF310u,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4205ac84] */ numeric(0x413FF310u,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4205AC84u),false,4u);
 goto L413FF317;
L413FF317: FC_READER_NATIVE_TRACE(0x413FF317u,cpu,fp,flags); /* ja 0x413ff773 */ if(above())goto L413FF773;goto L413FF31D;
L413FF31D: FC_READER_NATIVE_TRACE(0x413FF31Du,cpu,fp,flags); /* mov eax, dword ptr [0x424afd68] */ set(R::Eax,load((0x424AFD68u),4u,false));
 goto L413FF322;
L413FF322: FC_READER_NATIVE_TRACE(0x413FF322u,cpu,fp,flags); /* mov edi, dword ptr [eax] */ set(R::Edi,load((g(R::Eax)),4u,false));
 goto L413FF324;
L413FF324: FC_READER_NATIVE_TRACE(0x413FF324u,cpu,fp,flags); /* test edi, edi */ {const U left=g(R::Edi),right=g(R::Edi);logical(left&right,32);}
 goto L413FF326;
L413FF326: FC_READER_NATIVE_TRACE(0x413FF326u,cpu,fp,flags); /* je 0x413ff361 */ if(equal())goto L413FF361;goto L413FF328;
L413FF328: FC_READER_NATIVE_TRACE(0x413FF328u,cpu,fp,flags); /* cmp edi, 0x3ffff */ {const U left=g(R::Edi),right=0x3FFFFu;compare(left,right,32);}
 goto L413FF32E;
L413FF32E: FC_READER_NATIVE_TRACE(0x413FF32Eu,cpu,fp,flags); /* ja 0x413ff361 */ if(!(above()))unsupported("reader opaque alternative at413FF32E");goto L413FF361;
L413FF361: FC_READER_NATIVE_TRACE(0x413FF361u,cpu,fp,flags); /* mov eax, dword ptr [0x424fd7ac] */ set(R::Eax,load((0x424FD7ACu),4u,false));
 goto L413FF366;
L413FF366: FC_READER_NATIVE_TRACE(0x413FF366u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L413FF36C;
L413FF36C: FC_READER_NATIVE_TRACE(0x413FF36Cu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413FF36Cu));
 goto L413FF373;
L413FF373: FC_READER_NATIVE_TRACE(0x413FF373u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L413FF376;
L413FF376: FC_READER_NATIVE_TRACE(0x413FF376u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L413FF37C;
L413FF37C: FC_READER_NATIVE_TRACE(0x413FF37Cu,cpu,fp,flags); /* jg 0x413ffc2f */ if(greater())goto L413FFC2F;goto L413FF382;
L413FF382: FC_READER_NATIVE_TRACE(0x413FF382u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4b24] */ set(R::Eax,load((0x424F4B24u),4u,false));
 goto L413FF387;
L413FF387: FC_READER_NATIVE_TRACE(0x413FF387u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx] */ xmm_load((g(R::Ebx)),0,4u,false,false);
 goto L413FF38B;
L413FF38B: FC_READER_NATIVE_TRACE(0x413FF38Bu,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 4] */ xmm_load((g(R::Ebx)+0x4u),1,4u,false,false);
 goto L413FF390;
L413FF390: FC_READER_NATIVE_TRACE(0x413FF390u,cpu,fp,flags); /* subss xmm0, dword ptr [eax + edi] */ numeric(0x413FF390u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Eax)+g(R::Edi)),false,4u);
 goto L413FF395;
L413FF395: FC_READER_NATIVE_TRACE(0x413FF395u,cpu,fp,flags); /* subss xmm1, dword ptr [eax + edi + 4] */ numeric(0x413FF395u,Op::Subss,1u,0u,Kind::CapturedMemory,(g(R::Eax)+g(R::Edi)+0x4u),false,4u);
 goto L413FF39B;
L413FF39B: FC_READER_NATIVE_TRACE(0x413FF39Bu,cpu,fp,flags); /* cvtss2sd xmm0, xmm0 */ numeric(0x413FF39Bu,Op::Cvtss2sd,0u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF39F;
L413FF39F: FC_READER_NATIVE_TRACE(0x413FF39Fu,cpu,fp,flags); /* cvtss2sd xmm1, xmm1 */ numeric(0x413FF39Fu,Op::Cvtss2sd,1u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF3A3;
L413FF3A3: FC_READER_NATIVE_TRACE(0x413FF3A3u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF3A9;
L413FF3A9: FC_READER_NATIVE_TRACE(0x413FF3A9u,cpu,fp,flags); /* movsd qword ptr [esp], xmm1 */ xmm_store((g(R::Esp)),1,8u,true,false);
 goto L413FF3AE;
L413FF3AE: FC_READER_NATIVE_TRACE(0x413FF3AEu,cpu,fp,flags); /* call 0x4202f7d0 */ invoke(Algorithm::Atan2,0x413FF3AEu);
 goto L413FF3B3;
L413FF3B3: FC_READER_NATIVE_TRACE(0x413FF3B3u,cpu,fp,flags); /* fstp dword ptr [esi + 0x98] */ numeric(0x413FF3B3u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x98u),true);
 goto L413FF3B9;
L413FF3B9: FC_READER_NATIVE_TRACE(0x413FF3B9u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x98] */ xmm_load((g(R::Esi)+0x98u),0,4u,true,false);
 goto L413FF3C1;
L413FF3C1: FC_READER_NATIVE_TRACE(0x413FF3C1u,cpu,fp,flags); /* mulss xmm0, dword ptr [0x4206cee0] */ numeric(0x413FF3C1u,Op::Mulss,0u,0u,Kind::CapturedMemory,(0x4206CEE0u),false,4u);
 goto L413FF3C9;
L413FF3C9: FC_READER_NATIVE_TRACE(0x413FF3C9u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x78] */ xmm_load((g(R::Ebx)+0x78u),1,4u,false,false);
 goto L413FF3CE;
L413FF3CE: FC_READER_NATIVE_TRACE(0x413FF3CEu,cpu,fp,flags); /* movss dword ptr [esi + 0x50], xmm0 */ xmm_store((g(R::Esi)+0x50u),0,4u,true,false);
 goto L413FF3D3;
L413FF3D3: FC_READER_NATIVE_TRACE(0x413FF3D3u,cpu,fp,flags); /* subss xmm1, xmm0 */ numeric(0x413FF3D3u,Op::Subss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF3D7;
L413FF3D7: FC_READER_NATIVE_TRACE(0x413FF3D7u,cpu,fp,flags); /* movss dword ptr [esi + 0x10], xmm1 */ xmm_store((g(R::Esi)+0x10u),1,4u,true,false);
 goto L413FF3DC;
L413FF3DC: FC_READER_NATIVE_TRACE(0x413FF3DCu,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm1 */ xmm_store((g(R::Esi)+0x18u),1,4u,true,false);
 goto L413FF3E1;
L413FF3E1: FC_READER_NATIVE_TRACE(0x413FF3E1u,cpu,fp,flags); /* lea edi, [esi + 0x18] */ set(R::Edi,(g(R::Esi)+0x18u));
 goto L413FF3E4;
L413FF3E4: FC_READER_NATIVE_TRACE(0x413FF3E4u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF3E7;
L413FF3E7: FC_READER_NATIVE_TRACE(0x413FF3E7u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF3E7u);
 goto L413FF3EC;
L413FF3EC: FC_READER_NATIVE_TRACE(0x413FF3ECu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF3F1;
L413FF3F1: FC_READER_NATIVE_TRACE(0x413FF3F1u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF3F5;
L413FF3F5: FC_READER_NATIVE_TRACE(0x413FF3F5u,cpu,fp,flags); /* je 0x413ff40f */ if(equal())goto L413FF40F;goto L413FF3F7;
L413FF3F7: FC_READER_NATIVE_TRACE(0x413FF3F7u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF3FC;
L413FF3FC: FC_READER_NATIVE_TRACE(0x413FF3FCu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF3FF;
L413FF3FF: FC_READER_NATIVE_TRACE(0x413FF3FFu,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF3FFu);
 goto L413FF404;
L413FF404: FC_READER_NATIVE_TRACE(0x413FF404u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),1,4u,true,false);
 goto L413FF409;
L413FF409: FC_READER_NATIVE_TRACE(0x413FF409u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF40D;
L413FF40D: FC_READER_NATIVE_TRACE(0x413FF40Du,cpu,fp,flags); /* jne 0x413ff412 */ if(!equal())goto L413FF412;goto L413FF40F;
L413FF40F: FC_READER_NATIVE_TRACE(0x413FF40Fu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF412;
L413FF412: FC_READER_NATIVE_TRACE(0x413FF412u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF41A;
L413FF41A: FC_READER_NATIVE_TRACE(0x413FF41Au,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF420;
L413FF420: FC_READER_NATIVE_TRACE(0x413FF420u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF423;
L413FF423: FC_READER_NATIVE_TRACE(0x413FF423u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF423u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF427;
L413FF427: FC_READER_NATIVE_TRACE(0x413FF427u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF42C;
L413FF42C: FC_READER_NATIVE_TRACE(0x413FF42Cu,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF42Cu);
 goto L413FF431;
L413FF431: FC_READER_NATIVE_TRACE(0x413FF431u,cpu,fp,flags); /* fstp dword ptr [esi + 0x94] */ numeric(0x413FF431u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x94u),true);
 goto L413FF437;
L413FF437: FC_READER_NATIVE_TRACE(0x413FF437u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x94] */ xmm_load((g(R::Esi)+0x94u),1,4u,true,false);
 goto L413FF43F;
L413FF43F: FC_READER_NATIVE_TRACE(0x413FF43Fu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),2,4u,false,false);
 goto L413FF447;
L413FF447: FC_READER_NATIVE_TRACE(0x413FF447u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x413FF447u,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF44B;
L413FF44B: FC_READER_NATIVE_TRACE(0x413FF44Bu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),0,4u,false,false);
 goto L413FF453;
L413FF453: FC_READER_NATIVE_TRACE(0x413FF453u,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x413FF453u,Op::CmpLtSs,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF458;
L413FF458: FC_READER_NATIVE_TRACE(0x413FF458u,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF45B;
L413FF45B: FC_READER_NATIVE_TRACE(0x413FF45Bu,cpu,fp,flags); /* andnps xmm0, xmm1 */ bit_register(0,1,Bits::AndNot);
 goto L413FF45E;
L413FF45E: FC_READER_NATIVE_TRACE(0x413FF45Eu,cpu,fp,flags); /* orps xmm0, xmm2 */ bit_register(0,2,Bits::Or);
 goto L413FF461;
L413FF461: FC_READER_NATIVE_TRACE(0x413FF461u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FF469;
L413FF469: FC_READER_NATIVE_TRACE(0x413FF469u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF469u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF46D;
L413FF46D: FC_READER_NATIVE_TRACE(0x413FF46Du,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FF470;
L413FF470: FC_READER_NATIVE_TRACE(0x413FF470u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x413FF470u,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF479;
L413FF479: FC_READER_NATIVE_TRACE(0x413FF479u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF47C;
L413FF47C: FC_READER_NATIVE_TRACE(0x413FF47Cu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF47F;
L413FF47F: FC_READER_NATIVE_TRACE(0x413FF47Fu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF482;
L413FF482: FC_READER_NATIVE_TRACE(0x413FF482u,cpu,fp,flags); /* andps xmm2, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),2,Bits::And,false);
 goto L413FF489;
L413FF489: FC_READER_NATIVE_TRACE(0x413FF489u,cpu,fp,flags); /* mov edx, 2 */ set(R::Edx,0x2u);
 goto L413FF48E;
L413FF48E: FC_READER_NATIVE_TRACE(0x413FF48Eu,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4206cee8] */ numeric(0x413FF48Eu,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4206CEE8u),false,4u);
 goto L413FF495;
L413FF495: FC_READER_NATIVE_TRACE(0x413FF495u,cpu,fp,flags); /* jb 0x413ffb34 */ if(below())goto L413FFB34;goto L413FF49B;
L413FF49B: FC_READER_NATIVE_TRACE(0x413FF49Bu,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x74] */ xmm_load((g(R::Ebx)+0x74u),0,4u,false,false);
 goto L413FF4A0;
L413FF4A0: FC_READER_NATIVE_TRACE(0x413FF4A0u,cpu,fp,flags); /* subss xmm0, dword ptr [esi + 0x50] */ numeric(0x413FF4A0u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Esi)+0x50u),true,4u);
 goto L413FF4A5;
L413FF4A5: FC_READER_NATIVE_TRACE(0x413FF4A5u,cpu,fp,flags); /* movss dword ptr [esi + 0x10], xmm0 */ xmm_store((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF4AA;
L413FF4AA: FC_READER_NATIVE_TRACE(0x413FF4AAu,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF4AF;
L413FF4AF: FC_READER_NATIVE_TRACE(0x413FF4AFu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF4B2;
L413FF4B2: FC_READER_NATIVE_TRACE(0x413FF4B2u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF4B2u);
 goto L413FF4B7;
L413FF4B7: FC_READER_NATIVE_TRACE(0x413FF4B7u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF4BC;
L413FF4BC: FC_READER_NATIVE_TRACE(0x413FF4BCu,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF4C0;
L413FF4C0: FC_READER_NATIVE_TRACE(0x413FF4C0u,cpu,fp,flags); /* je 0x413ff4da */ if(equal())goto L413FF4DA;goto L413FF4C2;
L413FF4C2: FC_READER_NATIVE_TRACE(0x413FF4C2u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF4C7;
L413FF4C7: FC_READER_NATIVE_TRACE(0x413FF4C7u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF4CA;
L413FF4CA: FC_READER_NATIVE_TRACE(0x413FF4CAu,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF4CAu);
 goto L413FF4CF;
L413FF4CF: FC_READER_NATIVE_TRACE(0x413FF4CFu,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),1,4u,true,false);
 goto L413FF4D4;
L413FF4D4: FC_READER_NATIVE_TRACE(0x413FF4D4u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF4D8;
L413FF4D8: FC_READER_NATIVE_TRACE(0x413FF4D8u,cpu,fp,flags); /* jne 0x413ff4dd */ if(!equal())goto L413FF4DD;goto L413FF4DA;
L413FF4DA: FC_READER_NATIVE_TRACE(0x413FF4DAu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF4DD;
L413FF4DD: FC_READER_NATIVE_TRACE(0x413FF4DDu,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF4E5;
L413FF4E5: FC_READER_NATIVE_TRACE(0x413FF4E5u,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF4EB;
L413FF4EB: FC_READER_NATIVE_TRACE(0x413FF4EBu,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF4EE;
L413FF4EE: FC_READER_NATIVE_TRACE(0x413FF4EEu,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF4EEu,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF4F2;
L413FF4F2: FC_READER_NATIVE_TRACE(0x413FF4F2u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF4F7;
L413FF4F7: FC_READER_NATIVE_TRACE(0x413FF4F7u,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF4F7u);
 goto L413FF4FC;
L413FF4FC: FC_READER_NATIVE_TRACE(0x413FF4FCu,cpu,fp,flags); /* fstp dword ptr [esi + 0x90] */ numeric(0x413FF4FCu,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x90u),true);
 goto L413FF502;
L413FF502: FC_READER_NATIVE_TRACE(0x413FF502u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x90] */ xmm_load((g(R::Esi)+0x90u),1,4u,true,false);
 goto L413FF50A;
L413FF50A: FC_READER_NATIVE_TRACE(0x413FF50Au,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),2,4u,false,false);
 goto L413FF512;
L413FF512: FC_READER_NATIVE_TRACE(0x413FF512u,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x413FF512u,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF516;
L413FF516: FC_READER_NATIVE_TRACE(0x413FF516u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),0,4u,false,false);
 goto L413FF51E;
L413FF51E: FC_READER_NATIVE_TRACE(0x413FF51Eu,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x413FF51Eu,Op::CmpLtSs,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF523;
L413FF523: FC_READER_NATIVE_TRACE(0x413FF523u,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF526;
L413FF526: FC_READER_NATIVE_TRACE(0x413FF526u,cpu,fp,flags); /* andnps xmm0, xmm1 */ bit_register(0,1,Bits::AndNot);
 goto L413FF529;
L413FF529: FC_READER_NATIVE_TRACE(0x413FF529u,cpu,fp,flags); /* orps xmm0, xmm2 */ bit_register(0,2,Bits::Or);
 goto L413FF52C;
L413FF52C: FC_READER_NATIVE_TRACE(0x413FF52Cu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FF534;
L413FF534: FC_READER_NATIVE_TRACE(0x413FF534u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF534u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF538;
L413FF538: FC_READER_NATIVE_TRACE(0x413FF538u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FF53B;
L413FF53B: FC_READER_NATIVE_TRACE(0x413FF53Bu,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x413FF53Bu,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF544;
L413FF544: FC_READER_NATIVE_TRACE(0x413FF544u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF547;
L413FF547: FC_READER_NATIVE_TRACE(0x413FF547u,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF54A;
L413FF54A: FC_READER_NATIVE_TRACE(0x413FF54Au,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF54D;
L413FF54D: FC_READER_NATIVE_TRACE(0x413FF54Du,cpu,fp,flags); /* andps xmm2, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),2,Bits::And,false);
 goto L413FF554;
L413FF554: FC_READER_NATIVE_TRACE(0x413FF554u,cpu,fp,flags); /* mov edx, 1 */ set(R::Edx,0x1u);
 goto L413FF559;
L413FF559: FC_READER_NATIVE_TRACE(0x413FF559u,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4206cee8] */ numeric(0x413FF559u,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4206CEE8u),false,4u);
 goto L413FF560;
L413FF560: FC_READER_NATIVE_TRACE(0x413FF560u,cpu,fp,flags); /* jb 0x413ffb34 */ if(below())goto L413FFB34;goto L413FF566;
L413FF566: FC_READER_NATIVE_TRACE(0x413FF566u,cpu,fp,flags); /* test byte ptr [ebx + 0xb0], 1 */ {const U left=load((g(R::Ebx)+0xB0u),1u,false),right=0x1u;logical(left&right,8);}
 goto L413FF56D;
L413FF56D: FC_READER_NATIVE_TRACE(0x413FF56Du,cpu,fp,flags); /* jne 0x413ff70b */ if(!equal())goto L413FF70B;goto L413FF573;
L413FF573: FC_READER_NATIVE_TRACE(0x413FF573u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x74] */ xmm_load((g(R::Ebx)+0x74u),0,4u,false,false);
 goto L413FF578;
L413FF578: FC_READER_NATIVE_TRACE(0x413FF578u,cpu,fp,flags); /* subss xmm0, dword ptr [ebx + 0x70] */ numeric(0x413FF578u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0x70u),false,4u);
 goto L413FF57D;
L413FF57D: FC_READER_NATIVE_TRACE(0x413FF57Du,cpu,fp,flags); /* movss dword ptr [esi + 0x10], xmm0 */ xmm_store((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF582;
L413FF582: FC_READER_NATIVE_TRACE(0x413FF582u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF587;
L413FF587: FC_READER_NATIVE_TRACE(0x413FF587u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF58A;
L413FF58A: FC_READER_NATIVE_TRACE(0x413FF58Au,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF58Au);
 goto L413FF58F;
L413FF58F: FC_READER_NATIVE_TRACE(0x413FF58Fu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF594;
L413FF594: FC_READER_NATIVE_TRACE(0x413FF594u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF598;
L413FF598: FC_READER_NATIVE_TRACE(0x413FF598u,cpu,fp,flags); /* je 0x413ff5b2 */ if(equal())goto L413FF5B2;goto L413FF59A;
L413FF59A: FC_READER_NATIVE_TRACE(0x413FF59Au,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF59F;
L413FF59F: FC_READER_NATIVE_TRACE(0x413FF59Fu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF5A2;
L413FF5A2: FC_READER_NATIVE_TRACE(0x413FF5A2u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF5A2u);
 goto L413FF5A7;
L413FF5A7: FC_READER_NATIVE_TRACE(0x413FF5A7u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),1,4u,true,false);
 goto L413FF5AC;
L413FF5AC: FC_READER_NATIVE_TRACE(0x413FF5ACu,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF5B0;
L413FF5B0: FC_READER_NATIVE_TRACE(0x413FF5B0u,cpu,fp,flags); /* jne 0x413ff5b5 */ if(!equal())goto L413FF5B5;goto L413FF5B2;
L413FF5B2: FC_READER_NATIVE_TRACE(0x413FF5B2u,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF5B5;
L413FF5B5: FC_READER_NATIVE_TRACE(0x413FF5B5u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF5BD;
L413FF5BD: FC_READER_NATIVE_TRACE(0x413FF5BDu,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF5C3;
L413FF5C3: FC_READER_NATIVE_TRACE(0x413FF5C3u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF5C6;
L413FF5C6: FC_READER_NATIVE_TRACE(0x413FF5C6u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF5C6u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF5CA;
L413FF5CA: FC_READER_NATIVE_TRACE(0x413FF5CAu,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF5CF;
L413FF5CF: FC_READER_NATIVE_TRACE(0x413FF5CFu,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF5CFu);
 goto L413FF5D4;
L413FF5D4: FC_READER_NATIVE_TRACE(0x413FF5D4u,cpu,fp,flags); /* fstp dword ptr [esi + 0x8c] */ numeric(0x413FF5D4u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x8Cu),true);
 goto L413FF5DA;
L413FF5DA: FC_READER_NATIVE_TRACE(0x413FF5DAu,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x8c] */ xmm_load((g(R::Esi)+0x8Cu),1,4u,true,false);
 goto L413FF5E2;
L413FF5E2: FC_READER_NATIVE_TRACE(0x413FF5E2u,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),2,4u,false,false);
 goto L413FF5EA;
L413FF5EA: FC_READER_NATIVE_TRACE(0x413FF5EAu,cpu,fp,flags); /* addss xmm2, xmm1 */ numeric(0x413FF5EAu,Op::Addss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF5EE;
L413FF5EE: FC_READER_NATIVE_TRACE(0x413FF5EEu,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),0,4u,false,false);
 goto L413FF5F6;
L413FF5F6: FC_READER_NATIVE_TRACE(0x413FF5F6u,cpu,fp,flags); /* cmpltss xmm0, xmm1 */ numeric(0x413FF5F6u,Op::CmpLtSs,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF5FB;
L413FF5FB: FC_READER_NATIVE_TRACE(0x413FF5FBu,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF5FE;
L413FF5FE: FC_READER_NATIVE_TRACE(0x413FF5FEu,cpu,fp,flags); /* andnps xmm0, xmm1 */ bit_register(0,1,Bits::AndNot);
 goto L413FF601;
L413FF601: FC_READER_NATIVE_TRACE(0x413FF601u,cpu,fp,flags); /* orps xmm0, xmm2 */ bit_register(0,2,Bits::Or);
 goto L413FF604;
L413FF604: FC_READER_NATIVE_TRACE(0x413FF604u,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),1,4u,false,false);
 goto L413FF60C;
L413FF60C: FC_READER_NATIVE_TRACE(0x413FF60Cu,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF60Cu,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF610;
L413FF610: FC_READER_NATIVE_TRACE(0x413FF610u,cpu,fp,flags); /* movaps xmm2, xmm0 */ fp.copy_field(xmm(2),0,xmm(0),0,16);
 goto L413FF613;
L413FF613: FC_READER_NATIVE_TRACE(0x413FF613u,cpu,fp,flags); /* cmpltss xmm2, dword ptr [0x4206cddc] */ numeric(0x413FF613u,Op::CmpLtSs,2u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF61C;
L413FF61C: FC_READER_NATIVE_TRACE(0x413FF61Cu,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF61F;
L413FF61F: FC_READER_NATIVE_TRACE(0x413FF61Fu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF622;
L413FF622: FC_READER_NATIVE_TRACE(0x413FF622u,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF625;
L413FF625: FC_READER_NATIVE_TRACE(0x413FF625u,cpu,fp,flags); /* andps xmm2, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),2,Bits::And,false);
 goto L413FF62C;
L413FF62C: FC_READER_NATIVE_TRACE(0x413FF62Cu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x50], xmm2 */ xmm_store((g(R::Esi)+0x50u),2,16u,true,true);
 goto L413FF630;
L413FF630: FC_READER_NATIVE_TRACE(0x413FF630u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x78] */ xmm_load((g(R::Ebx)+0x78u),0,4u,false,false);
 goto L413FF635;
L413FF635: FC_READER_NATIVE_TRACE(0x413FF635u,cpu,fp,flags); /* subss xmm0, dword ptr [ebx + 0x70] */ numeric(0x413FF635u,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0x70u),false,4u);
 goto L413FF63A;
L413FF63A: FC_READER_NATIVE_TRACE(0x413FF63Au,cpu,fp,flags); /* movss dword ptr [esi + 0x10], xmm0 */ xmm_store((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF63F;
L413FF63F: FC_READER_NATIVE_TRACE(0x413FF63Fu,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF644;
L413FF644: FC_READER_NATIVE_TRACE(0x413FF644u,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF647;
L413FF647: FC_READER_NATIVE_TRACE(0x413FF647u,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF647u);
 goto L413FF64C;
L413FF64C: FC_READER_NATIVE_TRACE(0x413FF64Cu,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),0,4u,true,false);
 goto L413FF651;
L413FF651: FC_READER_NATIVE_TRACE(0x413FF651u,cpu,fp,flags); /* cmp ax, 2 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x2u;compare(left,right,16);}
 goto L413FF655;
L413FF655: FC_READER_NATIVE_TRACE(0x413FF655u,cpu,fp,flags); /* je 0x413ff66f */ if(equal())goto L413FF66F;goto L413FF657;
L413FF657: FC_READER_NATIVE_TRACE(0x413FF657u,cpu,fp,flags); /* movss dword ptr [esi + 0x18], xmm0 */ xmm_store((g(R::Esi)+0x18u),0,4u,true,false);
 goto L413FF65C;
L413FF65C: FC_READER_NATIVE_TRACE(0x413FF65Cu,cpu,fp,flags); /* mov dword ptr [esp], edi */ store((g(R::Esp)),g(R::Edi),4u,true);
 goto L413FF65F;
L413FF65F: FC_READER_NATIVE_TRACE(0x413FF65Fu,cpu,fp,flags); /* call 0x42026d1b */ classify(0x413FF65Fu);
 goto L413FF664;
L413FF664: FC_READER_NATIVE_TRACE(0x413FF664u,cpu,fp,flags); /* movss xmm1, dword ptr [esi + 0x10] */ xmm_load((g(R::Esi)+0x10u),1,4u,true,false);
 goto L413FF669;
L413FF669: FC_READER_NATIVE_TRACE(0x413FF669u,cpu,fp,flags); /* cmp ax, 1 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFFFu)),right=0x1u;compare(left,right,16);}
 goto L413FF66D;
L413FF66D: FC_READER_NATIVE_TRACE(0x413FF66Du,cpu,fp,flags); /* jne 0x413ff672 */ if(!equal())goto L413FF672;goto L413FF66F;
L413FF66F: FC_READER_NATIVE_TRACE(0x413FF66Fu,cpu,fp,flags); /* xorps xmm1, xmm1 */ bit_register(1,1,Bits::Xor);
 goto L413FF672;
L413FF672: FC_READER_NATIVE_TRACE(0x413FF672u,cpu,fp,flags); /* movsd xmm0, qword ptr [0x4206cdc8] */ xmm_load((0x4206CDC8u),0,8u,false,false);
 goto L413FF67A;
L413FF67A: FC_READER_NATIVE_TRACE(0x413FF67Au,cpu,fp,flags); /* movsd qword ptr [esp + 8], xmm0 */ xmm_store((g(R::Esp)+0x8u),0,8u,true,false);
 goto L413FF680;
L413FF680: FC_READER_NATIVE_TRACE(0x413FF680u,cpu,fp,flags); /* xorps xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FF683;
L413FF683: FC_READER_NATIVE_TRACE(0x413FF683u,cpu,fp,flags); /* cvtss2sd xmm0, xmm1 */ numeric(0x413FF683u,Op::Cvtss2sd,0u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF687;
L413FF687: FC_READER_NATIVE_TRACE(0x413FF687u,cpu,fp,flags); /* movsd qword ptr [esp], xmm0 */ xmm_store((g(R::Esp)),0,8u,true,false);
 goto L413FF68C;
L413FF68C: FC_READER_NATIVE_TRACE(0x413FF68Cu,cpu,fp,flags); /* call 0x42031040 */ invoke(Algorithm::Fmod,0x413FF68Cu);
 goto L413FF691;
L413FF691: FC_READER_NATIVE_TRACE(0x413FF691u,cpu,fp,flags); /* fstp dword ptr [esi + 0x88] */ numeric(0x413FF691u,Op::Fstp32,0,0,Kind::None,(g(R::Esi)+0x88u),true);
 goto L413FF697;
L413FF697: FC_READER_NATIVE_TRACE(0x413FF697u,cpu,fp,flags); /* movss xmm0, dword ptr [esi + 0x88] */ xmm_load((g(R::Esi)+0x88u),0,4u,true,false);
 goto L413FF69F;
L413FF69F: FC_READER_NATIVE_TRACE(0x413FF69Fu,cpu,fp,flags); /* movss xmm1, dword ptr [0x4206cdd0] */ xmm_load((0x4206CDD0u),1,4u,false,false);
 goto L413FF6A7;
L413FF6A7: FC_READER_NATIVE_TRACE(0x413FF6A7u,cpu,fp,flags); /* addss xmm1, xmm0 */ numeric(0x413FF6A7u,Op::Addss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF6AB;
L413FF6AB: FC_READER_NATIVE_TRACE(0x413FF6ABu,cpu,fp,flags); /* movss xmm2, dword ptr [0x4206cdd4] */ xmm_load((0x4206CDD4u),2,4u,false,false);
 goto L413FF6B3;
L413FF6B3: FC_READER_NATIVE_TRACE(0x413FF6B3u,cpu,fp,flags); /* cmpltss xmm2, xmm0 */ numeric(0x413FF6B3u,Op::CmpLtSs,2u,0u,Kind::XmmRegister,0u,false,4u);
 goto L413FF6B8;
L413FF6B8: FC_READER_NATIVE_TRACE(0x413FF6B8u,cpu,fp,flags); /* andps xmm1, xmm2 */ bit_register(1,2,Bits::And);
 goto L413FF6BB;
L413FF6BB: FC_READER_NATIVE_TRACE(0x413FF6BBu,cpu,fp,flags); /* andnps xmm2, xmm0 */ bit_register(2,0,Bits::AndNot);
 goto L413FF6BE;
L413FF6BE: FC_READER_NATIVE_TRACE(0x413FF6BEu,cpu,fp,flags); /* orps xmm2, xmm1 */ bit_register(2,1,Bits::Or);
 goto L413FF6C1;
L413FF6C1: FC_READER_NATIVE_TRACE(0x413FF6C1u,cpu,fp,flags); /* movss xmm0, dword ptr [0x4206cdd8] */ xmm_load((0x4206CDD8u),0,4u,false,false);
 goto L413FF6C9;
L413FF6C9: FC_READER_NATIVE_TRACE(0x413FF6C9u,cpu,fp,flags); /* addss xmm0, xmm2 */ numeric(0x413FF6C9u,Op::Addss,0u,2u,Kind::XmmRegister,0u,false,4u);
 goto L413FF6CD;
L413FF6CD: FC_READER_NATIVE_TRACE(0x413FF6CDu,cpu,fp,flags); /* movaps xmm1, xmm2 */ fp.copy_field(xmm(1),0,xmm(2),0,16);
 goto L413FF6D0;
L413FF6D0: FC_READER_NATIVE_TRACE(0x413FF6D0u,cpu,fp,flags); /* cmpltss xmm1, dword ptr [0x4206cddc] */ numeric(0x413FF6D0u,Op::CmpLtSs,1u,0u,Kind::CapturedMemory,(0x4206CDDCu),false,4u);
 goto L413FF6D9;
L413FF6D9: FC_READER_NATIVE_TRACE(0x413FF6D9u,cpu,fp,flags); /* andps xmm0, xmm1 */ bit_register(0,1,Bits::And);
 goto L413FF6DC;
L413FF6DC: FC_READER_NATIVE_TRACE(0x413FF6DCu,cpu,fp,flags); /* andnps xmm1, xmm2 */ bit_register(1,2,Bits::AndNot);
 goto L413FF6DF;
L413FF6DF: FC_READER_NATIVE_TRACE(0x413FF6DFu,cpu,fp,flags); /* orps xmm1, xmm0 */ bit_register(1,0,Bits::Or);
 goto L413FF6E2;
L413FF6E2: FC_READER_NATIVE_TRACE(0x413FF6E2u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [0x4205a540] */ xmm_load((0x4205A540u),0,16u,false,true);
 goto L413FF6E9;
L413FF6E9: FC_READER_NATIVE_TRACE(0x413FF6E9u,cpu,fp,flags); /* andps xmm1, xmm0 */ bit_register(1,0,Bits::And);
 goto L413FF6EC;
L413FF6EC: FC_READER_NATIVE_TRACE(0x413FF6ECu,cpu,fp,flags); /* movaps xmm3, xmmword ptr [esi + 0x50] */ xmm_load((g(R::Esi)+0x50u),3,16u,true,true);
 goto L413FF6F0;
L413FF6F0: FC_READER_NATIVE_TRACE(0x413FF6F0u,cpu,fp,flags); /* movaps xmm2, xmm3 */ fp.copy_field(xmm(2),0,xmm(3),0,16);
 goto L413FF6F3;
L413FF6F3: FC_READER_NATIVE_TRACE(0x413FF6F3u,cpu,fp,flags); /* subss xmm2, xmm1 */ numeric(0x413FF6F3u,Op::Subss,2u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF6F7;
L413FF6F7: FC_READER_NATIVE_TRACE(0x413FF6F7u,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF6F9;
L413FF6F9: FC_READER_NATIVE_TRACE(0x413FF6F9u,cpu,fp,flags); /* ucomiss xmm3, xmm1 */ numeric(0x413FF6F9u,Op::Ucomiss,3u,1u,Kind::XmmRegister,0u,false,4u);
 goto L413FF6FC;
L413FF6FC: FC_READER_NATIVE_TRACE(0x413FF6FCu,cpu,fp,flags); /* setbe al */ cpu.reg(R::Eax).write_masked(0xFFu,(below_equal()?1u:0u));
 goto L413FF6FF;
L413FF6FF: FC_READER_NATIVE_TRACE(0x413FF6FFu,cpu,fp,flags); /* andps xmm2, xmm0 */ bit_register(2,0,Bits::And);
 goto L413FF702;
L413FF702: FC_READER_NATIVE_TRACE(0x413FF702u,cpu,fp,flags); /* ucomiss xmm2, dword ptr [0x4205ac84] */ numeric(0x413FF702u,Op::Ucomiss,2u,0u,Kind::CapturedMemory,(0x4205AC84u),false,4u);
 goto L413FF709;
L413FF709: FC_READER_NATIVE_TRACE(0x413FF709u,cpu,fp,flags); /* ja 0x413ff773 */ if(above())goto L413FF773;goto L413FF70B;
L413FF70B: FC_READER_NATIVE_TRACE(0x413FF70Bu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF70D;
L413FF70D: FC_READER_NATIVE_TRACE(0x413FF70Du,cpu,fp,flags); /* jmp 0x413ffb34 */ goto L413FFB34;
L413FF712: FC_READER_NATIVE_TRACE(0x413FF712u,cpu,fp,flags); /* cmp edx, eax */ {const U left=g(R::Edx),right=g(R::Eax);compare(left,right,32);}
 goto L413FF714;
L413FF714: FC_READER_NATIVE_TRACE(0x413FF714u,cpu,fp,flags); /* je 0x413ff724 */ if(equal())goto L413FF724;goto L413FF716;
L413FF716: FC_READER_NATIVE_TRACE(0x413FF716u,cpu,fp,flags); /* cmp byte ptr [edi + 0x28], 0 */ {const U left=load((g(R::Edi)+0x28u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FF71A;
L413FF71A: FC_READER_NATIVE_TRACE(0x413FF71Au,cpu,fp,flags); /* je 0x413ff794 */ if(equal())goto L413FF794;goto L413FF71C;
L413FF71C: FC_READER_NATIVE_TRACE(0x413FF71Cu,cpu,fp,flags); /* mov edx, dword ptr [edi + 0x2c] */ set(R::Edx,load((g(R::Edi)+0x2Cu),4u,false));
 goto L413FF71F;
L413FF71F: FC_READER_NATIVE_TRACE(0x413FF71Fu,cpu,fp,flags); /* jmp 0x413ffb34 */ goto L413FFB34;
L413FF724: FC_READER_NATIVE_TRACE(0x413FF724u,cpu,fp,flags); /* mov edi, dword ptr [ecx] */ set(R::Edi,load((g(R::Ecx)),4u,false));
 goto L413FF726;
L413FF726: FC_READER_NATIVE_TRACE(0x413FF726u,cpu,fp,flags); /* sub eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx),result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FF728;
L413FF728: FC_READER_NATIVE_TRACE(0x413FF728u,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF72A;
L413FF72A: FC_READER_NATIVE_TRACE(0x413FF72Au,cpu,fp,flags); /* cmp eax, 8 */ {const U left=g(R::Eax),right=0x8u;compare(left,right,32);}
 goto L413FF72D;
L413FF72D: FC_READER_NATIVE_TRACE(0x413FF72Du,cpu,fp,flags); /* jb 0x413ff735 */ if(below())goto L413FF735;goto L413FF72F;
L413FF72F: FC_READER_NATIVE_TRACE(0x413FF72Fu,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 4] */ set(R::Ecx,load((g(R::Ecx)+0x4u),4u,false));
 goto L413FF732;
L413FF732: FC_READER_NATIVE_TRACE(0x413FF732u,cpu,fp,flags); /* mov edx, dword ptr [ecx + 0xc] */ set(R::Edx,load((g(R::Ecx)+0xCu),4u,false));
 goto L413FF735;
L413FF735: FC_READER_NATIVE_TRACE(0x413FF735u,cpu,fp,flags); /* mov ecx, dword ptr [edi + 0xc] */ set(R::Ecx,load((g(R::Edi)+0xCu),4u,false));
 goto L413FF738;
L413FF738: FC_READER_NATIVE_TRACE(0x413FF738u,cpu,fp,flags); /* lea edi, [ecx - 1] */ set(R::Edi,(g(R::Ecx)+0xFFFFFFFFu));
 goto L413FF73B;
L413FF73B: FC_READER_NATIVE_TRACE(0x413FF73Bu,cpu,fp,flags); /* cmp edi, 2 */ {const U left=g(R::Edi),right=0x2u;compare(left,right,32);}
 goto L413FF73E;
L413FF73E: FC_READER_NATIVE_TRACE(0x413FF73Eu,cpu,fp,flags); /* jb 0x413ff749 */ if(below())goto L413FF749;goto L413FF740;
L413FF740: FC_READER_NATIVE_TRACE(0x413FF740u,cpu,fp,flags); /* test byte ptr [ebx + 0xb0], 0x80 */ {const U left=load((g(R::Ebx)+0xB0u),1u,false),right=0x80u;logical(left&right,8);}
 goto L413FF747;
L413FF747: FC_READER_NATIVE_TRACE(0x413FF747u,cpu,fp,flags); /* jne 0x413ff77b */ if(!equal())goto L413FF77B;goto L413FF749;
L413FF749: FC_READER_NATIVE_TRACE(0x413FF749u,cpu,fp,flags); /* cmp eax, 8 */ {const U left=g(R::Eax),right=0x8u;compare(left,right,32);}
 goto L413FF74C;
L413FF74C: FC_READER_NATIVE_TRACE(0x413FF74Cu,cpu,fp,flags); /* jae 0x413ff75c */ if(!below())goto L413FF75C;goto L413FF74E;
L413FF74E: FC_READER_NATIVE_TRACE(0x413FF74Eu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF750;
L413FF750: FC_READER_NATIVE_TRACE(0x413FF750u,cpu,fp,flags); /* cmp ecx, 1 */ {const U left=g(R::Ecx),right=0x1u;compare(left,right,32);}
 goto L413FF753;
L413FF753: FC_READER_NATIVE_TRACE(0x413FF753u,cpu,fp,flags); /* sete dl */ cpu.reg(R::Edx).write_masked(0xFFu,(equal()?1u:0u));
 goto L413FF756;
L413FF756: FC_READER_NATIVE_TRACE(0x413FF756u,cpu,fp,flags); /* inc edx */ change_one(R::Edx,true);
 goto L413FF757;
L413FF757: FC_READER_NATIVE_TRACE(0x413FF757u,cpu,fp,flags); /* jmp 0x413ffb34 */ goto L413FFB34;
L413FF75C: FC_READER_NATIVE_TRACE(0x413FF75Cu,cpu,fp,flags); /* cmp ecx, edx */ {const U left=g(R::Ecx),right=g(R::Edx);compare(left,right,32);}
 goto L413FF75E;
L413FF75E: FC_READER_NATIVE_TRACE(0x413FF75Eu,cpu,fp,flags); /* je 0x413ff74e */ if(equal())goto L413FF74E;goto L413FF760;
L413FF760: FC_READER_NATIVE_TRACE(0x413FF760u,cpu,fp,flags); /* add edx, -3 */ {const U left=g(R::Edx),right=0xFFFFFFFDu,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FF763;
L413FF763: FC_READER_NATIVE_TRACE(0x413FF763u,cpu,fp,flags); /* cmp edx, -3 */ {const U left=g(R::Edx),right=0xFFFFFFFDu;compare(left,right,32);}
 goto L413FF766;
L413FF766: FC_READER_NATIVE_TRACE(0x413FF766u,cpu,fp,flags); /* mov edx, 0 */ set(R::Edx,0x0u);
 goto L413FF76B;
L413FF76B: FC_READER_NATIVE_TRACE(0x413FF76Bu,cpu,fp,flags); /* ja 0x413ffb34 */ if(above())goto L413FFB34;goto L413FF771;
L413FF771: FC_READER_NATIVE_TRACE(0x413FF771u,cpu,fp,flags); /* jmp 0x413ff74e */ goto L413FF74E;
L413FF773: FC_READER_NATIVE_TRACE(0x413FF773u,cpu,fp,flags); /* mov dl, al */ cpu.reg(R::Edx).write_masked(0xFFu,(cpu.reg(R::Eax).read_masked(0xFFu)));
 goto L413FF775;
L413FF775: FC_READER_NATIVE_TRACE(0x413FF775u,cpu,fp,flags); /* inc edx */ change_one(R::Edx,true);
 goto L413FF776;
L413FF776: FC_READER_NATIVE_TRACE(0x413FF776u,cpu,fp,flags); /* jmp 0x413ffb34 */ goto L413FFB34;
L413FF77B: FC_READER_NATIVE_TRACE(0x413FF77Bu,cpu,fp,flags); /* xor eax, eax */ {const U result=0u;set(R::Eax,result);logical(result,32);}
 goto L413FF77D;
L413FF77D: FC_READER_NATIVE_TRACE(0x413FF77Du,cpu,fp,flags); /* cmp ecx, 3 */ {const U left=g(R::Ecx),right=0x3u;compare(left,right,32);}
 goto L413FF780;
L413FF780: FC_READER_NATIVE_TRACE(0x413FF780u,cpu,fp,flags); /* sete al */ cpu.reg(R::Eax).write_masked(0xFFu,(equal()?1u:0u));
 goto L413FF783;
L413FF783: FC_READER_NATIVE_TRACE(0x413FF783u,cpu,fp,flags); /* add eax, eax */ {const U left=g(R::Eax),right=g(R::Eax),result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FF785;
L413FF785: FC_READER_NATIVE_TRACE(0x413FF785u,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx);logical(left&right,32);}
 goto L413FF787;
L413FF787: FC_READER_NATIVE_TRACE(0x413FF787u,cpu,fp,flags); /* mov edx, 3 */ set(R::Edx,0x3u);
 goto L413FF78C;
L413FF78C: FC_READER_NATIVE_TRACE(0x413FF78Cu,cpu,fp,flags); /* cmovne edx, eax */ if(!equal())set(R::Edx,g(R::Eax));
 goto L413FF78F;
L413FF78F: FC_READER_NATIVE_TRACE(0x413FF78Fu,cpu,fp,flags); /* jmp 0x413ffb34 */ goto L413FFB34;
L413FF794: FC_READER_NATIVE_TRACE(0x413FF794u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], 0 */ store((g(R::Esi)+0x18u),0x0u,4u,true);
 goto L413FF79B;
L413FF79B: FC_READER_NATIVE_TRACE(0x413FF79Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], 0 */ store((g(R::Esi)+0x1Cu),0x0u,4u,true);
 goto L413FF7A2;
L413FF7A2: FC_READER_NATIVE_TRACE(0x413FF7A2u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], 0 */ store((g(R::Esi)+0x20u),0x0u,4u,true);
 goto L413FF7A9;
L413FF7A9: FC_READER_NATIVE_TRACE(0x413FF7A9u,cpu,fp,flags); /* mov edx, dword ptr [edi + 0x3c] */ set(R::Edx,load((g(R::Edi)+0x3Cu),4u,false));
 goto L413FF7AC;
L413FF7AC: FC_READER_NATIVE_TRACE(0x413FF7ACu,cpu,fp,flags); /* mov ebx, dword ptr [edi + 0x40] */ set(R::Ebx,load((g(R::Edi)+0x40u),4u,false));
 goto L413FF7AF;
L413FF7AF: FC_READER_NATIVE_TRACE(0x413FF7AFu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], edi */ store((g(R::Esi)+0x30u),g(R::Edi),4u,true);
 goto L413FF7B2;
L413FF7B2: FC_READER_NATIVE_TRACE(0x413FF7B2u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ebx */ store((g(R::Esi)+0x60u),g(R::Ebx),4u,true);
 goto L413FF7B5;
L413FF7B5: FC_READER_NATIVE_TRACE(0x413FF7B5u,cpu,fp,flags); /* cmp edx, ebx */ {const U left=g(R::Edx),right=g(R::Ebx);compare(left,right,32);}
 goto L413FF7B7;
L413FF7B7: FC_READER_NATIVE_TRACE(0x413FF7B7u,cpu,fp,flags); /* jne 0x413ff7f7 */ if(!equal())goto L413FF7F7;goto L413FF7B9;
L413FF7B9: FC_READER_NATIVE_TRACE(0x413FF7B9u,cpu,fp,flags); /* jmp 0x413ff816 */ goto L413FF816;
L413FF7BB: FC_READER_NATIVE_TRACE(0x413FF7BBu,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 4 */ store((g(R::Esi)+0x218u),0x4u,4u,true);
 goto L413FF7C5;
L413FF7C5: FC_READER_NATIVE_TRACE(0x413FF7C5u,cpu,fp,flags); /* mov dword ptr [esp + 4], ecx */ store((g(R::Esp)+0x4u),g(R::Ecx),4u,true);
 goto L413FF7C9;
L413FF7C9: FC_READER_NATIVE_TRACE(0x413FF7C9u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF7CC;
L413FF7CC: FC_READER_NATIVE_TRACE(0x413FF7CCu,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FF7CF;
L413FF7CF: FC_READER_NATIVE_TRACE(0x413FF7CFu,cpu,fp,flags); /* mov dword ptr [esi + 0x50], edx */ store((g(R::Esi)+0x50u),g(R::Edx),4u,true);
 goto L413FF7D2;
L413FF7D2: FC_READER_NATIVE_TRACE(0x413FF7D2u,cpu,fp,flags); /* call 0x412f0f50 */ invoke(Algorithm::Grow,0x413FF7D2u);
 goto L413FF7D7;
L413FF7D7: FC_READER_NATIVE_TRACE(0x413FF7D7u,cpu,fp,flags); /* sub esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF7DA;
L413FF7DA: FC_READER_NATIVE_TRACE(0x413FF7DAu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x60] */ set(R::Ebx,load((g(R::Esi)+0x60u),4u,true));
 goto L413FF7DD;
L413FF7DD: FC_READER_NATIVE_TRACE(0x413FF7DDu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x50] */ set(R::Edx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FF7E0;
L413FF7E0: FC_READER_NATIVE_TRACE(0x413FF7E0u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x30] */ set(R::Edi,load((g(R::Esi)+0x30u),4u,true));
 goto L413FF7E3;
L413FF7E3: FC_READER_NATIVE_TRACE(0x413FF7E3u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L413FF7F0;
L413FF7F0: FC_READER_NATIVE_TRACE(0x413FF7F0u,cpu,fp,flags); /* add edx, 8 */ {const U left=g(R::Edx),right=0x8u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FF7F3;
L413FF7F3: FC_READER_NATIVE_TRACE(0x413FF7F3u,cpu,fp,flags); /* cmp edx, ebx */ {const U left=g(R::Edx),right=g(R::Ebx);compare(left,right,32);}
 goto L413FF7F5;
L413FF7F5: FC_READER_NATIVE_TRACE(0x413FF7F5u,cpu,fp,flags); /* je 0x413ff816 */ if(equal())goto L413FF816;goto L413FF7F7;
L413FF7F7: FC_READER_NATIVE_TRACE(0x413FF7F7u,cpu,fp,flags); /* cmp dword ptr [edx], 0 */ {const U left=load((g(R::Edx)),4u,false),right=0x0u;compare(left,right,32);}
 goto L413FF7FA;
L413FF7FA: FC_READER_NATIVE_TRACE(0x413FF7FAu,cpu,fp,flags); /* jne 0x413ff7f0 */ if(!equal())goto L413FF7F0;goto L413FF7FC;
L413FF7FC: FC_READER_NATIVE_TRACE(0x413FF7FCu,cpu,fp,flags); /* lea ecx, [edx + 4] */ set(R::Ecx,(g(R::Edx)+0x4u));
 goto L413FF7FF;
L413FF7FF: FC_READER_NATIVE_TRACE(0x413FF7FFu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x1c] */ set(R::Eax,load((g(R::Esi)+0x1Cu),4u,true));
 goto L413FF802;
L413FF802: FC_READER_NATIVE_TRACE(0x413FF802u,cpu,fp,flags); /* cmp eax, dword ptr [esi + 0x20] */ {const U left=g(R::Eax),right=load((g(R::Esi)+0x20u),4u,true);compare(left,right,32);}
 goto L413FF805;
L413FF805: FC_READER_NATIVE_TRACE(0x413FF805u,cpu,fp,flags); /* je 0x413ff7bb */ if(equal())goto L413FF7BB;goto L413FF807;
L413FF807: FC_READER_NATIVE_TRACE(0x413FF807u,cpu,fp,flags); /* mov ecx, dword ptr [ecx] */ set(R::Ecx,load((g(R::Ecx)),4u,false));
 goto L413FF809;
L413FF809: FC_READER_NATIVE_TRACE(0x413FF809u,cpu,fp,flags); /* mov dword ptr [eax], ecx */ store((g(R::Eax)),g(R::Ecx),4u,false);
 goto L413FF80B;
L413FF80B: FC_READER_NATIVE_TRACE(0x413FF80Bu,cpu,fp,flags); /* add dword ptr [esi + 0x1c], 4 */ {const U left=load((g(R::Esi)+0x1Cu),4u,true),right=0x4u,result=left+right;store((g(R::Esi)+0x1Cu),result,4u,true);arithmetic(left,right,result,true,32);}
 goto L413FF80F;
L413FF80F: FC_READER_NATIVE_TRACE(0x413FF80Fu,cpu,fp,flags); /* add edx, 8 */ {const U left=g(R::Edx),right=0x8u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FF812;
L413FF812: FC_READER_NATIVE_TRACE(0x413FF812u,cpu,fp,flags); /* cmp edx, ebx */ {const U left=g(R::Edx),right=g(R::Ebx);compare(left,right,32);}
 goto L413FF814;
L413FF814: FC_READER_NATIVE_TRACE(0x413FF814u,cpu,fp,flags); /* jne 0x413ff7f7 */ if(!equal())goto L413FF7F7;goto L413FF816;
L413FF816: FC_READER_NATIVE_TRACE(0x413FF816u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x18] */ set(R::Eax,load((g(R::Esi)+0x18u),4u,true));
 goto L413FF819;
L413FF819: FC_READER_NATIVE_TRACE(0x413FF819u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x1c] */ set(R::Ecx,load((g(R::Esi)+0x1Cu),4u,true));
 goto L413FF81C;
L413FF81C: FC_READER_NATIVE_TRACE(0x413FF81Cu,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L413FF81E;
L413FF81E: FC_READER_NATIVE_TRACE(0x413FF81Eu,cpu,fp,flags); /* jne 0x413ff89f */ if(!equal())goto L413FF89F;goto L413FF820;
L413FF820: FC_READER_NATIVE_TRACE(0x413FF820u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], 0 */ store((g(R::Esi)+0x78u),0x0u,4u,true);
 goto L413FF827;
L413FF827: FC_READER_NATIVE_TRACE(0x413FF827u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 4 */ store((g(R::Esi)+0x218u),0x4u,4u,true);
 goto L413FF831;
L413FF831: FC_READER_NATIVE_TRACE(0x413FF831u,cpu,fp,flags); /* lea eax, [esi + 0x78] */ set(R::Eax,(g(R::Esi)+0x78u));
 goto L413FF834;
L413FF834: FC_READER_NATIVE_TRACE(0x413FF834u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF837;
L413FF837: FC_READER_NATIVE_TRACE(0x413FF837u,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FF83A;
L413FF83A: FC_READER_NATIVE_TRACE(0x413FF83Au,cpu,fp,flags); /* call 0x41335240 */ invoke(Algorithm::Append,0x413FF83Au);
 goto L413FF83F;
L413FF83F: FC_READER_NATIVE_TRACE(0x413FF83Fu,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF842;
L413FF842: FC_READER_NATIVE_TRACE(0x413FF842u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L413FF845;
L413FF845: FC_READER_NATIVE_TRACE(0x413FF845u,cpu,fp,flags); /* test byte ptr [eax + 0xb0], 0x80 */ {const U left=load((g(R::Eax)+0xB0u),1u,false),right=0x80u;logical(left&right,8);}
 goto L413FF84C;
L413FF84C: FC_READER_NATIVE_TRACE(0x413FF84Cu,cpu,fp,flags); /* je 0x413ff866 */ if(equal())goto L413FF866;goto L413FF84E;
L413FF84E: FC_READER_NATIVE_TRACE(0x413FF84Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x78], 3 */ store((g(R::Esi)+0x78u),0x3u,4u,true);
 goto L413FF855;
L413FF855: FC_READER_NATIVE_TRACE(0x413FF855u,cpu,fp,flags); /* lea eax, [esi + 0x78] */ set(R::Eax,(g(R::Esi)+0x78u));
 goto L413FF858;
L413FF858: FC_READER_NATIVE_TRACE(0x413FF858u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF85B;
L413FF85B: FC_READER_NATIVE_TRACE(0x413FF85Bu,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FF85E;
L413FF85E: FC_READER_NATIVE_TRACE(0x413FF85Eu,cpu,fp,flags); /* call 0x41335240 */ invoke(Algorithm::Append,0x413FF85Eu);
 goto L413FF863;
L413FF863: FC_READER_NATIVE_TRACE(0x413FF863u,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF866;
L413FF866: FC_READER_NATIVE_TRACE(0x413FF866u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], 2 */ store((g(R::Esi)+0x78u),0x2u,4u,true);
 goto L413FF86D;
L413FF86D: FC_READER_NATIVE_TRACE(0x413FF86Du,cpu,fp,flags); /* lea eax, [esi + 0x78] */ set(R::Eax,(g(R::Esi)+0x78u));
 goto L413FF870;
L413FF870: FC_READER_NATIVE_TRACE(0x413FF870u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF873;
L413FF873: FC_READER_NATIVE_TRACE(0x413FF873u,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FF876;
L413FF876: FC_READER_NATIVE_TRACE(0x413FF876u,cpu,fp,flags); /* call 0x41335240 */ invoke(Algorithm::Append,0x413FF876u);
 goto L413FF87B;
L413FF87B: FC_READER_NATIVE_TRACE(0x413FF87Bu,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF87E;
L413FF87E: FC_READER_NATIVE_TRACE(0x413FF87Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x78], 1 */ store((g(R::Esi)+0x78u),0x1u,4u,true);
 goto L413FF885;
L413FF885: FC_READER_NATIVE_TRACE(0x413FF885u,cpu,fp,flags); /* lea eax, [esi + 0x78] */ set(R::Eax,(g(R::Esi)+0x78u));
 goto L413FF888;
L413FF888: FC_READER_NATIVE_TRACE(0x413FF888u,cpu,fp,flags); /* mov dword ptr [esp], eax */ store((g(R::Esp)),g(R::Eax),4u,true);
 goto L413FF88B;
L413FF88B: FC_READER_NATIVE_TRACE(0x413FF88Bu,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FF88E;
L413FF88E: FC_READER_NATIVE_TRACE(0x413FF88Eu,cpu,fp,flags); /* call 0x41335240 */ invoke(Algorithm::Append,0x413FF88Eu);
 goto L413FF893;
L413FF893: FC_READER_NATIVE_TRACE(0x413FF893u,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF896;
L413FF896: FC_READER_NATIVE_TRACE(0x413FF896u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x30] */ set(R::Edi,load((g(R::Esi)+0x30u),4u,true));
 goto L413FF899;
L413FF899: FC_READER_NATIVE_TRACE(0x413FF899u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x18] */ set(R::Eax,load((g(R::Esi)+0x18u),4u,true));
 goto L413FF89C;
L413FF89C: FC_READER_NATIVE_TRACE(0x413FF89Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x1c] */ set(R::Ecx,load((g(R::Esi)+0x1Cu),4u,true));
 goto L413FF89F;
L413FF89F: FC_READER_NATIVE_TRACE(0x413FF89Fu,cpu,fp,flags); /* mov edx, ecx */ cpu.reg(R::Edx)=cpu.reg(R::Ecx);
 goto L413FF8A1;
L413FF8A1: FC_READER_NATIVE_TRACE(0x413FF8A1u,cpu,fp,flags); /* sub edx, eax */ {const U left=g(R::Edx),right=g(R::Eax),result=left-right;set(R::Edx,result);arithmetic(left,right,result,false,32);}
 goto L413FF8A3;
L413FF8A3: FC_READER_NATIVE_TRACE(0x413FF8A3u,cpu,fp,flags); /* cmp edx, 5 */ {const U left=g(R::Edx),right=0x5u;compare(left,right,32);}
 goto L413FF8A6;
L413FF8A6: FC_READER_NATIVE_TRACE(0x413FF8A6u,cpu,fp,flags); /* jb 0x413ff8c9 */ if(below())goto L413FF8C9;goto L413FF8A8;
L413FF8A8: FC_READER_NATIVE_TRACE(0x413FF8A8u,cpu,fp,flags); /* mov edx, dword ptr [edi + 0x14] */ set(R::Edx,load((g(R::Edi)+0x14u),4u,false));
 goto L413FF8AB;
L413FF8AB: FC_READER_NATIVE_TRACE(0x413FF8ABu,cpu,fp,flags); /* add edx, -4 */ {const U left=g(R::Edx),right=0xFFFFFFFCu,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FF8AE;
L413FF8AE: FC_READER_NATIVE_TRACE(0x413FF8AEu,cpu,fp,flags); /* cmp edx, -3 */ {const U left=g(R::Edx),right=0xFFFFFFFDu;compare(left,right,32);}
 goto L413FF8B1;
L413FF8B1: FC_READER_NATIVE_TRACE(0x413FF8B1u,cpu,fp,flags); /* jb 0x413ff8c9 */ if(below())goto L413FF8C9;goto L413FF8B3;
L413FF8B3: FC_READER_NATIVE_TRACE(0x413FF8B3u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L413FF8B5;
L413FF8B5: FC_READER_NATIVE_TRACE(0x413FF8B5u,cpu,fp,flags); /* je 0x413ff8c9 */ if(equal())goto L413FF8C9;goto L413FF8B7;
L413FF8B7: FC_READER_NATIVE_TRACE(0x413FF8B7u,cpu,fp,flags); /* mov edx, dword ptr [edi + 0xc] */ set(R::Edx,load((g(R::Edi)+0xCu),4u,false));
 goto L413FF8BA;
L413FF8BA: FC_READER_NATIVE_TRACE(0x413FF8BAu,cpu,fp,flags); /* cmp dword ptr [eax], edx */ {const U left=load((g(R::Eax)),4u,false),right=g(R::Edx);compare(left,right,32);}
 goto L413FF8BC;
L413FF8BC: FC_READER_NATIVE_TRACE(0x413FF8BCu,cpu,fp,flags); /* je 0x413ffa11 */ if(equal())goto L413FFA11;goto L413FF8C2;
L413FF8C2: FC_READER_NATIVE_TRACE(0x413FF8C2u,cpu,fp,flags); /* add eax, 4 */ {const U left=g(R::Eax),right=0x4u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FF8C5;
L413FF8C5: FC_READER_NATIVE_TRACE(0x413FF8C5u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L413FF8C7;
L413FF8C7: FC_READER_NATIVE_TRACE(0x413FF8C7u,cpu,fp,flags); /* jne 0x413ff8ba */ if(!equal())goto L413FF8BA;goto L413FF8C9;
L413FF8C9: FC_READER_NATIVE_TRACE(0x413FF8C9u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], 0 */ store((g(R::Esi)+0x78u),0x0u,4u,true);
 goto L413FF8D0;
L413FF8D0: FC_READER_NATIVE_TRACE(0x413FF8D0u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], 0 */ store((g(R::Esi)+0x7Cu),0x0u,4u,true);
 goto L413FF8D7;
L413FF8D7: FC_READER_NATIVE_TRACE(0x413FF8D7u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], 0 */ store((g(R::Esi)+0x80u),0x0u,4u,true);
 goto L413FF8E1;
L413FF8E1: FC_READER_NATIVE_TRACE(0x413FF8E1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x24] */ set(R::Ecx,load((g(R::Esi)+0x24u),4u,true));
 goto L413FF8E4;
L413FF8E4: FC_READER_NATIVE_TRACE(0x413FF8E4u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x28] */ set(R::Eax,load((g(R::Esi)+0x28u),4u,true));
 goto L413FF8E7;
L413FF8E7: FC_READER_NATIVE_TRACE(0x413FF8E7u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], eax */ store((g(R::Esi)+0x10u),g(R::Eax),4u,true);
 goto L413FF8EA;
L413FF8EA: FC_READER_NATIVE_TRACE(0x413FF8EAu,cpu,fp,flags); /* xor edx, edx */ {const U result=0u;set(R::Edx,result);logical(result,32);}
 goto L413FF8EC;
L413FF8EC: FC_READER_NATIVE_TRACE(0x413FF8ECu,cpu,fp,flags); /* xor edi, edi */ {const U result=0u;set(R::Edi,result);logical(result,32);}
 goto L413FF8EE;
L413FF8EE: FC_READER_NATIVE_TRACE(0x413FF8EEu,cpu,fp,flags); /* cmp ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax);compare(left,right,32);}
 goto L413FF8F0;
L413FF8F0: FC_READER_NATIVE_TRACE(0x413FF8F0u,cpu,fp,flags); /* je 0x413ff97b */ if(equal())goto L413FF97B;goto L413FF8F6;
L413FF8F6: FC_READER_NATIVE_TRACE(0x413FF8F6u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], edi */ store((g(R::Esi)+0x60u),g(R::Edi),4u,true);
 goto L413FF8F9;
L413FF8F9: FC_READER_NATIVE_TRACE(0x413FF8F9u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], edx */ store((g(R::Esi)+0x30u),g(R::Edx),4u,true);
 goto L413FF8FC;
L413FF8FC: FC_READER_NATIVE_TRACE(0x413FF8FCu,cpu,fp,flags); /* mov edx, dword ptr [0x424f4b7c] */ set(R::Edx,load((0x424F4B7Cu),4u,false));
 goto L413FF902;
L413FF902: FC_READER_NATIVE_TRACE(0x413FF902u,cpu,fp,flags); /* mov edi, dword ptr [0x4223dc24] */ set(R::Edi,load((0x4223DC24u),4u,false));
 goto L413FF908;
L413FF908: FC_READER_NATIVE_TRACE(0x413FF908u,cpu,fp,flags); /* lea edi, [edi + edi*4] */ set(R::Edi,(g(R::Edi)+g(R::Edi)*0x4u));
 goto L413FF90B;
L413FF90B: FC_READER_NATIVE_TRACE(0x413FF90Bu,cpu,fp,flags); /* jmp 0x413ff915 */ goto L413FF915;
L413FF90D: FC_READER_NATIVE_TRACE(0x413FF90Du,cpu,fp,flags); /* add ecx, 4 */ {const U left=g(R::Ecx),right=0x4u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FF910;
L413FF910: FC_READER_NATIVE_TRACE(0x413FF910u,cpu,fp,flags); /* cmp ecx, dword ptr [esi + 0x10] */ {const U left=g(R::Ecx),right=load((g(R::Esi)+0x10u),4u,true);compare(left,right,32);}
 goto L413FF913;
L413FF913: FC_READER_NATIVE_TRACE(0x413FF913u,cpu,fp,flags); /* je 0x413ff975 */ if(equal())goto L413FF975;goto L413FF915;
L413FF915: FC_READER_NATIVE_TRACE(0x413FF915u,cpu,fp,flags); /* mov ebx, dword ptr [ecx] */ set(R::Ebx,load((g(R::Ecx)),4u,false));
 goto L413FF917;
L413FF917: FC_READER_NATIVE_TRACE(0x413FF917u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0x14] */ set(R::Eax,load((g(R::Ebx)+0x14u),4u,false));
 goto L413FF91A;
L413FF91A: FC_READER_NATIVE_TRACE(0x413FF91Au,cpu,fp,flags); /* and eax, 0xfffffffe */ {const U result=(g(R::Eax))&(0xFFFFFFFEu);set(R::Eax,result);logical(result,32);}
 goto L413FF91D;
L413FF91D: FC_READER_NATIVE_TRACE(0x413FF91Du,cpu,fp,flags); /* cmp eax, 4 */ {const U left=g(R::Eax),right=0x4u;compare(left,right,32);}
 goto L413FF920;
L413FF920: FC_READER_NATIVE_TRACE(0x413FF920u,cpu,fp,flags); /* jne 0x413ff90d */ if(!equal())goto L413FF90D;goto L413FF922;
L413FF922: FC_READER_NATIVE_TRACE(0x413FF922u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], ecx */ store((g(R::Esi)+0x50u),g(R::Ecx),4u,true);
 goto L413FF925;
L413FF925: FC_READER_NATIVE_TRACE(0x413FF925u,cpu,fp,flags); /* mov ecx, dword ptr [ebx + 4] */ set(R::Ecx,load((g(R::Ebx)+0x4u),4u,false));
 goto L413FF928;
L413FF928: FC_READER_NATIVE_TRACE(0x413FF928u,cpu,fp,flags); /* sub ecx, edx */ {const U left=g(R::Ecx),right=g(R::Edx),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L413FF92A;
L413FF92A: FC_READER_NATIVE_TRACE(0x413FF92Au,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L413FF92C;
L413FF92C: FC_READER_NATIVE_TRACE(0x413FF92Cu,cpu,fp,flags); /* neg eax */ {const U before=g(R::Eax),result=0u-before;set(R::Eax,result);arithmetic(0,before,result,false);}
 goto L413FF92E;
L413FF92E: FC_READER_NATIVE_TRACE(0x413FF92Eu,cpu,fp,flags); /* cmovs eax, ecx */ if(sign())set(R::Eax,g(R::Ecx));
 goto L413FF931;
L413FF931: FC_READER_NATIVE_TRACE(0x413FF931u,cpu,fp,flags); /* cmp eax, edi */ {const U left=g(R::Eax),right=g(R::Edi);compare(left,right,32);}
 goto L413FF933;
L413FF933: FC_READER_NATIVE_TRACE(0x413FF933u,cpu,fp,flags); /* jg 0x413ff975 */ if(greater())goto L413FF975;goto L413FF935;
L413FF935: FC_READER_NATIVE_TRACE(0x413FF935u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0xc] */ set(R::Eax,load((g(R::Ebx)+0xCu),4u,false));
 goto L413FF938;
L413FF938: FC_READER_NATIVE_TRACE(0x413FF938u,cpu,fp,flags); /* dec eax */ change_one(R::Eax,false);
 goto L413FF939;
L413FF939: FC_READER_NATIVE_TRACE(0x413FF939u,cpu,fp,flags); /* cmp eax, 1 */ {const U left=g(R::Eax),right=0x1u;compare(left,right,32);}
 goto L413FF93C;
L413FF93C: FC_READER_NATIVE_TRACE(0x413FF93Cu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FF93F;
L413FF93F: FC_READER_NATIVE_TRACE(0x413FF93Fu,cpu,fp,flags); /* ja 0x413ff90d */ if(above())goto L413FF90D;goto L413FF941;
L413FF941: FC_READER_NATIVE_TRACE(0x413FF941u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 5 */ store((g(R::Esi)+0x218u),0x5u,4u,true);
 goto L413FF94B;
L413FF94B: FC_READER_NATIVE_TRACE(0x413FF94Bu,cpu,fp,flags); /* mov dword ptr [esp], ecx */ store((g(R::Esp)),g(R::Ecx),4u,true);
 goto L413FF94E;
L413FF94E: FC_READER_NATIVE_TRACE(0x413FF94Eu,cpu,fp,flags); /* lea ecx, [esi + 0x78] */ set(R::Ecx,(g(R::Esi)+0x78u));
 goto L413FF951;
L413FF951: FC_READER_NATIVE_TRACE(0x413FF951u,cpu,fp,flags); /* call 0x41335240 */ invoke(Algorithm::Append,0x413FF951u);
 goto L413FF956;
L413FF956: FC_READER_NATIVE_TRACE(0x413FF956u,cpu,fp,flags); /* sub esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FF959;
L413FF959: FC_READER_NATIVE_TRACE(0x413FF959u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x78] */ set(R::Edx,load((g(R::Esi)+0x78u),4u,true));
 goto L413FF95C;
L413FF95C: FC_READER_NATIVE_TRACE(0x413FF95Cu,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x7c] */ set(R::Edi,load((g(R::Esi)+0x7Cu),4u,true));
 goto L413FF95F;
L413FF95F: FC_READER_NATIVE_TRACE(0x413FF95Fu,cpu,fp,flags); /* mov eax, edi */ cpu.reg(R::Eax)=cpu.reg(R::Edi);
 goto L413FF961;
L413FF961: FC_READER_NATIVE_TRACE(0x413FF961u,cpu,fp,flags); /* sub eax, edx */ {const U left=g(R::Eax),right=g(R::Edx),result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FF963;
L413FF963: FC_READER_NATIVE_TRACE(0x413FF963u,cpu,fp,flags); /* cmp eax, 4 */ {const U left=g(R::Eax),right=0x4u;compare(left,right,32);}
 goto L413FF966;
L413FF966: FC_READER_NATIVE_TRACE(0x413FF966u,cpu,fp,flags); /* ja 0x413ff97b */ if(above())goto L413FF97B;goto L413FF968;
L413FF968: FC_READER_NATIVE_TRACE(0x413FF968u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FF96B;
L413FF96B: FC_READER_NATIVE_TRACE(0x413FF96Bu,cpu,fp,flags); /* add ecx, 4 */ {const U left=g(R::Ecx),right=0x4u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FF96E;
L413FF96E: FC_READER_NATIVE_TRACE(0x413FF96Eu,cpu,fp,flags); /* cmp ecx, dword ptr [esi + 0x10] */ {const U left=g(R::Ecx),right=load((g(R::Esi)+0x10u),4u,true);compare(left,right,32);}
 goto L413FF971;
L413FF971: FC_READER_NATIVE_TRACE(0x413FF971u,cpu,fp,flags); /* jne 0x413ff8f6 */ if(!equal())goto L413FF8F6;goto L413FF973;
L413FF973: FC_READER_NATIVE_TRACE(0x413FF973u,cpu,fp,flags); /* jmp 0x413ff97b */ goto L413FF97B;
L413FF975: FC_READER_NATIVE_TRACE(0x413FF975u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x30] */ set(R::Edx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FF978;
L413FF978: FC_READER_NATIVE_TRACE(0x413FF978u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x60] */ set(R::Edi,load((g(R::Esi)+0x60u),4u,true));
 goto L413FF97B;
L413FF97B: FC_READER_NATIVE_TRACE(0x413FF97Bu,cpu,fp,flags); /* sub edi, edx */ {const U left=g(R::Edi),right=g(R::Edx),result=left-right;set(R::Edi,result);arithmetic(left,right,result,false,32);}
 goto L413FF97D;
L413FF97D: FC_READER_NATIVE_TRACE(0x413FF97Du,cpu,fp,flags); /* cmp edi, 5 */ {const U left=g(R::Edi),right=0x5u;compare(left,right,32);}
 goto L413FF980;
L413FF980: FC_READER_NATIVE_TRACE(0x413FF980u,cpu,fp,flags); /* jb 0x413ffa90 */ if(below())goto L413FFA90;goto L413FF986;
L413FF986: FC_READER_NATIVE_TRACE(0x413FF986u,cpu,fp,flags); /* mov ecx, dword ptr [edx] */ set(R::Ecx,load((g(R::Edx)),4u,false));
 goto L413FF988;
L413FF988: FC_READER_NATIVE_TRACE(0x413FF988u,cpu,fp,flags); /* mov edi, dword ptr [edx + 4] */ set(R::Edi,load((g(R::Edx)+0x4u),4u,false));
 goto L413FF98B;
L413FF98B: FC_READER_NATIVE_TRACE(0x413FF98Bu,cpu,fp,flags); /* mov eax, dword ptr [ecx + 0xc] */ set(R::Eax,load((g(R::Ecx)+0xCu),4u,false));
 goto L413FF98E;
L413FF98E: FC_READER_NATIVE_TRACE(0x413FF98Eu,cpu,fp,flags); /* mov edx, dword ptr [edi + 0xc] */ set(R::Edx,load((g(R::Edi)+0xCu),4u,false));
 goto L413FF991;
L413FF991: FC_READER_NATIVE_TRACE(0x413FF991u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,true);
 goto L413FF994;
L413FF994: FC_READER_NATIVE_TRACE(0x413FF994u,cpu,fp,flags); /* cmp eax, edx */ {const U left=g(R::Eax),right=g(R::Edx);compare(left,right,32);}
 goto L413FF996;
L413FF996: FC_READER_NATIVE_TRACE(0x413FF996u,cpu,fp,flags); /* je 0x413ffa90 */ if(equal())goto L413FFA90;goto L413FF99C;
L413FF99C: FC_READER_NATIVE_TRACE(0x413FF99Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], edi */ store((g(R::Esi)+0x10u),g(R::Edi),4u,true);
 goto L413FF99F;
L413FF99F: FC_READER_NATIVE_TRACE(0x413FF99Fu,cpu,fp,flags); /* mov ebx, dword ptr [ecx + 0x3c] */ set(R::Ebx,load((g(R::Ecx)+0x3Cu),4u,false));
 goto L413FF9A2;
L413FF9A2: FC_READER_NATIVE_TRACE(0x413FF9A2u,cpu,fp,flags); /* mov edi, dword ptr [ecx + 0x40] */ set(R::Edi,load((g(R::Ecx)+0x40u),4u,false));
 goto L413FF9A5;
L413FF9A5: FC_READER_NATIVE_TRACE(0x413FF9A5u,cpu,fp,flags); /* cmp edi, ebx */ {const U left=g(R::Edi),right=g(R::Ebx);compare(left,right,32);}
 goto L413FF9A7;
L413FF9A7: FC_READER_NATIVE_TRACE(0x413FF9A7u,cpu,fp,flags); /* je 0x413ffa25 */ if(equal())goto L413FFA25;goto L413FF9A9;
L413FF9A9: FC_READER_NATIVE_TRACE(0x413FF9A9u,cpu,fp,flags); /* add ebx, 8 */ {const U left=g(R::Ebx),right=0x8u,result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32);}
 goto L413FF9AC;
L413FF9AC: FC_READER_NATIVE_TRACE(0x413FF9ACu,cpu,fp,flags); /* cmp dword ptr [ebx - 4], edx */ {const U left=load((g(R::Ebx)+0xFFFFFFFCu),4u,false),right=g(R::Edx);compare(left,right,32);}
 goto L413FF9AF;
L413FF9AF: FC_READER_NATIVE_TRACE(0x413FF9AFu,cpu,fp,flags); /* setne cl */ cpu.reg(R::Ecx).write_masked(0xFFu,(!equal()?1u:0u));
 goto L413FF9B2;
L413FF9B2: FC_READER_NATIVE_TRACE(0x413FF9B2u,cpu,fp,flags); /* je 0x413ffa27 */ if(equal())goto L413FFA27;goto L413FF9B4;
L413FF9B4: FC_READER_NATIVE_TRACE(0x413FF9B4u,cpu,fp,flags); /* lea eax, [ebx + 8] */ set(R::Eax,(g(R::Ebx)+0x8u));
 goto L413FF9B7;
L413FF9B7: FC_READER_NATIVE_TRACE(0x413FF9B7u,cpu,fp,flags); /* cmp ebx, edi */ {const U left=g(R::Ebx),right=g(R::Edi);compare(left,right,32);}
 goto L413FF9B9;
L413FF9B9: FC_READER_NATIVE_TRACE(0x413FF9B9u,cpu,fp,flags); /* mov ebx, eax */ cpu.reg(R::Ebx)=cpu.reg(R::Eax);
 goto L413FF9BB;
L413FF9BB: FC_READER_NATIVE_TRACE(0x413FF9BBu,cpu,fp,flags); /* jne 0x413ff9ac */ if(!equal())goto L413FF9AC;goto L413FF9BD;
L413FF9BD: FC_READER_NATIVE_TRACE(0x413FF9BDu,cpu,fp,flags); /* jmp 0x413ffa27 */ goto L413FFA27;
L413FF9BF: FC_READER_NATIVE_TRACE(0x413FF9BFu,cpu,fp,flags); /* mov cl, 1 */ cpu.reg(R::Ecx).write_masked(0xFFu,0x1u);
 goto L413FF9C1;
L413FF9C1: FC_READER_NATIVE_TRACE(0x413FF9C1u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x10] */ set(R::Edi,load((g(R::Esi)+0x10u),4u,true));
 goto L413FF9C4;
L413FF9C4: FC_READER_NATIVE_TRACE(0x413FF9C4u,cpu,fp,flags); /* cmp byte ptr [edi + 0x44], 0 */ {const U left=load((g(R::Edi)+0x44u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FF9C8;
L413FF9C8: FC_READER_NATIVE_TRACE(0x413FF9C8u,cpu,fp,flags); /* je 0x413ffa19 */ if(equal())goto L413FFA19;goto L413FF9CA;
L413FF9CA: FC_READER_NATIVE_TRACE(0x413FF9CAu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L413FF9CD;
L413FF9CD: FC_READER_NATIVE_TRACE(0x413FF9CDu,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + 0xf60] */ xmm_load((g(R::Ecx)+0xF60u),0,4u,false,false);
 goto L413FF9D5;
L413FF9D5: FC_READER_NATIVE_TRACE(0x413FF9D5u,cpu,fp,flags); /* mov ecx, dword ptr [0x4223ca04] */ set(R::Ecx,load((0x4223CA04u),4u,false));
 goto L413FF9DB;
L413FF9DB: FC_READER_NATIVE_TRACE(0x413FF9DBu,cpu,fp,flags); /* subss xmm0, dword ptr [ecx] */ numeric(0x413FF9DBu,Op::Subss,0u,0u,Kind::CapturedMemory,(g(R::Ecx)),false,4u);
 goto L413FF9DF;
L413FF9DF: FC_READER_NATIVE_TRACE(0x413FF9DFu,cpu,fp,flags); /* andps xmm0, xmmword ptr [0x4205a540] */ bit_memory((0x4205A540u),0,Bits::And,false);
 goto L413FF9E6;
L413FF9E6: FC_READER_NATIVE_TRACE(0x413FF9E6u,cpu,fp,flags); /* ucomiss xmm0, dword ptr [0x4206cee8] */ numeric(0x413FF9E6u,Op::Ucomiss,0u,0u,Kind::CapturedMemory,(0x4206CEE8u),false,4u);
 goto L413FF9ED;
L413FF9ED: FC_READER_NATIVE_TRACE(0x413FF9EDu,cpu,fp,flags); /* jbe 0x413ffa1e */ if(below_equal())goto L413FFA1E;goto L413FF9EF;
L413FF9EF: FC_READER_NATIVE_TRACE(0x413FF9EFu,cpu,fp,flags); /* cmp byte ptr [edi + 0xa5], 0 */ {const U left=load((g(R::Edi)+0xA5u),1u,false),right=0x0u;compare(left,right,8);}
 goto L413FF9F6;
L413FF9F6: FC_READER_NATIVE_TRACE(0x413FF9F6u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x30] */ set(R::Edx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FF9F9;
L413FF9F9: FC_READER_NATIVE_TRACE(0x413FF9F9u,cpu,fp,flags); /* mov cl, 1 */ cpu.reg(R::Ecx).write_masked(0xFFu,0x1u);
 goto L413FF9FB;
L413FF9FB: FC_READER_NATIVE_TRACE(0x413FF9FBu,cpu,fp,flags); /* jne 0x413ffa0a */ if(!equal())goto L413FFA0A;goto L413FF9FD;
L413FF9FD: FC_READER_NATIVE_TRACE(0x413FF9FDu,cpu,fp,flags); /* test byte ptr [edi + 0xb1], 4 */ {const U left=load((g(R::Edi)+0xB1u),1u,false),right=0x4u;logical(left&right,8);}
 goto L413FFA04;
L413FFA04: FC_READER_NATIVE_TRACE(0x413FFA04u,cpu,fp,flags); /* je 0x413fed66 */ if(equal())goto L413FED66;goto L413FFA0A;
L413FFA0A: FC_READER_NATIVE_TRACE(0x413FFA0Au,cpu,fp,flags); /* xor ecx, ecx */ {const U result=0u;set(R::Ecx,result);logical(result,32);}
 goto L413FFA0C;
L413FFA0C: FC_READER_NATIVE_TRACE(0x413FFA0Cu,cpu,fp,flags); /* jmp 0x413fed66 */ goto L413FED66;
L413FFA11: FC_READER_NATIVE_TRACE(0x413FFA11u,cpu,fp,flags); /* mov dword ptr [esi + 0x30], edx */ store((g(R::Esi)+0x30u),g(R::Edx),4u,true);
 goto L413FFA14;
L413FFA14: FC_READER_NATIVE_TRACE(0x413FFA14u,cpu,fp,flags); /* jmp 0x413ffb29 */ goto L413FFB29;
L413FFA19: FC_READER_NATIVE_TRACE(0x413FFA19u,cpu,fp,flags); /* jmp 0x413fed66 */ goto L413FED66;
L413FFA1E: FC_READER_NATIVE_TRACE(0x413FFA1Eu,cpu,fp,flags); /* mov cl, 1 */ cpu.reg(R::Ecx).write_masked(0xFFu,0x1u);
 goto L413FFA20;
L413FFA20: FC_READER_NATIVE_TRACE(0x413FFA20u,cpu,fp,flags); /* jmp 0x413fed66 */ goto L413FED66;
L413FFA25: FC_READER_NATIVE_TRACE(0x413FFA25u,cpu,fp,flags); /* mov cl, 1 */ cpu.reg(R::Ecx).write_masked(0xFFu,0x1u);
 goto L413FFA27;
L413FFA27: FC_READER_NATIVE_TRACE(0x413FFA27u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L413FFA2A;
L413FFA2A: FC_READER_NATIVE_TRACE(0x413FFA2Au,cpu,fp,flags); /* mov edx, dword ptr [eax + 0x3c] */ set(R::Edx,load((g(R::Eax)+0x3Cu),4u,false));
 goto L413FFA2D;
L413FFA2D: FC_READER_NATIVE_TRACE(0x413FFA2Du,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x40] */ set(R::Eax,load((g(R::Eax)+0x40u),4u,false));
 goto L413FFA30;
L413FFA30: FC_READER_NATIVE_TRACE(0x413FFA30u,cpu,fp,flags); /* cmp eax, edx */ {const U left=g(R::Eax),right=g(R::Edx);compare(left,right,32);}
 goto L413FFA32;
L413FFA32: FC_READER_NATIVE_TRACE(0x413FFA32u,cpu,fp,flags); /* je 0x413ffa90 */ if(equal())goto L413FFA90;goto L413FFA34;
L413FFA34: FC_READER_NATIVE_TRACE(0x413FFA34u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x30] */ set(R::Edi,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFA37;
L413FFA37: FC_READER_NATIVE_TRACE(0x413FFA37u,cpu,fp,flags); /* cmp dword ptr [edx + 4], edi */ {const U left=load((g(R::Edx)+0x4u),4u,false),right=g(R::Edi);compare(left,right,32);}
 goto L413FFA3A;
L413FFA3A: FC_READER_NATIVE_TRACE(0x413FFA3Au,cpu,fp,flags); /* je 0x413ffa88 */ if(equal())goto L413FFA88;goto L413FFA3C;
L413FFA3C: FC_READER_NATIVE_TRACE(0x413FFA3Cu,cpu,fp,flags); /* add edx, 8 */ {const U left=g(R::Edx),right=0x8u,result=left+right;set(R::Edx,result);arithmetic(left,right,result,true,32);}
 goto L413FFA3F;
L413FFA3F: FC_READER_NATIVE_TRACE(0x413FFA3Fu,cpu,fp,flags); /* cmp edx, eax */ {const U left=g(R::Edx),right=g(R::Eax);compare(left,right,32);}
 goto L413FFA41;
L413FFA41: FC_READER_NATIVE_TRACE(0x413FFA41u,cpu,fp,flags); /* jne 0x413ffa37 */ if(!equal())goto L413FFA37;goto L413FFA43;
L413FFA43: FC_READER_NATIVE_TRACE(0x413FFA43u,cpu,fp,flags); /* jmp 0x413ffa90 */ goto L413FFA90;
L413FFA45: FC_READER_NATIVE_TRACE(0x413FFA45u,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0x14] */ set(R::Eax,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FFA48;
L413FFA48: FC_READER_NATIVE_TRACE(0x413FFA48u,cpu,fp,flags); /* mov dword ptr [eax], 2 */ store((g(R::Eax)),0x2u,4u,false);
 goto L413FFA4E;
L413FFA4E: FC_READER_NATIVE_TRACE(0x413FFA4Eu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFA51;
L413FFA51: FC_READER_NATIVE_TRACE(0x413FFA51u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L413FFA54;
L413FFA54: FC_READER_NATIVE_TRACE(0x413FFA54u,cpu,fp,flags); /* mov edx, dword ptr [eax + ecx*4 + 8] */ set(R::Edx,load((g(R::Eax)+g(R::Ecx)*0x4u+0x8u),4u,false));
 goto L413FFA58;
L413FFA58: FC_READER_NATIVE_TRACE(0x413FFA58u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FFA5D: FC_READER_NATIVE_TRACE(0x413FFA5Du,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0x14] */ set(R::Eax,load((g(R::Ebp)+0x14u),4u,true));
 goto L413FFA60;
L413FFA60: FC_READER_NATIVE_TRACE(0x413FFA60u,cpu,fp,flags); /* mov dword ptr [eax], 3 */ store((g(R::Eax)),0x3u,4u,false);
 goto L413FFA66;
L413FFA66: FC_READER_NATIVE_TRACE(0x413FFA66u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFA69;
L413FFA69: FC_READER_NATIVE_TRACE(0x413FFA69u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L413FFA6C;
L413FFA6C: FC_READER_NATIVE_TRACE(0x413FFA6Cu,cpu,fp,flags); /* mov edx, dword ptr [eax + ecx*4 + 8] */ set(R::Edx,load((g(R::Eax)+g(R::Ecx)*0x4u+0x8u),4u,false));
 goto L413FFA70;
L413FFA70: FC_READER_NATIVE_TRACE(0x413FFA70u,cpu,fp,flags); /* lea eax, [edx - 1] */ set(R::Eax,(g(R::Edx)+0xFFFFFFFFu));
 goto L413FFA73;
L413FFA73: FC_READER_NATIVE_TRACE(0x413FFA73u,cpu,fp,flags); /* cmp eax, 3 */ {const U left=g(R::Eax),right=0x3u;compare(left,right,32);}
 goto L413FFA76;
L413FFA76: FC_READER_NATIVE_TRACE(0x413FFA76u,cpu,fp,flags); /* jae 0x413ffb6d */ if(!below())goto L413FFB6D;goto L413FFA7C;
L413FFA7C: FC_READER_NATIVE_TRACE(0x413FFA7Cu,cpu,fp,flags); /* mov edx, dword ptr [edx*4 + 0x420747cc] */ set(R::Edx,load((g(R::Edx)*0x4u+0x420747CCu),4u,false));
 goto L413FFA83;
L413FFA83: FC_READER_NATIVE_TRACE(0x413FFA83u,cpu,fp,flags); /* jmp 0x413ffb6d */ goto L413FFB6D;
L413FFA88: FC_READER_NATIVE_TRACE(0x413FFA88u,cpu,fp,flags); /* test cl, cl */ {const U left=(cpu.reg(R::Ecx).read_masked(0xFFu)),right=(cpu.reg(R::Ecx).read_masked(0xFFu));logical(left&right,8);}
 goto L413FFA8A;
L413FFA8A: FC_READER_NATIVE_TRACE(0x413FFA8Au,cpu,fp,flags); /* je 0x413ffb21 */ if(equal())goto L413FFB21;goto L413FFA90;
L413FFA90: FC_READER_NATIVE_TRACE(0x413FFA90u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x18] */ set(R::Eax,load((g(R::Esi)+0x18u),4u,true));
 goto L413FFA93;
L413FFA93: FC_READER_NATIVE_TRACE(0x413FFA93u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x1c] */ set(R::Ecx,load((g(R::Esi)+0x1Cu),4u,true));
 goto L413FFA96;
L413FFA96: FC_READER_NATIVE_TRACE(0x413FFA96u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], ecx */ store((g(R::Esi)+0x14u),g(R::Ecx),4u,true);
 goto L413FFA99;
L413FFA99: FC_READER_NATIVE_TRACE(0x413FFA99u,cpu,fp,flags); /* cmp eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx);compare(left,right,32);}
 goto L413FFA9B;
L413FFA9B: FC_READER_NATIVE_TRACE(0x413FFA9Bu,cpu,fp,flags); /* je 0x413ffb1a */ if(equal())goto L413FFB1A;goto L413FFA9D;
L413FFA9D: FC_READER_NATIVE_TRACE(0x413FFA9Du,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x24] */ set(R::Ecx,load((g(R::Esi)+0x24u),4u,true));
 goto L413FFAA0;
L413FFAA0: FC_READER_NATIVE_TRACE(0x413FFAA0u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x28] */ set(R::Ebx,load((g(R::Esi)+0x28u),4u,true));
 goto L413FFAA3;
L413FFAA3: FC_READER_NATIVE_TRACE(0x413FFAA3u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0xffffffff */ store((g(R::Esi)+0x10u),0xFFFFFFFFu,4u,true);
 goto L413FFAAA;
L413FFAAA: FC_READER_NATIVE_TRACE(0x413FFAAAu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0 */ store((g(R::Esi)+0x30u),0x0u,4u,true);
 goto L413FFAB1;
L413FFAB1: FC_READER_NATIVE_TRACE(0x413FFAB1u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ecx */ store((g(R::Esi)+0x60u),g(R::Ecx),4u,true);
 goto L413FFAB4;
L413FFAB4: FC_READER_NATIVE_TRACE(0x413FFAB4u,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], ebx */ store((g(R::Esi)+0x4Cu),g(R::Ebx),4u,true);
 goto L413FFAB7;
L413FFAB7: FC_READER_NATIVE_TRACE(0x413FFAB7u,cpu,fp,flags); /* mov edx, dword ptr [eax] */ set(R::Edx,load((g(R::Eax)),4u,false));
 goto L413FFAB9;
L413FFAB9: FC_READER_NATIVE_TRACE(0x413FFAB9u,cpu,fp,flags); /* mov edi, ebx */ cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FFABB;
L413FFABB: FC_READER_NATIVE_TRACE(0x413FFABBu,cpu,fp,flags); /* cmp ecx, ebx */ {const U left=g(R::Ecx),right=g(R::Ebx);compare(left,right,32);}
 goto L413FFABD;
L413FFABD: FC_READER_NATIVE_TRACE(0x413FFABDu,cpu,fp,flags); /* je 0x413ffae3 */ if(equal())goto L413FFAE3;goto L413FFABF;
L413FFABF: FC_READER_NATIVE_TRACE(0x413FFABFu,cpu,fp,flags); /* mov edi, ecx */ cpu.reg(R::Edi)=cpu.reg(R::Ecx);
 goto L413FFAC1;
L413FFAC1: FC_READER_NATIVE_TRACE(0x413FFAC1u,cpu,fp,flags); /* nop word ptr cs:[eax + eax] */ /* native or exact successful-wrapper NOP */
 goto L413FFAD0;
L413FFAD0: FC_READER_NATIVE_TRACE(0x413FFAD0u,cpu,fp,flags); /* mov ecx, dword ptr [edi] */ set(R::Ecx,load((g(R::Edi)),4u,false));
 goto L413FFAD2;
L413FFAD2: FC_READER_NATIVE_TRACE(0x413FFAD2u,cpu,fp,flags); /* cmp dword ptr [ecx + 0xc], edx */ {const U left=load((g(R::Ecx)+0xCu),4u,false),right=g(R::Edx);compare(left,right,32);}
 goto L413FFAD5;
L413FFAD5: FC_READER_NATIVE_TRACE(0x413FFAD5u,cpu,fp,flags); /* je 0x413ffae0 */ if(equal())goto L413FFAE0;goto L413FFAD7;
L413FFAD7: FC_READER_NATIVE_TRACE(0x413FFAD7u,cpu,fp,flags); /* add edi, 4 */ {const U left=g(R::Edi),right=0x4u,result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L413FFADA;
L413FFADA: FC_READER_NATIVE_TRACE(0x413FFADAu,cpu,fp,flags); /* cmp edi, ebx */ {const U left=g(R::Edi),right=g(R::Ebx);compare(left,right,32);}
 goto L413FFADC;
L413FFADC: FC_READER_NATIVE_TRACE(0x413FFADCu,cpu,fp,flags); /* jne 0x413ffad0 */ if(!equal())goto L413FFAD0;goto L413FFADE;
L413FFADE: FC_READER_NATIVE_TRACE(0x413FFADEu,cpu,fp,flags); /* mov edi, ebx */ cpu.reg(R::Edi)=cpu.reg(R::Ebx);
 goto L413FFAE0;
L413FFAE0: FC_READER_NATIVE_TRACE(0x413FFAE0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L413FFAE3;
L413FFAE3: FC_READER_NATIVE_TRACE(0x413FFAE3u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L413FFAE6;
L413FFAE6: FC_READER_NATIVE_TRACE(0x413FFAE6u,cpu,fp,flags); /* mov eax, ecx */ cpu.reg(R::Eax)=cpu.reg(R::Ecx);
 goto L413FFAE8;
L413FFAE8: FC_READER_NATIVE_TRACE(0x413FFAE8u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L413FFAEA;
L413FFAEA: FC_READER_NATIVE_TRACE(0x413FFAEAu,cpu,fp,flags); /* sub ecx, eax */ {const U left=g(R::Ecx),right=g(R::Eax),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L413FFAEC;
L413FFAEC: FC_READER_NATIVE_TRACE(0x413FFAECu,cpu,fp,flags); /* sar ecx, 2 */ shift(R::Ecx,0x2u,true);
 goto L413FFAEF;
L413FFAEF: FC_READER_NATIVE_TRACE(0x413FFAEFu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x10] */ set(R::Ebx,load((g(R::Esi)+0x10u),4u,true));
 goto L413FFAF2;
L413FFAF2: FC_READER_NATIVE_TRACE(0x413FFAF2u,cpu,fp,flags); /* cmp ecx, ebx */ {const U left=g(R::Ecx),right=g(R::Ebx);compare(left,right,32);}
 goto L413FFAF4;
L413FFAF4: FC_READER_NATIVE_TRACE(0x413FFAF4u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x30] */ set(R::Eax,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFAF7;
L413FFAF7: FC_READER_NATIVE_TRACE(0x413FFAF7u,cpu,fp,flags); /* cmovg eax, edx */ if(greater())set(R::Eax,g(R::Edx));
 goto L413FFAFA;
L413FFAFA: FC_READER_NATIVE_TRACE(0x413FFAFAu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], eax */ store((g(R::Esi)+0x30u),g(R::Eax),4u,true);
 goto L413FFAFD;
L413FFAFD: FC_READER_NATIVE_TRACE(0x413FFAFDu,cpu,fp,flags); /* cmovg ebx, ecx */ if(greater())set(R::Ebx,g(R::Ecx));
 goto L413FFB00;
L413FFB00: FC_READER_NATIVE_TRACE(0x413FFB00u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ebx */ store((g(R::Esi)+0x10u),g(R::Ebx),4u,true);
 goto L413FFB03;
L413FFB03: FC_READER_NATIVE_TRACE(0x413FFB03u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x4c] */ set(R::Ebx,load((g(R::Esi)+0x4Cu),4u,true));
 goto L413FFB06;
L413FFB06: FC_READER_NATIVE_TRACE(0x413FFB06u,cpu,fp,flags); /* cmp edi, ebx */ {const U left=g(R::Edi),right=g(R::Ebx);compare(left,right,32);}
 goto L413FFB08;
L413FFB08: FC_READER_NATIVE_TRACE(0x413FFB08u,cpu,fp,flags); /* je 0x413ffb21 */ if(equal())goto L413FFB21;goto L413FFB0A;
L413FFB0A: FC_READER_NATIVE_TRACE(0x413FFB0Au,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L413FFB0D;
L413FFB0D: FC_READER_NATIVE_TRACE(0x413FFB0Du,cpu,fp,flags); /* add eax, 4 */ {const U left=g(R::Eax),right=0x4u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FFB10;
L413FFB10: FC_READER_NATIVE_TRACE(0x413FFB10u,cpu,fp,flags); /* cmp eax, dword ptr [esi + 0x14] */ {const U left=g(R::Eax),right=load((g(R::Esi)+0x14u),4u,true);compare(left,right,32);}
 goto L413FFB13;
L413FFB13: FC_READER_NATIVE_TRACE(0x413FFB13u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L413FFB16;
L413FFB16: FC_READER_NATIVE_TRACE(0x413FFB16u,cpu,fp,flags); /* jne 0x413ffab7 */ if(!equal())goto L413FFAB7;goto L413FFB18;
L413FFB18: FC_READER_NATIVE_TRACE(0x413FFB18u,cpu,fp,flags); /* jmp 0x413ffb21 */ goto L413FFB21;
L413FFB1A: FC_READER_NATIVE_TRACE(0x413FFB1Au,cpu,fp,flags); /* mov dword ptr [esi + 0x30], 0 */ store((g(R::Esi)+0x30u),0x0u,4u,true);
 goto L413FFB21;
L413FFB21: FC_READER_NATIVE_TRACE(0x413FFB21u,cpu,fp,flags); /* lea ecx, [esi + 0x78] */ set(R::Ecx,(g(R::Esi)+0x78u));
 goto L413FFB24;
L413FFB24: FC_READER_NATIVE_TRACE(0x413FFB24u,cpu,fp,flags); /* call 0x412a25c0 */ invoke(Algorithm::Destroy,0x413FFB24u);
 goto L413FFB29;
L413FFB29: FC_READER_NATIVE_TRACE(0x413FFB29u,cpu,fp,flags); /* lea ecx, [esi + 0x18] */ set(R::Ecx,(g(R::Esi)+0x18u));
 goto L413FFB2C;
L413FFB2C: FC_READER_NATIVE_TRACE(0x413FFB2Cu,cpu,fp,flags); /* call 0x412a25c0 */ invoke(Algorithm::Destroy,0x413FFB2Cu);
 goto L413FFB31;
L413FFB31: FC_READER_NATIVE_TRACE(0x413FFB31u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x30] */ set(R::Edx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFB34;
L413FFB34: FC_READER_NATIVE_TRACE(0x413FFB34u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x24] */ set(R::Ecx,load((g(R::Esi)+0x24u),4u,true));
 goto L413FFB37;
L413FFB37: FC_READER_NATIVE_TRACE(0x413FFB37u,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx);logical(left&right,32);}
 goto L413FFB39;
L413FFB39: FC_READER_NATIVE_TRACE(0x413FFB39u,cpu,fp,flags); /* je 0x413ffb6d */ if(equal())goto L413FFB6D;goto L413FFB3B;
L413FFB3B: FC_READER_NATIVE_TRACE(0x413FFB3Bu,cpu,fp,flags); /* mov edi, edx */ cpu.reg(R::Edi)=cpu.reg(R::Edx);
 goto L413FFB3D;
L413FFB3D: FC_READER_NATIVE_TRACE(0x413FFB3Du,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x2c] */ set(R::Eax,load((g(R::Esi)+0x2Cu),4u,true));
 goto L413FFB40;
L413FFB40: FC_READER_NATIVE_TRACE(0x413FFB40u,cpu,fp,flags); /* sub eax, ecx */ {const U left=g(R::Eax),right=g(R::Ecx),result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FFB42;
L413FFB42: FC_READER_NATIVE_TRACE(0x413FFB42u,cpu,fp,flags); /* cmp eax, 0x1000 */ {const U left=g(R::Eax),right=0x1000u;compare(left,right,32);}
 goto L413FFB47;
L413FFB47: FC_READER_NATIVE_TRACE(0x413FFB47u,cpu,fp,flags); /* jb 0x413ffb5f */ if(below())goto L413FFB5F;goto L413FFB49;
L413FFB49: FC_READER_NATIVE_TRACE(0x413FFB49u,cpu,fp,flags); /* mov edx, dword ptr [ecx - 4] */ set(R::Edx,load((g(R::Ecx)+0xFFFFFFFCu),4u,false));
 goto L413FFB4C;
L413FFB4C: FC_READER_NATIVE_TRACE(0x413FFB4Cu,cpu,fp,flags); /* add ecx, -4 */ {const U left=g(R::Ecx),right=0xFFFFFFFCu,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFB4F;
L413FFB4F: FC_READER_NATIVE_TRACE(0x413FFB4Fu,cpu,fp,flags); /* sub ecx, edx */ {const U left=g(R::Ecx),right=g(R::Edx),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L413FFB51;
L413FFB51: FC_READER_NATIVE_TRACE(0x413FFB51u,cpu,fp,flags); /* cmp ecx, 0x20 */ {const U left=g(R::Ecx),right=0x20u;compare(left,right,32);}
 goto L413FFB54;
L413FFB54: FC_READER_NATIVE_TRACE(0x413FFB54u,cpu,fp,flags); /* jae 0x413ffc2a */ if(!below())goto L413FFC2A;goto L413FFB5A;
L413FFB5A: FC_READER_NATIVE_TRACE(0x413FFB5Au,cpu,fp,flags); /* add eax, 0x23 */ {const U left=g(R::Eax),right=0x23u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L413FFB5D;
L413FFB5D: FC_READER_NATIVE_TRACE(0x413FFB5Du,cpu,fp,flags); /* mov ecx, edx */ cpu.reg(R::Ecx)=cpu.reg(R::Edx);
 goto L413FFB5F;
L413FFB5F: FC_READER_NATIVE_TRACE(0x413FFB5Fu,cpu,fp,flags); /* mov dword ptr [esp + 4], eax */ store((g(R::Esp)+0x4u),g(R::Eax),4u,true);
 goto L413FFB63;
L413FFB63: FC_READER_NATIVE_TRACE(0x413FFB63u,cpu,fp,flags); /* mov dword ptr [esp], ecx */ store((g(R::Esp)),g(R::Ecx),4u,true);
 goto L413FFB66;
L413FFB66: FC_READER_NATIVE_TRACE(0x413FFB66u,cpu,fp,flags); /* call 0x41da7be5 */ invoke(Algorithm::Release,0x413FFB66u);
 goto L413FFB6B;
L413FFB6B: FC_READER_NATIVE_TRACE(0x413FFB6Bu,cpu,fp,flags); /* mov edx, edi */ cpu.reg(R::Edx)=cpu.reg(R::Edi);
 goto L413FFB6D;
L413FFB6D: FC_READER_NATIVE_TRACE(0x413FFB6Du,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x210] */ set(R::Eax,load((g(R::Esi)+0x210u),4u,true));
 goto L413FFB73;
L413FFB73: FC_READER_NATIVE_TRACE(0x413FFB73u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L413FFB79;
L413FFB79: FC_READER_NATIVE_TRACE(0x413FFB79u,cpu,fp,flags); /* mov eax, edx */ cpu.reg(R::Eax)=cpu.reg(R::Edx);
 goto L413FFB7B;
L413FFB7B: FC_READER_NATIVE_TRACE(0x413FFB7Bu,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L413FFB7E;
L413FFB7E: FC_READER_NATIVE_TRACE(0x413FFB7Eu,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L413FFB7F;
L413FFB7F: FC_READER_NATIVE_TRACE(0x413FFB7Fu,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L413FFB80;
L413FFB80: FC_READER_NATIVE_TRACE(0x413FFB80u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L413FFB81;
L413FFB81: FC_READER_NATIVE_TRACE(0x413FFB81u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L413FFB82;
L413FFB82: FC_READER_NATIVE_TRACE(0x413FFB82u,cpu,fp,flags); /* ret 0x10 */ cpu.return_from_closed(parent.return_eip,16);return;
L413FFB85: FC_READER_NATIVE_TRACE(0x413FFB85u,cpu,fp,flags); /* mov dword ptr [esp], 0x424fd7a8 */ store((g(R::Esp)),0x424FD7A8u,4u,true);
 goto L413FFB8C;
L413FFB8C: FC_READER_NATIVE_TRACE(0x413FFB8Cu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x413FFB8Cu);
 goto L413FFB91;
L413FFB91: FC_READER_NATIVE_TRACE(0x413FFB91u,cpu,fp,flags); /* cmp dword ptr [0x424fd7a8], -1 */ {const U left=load((0x424FD7A8u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L413FFB98;
L413FFB98: FC_READER_NATIVE_TRACE(0x413FFB98u,cpu,fp,flags); /* jne 0x413febcb */ if(!equal())goto L413FEBCB;goto L413FFB9E;
L413FFB9E: FC_READER_NATIVE_TRACE(0x413FFB9Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x30], ebx */ store((g(R::Esi)+0x30u),g(R::Ebx),4u,true);
 goto L413FFBA1;
L413FFBA1: FC_READER_NATIVE_TRACE(0x413FFBA1u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L413FFBA6;
L413FFBA6: FC_READER_NATIVE_TRACE(0x413FFBA6u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L413FFBAC;
L413FFBAC: FC_READER_NATIVE_TRACE(0x413FFBACu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413FFBACu));
 goto L413FFBB3;
L413FFBB3: FC_READER_NATIVE_TRACE(0x413FFBB3u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L413FFBB6;
L413FFBB6: FC_READER_NATIVE_TRACE(0x413FFBB6u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L413FFBBC;
L413FFBBC: FC_READER_NATIVE_TRACE(0x413FFBBCu,cpu,fp,flags); /* jg 0x413ffcef */ if(greater())goto L413FFCEF;goto L413FFBC2;
L413FFBC2: FC_READER_NATIVE_TRACE(0x413FFBC2u,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 0 */ store((g(R::Esi)+0x218u),0x0u,4u,true);
 goto L413FFBCC;
L413FFBCC: FC_READER_NATIVE_TRACE(0x413FFBCCu,cpu,fp,flags); /* mov dword ptr [esp + 8], 0 */ store((g(R::Esp)+0x8u),0x0u,4u,true);
 goto L413FFBD4;
L413FFBD4: FC_READER_NATIVE_TRACE(0x413FFBD4u,cpu,fp,flags); /* mov dword ptr [esp + 4], 0xdd6c43f */ store((g(R::Esp)+0x4u),0xDD6C43Fu,4u,true);
 goto L413FFBDC;
L413FFBDC: FC_READER_NATIVE_TRACE(0x413FFBDCu,cpu,fp,flags); /* mov dword ptr [esp], 0xbc62981a */ store((g(R::Esp)),0xBC62981Au,4u,true);
 goto L413FFBE3;
L413FFBE3: FC_READER_NATIVE_TRACE(0x413FFBE3u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L413FFBE8;
L413FFBE8: FC_READER_NATIVE_TRACE(0x413FFBE8u,cpu,fp,flags); /* call 0x41b89800 */ property(0x413FFBE8u);
 goto L413FFBED;
L413FFBED: FC_READER_NATIVE_TRACE(0x413FFBEDu,cpu,fp,flags); /* sub esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FFBF0;
L413FFBF0: FC_READER_NATIVE_TRACE(0x413FFBF0u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L413FFBF6;
L413FFBF6: FC_READER_NATIVE_TRACE(0x413FFBF6u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L413FFBFC;
L413FFBFC: FC_READER_NATIVE_TRACE(0x413FFBFCu,cpu,fp,flags); /* ja 0x413ffc0e */ if(!(above()))unsupported("reader opaque alternative at413FFBFC");goto L413FFC0E;
L413FFC0E: FC_READER_NATIVE_TRACE(0x413FFC0Eu,cpu,fp,flags); /* mov dword ptr [0x424b0020], eax */ store((0x424B0020u),g(R::Eax),4u,false);
 goto L413FFC13;
L413FFC13: FC_READER_NATIVE_TRACE(0x413FFC13u,cpu,fp,flags); /* mov dword ptr [esp], 0x424fd7a8 */ store((g(R::Esp)),0x424FD7A8u,4u,true);
 goto L413FFC1A;
L413FFC1A: FC_READER_NATIVE_TRACE(0x413FFC1Au,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x413FFC1Au);
 goto L413FFC1F;
L413FFC1F: FC_READER_NATIVE_TRACE(0x413FFC1Fu,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x10] */ set(R::Edi,load((g(R::Esi)+0x10u),4u,true));
 goto L413FFC22;
L413FFC22: FC_READER_NATIVE_TRACE(0x413FFC22u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x30] */ set(R::Ebx,load((g(R::Esi)+0x30u),4u,true));
 goto L413FFC25;
L413FFC25: FC_READER_NATIVE_TRACE(0x413FFC25u,cpu,fp,flags); /* jmp 0x413febcb */ goto L413FEBCB;
L413FFC2A: FC_READER_NATIVE_TRACE(0x413FFC2Au,cpu,fp,flags); /* call 0x42028cef */ invoke(Algorithm::Terminal,0x413FFC2Au);
 goto L413FFC2F;
L413FFC2F: FC_READER_NATIVE_TRACE(0x413FFC2Fu,cpu,fp,flags); /* mov dword ptr [esp], 0x424fd7ac */ store((g(R::Esp)),0x424FD7ACu,4u,true);
 goto L413FFC36;
L413FFC36: FC_READER_NATIVE_TRACE(0x413FFC36u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x413FFC36u);
 goto L413FFC3B;
L413FFC3B: FC_READER_NATIVE_TRACE(0x413FFC3Bu,cpu,fp,flags); /* cmp dword ptr [0x424fd7ac], -1 */ {const U left=load((0x424FD7ACu),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L413FFC42;
L413FFC42: FC_READER_NATIVE_TRACE(0x413FFC42u,cpu,fp,flags); /* jne 0x413ff382 */ if(!equal())goto L413FF382;goto L413FFC48;
L413FFC48: FC_READER_NATIVE_TRACE(0x413FFC48u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], edi */ store((g(R::Esi)+0x50u),g(R::Edi),4u,true);
 goto L413FFC4B;
L413FFC4B: FC_READER_NATIVE_TRACE(0x413FFC4Bu,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L413FFC50;
L413FFC50: FC_READER_NATIVE_TRACE(0x413FFC50u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L413FFC56;
L413FFC56: FC_READER_NATIVE_TRACE(0x413FFC56u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413FFC56u));
 goto L413FFC5D;
L413FFC5D: FC_READER_NATIVE_TRACE(0x413FFC5Du,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L413FFC60;
L413FFC60: FC_READER_NATIVE_TRACE(0x413FFC60u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L413FFC66;
L413FFC66: FC_READER_NATIVE_TRACE(0x413FFC66u,cpu,fp,flags); /* jg 0x413ffd43 */ if(greater())goto L413FFD43;goto L413FFC6C;
L413FFC6C: FC_READER_NATIVE_TRACE(0x413FFC6Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x218], 3 */ store((g(R::Esi)+0x218u),0x3u,4u,true);
 goto L413FFC76;
L413FFC76: FC_READER_NATIVE_TRACE(0x413FFC76u,cpu,fp,flags); /* mov dword ptr [esp + 8], 0 */ store((g(R::Esp)+0x8u),0x0u,4u,true);
 goto L413FFC7E;
L413FFC7E: FC_READER_NATIVE_TRACE(0x413FFC7Eu,cpu,fp,flags); /* mov dword ptr [esp + 4], 0xa07b2cb7 */ store((g(R::Esp)+0x4u),0xA07B2CB7u,4u,true);
 goto L413FFC86;
L413FFC86: FC_READER_NATIVE_TRACE(0x413FFC86u,cpu,fp,flags); /* mov dword ptr [esp], 0x66a47c54 */ store((g(R::Esp)),0x66A47C54u,4u,true);
 goto L413FFC8D;
L413FFC8D: FC_READER_NATIVE_TRACE(0x413FFC8Du,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L413FFC92;
L413FFC92: FC_READER_NATIVE_TRACE(0x413FFC92u,cpu,fp,flags); /* call 0x41b89800 */ property(0x413FFC92u);
 goto L413FFC97;
L413FFC97: FC_READER_NATIVE_TRACE(0x413FFC97u,cpu,fp,flags); /* sub esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FFC9A;
L413FFC9A: FC_READER_NATIVE_TRACE(0x413FFC9Au,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L413FFCA0;
L413FFCA0: FC_READER_NATIVE_TRACE(0x413FFCA0u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L413FFCA6;
L413FFCA6: FC_READER_NATIVE_TRACE(0x413FFCA6u,cpu,fp,flags); /* ja 0x413ffcd3 */ if(!(above()))unsupported("reader opaque alternative at413FFCA6");goto L413FFCD3;
L413FFCD3: FC_READER_NATIVE_TRACE(0x413FFCD3u,cpu,fp,flags); /* mov dword ptr [0x424f4b24], eax */ store((0x424F4B24u),g(R::Eax),4u,false);
 goto L413FFCD8;
L413FFCD8: FC_READER_NATIVE_TRACE(0x413FFCD8u,cpu,fp,flags); /* mov dword ptr [esp], 0x424fd7ac */ store((g(R::Esp)),0x424FD7ACu,4u,true);
 goto L413FFCDF;
L413FFCDF: FC_READER_NATIVE_TRACE(0x413FFCDFu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x413FFCDFu);
 goto L413FFCE4;
L413FFCE4: FC_READER_NATIVE_TRACE(0x413FFCE4u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x10] */ set(R::Ebx,load((g(R::Esi)+0x10u),4u,true));
 goto L413FFCE7;
L413FFCE7: FC_READER_NATIVE_TRACE(0x413FFCE7u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x50] */ set(R::Edi,load((g(R::Esi)+0x50u),4u,true));
 goto L413FFCEA;
L413FFCEA: FC_READER_NATIVE_TRACE(0x413FFCEAu,cpu,fp,flags); /* jmp 0x413ff382 */ goto L413FF382;
L413FFCEF: FC_READER_NATIVE_TRACE(0x413FFCEFu,cpu,fp,flags); /* mov dword ptr [esp], 0x424b1c50 */ store((g(R::Esp)),0x424B1C50u,4u,true);
 goto L413FFCF6;
L413FFCF6: FC_READER_NATIVE_TRACE(0x413FFCF6u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x413FFCF6u);
 goto L413FFCFB;
L413FFCFB: FC_READER_NATIVE_TRACE(0x413FFCFBu,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L413FFD02;
L413FFD02: FC_READER_NATIVE_TRACE(0x413FFD02u,cpu,fp,flags); /* jne 0x413ffbc2 */ if(!equal())goto L413FFBC2;goto L413FFD08;
L413FFD08: FC_READER_NATIVE_TRACE(0x413FFD08u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L413FFD12;
L413FFD12: FC_READER_NATIVE_TRACE(0x413FFD12u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L413FFD1C;
L413FFD1C: FC_READER_NATIVE_TRACE(0x413FFD1Cu,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L413FFD26;
L413FFD26: FC_READER_NATIVE_TRACE(0x413FFD26u,cpu,fp,flags); /* mov dword ptr [esp], 0x412e8b30 */ store((g(R::Esp)),0x412E8B30u,4u,true);
 goto L413FFD2D;
L413FFD2D: FC_READER_NATIVE_TRACE(0x413FFD2Du,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x413FFD2Du);
 goto L413FFD32;
L413FFD32: FC_READER_NATIVE_TRACE(0x413FFD32u,cpu,fp,flags); /* mov dword ptr [esp], 0x424b1c50 */ store((g(R::Esp)),0x424B1C50u,4u,true);
 goto L413FFD39;
L413FFD39: FC_READER_NATIVE_TRACE(0x413FFD39u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x413FFD39u);
 goto L413FFD3E;
L413FFD3E: FC_READER_NATIVE_TRACE(0x413FFD3Eu,cpu,fp,flags); /* jmp 0x413ffbc2 */ goto L413FFBC2;
L413FFD43: FC_READER_NATIVE_TRACE(0x413FFD43u,cpu,fp,flags); /* mov dword ptr [esp], 0x424b1c50 */ store((g(R::Esp)),0x424B1C50u,4u,true);
 goto L413FFD4A;
L413FFD4A: FC_READER_NATIVE_TRACE(0x413FFD4Au,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x413FFD4Au);
 goto L413FFD4F;
L413FFD4F: FC_READER_NATIVE_TRACE(0x413FFD4Fu,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L413FFD56;
L413FFD56: FC_READER_NATIVE_TRACE(0x413FFD56u,cpu,fp,flags); /* jne 0x413ffc6c */ if(!equal())goto L413FFC6C;goto L413FFD5C;
L413FFD5C: FC_READER_NATIVE_TRACE(0x413FFD5Cu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L413FFD66;
L413FFD66: FC_READER_NATIVE_TRACE(0x413FFD66u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L413FFD70;
L413FFD70: FC_READER_NATIVE_TRACE(0x413FFD70u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L413FFD7A;
L413FFD7A: FC_READER_NATIVE_TRACE(0x413FFD7Au,cpu,fp,flags); /* mov dword ptr [esp], 0x412e8b30 */ store((g(R::Esp)),0x412E8B30u,4u,true);
 goto L413FFD81;
L413FFD81: FC_READER_NATIVE_TRACE(0x413FFD81u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x413FFD81u);
 goto L413FFD86;
L413FFD86: FC_READER_NATIVE_TRACE(0x413FFD86u,cpu,fp,flags); /* mov dword ptr [esp], 0x424b1c50 */ store((g(R::Esp)),0x424B1C50u,4u,true);
 goto L413FFD8D;
L413FFD8D: FC_READER_NATIVE_TRACE(0x413FFD8Du,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x413FFD8Du);
 goto L413FFD92;
L413FFD92: FC_READER_NATIVE_TRACE(0x413FFD92u,cpu,fp,flags); /* jmp 0x413ffc6c */ goto L413FFC6C;
 }
};
}
void read_target_feedback_reader_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderNativeComponents& components,TargetFeedbackReaderNativeOrigins origins){ReaderSource(call,cpu,fp,flags,components,origins,nullptr,nullptr,nullptr,nullptr).run();}
void read_target_feedback_reader_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderBaselineNativeComponents& components,TargetFeedbackReaderNativeOrigins origins){ReaderSource(call,cpu,fp,flags,components.common,origins,&components,nullptr,nullptr,nullptr).run();}
void read_target_feedback_reader_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderPolicyNativeComponents& components,TargetFeedbackReaderNativeOrigins origins){ReaderSource(call,cpu,fp,flags,components.source.common,origins,&components.source,&components,nullptr,nullptr).run();}
void read_target_feedback_reader_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderConnectedNativeComponents& components,TargetFeedbackReaderNativeOrigins origins){ReaderSource(call,cpu,fp,flags,components.source.common,origins,&components.source,nullptr,&components,nullptr).run();}
void read_target_feedback_reader_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,TargetFeedbackReaderConnectedNativeComponents& components,NativeFmodSharedNativeComponents& fmod,TargetFeedbackReaderNativeOrigins origins){ReaderSource(call,cpu,fp,flags,components.source.common,origins,&components.source,nullptr,&components,&fmod).run();}
}
