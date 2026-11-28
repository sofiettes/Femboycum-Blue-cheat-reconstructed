#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_context_shared_native.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/candidate_matrix_processor_shared_native.hpp"
#include "fc/candidate_history_lookup_shared_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_ENTRY_TEST_SHARED_NATIVE_TRACE
#define FC_ENTRY_TEST_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
enum class Algorithm {Index,Lookup,Time,Entity,Player,ActorIndex,Integer,Formatter,Copy,Process,Header,Footer,Atexit};
// Capture the four selected lanes before the single destination write. Unused
// source bytes remain lazy, including when both register operands alias.
void entry_test_shuffle_lanes(CandidateNativeFpState& fp,U destination,U source,U control){
 std::array<std::uint8_t,16> result{};
 for(U lane=0;lane<4;++lane){const U selected=(control>>(lane*2))&3u;const auto bytes=fp.read_field({Field::XmmRegister,std::uint8_t(lane<2?destination:source)},selected*4,4);for(U n=0;n<4;++n)result[lane*4+n]=bytes.bytes[n];}
 fp.write_field({Field::XmmRegister,std::uint8_t(destination)},0,result);
}
class EntryTestSource {
 CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
 CandidateNativeConditionState& flags;CandidateEntryTestSharedNativeComponents& c;U captured_integer_table{};
 CandidateEntryTestSourceNativeComponents* source_children;
 CandidateEntryTestMatrixNativeComponents* matrix_children;
 CandidateEntryTestConnectedNativeComponents* connected_children;
 NativeFmodSharedNativeComponents* fmod_source;
 U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
 U load(U a,U n,bool stack){const auto bytes=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(bytes.size()!=n)unsupported("EntryTest short integer operand");U value=0;for(U i=0;i<n;++i)value|=U(bytes[i])<<(i*8);return value;}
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
 static void aligned(U address){if(address&15u)unsupported("EntryTest legacy packed memory requires16-byte alignment");}
 CandidateNativeFpBytes capture(U address,U count,bool stack){const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);if(bytes.size()!=count)unsupported("EntryTest short FP operand");CandidateNativeFpBytes out{};out.size=static_cast<std::uint8_t>(count);for(U n=0;n<count;++n)out.bytes[n]=bytes[n];return out;}
 void xmm_load(U address,U destination,U count,bool stack,bool packed){if(packed)aligned(address);const auto low=capture(address,count,stack);std::array<std::uint8_t,16> out{};for(U n=0;n<count;++n)out[n]=low.bytes[n];fp.write_field(xmm(destination),0,out);}
 void xmm_store(U address,U source,U count,bool stack,bool packed){if(packed)aligned(address);const auto value=fp.read_field(xmm(source),0,count);if(stack)cpu.write_stack_bytes(address,{value.bytes.data(),count});else cpu.storage().write_bytes(address,{value.bytes.data(),count});}
 enum class Bits {And,AndNot,Or,Xor};
 void bit_register(U destination,U source,Bits op){if(op==Bits::Xor&&destination==source){std::array<std::uint8_t,16> zero{};fp.write_field(xmm(destination),0,zero);return;}const auto left=fp.read_field(xmm(destination),0,16),right=fp.read_field(xmm(source),0,16);bit_write(destination,left,right,op);}
 void bit_write(U destination,const CandidateNativeFpBytes& left,const CandidateNativeFpBytes& right,Bits op){std::array<std::uint8_t,16> result{};for(U n=0;n<16;++n){const auto a=left.bytes[n],b=right.bytes[n];result[n]=op==Bits::And?std::uint8_t(a&b):op==Bits::AndNot?std::uint8_t(std::uint8_t(~a)&b):op==Bits::Or?std::uint8_t(a|b):std::uint8_t(a^b);}fp.write_field(xmm(destination),0,result);}
 void bit_memory(U address,U destination,Bits op,bool stack){aligned(address);const auto right=capture(address,16,stack),left=fp.read_field(xmm(destination),0,16);bit_write(destination,left,right,op);}
 void shuffle(U destination,U source,U control){entry_test_shuffle_lanes(fp,destination,source,control);}
 void numeric(U site,Op opcode,U destination,U source,Kind kind,U token=0,bool stack=false,U width=4){CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;if(kind==Kind::CapturedSigned32){request.captured_operand.size=4;for(U n=0;n<4;++n)request.captured_operand.bytes[n]=std::uint8_t(token>>(n*8));}if(kind==Kind::CapturedMemory){request.captured_operand=capture(token,width,stack);request.origin.memory_token=token;}

  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(opcode==Op::Fstp32&&prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto bytes=prepared.result_bytes();if(stack)cpu.write_stack_bytes(token,{bytes.bytes.data(),bytes.size});else cpu.storage().write_bytes(token,{bytes.bytes.data(),bytes.size});}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("EntryTest FP exception delivered; native OS continuation unavailable");}
 void unpack_pd_memory(U to,U a){aligned(a);const auto low=fp.read_field(xmm(to),0,8),right=capture(a,16,false);std::array<std::uint8_t,16> out{};for(U n=0;n<8;++n){out[n]=low.bytes[n];out[n+8]=right.bytes[n];}fp.write_field(xmm(to),0,out);}
 void unpack_low(U destination,U source){const auto left=fp.read_field(xmm(destination),0,8),right=fp.read_field(xmm(source),0,8);std::array<std::uint8_t,16> out{};for(U lane=0;lane<2;++lane)for(U b=0;b<4;++b){out[lane*8+b]=left.bytes[lane*4+b];out[lane*8+4+b]=right.bytes[lane*4+b];}fp.write_field(xmm(destination),0,out);}
 void vector_integer(U to,U value){std::array<std::uint8_t,16> out{};for(U n=0;n<4;++n)out[n]=std::uint8_t(value>>(n*8));fp.write_field(xmm(to),0,out);}
 U vector_low(U from){const auto b=fp.read_field(xmm(from),0,4);U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
 void unpack_integer(U to,U from,U width){const auto a=fp.read_field(xmm(to),0,8),b=fp.read_field(xmm(from),0,8);std::array<std::uint8_t,16> out{};for(U n=0;n<8/width;++n)for(U k=0;k<width;++k){out[n*width*2+k]=a.bytes[n*width+k];out[n*width*2+width+k]=b.bytes[n*width+k];}fp.write_field(xmm(to),0,out);}
 void add_packed_integer(U to,U from){const auto a=fp.read_field(xmm(to),0,16),b=fp.read_field(xmm(from),0,16);std::array<std::uint8_t,16> out{};for(U n=0;n<4;++n){U left=0,right=0;for(U k=0;k<4;++k){left|=U(a.bytes[n*4+k])<<(k*8);right|=U(b.bytes[n*4+k])<<(k*8);}const U sum=left+right;for(U k=0;k<4;++k)out[n*4+k]=std::uint8_t(sum>>(k*8));}fp.write_field(xmm(to),0,out);}
 void shuffle_dwords(U to,U from,U control){std::array<std::uint8_t,16> out{};for(U n=0;n<4;++n){const auto b=fp.read_field(xmm(from),((control>>(n*2))&3)*4,4);for(U k=0;k<4;++k)out[n*4+k]=b.bytes[k];}fp.write_field(xmm(to),0,out);}
 void multiply_integer(R to,U left,U right){const auto product=std::int64_t(std::bit_cast<std::int32_t>(left))*std::int64_t(std::bit_cast<std::int32_t>(right));set(to,U(product));const bool overflow=product<-0x80000000ll||product>0x7FFFFFFFll;flags.apply({0x801,overflow?0x801u:0u,0xD4});}
 void invoke(Algorithm operation,U site,U table=0,U target=0){const U size=operation==Algorithm::Integer?2u:operation==Algorithm::Player?6u:operation==Algorithm::Entity||operation==Algorithm::ActorIndex?3u:5u;const auto call=cpu.begin_call(site,size);
 if(operation==Algorithm::Index&&source_children){adjust_candidate_history_index_with_abi_baseline_ordinary(call,cpu,fp,flags,source_children->index);return;}
 if(operation==Algorithm::Process&&matrix_children){process_candidate_entry_matrices_with_abi_ordinary(call,cpu,fp,flags,matrix_children->matrices);return;}
 if(operation==Algorithm::Lookup&&connected_children){if(fmod_source)find_candidate_history_with_abi_baseline_ordinary(call,cpu,fp,flags,connected_children->lookup,*fmod_source);else find_candidate_history_with_abi_baseline_ordinary(call,cpu,fp,flags,connected_children->lookup);return;}
 CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
 switch(operation){
 case Algorithm::Index:c.effects.adjust_history_index_413341e0(entry,before);break;
 case Algorithm::Lookup:c.effects.find_history_4135f0e0(entry,before);break;
 case Algorithm::Time:c.effects.time_414f2d80(entry,before);break;
 case Algorithm::Entity:c.effects.entity_list_virtual0c_from_target(entry,before,table,target);break;
 case Algorithm::Player:c.effects.actor_virtual278_from_target(entry,before,table,target);break;
 case Algorithm::ActorIndex:c.effects.actor_index_virtual28_from_target(entry,before,table,target);break;
 case Algorithm::Integer:c.effects.integer_virtual34_from_target(entry,before,table,target);break;
 case Algorithm::Formatter:c.effects.formatter_41bc0660(entry,before);break;
 case Algorithm::Copy:c.effects.copy_4200c9a0(entry,before);break;
 case Algorithm::Process:c.effects.process_matrices_41b6d170(entry,before);break;
 case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;
 case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
 case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
 }joint.complete();}
 void context(U site){const auto call=cpu.begin_call(site,5);candidate_context_with_abi_ordinary(call,cpu,flags);}
 void property(U site){const auto call=cpu.begin_call(site,5);lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);}
public:
 EntryTestSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestSharedNativeComponents& components,CandidateEntryTestSourceNativeComponents* source_components=nullptr,CandidateEntryTestMatrixNativeComponents* matrix_components=nullptr,CandidateEntryTestConnectedNativeComponents* connected_components=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr):parent(call),cpu(cpu),fp(fp),flags(flags),c(components),source_children(source_components),matrix_children(matrix_components),connected_children(connected_components),fmod_source(fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("EntryTest entry ESP differs from issued CALL");}
 void run(){goto L413FFE80;
L413FFE80: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE80u,cpu,fp,flags); /* push ebp */ cpu.push_word(g(R::Ebp));
 goto L413FFE81;
L413FFE81: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE81u,cpu,fp,flags); /* mov ebp, esp */ cpu.reg(R::Ebp)=cpu.reg(R::Esp);
 goto L413FFE83;
L413FFE83: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE83u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L413FFE84;
L413FFE84: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE84u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L413FFE85;
L413FFE85: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE85u,cpu,fp,flags); /* push esi */ cpu.push_word(g(R::Esi));
 goto L413FFE86;
L413FFE86: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE86u,cpu,fp,flags); /* and esp, 0xfffffff0 */ {const U result=(g(R::Esp))&(0xFFFFFFF0u);set(R::Esp,result);logical(result,32);}
 goto L413FFE89;
L413FFE89: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE89u,cpu,fp,flags); /* sub esp, 0x100 */ {const U left=g(R::Esp),right=0x100u,result=left-right;set(R::Esp,result);arithmetic(left,right,result,false,32);}
 goto L413FFE8F;
L413FFE8F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE8Fu,cpu,fp,flags); /* mov esi, esp */ cpu.reg(R::Esi)=cpu.reg(R::Esp);
 goto L413FFE91;
L413FFE91: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE91u,cpu,fp,flags); /* mov dword ptr [esi + 0xe8], ebp */ store((g(R::Esi)+0xE8u),g(R::Ebp),4u,true);
 goto L413FFE97;
L413FFE97: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE97u,cpu,fp,flags); /* mov dword ptr [esi + 0xec], esp */ store((g(R::Esi)+0xECu),g(R::Esp),4u,true);
 goto L413FFE9D;
L413FFE9D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFE9Du,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L413FFEA7;
L413FFEA7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEA7u,cpu,fp,flags); /* lea eax, [esi + 0xf0] */ set(R::Eax,(g(R::Esi)+0xF0u));
 goto L413FFEAD;
L413FFEAD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEADu,cpu,fp,flags); /* mov dword ptr [esi + 0xf4], 0x413f80e0 */ store((g(R::Esi)+0xF4u),0x413F80E0u,4u,true);
 goto L413FFEB7;
L413FFEB7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEB7u,cpu,fp,flags); /* mov edx, dword ptr fs:[0] */ set(R::Edx,cpu.exception_chain_head());
 goto L413FFEBE;
L413FFEBE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEBEu,cpu,fp,flags); /* mov dword ptr [esi + 0xf0], edx */ store((g(R::Esi)+0xF0u),g(R::Edx),4u,true);
 goto L413FFEC4;
L413FFEC4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEC4u,cpu,fp,flags); /* mov dword ptr fs:[0], eax */ cpu.define_exception_chain_head(g(R::Eax));
 goto L413FFECA;
L413FFECA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFECAu,cpu,fp,flags); /* mov eax, dword ptr [0x424b004c] */ set(R::Eax,load((0x424B004Cu),4u,false));
 goto L413FFECF;
L413FFECF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFECFu,cpu,fp,flags); /* mov dword ptr [esi + 0x34], eax */ store((g(R::Esi)+0x34u),g(R::Eax),4u,true);
 goto L413FFED2;
L413FFED2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFED2u,cpu,fp,flags); /* mov eax, dword ptr [ecx + 0x3c] */ set(R::Eax,load((g(R::Ecx)+0x3Cu),4u,false));
 goto L413FFED5;
