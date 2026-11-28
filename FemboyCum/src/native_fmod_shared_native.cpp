#include "fc/native_fmod_shared_native.hpp"
#include <array>
#include <bit>
#include <vector>
#ifndef FC_NATIVE_FMOD_SHARED_TRACE
#define FC_NATIVE_FMOD_SHARED_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]]void fmod_unsupported(const char* why){throw UnsupportedCandidateNativeAbiPath(why);}
class FmodSource {
 CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& flags;NativeFmodSharedNativeComponents& c;
 std::vector<CandidateNativeCallBoundary> frames;
 U g(R r){return cpu.reg(r).read();}void set(R r,U v){cpu.define_register(r,v);}
 static U mask(U width){return width==32?0xFFFFFFFFu:(U(1)<<width)-1;}
 U part(R r,U width,U shift){return(cpu.reg(r).read_masked(mask(width)<<shift)>>shift)&mask(width);}
 void put(R r,U width,U shift,U v){cpu.reg(r).write_masked(mask(width)<<shift,(v&mask(width))<<shift);}
 U load(U a,U n,bool stack){const auto b=stack?cpu.read_stack_bytes(a,n):cpu.storage().read_bytes(a,n);if(b.size()!=n)fmod_unsupported("fmod short integer operand");U v=0;for(U i=0;i<n;++i)v|=U(b[i])<<(i*8);return v;}
 void store(U a,U v,U n,bool stack){std::array<std::uint8_t,4>b{};for(U i=0;i<n;++i)b[i]=std::uint8_t(v>>(i*8));if(stack)cpu.write_stack_bytes(a,{b.data(),n});else cpu.storage().write_bytes(a,{b.data(),n});}
 void arithmetic(U a,U b,U v,bool add,U width=32,U written=All){const U m=mask(width),sign=U(1)<<(width-1);a&=m;b&=m;v&=m;const bool carry=add?W(a)+b>m:a<b,overflow=add?((~(a^b)&(a^v)&sign)!=0):(((a^b)&(a^v)&sign)!=0);const U out=(carry?CF:0)|(overflow?OF:0)|(v==0?ZF:0)|((v&sign)?SF:0)|((a^b^v)&AF)|((std::popcount(v&255)%2==0)?PF:0);flags.apply({written,out&written,0});}
 void logical(U v,U width){v&=mask(width);flags.apply({All&~AF,(v==0?ZF:0)|((v&(U(1)<<(width-1)))?SF:0)|((std::popcount(v&255)%2==0)?PF:0),AF});}
 void shift(R r,U width,U position,U count,bool left,bool sign_extend){count&=31;if(!count)return;const U old=part(r,width,position),m=mask(width);if(count>width)fmod_unsupported("fmod shift exceeds native selected width");U result=left?(old<<count):(old>>count);if(!left&&sign_extend&&(old&(U(1)<<(width-1))))result|=m^(m>>count);result&=m;put(r,width,position,result);const U carry=left?((old>>(width-count))&1):((old>>(count-1))&1);U value=(carry?CF:0)|(result==0?ZF:0)|((result&(U(1)<<(width-1)))?SF:0)|((std::popcount(result&255)%2==0)?PF:0);if(count==1&&left&&(((result>>(width-1))^carry)&1))value|=OF;flags.apply({count==1?All&~AF:All&~(AF|OF),value,count==1?AF:AF|OF});}
 void rotate_left(R r,U width,U position,U count){count&=31;if(!count)return;const U amount=count%width;if(!amount)fmod_unsupported("unexpected fmod rotate count");const U old=part(r,width,position),result=((old<<amount)|(old>>(width-amount)))&mask(width);put(r,width,position,result);const U carry=result&1;flags.apply({count==1?CF|OF:CF,carry|(count==1?((((result>>(width-1))^carry)&1)<<11):0),count==1?0:OF});}
 bool condition(const char* code){if(code[0]=='e')return flags.read(ZF)!=0;if(code[0]=='n')return flags.read(ZF)==0;if(code[0]=='p')return flags.read(PF)!=0;if(code[0]=='g'){const U f=flags.read(SF|ZF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF);}if(code[0]=='a'&&code[1]=='e')return flags.read(CF)==0;if(code[0]=='a')return flags.read(CF|ZF)==0;if(code[0]=='b')return flags.read(CF|ZF)!=0;fmod_unsupported("unknown fmod condition");}
 void fp_instruction(U site,Op opcode,U st,U token,U input,U output,bool stack){CandidateNativeFpInstruction request{};request.opcode=opcode;request.logical_st_index=std::uint8_t(st);const bool computation=opcode!=Op::Wait&&opcode!=Op::Fnstcw&&opcode!=Op::FnstswAx&&opcode!=Op::FnstswMemory16&&opcode!=Op::Fldcw;
  if(computation)request.origin=c.origins.origin_for_x87_instruction(site);request.origin.evidence_instruction=site;if(input||output)request.origin.memory_token=token;else request.origin.memory_token.reset();
  if(input){const auto b=stack?cpu.read_stack_bytes(token,input):cpu.storage().read_bytes(token,input);if(b.size()!=input)fmod_unsupported("fmod short x87 input");request.operand_kind=Kind::CapturedMemory;request.captured_operand.size=std::uint8_t(input);for(U i=0;i<input;++i)request.captured_operand.bytes[i]=b[i];}
  auto prepared=fp.prepare_instruction(request,c.numeric,flags);const auto completion=prepared.completion();if(prepared.writeback()==CandidateNativeFpWriteback::Produced){const auto result=prepared.result_bytes();if(prepared.result_destination()==CandidateNativeFpResultDestination::LowAx){if(result.size!=2)fmod_unsupported("fmod invalid status result");put(R::Eax,16,0,U(result.bytes[0])|(U(result.bytes[1])<<8));}else if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand){if(result.size!=output)fmod_unsupported("fmod invalid memory result width");if(stack)cpu.write_stack_bytes(token,{result.bytes.data(),result.size});else cpu.storage().write_bytes(token,{result.bytes.data(),result.size});}else fmod_unsupported("fmod unexpected prepared result");}fp.commit_instruction(prepared,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)fmod_unsupported("fmod native FP exception delivered; OS continuation unavailable");}
 void internal(U site,U size){frames.push_back(cpu.begin_call(site,size));}
 bool returned(U& pc){const auto call=frames.back();cpu.return_from_closed(call.return_eip,0);frames.pop_back();if(frames.empty())return true;pc=call.return_eip;return false;}
 void checker(){const U checked=g(R::Ecx),target=load(0x42529000,4,false);const auto call=cpu.begin_call(0x420507B4,6);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);c.effects.guard_check_from_target(entry,joint.context().entry_fp,target,checked);joint.complete();}
 void reporter(){const auto call=cpu.begin_call(0x42048986,5);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);c.effects.report_42051423(entry,joint.context().entry_fp);joint.complete();}
 void string_dword(){const U value=load(g(R::Esi),4,true);store(g(R::Edi),value,4,true);set(R::Esi,g(R::Esi)+4);set(R::Edi,g(R::Edi)+4);}
