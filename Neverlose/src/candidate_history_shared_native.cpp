#include "fc/candidate_history_shared_native.hpp"
#include "fc/candidate_entry_test_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_HISTORY_SHARED_NATIVE_TRACE
#define FC_HISTORY_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using F=CandidateNativeFpField;using O=CandidateNativeFpOpcode;using B=CandidateNativeFpBytes;
class HistorySource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateHistorySharedNativeComponents& c;
    CandidateHistorySourceNativeComponents* source_children;
    CandidateHistoryConnectedNativeComponents* connected_children;
    NativeFmodSharedNativeComponents* fmod_source;
    U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
    B capture(U a,U count,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,count):cpu.storage().read_bytes(a,count);if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("History short current operand");B out{};out.size=std::uint8_t(count);for(U n=0;n<count;++n)out.bytes[n]=b[n];return out;}
    U load(U a,U count=4,bool stack=false){const auto b=capture(a,count,stack);U value=0;for(U n=0;n<count;++n)value|=U(b.bytes[n])<<(n*8);return value;}
    void put(U a,U value,U count=4,bool stack=false){std::array<std::uint8_t,4>b{};for(U n=0;n<count;++n)b[n]=std::uint8_t(value>>(n*8));if(stack)cpu.write_stack_bytes(a,{b.data(),count});else cpu.storage().write_bytes(a,{b.data(),count});}
    void arithmetic(U a,U b,U out,bool addition,U width=32,U written=0x8D5){const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;a&=mask;b&=mask;out&=mask;
        const bool cf=addition?W(a)+b>mask:a<b,of=addition?((~(a^b)&(a^out)&sign)!=0):(((a^b)&(a^out)&sign)!=0);
        const U bits=(cf?1u:0u)|(of?0x800u:0u)|(out==0?0x40u:0u)|((out&sign)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u);flags.apply({written,bits&written,0});}
    void compare(U a,U b,U width=32){arithmetic(a,b,a-b,false,width);}
    void logical(U out,U width=32){out&=width==8?0xFFu:0xFFFFFFFFu;const U sign=width==8?0x80u:0x80000000u;flags.apply({0x8C5,(out==0?0x40u:0u)|((out&sign)?0x80u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0x10});}
    void add(R r,U b){const U a=g(r),out=a+b;set(r,out);arithmetic(a,b,out,true);}
    void sub(R r,U b){const U a=g(r),out=a-b;set(r,out);arithmetic(a,b,out,false);}
    void add_memory(R r,U address){const U a=g(r),b=load(address),out=a+b;set(r,out);arithmetic(a,b,out,true);}
    void decrement(R r){const U a=g(r),out=a-1;set(r,out);arithmetic(a,1,out,false,32,0x8D4);}
    void logic_register(R r,U b,bool use_xor=false){const U out=use_xor?g(r)^b:g(r)&b;set(r,out);logical(out);}
    void and_byte(R r,U b){const U out=cpu.reg(r).read_masked(0xFF)&b;cpu.reg(r).write_masked(0xFF,out);logical(out,8);}
    void shl4(R r){const U a=g(r),out=a<<4;set(r,out);flags.apply({0xC5,((a>>28)&1u)|(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0x810});}
    bool equal(){return flags.read(0x40)!=0;}bool sign(){return flags.read(0x80)!=0;}bool less(){const U f=flags.read(0x880);return bool(f&0x80)!=bool(f&0x800);}
    bool less_equal(){const U f=flags.read(0x8C0);return (f&0x40)||bool(f&0x80)!=bool(f&0x800);}bool greater(){return !less_equal();}bool above(){return flags.read(0x41)==0;}
    static void aligned(U a){if(a&15u)throw UnsupportedCandidateNativeAbiPath("History aligned vector operand is not16-byte aligned");}
    static CandidateNativeFpFieldKey xkey(U n){return {F::XmmRegister,std::uint8_t(n)};}
    B xmm(U n,U count=16,U offset=0){return fp.read_field(xkey(n),offset,count);}
    void write_xmm(U n,const B& b){fp.write_field(xkey(n),0,{b.bytes.data(),b.size});}
    void mov_memory(U n,U a,U count,bool stack=false,bool require_alignment=false){if(require_alignment)aligned(a);const auto b=capture(a,count,stack);std::array<std::uint8_t,16> out{};for(U k=0;k<count;++k)out[k]=b.bytes[k];fp.write_field(xkey(n),0,out);}
    void store_xmm(U a,U n,U count,bool stack=false,bool require_alignment=false){if(require_alignment)aligned(a);const auto b=xmm(n,count);if(stack)cpu.write_stack_bytes(a,{b.bytes.data(),count});else cpu.storage().write_bytes(a,{b.bytes.data(),count});}
    void zero(U n){std::array<std::uint8_t,16>b{};fp.write_field(xkey(n),0,b);}
    void mov_integer(U n,U value){std::array<std::uint8_t,16>b{};for(U k=0;k<4;++k)b[k]=std::uint8_t(value>>(8*k));fp.write_field(xkey(n),0,b);}
    U integer_xmm(U n){const auto b=xmm(n,4);U value=0;for(U k=0;k<4;++k)value|=U(b.bytes[k])<<(8*k);return value;}
    void unpack(U to,U from,U width){const auto a=xmm(to,8),b=xmm(from,8);B out{};out.size=16;for(U n=0;n<8/width;++n)for(U k=0;k<width;++k){out.bytes[(n*2)*width+k]=a.bytes[n*width+k];out.bytes[(n*2+1)*width+k]=b.bytes[n*width+k];}write_xmm(to,out);}
    void packed_add(U to,U from){const auto a=xmm(to),b=xmm(from);B out{};out.size=16;for(U lane=0;lane<4;++lane){U left=0,right=0;for(U k=0;k<4;++k){left|=U(a.bytes[lane*4+k])<<(k*8);right|=U(b.bytes[lane*4+k])<<(k*8);}const U value=left+right;for(U k=0;k<4;++k)out.bytes[lane*4+k]=std::uint8_t(value>>(k*8));}write_xmm(to,out);}
    void shuffle(U to,U from,U immediate,bool dwords){B out{};out.size=16;for(U lane=0;lane<4;++lane){const U selected=(immediate>>(lane*2))&3;const auto b=xmm(dwords?from:lane<2?to:from,4,selected*4);for(U k=0;k<4;++k)out.bytes[lane*4+k]=b.bytes[k];}write_xmm(to,out);}
    void xor_memory(U to,U a,bool stack){aligned(a);const auto b=capture(a,16,stack),v=xmm(to);B out{};out.size=16;for(U n=0;n<16;++n)out.bytes[n]=std::uint8_t(v.bytes[n]^b.bytes[n]);write_xmm(to,out);}
    void unpack_pd_memory(U to,U a){aligned(a);const auto b=capture(a,16),v=xmm(to,8);B out{};out.size=16;for(U n=0;n<8;++n){out.bytes[n]=v.bytes[n];out.bytes[n+8]=b.bytes[n];}write_xmm(to,out);}
    void numeric(U site,O opcode,U value=0){CandidateNativeFpInstruction r{};r.opcode=opcode;r.origin.evidence_instruction=site;
        r.operand_kind=opcode==O::Cvtsi2ss?CandidateNativeFpOperandKind::CapturedSigned32:CandidateNativeFpOperandKind::CapturedMemory;
        if(opcode==O::Cvtsi2ss){r.captured_operand.size=4;for(U k=0;k<4;++k)r.captured_operand.bytes[k]=std::uint8_t(value>>(k*8));}else{r.origin.memory_token=value;r.captured_operand=capture(value,4,true);}
        auto p=fp.prepare_instruction(r,c.numeric,flags);const auto completion=p.completion();fp.commit_instruction(p,flags);if(completion==CandidateNativeFpCompletion::ExceptionDelivered)throw UnsupportedCandidateNativeAbiPath("History FP exception delivered; OS continuation unavailable");}
    enum class Algorithm{Suppression,EntryTest,Entity,Player,Index,Time,Construct,Context,Formatter,Copy,Process,Header,Footer,Atexit,Property};
    void invoke(U site,Algorithm operation,U table=0,U target=0,U size=5){const auto call=cpu.begin_call(site,size);
        if(operation==Algorithm::Suppression){candidate_history_suppressed_with_abi_ordinary(call,cpu,fp,flags,c.suppression);return;}
        if(operation==Algorithm::Property){lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);return;}
        if(operation==Algorithm::Context){candidate_context_with_abi_ordinary(call,cpu,flags);return;}
        if(operation==Algorithm::EntryTest&&connected_children){if(fmod_source)candidate_entry_test_with_abi_baseline_ordinary(call,cpu,fp,flags,connected_children->entry_test,*fmod_source);else candidate_entry_test_with_abi_baseline_ordinary(call,cpu,fp,flags,connected_children->entry_test);return;}
        if(operation==Algorithm::EntryTest&&source_children){candidate_entry_test_with_abi_baseline_ordinary(call,cpu,fp,flags,source_children->entry_test);return;}
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& before=joint.context().entry_fp;
        switch(operation){case Algorithm::EntryTest:c.effects.entry_test_413ffe80(entry,before);break;case Algorithm::Entity:c.effects.entity_list_virtual0c_from_target(entry,before,table,target);break;
        case Algorithm::Player:c.effects.actor_virtual278_from_target(entry,before,table,target);break;case Algorithm::Index:c.effects.actor_index_virtual28_from_target(entry,before,table,target);break;
        case Algorithm::Time:c.effects.time_414f2d80(entry,before);break;case Algorithm::Construct:c.effects.construct_state_41b65ac0(entry,before);break;case Algorithm::Formatter:c.effects.formatter_41bc0660(entry,before);break;
        case Algorithm::Copy:c.effects.copy_4200c9a0(entry,before);break;case Algorithm::Process:c.effects.process_matrices_41b6d170(entry,before);break;
        case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,before);break;case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
        case Algorithm::Suppression:case Algorithm::Context:case Algorithm::Property:break;}joint.complete();}