L413FFED5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFED5u,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L413FFED7;
L413FFED7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFED7u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,true);
 goto L413FFEDA;
L413FFEDA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEDAu,cpu,fp,flags); /* cmp eax, 0x41 */ {const U left=g(R::Eax),right=0x41u;compare(left,right,32);}
 goto L413FFEDD;
L413FFEDD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFEDDu,cpu,fp,flags); /* jb 0x413fff11 */ if(!(below()))unsupported("EntryTest opaque alternative at413FFEDD");goto L413FFF11;
L413FFF11: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF11u,cpu,fp,flags); /* mov dword ptr [esi + 0xc], ecx */ store((g(R::Esi)+0xCu),g(R::Ecx),4u,true);
 goto L413FFF14;
L413FFF14: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF14u,cpu,fp,flags); /* mov eax, 0xa6f7eed3 */ set(R::Eax,0xA6F7EED3u);
 goto L413FFF19;
L413FFF19: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF19u,cpu,fp,flags); /* sub eax, 0x5848f957 */ {const U left=g(R::Eax),right=0x5848F957u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FFF1E;
L413FFF1E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF1Eu,cpu,fp,flags); /* xor eax, 0x65f232a */ {const U result=(g(R::Eax))^(0x65F232Au);set(R::Eax,result);logical(result,32);}
 goto L413FFF23;
L413FFF23: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF23u,cpu,fp,flags); /* rol eax, 9 */ rotate(R::Eax,0x9u,true);
 goto L413FFF26;
L413FFF26: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF26u,cpu,fp,flags); /* sub eax, 0x63aeac91 */ {const U left=g(R::Eax),right=0x63AEAC91u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L413FFF2B;
L413FFF2B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF2Bu,cpu,fp,flags); /* jmp 0x413fff2d */ goto L413FFF2D;
L413FFF2D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF2Du,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0x270] */ set(R::Ecx,load((g(R::Eax)+0x270u),4u,false));
 goto L413FFF33;
L413FFF33: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF33u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x26c] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x26Cu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFF39;
L413FFF39: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF39u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x30] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x30u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFF3C;
L413FFF3C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF3Cu,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x2e8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x2E8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFF42;
L413FFF42: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF42u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x2bc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x2BCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFF48;
L413FFF48: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF48u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x23c] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x23Cu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L413FFF4E;
L413FFF4E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF4Eu,cpu,fp,flags); /* movd xmm1, ecx */ vector_integer(1,g(R::Ecx));
 goto L413FFF52;
L413FFF52: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF52u,cpu,fp,flags); /* pxor xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L413FFF56;
L413FFF56: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF56u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x274] */ vector_integer(2,load((g(R::Eax)+0x274u),4u,false));
 goto L413FFF5E;
L413FFF5E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF5Eu,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack_integer(2,0,1);
 goto L413FFF62;
L413FFF62: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF62u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack_integer(2,0,2);
 goto L413FFF66;
L413FFF66: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF66u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x278] */ vector_integer(3,load((g(R::Eax)+0x278u),4u,false));
 goto L413FFF6E;
L413FFF6E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF6Eu,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L413FFF72;
L413FFF72: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF72u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L413FFF76;
L413FFF76: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF76u,cpu,fp,flags); /* paddd xmm3, xmm2 */ add_packed_integer(3,2);
 goto L413FFF7A;
L413FFF7A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF7Au,cpu,fp,flags); /* movd xmm4, dword ptr [eax + 0x27c] */ vector_integer(4,load((g(R::Eax)+0x27Cu),4u,false));
 goto L413FFF82;
L413FFF82: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF82u,cpu,fp,flags); /* punpcklbw xmm4, xmm0 */ unpack_integer(4,0,1);
 goto L413FFF86;
L413FFF86: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF86u,cpu,fp,flags); /* punpcklwd xmm4, xmm0 */ unpack_integer(4,0,2);
 goto L413FFF8A;
L413FFF8A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF8Au,cpu,fp,flags); /* paddd xmm4, xmm3 */ add_packed_integer(4,3);
 goto L413FFF8E;
L413FFF8E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF8Eu,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x280] */ vector_integer(2,load((g(R::Eax)+0x280u),4u,false));
 goto L413FFF96;
L413FFF96: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF96u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack_integer(2,0,1);
 goto L413FFF9A;
L413FFF9A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF9Au,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack_integer(2,0,2);
 goto L413FFF9E;
L413FFF9E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFF9Eu,cpu,fp,flags); /* paddd xmm2, xmm4 */ add_packed_integer(2,4);
 goto L413FFFA2;
L413FFFA2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFA2u,cpu,fp,flags); /* paddd xmm2, xmm1 */ add_packed_integer(2,1);
 goto L413FFFA6;
L413FFFA6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFA6u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x284] */ vector_integer(1,load((g(R::Eax)+0x284u),4u,false));
 goto L413FFFAE;
L413FFFAE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFAEu,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack_integer(1,0,1);
 goto L413FFFB2;
L413FFFB2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFB2u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack_integer(1,0,2);
 goto L413FFFB6;
L413FFFB6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFB6u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x288] */ vector_integer(3,load((g(R::Eax)+0x288u),4u,false));
 goto L413FFFBE;
L413FFFBE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFBEu,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L413FFFC2;
L413FFFC2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFC2u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L413FFFC6;
L413FFFC6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFC6u,cpu,fp,flags); /* paddd xmm3, xmm1 */ add_packed_integer(3,1);
 goto L413FFFCA;
L413FFFCA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFCAu,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x28c] */ vector_integer(1,load((g(R::Eax)+0x28Cu),4u,false));
 goto L413FFFD2;
L413FFFD2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFD2u,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack_integer(1,0,1);
 goto L413FFFD6;
L413FFFD6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFD6u,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack_integer(1,0,2);
 goto L413FFFDA;
L413FFFDA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFDAu,cpu,fp,flags); /* paddd xmm1, xmm3 */ add_packed_integer(1,3);
 goto L413FFFDE;
L413FFFDE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFDEu,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x290] */ vector_integer(3,load((g(R::Eax)+0x290u),4u,false));
 goto L413FFFE6;
L413FFFE6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFE6u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L413FFFEA;
L413FFFEA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFEAu,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L413FFFEE;
L413FFFEE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFEEu,cpu,fp,flags); /* paddd xmm3, xmm1 */ add_packed_integer(3,1);
 goto L413FFFF2;
L413FFFF2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFF2u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x294] */ vector_integer(1,load((g(R::Eax)+0x294u),4u,false));
 goto L413FFFFA;
L413FFFFA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFFAu,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack_integer(1,0,1);
 goto L413FFFFE;
L413FFFFE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x413FFFFEu,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack_integer(1,0,2);
 goto L41400002;
L41400002: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400002u,cpu,fp,flags); /* paddd xmm1, xmm3 */ add_packed_integer(1,3);
 goto L41400006;
L41400006: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400006u,cpu,fp,flags); /* paddd xmm1, xmm2 */ add_packed_integer(1,2);
 goto L4140000A;
L4140000A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140000Au,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x298] */ vector_integer(2,load((g(R::Eax)+0x298u),4u,false));
 goto L41400012;
L41400012: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400012u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack_integer(2,0,1);
 goto L41400016;
L41400016: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400016u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack_integer(2,0,2);
 goto L4140001A;
L4140001A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140001Au,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x29c] */ vector_integer(3,load((g(R::Eax)+0x29Cu),4u,false));
 goto L41400022;
L41400022: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400022u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L41400026;
L41400026: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400026u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L4140002A;
L4140002A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140002Au,cpu,fp,flags); /* paddd xmm3, xmm2 */ add_packed_integer(3,2);
 goto L4140002E;
L4140002E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140002Eu,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x2a0] */ vector_integer(2,load((g(R::Eax)+0x2A0u),4u,false));
 goto L41400036;
L41400036: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400036u,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack_integer(2,0,1);
 goto L4140003A;
L4140003A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140003Au,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack_integer(2,0,2);
 goto L4140003E;
L4140003E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140003Eu,cpu,fp,flags); /* paddd xmm2, xmm3 */ add_packed_integer(2,3);
 goto L41400042;
L41400042: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400042u,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x2a4] */ vector_integer(3,load((g(R::Eax)+0x2A4u),4u,false));
 goto L4140004A;
L4140004A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140004Au,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L4140004E;
L4140004E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140004Eu,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L41400052;
L41400052: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400052u,cpu,fp,flags); /* paddd xmm3, xmm2 */ add_packed_integer(3,2);
 goto L41400056;
L41400056: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400056u,cpu,fp,flags); /* movd xmm2, dword ptr [eax + 0x2a8] */ vector_integer(2,load((g(R::Eax)+0x2A8u),4u,false));
 goto L4140005E;
L4140005E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140005Eu,cpu,fp,flags); /* punpcklbw xmm2, xmm0 */ unpack_integer(2,0,1);
 goto L41400062;
L41400062: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400062u,cpu,fp,flags); /* punpcklwd xmm2, xmm0 */ unpack_integer(2,0,2);
 goto L41400066;
L41400066: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400066u,cpu,fp,flags); /* paddd xmm2, xmm3 */ add_packed_integer(2,3);
 goto L4140006A;
L4140006A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140006Au,cpu,fp,flags); /* movd xmm3, dword ptr [eax + 0x2ac] */ vector_integer(3,load((g(R::Eax)+0x2ACu),4u,false));
 goto L41400072;
L41400072: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400072u,cpu,fp,flags); /* punpcklbw xmm3, xmm0 */ unpack_integer(3,0,1);
 goto L41400076;
L41400076: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400076u,cpu,fp,flags); /* punpcklwd xmm3, xmm0 */ unpack_integer(3,0,2);
 goto L4140007A;
L4140007A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140007Au,cpu,fp,flags); /* paddd xmm3, xmm2 */ add_packed_integer(3,2);
 goto L4140007E;
L4140007E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140007Eu,cpu,fp,flags); /* paddd xmm3, xmm1 */ add_packed_integer(3,1);
 goto L41400082;
L41400082: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400082u,cpu,fp,flags); /* movd xmm1, dword ptr [eax + 0x2b0] */ vector_integer(1,load((g(R::Eax)+0x2B0u),4u,false));
 goto L4140008A;
L4140008A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140008Au,cpu,fp,flags); /* punpcklbw xmm1, xmm0 */ unpack_integer(1,0,1);
 goto L4140008E;
L4140008E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140008Eu,cpu,fp,flags); /* punpcklwd xmm1, xmm0 */ unpack_integer(1,0,2);
 goto L41400092;
L41400092: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400092u,cpu,fp,flags); /* paddd xmm1, xmm3 */ add_packed_integer(1,3);
 goto L41400096;
L41400096: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400096u,cpu,fp,flags); /* pshufd xmm0, xmm1, 0xee */ shuffle_dwords(0,1,0xEEu);
 goto L4140009B;
L4140009B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140009Bu,cpu,fp,flags); /* paddd xmm0, xmm1 */ add_packed_integer(0,1);
 goto L4140009F;
L4140009F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140009Fu,cpu,fp,flags); /* pshufd xmm1, xmm0, 0x55 */ shuffle_dwords(1,0,0x55u);
 goto L414000A4;
L414000A4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000A4u,cpu,fp,flags); /* paddd xmm1, xmm0 */ add_packed_integer(1,0);
 goto L414000A8;
L414000A8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000A8u,cpu,fp,flags); /* movd ecx, xmm1 */ set(R::Ecx,vector_low(1));
 goto L414000AC;
L414000AC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000ACu,cpu,fp,flags); /* mov eax, 0x79a719 */ set(R::Eax,0x79A719u);
 goto L414000B1;
L414000B1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B2;
L414000B2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B3;
L414000B3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B4;
L414000B4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B5;
L414000B5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B6;
L414000B6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B7;
L414000B7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B8;
L414000B8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000B9;
L414000B9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000B9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BA;
L414000BA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BB;
L414000BB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BC;
L414000BC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BD;
L414000BD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BDu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BE;
L414000BE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BEu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000BF;
L414000BF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000BFu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C0;
L414000C0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C1;
L414000C1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C2;
L414000C2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C3;
L414000C3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C4;
L414000C4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C5;
L414000C5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C6;
L414000C6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C7;
L414000C7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C8;
L414000C8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000C9;
L414000C9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000C9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000CA;
L414000CA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000CAu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000CB;
L414000CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000CBu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000CC;
L414000CC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000CCu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414000CD;
L414000CD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000CDu,cpu,fp,flags); /* jmp 0x414000cf */ goto L414000CF;
L414000CF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000CFu,cpu,fp,flags); /* mov dword ptr [esi + 0x90], eax */ store((g(R::Esi)+0x90u),g(R::Eax),4u,true);
 goto L414000D5;
L414000D5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000D5u,cpu,fp,flags); /* cmp dword ptr [esi + 0x90], ecx */ {const U left=load((g(R::Esi)+0x90u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L414000DB;
L414000DB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414000DBu,cpu,fp,flags); /* jmp 0x41400105 */ goto L41400105;
L41400105: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400105u,cpu,fp,flags); /* mov eax, dword ptr fs:[0x30] */ set(R::Eax,c.common.peb_object());
 goto L4140010B;
L4140010B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140010Bu,cpu,fp,flags); /* mov ecx, dword ptr [eax + 0xa8] */ set(R::Ecx,load((g(R::Eax)+0xA8u),4u,false));
 goto L41400111;