public:
 FmodSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,NativeFmodSharedNativeComponents& c):cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(call);if(g(R::Esp)!=call.entry_esp)fmod_unsupported("fmod entry ESP differs from issued CALL");frames.push_back(call);}
 void run(){U pc=0x42031040;for(;;){switch(pc){
case 0x42031040u: FC_NATIVE_FMOD_SHARED_TRACE(0x42031040u,cpu,fp,flags); /* mov edx, 0x4216a840 */
 set(R::Edx,0x4216A840u);pc=0x42031045u;break;
case 0x42031045u: FC_NATIVE_FMOD_SHARED_TRACE(0x42031045u,cpu,fp,flags); /* jmp 0x42048809 */
 pc=0x42048809u;break;
case 0x42048809u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048809u,cpu,fp,flags); /* push ebp */
 cpu.push_word(g(R::Ebp));pc=0x4204880Au;break;
case 0x4204880Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204880Au,cpu,fp,flags); /* mov ebp, esp */
 cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x4204880Cu;break;
case 0x4204880Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204880Cu,cpu,fp,flags); /* add esp, 0xfffffd30 */
 {const U left=g(R::Esp),right=0xFFFFFD30u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x42048812u;break;
case 0x42048812u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048812u,cpu,fp,flags); /* push ebx */
 cpu.push_word(g(R::Ebx));pc=0x42048813u;break;
case 0x42048813u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048813u,cpu,fp,flags); /* push dword ptr [ebp + 0xc] */
 cpu.push_word(load((g(R::Ebp)+0xCu),4u,true));pc=0x42048816u;break;
case 0x42048816u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048816u,cpu,fp,flags); /* push dword ptr [ebp + 8] */
 cpu.push_word(load((g(R::Ebp)+0x8u),4u,true));pc=0x42048819u;break;
case 0x42048819u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048819u,cpu,fp,flags); /* call 0x420489cb */
 internal(0x42048819u,5u);pc=0x420489CBu;break;
case 0x4204881Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204881Eu,cpu,fp,flags); /* add esp, 8 */
 {const U left=g(R::Esp),right=0x8u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x42048821u;break;
case 0x42048821u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048821u,cpu,fp,flags); /* push dword ptr [ebp + 0x14] */
 cpu.push_word(load((g(R::Ebp)+0x14u),4u,true));pc=0x42048824u;break;
case 0x42048824u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048824u,cpu,fp,flags); /* push dword ptr [ebp + 0x10] */
 cpu.push_word(load((g(R::Ebp)+0x10u),4u,true));pc=0x42048827u;break;
case 0x42048827u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048827u,cpu,fp,flags); /* call 0x420489cb */
 internal(0x42048827u,5u);pc=0x420489CBu;break;
case 0x4204882Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204882Cu,cpu,fp,flags); /* add esp, 8 */
 {const U left=g(R::Esp),right=0x8u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204882Fu;break;
case 0x4204882Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204882Fu,cpu,fp,flags); /* wait  */
 fp_instruction(0x4204882Fu,Op::Wait,0u,0,0u,0u,false);pc=0x42048830u;break;
case 0x42048830u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048830u,cpu,fp,flags); /* fnstcw word ptr [ebp - 0xa4] */
 fp_instruction(0x42048830u,Op::Fnstcw,0u,(g(R::Ebp)+0xFFFFFF5Cu),0u,2u,true);pc=0x42048836u;break;
case 0x42048836u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048836u,cpu,fp,flags); /* or byte ptr [ebp - 0x2c8], 2 */
 {const U left=load((g(R::Ebp)+0xFFFFFD38u),1u,true),right=0x2u,result=left|right;store((g(R::Ebp)+0xFFFFFD38u),result,1u,true);logical(result,8u);}pc=0x4204883Du;break;
case 0x4204883Du: FC_NATIVE_FMOD_SHARED_TRACE(0x4204883Du,cpu,fp,flags); /* call 0x42050725 */
 internal(0x4204883Du,5u);pc=0x42050725u;break;
case 0x42048842u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048842u,cpu,fp,flags); /* call 0x4204884a */
 internal(0x42048842u,5u);pc=0x4204884Au;break;
case 0x42048847u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048847u,cpu,fp,flags); /* pop ebx */
 set(R::Ebx,cpu.pop_word());pc=0x42048848u;break;
case 0x42048848u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048848u,cpu,fp,flags); /* leave  */
 cpu.reg(R::Esp)=cpu.reg(R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x42048849u;break;
case 0x42048849u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048849u,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x4204884Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204884Au,cpu,fp,flags); /* and byte ptr [ebp - 0x2c8], 0xfe */
 {const U left=load((g(R::Ebp)+0xFFFFFD38u),1u,true),right=0xFEu,result=left&right;store((g(R::Ebp)+0xFFFFFD38u),result,1u,true);logical(result,8u);}pc=0x42048851u;break;
case 0x42048851u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048851u,cpu,fp,flags); /* cmp dword ptr [0x42528b58], 0 */
 {const U left=load((0x42528B58u),4u,false),right=0x0u,result=left-right;arithmetic(left,right,result,false,32u);}pc=0x42048858u;break;
case 0x42048858u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048858u,cpu,fp,flags); /* jne 0x420488a9 */
 pc=condition("ne")?0x420488A9u:0x4204885Au;break;
case 0x4204885Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204885Au,cpu,fp,flags); /* fst qword ptr [ebp - 0x2d0] */
 fp_instruction(0x4204885Au,Op::Fst64,0u,(g(R::Ebp)+0xFFFFFD30u),0u,8u,true);pc=0x42048860u;break;
case 0x42048860u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048860u,cpu,fp,flags); /* mov al, byte ptr [ebp - 0x90] */
 put(R::Eax,8u,0u,load((g(R::Ebp)+0xFFFFFF70u),1u,true));pc=0x42048866u;break;
case 0x42048866u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048866u,cpu,fp,flags); /* or al, al */
 {const U left=part(R::Eax,8u,0u),right=part(R::Eax,8u,0u),result=left|right;put(R::Eax,8u,0u,result);logical(result,8u);}pc=0x42048868u;break;
case 0x42048868u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048868u,cpu,fp,flags); /* je 0x42048884 */
 pc=condition("e")?0x42048884u:0x4204886Au;break;
case 0x4204886Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204886Au,cpu,fp,flags); /* cmp al, 0xff */
 {const U left=part(R::Eax,8u,0u),right=0xFFu,result=left-right;arithmetic(left,right,result,false,8u);}pc=0x4204886Cu;break;
case 0x4204886Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204886Cu,cpu,fp,flags); /* je 0x420488c9 */
 pc=condition("e")?0x420488C9u:0x4204886Eu;break;
case 0x4204886Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204886Eu,cpu,fp,flags); /* cmp al, 0xfe */
 {const U left=part(R::Eax,8u,0u),right=0xFEu,result=left-right;arithmetic(left,right,result,false,8u);}pc=0x42048870u;break;
case 0x42048870u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048870u,cpu,fp,flags); /* je 0x420488b1 */
 pc=condition("e")?0x420488B1u:0x42048872u;break;
case 0x42048872u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048872u,cpu,fp,flags); /* or al, al */
 {const U left=part(R::Eax,8u,0u),right=part(R::Eax,8u,0u),result=left|right;put(R::Eax,8u,0u,result);logical(result,8u);}pc=0x42048874u;break;
case 0x42048874u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048874u,cpu,fp,flags); /* je 0x420488a9 */
 pc=condition("e")?0x420488A9u:0x42048876u;break;
case 0x42048876u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048876u,cpu,fp,flags); /* movsx eax, al */
 {const U value=part(R::Eax,8u,0u);set(R::Eax,(value&(1u<<7))?(value|0xFFFFFF00u):value);}pc=0x42048879u;break;
case 0x42048879u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048879u,cpu,fp,flags); /* mov dword ptr [ebp - 0x8e], eax */
 store((g(R::Ebp)+0xFFFFFF72u),g(R::Eax),4u,true);pc=0x4204887Fu;break;
