#include "fc/point_secondary_factor_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/candidate_property_lookup_native.hpp"
#include <array>
#include <bit>

#ifndef FC_SECONDARY_SOURCE_TRACE
#define FC_SECONDARY_SOURCE_TRACE(va,cpu,fp,flags) ((void)0)
#endif

namespace fc { namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
using Field = CandidateNativeFpField;
using Op = CandidateNativeFpOpcode;
using Kind = CandidateNativeFpOperandKind;
constexpr U CF=1, PF=4, AF=0x10, ZF=0x40, SF=0x80, OF=0x800, All=0x8D5;

class SecondarySource {
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateEntryStateNativeData& data;
    CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& effects;
    WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& backend;
    PointSecondaryFactorNativeOrigins origins;

    U g(R r) { return cpu.reg(r).read(); }
    void set(R r,U value) { cpu.define_register(r,value); }
    [[noreturn]] static void unsupported(const char* reason) {
        throw UnsupportedCandidateNativeAbiPath(reason);
    }
    U load(U address,U width=4,bool stack=false) {
        const auto bytes=stack?cpu.read_stack_bytes(address,width):cpu.storage().read_bytes(address,width);
        if(bytes.size()!=width) unsupported("secondary short source read");
        U value=0;
        for(U n=0;n<width;++n) value|=U(bytes[n])<<(8*n);
        return value;
    }
    void store(U address,U value,bool stack=false) {
        std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<4;++n) bytes[n]=static_cast<std::uint8_t>(value>>(8*n));
        if(stack) cpu.write_stack_bytes(address,bytes);
        else cpu.storage().write_bytes(address,bytes);
    }
    void arithmetic(U left,U right,U result,bool addition,U width=32) {
        const U mask=width==16?0xFFFFu:0xFFFFFFFFu;
        const U sign=width==16?0x8000u:0x80000000u;
        left&=mask; right&=mask; result&=mask;
        const bool carry=addition?W(left)+right>mask:left<right;
        const bool overflow=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|
            ((result&sign)?SF:0)|((left^right^result)&AF)|
            ((std::popcount(result&0xFFu)%2==0)?PF:0),0});
    }
    void compare(U left,U right,U width=32) { arithmetic(left,right,left-right,false,width); }
    void add(R r,U value) { const U before=g(r),after=before+value;set(r,after);arithmetic(before,value,after,true); }
    void sub(R r,U value) { const U before=g(r),after=before-value;set(r,after);arithmetic(before,value,after,false); }
    bool equal() { return flags.read(ZF)!=0; }
    bool greater() { const U f=flags.read(ZF|SF|OF);return !(f&ZF)&&bool(f&SF)==bool(f&OF); }
    bool above() { return flags.read(CF|ZF)==0; }
    static CandidateNativeFpFieldKey xmm(U index) { return {Field::XmmRegister,static_cast<std::uint8_t>(index)}; }
    CandidateNativeFpBytes capture(U address,bool stack) {
        const auto bytes=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(bytes.size()!=4) unsupported("secondary short FP operand");
        CandidateNativeFpBytes result{};result.size=4;
        for(U n=0;n<4;++n) result.bytes[n]=bytes[n];
        return result;
    }
    void scalar_load(U address,U destination,bool stack=false) {
        const auto low=capture(address,stack);
        std::array<std::uint8_t,16> value{};
        for(U n=0;n<4;++n) value[n]=low.bytes[n];
        fp.write_field(xmm(destination),0,value);
    }
    void scalar_store(U address,U source) {
        const auto value=fp.read_field(xmm(source),0,4);
        cpu.write_stack_bytes(address,{value.bytes.data(),4});
    }
    void numeric(U site,Op opcode,U destination,U address,bool stack=false) {
        CandidateNativeFpInstruction request{};
        request.opcode=opcode;request.origin.evidence_instruction=site;
        request.xmm_destination=static_cast<std::uint8_t>(destination);
        request.operand_kind=Kind::CapturedMemory;
        request.captured_operand=capture(address,stack);
        request.origin.memory_token=address;
        if(opcode==Op::Cvtsi2ss) request.operand_kind=Kind::CapturedSigned32;
        if(opcode==Op::Fld32) {
            request.origin=origins.direct_result_load;request.origin.evidence_instruction=site;request.origin.memory_token=address;
        }
        auto prepared=fp.prepare_instruction(request,backend,flags);
        const auto completion=prepared.completion();fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)
            unsupported("secondary numeric exception delivered; native OS continuation unavailable");
    }
    enum class External { Header,Footer,Atexit };
    void invoke(External algorithm,U site) {
        const auto child=cpu.begin_call(site,5);
        CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(child,cpu);
        const auto& incoming=joint.context().entry_fp;
        if(algorithm==External::Header) crt.thread_header_41da7c6a(entry,incoming);
        else if(algorithm==External::Footer) crt.thread_footer_41da7ce4(entry,incoming);
        else effects.register_atexit_41da7e9b(entry,incoming);
        joint.complete();
    }