L41400111: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400111u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xa4] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xA4u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41400117;
L41400117: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400117u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xb8] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xB8u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4140011D;
L4140011D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140011Du,cpu,fp,flags); /* add ecx, dword ptr [eax + 0xbc] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0xBCu),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41400123;
L41400123: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400123u,cpu,fp,flags); /* add ecx, dword ptr [eax + 0x64] */ {const U left=g(R::Ecx),right=load((g(R::Eax)+0x64u),4u,false),result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L41400126;
L41400126: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400126u,cpu,fp,flags); /* mov eax, 0xe9c1361c */ set(R::Eax,0xE9C1361Cu);
 goto L4140012B;
L4140012B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140012Bu,cpu,fp,flags); /* xor eax, 0x1e04dc24 */ {const U result=(g(R::Eax))^(0x1E04DC24u);set(R::Eax,result);logical(result,32);}
 goto L41400130;
L41400130: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400130u,cpu,fp,flags); /* add eax, 0xe445793 */ {const U left=g(R::Eax),right=0xE445793u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41400135;
L41400135: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400135u,cpu,fp,flags); /* ror eax, 0x15 */ rotate(R::Eax,0x15u,false);
 goto L41400138;
L41400138: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400138u,cpu,fp,flags); /* ror edi, 0x20 */ rotate(R::Edi,0x20u,false);
 goto L4140013B;
L4140013B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140013Bu,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L4140013E;
L4140013E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140013Eu,cpu,fp,flags); /* xor eax, 0x629c5bc6 */ {const U result=(g(R::Eax))^(0x629C5BC6u);set(R::Eax,result);logical(result,32);}
 goto L41400143;
L41400143: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400143u,cpu,fp,flags); /* sub eax, 0x309203d6 */ {const U left=g(R::Eax),right=0x309203D6u,result=left-right;set(R::Eax,result);arithmetic(left,right,result,false,32);}
 goto L41400148;
L41400148: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400148u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400149;
L41400149: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400149u,cpu,fp,flags); /* mov dword ptr [esi + 0x90], eax */ store((g(R::Esi)+0x90u),g(R::Eax),4u,true);
 goto L4140014F;
L4140014F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140014Fu,cpu,fp,flags); /* cmp dword ptr [esi + 0x90], ecx */ {const U left=load((g(R::Esi)+0x90u),4u,true),right=g(R::Ecx);compare(left,right,32);}
 goto L41400155;
L41400155: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400155u,cpu,fp,flags); /* je 0x41400187 */ if(!(equal()))unsupported("EntryTest opaque alternative at41400155");goto L41400187;
L41400187: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400187u,cpu,fp,flags); /* mov eax, 0x6db2d82a */ set(R::Eax,c.operands.instruction_operand_word(0x41400188u));
 goto L4140018C;
L4140018C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140018Cu,cpu,fp,flags); /* ror ebx, 0x20 */ rotate(R::Ebx,0x20u,false);
 goto L4140018F;
L4140018F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140018Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400190;
L41400190: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400190u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400191;
L41400191: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400191u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400192;
L41400192: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400192u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400193;
L41400193: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400193u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400194;
L41400194: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400194u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400195;
L41400195: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400195u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400196;
L41400196: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400196u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400197;
L41400197: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400197u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400198;
L41400198: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400198u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L41400199;
L41400199: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400199u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4140019A;
L4140019A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140019Au,cpu,fp,flags); /* ror ecx, 0x20 */ rotate(R::Ecx,0x20u,false);
 goto L4140019D;
L4140019D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140019Du,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4140019E;
L4140019E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140019Eu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L4140019F;
L4140019F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140019Fu,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A0;
L414001A0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A0u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A1;
L414001A1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A1u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A2;
L414001A2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A2u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A3;
L414001A3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A3u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A4;
L414001A4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A4u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A5;
L414001A5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A5u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A6;
L414001A6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A6u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A7;
L414001A7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A7u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A8;
L414001A8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A8u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001A9;
L414001A9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001A9u,cpu,fp,flags); /* nop  */ /* native or exact successful-wrapper NOP */
 goto L414001AA;
L414001AA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001AAu,cpu,fp,flags); /* mov dword ptr [esi + 0x90], eax */ store((g(R::Esi)+0x90u),g(R::Eax),4u,true);
 goto L414001B0;
L414001B0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001B0u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x90] */ set(R::Ecx,load((g(R::Esi)+0x90u),4u,true));
 goto L414001B6;
L414001B6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001B6u,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load((g(R::Ecx)),4u,false));
 goto L414001B8;
L414001B8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001B8u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L414001B9;
L414001B9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001B9u,cpu,fp,flags); /* call dword ptr [eax + 0xc] */ {const U table=g(R::Eax),target=load(table+0xC,4,false);invoke(Algorithm::Entity,0x414001B9u,table,target);}
 goto L414001BC;
L414001BC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001BCu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L414001BE;
L414001BE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001BEu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xc] */ set(R::Ebx,load((g(R::Esi)+0xCu),4u,true));
 goto L414001C1;
L414001C1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001C1u,cpu,fp,flags); /* je 0x4140035e */ if(equal())goto L4140035E;goto L414001C7;
L414001C7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001C7u,cpu,fp,flags); /* mov edi, eax */ cpu.reg(R::Edi)=cpu.reg(R::Eax);
 goto L414001C9;
L414001C9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001C9u,cpu,fp,flags); /* mov eax, dword ptr [eax] */ set(R::Eax,load((g(R::Eax)),4u,false));
 goto L414001CB;
L414001CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001CBu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L414001CD;
L414001CD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001CDu,cpu,fp,flags); /* jne 0x414001f5 */ if(!(!equal()))unsupported("EntryTest opaque alternative at414001CD");goto L414001F5;
L414001F5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001F5u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L414001F7;
L414001F7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001F7u,cpu,fp,flags); /* call dword ptr [eax + 0x278] */ {const U table=g(R::Eax),target=load(table+0x278,4,false);invoke(Algorithm::Player,0x414001F7u,table,target);}
 goto L414001FD;
L414001FD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001FDu,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L414001FF;
L414001FF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414001FFu,cpu,fp,flags); /* je 0x4140035e */ if(equal())goto L4140035E;goto L41400205;
L41400205: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400205u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L41400207;
L41400207: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400207u,cpu,fp,flags); /* add ecx, 8 */ {const U left=g(R::Ecx),right=0x8u,result=left+right;set(R::Ecx,result);arithmetic(left,right,result,true,32);}
 goto L4140020A;
L4140020A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140020Au,cpu,fp,flags); /* mov eax, dword ptr [edi + 8] */ set(R::Eax,load((g(R::Edi)+0x8u),4u,false));
 goto L4140020D;
L4140020D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140020Du,cpu,fp,flags); /* call dword ptr [eax + 0x28] */ {const U table=g(R::Eax),target=load(table+0x28,4,false);invoke(Algorithm::ActorIndex,0x4140020Du,table,target);}
 goto L41400210;
L41400210: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400210u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L41400212;
L41400212: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400212u,cpu,fp,flags); /* jle 0x4140021f */ if(!(!less_equal()))unsupported("EntryTest opaque alternative at41400212");goto L41400214;
L41400214: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400214u,cpu,fp,flags); /* mov ecx, dword ptr [0x4223ca04] */ set(R::Ecx,load((0x4223CA04u),4u,false));
 goto L4140021A;
L4140021A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140021Au,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 0x18] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x18u),4u,false);compare(left,right,32);}
 goto L4140021D;
L4140021D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140021Du,cpu,fp,flags); /* jle 0x41400246 */ if(!(less_equal()))unsupported("EntryTest opaque alternative at4140021D");goto L41400246;
L41400246: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400246u,cpu,fp,flags); /* push dword ptr [ebx + 0x3c] */ cpu.push_word(load((g(R::Ebx)+0x3Cu),4u,false));
 goto L41400249;
L41400249: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400249u,cpu,fp,flags); /* call 0x41343b20 */ context(0x41400249u);
 goto L4140024E;
L4140024E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140024Eu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400251;
L41400251: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400251u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L41400253;
L41400253: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400253u,cpu,fp,flags); /* je 0x4140035e */ if(equal())goto L4140035E;goto L41400259;
L41400259: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400259u,cpu,fp,flags); /* mov dword ptr [esi + 0x3c], edi */ store((g(R::Esi)+0x3Cu),g(R::Edi),4u,true);
 goto L4140025C;
L4140025C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140025Cu,cpu,fp,flags); /* imul edx, dword ptr [esi + 0x38], 0x10940 */ multiply_integer(R::Edx,load((g(R::Esi)+0x38u),4u,true),0x10940u);
 goto L41400263;
L41400263: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400263u,cpu,fp,flags); /* mov edi, dword ptr [0x424b1c74] */ set(R::Edi,load((0x424B1C74u),4u,false));
 goto L41400269;
L41400269: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400269u,cpu,fp,flags); /* add edi, dword ptr [0x424f4b7c] */ {const U left=g(R::Edi),right=load((0x424F4B7Cu),4u,false),result=left+right;set(R::Edi,result);arithmetic(left,right,result,true,32);}
 goto L4140026F;
L4140026F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140026Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x34] */ set(R::Ecx,load((g(R::Esi)+0x34u),4u,true));
 goto L41400272;
L41400272: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400272u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + edx + 0x10930] */ set(R::Ecx,load((g(R::Ecx)+g(R::Edx)+0x10930u),4u,false));
 goto L41400279;
L41400279: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400279u,cpu,fp,flags); /* cmp edi, ecx */ {const U left=g(R::Edi),right=g(R::Ecx);compare(left,right,32);}
 goto L4140027B;
L4140027B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140027Bu,cpu,fp,flags); /* cmovle edi, ecx */ if(less_equal())set(R::Edi,g(R::Ecx));
 goto L4140027E;
L4140027E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140027Eu,cpu,fp,flags); /* cmp dword ptr [ebx + 0xb4], edi */ {const U left=load((g(R::Ebx)+0xB4u),4u,false),right=g(R::Edi);compare(left,right,32);}
 goto L41400284;
L41400284: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400284u,cpu,fp,flags); /* jne 0x41400296 */ if(!equal())goto L41400296;goto L41400286;
L41400286: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400286u,cpu,fp,flags); /* mov edx, dword ptr [eax + 0x4c] */ set(R::Edx,load((g(R::Eax)+0x4Cu),4u,false));
 goto L41400289;
L41400289: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400289u,cpu,fp,flags); /* cmp dword ptr [ebx + 0xb8], edx */ {const U left=load((g(R::Ebx)+0xB8u),4u,false),right=g(R::Edx);compare(left,right,32);}
 goto L4140028F;
L4140028F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140028Fu,cpu,fp,flags); /* jne 0x41400299 */ if(!equal())goto L41400299;goto L41400291;
L41400291: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400291u,cpu,fp,flags); /* jmp 0x4140035e */ goto L4140035E;
L41400296: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400296u,cpu,fp,flags); /* mov edx, dword ptr [eax + 0x4c] */ set(R::Edx,load((g(R::Eax)+0x4Cu),4u,false));
 goto L41400299;
L41400299: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400299u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], eax */ store((g(R::Esi)+0x34u),g(R::Eax),4u,true);
 goto L4140029C;
L4140029C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140029Cu,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L4140029E;
L4140029E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140029Eu,cpu,fp,flags); /* sub ecx, edx */ {const U left=g(R::Ecx),right=g(R::Edx),result=left-right;set(R::Ecx,result);arithmetic(left,right,result,false,32);}
 goto L414002A0;
L414002A0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002A0u,cpu,fp,flags); /* push dword ptr [ebx + 0x3c] */ cpu.push_word(load((g(R::Ebx)+0x3Cu),4u,false));
 goto L414002A3;
L414002A3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002A3u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L414002A4;
L414002A4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002A4u,cpu,fp,flags); /* call 0x413341e0 */ invoke(Algorithm::Index,0x414002A4u);
 goto L414002A9;
L414002A9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002A9u,cpu,fp,flags); /* add esp, 8 */ {const U left=g(R::Esp),right=0x8u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L414002AC;
L414002AC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002ACu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L414002AE;
L414002AE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002AEu,cpu,fp,flags); /* js 0x4140035e */ if(sign())goto L4140035E;goto L414002B4;
L414002B4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002B4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x34] */ set(R::Ecx,load((g(R::Esi)+0x34u),4u,true));
 goto L414002B7;
L414002B7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002B7u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L414002B8;
L414002B8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002B8u,cpu,fp,flags); /* call 0x4135f0e0 */ invoke(Algorithm::Lookup,0x414002B8u);
 goto L414002BD;
L414002BD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002BDu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L414002BF;
L414002BF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002BFu,cpu,fp,flags); /* je 0x4140035e */ if(equal())goto L4140035E;goto L414002C5;
L414002C5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002C5u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x34] */ set(R::Ecx,load((g(R::Esi)+0x34u),4u,true));
 goto L414002C8;
L414002C8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002C8u,cpu,fp,flags); /* mov ecx, dword ptr [ecx + 0x4c] */ set(R::Ecx,load((g(R::Ecx)+0x4Cu),4u,false));
 goto L414002CB;
L414002CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002CBu,cpu,fp,flags); /* mov dword ptr [ebx + 0xb8], ecx */ store((g(R::Ebx)+0xB8u),g(R::Ecx),4u,false);
 goto L414002D1;
L414002D1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002D1u,cpu,fp,flags); /* mov dword ptr [ebx + 0xb4], edi */ store((g(R::Ebx)+0xB4u),g(R::Edi),4u,false);
 goto L414002D7;
L414002D7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002D7u,cpu,fp,flags); /* pxor xmm0, xmm0 */ bit_register(0,0,Bits::Xor);
 goto L414002DB;