case 0x4204887Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204887Fu,cpu,fp,flags); /* jmp 0x42048936 */
 pc=0x42048936u;break;
case 0x42048884u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048884u,cpu,fp,flags); /* mov ax, word ptr [ebp - 0xa4] */
 put(R::Eax,16u,0u,load((g(R::Ebp)+0xFFFFFF5Cu),2u,true));pc=0x4204888Bu;break;
case 0x4204888Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204888Bu,cpu,fp,flags); /* and ax, 0x20 */
 {const U left=part(R::Eax,16u,0u),right=0x20u,result=left&right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x4204888Fu;break;
case 0x4204888Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204888Fu,cpu,fp,flags); /* jne 0x420488a9 */
 pc=condition("ne")?0x420488A9u:0x42048891u;break;
case 0x42048891u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048891u,cpu,fp,flags); /* wait  */
 fp_instruction(0x42048891u,Op::Wait,0u,0,0u,0u,false);pc=0x42048892u;break;
case 0x42048892u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048892u,cpu,fp,flags); /* fnstsw ax */
 fp_instruction(0x42048892u,Op::FnstswAx,0u,0,0u,0u,false);pc=0x42048894u;break;
case 0x42048894u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048894u,cpu,fp,flags); /* and ax, 0x20 */
 {const U left=part(R::Eax,16u,0u),right=0x20u,result=left&right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x42048898u;break;
case 0x42048898u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048898u,cpu,fp,flags); /* je 0x420488a9 */
 pc=condition("e")?0x420488A9u:0x4204889Au;break;
case 0x4204889Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204889Au,cpu,fp,flags); /* mov dword ptr [ebp - 0x8e], 8 */
 store((g(R::Ebp)+0xFFFFFF72u),0x8u,4u,true);pc=0x420488A4u;break;
case 0x420488A4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488A4u,cpu,fp,flags); /* jmp 0x42048936 */
 pc=0x42048936u;break;
case 0x420488A9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488A9u,cpu,fp,flags); /* fldcw word ptr [ebp - 0xa4] */
 fp_instruction(0x420488A9u,Op::Fldcw,0u,(g(R::Ebp)+0xFFFFFF5Cu),2u,0u,true);pc=0x420488AFu;break;
case 0x420488AFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488AFu,cpu,fp,flags); /* wait  */
 fp_instruction(0x420488AFu,Op::Wait,0u,0,0u,0u,false);pc=0x420488B0u;break;
case 0x420488B0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488B0u,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x420488B1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488B1u,cpu,fp,flags); /* mov ax, word ptr [ebp - 0x2ca] */
 put(R::Eax,16u,0u,load((g(R::Ebp)+0xFFFFFD36u),2u,true));pc=0x420488B8u;break;
case 0x420488B8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488B8u,cpu,fp,flags); /* and ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left&right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x420488BCu;break;
case 0x420488BCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488BCu,cpu,fp,flags); /* or ax, ax */
 {const U left=part(R::Eax,16u,0u),right=part(R::Eax,16u,0u),result=left|right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x420488BFu;break;
case 0x420488BFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488BFu,cpu,fp,flags); /* je 0x420488dc */
 pc=condition("e")?0x420488DCu:0x420488C1u;break;
case 0x420488C1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488C1u,cpu,fp,flags); /* cmp ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left-right;arithmetic(left,right,result,false,16u);}pc=0x420488C5u;break;
case 0x420488C5u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488C5u,cpu,fp,flags); /* je 0x4204890a */
 pc=condition("e")?0x4204890Au:0x420488C7u;break;
case 0x420488C7u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488C7u,cpu,fp,flags); /* jmp 0x42048884 */
 pc=0x42048884u;break;
case 0x420488C9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488C9u,cpu,fp,flags); /* mov ax, word ptr [ebp - 0x2ca] */
 put(R::Eax,16u,0u,load((g(R::Ebp)+0xFFFFFD36u),2u,true));pc=0x420488D0u;break;
case 0x420488D0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488D0u,cpu,fp,flags); /* and ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left&right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x420488D4u;break;
case 0x420488D4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488D4u,cpu,fp,flags); /* cmp ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left-right;arithmetic(left,right,result,false,16u);}pc=0x420488D8u;break;
case 0x420488D8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488D8u,cpu,fp,flags); /* je 0x4204890a */
 pc=condition("e")?0x4204890Au:0x420488DAu;break;
case 0x420488DAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488DAu,cpu,fp,flags); /* jmp 0x42048884 */
 pc=0x42048884u;break;
case 0x420488DCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488DCu,cpu,fp,flags); /* mov dword ptr [ebp - 0x8e], 4 */
 store((g(R::Ebp)+0xFFFFFF72u),0x4u,4u,true);pc=0x420488E6u;break;
case 0x420488E6u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488E6u,cpu,fp,flags); /* fld qword ptr [0x4216a5f8] */
 fp_instruction(0x420488E6u,Op::Fld64,0u,(0x4216A5F8u),8u,0u,false);pc=0x420488ECu;break;
case 0x420488ECu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488ECu,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x420488ECu,Op::FxchSt,1u,0,0u,0u,false);pc=0x420488EEu;break;
case 0x420488EEu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488EEu,cpu,fp,flags); /* fscale  */
 fp_instruction(0x420488EEu,Op::Fscale,0u,0,0u,0u,false);pc=0x420488F0u;break;
case 0x420488F0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488F0u,cpu,fp,flags); /* fstp st(1) */
 fp_instruction(0x420488F0u,Op::FstpSt,1u,0,0u,0u,false);pc=0x420488F2u;break;
case 0x420488F2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488F2u,cpu,fp,flags); /* fld st(0) */
 fp_instruction(0x420488F2u,Op::FldSt,0u,0,0u,0u,false);pc=0x420488F4u;break;
case 0x420488F4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488F4u,cpu,fp,flags); /* fabs  */
 fp_instruction(0x420488F4u,Op::Fabs,0u,0,0u,0u,false);pc=0x420488F6u;break;
case 0x420488F6u: FC_NATIVE_FMOD_SHARED_TRACE(0x420488F6u,cpu,fp,flags); /* fcomp qword ptr [0x4216a5e8] */
 fp_instruction(0x420488F6u,Op::Fcomp64,0u,(0x4216A5E8u),8u,0u,false);pc=0x420488FCu;break;
case 0x420488FCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488FCu,cpu,fp,flags); /* wait  */
 fp_instruction(0x420488FCu,Op::Wait,0u,0,0u,0u,false);pc=0x420488FDu;break;
case 0x420488FDu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488FDu,cpu,fp,flags); /* fnstsw ax */
 fp_instruction(0x420488FDu,Op::FnstswAx,0u,0,0u,0u,false);pc=0x420488FFu;break;
case 0x420488FFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420488FFu,cpu,fp,flags); /* sahf  */
 flags.apply({CF|PF|AF|ZF|SF,part(R::Eax,8,8)&(CF|PF|AF|ZF|SF),0});pc=0x42048900u;break;
case 0x42048900u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048900u,cpu,fp,flags); /* jae 0x42048936 */
 pc=condition("ae")?0x42048936u:0x42048902u;break;
case 0x42048902u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048902u,cpu,fp,flags); /* fmul qword ptr [0x4216a608] */
 fp_instruction(0x42048902u,Op::Fmul64,0u,(0x4216A608u),8u,0u,false);pc=0x42048908u;break;
case 0x42048908u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048908u,cpu,fp,flags); /* jmp 0x42048936 */
 pc=0x42048936u;break;
