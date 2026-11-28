#include "fc/candidate_history_time_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include <array>
#include <bit>
#ifndef FC_HISTORY_TIME_SHARED_NATIVE_TRACE
#define FC_HISTORY_TIME_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
class HistoryTimeSource {
    using U = std::uint32_t;
    using R = CandidateNativeRegister;
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateHistoryTimeSharedNativeComponents& c;
    U g(R r) { return cpu.reg(r).read(); }
    void set(R r,U v) { cpu.define_register(r,v); }
    U load(U a,bool stack=false) {
        const auto b=stack?cpu.read_stack_bytes(a,4):cpu.storage().read_bytes(a,4);
        if(b.size()!=4)throw UnsupportedCandidateNativeAbiPath("time short current DWORD");
        U v=0;for(U n=0;n<4;++n)v|=U(b[n])<<(n*8);return v;
    }
    void put(U a,U v,bool stack=false) {
        std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(v>>(n*8));
        if(stack)cpu.write_stack_bytes(a,b);else cpu.storage().write_bytes(a,b);
    }
    void arithmetic(U a,U b,U out,bool add) {
        const bool carry=add?std::uint64_t(a)+b>0xFFFFFFFFull:a<b;
        const bool overflow=add?((~(a^b)&(a^out)&0x80000000u)!=0):(((a^b)&(a^out)&0x80000000u)!=0);
        flags.apply({0x8D5,(carry?1u:0u)|(overflow?0x800u:0u)|(out==0?0x40u:0u)|
            ((out&0x80000000u)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0});
    }
    void adjust(R r,U b,bool add=true) {const U a=g(r),out=add?a+b:a-b;set(r,out);arithmetic(a,b,out,add);}
    void cmp(U a,U b) {arithmetic(a,b,a-b,false);}
    void test(U v) {flags.apply({0x8C5,(v==0?0x40u:0u)|((v&0x80000000u)?0x80u:0u)|((std::popcount(v&0xFFu)%2==0)?4u:0u),0x10});}
    bool equal() {return flags.read(0x40)!=0;}
    bool above() {return flags.read(0x41)==0;}
    bool greater() {const U f=flags.read(0x8C0);return !(f&0x40)&&bool(f&0x80)==bool(f&0x800);}
    enum class Child {Entity,Controller,Property,Header,Footer,Atexit};
    void invoke(U site,Child which) {
        const auto call=cpu.begin_call(site,5);
        if(which==Child::Entity) {query_candidate_entity_handle_with_shared_fp_baseline_ordinary(call,cpu,fp,flags,c.common,c.entity,c.operands);return;}
        if(which==Child::Property) {lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);return;}
        CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(call,cpu);
        const auto& before=joint.context().entry_fp;
        switch(which) {
        case Child::Controller:c.effects.controller_414f2a50(entry,before);break;
        case Child::Header:c.crt.thread_header_41da7c6a(entry,before);break;
        case Child::Footer:c.crt.thread_footer_41da7ce4(entry,before);break;
        case Child::Atexit:c.effects.register_atexit_41da7e9b(entry,before);break;
        case Child::Entity:case Child::Property:break;
        }
        joint.complete();
    }
public:
    HistoryTimeSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryTimeSharedNativeComponents& c)
        :parent(call),cpu(cpu),fp(fp),flags(flags),c(c) {
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("time entry ESP differs from issued CALL");
    }
    void run() {
#define ROW(va) FC_HISTORY_TIME_SHARED_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x414F2D80u);cpu.push_word(g(R::Ebp));
        ROW(0x414F2D81u);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x414F2D83u);cpu.push_word(g(R::Ebx));
        ROW(0x414F2D84u);cpu.push_word(g(R::Edi));
        ROW(0x414F2D85u);cpu.push_word(g(R::Esi));
        ROW(0x414F2D86u);adjust(R::Esp,0x14,false);
        ROW(0x414F2D89u);put(g(R::Ebp)-0x1C,g(R::Esp),true);
        ROW(0x414F2D8Cu);put(g(R::Ebp)-0x10,0xFFFFFFFF,true);
        ROW(0x414F2D93u);set(R::Eax,g(R::Ebp)-0x18);
        ROW(0x414F2D96u);put(g(R::Ebp)-0x14,0x414E1800,true);
        ROW(0x414F2D9Du);set(R::Ecx,cpu.exception_chain_head());
        ROW(0x414F2DA4u);put(g(R::Ebp)-0x18,g(R::Ecx),true);
        ROW(0x414F2DA7u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x414F2DADu);set(R::Eax,load(0x424AFD68));
        ROW(0x414F2DB2u);set(R::Esi,load(g(R::Eax)));
        ROW(0x414F2DB4u);test(g(R::Esi));
        ROW(0x414F2DB6u);if(equal())goto L414F2DF5;
        ROW(0x414F2DB8u);cmp(g(R::Esi),0x3FFFF);
        ROW(0x414F2DBEu);if(!above())throw UnsupportedCandidateNativeAbiPath("time local pointer reached opaque alternative");
    L414F2DF5:
        ROW(0x414F2DF5u);set(R::Eax,load(0x424FD7A8));
        ROW(0x414F2DFAu);set(R::Ecx,load(0x42518540));
        ROW(0x414F2E00u);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x414F2E00));
        ROW(0x414F2E07u);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x414F2E0Au);cmp(g(R::Eax),load(g(R::Ecx)+8));
        ROW(0x414F2E10u);if(greater())goto L414F2E44;
    L414F2E12:
        ROW(0x414F2E12u);{const U a=g(R::Esi),b=load(0x424B0020),out=a+b;set(R::Esi,out);arithmetic(a,b,out,true);}
        ROW(0x414F2E18u);put(g(R::Ebp)-0x10,0xFFFFFFFF,true);
        ROW(0x414F2E1Fu);cpu.reg(R::Ecx)=cpu.reg(R::Esi);
        ROW(0x414F2E21u);invoke(0x414F2E21,Child::Entity);
        ROW(0x414F2E26u);adjust(R::Esp,4,false);
        ROW(0x414F2E29u);cpu.push_word(g(R::Eax));
        ROW(0x414F2E2Au);invoke(0x414F2E2A,Child::Controller);
        ROW(0x414F2E2Fu);adjust(R::Esp,8);
        ROW(0x414F2E32u);set(R::Ecx,load(g(R::Ebp)-0x18,true));
        ROW(0x414F2E35u);cpu.define_exception_chain_head(g(R::Ecx));
        ROW(0x414F2E3Cu);adjust(R::Esp,0x14);
        ROW(0x414F2E3Fu);set(R::Esi,cpu.pop_word());
        ROW(0x414F2E40u);set(R::Edi,cpu.pop_word());
        ROW(0x414F2E41u);set(R::Ebx,cpu.pop_word());
        ROW(0x414F2E42u);set(R::Ebp,cpu.pop_word());
        ROW(0x414F2E43u);cpu.return_from_closed(parent.return_eip,0);return;
    L414F2E44:
        ROW(0x414F2E44u);cpu.push_word(0x424FD7A8);
        ROW(0x414F2E49u);invoke(0x414F2E49,Child::Header);
        ROW(0x414F2E4Eu);adjust(R::Esp,4);
        ROW(0x414F2E51u);cmp(load(0x424FD7A8),0xFFFFFFFF);
        ROW(0x414F2E58u);if(!equal())goto L414F2E12;
        ROW(0x414F2E5Au);put(g(R::Ebp)-0x20,g(R::Esi),true);
        ROW(0x414F2E5Du);set(R::Eax,load(0x424B1C50));
        ROW(0x414F2E62u);set(R::Ecx,load(0x42518540));
        ROW(0x414F2E68u);set(R::Edx,c.data.tls_array_word_for_fs2c_load(0x414F2E68));
        ROW(0x414F2E6Fu);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x414F2E72u);cmp(g(R::Eax),load(g(R::Ecx)+8));
        ROW(0x414F2E78u);if(greater())goto L414F2EE3;
    L414F2E7A:
        ROW(0x414F2E7Au);put(g(R::Ebp)-0x10,0,true);
        ROW(0x414F2E81u);set(R::Ecx,0x424F4B04);
        ROW(0x414F2E86u);cpu.push_word(0);
        ROW(0x414F2E88u);cpu.push_word(0x0DD6C43F);
        ROW(0x414F2E8Du);cpu.push_word(0xBC62981A);
        ROW(0x414F2E92u);invoke(0x414F2E92,Child::Property);
        ROW(0x414F2E97u);set(R::Ecx,g(R::Eax)-0x12001);
        ROW(0x414F2E9Du);cmp(g(R::Ecx),0xFFFEDEFE);
        ROW(0x414F2EA3u);if(!above())throw UnsupportedCandidateNativeAbiPath("time property offset reached opaque alternative");
        ROW(0x414F2EC9u);put(0x424B0020,g(R::Eax));
        ROW(0x414F2ECEu);cpu.push_word(0x424FD7A8);
        ROW(0x414F2ED3u);invoke(0x414F2ED3,Child::Footer);
        ROW(0x414F2ED8u);adjust(R::Esp,4);
        ROW(0x414F2EDBu);set(R::Esi,load(g(R::Ebp)-0x20,true));
        ROW(0x414F2EDEu);goto L414F2E12;
    L414F2EE3:
        ROW(0x414F2EE3u);cpu.push_word(0x424B1C50);
        ROW(0x414F2EE8u);invoke(0x414F2EE8,Child::Header);
        ROW(0x414F2EEDu);adjust(R::Esp,4);
        ROW(0x414F2EF0u);cmp(load(0x424B1C50),0xFFFFFFFF);
        ROW(0x414F2EF7u);if(!equal())goto L414F2E7A;
        ROW(0x414F2EF9u);put(0x424F4B04,0);
        ROW(0x414F2F03u);put(0x424F4B08,0);
        ROW(0x414F2F0Du);put(0x424F4B0C,0);
        ROW(0x414F2F17u);cpu.push_word(0x412E8B30);
        ROW(0x414F2F1Cu);invoke(0x414F2F1C,Child::Atexit);
        ROW(0x414F2F21u);adjust(R::Esp,4);
        ROW(0x414F2F24u);cpu.push_word(0x424B1C50);
        ROW(0x414F2F29u);invoke(0x414F2F29,Child::Footer);
        ROW(0x414F2F2Eu);adjust(R::Esp,4);
        ROW(0x414F2F31u);goto L414F2E7A;
#undef ROW
    }
};
}
void candidate_history_time_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateHistoryTimeSharedNativeComponents& c) {HistoryTimeSource(call,cpu,fp,flags,c).run();}
}