L414002DB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002DBu,cpu,fp,flags); /* movdqa xmmword ptr [esi + 0x90], xmm0 */ xmm_store((g(R::Esi)+0x90u),0,16u,true,true);
 goto L414002E3;
L414002E3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002E3u,cpu,fp,flags); /* mov dword ptr [esi + 0xa0], 0 */ store((g(R::Esi)+0xA0u),0x0u,4u,true);
 goto L414002ED;
L414002ED: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002EDu,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x24] */ xmm_load((g(R::Eax)+0x24u),0,4u,false,false);
 goto L414002F2;
L414002F2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002F2u,cpu,fp,flags); /* movss dword ptr [esi + 0x98], xmm0 */ xmm_store((g(R::Esi)+0x98u),0,4u,true,false);
 goto L414002FA;
L414002FA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002FAu,cpu,fp,flags); /* movsd xmm0, qword ptr [eax + 0x28] */ xmm_load((g(R::Eax)+0x28u),0,8u,false,false);
 goto L414002FF;
L414002FF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414002FFu,cpu,fp,flags); /* shufps xmm0, xmm0, 0xe1 */ shuffle(0,0,0xE1u);
 goto L41400303;
L41400303: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400303u,cpu,fp,flags); /* movlps qword ptr [esi + 0xb4], xmm0 */ xmm_store((g(R::Esi)+0xB4u),0,8u,true,false);
 goto L4140030A;
L4140030A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140030Au,cpu,fp,flags); /* mov edx, dword ptr [0x42518540] */ set(R::Edx,load((0x42518540u),4u,false));
 goto L41400310;
L41400310: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400310u,cpu,fp,flags); /* mov ecx, dword ptr fs:[0x2c] */ set(R::Ecx,c.data.tls_array_word_for_fs2c_load(0x41400310u));
 goto L41400317;
L41400317: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400317u,cpu,fp,flags); /* mov edx, dword ptr [ecx + edx*4] */ set(R::Edx,load((g(R::Ecx)+g(R::Edx)*0x4u),4u,false));
 goto L4140031A;
L4140031A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140031Au,cpu,fp,flags); /* mov ecx, dword ptr [0x42500674] */ set(R::Ecx,load((0x42500674u),4u,false));
 goto L41400320;
L41400320: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400320u,cpu,fp,flags); /* cmp ecx, dword ptr [edx + 8] */ {const U left=g(R::Ecx),right=load((g(R::Edx)+0x8u),4u,false);compare(left,right,32);}
 goto L41400326;
L41400326: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400326u,cpu,fp,flags); /* mov dword ptr [esi + 0x38], eax */ store((g(R::Esi)+0x38u),g(R::Eax),4u,true);
 goto L41400329;
L41400329: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400329u,cpu,fp,flags); /* jg 0x4140098c */ if(greater())goto L4140098C;goto L4140032F;
L4140032F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140032Fu,cpu,fp,flags); /* lea edx, [ebp + 8] */ set(R::Edx,(g(R::Ebp)+0x8u));
 goto L41400332;
L41400332: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400332u,cpu,fp,flags); /* mov ecx, dword ptr [0x42500650] */ set(R::Ecx,load((0x42500650u),4u,false));
 goto L41400338;
L41400338: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400338u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x3c] */ set(R::Edi,load((g(R::Esi)+0x3Cu),4u,true));
 goto L4140033B;
L4140033B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140033Bu,cpu,fp,flags); /* movss xmm0, dword ptr [ecx + edi + 8] */ xmm_load((g(R::Ecx)+g(R::Edi)+0x8u),0,4u,false,false);
 goto L41400341;
L41400341: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400341u,cpu,fp,flags); /* movss dword ptr [esi + 0xbc], xmm0 */ xmm_store((g(R::Esi)+0xBCu),0,4u,true,false);
 goto L41400349;
L41400349: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400349u,cpu,fp,flags); /* movzx ecx, byte ptr [eax] */ set(R::Ecx,load((g(R::Eax)),1u,false));
 goto L4140034C;
L4140034C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140034Cu,cpu,fp,flags); /* mov byte ptr [esi + 0x90], cl */ store((g(R::Esi)+0x90u),(cpu.reg(R::Ecx).read_masked(0xFFu)),1u,true);
 goto L41400352;
L41400352: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400352u,cpu,fp,flags); /* cmp byte ptr [edx + 4], 0 */ {const U left=load((g(R::Edx)+0x4u),1u,false),right=0x0u;compare(left,right,8);}
 goto L41400356;
L41400356: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400356u,cpu,fp,flags); /* je 0x41400377 */ if(equal())goto L41400377;goto L41400358;
L41400358: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400358u,cpu,fp,flags); /* movss xmm3, dword ptr [edx] */ xmm_load((g(R::Edx)),3,4u,false,false);
 goto L4140035C;
L4140035C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140035Cu,cpu,fp,flags); /* jmp 0x4140039e */ goto L4140039E;
L4140035E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140035Eu,cpu,fp,flags); /* xor eax, eax */ {const U result=0u;set(R::Eax,result);logical(result,32);}
 goto L41400360;
L41400360: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400360u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0xf0] */ set(R::Ecx,load((g(R::Esi)+0xF0u),4u,true));
 goto L41400366;
L41400366: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400366u,cpu,fp,flags); /* mov dword ptr fs:[0], ecx */ cpu.define_exception_chain_head(g(R::Ecx));
 goto L4140036D;
L4140036D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140036Du,cpu,fp,flags); /* lea esp, [ebp - 0xc] */ set(R::Esp,(g(R::Ebp)+0xFFFFFFF4u));
 goto L41400370;
L41400370: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400370u,cpu,fp,flags); /* pop esi */ set(R::Esi,cpu.pop_word());
 goto L41400371;
L41400371: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400371u,cpu,fp,flags); /* pop edi */ set(R::Edi,cpu.pop_word());
 goto L41400372;
L41400372: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400372u,cpu,fp,flags); /* pop ebx */ set(R::Ebx,cpu.pop_word());
 goto L41400373;
L41400373: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400373u,cpu,fp,flags); /* pop ebp */ set(R::Ebp,cpu.pop_word());
 goto L41400374;
L41400374: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400374u,cpu,fp,flags); /* ret 8 */ cpu.return_from_closed(parent.return_eip,8);return;
L41400377: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400377u,cpu,fp,flags); /* mov eax, dword ptr [0x4223ca04] */ set(R::Eax,load((0x4223CA04u),4u,false));
 goto L4140037C;
L4140037C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140037Cu,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x20] */ xmm_load((g(R::Eax)+0x20u),0,4u,false,false);
 goto L41400381;
L41400381: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400381u,cpu,fp,flags); /* movss dword ptr [esi + 0x5c], xmm0 */ xmm_store((g(R::Esi)+0x5Cu),0,4u,true,false);
 goto L41400386;
L41400386: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400386u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L41400390;
L41400390: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400390u,cpu,fp,flags); /* call 0x414f2d80 */ invoke(Algorithm::Time,0x41400390u);
 goto L41400395;
L41400395: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400395u,cpu,fp,flags); /* cvtsi2ss xmm3, eax */ numeric(0x41400395u,Op::Cvtsi2ss,3,0,Kind::CapturedSigned32,g(R::Eax));
 goto L41400399;
L41400399: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400399u,cpu,fp,flags); /* mulss xmm3, dword ptr [esi + 0x5c] */ numeric(0x41400399u,Op::Mulss,3u,0u,Kind::CapturedMemory,(g(R::Esi)+0x5Cu),true,4u);
 goto L4140039E;
L4140039E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140039Eu,cpu,fp,flags); /* movss dword ptr [esi + 0x94], xmm3 */ xmm_store((g(R::Esi)+0x94u),3,4u,true,false);
 goto L414003A6;
L414003A6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003A6u,cpu,fp,flags); /* movups xmm0, xmmword ptr [ebx + 4] */ xmm_load((g(R::Ebx)+0x4u),0,16u,false,false);
 goto L414003AA;
L414003AA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003AAu,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x38] */ xmm_load((g(R::Ebx)+0x38u),1,4u,false,false);
 goto L414003AF;
L414003AF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003AFu,cpu,fp,flags); /* movaps xmm2, xmm1 */ fp.copy_field(xmm(2),0,xmm(1),0,16);
 goto L414003B2;
L414003B2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003B2u,cpu,fp,flags); /* shufps xmm2, xmm0, 0xd4 */ shuffle(2,0,0xD4u);
 goto L414003B6;
L414003B6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003B6u,cpu,fp,flags); /* unpcklpd xmm0, xmmword ptr [ebx] */ unpack_pd_memory(0,(g(R::Ebx)));
 goto L414003BA;
L414003BA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003BAu,cpu,fp,flags); /* shufps xmm0, xmm2, 0x22 */ shuffle(0,2,0x22u);
 goto L414003BE;
L414003BE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003BEu,cpu,fp,flags); /* movups xmmword ptr [esi + 0xa4], xmm0 */ xmm_store((g(R::Esi)+0xA4u),0,16u,true,false);
 goto L414003C5;
L414003C5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003C5u,cpu,fp,flags); /* mov ecx, dword ptr [0x42501ca4] */ set(R::Ecx,load((0x42501CA4u),4u,false));
 goto L414003CB;
L414003CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003CBu,cpu,fp,flags); /* test ecx, ecx */ {const U left=g(R::Ecx),right=g(R::Ecx);logical(left&right,32);}
 goto L414003CD;
L414003CD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003CDu,cpu,fp,flags); /* je 0x414003f9 */ if(equal())goto L414003F9;goto L414003CF;
L414003CF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003CFu,cpu,fp,flags); /* mov eax, dword ptr [ecx] */ set(R::Eax,load(g(R::Ecx),4,false));captured_integer_table=g(R::Eax);
 goto L414003D1;
L414003D1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003D1u,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x34] */ set(R::Eax,load((g(R::Eax)+0x34u),4u,false));
 goto L414003D4;
L414003D4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003D4u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L414003DE;
L414003DE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003DEu,cpu,fp,flags); /* movss dword ptr [esi + 0x5c], xmm3 */ xmm_store((g(R::Esi)+0x5Cu),3,4u,true,false);
 goto L414003E3;
L414003E3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003E3u,cpu,fp,flags); /* call eax */ invoke(Algorithm::Integer,0x414003E3u,captured_integer_table,g(R::Eax));
 goto L414003E5;
L414003E5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003E5u,cpu,fp,flags); /* movss xmm3, dword ptr [esi + 0x5c] */ xmm_load((g(R::Esi)+0x5Cu),3,4u,true,false);
 goto L414003EA;
L414003EA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003EAu,cpu,fp,flags); /* or eax, dword ptr [0x42241c4c] */ {const U result=(g(R::Eax))|(load((0x42241C4Cu),4u,false));set(R::Eax,result);logical(result,32);}
 goto L414003F0;
L414003F0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003F0u,cpu,fp,flags); /* je 0x4140041e */ if(equal())goto L4140041E;goto L414003F2;
L414003F2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003F2u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x38] */ xmm_load((g(R::Ebx)+0x38u),1,4u,false,false);
 goto L414003F7;
L414003F7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003F7u,cpu,fp,flags); /* jmp 0x41400402 */ goto L41400402;
L414003F9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414003F9u,cpu,fp,flags); /* cmp dword ptr [0x42241c4c], 0 */ {const U left=load((0x42241C4Cu),4u,false),right=0x0u;compare(left,right,32);}
 goto L41400400;
L41400400: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400400u,cpu,fp,flags); /* je 0x4140041e */ if(equal())goto L4140041E;goto L41400402;
L41400402: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400402u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,true));
 goto L41400405;
L41400405: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400405u,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x20] */ xmm_load((g(R::Eax)+0x20u),0,4u,false,false);
 goto L4140040A;
L4140040A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140040Au,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x4140040Au,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L4140040D;
L4140040D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140040Du,cpu,fp,flags); /* je 0x4140047d */ if(equal())goto L4140047D;goto L4140040F;
L4140040F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140040Fu,cpu,fp,flags); /* movss dword ptr [esi + 0xa0], xmm3 */ xmm_store((g(R::Esi)+0xA0u),3,4u,true,false);
 goto L41400417;
L41400417: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400417u,cpu,fp,flags); /* addss xmm0, dword ptr [eax + 0xc] */ numeric(0x41400417u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Eax)+0xCu),false,4u);
 goto L4140041C;
L4140041C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140041Cu,cpu,fp,flags); /* jmp 0x4140048f */ goto L4140048F;
L4140041E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140041Eu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x34] */ set(R::Edx,load((g(R::Esi)+0x34u),4u,true));
 goto L41400421;
L41400421: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400421u,cpu,fp,flags); /* cmp dword ptr [edx + 0xb0], 0 */ {const U left=load((g(R::Edx)+0xB0u),4u,false),right=0x0u;compare(left,right,32);}
 goto L41400428;
L41400428: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400428u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0x38] */ set(R::Ebx,load((g(R::Esi)+0x38u),4u,true));
 goto L4140042B;
L4140042B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140042Bu,cpu,fp,flags); /* je 0x41400469 */ if(equal())goto L41400469;goto L4140042D;
L4140042D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140042Du,cpu,fp,flags); /* mov eax, dword ptr [edx + 0xa4] */ set(R::Eax,load((g(R::Edx)+0xA4u),4u,false));
 goto L41400433;
L41400433: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400433u,cpu,fp,flags); /* mov ecx, dword ptr [edx + 0xa8] */ set(R::Ecx,load((g(R::Edx)+0xA8u),4u,false));
 goto L41400439;