case 0x4204890Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204890Au,cpu,fp,flags); /* mov dword ptr [ebp - 0x8e], 3 */
 store((g(R::Ebp)+0xFFFFFF72u),0x3u,4u,true);pc=0x42048914u;break;
case 0x42048914u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048914u,cpu,fp,flags); /* fld qword ptr [0x4216a5f0] */
 fp_instruction(0x42048914u,Op::Fld64,0u,(0x4216A5F0u),8u,0u,false);pc=0x4204891Au;break;
case 0x4204891Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204891Au,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x4204891Au,Op::FxchSt,1u,0,0u,0u,false);pc=0x4204891Cu;break;
case 0x4204891Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204891Cu,cpu,fp,flags); /* fscale  */
 fp_instruction(0x4204891Cu,Op::Fscale,0u,0,0u,0u,false);pc=0x4204891Eu;break;
case 0x4204891Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204891Eu,cpu,fp,flags); /* fstp st(1) */
 fp_instruction(0x4204891Eu,Op::FstpSt,1u,0,0u,0u,false);pc=0x42048920u;break;
case 0x42048920u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048920u,cpu,fp,flags); /* fld st(0) */
 fp_instruction(0x42048920u,Op::FldSt,0u,0,0u,0u,false);pc=0x42048922u;break;
case 0x42048922u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048922u,cpu,fp,flags); /* fabs  */
 fp_instruction(0x42048922u,Op::Fabs,0u,0,0u,0u,false);pc=0x42048924u;break;
case 0x42048924u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048924u,cpu,fp,flags); /* fcomp qword ptr [0x4216a5e0] */
 fp_instruction(0x42048924u,Op::Fcomp64,0u,(0x4216A5E0u),8u,0u,false);pc=0x4204892Au;break;
case 0x4204892Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204892Au,cpu,fp,flags); /* wait  */
 fp_instruction(0x4204892Au,Op::Wait,0u,0,0u,0u,false);pc=0x4204892Bu;break;
case 0x4204892Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204892Bu,cpu,fp,flags); /* fnstsw ax */
 fp_instruction(0x4204892Bu,Op::FnstswAx,0u,0,0u,0u,false);pc=0x4204892Du;break;
case 0x4204892Du: FC_NATIVE_FMOD_SHARED_TRACE(0x4204892Du,cpu,fp,flags); /* sahf  */
 flags.apply({CF|PF|AF|ZF|SF,part(R::Eax,8,8)&(CF|PF|AF|ZF|SF),0});pc=0x4204892Eu;break;
case 0x4204892Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204892Eu,cpu,fp,flags); /* jbe 0x42048936 */
 pc=condition("be")?0x42048936u:0x42048930u;break;
case 0x42048930u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048930u,cpu,fp,flags); /* fmul qword ptr [0x4216a600] */
 fp_instruction(0x42048930u,Op::Fmul64,0u,(0x4216A600u),8u,0u,false);pc=0x42048936u;break;
case 0x42048936u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048936u,cpu,fp,flags); /* push esi */
 cpu.push_word(g(R::Esi));pc=0x42048937u;break;
case 0x42048937u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048937u,cpu,fp,flags); /* push edi */
 cpu.push_word(g(R::Edi));pc=0x42048938u;break;
case 0x42048938u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048938u,cpu,fp,flags); /* mov ebx, dword ptr [ebp - 0x94] */
 set(R::Ebx,load((g(R::Ebp)+0xFFFFFF6Cu),4u,true));pc=0x4204893Eu;break;
case 0x4204893Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204893Eu,cpu,fp,flags); /* inc ebx */
 {const U old=g(R::Ebx),value=old+1;set(R::Ebx,value);arithmetic(old,1,value,true,32,All&~CF);}pc=0x4204893Fu;break;
case 0x4204893Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204893Fu,cpu,fp,flags); /* mov dword ptr [ebp - 0x8a], ebx */
 store((g(R::Ebp)+0xFFFFFF76u),g(R::Ebx),4u,true);pc=0x42048945u;break;
case 0x42048945u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048945u,cpu,fp,flags); /* test byte ptr [ebp - 0x2c8], 1 */
 {const U left=load((g(R::Ebp)+0xFFFFFD38u),1u,true),right=0x1u,result=left&right;logical(result,8u);}pc=0x4204894Cu;break;
case 0x4204894Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204894Cu,cpu,fp,flags); /* jne 0x42048968 */
 pc=condition("ne")?0x42048968u:0x4204894Eu;break;
case 0x4204894Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204894Eu,cpu,fp,flags); /* cld  */
 /* Following string operations have source-defined forward direction. */pc=0x4204894Fu;break;
case 0x4204894Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204894Fu,cpu,fp,flags); /* lea esi, [ebp + 8] */
 set(R::Esi,(g(R::Ebp)+0x8u));pc=0x42048952u;break;
case 0x42048952u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048952u,cpu,fp,flags); /* lea edi, [ebp - 0x86] */
 set(R::Edi,(g(R::Ebp)+0xFFFFFF7Au));pc=0x42048958u;break;
case 0x42048958u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048958u,cpu,fp,flags); /* movsd dword ptr es:[edi], dword ptr [esi] */
 string_dword();pc=0x42048959u;break;
case 0x42048959u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048959u,cpu,fp,flags); /* movsd dword ptr es:[edi], dword ptr [esi] */
 string_dword();pc=0x4204895Au;break;
case 0x4204895Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4204895Au,cpu,fp,flags); /* cmp byte ptr [ebx + 0xc], 1 */
 {const U left=load((g(R::Ebx)+0xCu),1u,false),right=0x1u,result=left-right;arithmetic(left,right,result,false,8u);}pc=0x4204895Eu;break;
case 0x4204895Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204895Eu,cpu,fp,flags); /* je 0x42048968 */
 pc=condition("e")?0x42048968u:0x42048960u;break;
case 0x42048960u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048960u,cpu,fp,flags); /* lea esi, [ebp + 0x10] */
 set(R::Esi,(g(R::Ebp)+0x10u));pc=0x42048963u;break;
case 0x42048963u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048963u,cpu,fp,flags); /* lea edi, [ebp - 0x7e] */
 set(R::Edi,(g(R::Ebp)+0xFFFFFF82u));pc=0x42048966u;break;
case 0x42048966u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048966u,cpu,fp,flags); /* movsd dword ptr es:[edi], dword ptr [esi] */
 string_dword();pc=0x42048967u;break;
case 0x42048967u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048967u,cpu,fp,flags); /* movsd dword ptr es:[edi], dword ptr [esi] */
 string_dword();pc=0x42048968u;break;
case 0x42048968u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048968u,cpu,fp,flags); /* fstp qword ptr [ebp - 0x76] */
 fp_instruction(0x42048968u,Op::Fstp64,0u,(g(R::Ebp)+0xFFFFFF8Au),0u,8u,true);pc=0x4204896Bu;break;
case 0x4204896Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204896Bu,cpu,fp,flags); /* lea eax, [ebp - 0x8e] */
 set(R::Eax,(g(R::Ebp)+0xFFFFFF72u));pc=0x42048971u;break;
case 0x42048971u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048971u,cpu,fp,flags); /* lea ebx, [ebp - 0xa4] */
 set(R::Ebx,(g(R::Ebp)+0xFFFFFF5Cu));pc=0x42048977u;break;
case 0x42048977u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048977u,cpu,fp,flags); /* push ebx */
 cpu.push_word(g(R::Ebx));pc=0x42048978u;break;
