#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_ACTOR_RESOURCE_NATIVE_TRACE
#define FC_ACTOR_RESOURCE_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
class ActorResourceSource {
    CandidateNativeCallBoundary parent;CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;CandidateActorResourceNativeComponents& c;U resource_table{};
    U g(R r){return cpu.reg(r).read();}void set(R r,U value){cpu.define_register(r,value);}
    U load(U a,U count=4,bool stack=false){const auto b=stack?cpu.read_stack_bytes(a,count):cpu.storage().read_bytes(a,count);
        if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("actor resource short current integer");U value=0;for(U n=0;n<count;++n)value|=U(b[n])<<(8*n);return value;}
    void put(U a,U value,bool stack=false){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(value>>(8*n));if(stack)cpu.write_stack_bytes(a,b);else cpu.storage().write_bytes(a,b);}
    void arithmetic(U a,U b,U out,bool addition){const bool cf=addition?W(a)+b>0xFFFFFFFFull:a<b,of=addition?((~(a^b)&(a^out)&0x80000000u)!=0):(((a^b)&(a^out)&0x80000000u)!=0);
        flags.apply({0x8D5,(cf?1u:0u)|(of?0x800u:0u)|(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0});}
    void compare(U a,U b){arithmetic(a,b,a-b,false);}
    void add(R r,U b){const U a=g(r),out=a+b;set(r,out);arithmetic(a,b,out,true);}
    void add_memory(R r,U address){const U a=g(r),b=load(address),out=a+b;set(r,out);arithmetic(a,b,out,true);}
    void sub(R r,U b){const U a=g(r),out=a-b;set(r,out);arithmetic(a,b,out,false);}
    void rotate(R r,U count,bool left){const U before=g(r),out=left?std::rotl(before,int(count)):std::rotr(before,int(count));set(r,out);
        const U carry=left?(out&1u):(out>>31);if(count==1){const U of=left?((out>>31)^carry):((out>>31)^((out>>30)&1u));flags.apply({0x801,carry|(of<<11),0});}else flags.apply({1,carry,0x800});}
    bool equal(){return flags.read(0x40)!=0;}bool above(){return flags.read(0x41)==0;}
    bool greater(){const U f=flags.read(0x8C0);return !(f&0x40)&&bool(f&0x80)==bool(f&0x800);}
    enum class Algorithm{Virtual,Header,Footer,Atexit,Property};
    void invoke(U site,Algorithm operation){
        const U target=operation==Algorithm::Virtual?g(R::Edx):0;
        const auto call=cpu.begin_call(site,operation==Algorithm::Virtual?2u:5u);
        if(operation==Algorithm::Property){lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);return;}
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);const auto& incoming=joint.context().entry_fp;
        switch(operation){case Algorithm::Virtual:c.effects.resource_virtual08_from_target(entry,incoming,resource_table,target);break;
        case Algorithm::Header:c.crt.thread_header_41da7c6a(entry,incoming);break;case Algorithm::Footer:c.crt.thread_footer_41da7ce4(entry,incoming);break;
        case Algorithm::Atexit:c.effects.register_atexit_41da7e9b(entry,incoming);break;case Algorithm::Property:break;}joint.complete();
    }