L41400439: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400439u,cpu,fp,flags); /* dec ecx */ change_one(R::Ecx,false);
 goto L4140043A;
L4140043A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140043Au,cpu,fp,flags); /* and ecx, dword ptr [edx + 0xac] */ {const U result=(g(R::Ecx))&(load((g(R::Edx)+0xACu),4u,false));set(R::Ecx,result);logical(result,32);}
 goto L41400440;
L41400440: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400440u,cpu,fp,flags); /* mov eax, dword ptr [eax + ecx*4] */ set(R::Eax,load((g(R::Eax)+g(R::Ecx)*0x4u),4u,false));
 goto L41400443;
L41400443: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400443u,cpu,fp,flags); /* movss xmm1, dword ptr [eax + 0x90] */ xmm_load((g(R::Eax)+0x90u),1,4u,false,false);
 goto L4140044B;
L4140044B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140044Bu,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x20] */ xmm_load((g(R::Ebx)+0x20u),0,4u,false,false);
 goto L41400450;
L41400450: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400450u,cpu,fp,flags); /* ucomiss xmm1, xmm0 */ numeric(0x41400450u,Op::Ucomiss,1u,0u,Kind::XmmRegister,0u,false,4u);
 goto L41400453;
L41400453: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400453u,cpu,fp,flags); /* je 0x41400469 */ if(equal())goto L41400469;goto L41400455;
L41400455: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400455u,cpu,fp,flags); /* movss xmm1, dword ptr [ebx + 0x1c] */ xmm_load((g(R::Ebx)+0x1Cu),1,4u,false,false);
 goto L4140045A;
L4140045A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140045Au,cpu,fp,flags); /* movss dword ptr [esi + 0xa0], xmm1 */ xmm_store((g(R::Esi)+0xA0u),1,4u,true,false);
 goto L41400462;
L41400462: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400462u,cpu,fp,flags); /* addss xmm0, dword ptr [ebx + 0xc] */ numeric(0x41400462u,Op::Addss,0u,0u,Kind::CapturedMemory,(g(R::Ebx)+0xCu),false,4u);
 goto L41400467;
L41400467: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400467u,cpu,fp,flags); /* jmp 0x4140048f */ goto L4140048F;
L41400469: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400469u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x30] */ xmm_load((g(R::Ebx)+0x30u),0,4u,false,false);
 goto L4140046E;
L4140046E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140046Eu,cpu,fp,flags); /* movss dword ptr [esi + 0xa0], xmm0 */ xmm_store((g(R::Esi)+0xA0u),0,4u,true,false);
 goto L41400476;
L41400476: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400476u,cpu,fp,flags); /* movss xmm0, dword ptr [ebx + 0x34] */ xmm_load((g(R::Ebx)+0x34u),0,4u,false,false);
 goto L4140047B;
L4140047B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140047Bu,cpu,fp,flags); /* jmp 0x4140048f */ goto L4140048F;
L4140047D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140047Du,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x30] */ xmm_load((g(R::Eax)+0x30u),0,4u,false,false);
 goto L41400482;
L41400482: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400482u,cpu,fp,flags); /* movss dword ptr [esi + 0xa0], xmm0 */ xmm_store((g(R::Esi)+0xA0u),0,4u,true,false);
 goto L4140048A;
L4140048A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140048Au,cpu,fp,flags); /* movss xmm0, dword ptr [eax + 0x34] */ xmm_load((g(R::Eax)+0x34u),0,4u,false,false);
 goto L4140048F;
L4140048F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140048Fu,cpu,fp,flags); /* movss dword ptr [esi + 0x9c], xmm0 */ xmm_store((g(R::Esi)+0x9Cu),0,4u,true,false);
 goto L41400497;
L41400497: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400497u,cpu,fp,flags); /* mov eax, dword ptr [0x424b03a8] */ set(R::Eax,load((0x424B03A8u),4u,false));
 goto L4140049C;
L4140049C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140049Cu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L414004A2;
L414004A2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004A2u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x414004A2u));
 goto L414004A9;
L414004A9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004A9u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L414004AC;
L414004AC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004ACu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L414004B2;
L414004B2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004B2u,cpu,fp,flags); /* jg 0x41400a29 */ if(greater())goto L41400A29;goto L414004B8;
L414004B8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004B8u,cpu,fp,flags); /* mov eax, dword ptr [0x424f4ae8] */ set(R::Eax,load((0x424F4AE8u),4u,false));
 goto L414004BD;
L414004BD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004BDu,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L414004BF;
L414004BF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004BFu,cpu,fp,flags); /* jne 0x4140081f */ if(!equal())goto L4140081F;goto L414004C5;
L414004C5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004C5u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x7e88b12 */ store((g(R::Esi)+0x14u),0x7E88B12u,4u,true);
 goto L414004CC;
L414004CC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004CCu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x19478b7c */ store((g(R::Esi)+0x10u),0x19478B7Cu,4u,true);
 goto L414004D3;
L414004D3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004D3u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L414004D6;
L414004D6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004D6u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L414004D9;
L414004D9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004D9u,cpu,fp,flags); /* mov dword ptr [esi + 0xc4], ecx */ store((g(R::Esi)+0xC4u),g(R::Ecx),4u,true);
 goto L414004DF;
L414004DF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004DFu,cpu,fp,flags); /* mov dword ptr [esi + 0xc0], eax */ store((g(R::Esi)+0xC0u),g(R::Eax),4u,true);
 goto L414004E5;
L414004E5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004E5u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xd72a9100 */ store((g(R::Esi)+0x14u),0xD72A9100u,4u,true);
 goto L414004EC;
L414004EC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004ECu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x6b13e33f */ store((g(R::Esi)+0x10u),0x6B13E33Fu,4u,true);
 goto L414004F3;
L414004F3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004F3u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L414004F6;
L414004F6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004F6u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L414004F9;
L414004F9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004F9u,cpu,fp,flags); /* mov dword ptr [esi + 0xcc], ecx */ store((g(R::Esi)+0xCCu),g(R::Ecx),4u,true);
 goto L414004FF;
L414004FF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414004FFu,cpu,fp,flags); /* mov dword ptr [esi + 0xc8], eax */ store((g(R::Esi)+0xC8u),g(R::Eax),4u,true);
 goto L41400505;
L41400505: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400505u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x54d79895 */ store((g(R::Esi)+0x14u),0x54D79895u,4u,true);
 goto L4140050C;
L4140050C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140050Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0xa3910205 */ store((g(R::Esi)+0x10u),0xA3910205u,4u,true);
 goto L41400513;
L41400513: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400513u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L41400516;
L41400516: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400516u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400519;
L41400519: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400519u,cpu,fp,flags); /* mov dword ptr [esi + 0xd4], ecx */ store((g(R::Esi)+0xD4u),g(R::Ecx),4u,true);
 goto L4140051F;
L4140051F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140051Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xd0], eax */ store((g(R::Esi)+0xD0u),g(R::Eax),4u,true);
 goto L41400525;
L41400525: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400525u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xf19adca4 */ store((g(R::Esi)+0x14u),0xF19ADCA4u,4u,true);
 goto L4140052C;
L4140052C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140052Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0xf060f3d8 */ store((g(R::Esi)+0x10u),0xF060F3D8u,4u,true);
 goto L41400533;
L41400533: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400533u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L41400536;
L41400536: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400536u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400539;
L41400539: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400539u,cpu,fp,flags); /* mov dword ptr [esi + 0xdc], ecx */ store((g(R::Esi)+0xDCu),g(R::Ecx),4u,true);
 goto L4140053F;
L4140053F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140053Fu,cpu,fp,flags); /* mov dword ptr [esi + 0xd8], eax */ store((g(R::Esi)+0xD8u),g(R::Eax),4u,true);
 goto L41400545;
L41400545: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400545u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x7380ec7b */ store((g(R::Esi)+0x14u),0x7380EC7Bu,4u,true);
 goto L4140054C;
L4140054C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140054Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x552fd411 */ store((g(R::Esi)+0x10u),0x552FD411u,4u,true);
 goto L41400553;
L41400553: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400553u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x10] */ set(R::Eax,load((g(R::Esi)+0x10u),4u,true));
 goto L41400556;
L41400556: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400556u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x14] */ set(R::Ecx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400559;
L41400559: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400559u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], ecx */ store((g(R::Esi)+0x14u),g(R::Ecx),4u,true);
 goto L4140055C;
L4140055C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140055Cu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], eax */ store((g(R::Esi)+0x10u),g(R::Eax),4u,true);
 goto L4140055F;
L4140055F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140055Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0xbe4df872 */ store((g(R::Esi)+0x74u),0xBE4DF872u,4u,true);
 goto L41400566;
L41400566: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400566u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], 0x24748d56 */ store((g(R::Esi)+0x70u),0x24748D56u,4u,true);
 goto L4140056D;
L4140056D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140056Du,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x70] */ set(R::Eax,load((g(R::Esi)+0x70u),4u,true));
 goto L41400570;
L41400570: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400570u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x74] */ set(R::Ecx,load((g(R::Esi)+0x74u),4u,true));
 goto L41400573;
L41400573: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400573u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], ecx */ store((g(R::Esi)+0x1Cu),g(R::Ecx),4u,true);
 goto L41400576;
L41400576: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400576u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], eax */ store((g(R::Esi)+0x18u),g(R::Eax),4u,true);
 goto L41400579;
L41400579: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400579u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0x54d79895 */ store((g(R::Esi)+0x74u),0x54D79895u,4u,true);
 goto L41400580;
L41400580: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400580u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], 0xa391026b */ store((g(R::Esi)+0x70u),0xA391026Bu,4u,true);
 goto L41400587;
L41400587: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400587u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x70] */ set(R::Eax,load((g(R::Esi)+0x70u),4u,true));
 goto L4140058A;
L4140058A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140058Au,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x74] */ set(R::Ecx,load((g(R::Esi)+0x74u),4u,true));
 goto L4140058D;
L4140058D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140058Du,cpu,fp,flags); /* mov dword ptr [esi + 0x24], ecx */ store((g(R::Esi)+0x24u),g(R::Ecx),4u,true);
 goto L41400590;
L41400590: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400590u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], eax */ store((g(R::Esi)+0x20u),g(R::Eax),4u,true);
 goto L41400593;
L41400593: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400593u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0xf19adca4 */ store((g(R::Esi)+0x74u),0xF19ADCA4u,4u,true);
 goto L4140059A;
L4140059A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140059Au,cpu,fp,flags); /* mov dword ptr [esi + 0x70], 0xf060f3d8 */ store((g(R::Esi)+0x70u),0xF060F3D8u,4u,true);
 goto L414005A1;
L414005A1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005A1u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x70] */ set(R::Eax,load((g(R::Esi)+0x70u),4u,true));
 goto L414005A4;
L414005A4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005A4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x74] */ set(R::Ecx,load((g(R::Esi)+0x74u),4u,true));
 goto L414005A7;
L414005A7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005A7u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], ecx */ store((g(R::Esi)+0x2Cu),g(R::Ecx),4u,true);
 goto L414005AA;
L414005AA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005AAu,cpu,fp,flags); /* mov dword ptr [esi + 0x28], eax */ store((g(R::Esi)+0x28u),g(R::Eax),4u,true);
 goto L414005AD;
L414005AD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005ADu,cpu,fp,flags); /* lea eax, [esi + 0x10] */ set(R::Eax,(g(R::Esi)+0x10u));
 goto L414005B0;
L414005B0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005B0u,cpu,fp,flags); /* mov dword ptr [esi + 0x70], eax */ store((g(R::Esi)+0x70u),g(R::Eax),4u,true);
 goto L414005B3;
L414005B3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005B3u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], 0 */ store((g(R::Esi)+0x74u),0x0u,4u,true);
 goto L414005BA;
L414005BA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005BAu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x70] */ set(R::Ecx,load((g(R::Esi)+0x70u),4u,true));
 goto L414005BD;
L414005BD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005BDu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x74] */ set(R::Edx,load((g(R::Esi)+0x74u),4u,true));
 goto L414005C0;
L414005C0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005C0u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xc0] */ xmm_load((g(R::Esi)+0xC0u),0,16u,true,true);
 goto L414005C7;
L414005C7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005C7u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L414005CA;
L414005CA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005CAu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xc0], xmm0 */ xmm_store((g(R::Esi)+0xC0u),0,16u,true,true);
 goto L414005D1;
L414005D1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005D1u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0xd0] */ xmm_load((g(R::Esi)+0xD0u),0,16u,true,true);
 goto L414005D8;
L414005D8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005D8u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ bit_memory((g(R::Ecx)+0x10u),0,Bits::Xor,false);
 goto L414005DC;
L414005DC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005DCu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0xd0], xmm0 */ xmm_store((g(R::Esi)+0xD0u),0,16u,true,true);
 goto L414005E3;
L414005E3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005E3u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x32e59f1a */ store((g(R::Esi)+0x14u),0x32E59F1Au,4u,true);
 goto L414005EA;
L414005EA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005EAu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x17708055 */ store((g(R::Esi)+0x10u),0x17708055u,4u,true);
 goto L414005F1;
L414005F1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005F1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L414005F4;
L414005F4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005F4u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L414005F7;
L414005F7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005F7u,cpu,fp,flags); /* mov dword ptr [esi + 0x74], edx */ store((g(R::Esi)+0x74u),g(R::Edx),4u,true);
 goto L414005FA;
L414005FA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005FAu,cpu,fp,flags); /* mov dword ptr [esi + 0x70], ecx */ store((g(R::Esi)+0x70u),g(R::Ecx),4u,true);
 goto L414005FD;