case 0x42048978u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048978u,cpu,fp,flags); /* push eax */
 cpu.push_word(g(R::Eax));pc=0x42048979u;break;
case 0x42048979u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048979u,cpu,fp,flags); /* mov ebx, dword ptr [ebp - 0x94] */
 set(R::Ebx,load((g(R::Ebp)+0xFFFFFF6Cu),4u,true));pc=0x4204897Fu;break;
case 0x4204897Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204897Fu,cpu,fp,flags); /* mov al, byte ptr [ebx + 0xe] */
 put(R::Eax,8u,0u,load((g(R::Ebx)+0xEu),1u,false));pc=0x42048982u;break;
case 0x42048982u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048982u,cpu,fp,flags); /* movsx eax, al */
 {const U value=part(R::Eax,8u,0u);set(R::Eax,(value&(1u<<7))?(value|0xFFFFFF00u):value);}pc=0x42048985u;break;
case 0x42048985u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048985u,cpu,fp,flags); /* push eax */
 cpu.push_word(g(R::Eax));pc=0x42048986u;break;
case 0x42048986u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048986u,cpu,fp,flags); /* call 0x42051423 */
 reporter();pc=0x4204898Bu;break;
case 0x4204898Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204898Bu,cpu,fp,flags); /* add esp, 0xc */
 {const U left=g(R::Esp),right=0xCu,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x4204898Eu;break;
case 0x4204898Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204898Eu,cpu,fp,flags); /* pop edi */
 set(R::Edi,cpu.pop_word());pc=0x4204898Fu;break;
case 0x4204898Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4204898Fu,cpu,fp,flags); /* pop esi */
 set(R::Esi,cpu.pop_word());pc=0x42048990u;break;
case 0x42048990u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048990u,cpu,fp,flags); /* fld qword ptr [ebp - 0x76] */
 fp_instruction(0x42048990u,Op::Fld64,0u,(g(R::Ebp)+0xFFFFFF8Au),8u,0u,true);pc=0x42048993u;break;
case 0x42048993u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048993u,cpu,fp,flags); /* jmp 0x420488a9 */
 pc=0x420488A9u;break;
case 0x420489CBu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489CBu,cpu,fp,flags); /* push ebp */
 cpu.push_word(g(R::Ebp));pc=0x420489CCu;break;
case 0x420489CCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489CCu,cpu,fp,flags); /* mov ebp, esp */
 cpu.reg(R::Ebp)=cpu.reg(R::Esp);pc=0x420489CEu;break;
case 0x420489CEu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489CEu,cpu,fp,flags); /* add esp, -0xc */
 {const U left=g(R::Esp),right=0xFFFFFFF4u,result=left+right;set(R::Esp,result);arithmetic(left,right,result,true,32u);}pc=0x420489D1u;break;
case 0x420489D1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489D1u,cpu,fp,flags); /* push ebx */
 cpu.push_word(g(R::Ebx));pc=0x420489D2u;break;
case 0x420489D2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489D2u,cpu,fp,flags); /* mov ax, word ptr [ebp + 0xe] */
 put(R::Eax,16u,0u,load((g(R::Ebp)+0xEu),2u,true));pc=0x420489D6u;break;
case 0x420489D6u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489D6u,cpu,fp,flags); /* mov bx, ax */
 put(R::Ebx,16u,0u,part(R::Eax,16u,0u));pc=0x420489D9u;break;
case 0x420489D9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489D9u,cpu,fp,flags); /* and ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left&right;put(R::Eax,16u,0u,result);logical(result,16u);}pc=0x420489DDu;break;
case 0x420489DDu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489DDu,cpu,fp,flags); /* cmp ax, 0x7ff0 */
 {const U left=part(R::Eax,16u,0u),right=0x7FF0u,result=left-right;arithmetic(left,right,result,false,16u);}pc=0x420489E1u;break;
case 0x420489E1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489E1u,cpu,fp,flags); /* jne 0x42048a01 */
 pc=condition("ne")?0x42048A01u:0x420489E3u;break;
case 0x420489E3u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489E3u,cpu,fp,flags); /* or bx, 0x7fff */
 {const U left=part(R::Ebx,16u,0u),right=0x7FFFu,result=left|right;put(R::Ebx,16u,0u,result);logical(result,16u);}pc=0x420489E8u;break;
case 0x420489E8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489E8u,cpu,fp,flags); /* mov word ptr [ebp - 2], bx */
 store((g(R::Ebp)+0xFFFFFFFEu),part(R::Ebx,16u,0u),2u,true);pc=0x420489ECu;break;
case 0x420489ECu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489ECu,cpu,fp,flags); /* mov eax, dword ptr [ebp + 0xc] */
 set(R::Eax,load((g(R::Ebp)+0xCu),4u,true));pc=0x420489EFu;break;
case 0x420489EFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489EFu,cpu,fp,flags); /* mov ebx, dword ptr [ebp + 8] */
 set(R::Ebx,load((g(R::Ebp)+0x8u),4u,true));pc=0x420489F2u;break;
case 0x420489F2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489F2u,cpu,fp,flags); /* shld eax, ebx, 0xb */
 {const U a=g(R::Eax),b=g(R::Ebx),result=(a<<11)|(b>>21);set(R::Eax,result);flags.apply({All&~(AF|OF),((a>>21)&1u)|(result==0?ZF:0)|((result&0x80000000u)?SF:0)|((std::popcount(result&255)%2==0)?PF:0),AF|OF});}pc=0x420489F6u;break;
case 0x420489F6u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489F6u,cpu,fp,flags); /* mov dword ptr [ebp - 6], eax */
 store((g(R::Ebp)+0xFFFFFFFAu),g(R::Eax),4u,true);pc=0x420489F9u;break;
case 0x420489F9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420489F9u,cpu,fp,flags); /* mov dword ptr [ebp - 0xa], ebx */
 store((g(R::Ebp)+0xFFFFFFF6u),g(R::Ebx),4u,true);pc=0x420489FCu;break;
case 0x420489FCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489FCu,cpu,fp,flags); /* fld xword ptr [ebp - 0xa] */
 fp_instruction(0x420489FCu,Op::Fld80,0u,(g(R::Ebp)+0xFFFFFFF6u),10u,0u,true);pc=0x420489FFu;break;
case 0x420489FFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420489FFu,cpu,fp,flags); /* jmp 0x42048a04 */
 pc=0x42048A04u;break;
case 0x42048A01u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048A01u,cpu,fp,flags); /* fld qword ptr [ebp + 8] */
 fp_instruction(0x42048A01u,Op::Fld64,0u,(g(R::Ebp)+0x8u),8u,0u,true);pc=0x42048A04u;break;
case 0x42048A04u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048A04u,cpu,fp,flags); /* pop ebx */
 set(R::Ebx,cpu.pop_word());pc=0x42048A05u;break;
case 0x42048A05u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048A05u,cpu,fp,flags); /* leave  */
 cpu.reg(R::Esp)=cpu.reg(R::Ebp);set(R::Ebp,cpu.pop_word());pc=0x42048A06u;break;
case 0x42048A06u: FC_NATIVE_FMOD_SHARED_TRACE(0x42048A06u,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x420498D0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D0u,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x420498D0u,Op::FxchSt,1u,0,0u,0u,false);pc=0x420498D2u;break;
case 0x420498D2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D2u,cpu,fp,flags); /* fprem  */
 fp_instruction(0x420498D2u,Op::Fprem,0u,0,0u,0u,false);pc=0x420498D4u;break;