public:
    HistorySource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistorySharedNativeComponents& c,CandidateHistorySourceNativeComponents* children=nullptr,CandidateHistoryConnectedNativeComponents* connected=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr):parent(p),cpu(cpu),fp(fp),flags(flags),c(c),source_children(children),connected_children(connected),fmod_source(fmod){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("History entry ESP differs from issued CALL");}
    void run(){
#define ROW(va) FC_HISTORY_SHARED_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x413F3AC0u);cpu.push_word(g(R::Ebp));
        ROW(0x413F3AC1u);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x413F3AC3u);cpu.push_word(g(R::Ebx));
        ROW(0x413F3AC4u);cpu.push_word(g(R::Edi));
        ROW(0x413F3AC5u);cpu.push_word(g(R::Esi));
        ROW(0x413F3AC6u);logic_register(R::Esp,0xfffffff0);
        ROW(0x413F3AC9u);sub(R::Esp,0x110);
        ROW(0x413F3ACFu);cpu.reg(R::Esi)=cpu.reg(R::Esp);
        ROW(0x413F3AD1u);put(g(R::Esi) + 0xf8,g(R::Ebp),4,true);
        ROW(0x413F3AD7u);cpu.reg(R::Edi)=cpu.reg(R::Ecx);
        ROW(0x413F3AD9u);put(g(R::Esi) + 0xfc,g(R::Esp),4,true);
        ROW(0x413F3ADFu);put(g(R::Esi) + 0x108,0xffffffff,4,true);
        ROW(0x413F3AE9u);set(R::Eax,g(R::Esi) + 0x100);
        ROW(0x413F3AEFu);put(g(R::Esi) + 0x104,0x413f9dc0,4,true);
        ROW(0x413F3AF9u);set(R::Ecx,cpu.exception_chain_head());
        ROW(0x413F3B00u);put(g(R::Esi) + 0x100,g(R::Ecx),4,true);
        ROW(0x413F3B06u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x413F3B0Cu);invoke(0x413F3B0C,Algorithm::Suppression);
        ROW(0x413F3B11u);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=cpu.reg(R::Eax).read_masked(0xFF);logical(left&right,8);}
        ROW(0x413F3B13u);if(!equal())goto L413F3B21;
        ROW(0x413F3B15u);{const U left=load(g(R::Edi) + 0xb4,4,false),right=0x7fffffff;compare(left,right,32);}
        ROW(0x413F3B1Fu);if(!equal())goto L413F3B37;
    L413F3B21:
        ROW(0x413F3B21u);set(R::Eax,load(g(R::Esi) + 0x100,4,true));
        ROW(0x413F3B27u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x413F3B2Du);set(R::Esp,g(R::Ebp) - 0xc);
        ROW(0x413F3B30u);set(R::Esi,cpu.pop_word());
        ROW(0x413F3B31u);set(R::Edi,cpu.pop_word());
        ROW(0x413F3B32u);set(R::Ebx,cpu.pop_word());
        ROW(0x413F3B33u);set(R::Ebp,cpu.pop_word());
        ROW(0x413F3B34u);cpu.return_from_closed(parent.return_eip,8);return;
    L413F3B37:
        ROW(0x413F3B37u);put(g(R::Esi) + 0xf4,0,1,true);
        ROW(0x413F3B3Eu);sub(R::Esp,8);
        ROW(0x413F3B41u);mov_memory(0,g(R::Esi) + 0xf0,8,true,false);
        ROW(0x413F3B49u);store_xmm(g(R::Esp),0,8,true,false);
        ROW(0x413F3B4Eu);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F3B50u);invoke(0x413F3B50,Algorithm::EntryTest);
        ROW(0x413F3B55u);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=cpu.reg(R::Eax).read_masked(0xFF);logical(left&right,8);}
        ROW(0x413F3B57u);if(!equal())goto L413F3B21;
        ROW(0x413F3B59u);{const U left=load(g(R::Edi) + 0xb4,4,false),right=0xFFFFFFFFu;compare(left,right,32);}
        ROW(0x413F3B60u);if(!equal())goto L413F3B21;
        ROW(0x413F3B62u);put(g(R::Esi) + 0xc,g(R::Edi),4,true);
        ROW(0x413F3B65u);set(R::Edi,load(g(R::Edi) + 0x3c,4,false));
        ROW(0x413F3B68u);set(R::Eax,0x735f031c);
        ROW(0x413F3B6Du);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3B70u);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3B73u);logic_register(R::Eax,0x5c9de94b,true);
        ROW(0x413F3B78u);logic_register(R::Eax,0x503cea57,true);
        ROW(0x413F3B7Du);/* architectural NOP */
        ROW(0x413F3B7Eu);/* architectural NOP */
        ROW(0x413F3B7Fu);/* architectural NOP */
        ROW(0x413F3B80u);/* architectural NOP */
        ROW(0x413F3B81u);set(R::Ecx,load(g(R::Eax) + 0x270,4,false));
        ROW(0x413F3B87u);add_memory(R::Ecx,g(R::Eax) + 0x26c);
        ROW(0x413F3B8Du);add_memory(R::Ecx,g(R::Eax) + 0x30);
        ROW(0x413F3B90u);add_memory(R::Ecx,g(R::Eax) + 0x2e8);
        ROW(0x413F3B96u);add_memory(R::Ecx,g(R::Eax) + 0x2bc);
        ROW(0x413F3B9Cu);add_memory(R::Ecx,g(R::Eax) + 0x23c);
        ROW(0x413F3BA2u);mov_integer(1,g(R::Ecx));
        ROW(0x413F3BA6u);zero(0);
        ROW(0x413F3BAAu);mov_integer(2,load(g(R::Eax) + 0x274,4,false));
        ROW(0x413F3BB2u);unpack(2,0,1);
        ROW(0x413F3BB6u);unpack(2,0,2);
        ROW(0x413F3BBAu);mov_integer(3,load(g(R::Eax) + 0x278,4,false));
        ROW(0x413F3BC2u);unpack(3,0,1);
        ROW(0x413F3BC6u);unpack(3,0,2);
        ROW(0x413F3BCAu);packed_add(3,2);
        ROW(0x413F3BCEu);mov_integer(4,load(g(R::Eax) + 0x27c,4,false));
        ROW(0x413F3BD6u);unpack(4,0,1);
        ROW(0x413F3BDAu);unpack(4,0,2);
        ROW(0x413F3BDEu);packed_add(4,3);
        ROW(0x413F3BE2u);mov_integer(2,load(g(R::Eax) + 0x280,4,false));
        ROW(0x413F3BEAu);unpack(2,0,1);
        ROW(0x413F3BEEu);unpack(2,0,2);
        ROW(0x413F3BF2u);packed_add(2,4);
        ROW(0x413F3BF6u);packed_add(2,1);
        ROW(0x413F3BFAu);mov_integer(1,load(g(R::Eax) + 0x284,4,false));
        ROW(0x413F3C02u);unpack(1,0,1);
        ROW(0x413F3C06u);unpack(1,0,2);
        ROW(0x413F3C0Au);mov_integer(3,load(g(R::Eax) + 0x288,4,false));
        ROW(0x413F3C12u);unpack(3,0,1);
        ROW(0x413F3C16u);unpack(3,0,2);
        ROW(0x413F3C1Au);packed_add(3,1);
        ROW(0x413F3C1Eu);mov_integer(1,load(g(R::Eax) + 0x28c,4,false));
        ROW(0x413F3C26u);unpack(1,0,1);
        ROW(0x413F3C2Au);unpack(1,0,2);
        ROW(0x413F3C2Eu);packed_add(1,3);
        ROW(0x413F3C32u);mov_integer(3,load(g(R::Eax) + 0x290,4,false));
        ROW(0x413F3C3Au);unpack(3,0,1);
        ROW(0x413F3C3Eu);unpack(3,0,2);
        ROW(0x413F3C42u);packed_add(3,1);
        ROW(0x413F3C46u);mov_integer(1,load(g(R::Eax) + 0x294,4,false));
        ROW(0x413F3C4Eu);unpack(1,0,1);
        ROW(0x413F3C52u);unpack(1,0,2);
        ROW(0x413F3C56u);packed_add(1,3);
        ROW(0x413F3C5Au);packed_add(1,2);
        ROW(0x413F3C5Eu);mov_integer(2,load(g(R::Eax) + 0x298,4,false));
        ROW(0x413F3C66u);unpack(2,0,1);
        ROW(0x413F3C6Au);unpack(2,0,2);
        ROW(0x413F3C6Eu);mov_integer(3,load(g(R::Eax) + 0x29c,4,false));
        ROW(0x413F3C76u);unpack(3,0,1);
        ROW(0x413F3C7Au);unpack(3,0,2);
        ROW(0x413F3C7Eu);packed_add(3,2);
        ROW(0x413F3C82u);mov_integer(2,load(g(R::Eax) + 0x2a0,4,false));
        ROW(0x413F3C8Au);unpack(2,0,1);
        ROW(0x413F3C8Eu);unpack(2,0,2);
        ROW(0x413F3C92u);packed_add(2,3);
        ROW(0x413F3C96u);mov_integer(3,load(g(R::Eax) + 0x2a4,4,false));
        ROW(0x413F3C9Eu);unpack(3,0,1);
        ROW(0x413F3CA2u);unpack(3,0,2);
        ROW(0x413F3CA6u);packed_add(3,2);
        ROW(0x413F3CAAu);mov_integer(2,load(g(R::Eax) + 0x2a8,4,false));
        ROW(0x413F3CB2u);unpack(2,0,1);
        ROW(0x413F3CB6u);unpack(2,0,2);
        ROW(0x413F3CBAu);packed_add(2,3);
        ROW(0x413F3CBEu);mov_integer(3,load(g(R::Eax) + 0x2ac,4,false));
        ROW(0x413F3CC6u);unpack(3,0,1);
        ROW(0x413F3CCAu);unpack(3,0,2);
        ROW(0x413F3CCEu);packed_add(3,2);
        ROW(0x413F3CD2u);packed_add(3,1);
        ROW(0x413F3CD6u);mov_integer(1,load(g(R::Eax) + 0x2b0,4,false));
        ROW(0x413F3CDEu);unpack(1,0,1);
        ROW(0x413F3CE2u);unpack(1,0,2);
        ROW(0x413F3CE6u);packed_add(1,3);
        ROW(0x413F3CEAu);shuffle(0,1,0xee,true);
        ROW(0x413F3CEFu);packed_add(0,1);
        ROW(0x413F3CF3u);shuffle(1,0,0x55,true);
        ROW(0x413F3CF8u);packed_add(1,0);
        ROW(0x413F3CFCu);set(R::Ecx,integer_xmm(1));
        ROW(0x413F3D00u);set(R::Eax,0x79a719);
        ROW(0x413F3D05u);/* architectural NOP */
        ROW(0x413F3D06u);/* architectural NOP */
        ROW(0x413F3D07u);/* architectural NOP */
        ROW(0x413F3D08u);/* architectural NOP */
        ROW(0x413F3D09u);/* architectural NOP */
        ROW(0x413F3D0Au);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3D0Du);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3D10u);/* architectural NOP */
        ROW(0x413F3D11u);/* architectural NOP */
        ROW(0x413F3D12u);/* architectural NOP */
        ROW(0x413F3D13u);/* architectural NOP */
        ROW(0x413F3D14u);/* architectural NOP */
        ROW(0x413F3D15u);/* architectural NOP */
        ROW(0x413F3D16u);/* architectural NOP */
        ROW(0x413F3D17u);/* architectural NOP */
        ROW(0x413F3D18u);/* architectural NOP */
        ROW(0x413F3D19u);/* architectural NOP */
        ROW(0x413F3D1Au);/* architectural NOP */
        ROW(0x413F3D1Bu);/* architectural NOP */
        ROW(0x413F3D1Cu);/* architectural NOP */
        ROW(0x413F3D1Du);/* architectural NOP */
        ROW(0x413F3D1Eu);/* architectural NOP */
        ROW(0x413F3D1Fu);/* architectural NOP */
        ROW(0x413F3D20u);/* architectural NOP */
        ROW(0x413F3D21u);/* architectural NOP */
        ROW(0x413F3D22u);/* architectural NOP */
        ROW(0x413F3D23u);put(g(R::Esi) + 0xc0,g(R::Eax),4,true);
        ROW(0x413F3D29u);{const U left=load(g(R::Esi) + 0xc0,4,true),right=g(R::Ecx);compare(left,right,32);}
        ROW(0x413F3D2Fu);goto L413F3D60;
    L413F3D60:
        ROW(0x413F3D60u);set(R::Eax,c.common.peb_object());
        ROW(0x413F3D66u);set(R::Ecx,load(g(R::Eax) + 0xa8,4,false));
        ROW(0x413F3D6Cu);add_memory(R::Ecx,g(R::Eax) + 0xa4);
        ROW(0x413F3D72u);add_memory(R::Ecx,g(R::Eax) + 0xb8);
        ROW(0x413F3D78u);add_memory(R::Ecx,g(R::Eax) + 0xbc);
        ROW(0x413F3D7Eu);add_memory(R::Ecx,g(R::Eax) + 0x64);
        ROW(0x413F3D81u);set(R::Eax,0x62d0e03e);
        ROW(0x413F3D86u);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3D89u);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3D8Cu);logic_register(R::Eax,0x2100a387,true);
        ROW(0x413F3D91u);logic_register(R::Eax,0x655d4f6f,true);
        ROW(0x413F3D96u);add(R::Eax,0x1cfdbc9c);
        ROW(0x413F3D9Bu);sub(R::Eax,0x438ac952);
        ROW(0x413F3DA0u);/* architectural NOP */
        ROW(0x413F3DA1u);/* architectural NOP */
        ROW(0x413F3DA2u);/* architectural NOP */
        ROW(0x413F3DA3u);/* architectural NOP */
        ROW(0x413F3DA4u);put(g(R::Esi) + 0xc0,g(R::Eax),4,true);
        ROW(0x413F3DAAu);{const U left=load(g(R::Esi) + 0xc0,4,true),right=g(R::Ecx);compare(left,right,32);}
        ROW(0x413F3DB0u);if(equal())goto L413F3DDD;throw UnsupportedCandidateNativeAbiPath("History reached an opaque guard alternative");
    L413F3DDD:
        ROW(0x413F3DDDu);set(R::Eax,c.operands.instruction_operand_word(0x413F3DDE));
        ROW(0x413F3DE2u);/* architectural NOP */
        ROW(0x413F3DE3u);/* architectural NOP */
        ROW(0x413F3DE4u);/* architectural NOP */
        ROW(0x413F3DE5u);/* architectural NOP */
        ROW(0x413F3DE6u);/* architectural NOP */
        ROW(0x413F3DE7u);/* architectural NOP */
        ROW(0x413F3DE8u);/* architectural NOP */
        ROW(0x413F3DE9u);/* architectural NOP */
        ROW(0x413F3DEAu);/* architectural NOP */
        ROW(0x413F3DEBu);/* architectural NOP */
        ROW(0x413F3DECu);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3DEFu);/* architectural NOP */
        ROW(0x413F3DF0u);/* architectural NOP */
        ROW(0x413F3DF1u);/* architectural NOP */
        ROW(0x413F3DF2u);/* architectural NOP */
        ROW(0x413F3DF3u);/* architectural NOP */
        ROW(0x413F3DF4u);/* architectural NOP */
        ROW(0x413F3DF5u);/* architectural NOP */
        ROW(0x413F3DF6u);/* architectural NOP */
        ROW(0x413F3DF7u);/* masked zero-count rotate preserves deferred GP and conditions */
        ROW(0x413F3DFAu);/* architectural NOP */
        ROW(0x413F3DFBu);/* architectural NOP */
        ROW(0x413F3DFCu);/* architectural NOP */
        ROW(0x413F3DFDu);/* architectural NOP */
        ROW(0x413F3DFEu);/* architectural NOP */
        ROW(0x413F3DFFu);/* architectural NOP */
        ROW(0x413F3E00u);put(g(R::Esi) + 0xc0,g(R::Eax),4,true);
        ROW(0x413F3E06u);set(R::Ecx,load(g(R::Esi) + 0xc0,4,true));
        ROW(0x413F3E0Cu);set(R::Eax,load(g(R::Ecx),4,false));
        ROW(0x413F3E0Eu);cpu.push_word(g(R::Edi));
        ROW(0x413F3E0Fu);{const U table=g(R::Eax),target=load(table+0xC);invoke(0x413F3E0F,Algorithm::Entity,table,target,3);}
        ROW(0x413F3E12u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F3E14u);set(R::Ebx,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F3E17u);if(equal())goto L413F3B21;
        ROW(0x413F3E1Du);cpu.reg(R::Edi)=cpu.reg(R::Eax);
        ROW(0x413F3E1Fu);set(R::Eax,load(g(R::Eax),4,false));
        ROW(0x413F3E21u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F3E23u);if(!equal())goto L413F3E44;throw UnsupportedCandidateNativeAbiPath("History reached an opaque guard alternative");
    L413F3E44:
        ROW(0x413F3E44u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F3E46u);{const U table=g(R::Eax),target=load(table+0x278);invoke(0x413F3E46,Algorithm::Player,table,target,6);}
        ROW(0x413F3E4Cu);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=cpu.reg(R::Eax).read_masked(0xFF);logical(left&right,8);}
        ROW(0x413F3E4Eu);if(equal())goto L413F3B21;
        ROW(0x413F3E54u);cpu.reg(R::Eax)=cpu.reg(R::Edi);
        ROW(0x413F3E56u);set(R::Edi,g(R::Ebp) + 8);
        ROW(0x413F3E59u);cpu.reg(R::Ecx)=cpu.reg(R::Eax);
        ROW(0x413F3E5Bu);add(R::Ecx,8);
        ROW(0x413F3E5Eu);put(g(R::Esi) + 0x3c,g(R::Eax),4,true);
        ROW(0x413F3E61u);set(R::Eax,load(g(R::Eax) + 8,4,false));
        ROW(0x413F3E64u);{const U table=g(R::Eax),target=load(table+0x28);invoke(0x413F3E64,Algorithm::Index,table,target,3);}
        ROW(0x413F3E67u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F3E69u);if(less_equal())throw UnsupportedCandidateNativeAbiPath("History actor index reached opaque nonpositive alternative");
        ROW(0x413F3E6Bu);set(R::Ecx,load(0x4223ca04,4,false));
        ROW(0x413F3E71u);{const U left=g(R::Eax),right=load(g(R::Ecx) + 0x18,4,false);compare(left,right,32);}
        ROW(0x413F3E74u);if(less_equal())goto L413F3E9A;throw UnsupportedCandidateNativeAbiPath("History reached an opaque guard alternative");
    L413F3E9A:
        ROW(0x413F3E9Au);{const U left=load(g(R::Edi) + 4,1,true),right=0;compare(left,right,8);}
        ROW(0x413F3E9Eu);if(equal())goto L413F3EA6;
        ROW(0x413F3EA0u);mov_memory(0,g(R::Edi),4,true,false);
        ROW(0x413F3EA4u);goto L413F3EC6;
    L413F3EA6:
        ROW(0x413F3EA6u);set(R::Eax,load(0x4223ca04,4,false));
        ROW(0x413F3EABu);mov_memory(0,g(R::Eax) + 0x20,4,false,false);
        ROW(0x413F3EB0u);store_xmm(g(R::Esi) + 0x38,0,4,true,false);
        ROW(0x413F3EB5u);invoke(0x413F3EB5,Algorithm::Time);
        ROW(0x413F3EBAu);zero(0);
        ROW(0x413F3EBDu);numeric(0x413F3EBD,O::Cvtsi2ss,g(R::Eax));
        ROW(0x413F3EC1u);numeric(0x413F3EC1,O::Mulss,g(R::Esi) + 0x38);
    L413F3EC6:
        ROW(0x413F3EC6u);store_xmm(g(R::Esi) + 0xb8,0,4,true,false);
        ROW(0x413F3ECEu);put(g(R::Esi) + 0xbc,1,1,true);
        ROW(0x413F3ED5u);sub(R::Esp,0xc);
        ROW(0x413F3ED8u);mov_memory(0,g(R::Esi) + 0xb8,8,true,false);
        ROW(0x413F3EE0u);store_xmm(g(R::Esp) + 4,0,8,true,false);
        ROW(0x413F3EE6u);set(R::Edi,load(g(R::Esi) + 0x3c,4,true));
        ROW(0x413F3EE9u);put(g(R::Esp),g(R::Edi),4,true);
        ROW(0x413F3EECu);set(R::Ecx,g(R::Esi) + 0xc0);
        ROW(0x413F3EF2u);invoke(0x413F3EF2,Algorithm::Construct);
        ROW(0x413F3EF7u);cpu.push_word(load(g(R::Ebx) + 0x3c,4,false));
        ROW(0x413F3EFAu);invoke(0x413F3EFA,Algorithm::Context);
        ROW(0x413F3EFFu);add(R::Esp,4);
        ROW(0x413F3F02u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F3F04u);if(equal())goto L413F3F6F;
        ROW(0x413F3F06u);{const U left=load(g(R::Eax) + 0xb0,4,false),right=0;compare(left,right,32);}
        ROW(0x413F3F0Du);if(equal())goto L413F3F6F;
        ROW(0x413F3F0Fu);set(R::Ecx,load(g(R::Eax) + 0xa4,4,false));
        ROW(0x413F3F15u);set(R::Edx,load(g(R::Eax) + 0xa8,4,false));
        ROW(0x413F3F1Bu);decrement(R::Edx);
        ROW(0x413F3F1Cu);logic_register(R::Edx,load(g(R::Eax) + 0xac,4,false));
        ROW(0x413F3F22u);set(R::Ecx,load(g(R::Ecx) + g(R::Edx)*4,4,false));
        ROW(0x413F3F25u);set(R::Edx,load(g(R::Ecx) + 0x38,1,false));
        ROW(0x413F3F29u);and_byte(R::Edx,1);
        ROW(0x413F3F2Cu);put(g(R::Esi) + 0xc0,cpu.reg(R::Edx).read_masked(0xFF),1,true);
        ROW(0x413F3F32u);mov_memory(0,g(R::Ecx) + 0x94,4,false,false);
        ROW(0x413F3F3Au);store_xmm(g(R::Esi) + 0xc8,0,4,true,false);
        ROW(0x413F3F42u);mov_memory(0,g(R::Eax) + 0xb4,8,false,false);
        ROW(0x413F3F4Au);shuffle(0,0,0xe1,false);
        ROW(0x413F3F4Eu);store_xmm(g(R::Esi) + 0xcc,0,8,true,false);
        ROW(0x413F3F55u);mov_memory(0,g(R::Ecx) + 0x2c,4,false,false);
        ROW(0x413F3F5Au);store_xmm(g(R::Esi) + 0xe8,0,4,true,false);
        ROW(0x413F3F62u);mov_memory(0,g(R::Ecx) + 0x28,4,false,false);
        ROW(0x413F3F67u);store_xmm(g(R::Esi) + 0xe4,0,4,true,false);
    L413F3F6F:
        ROW(0x413F3F6Fu);mov_memory(0,g(R::Ebx) + 4,16,false,false);
        ROW(0x413F3F73u);mov_memory(1,g(R::Ebx) + 0x38,4,false,false);
        ROW(0x413F3F78u);shuffle(1,0,0xd4,false);
        ROW(0x413F3F7Cu);unpack_pd_memory(0,g(R::Ebx));
        ROW(0x413F3F80u);shuffle(0,1,0x22,false);
        ROW(0x413F3F84u);store_xmm(g(R::Esi) + 0xd4,0,16,true,false);
        ROW(0x413F3F8Bu);set(R::Eax,load(0x424b03a8,4,false));
        ROW(0x413F3F90u);set(R::Ecx,load(0x42518540,4,false));
        ROW(0x413F3F96u);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413F3F96));
        ROW(0x413F3F9Du);set(R::Ecx,load(g(R::Edx) + g(R::Ecx)*4,4,false));
        ROW(0x413F3FA0u);{const U left=g(R::Eax),right=load(g(R::Ecx) + 8,4,false);compare(left,right,32);}
        ROW(0x413F3FA6u);if(greater())goto L413F448F;
    L413F3FAC:
        ROW(0x413F3FACu);set(R::Eax,load(0x424f4ae8,4,false));
        ROW(0x413F3FB1u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F3FB3u);if(!equal())goto L413F4313;
        ROW(0x413F3FB9u);put(g(R::Esi) + 0x14,0x7e88b12,4,true);
        ROW(0x413F3FC0u);put(g(R::Esi) + 0x10,0x19478b7c,4,true);
        ROW(0x413F3FC7u);set(R::Eax,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F3FCAu);set(R::Ecx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F3FCDu);put(g(R::Esi) + 0x94,g(R::Ecx),4,true);
        ROW(0x413F3FD3u);put(g(R::Esi) + 0x90,g(R::Eax),4,true);
        ROW(0x413F3FD9u);put(g(R::Esi) + 0x14,0xd72a9100,4,true);
        ROW(0x413F3FE0u);put(g(R::Esi) + 0x10,0x6b13e33f,4,true);
        ROW(0x413F3FE7u);set(R::Eax,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F3FEAu);set(R::Ecx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F3FEDu);put(g(R::Esi) + 0x9c,g(R::Ecx),4,true);
        ROW(0x413F3FF3u);put(g(R::Esi) + 0x98,g(R::Eax),4,true);
        ROW(0x413F3FF9u);put(g(R::Esi) + 0x14,0x54d79895,4,true);
        ROW(0x413F4000u);put(g(R::Esi) + 0x10,0xa3910205,4,true);
        ROW(0x413F4007u);set(R::Eax,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F400Au);set(R::Ecx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F400Du);put(g(R::Esi) + 0xa4,g(R::Ecx),4,true);
        ROW(0x413F4013u);put(g(R::Esi) + 0xa0,g(R::Eax),4,true);
        ROW(0x413F4019u);put(g(R::Esi) + 0x14,0xf19adca4,4,true);
        ROW(0x413F4020u);put(g(R::Esi) + 0x10,0xf060f3d8,4,true);
        ROW(0x413F4027u);set(R::Eax,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F402Au);set(R::Ecx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F402Du);put(g(R::Esi) + 0xac,g(R::Ecx),4,true);
        ROW(0x413F4033u);put(g(R::Esi) + 0xa8,g(R::Eax),4,true);
        ROW(0x413F4039u);put(g(R::Esi) + 0x14,0x7380ec7b,4,true);
        ROW(0x413F4040u);put(g(R::Esi) + 0x10,0x552fd411,4,true);
        ROW(0x413F4047u);set(R::Eax,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F404Au);set(R::Ecx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F404Du);put(g(R::Esi) + 0x14,g(R::Ecx),4,true);
        ROW(0x413F4050u);put(g(R::Esi) + 0x10,g(R::Eax),4,true);
        ROW(0x413F4053u);put(g(R::Esi) + 0x74,0xbe4df872,4,true);
        ROW(0x413F405Au);put(g(R::Esi) + 0x70,0x24748d56,4,true);
        ROW(0x413F4061u);set(R::Eax,load(g(R::Esi) + 0x70,4,true));
        ROW(0x413F4064u);set(R::Ecx,load(g(R::Esi) + 0x74,4,true));
        ROW(0x413F4067u);put(g(R::Esi) + 0x1c,g(R::Ecx),4,true);
        ROW(0x413F406Au);put(g(R::Esi) + 0x18,g(R::Eax),4,true);
        ROW(0x413F406Du);put(g(R::Esi) + 0x74,0x54d79895,4,true);
        ROW(0x413F4074u);put(g(R::Esi) + 0x70,0xa391026b,4,true);
        ROW(0x413F407Bu);set(R::Eax,load(g(R::Esi) + 0x70,4,true));
        ROW(0x413F407Eu);set(R::Ecx,load(g(R::Esi) + 0x74,4,true));
        ROW(0x413F4081u);put(g(R::Esi) + 0x24,g(R::Ecx),4,true);
        ROW(0x413F4084u);put(g(R::Esi) + 0x20,g(R::Eax),4,true);
        ROW(0x413F4087u);put(g(R::Esi) + 0x74,0xf19adca4,4,true);
        ROW(0x413F408Eu);put(g(R::Esi) + 0x70,0xf060f3d8,4,true);
        ROW(0x413F4095u);set(R::Eax,load(g(R::Esi) + 0x70,4,true));
        ROW(0x413F4098u);set(R::Ecx,load(g(R::Esi) + 0x74,4,true));
        ROW(0x413F409Bu);put(g(R::Esi) + 0x2c,g(R::Ecx),4,true);
        ROW(0x413F409Eu);put(g(R::Esi) + 0x28,g(R::Eax),4,true);
        ROW(0x413F40A1u);set(R::Eax,g(R::Esi) + 0x10);
        ROW(0x413F40A4u);put(g(R::Esi) + 0x70,g(R::Eax),4,true);
        ROW(0x413F40A7u);put(g(R::Esi) + 0x74,0,4,true);
        ROW(0x413F40AEu);set(R::Ecx,load(g(R::Esi) + 0x70,4,true));
        ROW(0x413F40B1u);set(R::Edx,load(g(R::Esi) + 0x74,4,true));
        ROW(0x413F40B4u);mov_memory(0,g(R::Esi) + 0x90,16,true,true);
        ROW(0x413F40BBu);xor_memory(0,g(R::Ecx),true);
        ROW(0x413F40BEu);store_xmm(g(R::Esi) + 0x90,0,16,true,true);
        ROW(0x413F40C5u);mov_memory(0,g(R::Esi) + 0xa0,16,true,true);
        ROW(0x413F40CCu);xor_memory(0,g(R::Ecx) + 0x10,true);
        ROW(0x413F40D0u);store_xmm(g(R::Esi) + 0xa0,0,16,true,true);
        ROW(0x413F40D7u);put(g(R::Esi) + 0x14,0x32e59f1a,4,true);
        ROW(0x413F40DEu);put(g(R::Esi) + 0x10,0x17708055,4,true);
        ROW(0x413F40E5u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F40E8u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F40EBu);put(g(R::Esi) + 0x74,g(R::Edx),4,true);
        ROW(0x413F40EEu);put(g(R::Esi) + 0x70,g(R::Ecx),4,true);
        ROW(0x413F40F1u);put(g(R::Esi) + 0x14,0xd9239106,4,true);
        ROW(0x413F40F8u);put(g(R::Esi) + 0x10,0x4519e438,4,true);
        ROW(0x413F40FFu);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F4102u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F4105u);put(g(R::Esi) + 0x7c,g(R::Edx),4,true);
        ROW(0x413F4108u);put(g(R::Esi) + 0x78,g(R::Ecx),4,true);
        ROW(0x413F410Bu);put(g(R::Esi) + 0x14,0x54d79895,4,true);
        ROW(0x413F4112u);put(g(R::Esi) + 0x10,0xa391026b,4,true);
        ROW(0x413F4119u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F411Cu);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F411Fu);put(g(R::Esi) + 0x84,g(R::Edx),4,true);
        ROW(0x413F4125u);put(g(R::Esi) + 0x80,g(R::Ecx),4,true);
        ROW(0x413F412Bu);put(g(R::Esi) + 0x14,0xf19adca4,4,true);
        ROW(0x413F4132u);put(g(R::Esi) + 0x10,0xf060f3d8,4,true);
        ROW(0x413F4139u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F413Cu);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F413Fu);put(g(R::Esi) + 0x8c,g(R::Edx),4,true);
        ROW(0x413F4145u);put(g(R::Esi) + 0x88,g(R::Ecx),4,true);
        ROW(0x413F414Bu);put(g(R::Esi) + 0x14,0x7380ec7b,4,true);
        ROW(0x413F4152u);put(g(R::Esi) + 0x10,0x552fd411,4,true);
        ROW(0x413F4159u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F415Cu);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F415Fu);put(g(R::Esi) + 0x14,g(R::Edx),4,true);
        ROW(0x413F4162u);put(g(R::Esi) + 0x10,g(R::Ecx),4,true);
        ROW(0x413F4165u);put(g(R::Esi) + 0x44,0xbe4df872,4,true);
        ROW(0x413F416Cu);put(g(R::Esi) + 0x40,0x24748d56,4,true);
        ROW(0x413F4173u);set(R::Ecx,load(g(R::Esi) + 0x40,4,true));
        ROW(0x413F4176u);set(R::Edx,load(g(R::Esi) + 0x44,4,true));
        ROW(0x413F4179u);put(g(R::Esi) + 0x1c,g(R::Edx),4,true);
        ROW(0x413F417Cu);put(g(R::Esi) + 0x18,g(R::Ecx),4,true);
        ROW(0x413F417Fu);put(g(R::Esi) + 0x44,0x54d79895,4,true);
        ROW(0x413F4186u);put(g(R::Esi) + 0x40,0xa391026b,4,true);
        ROW(0x413F418Du);set(R::Ecx,load(g(R::Esi) + 0x40,4,true));
        ROW(0x413F4190u);set(R::Edx,load(g(R::Esi) + 0x44,4,true));
        ROW(0x413F4193u);put(g(R::Esi) + 0x24,g(R::Edx),4,true);
        ROW(0x413F4196u);put(g(R::Esi) + 0x20,g(R::Ecx),4,true);
        ROW(0x413F4199u);put(g(R::Esi) + 0x44,0xf19adca4,4,true);
        ROW(0x413F41A0u);put(g(R::Esi) + 0x40,0xf060f3d8,4,true);
        ROW(0x413F41A7u);set(R::Ecx,load(g(R::Esi) + 0x40,4,true));
        ROW(0x413F41AAu);set(R::Edx,load(g(R::Esi) + 0x44,4,true));
        ROW(0x413F41ADu);put(g(R::Esi) + 0x2c,g(R::Edx),4,true);
        ROW(0x413F41B0u);put(g(R::Esi) + 0x28,g(R::Ecx),4,true);
        ROW(0x413F41B3u);put(g(R::Esi) + 0x40,g(R::Eax),4,true);
        ROW(0x413F41B6u);put(g(R::Esi) + 0x44,0,4,true);
        ROW(0x413F41BDu);set(R::Ecx,load(g(R::Esi) + 0x40,4,true));
        ROW(0x413F41C0u);set(R::Edx,load(g(R::Esi) + 0x44,4,true));
        ROW(0x413F41C3u);mov_memory(0,g(R::Esi) + 0x70,16,true,true);
        ROW(0x413F41C7u);xor_memory(0,g(R::Ecx),true);
        ROW(0x413F41CAu);store_xmm(g(R::Esi) + 0x70,0,16,true,true);
        ROW(0x413F41CEu);mov_memory(0,g(R::Esi) + 0x80,16,true,true);
        ROW(0x413F41D5u);xor_memory(0,g(R::Ecx) + 0x10,true);
        ROW(0x413F41D9u);store_xmm(g(R::Esi) + 0x80,0,16,true,true);
        ROW(0x413F41E0u);put(g(R::Esi) + 0x14,0x1ae4990f,4,true);
        ROW(0x413F41E7u);put(g(R::Esi) + 0x10,0x65f8b7c,4,true);
        ROW(0x413F41EEu);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F41F1u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F41F4u);put(g(R::Esi) + 0x44,g(R::Edx),4,true);
        ROW(0x413F41F7u);put(g(R::Esi) + 0x40,g(R::Ecx),4,true);
        ROW(0x413F41FAu);put(g(R::Esi) + 0x14,0xbe4df872,4,true);
        ROW(0x413F4201u);put(g(R::Esi) + 0x10,0x5610c539,4,true);
        ROW(0x413F4208u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F420Bu);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F420Eu);put(g(R::Esi) + 0x4c,g(R::Edx),4,true);
        ROW(0x413F4211u);put(g(R::Esi) + 0x48,g(R::Ecx),4,true);
        ROW(0x413F4214u);put(g(R::Esi) + 0x14,0x7380ec7b,4,true);
        ROW(0x413F421Bu);put(g(R::Esi) + 0x10,0x552fd411,4,true);
        ROW(0x413F4222u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F4225u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F4228u);put(g(R::Esi) + 0x14,g(R::Edx),4,true);
        ROW(0x413F422Bu);put(g(R::Esi) + 0x10,g(R::Ecx),4,true);
        ROW(0x413F422Eu);put(g(R::Esi) + 0x64,0xbe4df872,4,true);
        ROW(0x413F4235u);put(g(R::Esi) + 0x60,0x24748d56,4,true);
        ROW(0x413F423Cu);set(R::Ecx,load(g(R::Esi) + 0x60,4,true));
        ROW(0x413F423Fu);set(R::Edx,load(g(R::Esi) + 0x64,4,true));
        ROW(0x413F4242u);put(g(R::Esi) + 0x1c,g(R::Edx),4,true);
        ROW(0x413F4245u);put(g(R::Esi) + 0x18,g(R::Ecx),4,true);
        ROW(0x413F4248u);put(g(R::Esi) + 0x60,g(R::Eax),4,true);
        ROW(0x413F424Bu);put(g(R::Esi) + 0x64,0,4,true);
        ROW(0x413F4252u);set(R::Ecx,load(g(R::Esi) + 0x60,4,true));
        ROW(0x413F4255u);set(R::Edx,load(g(R::Esi) + 0x64,4,true));
        ROW(0x413F4258u);mov_memory(0,g(R::Esi) + 0x40,16,true,true);
        ROW(0x413F425Cu);xor_memory(0,g(R::Ecx),true);
        ROW(0x413F425Fu);store_xmm(g(R::Esi) + 0x40,0,16,true,true);
        ROW(0x413F4263u);put(g(R::Esi) + 0x14,0xa5cc08,4,true);
        ROW(0x413F426Au);put(g(R::Esi) + 0x10,0x700fa734,4,true);
        ROW(0x413F4271u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F4274u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F4277u);put(g(R::Esi) + 0x64,g(R::Edx),4,true);
        ROW(0x413F427Au);put(g(R::Esi) + 0x60,g(R::Ecx),4,true);
        ROW(0x413F427Du);put(g(R::Esi) + 0x14,0xbe4df242,4,true);
        ROW(0x413F4284u);put(g(R::Esi) + 0x10,0x407e476,4,true);
        ROW(0x413F428Bu);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F428Eu);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F4291u);put(g(R::Esi) + 0x6c,g(R::Edx),4,true);
        ROW(0x413F4294u);put(g(R::Esi) + 0x68,g(R::Ecx),4,true);
        ROW(0x413F4297u);put(g(R::Esi) + 0x14,0x7380ec7b,4,true);
        ROW(0x413F429Eu);put(g(R::Esi) + 0x10,0x552fd411,4,true);
        ROW(0x413F42A5u);set(R::Ecx,load(g(R::Esi) + 0x10,4,true));
        ROW(0x413F42A8u);set(R::Edx,load(g(R::Esi) + 0x14,4,true));
        ROW(0x413F42ABu);put(g(R::Esi) + 0x14,g(R::Edx),4,true);
        ROW(0x413F42AEu);put(g(R::Esi) + 0x10,g(R::Ecx),4,true);
        ROW(0x413F42B1u);put(g(R::Esi) + 0x5c,0xbe4df872,4,true);
        ROW(0x413F42B8u);put(g(R::Esi) + 0x58,0x24748d56,4,true);
        ROW(0x413F42BFu);set(R::Ecx,load(g(R::Esi) + 0x58,4,true));
        ROW(0x413F42C2u);set(R::Edx,load(g(R::Esi) + 0x5c,4,true));
        ROW(0x413F42C5u);put(g(R::Esi) + 0x1c,g(R::Edx),4,true);
        ROW(0x413F42C8u);put(g(R::Esi) + 0x18,g(R::Ecx),4,true);
        ROW(0x413F42CBu);put(g(R::Esi) + 0x58,g(R::Eax),4,true);
        ROW(0x413F42CEu);put(g(R::Esi) + 0x5c,0,4,true);
        ROW(0x413F42D5u);set(R::Eax,load(g(R::Esi) + 0x58,4,true));
        ROW(0x413F42D8u);set(R::Ecx,load(g(R::Esi) + 0x5c,4,true));
        ROW(0x413F42DBu);mov_memory(0,g(R::Esi) + 0x60,16,true,true);
        ROW(0x413F42DFu);xor_memory(0,g(R::Eax),true);
        ROW(0x413F42E2u);store_xmm(g(R::Esi) + 0x60,0,16,true,true);
        ROW(0x413F42E6u);put(g(R::Esi) + 0x108,0xffffffff,4,true);
        ROW(0x413F42F0u);set(R::Eax,g(R::Esi) + 0x90);
        ROW(0x413F42F6u);set(R::Ecx,g(R::Esi) + 0x70);
        ROW(0x413F42F9u);set(R::Edx,g(R::Esi) + 0x40);
        ROW(0x413F42FCu);set(R::Edi,g(R::Esi) + 0x60);
        ROW(0x413F42FFu);cpu.push_word(g(R::Eax));
        ROW(0x413F4300u);cpu.push_word(g(R::Ecx));
        ROW(0x413F4301u);cpu.push_word(g(R::Edx));
        ROW(0x413F4302u);cpu.push_word(g(R::Edi));
        ROW(0x413F4303u);set(R::Edi,load(g(R::Esi) + 0x3c,4,true));
        ROW(0x413F4306u);invoke(0x413F4306,Algorithm::Formatter);
        ROW(0x413F430Bu);add(R::Esp,0x10);
        ROW(0x413F430Eu);set(R::Eax,load(0x424f4ae8,4,false));
    L413F4313:
        ROW(0x413F4313u);set(R::Eax,load(g(R::Eax) + g(R::Edi),4,false));
        ROW(0x413F4316u);set(R::Ecx,0x1800);
        ROW(0x413F431Bu);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F431Du);if(equal())goto L413F4348;
        ROW(0x413F431Fu);set(R::Eax,load(g(R::Eax),4,false));
        ROW(0x413F4321u);{const U left=g(R::Eax),right=g(R::Eax);logical(left&right,32);}
        ROW(0x413F4323u);if(equal())goto L413F4348;
        ROW(0x413F4325u);set(R::Eax,load(g(R::Eax) + 0x9c,4,false));
        ROW(0x413F432Bu);{const U left=g(R::Eax),right=0x80;compare(left,right,32);}
        ROW(0x413F4330u);set(R::Ecx,0x80);
        ROW(0x413F4335u);if(less())cpu.reg(R::Ecx)=cpu.reg(R::Eax);
        ROW(0x413F4338u);shl4(R::Ecx);
        ROW(0x413F433Bu);set(R::Ecx,g(R::Ecx) + g(R::Ecx)*2);
        ROW(0x413F433Eu);put(g(R::Esi) + 0x108,0xffffffff,4,true);
    L413F4348:
        ROW(0x413F4348u);put(g(R::Esi) + 0x38,g(R::Ecx),4,true);
        ROW(0x413F434Bu);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F434Eu);set(R::Ebx,g(R::Eax) + 0x78c0);
        ROW(0x413F4354u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F4357u);add(R::Eax,0xc0);
        ROW(0x413F435Cu);cpu.push_word(g(R::Ecx));
        ROW(0x413F435Du);cpu.push_word(g(R::Eax));
        ROW(0x413F435Eu);cpu.push_word(g(R::Ebx));
        ROW(0x413F435Fu);invoke(0x413F435F,Algorithm::Copy);
        ROW(0x413F4364u);add(R::Esp,0xc);
        ROW(0x413F4367u);put(g(R::Esi) + 0x108,0xffffffff,4,true);
        ROW(0x413F4371u);set(R::Edi,load(g(R::Esi) + 0x3c,4,true));
        ROW(0x413F4374u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F4376u);set(R::Eax,g(R::Esi) + 0xc0);
        ROW(0x413F437Cu);cpu.push_word(g(R::Eax));
        ROW(0x413F437Du);cpu.push_word(0x7ff00);
        ROW(0x413F4382u);cpu.push_word(g(R::Ebx));
        ROW(0x413F4383u);set(R::Ebx,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F4386u);invoke(0x413F4386,Algorithm::Process);
        ROW(0x413F438Bu);set(R::Eax,load(g(R::Ebx) + 0xb0,4,false));
        ROW(0x413F4391u);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=0x20;logical(left&right,8);}
        ROW(0x413F4393u);if(equal())goto L413F4445;
        ROW(0x413F4399u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F439Cu);set(R::Ebx,g(R::Eax) + 0x90c0);
        ROW(0x413F43A2u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F43A5u);add(R::Eax,0x18c0);
        ROW(0x413F43AAu);cpu.push_word(load(g(R::Esi) + 0x38,4,true));
        ROW(0x413F43ADu);cpu.push_word(g(R::Eax));
        ROW(0x413F43AEu);cpu.push_word(g(R::Ebx));
        ROW(0x413F43AFu);invoke(0x413F43AF,Algorithm::Copy);
        ROW(0x413F43B4u);add(R::Esp,0xc);
        ROW(0x413F43B7u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F43B9u);set(R::Eax,g(R::Esi) + 0xc0);
        ROW(0x413F43BFu);cpu.push_word(g(R::Eax));
        ROW(0x413F43C0u);cpu.push_word(0x7ff00);
        ROW(0x413F43C5u);cpu.push_word(g(R::Ebx));
        ROW(0x413F43C6u);invoke(0x413F43C6,Algorithm::Process);
        ROW(0x413F43CBu);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F43CEu);set(R::Ebx,g(R::Eax) + 0xa8c0);
        ROW(0x413F43D4u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F43D7u);add(R::Eax,0x30c0);
        ROW(0x413F43DCu);cpu.push_word(load(g(R::Esi) + 0x38,4,true));
        ROW(0x413F43DFu);cpu.push_word(g(R::Eax));
        ROW(0x413F43E0u);cpu.push_word(g(R::Ebx));
        ROW(0x413F43E1u);invoke(0x413F43E1,Algorithm::Copy);
        ROW(0x413F43E6u);add(R::Esp,0xc);
        ROW(0x413F43E9u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F43EBu);set(R::Eax,g(R::Esi) + 0xc0);
        ROW(0x413F43F1u);cpu.push_word(g(R::Eax));
        ROW(0x413F43F2u);cpu.push_word(0x7ff00);
        ROW(0x413F43F7u);cpu.push_word(g(R::Ebx));
        ROW(0x413F43F8u);set(R::Ebx,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F43FBu);invoke(0x413F43FB,Algorithm::Process);
        ROW(0x413F4400u);set(R::Eax,load(g(R::Ebx) + 0xb0,4,false));
        ROW(0x413F4406u);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=cpu.reg(R::Eax).read_masked(0xFF);logical(left&right,8);}
        ROW(0x413F4408u);if(!sign())goto L413F4445;
        ROW(0x413F440Au);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F440Du);set(R::Ebx,g(R::Eax) + 0xc0c0);
        ROW(0x413F4413u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F4416u);add(R::Eax,0x48c0);
        ROW(0x413F441Bu);cpu.push_word(load(g(R::Esi) + 0x38,4,true));
        ROW(0x413F441Eu);cpu.push_word(g(R::Eax));
        ROW(0x413F441Fu);cpu.push_word(g(R::Ebx));
        ROW(0x413F4420u);invoke(0x413F4420,Algorithm::Copy);
        ROW(0x413F4425u);add(R::Esp,0xc);
        ROW(0x413F4428u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413F442Au);set(R::Eax,g(R::Esi) + 0xc0);
        ROW(0x413F4430u);cpu.push_word(g(R::Eax));
        ROW(0x413F4431u);cpu.push_word(0x7ff00);
        ROW(0x413F4436u);cpu.push_word(g(R::Ebx));
        ROW(0x413F4437u);set(R::Ebx,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F443Au);invoke(0x413F443A,Algorithm::Process);
        ROW(0x413F443Fu);set(R::Eax,load(g(R::Ebx) + 0xb0,4,false));
    L413F4445:
        ROW(0x413F4445u);set(R::Ecx,load(g(R::Esi) + 0x38,4,true));
        ROW(0x413F4448u);{const U left=cpu.reg(R::Eax).read_masked(0xFF),right=0x40;logical(left&right,8);}
        ROW(0x413F444Au);if(equal())goto L413F4480;
        ROW(0x413F444Cu);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F444Fu);set(R::Ebx,g(R::Eax) + 0xd8c0);
        ROW(0x413F4455u);set(R::Eax,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F4458u);add(R::Eax,0x60c0);
        ROW(0x413F445Du);cpu.push_word(g(R::Ecx));
        ROW(0x413F445Eu);cpu.push_word(g(R::Eax));
        ROW(0x413F445Fu);cpu.push_word(g(R::Ebx));
        ROW(0x413F4460u);invoke(0x413F4460,Algorithm::Copy);
        ROW(0x413F4465u);add(R::Esp,0xc);
        ROW(0x413F4468u);set(R::Ecx,load(g(R::Esi) + 0x3c,4,true));
        ROW(0x413F446Bu);set(R::Eax,g(R::Esi) + 0xc0);
        ROW(0x413F4471u);cpu.push_word(g(R::Eax));
        ROW(0x413F4472u);cpu.push_word(0x7ff00);
        ROW(0x413F4477u);cpu.push_word(g(R::Ebx));
        ROW(0x413F4478u);set(R::Ebx,load(g(R::Esi) + 0xc,4,true));
        ROW(0x413F447Bu);invoke(0x413F447B,Algorithm::Process);
    L413F4480:
        ROW(0x413F4480u);put(g(R::Ebx) + 0xb4,0,4,false);
        ROW(0x413F448Au);goto L413F3B21;
    L413F448F:
        ROW(0x413F448Fu);cpu.push_word(0x424b03a8);
        ROW(0x413F4494u);invoke(0x413F4494,Algorithm::Header);
        ROW(0x413F4499u);add(R::Esp,4);
        ROW(0x413F449Cu);{const U left=load(0x424b03a8,4,false),right=0xFFFFFFFFu;compare(left,right,32);}
        ROW(0x413F44A3u);if(!equal())goto L413F3FAC;
        ROW(0x413F44A9u);set(R::Eax,load(0x424b1c50,4,false));
        ROW(0x413F44AEu);set(R::Ecx,load(0x42518540,4,false));
        ROW(0x413F44B4u);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x413F44B4));
        ROW(0x413F44BBu);set(R::Ecx,load(g(R::Edx) + g(R::Ecx)*4,4,false));
        ROW(0x413F44BEu);{const U left=g(R::Eax),right=load(g(R::Ecx) + 8,4,false);compare(left,right,32);}
        ROW(0x413F44C4u);if(greater())goto L413F4539;
    L413F44C6:
        ROW(0x413F44C6u);put(g(R::Esi) + 0x108,0,4,true);
        ROW(0x413F44D0u);set(R::Ecx,0x424f4b04);
        ROW(0x413F44D5u);cpu.push_word(0);
        ROW(0x413F44D7u);cpu.push_word(0xb8bc46d7);
        ROW(0x413F44DCu);cpu.push_word(0xbf9a8bcf);
        ROW(0x413F44E1u);invoke(0x413F44E1,Algorithm::Property);
        ROW(0x413F44E6u);set(R::Ecx,g(R::Eax) - 0x12001);
        ROW(0x413F44ECu);{const U left=g(R::Ecx),right=0xfffedefe;compare(left,right,32);}
        ROW(0x413F44F2u);if(above())goto L413F451C;throw UnsupportedCandidateNativeAbiPath("History reached an opaque guard alternative");
    L413F451C:
        ROW(0x413F451Cu);add(R::Eax,8);
        ROW(0x413F451Fu);put(0x424f4ae8,g(R::Eax),4,false);
        ROW(0x413F4524u);cpu.push_word(0x424b03a8);
        ROW(0x413F4529u);invoke(0x413F4529,Algorithm::Footer);
        ROW(0x413F452Eu);add(R::Esp,4);
        ROW(0x413F4531u);set(R::Edi,load(g(R::Esi) + 0x3c,4,true));
        ROW(0x413F4534u);goto L413F3FAC;
    L413F4539:
        ROW(0x413F4539u);cpu.push_word(0x424b1c50);
        ROW(0x413F453Eu);invoke(0x413F453E,Algorithm::Header);
        ROW(0x413F4543u);add(R::Esp,4);
        ROW(0x413F4546u);{const U left=load(0x424b1c50,4,false),right=0xFFFFFFFFu;compare(left,right,32);}
        ROW(0x413F454Du);if(!equal())goto L413F44C6;
        ROW(0x413F4553u);put(0x424f4b04,0,4,false);
        ROW(0x413F455Du);put(0x424f4b08,0,4,false);
        ROW(0x413F4567u);put(0x424f4b0c,0,4,false);
        ROW(0x413F4571u);cpu.push_word(0x412e8b30);
        ROW(0x413F4576u);invoke(0x413F4576,Algorithm::Atexit);
        ROW(0x413F457Bu);add(R::Esp,4);
        ROW(0x413F457Eu);cpu.push_word(0x424b1c50);
        ROW(0x413F4583u);invoke(0x413F4583,Algorithm::Footer);
        ROW(0x413F4588u);add(R::Esp,4);
        ROW(0x413F458Bu);goto L413F44C6;
        // FC_HISTORY_SHARED_NATIVE_BODY
#undef ROW
    }
};
}
void prepare_candidate_history_entry_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistorySharedNativeComponents& c){HistorySource(call,cpu,fp,flags,c).run();}
void prepare_candidate_history_entry_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistorySourceNativeComponents& c){HistorySource(call,cpu,fp,flags,c.common,&c).run();}
void prepare_candidate_history_entry_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryConnectedNativeComponents& c){HistorySource(call,cpu,fp,flags,c.common,nullptr,&c).run();}
void prepare_candidate_history_entry_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryConnectedNativeComponents& c,NativeFmodSharedNativeComponents& fmod){HistorySource(call,cpu,fp,flags,c.common,nullptr,&c,&fmod).run();}

}
