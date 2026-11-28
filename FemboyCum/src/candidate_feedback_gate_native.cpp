#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include <array>
#include <bit>

#ifndef FC_FEEDBACK_GATE_SOURCE_TRACE
#define FC_FEEDBACK_GATE_SOURCE_TRACE(va,cpu,fp,flags) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;

class GateSource {
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& effects;

    [[noreturn]] static void unsupported(const char* reason) {
        throw UnsupportedCandidateNativeAbiPath(reason);
    }
    U g(R reg) { return cpu.reg(reg).read(); }
    void set(R reg,U value) { cpu.define_register(reg,value); }
    U load(U address,U count=4,bool stack=false) {
        const auto bytes=stack?cpu.read_stack_bytes(address,count):cpu.storage().read_bytes(address,count);
        if(bytes.size()!=count) unsupported("feedback gate short source load");
        U value=0;
        for(U n=0;n<count;++n)value|=U(bytes[n])<<(n*8u);
        return value;
    }
    void store(U address,U value,bool stack=false) {
        std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<4;++n)bytes[n]=static_cast<std::uint8_t>(value>>(n*8u));
        if(stack)cpu.write_stack_bytes(address,bytes);
        else cpu.storage().write_bytes(address,bytes);
    }
    void arithmetic(U left,U right,U result,bool addition,U width=32,U borrow=0) {
        const U mask=width==8?0xFFu:0xFFFFFFFFu;
        const U sign=width==8?0x80u:0x80000000u;
        left&=mask;right&=mask;result&=mask;
        const bool carry=addition?W(left)+right>mask:W(left)<W(right)+borrow;
        const bool overflow=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        const U value=(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&sign)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0);
        flags.apply({All,value,0});
    }
    void compare(U left,U right,U width=32) { arithmetic(left,right,left-right,false,width); }
    void logical(U value) {
        flags.apply({All&~AF,(value==0?ZF:0)|((value&0x80000000u)?SF:0)|
            ((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    void add(R reg,U right) { const U left=g(reg),out=left+right;set(reg,out);arithmetic(left,right,out,true); }
    void sub(R reg,U right) { const U left=g(reg),out=left-right;set(reg,out);arithmetic(left,right,out,false); }
    bool equal() { return flags.read(ZF)!=0; }
    bool above() { return flags.read(CF|ZF)==0; }
    bool greater() { const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF); }
    enum class External {Header,Footer,Atexit};
    void invoke(External algorithm,U site) {
        const auto child=cpu.begin_call(site,5);
        CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(child,cpu);
        const auto& incoming=joint.context().entry_fp;
        if(algorithm==External::Header)crt.thread_header_41da7c6a(entry,incoming);
        else if(algorithm==External::Footer)crt.thread_footer_41da7ce4(entry,incoming);
        else effects.register_atexit_41da7e9b(entry,incoming);
        joint.complete();
    }
public:
    GateSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& condition,
        CandidateEntryStateNativeData& d,CandidateResourceCrtNativeEffects& r,
        PointScalarArmorNativeEffects& e):parent(p),cpu(c),fp(f),flags(condition),data(d),crt(r),effects(e) {
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp)unsupported("feedback gate entry ESP differs from issued CALL");
    }
    void run(bool tail) {
#define ROW(va) FC_FEEDBACK_GATE_SOURCE_TRACE(va,cpu,fp,flags)
        if(tail)goto tail_entry;
        ROW(0x41B71C70u);set(R::Eax,load(0x424F639Cu));
        ROW(0x41B71C75u);compare(load(g(R::Eax)+0x296D6u,1),1,8);
        ROW(0x41B71C7Cu);set(R::Ecx,0x296D5u);
        ROW(0x41B71C81u);{const U borrow=flags.read(CF)?1u:0u,left=g(R::Ecx),out=left-borrow;set(R::Ecx,out);arithmetic(left,0,out,false,32,borrow);}
        ROW(0x41B71C84u);compare(load(g(R::Eax)+g(R::Ecx),1),0,8);
        ROW(0x41B71C88u);if(equal())goto tail_entry;
        ROW(0x41B71C8Eu);cpu.reg(R::Eax).write_masked(0xFFu,1);
        ROW(0x41B71C90u);cpu.return_from_closed(parent.return_eip,0);return;
    tail_entry:
        ROW(0x41B6CF80u);cpu.push_word(g(R::Ebp));
        ROW(0x41B6CF81u);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x41B6CF83u);cpu.push_word(g(R::Ebx));
        ROW(0x41B6CF84u);cpu.push_word(g(R::Edi));
        ROW(0x41B6CF85u);cpu.push_word(g(R::Esi));
        ROW(0x41B6CF86u);sub(R::Esp,0x14);
        ROW(0x41B6CF89u);store(g(R::Ebp)-0x1C,g(R::Esp),true);
        ROW(0x41B6CF8Cu);store(g(R::Ebp)-0x10,0xFFFFFFFFu,true);
        ROW(0x41B6CF93u);set(R::Eax,g(R::Ebp)-0x18);
        ROW(0x41B6CF96u);store(g(R::Ebp)-0x14,0x41B73B60u,true);
        ROW(0x41B6CF9Du);set(R::Ecx,cpu.exception_chain_head());
        ROW(0x41B6CFA4u);store(g(R::Ebp)-0x18,g(R::Ecx),true);
        ROW(0x41B6CFA7u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x41B6CFADu);set(R::Eax,load(0x4223FE60u));
        ROW(0x41B6CFB2u);logical(g(R::Eax));
        ROW(0x41B6CFB4u);if(equal())goto false_result;
        ROW(0x41B6CFB6u);set(R::Esi,load(g(R::Eax)));
        ROW(0x41B6CFB8u);logical(g(R::Esi));
        ROW(0x41B6CFBAu);if(equal())goto false_result;
        ROW(0x41B6CFBCu);set(R::Eax,load(0x42502B50u));
        ROW(0x41B6CFC1u);set(R::Ecx,load(0x42518540u));
        ROW(0x41B6CFC7u);set(R::Edx,data.tls_array_word_for_fs2c_load(0x41B6CFC7u));
        ROW(0x41B6CFCEu);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x41B6CFD1u);{const U left=g(R::Eax);const U right=load(g(R::Ecx)+8);compare(left,right);}
        ROW(0x41B6CFD7u);if(greater())goto initialize;
    read_value:
        ROW(0x41B6CFD9u);set(R::Eax,load(0x42502B6Cu));
        ROW(0x41B6CFDEu);compare(load(g(R::Eax)+g(R::Esi),1),0,8);
        ROW(0x41B6CFE2u);cpu.reg(R::Eax).write_masked(0xFFu,equal()?0u:1u);
        ROW(0x41B6CFE5u);goto finish;
    false_result:
        ROW(0x41B6CFE7u);set(R::Eax,0);logical(0);
    finish:
        ROW(0x41B6CFE9u);set(R::Ecx,load(g(R::Ebp)-0x18,4,true));
        ROW(0x41B6CFECu);cpu.define_exception_chain_head(g(R::Ecx));
        ROW(0x41B6CFF3u);add(R::Esp,0x14);
        ROW(0x41B6CFF6u);set(R::Esi,cpu.pop_word());
        ROW(0x41B6CFF7u);set(R::Edi,cpu.pop_word());
        ROW(0x41B6CFF8u);set(R::Ebx,cpu.pop_word());
        ROW(0x41B6CFF9u);set(R::Ebp,cpu.pop_word());
        ROW(0x41B6CFFAu);cpu.return_from_closed(parent.return_eip,0);return;
    initialize:
        ROW(0x41B6CFFBu);cpu.push_word(0x42502B50u);
        ROW(0x41B6D000u);invoke(External::Header,0x41B6D000u);
        ROW(0x41B6D005u);add(R::Esp,4);
        ROW(0x41B6D008u);compare(load(0x42502B50u),0xFFFFFFFFu);
        ROW(0x41B6D00Fu);if(!equal())goto read_value;
        ROW(0x41B6D011u);store(g(R::Ebp)-0x20,g(R::Esi),true);
        ROW(0x41B6D014u);set(R::Eax,load(0x424B1C50u));
        ROW(0x41B6D019u);set(R::Ecx,load(0x42518540u));
        ROW(0x41B6D01Fu);set(R::Edx,data.tls_array_word_for_fs2c_load(0x41B6D01Fu));
        ROW(0x41B6D026u);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x41B6D029u);{const U left=g(R::Eax);const U right=load(g(R::Ecx)+8);compare(left,right);}
        ROW(0x41B6D02Fu);if(greater())goto initialize_table;
    lookup:
        ROW(0x41B6D031u);store(g(R::Ebp)-0x10,0,true);
        ROW(0x41B6D038u);set(R::Ecx,0x424F4B04u);
        ROW(0x41B6D03Du);cpu.push_word(0);
        ROW(0x41B6D03Fu);cpu.push_word(0x58FCC2A4u);
        ROW(0x41B6D044u);cpu.push_word(0x89B4AE59u);
        ROW(0x41B6D049u);{const auto child=cpu.begin_call(0x41B6D049u,5);lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);}
        ROW(0x41B6D04Eu);set(R::Ecx,g(R::Eax)-0x12001u);
        ROW(0x41B6D054u);compare(g(R::Ecx),0xFFFEDEFEu);
        ROW(0x41B6D05Au);if(!above())unsupported("feedback gate opaque property-offset alternative");
        ROW(0x41B6D071u);store(0x42502B6Cu,g(R::Eax));
        ROW(0x41B6D076u);cpu.push_word(0x42502B50u);
        ROW(0x41B6D07Bu);invoke(External::Footer,0x41B6D07Bu);
        ROW(0x41B6D080u);add(R::Esp,4);
        ROW(0x41B6D083u);set(R::Esi,load(g(R::Ebp)-0x20,4,true));
        ROW(0x41B6D086u);goto read_value;
    initialize_table:
        ROW(0x41B6D08Bu);cpu.push_word(0x424B1C50u);
        ROW(0x41B6D090u);invoke(External::Header,0x41B6D090u);
        ROW(0x41B6D095u);add(R::Esp,4);
        ROW(0x41B6D098u);compare(load(0x424B1C50u),0xFFFFFFFFu);
        ROW(0x41B6D09Fu);if(!equal())goto lookup;
        ROW(0x41B6D0A1u);store(0x424F4B04u,0);
        ROW(0x41B6D0ABu);store(0x424F4B08u,0);
        ROW(0x41B6D0B5u);store(0x424F4B0Cu,0);
        ROW(0x41B6D0BFu);cpu.push_word(0x412E8B30u);
        ROW(0x41B6D0C4u);invoke(External::Atexit,0x41B6D0C4u);
        ROW(0x41B6D0C9u);add(R::Esp,4);
        ROW(0x41B6D0CCu);cpu.push_word(0x424B1C50u);
        ROW(0x41B6D0D1u);invoke(External::Footer,0x41B6D0D1u);
        ROW(0x41B6D0D6u);add(R::Esp,4);
        ROW(0x41B6D0D9u);goto lookup;
#undef ROW
    }
};
} // namespace

void candidate_feedback_gate_41b71c70_with_abi_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,
    PointScalarArmorNativeEffects& effects) {
    GateSource(call,cpu,fp,flags,data,crt,effects).run(false);
}
void candidate_feedback_property_gate_41b6cf80_with_abi_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,
    PointScalarArmorNativeEffects& effects) {
    GateSource(call,cpu,fp,flags,data,crt,effects).run(true);
}
} // namespace fc