case 0x420498D4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D4u,cpu,fp,flags); /* wait  */
 fp_instruction(0x420498D4u,Op::Wait,0u,0,0u,0u,false);pc=0x420498D5u;break;
case 0x420498D5u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D5u,cpu,fp,flags); /* fnstsw ax */
 fp_instruction(0x420498D5u,Op::FnstswAx,0u,0,0u,0u,false);pc=0x420498D7u;break;
case 0x420498D7u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D7u,cpu,fp,flags); /* wait  */
 fp_instruction(0x420498D7u,Op::Wait,0u,0,0u,0u,false);pc=0x420498D8u;break;
case 0x420498D8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D8u,cpu,fp,flags); /* sahf  */
 flags.apply({CF|PF|AF|ZF|SF,part(R::Eax,8,8)&(CF|PF|AF|ZF|SF),0});pc=0x420498D9u;break;
case 0x420498D9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420498D9u,cpu,fp,flags); /* jp 0x420498d2 */
 pc=condition("p")?0x420498D2u:0x420498DBu;break;
case 0x420498DBu: FC_NATIVE_FMOD_SHARED_TRACE(0x420498DBu,cpu,fp,flags); /* fstp st(1) */
 fp_instruction(0x420498DBu,Op::FstpSt,1u,0,0u,0u,false);pc=0x420498DDu;break;
case 0x420498DDu: FC_NATIVE_FMOD_SHARED_TRACE(0x420498DDu,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x42050725u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050725u,cpu,fp,flags); /* cmp byte ptr [edx + 0xe], 5 */
 {const U left=load((g(R::Edx)+0xEu),1u,false),right=0x5u,result=left-right;arithmetic(left,right,result,false,8u);}pc=0x42050729u;break;
case 0x42050729u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050729u,cpu,fp,flags); /* jne 0x4205073c */
 pc=condition("ne")?0x4205073Cu:0x4205072Bu;break;
case 0x4205072Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205072Bu,cpu,fp,flags); /* mov bx, word ptr [ebp - 0xa4] */
 put(R::Ebx,16u,0u,load((g(R::Ebp)+0xFFFFFF5Cu),2u,true));pc=0x42050732u;break;
case 0x42050732u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050732u,cpu,fp,flags); /* or bh, 2 */
 {const U left=part(R::Ebx,8u,8u),right=0x2u,result=left|right;put(R::Ebx,8u,8u,result);logical(result,8u);}pc=0x42050735u;break;
case 0x42050735u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050735u,cpu,fp,flags); /* and bh, 0xfe */
 {const U left=part(R::Ebx,8u,8u),right=0xFEu,result=left&right;put(R::Ebx,8u,8u,result);logical(result,8u);}pc=0x42050738u;break;
case 0x42050738u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050738u,cpu,fp,flags); /* mov bl, 0x3f */
 put(R::Ebx,8u,0u,0x3Fu);pc=0x4205073Au;break;
case 0x4205073Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4205073Au,cpu,fp,flags); /* jmp 0x42050740 */
 pc=0x42050740u;break;
case 0x4205073Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205073Cu,cpu,fp,flags); /* mov bx, 0x133f */
 put(R::Ebx,16u,0u,0x133Fu);pc=0x42050740u;break;
case 0x42050740u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050740u,cpu,fp,flags); /* mov word ptr [ebp - 0xa2], bx */
 store((g(R::Ebp)+0xFFFFFF5Eu),part(R::Ebx,16u,0u),2u,true);pc=0x42050747u;break;
case 0x42050747u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050747u,cpu,fp,flags); /* fldcw word ptr [ebp - 0xa2] */
 fp_instruction(0x42050747u,Op::Fldcw,0u,(g(R::Ebp)+0xFFFFFF5Eu),2u,0u,true);pc=0x4205074Du;break;
case 0x4205074Du: FC_NATIVE_FMOD_SHARED_TRACE(0x4205074Du,cpu,fp,flags); /* mov ebx, 0x4216bfae */
 set(R::Ebx,0x4216BFAEu);pc=0x42050752u;break;
case 0x42050752u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050752u,cpu,fp,flags); /* fxam  */
 fp_instruction(0x42050752u,Op::Fxam,0u,0,0u,0u,false);pc=0x42050754u;break;
case 0x42050754u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050754u,cpu,fp,flags); /* mov dword ptr [ebp - 0x94], edx */
 store((g(R::Ebp)+0xFFFFFF6Cu),g(R::Edx),4u,true);pc=0x4205075Au;break;
case 0x4205075Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4205075Au,cpu,fp,flags); /* wait  */
 fp_instruction(0x4205075Au,Op::Wait,0u,0,0u,0u,false);pc=0x4205075Bu;break;
case 0x4205075Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205075Bu,cpu,fp,flags); /* fnstsw word ptr [ebp - 0xa0] */
 fp_instruction(0x4205075Bu,Op::FnstswMemory16,0u,(g(R::Ebp)+0xFFFFFF60u),0u,2u,true);pc=0x42050761u;break;
case 0x42050761u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050761u,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 0 */
 store((g(R::Ebp)+0xFFFFFF70u),0x0u,1u,true);pc=0x42050768u;break;
case 0x42050768u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050768u,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x42050768u,Op::FxchSt,1u,0,0u,0u,false);pc=0x4205076Au;break;
case 0x4205076Au: FC_NATIVE_FMOD_SHARED_TRACE(0x4205076Au,cpu,fp,flags); /* mov cl, byte ptr [ebp - 0x9f] */
 put(R::Ecx,8u,0u,load((g(R::Ebp)+0xFFFFFF61u),1u,true));pc=0x42050770u;break;
case 0x42050770u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050770u,cpu,fp,flags); /* fxam  */
 fp_instruction(0x42050770u,Op::Fxam,0u,0,0u,0u,false);pc=0x42050772u;break;
case 0x42050772u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050772u,cpu,fp,flags); /* wait  */
 fp_instruction(0x42050772u,Op::Wait,0u,0,0u,0u,false);pc=0x42050773u;break;
case 0x42050773u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050773u,cpu,fp,flags); /* fnstsw word ptr [ebp - 0xa0] */
 fp_instruction(0x42050773u,Op::FnstswMemory16,0u,(g(R::Ebp)+0xFFFFFF60u),0u,2u,true);pc=0x42050779u;break;
case 0x42050779u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050779u,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x42050779u,Op::FxchSt,1u,0,0u,0u,false);pc=0x4205077Bu;break;
case 0x4205077Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205077Bu,cpu,fp,flags); /* mov ch, byte ptr [ebp - 0x9f] */
 put(R::Ecx,8u,8u,load((g(R::Ebp)+0xFFFFFF61u),1u,true));pc=0x42050781u;break;
case 0x42050781u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050781u,cpu,fp,flags); /* shl ch, 1 */
 shift(R::Ecx,8u,8u,1u,true,false);pc=0x42050783u;break;
case 0x42050783u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050783u,cpu,fp,flags); /* sar ch, 1 */
 shift(R::Ecx,8u,8u,1u,false,true);pc=0x42050785u;break;
case 0x42050785u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050785u,cpu,fp,flags); /* rol ch, 1 */
 rotate_left(R::Ecx,8u,8u,1u);pc=0x42050787u;break;
case 0x42050787u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050787u,cpu,fp,flags); /* mov al, ch */
 put(R::Eax,8u,0u,part(R::Ecx,8u,8u));pc=0x42050789u;break;
case 0x42050789u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050789u,cpu,fp,flags); /* and al, 0xf */
 {const U left=part(R::Eax,8u,0u),right=0xFu,result=left&right;put(R::Eax,8u,0u,result);logical(result,8u);}pc=0x4205078Bu;break;