L414005FD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414005FDu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xd9239106 */ store((g(R::Esi)+0x14u),0xD9239106u,4u,true);
 goto L41400604;
L41400604: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400604u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x4519e438 */ store((g(R::Esi)+0x10u),0x4519E438u,4u,true);
 goto L4140060B;
L4140060B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140060Bu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L4140060E;
L4140060E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140060Eu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400611;
L41400611: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400611u,cpu,fp,flags); /* mov dword ptr [esi + 0x7c], edx */ store((g(R::Esi)+0x7Cu),g(R::Edx),4u,true);
 goto L41400614;
L41400614: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400614u,cpu,fp,flags); /* mov dword ptr [esi + 0x78], ecx */ store((g(R::Esi)+0x78u),g(R::Ecx),4u,true);
 goto L41400617;
L41400617: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400617u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x54d79895 */ store((g(R::Esi)+0x14u),0x54D79895u,4u,true);
 goto L4140061E;
L4140061E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140061Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0xa391026b */ store((g(R::Esi)+0x10u),0xA391026Bu,4u,true);
 goto L41400625;
L41400625: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400625u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400628;
L41400628: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400628u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L4140062B;
L4140062B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140062Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x84], edx */ store((g(R::Esi)+0x84u),g(R::Edx),4u,true);
 goto L41400631;
L41400631: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400631u,cpu,fp,flags); /* mov dword ptr [esi + 0x80], ecx */ store((g(R::Esi)+0x80u),g(R::Ecx),4u,true);
 goto L41400637;
L41400637: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400637u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xf19adca4 */ store((g(R::Esi)+0x14u),0xF19ADCA4u,4u,true);
 goto L4140063E;
L4140063E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140063Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0xf060f3d8 */ store((g(R::Esi)+0x10u),0xF060F3D8u,4u,true);
 goto L41400645;
L41400645: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400645u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400648;
L41400648: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400648u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L4140064B;
L4140064B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140064Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x8c], edx */ store((g(R::Esi)+0x8Cu),g(R::Edx),4u,true);
 goto L41400651;
L41400651: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400651u,cpu,fp,flags); /* mov dword ptr [esi + 0x88], ecx */ store((g(R::Esi)+0x88u),g(R::Ecx),4u,true);
 goto L41400657;
L41400657: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400657u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x7380ec7b */ store((g(R::Esi)+0x14u),0x7380EC7Bu,4u,true);
 goto L4140065E;
L4140065E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140065Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x552fd411 */ store((g(R::Esi)+0x10u),0x552FD411u,4u,true);
 goto L41400665;
L41400665: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400665u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400668;
L41400668: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400668u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L4140066B;
L4140066B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140066Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L4140066E;
L4140066E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140066Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L41400671;
L41400671: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400671u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0xbe4df872 */ store((g(R::Esi)+0x44u),0xBE4DF872u,4u,true);
 goto L41400678;
L41400678: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400678u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0x24748d56 */ store((g(R::Esi)+0x40u),0x24748D56u,4u,true);
 goto L4140067F;
L4140067F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140067Fu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L41400682;
L41400682: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400682u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L41400685;
L41400685: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400685u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41400688;
L41400688: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400688u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L4140068B;
L4140068B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140068Bu,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0x54d79895 */ store((g(R::Esi)+0x44u),0x54D79895u,4u,true);
 goto L41400692;
L41400692: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400692u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0xa391026b */ store((g(R::Esi)+0x40u),0xA391026Bu,4u,true);
 goto L41400699;
L41400699: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400699u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L4140069C;
L4140069C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140069Cu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L4140069F;
L4140069F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140069Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x24], edx */ store((g(R::Esi)+0x24u),g(R::Edx),4u,true);
 goto L414006A2;
L414006A2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006A2u,cpu,fp,flags); /* mov dword ptr [esi + 0x20], ecx */ store((g(R::Esi)+0x20u),g(R::Ecx),4u,true);
 goto L414006A5;
L414006A5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006A5u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0xf19adca4 */ store((g(R::Esi)+0x44u),0xF19ADCA4u,4u,true);
 goto L414006AC;
L414006AC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006ACu,cpu,fp,flags); /* mov dword ptr [esi + 0x40], 0xf060f3d8 */ store((g(R::Esi)+0x40u),0xF060F3D8u,4u,true);
 goto L414006B3;
L414006B3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006B3u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L414006B6;
L414006B6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006B6u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L414006B9;
L414006B9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006B9u,cpu,fp,flags); /* mov dword ptr [esi + 0x2c], edx */ store((g(R::Esi)+0x2Cu),g(R::Edx),4u,true);
 goto L414006BC;
L414006BC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006BCu,cpu,fp,flags); /* mov dword ptr [esi + 0x28], ecx */ store((g(R::Esi)+0x28u),g(R::Ecx),4u,true);
 goto L414006BF;
L414006BF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006BFu,cpu,fp,flags); /* mov dword ptr [esi + 0x40], eax */ store((g(R::Esi)+0x40u),g(R::Eax),4u,true);
 goto L414006C2;
L414006C2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006C2u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], 0 */ store((g(R::Esi)+0x44u),0x0u,4u,true);
 goto L414006C9;
L414006C9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006C9u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x40] */ set(R::Ecx,load((g(R::Esi)+0x40u),4u,true));
 goto L414006CC;
L414006CC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006CCu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x44] */ set(R::Edx,load((g(R::Esi)+0x44u),4u,true));
 goto L414006CF;
L414006CF: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006CFu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x70] */ xmm_load((g(R::Esi)+0x70u),0,16u,true,true);
 goto L414006D3;
L414006D3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006D3u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L414006D6;
L414006D6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006D6u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x70], xmm0 */ xmm_store((g(R::Esi)+0x70u),0,16u,true,true);
 goto L414006DA;
L414006DA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006DAu,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x80] */ xmm_load((g(R::Esi)+0x80u),0,16u,true,true);
 goto L414006E1;
L414006E1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006E1u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx + 0x10] */ bit_memory((g(R::Ecx)+0x10u),0,Bits::Xor,false);
 goto L414006E5;
L414006E5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006E5u,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x80], xmm0 */ xmm_store((g(R::Esi)+0x80u),0,16u,true,true);
 goto L414006EC;
L414006EC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006ECu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x1ae4990f */ store((g(R::Esi)+0x14u),0x1AE4990Fu,4u,true);
 goto L414006F3;
L414006F3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006F3u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x65f8b7c */ store((g(R::Esi)+0x10u),0x65F8B7Cu,4u,true);
 goto L414006FA;
L414006FA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006FAu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L414006FD;
L414006FD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414006FDu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400700;
L41400700: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400700u,cpu,fp,flags); /* mov dword ptr [esi + 0x44], edx */ store((g(R::Esi)+0x44u),g(R::Edx),4u,true);
 goto L41400703;
L41400703: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400703u,cpu,fp,flags); /* mov dword ptr [esi + 0x40], ecx */ store((g(R::Esi)+0x40u),g(R::Ecx),4u,true);
 goto L41400706;
L41400706: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400706u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xbe4df872 */ store((g(R::Esi)+0x14u),0xBE4DF872u,4u,true);
 goto L4140070D;
L4140070D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140070Du,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x5610c539 */ store((g(R::Esi)+0x10u),0x5610C539u,4u,true);
 goto L41400714;
L41400714: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400714u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400717;
L41400717: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400717u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L4140071A;
L4140071A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140071Au,cpu,fp,flags); /* mov dword ptr [esi + 0x4c], edx */ store((g(R::Esi)+0x4Cu),g(R::Edx),4u,true);
 goto L4140071D;
L4140071D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140071Du,cpu,fp,flags); /* mov dword ptr [esi + 0x48], ecx */ store((g(R::Esi)+0x48u),g(R::Ecx),4u,true);
 goto L41400720;
L41400720: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400720u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x7380ec7b */ store((g(R::Esi)+0x14u),0x7380EC7Bu,4u,true);
 goto L41400727;
L41400727: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400727u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x552fd411 */ store((g(R::Esi)+0x10u),0x552FD411u,4u,true);
 goto L4140072E;
L4140072E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140072Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400731;
L41400731: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400731u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400734;
L41400734: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400734u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L41400737;
L41400737: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400737u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L4140073A;
L4140073A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140073Au,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0xbe4df872 */ store((g(R::Esi)+0x64u),0xBE4DF872u,4u,true);
 goto L41400741;
L41400741: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400741u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], 0x24748d56 */ store((g(R::Esi)+0x60u),0x24748D56u,4u,true);
 goto L41400748;
L41400748: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400748u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L4140074B;
L4140074B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140074Bu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x64] */ set(R::Edx,load((g(R::Esi)+0x64u),4u,true));
 goto L4140074E;
L4140074E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140074Eu,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L41400751;
L41400751: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400751u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L41400754;
L41400754: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400754u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], eax */ store((g(R::Esi)+0x60u),g(R::Eax),4u,true);
 goto L41400757;
L41400757: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400757u,cpu,fp,flags); /* mov dword ptr [esi + 0x64], 0 */ store((g(R::Esi)+0x64u),0x0u,4u,true);
 goto L4140075E;
L4140075E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140075Eu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x60] */ set(R::Ecx,load((g(R::Esi)+0x60u),4u,true));
 goto L41400761;
L41400761: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400761u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x64] */ set(R::Edx,load((g(R::Esi)+0x64u),4u,true));
 goto L41400764;
L41400764: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400764u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x40] */ xmm_load((g(R::Esi)+0x40u),0,16u,true,true);
 goto L41400768;
L41400768: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400768u,cpu,fp,flags); /* xorps xmm0, xmmword ptr [ecx] */ bit_memory((g(R::Ecx)),0,Bits::Xor,false);
 goto L4140076B;
L4140076B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140076Bu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x40], xmm0 */ xmm_store((g(R::Esi)+0x40u),0,16u,true,true);
 goto L4140076F;
L4140076F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140076Fu,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xa5cc08 */ store((g(R::Esi)+0x14u),0xA5CC08u,4u,true);
 goto L41400776;
L41400776: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400776u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x700fa734 */ store((g(R::Esi)+0x10u),0x700FA734u,4u,true);
 goto L4140077D;
L4140077D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140077Du,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L41400780;
L41400780: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400780u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L41400783;
L41400783: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400783u,cpu,fp,flags); /* mov dword ptr [esi + 0x64], edx */ store((g(R::Esi)+0x64u),g(R::Edx),4u,true);
 goto L41400786;
L41400786: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400786u,cpu,fp,flags); /* mov dword ptr [esi + 0x60], ecx */ store((g(R::Esi)+0x60u),g(R::Ecx),4u,true);
 goto L41400789;
L41400789: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400789u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0xbe4df242 */ store((g(R::Esi)+0x14u),0xBE4DF242u,4u,true);
 goto L41400790;
L41400790: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400790u,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x407e476 */ store((g(R::Esi)+0x10u),0x407E476u,4u,true);
 goto L41400797;
L41400797: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400797u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L4140079A;
L4140079A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140079Au,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L4140079D;
L4140079D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140079Du,cpu,fp,flags); /* mov dword ptr [esi + 0x6c], edx */ store((g(R::Esi)+0x6Cu),g(R::Edx),4u,true);
 goto L414007A0;
L414007A0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007A0u,cpu,fp,flags); /* mov dword ptr [esi + 0x68], ecx */ store((g(R::Esi)+0x68u),g(R::Ecx),4u,true);
 goto L414007A3;
L414007A3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007A3u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], 0x7380ec7b */ store((g(R::Esi)+0x14u),0x7380EC7Bu,4u,true);
 goto L414007AA;
L414007AA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007AAu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], 0x552fd411 */ store((g(R::Esi)+0x10u),0x552FD411u,4u,true);
 goto L414007B1;
L414007B1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007B1u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x10] */ set(R::Ecx,load((g(R::Esi)+0x10u),4u,true));
 goto L414007B4;
L414007B4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007B4u,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x14] */ set(R::Edx,load((g(R::Esi)+0x14u),4u,true));
 goto L414007B7;
L414007B7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007B7u,cpu,fp,flags); /* mov dword ptr [esi + 0x14], edx */ store((g(R::Esi)+0x14u),g(R::Edx),4u,true);
 goto L414007BA;
L414007BA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007BAu,cpu,fp,flags); /* mov dword ptr [esi + 0x10], ecx */ store((g(R::Esi)+0x10u),g(R::Ecx),4u,true);
 goto L414007BD;
L414007BD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007BDu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0xbe4df872 */ store((g(R::Esi)+0x54u),0xBE4DF872u,4u,true);
 goto L414007C4;
L414007C4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007C4u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], 0x24748d56 */ store((g(R::Esi)+0x50u),0x24748D56u,4u,true);
 goto L414007CB;
L414007CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007CBu,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x50] */ set(R::Ecx,load((g(R::Esi)+0x50u),4u,true));
 goto L414007CE;
L414007CE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007CEu,cpu,fp,flags); /* mov edx, dword ptr [esi + 0x54] */ set(R::Edx,load((g(R::Esi)+0x54u),4u,true));
 goto L414007D1;
L414007D1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007D1u,cpu,fp,flags); /* mov dword ptr [esi + 0x1c], edx */ store((g(R::Esi)+0x1Cu),g(R::Edx),4u,true);
 goto L414007D4;
L414007D4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007D4u,cpu,fp,flags); /* mov dword ptr [esi + 0x18], ecx */ store((g(R::Esi)+0x18u),g(R::Ecx),4u,true);
 goto L414007D7;
L414007D7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007D7u,cpu,fp,flags); /* mov dword ptr [esi + 0x50], eax */ store((g(R::Esi)+0x50u),g(R::Eax),4u,true);
 goto L414007DA;
