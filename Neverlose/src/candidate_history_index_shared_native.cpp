#include "fc/candidate_history_index_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/candidate_native_cookie.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include <array>
#include <bit>
#ifndef FC_HISTORY_INDEX_SHARED_NATIVE_TRACE
#define FC_HISTORY_INDEX_SHARED_NATIVE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
class HistoryIndexSource {
    using U = std::uint32_t;
    using R = CandidateNativeRegister;
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateHistoryIndexSharedNativeComponents& c;
    U g(R r) {return cpu.reg(r).read();}
    void set(R r,U v) {cpu.define_register(r,v);}
    U load(U a,U count=4,bool stack=false) {
        const auto b=stack?cpu.read_stack_bytes(a,count):cpu.storage().read_bytes(a,count);
        if(b.size()!=count)throw UnsupportedCandidateNativeAbiPath("history index short operand");
        U v=0;for(U n=0;n<count;++n)v|=U(b[n])<<(8*n);return v;
    }
    void put(U a,U v) {
        std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=std::uint8_t(v>>(8*n));cpu.write_stack_bytes(a,b);
    }
    void arithmetic(U a,U b,U out,bool addition,U width=32) {
        const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;
        a&=mask;b&=mask;out&=mask;
        const bool cf=addition?std::uint64_t(a)+b>mask:a<b;
        const bool of=addition?((~(a^b)&(a^out)&sign)!=0):(((a^b)&(a^out)&sign)!=0);
        flags.apply({0x8D5,(cf?1u:0u)|(of?0x800u:0u)|(out==0?0x40u:0u)|
            ((out&sign)?0x80u:0u)|((a^b^out)&0x10u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0});
    }
    void adjust(R r,U b,bool add=true) {const U a=g(r),out=add?a+b:a-b;set(r,out);arithmetic(a,b,out,add);}
    void compare(U a,U b,U width=32) {arithmetic(a,b,a-b,false,width);}
    void logical(U out,U width=32) {
        out&=width==8?0xFFu:0xFFFFFFFFu;const U sign=width==8?0x80u:0x80000000u;
        flags.apply({0x8C5,(out==0?0x40u:0u)|((out&sign)?0x80u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0x10});
    }
    void xor_word(R r,U v) {const U out=g(r)^v;set(r,out);logical(out);}
    void rotate(U count,bool left) {
        const U before=g(R::Eax),out=left?std::rotl(before,int(count)):std::rotr(before,int(count));set(R::Eax,out);
        const U cf=left?out&1u:out>>31,of=left?((out>>31)^cf):((out>>31)^((out>>30)&1u));
        flags.apply({count==1?0x801u:1u,cf|(count==1?(of<<11):0u),count==1?0u:0x800u});
    }
    bool equal() {return flags.read(0x40)!=0;}
public:
    HistoryIndexSource(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateHistoryIndexSharedNativeComponents& c)
        :parent(parent),cpu(cpu),fp(fp),flags(flags),c(c) {
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("history index entry ESP differs from issued CALL");
    }
    void run() {
#define ROW(va) FC_HISTORY_INDEX_SHARED_NATIVE_TRACE(va,cpu,fp,flags)
        ROW(0x413341E0u);cpu.push_word(g(R::Edi));
        ROW(0x413341E1u);cpu.push_word(g(R::Esi));
        ROW(0x413341E2u);adjust(R::Esp,0xC,false);
        ROW(0x413341E5u);set(R::Edi,load(g(R::Esp)+0x1C,4,true));
        ROW(0x413341E9u);set(R::Esi,load(g(R::Esp)+0x18,4,true));
        ROW(0x413341EDu);set(R::Eax,load(0x42262700));
        ROW(0x413341F2u);xor_word(R::Eax,g(R::Esp));
        ROW(0x413341F4u);put(g(R::Esp)+8,g(R::Eax));
        ROW(0x413341F8u);set(R::Eax,load(0x424B1C98));
        ROW(0x413341FDu);cpu.reg(R::Ecx)=cpu.reg(R::Edi);
        ROW(0x413341FFu);{const U before=g(R::Ecx),out=before<<6;set(R::Ecx,out);flags.apply({0xC5,((before>>26)&1u)|(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|((std::popcount(out&0xFFu)%2==0)?4u:0u),0x810});}
        ROW(0x41334202u);set(R::Ecx,g(R::Ecx)+g(R::Edi)*4);
        ROW(0x41334205u);compare(load(g(R::Eax)+g(R::Ecx)+8,1),0,8);
        ROW(0x4133420Au);if(equal())goto L41334219;
        ROW(0x4133420Cu);compare(load(g(R::Eax)+g(R::Ecx)+9,1),0,8);
        ROW(0x41334211u);cpu.reg(R::Eax).write_masked(0xFF,U(!equal()));
        ROW(0x41334214u);goto L413342C0;
    L41334219:
        ROW(0x41334219u);set(R::Eax,c.common.peb_object());
        ROW(0x4133421Fu);set(R::Ecx,load(g(R::Eax)+0xA8));
        ROW(0x41334225u);adjust(R::Ecx,load(g(R::Eax)+0xA4));
        ROW(0x4133422Bu);adjust(R::Ecx,load(g(R::Eax)+0xB8));
        ROW(0x41334231u);adjust(R::Ecx,load(g(R::Eax)+0xBC));
        ROW(0x41334237u);adjust(R::Ecx,load(g(R::Eax)+0x64));
        ROW(0x4133423Au);set(R::Eax,0xEF3A7364);
        ROW(0x4133423Fu);rotate(1,false);
        ROW(0x41334242u);adjust(R::Eax,0x6EDABEA1);
        ROW(0x41334247u);rotate(10,true);
        ROW(0x4133424Au);xor_word(R::Eax,0x3F72B299);
        ROW(0x4133424Fu);rotate(22,true);
        ROW(0x41334252u);/* Effective zero-count rotate preserves deferred EBX. */
        ROW(0x41334255u);rotate(8,true);
        ROW(0x41334258u);xor_word(R::Eax,0x3824FF60);
        ROW(0x4133425Du);put(g(R::Esp),g(R::Eax));
        ROW(0x41334260u);compare(load(g(R::Esp),4,true),g(R::Ecx));
        ROW(0x41334263u);if(!equal())throw UnsupportedCandidateNativeAbiPath("history index PEB guard reached opaque alternative");
        ROW(0x4133428Bu);set(R::Eax,c.operands.instruction_operand_word(0x4133428C));
        ROW(0x41334290u);ROW(0x41334291u);ROW(0x41334292u);ROW(0x41334293u);
        ROW(0x41334294u);ROW(0x41334295u);ROW(0x41334296u);ROW(0x41334297u);
        ROW(0x41334298u);ROW(0x41334299u);ROW(0x4133429Au);ROW(0x4133429Bu);
        ROW(0x4133429Cu);ROW(0x4133429Du);ROW(0x4133429Eu);ROW(0x4133429Fu);
        ROW(0x413342A0u);/* Effective zero-count rotate preserves deferred EBX. */
        ROW(0x413342A3u);ROW(0x413342A4u);ROW(0x413342A5u);ROW(0x413342A6u);ROW(0x413342A7u);
        ROW(0x413342A8u);/* Effective zero-count rotate preserves EDI. */
        ROW(0x413342ABu);ROW(0x413342ACu);ROW(0x413342ADu);
        ROW(0x413342AEu);put(g(R::Esp)+4,g(R::Eax));
        ROW(0x413342B2u);set(R::Ecx,load(g(R::Esp)+4,4,true));
        ROW(0x413342B6u);set(R::Eax,load(g(R::Ecx)));
        ROW(0x413342B8u);{const U table=g(R::Eax),target=load(table+0x30);const auto call=cpu.begin_call(0x413342B8,3);CandidateNativeOpaqueFpCall joint(call,cpu,fp,flags);CandidateNativePrimitiveEntry entry(call,cpu);c.effects.engine_virtual30_from_target(entry,joint.context().entry_fp,table,target);joint.complete();}
        ROW(0x413342BBu);compare(g(R::Eax),g(R::Edi));
        ROW(0x413342BDu);{const U f=flags.read(0x880);cpu.reg(R::Eax).write_masked(0xFF,U(bool(f&0x80)!=bool(f&0x800)));}
    L413342C0:
        ROW(0x413342C0u);{const U out=cpu.reg(R::Eax).read_masked(0xFF)^1u;cpu.reg(R::Eax).write_masked(0xFF,out);logical(out,8);}
        ROW(0x413342C2u);set(R::Eax,cpu.reg(R::Eax).read_masked(0xFF));
        ROW(0x413342C5u);adjust(R::Esi,g(R::Eax),false);
        ROW(0x413342C7u);set(R::Ecx,load(g(R::Esp)+8,4,true));
        ROW(0x413342CBu);xor_word(R::Ecx,g(R::Esp));
        ROW(0x413342CDu);{const auto call=cpu.begin_call(0x413342CD,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
        ROW(0x413342D2u);cpu.reg(R::Eax)=cpu.reg(R::Esi);
        ROW(0x413342D4u);adjust(R::Esp,0xC);
        ROW(0x413342D7u);set(R::Esi,cpu.pop_word());
        ROW(0x413342D8u);set(R::Edi,cpu.pop_word());
        ROW(0x413342D9u);cpu.return_from_closed(parent.return_eip,0);
#undef ROW
    }
};
}
void adjust_candidate_history_index_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateHistoryIndexSharedNativeComponents& c) {HistoryIndexSource(call,cpu,fp,flags,c).run();}
}