case 0x4205078Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205078Bu,cpu,fp,flags); /* xlatb  */
 put(R::Eax,8,0,load(g(R::Ebx)+part(R::Eax,8,0),1,false));pc=0x4205078Cu;break;
case 0x4205078Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205078Cu,cpu,fp,flags); /* mov ah, al */
 put(R::Eax,8u,8u,part(R::Eax,8u,0u));pc=0x4205078Eu;break;
case 0x4205078Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205078Eu,cpu,fp,flags); /* shl cl, 1 */
 shift(R::Ecx,8u,0u,1u,true,false);pc=0x42050790u;break;
case 0x42050790u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050790u,cpu,fp,flags); /* sar cl, 1 */
 shift(R::Ecx,8u,0u,1u,false,true);pc=0x42050792u;break;
case 0x42050792u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050792u,cpu,fp,flags); /* rol cl, 1 */
 rotate_left(R::Ecx,8u,0u,1u);pc=0x42050794u;break;
case 0x42050794u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050794u,cpu,fp,flags); /* mov al, cl */
 put(R::Eax,8u,0u,part(R::Ecx,8u,0u));pc=0x42050796u;break;
case 0x42050796u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050796u,cpu,fp,flags); /* and al, 0xf */
 {const U left=part(R::Eax,8u,0u),right=0xFu,result=left&right;put(R::Eax,8u,0u,result);logical(result,8u);}pc=0x42050798u;break;
case 0x42050798u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050798u,cpu,fp,flags); /* xlatb  */
 put(R::Eax,8,0,load(g(R::Ebx)+part(R::Eax,8,0),1,false));pc=0x42050799u;break;
case 0x42050799u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050799u,cpu,fp,flags); /* shl ah, 1 */
 shift(R::Eax,8u,8u,1u,true,false);pc=0x4205079Bu;break;
case 0x4205079Bu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205079Bu,cpu,fp,flags); /* shl ah, 1 */
 shift(R::Eax,8u,8u,1u,true,false);pc=0x4205079Du;break;
case 0x4205079Du: FC_NATIVE_FMOD_SHARED_TRACE(0x4205079Du,cpu,fp,flags); /* or al, ah */
 {const U left=part(R::Eax,8u,0u),right=part(R::Eax,8u,8u),result=left|right;put(R::Eax,8u,0u,result);logical(result,8u);}pc=0x4205079Fu;break;
case 0x4205079Fu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205079Fu,cpu,fp,flags); /* movsx eax, al */
 {const U value=part(R::Eax,8u,0u);set(R::Eax,(value&(1u<<7))?(value|0xFFFFFF00u):value);}pc=0x420507A2u;break;
case 0x420507A2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507A2u,cpu,fp,flags); /* and ecx, 0x404 */
 {const U left=cpu.reg(R::Ecx).read_masked(0x404u),right=0x404u,result=left&right;set(R::Ecx,result);logical(result,32u);}pc=0x420507A8u;break;
case 0x420507A8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507A8u,cpu,fp,flags); /* mov ebx, edx */
 cpu.reg(R::Ebx)=cpu.reg(R::Edx);pc=0x420507AAu;break;
case 0x420507AAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507AAu,cpu,fp,flags); /* add ebx, eax */
 {const U left=g(R::Ebx),right=g(R::Eax),result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32u);}pc=0x420507ACu;break;
case 0x420507ACu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507ACu,cpu,fp,flags); /* add ebx, 0x10 */
 {const U left=g(R::Ebx),right=0x10u,result=left+right;set(R::Ebx,result);arithmetic(left,right,result,true,32u);}pc=0x420507AFu;break;
case 0x420507AFu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507AFu,cpu,fp,flags); /* push eax */
 cpu.push_word(g(R::Eax));pc=0x420507B0u;break;
case 0x420507B0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507B0u,cpu,fp,flags); /* push edx */
 cpu.push_word(g(R::Edx));pc=0x420507B1u;break;
case 0x420507B1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507B1u,cpu,fp,flags); /* push ecx */
 cpu.push_word(g(R::Ecx));pc=0x420507B2u;break;
case 0x420507B2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507B2u,cpu,fp,flags); /* mov ecx, dword ptr [ebx] */
 set(R::Ecx,load((g(R::Ebx)),4u,false));pc=0x420507B4u;break;
case 0x420507B4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507B4u,cpu,fp,flags); /* call dword ptr [0x42529000] */
 checker();pc=0x420507BAu;break;
case 0x420507BAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507BAu,cpu,fp,flags); /* pop ecx */
 set(R::Ecx,cpu.pop_word());pc=0x420507BBu;break;
case 0x420507BBu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507BBu,cpu,fp,flags); /* pop edx */
 set(R::Edx,cpu.pop_word());pc=0x420507BCu;break;
case 0x420507BCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507BCu,cpu,fp,flags); /* pop eax */
 set(R::Eax,cpu.pop_word());pc=0x420507BDu;break;
case 0x420507BDu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507BDu,cpu,fp,flags); /* jmp dword ptr [ebx] */
 {const U target=load(g(R::Ebx),4,false);switch(target){case 0x420498D0:case 0x420507D0:case 0x420507F0:case 0x42050840:case 0x42050850:case 0x42050880:case 0x420508C0:pc=target;break;default:fmod_unsupported("fmod current tail target is outside recovered handlers");}break;}
case 0x420507D0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507D0u,cpu,fp,flags); /* fstp st(0) */
 fp_instruction(0x420507D0u,Op::FstpSt,0u,0,0u,0u,false);pc=0x420507D2u;break;
case 0x420507D2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507D2u,cpu,fp,flags); /* lea esp, [esp] */
 set(R::Esp,(g(R::Esp)));pc=0x420507D9u;break;
case 0x420507D9u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507D9u,cpu,fp,flags); /* lea esp, [esp] */
 set(R::Esp,(g(R::Esp)));pc=0x420507E0u;break;
case 0x420507E0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507E0u,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x420507F0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507F0u,cpu,fp,flags); /* fstp st(0) */
 fp_instruction(0x420507F0u,Op::FstpSt,0u,0,0u,0u,false);pc=0x420507F2u;break;
case 0x420507F2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507F2u,cpu,fp,flags); /* fstp st(0) */
 fp_instruction(0x420507F2u,Op::FstpSt,0u,0,0u,0u,false);pc=0x420507F4u;break;
case 0x420507F4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507F4u,cpu,fp,flags); /* fldz  */
 fp_instruction(0x420507F4u,Op::Fldz,0u,0,0u,0u,false);pc=0x420507F6u;break;
case 0x420507F6u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507F6u,cpu,fp,flags); /* test ch, ch */
 {const U left=part(R::Ecx,8u,8u),right=part(R::Ecx,8u,8u),result=left&right;logical(result,8u);}pc=0x420507F8u;break;
case 0x420507F8u: FC_NATIVE_FMOD_SHARED_TRACE(0x420507F8u,cpu,fp,flags); /* je 0x420507fc */
 pc=condition("e")?0x420507FCu:0x420507FAu;break;
case 0x420507FAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507FAu,cpu,fp,flags); /* fchs  */
 fp_instruction(0x420507FAu,Op::Fchs,0u,0,0u,0u,false);pc=0x420507FCu;break;
case 0x420507FCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420507FCu,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x42050840u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050840u,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x42050840u,Op::FxchSt,1u,0,0u,0u,false);pc=0x42050842u;break;
case 0x42050842u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050842u,cpu,fp,flags); /* lea esp, [esp] */
 set(R::Esp,(g(R::Esp)));pc=0x42050849u;break;