public:
    ActorResourceSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,
        CandidateNativeConditionState& flags,CandidateActorResourceNativeComponents& c):parent(p),cpu(cpu),fp(fp),flags(flags),c(c){(void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("actor resource entry ESP differs from issued CALL");}
    void run(){
#define ROW(va) FC_ACTOR_RESOURCE_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x41B68FE0u);cpu.push_word(g(R::Ebp));
        ROW(0x41B68FE1u);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x41B68FE3u);cpu.push_word(g(R::Ebx));
        ROW(0x41B68FE4u);cpu.push_word(g(R::Edi));
        ROW(0x41B68FE5u);cpu.push_word(g(R::Esi));
        ROW(0x41B68FE6u);sub(R::Esp,0x1c);
        ROW(0x41B68FE9u);put(g(R::Ebp)-0x1c,g(R::Esp),true);
        ROW(0x41B68FECu);put(g(R::Ebp)-0x10,0xffffffff,true);
        ROW(0x41B68FF3u);set(R::Eax,g(R::Ebp)-0x18);
        ROW(0x41B68FF6u);put(g(R::Ebp)-0x14,0x41b72900,true);
        ROW(0x41B68FFDu);set(R::Edx,cpu.exception_chain_head());
        ROW(0x41B69004u);put(g(R::Ebp)-0x18,g(R::Edx),true);
        ROW(0x41B69007u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x41B6900Du);set(R::Eax,c.common.peb_object());
        ROW(0x41B69013u);set(R::Edx,load(g(R::Eax)+0xa8,4,false));
        ROW(0x41B69019u);add_memory(R::Edx,g(R::Eax)+0xa4);
        ROW(0x41B6901Fu);add_memory(R::Edx,g(R::Eax)+0xb8);
        ROW(0x41B69025u);add_memory(R::Edx,g(R::Eax)+0xbc);
        ROW(0x41B6902Bu);add_memory(R::Edx,g(R::Eax)+0x64);
        ROW(0x41B6902Eu);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x41B69030u);set(R::Eax,0x47b43c70);
        ROW(0x41B69035u);rotate(R::Eax,0xf,true);
        ROW(0x41B69038u);add(R::Eax,0x69c3cea4);
        ROW(0x41B6903Du);rotate(R::Eax,1,false);
        ROW(0x41B69040u);rotate(R::Eax,0x1e,false);
        ROW(0x41B69043u);add(R::Eax,0x6ff69791);
        ROW(0x41B69048u);rotate(R::Eax,8,true);
        ROW(0x41B6904Bu);add(R::Eax,0x118371a1);
        ROW(0x41B69050u);/* successful-wrapper NOP */
        ROW(0x41B69051u);/* successful-wrapper NOP */
        ROW(0x41B69052u);/* successful-wrapper NOP */
        ROW(0x41B69053u);put(g(R::Ebp)-0x20,g(R::Eax),true);
        ROW(0x41B69056u);{const U left=load(g(R::Ebp)-0x20,4,true),right=g(R::Edx);compare(left,right);}
        ROW(0x41B69059u);if(equal())goto L41B6908B;throw UnsupportedCandidateNativeAbiPath("actor resource checksum enters opaque alternative");
    L41B6908B:
        ROW(0x41B6908Bu);set(R::Eax,c.operands.instruction_operand_word(0x41B6908C));
        ROW(0x41B69090u);/* successful-wrapper NOP */
        ROW(0x41B69091u);/* successful-wrapper NOP */
        ROW(0x41B69092u);/* successful-wrapper NOP */
        ROW(0x41B69093u);/* successful-wrapper NOP */
        ROW(0x41B69094u);/* successful-wrapper NOP */
        ROW(0x41B69095u);/* successful-wrapper NOP */
        ROW(0x41B69096u);/* successful-wrapper NOP */
        ROW(0x41B69097u);/* successful-wrapper NOP */
        ROW(0x41B69098u);/* successful-wrapper NOP */
        ROW(0x41B69099u);/* successful-wrapper NOP */
        ROW(0x41B6909Au);/* successful-wrapper NOP */
        ROW(0x41B6909Bu);/* successful-wrapper NOP */
        ROW(0x41B6909Cu);/* successful-wrapper NOP */
        ROW(0x41B6909Du);/* successful-wrapper NOP */
        ROW(0x41B6909Eu);/* successful-wrapper NOP */
        ROW(0x41B6909Fu);/* successful-wrapper NOP */
        ROW(0x41B690A0u);/* successful-wrapper NOP */
        ROW(0x41B690A1u);/* successful-wrapper NOP */
        ROW(0x41B690A2u);/* successful-wrapper NOP */
        ROW(0x41B690A3u);/* successful-wrapper NOP */
        ROW(0x41B690A4u);/* successful-wrapper NOP */
        ROW(0x41B690A5u);/* successful-wrapper NOP */
        ROW(0x41B690A6u);/* successful-wrapper NOP */
        ROW(0x41B690A7u);/* successful-wrapper NOP */
        ROW(0x41B690A8u);/* successful-wrapper NOP */
        ROW(0x41B690A9u);/* successful-wrapper NOP */
        ROW(0x41B690AAu);/* successful-wrapper NOP */
        ROW(0x41B690ABu);/* successful-wrapper NOP */
        ROW(0x41B690ACu);/* successful-wrapper NOP */
        ROW(0x41B690ADu);/* successful-wrapper NOP */
        ROW(0x41B690AEu);put(g(R::Ebp)-0x20,g(R::Eax),true);
        ROW(0x41B690B1u);set(R::Edi,load(g(R::Ebp)-0x20,4,true));
        ROW(0x41B690B4u);set(R::Eax,load(0x424B03B4,4,false));
        ROW(0x41B690B9u);set(R::Ecx,load(0x42518540,4,false));
        ROW(0x41B690BFu);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B690BF));
        ROW(0x41B690C6u);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4,4,false));
        ROW(0x41B690C9u);{const U left=g(R::Eax),right=load(g(R::Ecx)+8,4,false);compare(left,right);}
        ROW(0x41B690CFu);if(greater())goto L41B690FD;
    L41B690D1:
        ROW(0x41B690D1u);set(R::Eax,load(0x424B0028,4,false));
        ROW(0x41B690D6u);{const U half=load(g(R::Eax)+g(R::Esi),2,false);set(R::Eax,(half&0x8000u)?half|0xFFFF0000u:half);}
        ROW(0x41B690DAu);set(R::Ecx,load(g(R::Edi),4,false));resource_table=g(R::Ecx);
        ROW(0x41B690DCu);set(R::Edx,load(g(R::Ecx)+8,4,false));
        ROW(0x41B690DFu);put(g(R::Ebp)-0x10,0xffffffff,true);
        ROW(0x41B690E6u);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x41B690E8u);cpu.push_word(g(R::Eax));
        ROW(0x41B690E9u);invoke(0x41B690E9,Algorithm::Virtual);
        ROW(0x41B690EBu);set(R::Ecx,load(g(R::Ebp)-0x18,4,true));
        ROW(0x41B690EEu);cpu.define_exception_chain_head(g(R::Ecx));
        ROW(0x41B690F5u);add(R::Esp,0x1c);
        ROW(0x41B690F8u);set(R::Esi,cpu.pop_word());
        ROW(0x41B690F9u);set(R::Edi,cpu.pop_word());
        ROW(0x41B690FAu);set(R::Ebx,cpu.pop_word());
        ROW(0x41B690FBu);set(R::Ebp,cpu.pop_word());
        ROW(0x41B690FCu);cpu.return_from_closed(parent.return_eip,0);return;
    L41B690FD:
        ROW(0x41B690FDu);cpu.push_word(0x424b03b4);
        ROW(0x41B69102u);invoke(0x41B69102,Algorithm::Header);
        ROW(0x41B69107u);add(R::Esp,4);
        ROW(0x41B6910Au);{const U left=load(0x424B03B4,4,false),right=0xFFFFFFFFu;compare(left,right);}
        ROW(0x41B69111u);if(!equal())goto L41B690D1;
        ROW(0x41B69113u);put(g(R::Ebp)-0x24,g(R::Edi),true);
        ROW(0x41B69116u);put(g(R::Ebp)-0x28,g(R::Esi),true);
        ROW(0x41B69119u);set(R::Eax,load(0x424B1C50,4,false));
        ROW(0x41B6911Eu);set(R::Ecx,load(0x42518540,4,false));
        ROW(0x41B69124u);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x41B69124));
        ROW(0x41B6912Bu);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4,4,false));
        ROW(0x41B6912Eu);{const U left=g(R::Eax),right=load(g(R::Ecx)+8,4,false);compare(left,right);}
        ROW(0x41B69134u);if(greater())goto L41B691A7;
    L41B69136:
        ROW(0x41B69136u);put(g(R::Ebp)-0x10,0,true);
        ROW(0x41B6913Du);set(R::Ecx,0x424f4b04);
        ROW(0x41B69142u);cpu.push_word(0);
        ROW(0x41B69144u);cpu.push_word(0xe443550a);
        ROW(0x41B69149u);cpu.push_word(0xa6703ee9);
        ROW(0x41B6914Eu);invoke(0x41B6914E,Algorithm::Property);
        ROW(0x41B69153u);set(R::Ecx,g(R::Eax)-0x12001);
        ROW(0x41B69159u);{const U left=g(R::Ecx),right=0xfffedefe;compare(left,right);}
        ROW(0x41B6915Fu);if(above())goto L41B6918A;throw UnsupportedCandidateNativeAbiPath("actor resource property offset enters opaque alternative");
    L41B6918A:
        ROW(0x41B6918Au);put(0x424B0028,g(R::Eax),false);
        ROW(0x41B6918Fu);cpu.push_word(0x424b03b4);
        ROW(0x41B69194u);invoke(0x41B69194,Algorithm::Footer);
        ROW(0x41B69199u);add(R::Esp,4);
        ROW(0x41B6919Cu);set(R::Esi,load(g(R::Ebp)-0x28,4,true));
        ROW(0x41B6919Fu);set(R::Edi,load(g(R::Ebp)-0x24,4,true));
        ROW(0x41B691A2u);goto L41B690D1;
    L41B691A7:
        ROW(0x41B691A7u);cpu.push_word(0x424b1c50);
        ROW(0x41B691ACu);invoke(0x41B691AC,Algorithm::Header);
        ROW(0x41B691B1u);add(R::Esp,4);
        ROW(0x41B691B4u);{const U left=load(0x424B1C50,4,false),right=0xFFFFFFFFu;compare(left,right);}
        ROW(0x41B691BBu);if(!equal())goto L41B69136;
        ROW(0x41B691C1u);put(0x424F4B04,0,false);
        ROW(0x41B691CBu);put(0x424F4B08,0,false);
        ROW(0x41B691D5u);put(0x424F4B0C,0,false);
        ROW(0x41B691DFu);cpu.push_word(0x412e8b30);
        ROW(0x41B691E4u);invoke(0x41B691E4,Algorithm::Atexit);
        ROW(0x41B691E9u);add(R::Esp,4);
        ROW(0x41B691ECu);cpu.push_word(0x424b1c50);
        ROW(0x41B691F1u);invoke(0x41B691F1,Algorithm::Footer);
        ROW(0x41B691F6u);add(R::Esp,4);
        ROW(0x41B691F9u);goto L41B69136;
#undef ROW
    }
};
}
void query_candidate_actor_resource_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateActorResourceNativeComponents& c){ActorResourceSource(call,cpu,fp,flags,c).run();}
}