L414007DA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007DAu,cpu,fp,flags); /* mov dword ptr [esi + 0x54], 0 */ store((g(R::Esi)+0x54u),0x0u,4u,true);
 goto L414007E1;
L414007E1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007E1u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x50] */ set(R::Eax,load((g(R::Esi)+0x50u),4u,true));
 goto L414007E4;
L414007E4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007E4u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x54] */ set(R::Ecx,load((g(R::Esi)+0x54u),4u,true));
 goto L414007E7;
L414007E7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007E7u,cpu,fp,flags); /* movaps xmm0, xmmword ptr [esi + 0x60] */ xmm_load((g(R::Esi)+0x60u),0,16u,true,true);
 goto L414007EB;
L414007EB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007EBu,cpu,fp,flags); /* xorps xmm0, xmmword ptr [eax] */ bit_memory((g(R::Eax)),0,Bits::Xor,false);
 goto L414007EE;
L414007EE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007EEu,cpu,fp,flags); /* movaps xmmword ptr [esi + 0x60], xmm0 */ xmm_store((g(R::Esi)+0x60u),0,16u,true,true);
 goto L414007F2;
L414007F2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007F2u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L414007FC;
L414007FC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414007FCu,cpu,fp,flags); /* lea eax, [esi + 0xc0] */ set(R::Eax,(g(R::Esi)+0xC0u));
 goto L41400802;
L41400802: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400802u,cpu,fp,flags); /* lea ecx, [esi + 0x70] */ set(R::Ecx,(g(R::Esi)+0x70u));
 goto L41400805;
L41400805: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400805u,cpu,fp,flags); /* lea edx, [esi + 0x40] */ set(R::Edx,(g(R::Esi)+0x40u));
 goto L41400808;
L41400808: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400808u,cpu,fp,flags); /* lea edi, [esi + 0x60] */ set(R::Edi,(g(R::Esi)+0x60u));
 goto L4140080B;
L4140080B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140080Bu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4140080C;
L4140080C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140080Cu,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4140080D;
L4140080D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140080Du,cpu,fp,flags); /* push edx */ cpu.push_word(g(R::Edx));
 goto L4140080E;
L4140080E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140080Eu,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4140080F;
L4140080F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140080Fu,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x3c] */ set(R::Edi,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41400812;
L41400812: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400812u,cpu,fp,flags); /* call 0x41bc0660 */ invoke(Algorithm::Formatter,0x41400812u);
 goto L41400817;
L41400817: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400817u,cpu,fp,flags); /* add esp, 0x10 */ {const U left=g(R::Esp),right=0x10u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L4140081A;
L4140081A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140081Au,cpu,fp,flags); /* mov eax, dword ptr [0x424f4ae8] */ set(R::Eax,load((0x424F4AE8u),4u,false));
 goto L4140081F;
L4140081F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140081Fu,cpu,fp,flags); /* mov eax, dword ptr [eax + edi] */ set(R::Eax,load((g(R::Eax)+g(R::Edi)),4u,false));
 goto L41400822;
L41400822: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400822u,cpu,fp,flags); /* mov ecx, 0x1800 */ set(R::Ecx,0x1800u);
 goto L41400827;
L41400827: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400827u,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L41400829;
L41400829: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400829u,cpu,fp,flags); /* je 0x41400854 */ if(equal())goto L41400854;goto L4140082B;
L4140082B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140082Bu,cpu,fp,flags); /* mov eax, dword ptr [eax] */ set(R::Eax,load((g(R::Eax)),4u,false));
 goto L4140082D;
L4140082D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140082Du,cpu,fp,flags); /* test eax, eax */ {const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
 goto L4140082F;
L4140082F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140082Fu,cpu,fp,flags); /* je 0x41400854 */ if(equal())goto L41400854;goto L41400831;
L41400831: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400831u,cpu,fp,flags); /* mov eax, dword ptr [eax + 0x9c] */ set(R::Eax,load((g(R::Eax)+0x9Cu),4u,false));
 goto L41400837;
L41400837: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400837u,cpu,fp,flags); /* cmp eax, 0x80 */ {const U left=g(R::Eax),right=0x80u;compare(left,right,32);}
 goto L4140083C;
L4140083C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140083Cu,cpu,fp,flags); /* mov ecx, 0x80 */ set(R::Ecx,0x80u);
 goto L41400841;
L41400841: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400841u,cpu,fp,flags); /* cmovl ecx, eax */ if(!greater_equal())set(R::Ecx,g(R::Eax));
 goto L41400844;
L41400844: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400844u,cpu,fp,flags); /* shl ecx, 4 */ shift(R::Ecx,0x4u,false);
 goto L41400847;
L41400847: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400847u,cpu,fp,flags); /* lea ecx, [ecx + ecx*2] */ set(R::Ecx,(g(R::Ecx)+g(R::Ecx)*0x2u));
 goto L4140084A;
L4140084A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140084Au,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L41400854;
L41400854: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400854u,cpu,fp,flags); /* mov dword ptr [esi + 0x34], ecx */ store((g(R::Esi)+0x34u),g(R::Ecx),4u,true);
 goto L41400857;
L41400857: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400857u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L4140085A;
L4140085A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140085Au,cpu,fp,flags); /* lea ebx, [eax + 0x78c0] */ set(R::Ebx,(g(R::Eax)+0x78C0u));
 goto L41400860;
L41400860: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400860u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L41400863;
L41400863: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400863u,cpu,fp,flags); /* add eax, 0xc0 */ {const U left=g(R::Eax),right=0xC0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41400868;
L41400868: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400868u,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L41400869;
L41400869: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400869u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4140086A;
L4140086A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140086Au,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4140086B;
L4140086B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140086Bu,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x4140086Bu);
 goto L41400870;
L41400870: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400870u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400873;
L41400873: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400873u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0xffffffff */ store((g(R::Esi)+0xF8u),0xFFFFFFFFu,4u,true);
 goto L4140087D;
L4140087D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140087Du,cpu,fp,flags); /* lea eax, [esi + 0x90] */ set(R::Eax,(g(R::Esi)+0x90u));
 goto L41400883;
L41400883: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400883u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x3c] */ set(R::Edi,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41400886;
L41400886: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400886u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L41400888;
L41400888: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400888u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L41400889;
L41400889: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400889u,cpu,fp,flags); /* push 0x7ff00 */ cpu.push_word(0x7FF00u);
 goto L4140088E;
L4140088E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140088Eu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4140088F;
L4140088F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140088Fu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xc] */ set(R::Ebx,load((g(R::Esi)+0xCu),4u,true));
 goto L41400892;
L41400892: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400892u,cpu,fp,flags); /* call 0x41b6d170 */ invoke(Algorithm::Process,0x41400892u);
 goto L41400897;
L41400897: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400897u,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0xb0] */ set(R::Eax,load((g(R::Ebx)+0xB0u),4u,false));
 goto L4140089D;
L4140089D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140089Du,cpu,fp,flags); /* test al, 0x20 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x20u;logical(left&right,8);}
 goto L4140089F;
L4140089F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140089Fu,cpu,fp,flags); /* je 0x41400951 */ if(equal())goto L41400951;goto L414008A5;
L414008A5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008A5u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L414008A8;
L414008A8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008A8u,cpu,fp,flags); /* lea ebx, [eax + 0x90c0] */ set(R::Ebx,(g(R::Eax)+0x90C0u));
 goto L414008AE;
L414008AE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008AEu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L414008B1;
L414008B1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008B1u,cpu,fp,flags); /* add eax, 0x18c0 */ {const U left=g(R::Eax),right=0x18C0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L414008B6;
L414008B6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008B6u,cpu,fp,flags); /* push dword ptr [esi + 0x34] */ cpu.push_word(load((g(R::Esi)+0x34u),4u,true));
 goto L414008B9;
L414008B9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008B9u,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L414008BA;
L414008BA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008BAu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L414008BB;
L414008BB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008BBu,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x414008BBu);
 goto L414008C0;
L414008C0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008C0u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L414008C3;
L414008C3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008C3u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L414008C5;
L414008C5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008C5u,cpu,fp,flags); /* lea eax, [esi + 0x90] */ set(R::Eax,(g(R::Esi)+0x90u));
 goto L414008CB;
L414008CB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008CBu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L414008CC;
L414008CC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008CCu,cpu,fp,flags); /* push 0x7ff00 */ cpu.push_word(0x7FF00u);
 goto L414008D1;
L414008D1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008D1u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L414008D2;
L414008D2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008D2u,cpu,fp,flags); /* call 0x41b6d170 */ invoke(Algorithm::Process,0x414008D2u);
 goto L414008D7;
L414008D7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008D7u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L414008DA;
L414008DA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008DAu,cpu,fp,flags); /* lea ebx, [eax + 0xa8c0] */ set(R::Ebx,(g(R::Eax)+0xA8C0u));
 goto L414008E0;
L414008E0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008E0u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L414008E3;
L414008E3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008E3u,cpu,fp,flags); /* add eax, 0x30c0 */ {const U left=g(R::Eax),right=0x30C0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L414008E8;
L414008E8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008E8u,cpu,fp,flags); /* push dword ptr [esi + 0x34] */ cpu.push_word(load((g(R::Esi)+0x34u),4u,true));
 goto L414008EB;
L414008EB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008EBu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L414008EC;
L414008EC: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008ECu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L414008ED;
L414008ED: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008EDu,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x414008EDu);
 goto L414008F2;
L414008F2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008F2u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L414008F5;
L414008F5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008F5u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L414008F7;
L414008F7: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008F7u,cpu,fp,flags); /* lea eax, [esi + 0x90] */ set(R::Eax,(g(R::Esi)+0x90u));
 goto L414008FD;
L414008FD: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008FDu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L414008FE;
L414008FE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414008FEu,cpu,fp,flags); /* push 0x7ff00 */ cpu.push_word(0x7FF00u);
 goto L41400903;
L41400903: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400903u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41400904;
L41400904: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400904u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xc] */ set(R::Ebx,load((g(R::Esi)+0xCu),4u,true));
 goto L41400907;
L41400907: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400907u,cpu,fp,flags); /* call 0x41b6d170 */ invoke(Algorithm::Process,0x41400907u);
 goto L4140090C;
L4140090C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140090Cu,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0xb0] */ set(R::Eax,load((g(R::Ebx)+0xB0u),4u,false));
 goto L41400912;
L41400912: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400912u,cpu,fp,flags); /* test al, al */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=(cpu.reg(R::Eax).read_masked(0xFFu));logical(left&right,8);}
 goto L41400914;
L41400914: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400914u,cpu,fp,flags); /* jns 0x41400951 */ if(!sign())goto L41400951;goto L41400916;
L41400916: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400916u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L41400919;
L41400919: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400919u,cpu,fp,flags); /* lea ebx, [eax + 0xc0c0] */ set(R::Ebx,(g(R::Eax)+0xC0C0u));
 goto L4140091F;
L4140091F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140091Fu,cpu,fp,flags); /* mov eax, dword ptr [esi + 0xc] */ set(R::Eax,load((g(R::Esi)+0xCu),4u,true));
 goto L41400922;
L41400922: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400922u,cpu,fp,flags); /* add eax, 0x48c0 */ {const U left=g(R::Eax),right=0x48C0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41400927;
L41400927: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400927u,cpu,fp,flags); /* push dword ptr [esi + 0x34] */ cpu.push_word(load((g(R::Esi)+0x34u),4u,true));
 goto L4140092A;
L4140092A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140092Au,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4140092B;
L4140092B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140092Bu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4140092C;
L4140092C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140092Cu,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x4140092Cu);
 goto L41400931;
L41400931: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400931u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400934;
L41400934: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400934u,cpu,fp,flags); /* mov ecx, edi */ cpu.reg(R::Ecx)=cpu.reg(R::Edi);
 goto L41400936;
L41400936: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400936u,cpu,fp,flags); /* lea eax, [esi + 0x90] */ set(R::Eax,(g(R::Esi)+0x90u));
 goto L4140093C;
L4140093C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140093Cu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4140093D;
L4140093D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140093Du,cpu,fp,flags); /* push 0x7ff00 */ cpu.push_word(0x7FF00u);
 goto L41400942;
L41400942: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400942u,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41400943;
L41400943: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400943u,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xc] */ set(R::Ebx,load((g(R::Esi)+0xCu),4u,true));
 goto L41400946;
L41400946: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400946u,cpu,fp,flags); /* call 0x41b6d170 */ invoke(Algorithm::Process,0x41400946u);
 goto L4140094B;
L4140094B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140094Bu,cpu,fp,flags); /* mov eax, dword ptr [ebx + 0xb0] */ set(R::Eax,load((g(R::Ebx)+0xB0u),4u,false));
 goto L41400951;
L41400951: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400951u,cpu,fp,flags); /* lea edi, [esi + 0x90] */ set(R::Edi,(g(R::Esi)+0x90u));
 goto L41400957;
L41400957: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400957u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x34] */ set(R::Ecx,load((g(R::Esi)+0x34u),4u,true));
 goto L4140095A;
L4140095A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140095Au,cpu,fp,flags); /* test al, 0x40 */ {const U left=(cpu.reg(R::Eax).read_masked(0xFFu)),right=0x40u;logical(left&right,8);}
 goto L4140095C;
L4140095C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140095Cu,cpu,fp,flags); /* je 0x41400985 */ if(equal())goto L41400985;goto L4140095E;
L4140095E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140095Eu,cpu,fp,flags); /* mov eax, ebx */ cpu.reg(R::Eax)=cpu.reg(R::Ebx);
 goto L41400960;