case 0x42050849u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050849u,cpu,fp,flags); /* lea esp, [esp] */
 set(R::Esp,(g(R::Esp)));pc=0x42050850u;break;
case 0x42050850u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050850u,cpu,fp,flags); /* fstp xword ptr [ebp - 0x9e] */
 fp_instruction(0x42050850u,Op::Fstp80,0u,(g(R::Ebp)+0xFFFFFF62u),0u,10u,true);pc=0x42050856u;break;
case 0x42050856u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050856u,cpu,fp,flags); /* fld xword ptr [ebp - 0x9e] */
 fp_instruction(0x42050856u,Op::Fld80,0u,(g(R::Ebp)+0xFFFFFF62u),10u,0u,true);pc=0x4205085Cu;break;
case 0x4205085Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205085Cu,cpu,fp,flags); /* test byte ptr [ebp - 0x97], 0x40 */
 {const U left=load((g(R::Ebp)+0xFFFFFF69u),1u,true),right=0x40u,result=left&right;logical(result,8u);}pc=0x42050863u;break;
case 0x42050863u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050863u,cpu,fp,flags); /* je 0x4205086e */
 pc=condition("e")?0x4205086Eu:0x42050865u;break;
case 0x42050865u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050865u,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 0 */
 store((g(R::Ebp)+0xFFFFFF70u),0x0u,1u,true);pc=0x4205086Cu;break;
case 0x4205086Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205086Cu,cpu,fp,flags); /* jmp 0x42050875 */
 pc=0x42050875u;break;
case 0x4205086Eu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205086Eu,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 0 */
 store((g(R::Ebp)+0xFFFFFF70u),0x0u,1u,true);pc=0x42050875u;break;
case 0x42050875u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050875u,cpu,fp,flags); /* faddp st(1) */
 fp_instruction(0x42050875u,Op::FaddpSt,1u,0,0u,0u,false);pc=0x42050877u;break;
case 0x42050877u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050877u,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x42050880u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050880u,cpu,fp,flags); /* fstp xword ptr [ebp - 0x9e] */
 fp_instruction(0x42050880u,Op::Fstp80,0u,(g(R::Ebp)+0xFFFFFF62u),0u,10u,true);pc=0x42050886u;break;
case 0x42050886u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050886u,cpu,fp,flags); /* fld xword ptr [ebp - 0x9e] */
 fp_instruction(0x42050886u,Op::Fld80,0u,(g(R::Ebp)+0xFFFFFF62u),10u,0u,true);pc=0x4205088Cu;break;
case 0x4205088Cu: FC_NATIVE_FMOD_SHARED_TRACE(0x4205088Cu,cpu,fp,flags); /* test byte ptr [ebp - 0x97], 0x40 */
 {const U left=load((g(R::Ebp)+0xFFFFFF69u),1u,true),right=0x40u,result=left&right;logical(result,8u);}pc=0x42050893u;break;
case 0x42050893u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050893u,cpu,fp,flags); /* je 0x420508b5 */
 pc=condition("e")?0x420508B5u:0x42050895u;break;
case 0x42050895u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050895u,cpu,fp,flags); /* fxch st(1) */
 fp_instruction(0x42050895u,Op::FxchSt,1u,0,0u,0u,false);pc=0x42050897u;break;
case 0x42050897u: FC_NATIVE_FMOD_SHARED_TRACE(0x42050897u,cpu,fp,flags); /* fstp xword ptr [ebp - 0x9e] */
 fp_instruction(0x42050897u,Op::Fstp80,0u,(g(R::Ebp)+0xFFFFFF62u),0u,10u,true);pc=0x4205089Du;break;
case 0x4205089Du: FC_NATIVE_FMOD_SHARED_TRACE(0x4205089Du,cpu,fp,flags); /* fld xword ptr [ebp - 0x9e] */
 fp_instruction(0x4205089Du,Op::Fld80,0u,(g(R::Ebp)+0xFFFFFF62u),10u,0u,true);pc=0x420508A3u;break;
case 0x420508A3u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508A3u,cpu,fp,flags); /* test byte ptr [ebp - 0x97], 0x40 */
 {const U left=load((g(R::Ebp)+0xFFFFFF69u),1u,true),right=0x40u,result=left&right;logical(result,8u);}pc=0x420508AAu;break;
case 0x420508AAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508AAu,cpu,fp,flags); /* je 0x420508b5 */
 pc=condition("e")?0x420508B5u:0x420508ACu;break;
case 0x420508ACu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508ACu,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 0 */
 store((g(R::Ebp)+0xFFFFFF70u),0x0u,1u,true);pc=0x420508B3u;break;
case 0x420508B3u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508B3u,cpu,fp,flags); /* jmp 0x420508bc */
 pc=0x420508BCu;break;
case 0x420508B5u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508B5u,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 1 */
 store((g(R::Ebp)+0xFFFFFF70u),0x1u,1u,true);pc=0x420508BCu;break;
case 0x420508BCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508BCu,cpu,fp,flags); /* faddp st(1) */
 fp_instruction(0x420508BCu,Op::FaddpSt,1u,0,0u,0u,false);pc=0x420508BEu;break;
case 0x420508BEu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508BEu,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
case 0x420508C0u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508C0u,cpu,fp,flags); /* fstp st(0) */
 fp_instruction(0x420508C0u,Op::FstpSt,0u,0,0u,0u,false);pc=0x420508C2u;break;
case 0x420508C2u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508C2u,cpu,fp,flags); /* fstp st(0) */
 fp_instruction(0x420508C2u,Op::FstpSt,0u,0,0u,0u,false);pc=0x420508C4u;break;
case 0x420508C4u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508C4u,cpu,fp,flags); /* fld xword ptr [0x4216bf80] */
 fp_instruction(0x420508C4u,Op::Fld80,0u,(0x4216BF80u),10u,0u,false);pc=0x420508CAu;break;
case 0x420508CAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508CAu,cpu,fp,flags); /* cmp byte ptr [ebp - 0x90], 0 */
 {const U left=load((g(R::Ebp)+0xFFFFFF70u),1u,true),right=0x0u,result=left-right;arithmetic(left,right,result,false,8u);}pc=0x420508D1u;break;
case 0x420508D1u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508D1u,cpu,fp,flags); /* jg 0x420508da */
 pc=condition("g")?0x420508DAu:0x420508D3u;break;
case 0x420508D3u: FC_NATIVE_FMOD_SHARED_TRACE(0x420508D3u,cpu,fp,flags); /* mov byte ptr [ebp - 0x90], 1 */
 store((g(R::Ebp)+0xFFFFFF70u),0x1u,1u,true);pc=0x420508DAu;break;
case 0x420508DAu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508DAu,cpu,fp,flags); /* or cl, cl */
 {const U left=part(R::Ecx,8u,0u),right=part(R::Ecx,8u,0u),result=left|right;put(R::Ecx,8u,0u,result);logical(result,8u);}pc=0x420508DCu;break;
case 0x420508DCu: FC_NATIVE_FMOD_SHARED_TRACE(0x420508DCu,cpu,fp,flags); /* ret  */
 if(returned(pc))return;break;
default:fmod_unsupported("fmod source leaves recovered graph");
 }}}
};
}
void evaluate_native_fmod_42031040_with_abi_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,NativeFmodSharedNativeComponents& c){FmodSource(call,cpu,fp,flags,c).run();}
}