public:
    SecondarySource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& conditions,
        CandidateEntryStateNativeData& d,CandidateResourceCrtNativeEffects& r,
        PointScalarArmorNativeEffects& e,WrapperInstructionOperands& o,
        CandidateNativeFpInstructionBackend& n,PointSecondaryFactorNativeOrigins i)
        :parent(p),cpu(c),fp(f),flags(conditions),data(d),crt(r),effects(e),operands(o),backend(n),origins(i) {
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp) unsupported("secondary entry ESP differs from issued CALL");
    }
    void run() {
#define ROW(va) FC_SECONDARY_SOURCE_TRACE(va,cpu,fp,flags)
        ROW(0x4148C720u);cpu.push_word(g(R::Ebp));
        ROW(0x4148C721u);cpu.reg(R::Ebp)=cpu.reg(R::Esp);
        ROW(0x4148C723u);cpu.push_word(g(R::Ebx));
        ROW(0x4148C724u);cpu.push_word(g(R::Edi));
        ROW(0x4148C725u);cpu.push_word(g(R::Esi));
        ROW(0x4148C726u);sub(R::Esp,0x20);
        ROW(0x4148C729u);store(g(R::Ebp)-0x1C,g(R::Esp),true);
        ROW(0x4148C72Cu);store(g(R::Ebp)-0x10,0xFFFFFFFF,true);
        ROW(0x4148C733u);set(R::Eax,g(R::Ebp)-0x18);
        ROW(0x4148C736u);store(g(R::Ebp)-0x14,0x414B4920,true);
        ROW(0x4148C73Du);set(R::Edx,cpu.exception_chain_head());
        ROW(0x4148C744u);store(g(R::Ebp)-0x18,g(R::Edx),true);
        ROW(0x4148C747u);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x4148C74Du);set(R::Eax,load(0x42505204));
        ROW(0x4148C752u);numeric(0x4148C752,Op::Cvtsi2ss,1,g(R::Eax)+0xF0);
        ROW(0x4148C75Au);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x4148C75Cu);set(R::Edi,load(0x425051E0));
        ROW(0x4148C762u);set(R::Eax,load(0x424B03B4));
        ROW(0x4148C767u);set(R::Ecx,load(0x42518540));
        ROW(0x4148C76Du);set(R::Edx,data.tls_array_word_for_fs2c_load(0x4148C76D));
        ROW(0x4148C774u);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x4148C777u);{const U left=g(R::Eax);const U right=load(g(R::Ecx)+8);compare(left,right);}
        ROW(0x4148C77Du);if(greater()) goto initialize_offset;
    read_kind:
        ROW(0x4148C77Fu);set(R::Eax,load(0x424B0028));
        ROW(0x4148C784u);compare(load(g(R::Eax)+g(R::Edi),2),0x1F,16);
        ROW(0x4148C789u);if(!equal()) goto adjust;
        ROW(0x4148C78Bu);set(R::Eax,load(g(R::Ebp)-0x18,4,true));
        ROW(0x4148C78Eu);cpu.define_exception_chain_head(g(R::Eax));
        ROW(0x4148C794u);scalar_store(g(R::Ebp)-0x2C,1);
        ROW(0x4148C799u);numeric(0x4148C799,Op::Fld32,0,g(R::Ebp)-0x2C,true);
        ROW(0x4148C79Cu);goto finish;
    adjust:
        ROW(0x4148C79Eu);set(R::Eax,load(g(R::Ebp)+8,4,true));
        ROW(0x4148C7A1u);set(R::Ecx,load(0x42505204));
        ROW(0x4148C7A7u);scalar_load(g(R::Ecx)+0xF8,0);
        ROW(0x4148C7AFu);numeric(0x4148C7AF,Op::Mulss,1,g(R::Esi)+g(R::Eax)*4+0x20);
        ROW(0x4148C7B5u);set(R::Ecx,load(g(R::Esi)));
        ROW(0x4148C7B7u);store(g(R::Ebp)-0x10,0xFFFFFFFF,true);
        ROW(0x4148C7BEu);sub(R::Esp,0x10);
        ROW(0x4148C7C1u);store(g(R::Esp)+0xC,g(R::Eax),true);
        ROW(0x4148C7C5u);scalar_store(g(R::Esp)+8,0);
        ROW(0x4148C7CBu);scalar_store(g(R::Esp)+4,1);
        ROW(0x4148C7D1u);store(g(R::Esp),g(R::Ecx),true);
        ROW(0x4148C7D4u);{
            const auto child=cpu.begin_call(0x4148C7D4,5);
            adjust_point_scalar_41370d00_with_abi_ordinary(child,cpu,fp,flags,data,crt,effects,operands,backend,origins.adjusted_result_load);
        }
        ROW(0x4148C7D9u);add(R::Esp,0x10);
        ROW(0x4148C7DCu);set(R::Eax,load(g(R::Ebp)-0x18,4,true));
        ROW(0x4148C7DFu);cpu.define_exception_chain_head(g(R::Eax));
    finish:
        ROW(0x4148C7E5u);add(R::Esp,0x20);
        ROW(0x4148C7E8u);set(R::Esi,cpu.pop_word());
        ROW(0x4148C7E9u);set(R::Edi,cpu.pop_word());
        ROW(0x4148C7EAu);set(R::Ebx,cpu.pop_word());
        ROW(0x4148C7EBu);set(R::Ebp,cpu.pop_word());
        ROW(0x4148C7ECu);cpu.return_from_closed(parent.return_eip,4);return;
    initialize_offset:
        ROW(0x4148C7EFu);cpu.push_word(0x424B03B4);
        ROW(0x4148C7F4u);scalar_store(g(R::Ebp)-0x20,1);
        ROW(0x4148C7F9u);invoke(External::Header,0x4148C7F9);
        ROW(0x4148C7FEu);scalar_load(g(R::Ebp)-0x20,1,true);
        ROW(0x4148C803u);add(R::Esp,4);
        ROW(0x4148C806u);compare(load(0x424B03B4),0xFFFFFFFF);
        ROW(0x4148C80Du);if(!equal()) goto read_kind;
        ROW(0x4148C813u);store(g(R::Ebp)-0x24,g(R::Edi),true);
        ROW(0x4148C816u);store(g(R::Ebp)-0x28,g(R::Esi),true);
        ROW(0x4148C819u);set(R::Eax,load(0x424B1C50));
        ROW(0x4148C81Eu);set(R::Ecx,load(0x42518540));
        ROW(0x4148C824u);set(R::Edx,data.tls_array_word_for_fs2c_load(0x4148C824));
        ROW(0x4148C82Bu);set(R::Ecx,load(g(R::Edx)+g(R::Ecx)*4));
        ROW(0x4148C82Eu);{const U left=g(R::Eax);const U right=load(g(R::Ecx)+8);compare(left,right);}
        ROW(0x4148C834u);if(greater()) goto initialize_table;
    lookup:
        ROW(0x4148C836u);store(g(R::Ebp)-0x10,0,true);
        ROW(0x4148C83Du);set(R::Ecx,0x424F4B04);
        ROW(0x4148C842u);cpu.push_word(0);
        ROW(0x4148C844u);cpu.push_word(0xE443550A);
        ROW(0x4148C849u);cpu.push_word(0xA6703EE9);
        ROW(0x4148C84Eu);{
            const auto child=cpu.begin_call(0x4148C84E,5);
            lookup_property_41b89800_with_abi_ordinary(child,cpu,flags);
        }
        ROW(0x4148C853u);set(R::Ecx,g(R::Eax)-0x12001);
        ROW(0x4148C859u);compare(g(R::Ecx),0xFFFEDEFE);
        ROW(0x4148C85Fu);if(!above()) unsupported("secondary offset guard opaque alternative");
        ROW(0x4148C877u);store(0x424B0028,g(R::Eax));
        ROW(0x4148C87Cu);cpu.push_word(0x424B03B4);
        ROW(0x4148C881u);invoke(External::Footer,0x4148C881);
        ROW(0x4148C886u);add(R::Esp,4);
        ROW(0x4148C889u);scalar_load(g(R::Ebp)-0x20,1,true);
        ROW(0x4148C88Eu);set(R::Esi,load(g(R::Ebp)-0x28,4,true));
        ROW(0x4148C891u);set(R::Edi,load(g(R::Ebp)-0x24,4,true));
        ROW(0x4148C894u);goto read_kind;
    initialize_table:
        ROW(0x4148C899u);cpu.push_word(0x424B1C50);
        ROW(0x4148C89Eu);invoke(External::Header,0x4148C89E);
        ROW(0x4148C8A3u);add(R::Esp,4);
        ROW(0x4148C8A6u);compare(load(0x424B1C50),0xFFFFFFFF);
        ROW(0x4148C8ADu);if(!equal()) goto lookup;
        ROW(0x4148C8AFu);store(0x424F4B04,0);
        ROW(0x4148C8B9u);store(0x424F4B08,0);
        ROW(0x4148C8C3u);store(0x424F4B0C,0);
        ROW(0x4148C8CDu);cpu.push_word(0x412E8B30);
        ROW(0x4148C8D2u);invoke(External::Atexit,0x4148C8D2);
        ROW(0x4148C8D7u);add(R::Esp,4);
        ROW(0x4148C8DAu);cpu.push_word(0x424B1C50);
        ROW(0x4148C8DFu);invoke(External::Footer,0x4148C8DF);
        ROW(0x4148C8E4u);add(R::Esp,4);
        ROW(0x4148C8E7u);goto lookup;
#undef ROW
    }
};
}
void secondary_factor_4148c720_with_abi_ordinary(const CandidateNativeCallBoundary& parent,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,
    PointScalarArmorNativeEffects& effects,WrapperInstructionOperands& operands,
    CandidateNativeFpInstructionBackend& backend,PointSecondaryFactorNativeOrigins origins) {
    SecondarySource(parent,cpu,fp,flags,data,crt,effects,operands,backend,origins).run();
}
}