L41400960: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400960u,cpu,fp,flags); /* add ebx, 0xd8c0 */ {const U left=g(R::Ebx),right=0xD8C0u,result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32);}
 goto L41400966;
L41400966: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400966u,cpu,fp,flags); /* add eax, 0x60c0 */ {const U left=g(R::Eax),right=0x60C0u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L4140096B;
L4140096B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140096Bu,cpu,fp,flags); /* push ecx */ cpu.push_word(g(R::Ecx));
 goto L4140096C;
L4140096C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140096Cu,cpu,fp,flags); /* push eax */ cpu.push_word(g(R::Eax));
 goto L4140096D;
L4140096D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140096Du,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L4140096E;
L4140096E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140096Eu,cpu,fp,flags); /* call 0x4200c9a0 */ invoke(Algorithm::Copy,0x4140096Eu);
 goto L41400973;
L41400973: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400973u,cpu,fp,flags); /* add esp, 0xc */ {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400976;
L41400976: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400976u,cpu,fp,flags); /* mov ecx, dword ptr [esi + 0x3c] */ set(R::Ecx,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41400979;
L41400979: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400979u,cpu,fp,flags); /* push edi */ cpu.push_word(g(R::Edi));
 goto L4140097A;
L4140097A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140097Au,cpu,fp,flags); /* push 0x7ff00 */ cpu.push_word(0x7FF00u);
 goto L4140097F;
L4140097F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140097Fu,cpu,fp,flags); /* push ebx */ cpu.push_word(g(R::Ebx));
 goto L41400980;
L41400980: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400980u,cpu,fp,flags); /* call 0x41b6d170 */ invoke(Algorithm::Process,0x41400980u);
 goto L41400985;
L41400985: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400985u,cpu,fp,flags); /* mov al, 1 */ cpu.reg(R::Eax).write_masked(0xFFu,0x1u);
 goto L41400987;
L41400987: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400987u,cpu,fp,flags); /* jmp 0x41400360 */ goto L41400360;
L4140098C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140098Cu,cpu,fp,flags); /* push 0x42500674 */ cpu.push_word(0x42500674u);
 goto L41400991;
L41400991: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400991u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41400991u);
 goto L41400996;
L41400996: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400996u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,true));
 goto L41400999;
L41400999: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400999u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L4140099C;
L4140099C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x4140099Cu,cpu,fp,flags); /* cmp dword ptr [0x42500674], -1 */ {const U left=load((0x42500674u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L414009A3;
L414009A3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009A3u,cpu,fp,flags); /* jne 0x4140032f */ if(!equal())goto L4140032F;goto L414009A9;
L414009A9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009A9u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L414009AE;
L414009AE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009AEu,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L414009B4;
L414009B4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009B4u,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x414009B4u));
 goto L414009BB;
L414009BB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009BBu,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L414009BE;
L414009BE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009BEu,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L414009C4;
L414009C4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009C4u,cpu,fp,flags); /* jg 0x41400ade */ if(greater())goto L41400ADE;goto L414009CA;
L414009CA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009CAu,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 0 */ store((g(R::Esi)+0xF8u),0x0u,4u,true);
 goto L414009D4;
L414009D4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009D4u,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L414009D9;
L414009D9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009D9u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L414009DB;
L414009DB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009DBu,cpu,fp,flags); /* push 0xaf16f14c */ cpu.push_word(0xAF16F14Cu);
 goto L414009E0;
L414009E0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009E0u,cpu,fp,flags); /* push 0x72822e7f */ cpu.push_word(0x72822E7Fu);
 goto L414009E5;
L414009E5: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009E5u,cpu,fp,flags); /* call 0x41b89800 */ property(0x414009E5u);
 goto L414009EA;
L414009EA: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009EAu,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L414009F0;
L414009F0: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009F0u,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L414009F6;
L414009F6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x414009F6u,cpu,fp,flags); /* ja 0x41400a0c */ if(!(above()))unsupported("EntryTest opaque alternative at414009F6");goto L41400A0C;
L41400A0C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A0Cu,cpu,fp,flags); /* mov dword ptr [0x42500650], eax */ store((0x42500650u),g(R::Eax),4u,false);
 goto L41400A11;
L41400A11: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A11u,cpu,fp,flags); /* push 0x42500674 */ cpu.push_word(0x42500674u);
 goto L41400A16;
L41400A16: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A16u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41400A16u);
 goto L41400A1B;
L41400A1B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A1Bu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400A1E;
L41400A1E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A1Eu,cpu,fp,flags); /* mov ebx, dword ptr [esi + 0xc] */ set(R::Ebx,load((g(R::Esi)+0xCu),4u,true));
 goto L41400A21;
L41400A21: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A21u,cpu,fp,flags); /* mov eax, dword ptr [esi + 0x38] */ set(R::Eax,load((g(R::Esi)+0x38u),4u,true));
 goto L41400A24;
L41400A24: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A24u,cpu,fp,flags); /* jmp 0x4140032f */ goto L4140032F;
L41400A29: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A29u,cpu,fp,flags); /* push 0x424b03a8 */ cpu.push_word(0x424B03A8u);
 goto L41400A2E;
L41400A2E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A2Eu,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41400A2Eu);
 goto L41400A33;
L41400A33: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A33u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400A36;
L41400A36: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A36u,cpu,fp,flags); /* cmp dword ptr [0x424b03a8], -1 */ {const U left=load((0x424B03A8u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41400A3D;
L41400A3D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A3Du,cpu,fp,flags); /* jne 0x414004b8 */ if(!equal())goto L414004B8;goto L41400A43;
L41400A43: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A43u,cpu,fp,flags); /* mov eax, dword ptr [0x424b1c50] */ set(R::Eax,load((0x424B1C50u),4u,false));
 goto L41400A48;
L41400A48: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A48u,cpu,fp,flags); /* mov ecx, dword ptr [0x42518540] */ set(R::Ecx,load((0x42518540u),4u,false));
 goto L41400A4E;
L41400A4E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A4Eu,cpu,fp,flags); /* mov edx, dword ptr fs:[0x2c] */ set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41400A4Eu));
 goto L41400A55;
L41400A55: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A55u,cpu,fp,flags); /* mov ecx, dword ptr [edx + ecx*4] */ set(R::Ecx,load((g(R::Edx)+g(R::Ecx)*0x4u),4u,false));
 goto L41400A58;
L41400A58: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A58u,cpu,fp,flags); /* cmp eax, dword ptr [ecx + 8] */ {const U left=g(R::Eax),right=load((g(R::Ecx)+0x8u),4u,false);compare(left,right,32);}
 goto L41400A5E;
L41400A5E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A5Eu,cpu,fp,flags); /* jg 0x41400b35 */ if(greater())goto L41400B35;goto L41400A64;
L41400A64: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A64u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 1 */ store((g(R::Esi)+0xF8u),0x1u,4u,true);
 goto L41400A6E;
L41400A6E: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A6Eu,cpu,fp,flags); /* mov ecx, 0x424f4b04 */ set(R::Ecx,0x424F4B04u);
 goto L41400A73;
L41400A73: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A73u,cpu,fp,flags); /* push 0 */ cpu.push_word(0x0u);
 goto L41400A75;
L41400A75: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A75u,cpu,fp,flags); /* push 0xb8bc46d7 */ cpu.push_word(0xB8BC46D7u);
 goto L41400A7A;
L41400A7A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A7Au,cpu,fp,flags); /* push 0xbf9a8bcf */ cpu.push_word(0xBF9A8BCFu);
 goto L41400A7F;
L41400A7F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A7Fu,cpu,fp,flags); /* call 0x41b89800 */ property(0x41400A7Fu);
 goto L41400A84;
L41400A84: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A84u,cpu,fp,flags); /* lea ecx, [eax - 0x12001] */ set(R::Ecx,(g(R::Eax)+0xFFFEDFFFu));
 goto L41400A8A;
L41400A8A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A8Au,cpu,fp,flags); /* cmp ecx, 0xfffedefe */ {const U left=g(R::Ecx),right=0xFFFEDEFEu;compare(left,right,32);}
 goto L41400A90;
L41400A90: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400A90u,cpu,fp,flags); /* ja 0x41400ac1 */ if(!(above()))unsupported("EntryTest opaque alternative at41400A90");goto L41400AC1;
L41400AC1: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AC1u,cpu,fp,flags); /* add eax, 8 */ {const U left=g(R::Eax),right=0x8u,result=left+right;set(R::Eax,result);arithmetic(left,right,result,true,32);}
 goto L41400AC4;
L41400AC4: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AC4u,cpu,fp,flags); /* mov dword ptr [0x424f4ae8], eax */ store((0x424F4AE8u),g(R::Eax),4u,false);
 goto L41400AC9;
L41400AC9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AC9u,cpu,fp,flags); /* push 0x424b03a8 */ cpu.push_word(0x424B03A8u);
 goto L41400ACE;
L41400ACE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400ACEu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41400ACEu);
 goto L41400AD3;
L41400AD3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AD3u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400AD6;
L41400AD6: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AD6u,cpu,fp,flags); /* mov edi, dword ptr [esi + 0x3c] */ set(R::Edi,load((g(R::Esi)+0x3Cu),4u,true));
 goto L41400AD9;
L41400AD9: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AD9u,cpu,fp,flags); /* jmp 0x414004b8 */ goto L414004B8;
L41400ADE: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400ADEu,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41400AE3;
L41400AE3: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AE3u,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41400AE3u);
 goto L41400AE8;
L41400AE8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AE8u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400AEB;
L41400AEB: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AEBu,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41400AF2;
L41400AF2: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AF2u,cpu,fp,flags); /* jne 0x414009ca */ if(!equal())goto L414009CA;goto L41400AF8;
L41400AF8: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400AF8u,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41400B02;
L41400B02: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B02u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41400B0C;
L41400B0C: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B0Cu,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41400B16;
L41400B16: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B16u,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41400B1B;
L41400B1B: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B1Bu,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41400B1Bu);
 goto L41400B20;
L41400B20: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B20u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400B23;
L41400B23: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B23u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41400B28;
L41400B28: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B28u,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41400B28u);
 goto L41400B2D;
L41400B2D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B2Du,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400B30;
L41400B30: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B30u,cpu,fp,flags); /* jmp 0x414009ca */ goto L414009CA;
L41400B35: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B35u,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41400B3A;
L41400B3A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B3Au,cpu,fp,flags); /* call 0x41da7c6a */ invoke(Algorithm::Header,0x41400B3Au);
 goto L41400B3F;
L41400B3F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B3Fu,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400B42;
L41400B42: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B42u,cpu,fp,flags); /* cmp dword ptr [0x424b1c50], -1 */ {const U left=load((0x424B1C50u),4u,false),right=0xFFFFFFFFu;compare(left,right,32);}
 goto L41400B49;
L41400B49: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B49u,cpu,fp,flags); /* jne 0x41400a64 */ if(!equal())goto L41400A64;goto L41400B4F;
L41400B4F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B4Fu,cpu,fp,flags); /* mov dword ptr [0x424f4b04], 0 */ store((0x424F4B04u),0x0u,4u,false);
 goto L41400B59;
L41400B59: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B59u,cpu,fp,flags); /* mov dword ptr [0x424f4b08], 0 */ store((0x424F4B08u),0x0u,4u,false);
 goto L41400B63;
L41400B63: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B63u,cpu,fp,flags); /* mov dword ptr [0x424f4b0c], 0 */ store((0x424F4B0Cu),0x0u,4u,false);
 goto L41400B6D;
L41400B6D: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B6Du,cpu,fp,flags); /* push 0x412e8b30 */ cpu.push_word(0x412E8B30u);
 goto L41400B72;
L41400B72: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B72u,cpu,fp,flags); /* call 0x41da7e9b */ invoke(Algorithm::Atexit,0x41400B72u);
 goto L41400B77;
L41400B77: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B77u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400B7A;
L41400B7A: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B7Au,cpu,fp,flags); /* push 0x424b1c50 */ cpu.push_word(0x424B1C50u);
 goto L41400B7F;
L41400B7F: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B7Fu,cpu,fp,flags); /* call 0x41da7ce4 */ invoke(Algorithm::Footer,0x41400B7Fu);
 goto L41400B84;
L41400B84: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B84u,cpu,fp,flags); /* add esp, 4 */ {const U left=g(R::Esp),right=0x4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32);}
 goto L41400B87;
L41400B87: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B87u,cpu,fp,flags); /* mov dword ptr [esi + 0xf8], 1 */ store((g(R::Esi)+0xF8u),0x1u,4u,true);
 goto L41400B91;
L41400B91: FC_ENTRY_TEST_SHARED_NATIVE_TRACE(0x41400B91u,cpu,fp,flags); /* jmp 0x41400a64 */ goto L41400A64;
 }
};
}
void candidate_entry_test_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestSharedNativeComponents& components){EntryTestSource(call,cpu,fp,flags,components).run();}
void candidate_entry_test_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestSourceNativeComponents& components){EntryTestSource(call,cpu,fp,flags,components.common,&components).run();}
void candidate_entry_test_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestMatrixNativeComponents& components){EntryTestSource(call,cpu,fp,flags,components.common.common,&components.common,&components).run();}
void candidate_entry_test_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestConnectedNativeComponents& components){EntryTestSource(call,cpu,fp,flags,components.common.common.common,&components.common.common,&components.common,&components).run();}
void candidate_entry_test_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryTestConnectedNativeComponents& components,NativeFmodSharedNativeComponents& fmod){EntryTestSource(call,cpu,fp,flags,components.common.common.common,&components.common.common,&components.common,&components,&fmod).run();}

}
