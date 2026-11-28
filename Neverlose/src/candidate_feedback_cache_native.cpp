#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include <array>
#include <bit>

#ifndef FC_FEEDBACK_CACHE_SOURCE_TRACE
#define FC_FEEDBACK_CACHE_SOURCE_TRACE(va,cpu,fp,flags) ((void)0)
#endif

namespace fc { namespace {
using U=std::uint32_t;
using W=std::uint64_t;
using R=CandidateNativeRegister;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
class CacheSource {
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateFeedbackCacheNativeComponents& components;
    CandidateFeedbackCacheBaselineNativeComponents* baseline;
    CandidateFeedbackCachePolicyNativeComponents* policy;
    CandidateFeedbackCacheConnectedNativeComponents* connected;
    NativeFmodSharedNativeComponents* fmod_source;
    U g(R r) { return cpu.reg(r).read(); }
    void set(R r,U value) { cpu.define_register(r,value); }
    U load(U address,U width=4,bool stack=false) {
        const auto bytes=stack?cpu.read_stack_bytes(address,width):cpu.storage().read_bytes(address,width);
        if(bytes.size()!=width)throw UnsupportedCandidateNativeAbiPath("feedback cache short source read");
        U value=0;for(U n=0;n<width;++n)value|=U(bytes[n])<<(8*n);return value;
    }
    void store(U address,U value,bool stack=false) {
        std::array<std::uint8_t,4> bytes{};
        for(U n=0;n<4;++n)bytes[n]=static_cast<std::uint8_t>(value>>(8*n));
        if(stack)cpu.write_stack_bytes(address,bytes);else cpu.storage().write_bytes(address,bytes);
    }
    void arithmetic(U left,U right,U result,bool addition,U width=32,U borrow=0) {
        const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;
        left&=mask;right&=mask;result&=mask;
        const bool carry=addition?W(left)+right>mask:W(left)<W(right)+borrow;
        const bool overflow=addition?((~(left^right)&(left^result)&sign)!=0):(((left^right)&(left^result)&sign)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(result==0?ZF:0)|((result&sign)?SF:0)|
            ((left^right^result)&AF)|((std::popcount(result&0xFFu)%2==0)?PF:0),0});
    }
    void compare(U left,U right,U width=32) { arithmetic(left,right,left-right,false,width); }
    void logical(U value,U width=32) {
        const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;value&=mask;
        flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    void add(U value) { const U before=g(R::Esp),after=before+value;set(R::Esp,after);arithmetic(before,value,after,true); }
    void sub(U value) { const U before=g(R::Esp),after=before-value;set(R::Esp,after);arithmetic(before,value,after,false); }
    void sbb_ecx() { const U borrow=flags.read(CF)!=0,before=g(R::Ecx),after=before-borrow;set(R::Ecx,after);arithmetic(before,0,after,false,32,borrow); }
    bool equal() { return flags.read(ZF)!=0; }
    void reader(U site) {
        const auto child=cpu.begin_call(site,5);
        if(connected){if(fmod_source)read_target_feedback_reader_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->reader,*fmod_source,connected->reader_origins);else read_target_feedback_reader_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->reader,connected->reader_origins);return;}
        if(policy){read_target_feedback_reader_with_abi_baseline_ordinary(child,cpu,fp,flags,policy->reader,policy->reader_origins);return;}
        if(baseline){
            TargetFeedbackReaderBaselineNativeComponents reader{baseline->reader,baseline->compact};
            read_target_feedback_reader_with_abi_baseline_ordinary(child,cpu,fp,flags,
                reader,baseline->reader_origins);
            return;
        }
        CandidateNativeOpaqueFpCall joint(child,cpu,fp,flags);
        CandidateNativePrimitiveEntry entry(child,cpu);
        components.reader_effects.reader_413fe970(entry,joint.context().entry_fp);
        joint.complete();
    }
public:
    CacheSource(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& c,
        CandidateNativeFpState& f,CandidateNativeConditionState& condition,CandidateFeedbackCacheNativeComponents& deps,
        CandidateFeedbackCacheBaselineNativeComponents* source_baseline=nullptr,CandidateFeedbackCachePolicyNativeComponents* source_policy=nullptr,CandidateFeedbackCacheConnectedNativeComponents* source_connected=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr)
        :parent(call),cpu(c),fp(f),flags(condition),components(deps),baseline(source_baseline),policy(source_policy),connected(source_connected),fmod_source(fmod) {
        (void)cpu.primitive_context(parent);
        if(g(R::Esp)!=parent.entry_esp)throw UnsupportedCandidateNativeAbiPath("feedback cache entryESP differs from issued CALL");
    }
    void compact() {
#define ROW(va) FC_FEEDBACK_CACHE_SOURCE_TRACE(va,cpu,fp,flags)
        ROW(0x413F8870u);cpu.push_word(g(R::Esi));
        ROW(0x413F8871u);sub(8);
        ROW(0x413F8874u);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x413F8876u);logical(load(g(R::Ecx)+0xB0,1)&0x40,8);
        ROW(0x413F887Du);if(equal())goto clear;
        ROW(0x413F887Fu);set(R::Eax,load(0x424F639C));
        ROW(0x413F8884u);compare(load(g(R::Eax)+0x5EE,1),1,8);
        ROW(0x413F888Bu);set(R::Ecx,0x5ED);
        ROW(0x413F8890u);sbb_ecx();
        ROW(0x413F8893u);compare(load(g(R::Eax)+g(R::Ecx),1),0,8);
        ROW(0x413F8897u);if(equal())goto clear;
        ROW(0x413F8899u);{
            const auto child=cpu.begin_call(0x413F8899,5);
            candidate_feedback_gate_41b71c70_with_abi_ordinary(child,cpu,fp,flags,
                components.data,components.crt,components.property_effects);
        }
        ROW(0x413F889Eu);logical(cpu.reg(R::Eax).read_masked(0xFF),8);
        ROW(0x413F88A0u);if(equal())goto cached;
    clear:
        ROW(0x413F88A2u);store(g(R::Esi)+0x50,0);
        ROW(0x413F88A9u);store(g(R::Esi)+0x54,0);
        ROW(0x413F88B0u);set(R::Eax,0);logical(0);
    finish:
        ROW(0x413F88B2u);add(8);
        ROW(0x413F88B5u);set(R::Esi,cpu.pop_word());
        ROW(0x413F88B6u);cpu.return_from_closed(parent.return_eip,8);return;
    cached:
        ROW(0x413F88B9u);set(R::Eax,load(g(R::Esi)+0x54));
        ROW(0x413F88BCu);{const U left=g(R::Eax),right=load(0x424F4B18);compare(left,right);}
        ROW(0x413F88C2u);if(!equal())goto miss;
        ROW(0x413F88C4u);set(R::Eax,load(g(R::Esi)+0x50));
        ROW(0x413F88C7u);goto finish;
    miss:
        ROW(0x413F88C9u);set(R::Eax,load(g(R::Esp)+0x14,4,true));
        ROW(0x413F88CDu);store(g(R::Esp)+4,g(R::Eax),true);
        ROW(0x413F88D1u);cpu.reg(R::Ecx)=cpu.reg(R::Esi);
        ROW(0x413F88D3u);{
            const auto child=cpu.begin_call(0x413F88D3,5);
            if(connected&&fmod_source)read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->compact,*fmod_source);
            else if(connected)read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,connected->compact);
            else if(policy)read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,policy->compact);
            else if(baseline)read_target_feedback_compact_413fe770_with_abi_baseline_ordinary(child,cpu,fp,flags,baseline->compact);
            else read_target_feedback_compact_413fe770_with_abi_ordinary(child,cpu,fp,flags,components.compact_effects);
        }
        ROW(0x413F88D8u);sub(8);
        ROW(0x413F88DBu);store(g(R::Esi)+0x50,g(R::Eax));
        ROW(0x413F88DEu);set(R::Ecx,load(0x424F4B18));
        ROW(0x413F88E4u);store(g(R::Esi)+0x54,g(R::Ecx));
        ROW(0x413F88E7u);goto finish;
#undef ROW
    }
    void larger() {
#define ROW(va) FC_FEEDBACK_CACHE_SOURCE_TRACE(va,cpu,fp,flags)
        ROW(0x413F3A40u);cpu.push_word(g(R::Esi));
        ROW(0x413F3A41u);cpu.reg(R::Esi)=cpu.reg(R::Ecx);
        ROW(0x413F3A43u);logical(load(g(R::Ecx)+0xB0,1)&0x20,8);
        ROW(0x413F3A4Au);if(equal())goto clear;
        ROW(0x413F3A4Cu);set(R::Eax,load(0x424F639C));
        ROW(0x413F3A51u);compare(load(g(R::Eax)+0x5EE,1),1,8);
        ROW(0x413F3A58u);set(R::Ecx,0x5ED);
        ROW(0x413F3A5Du);sbb_ecx();
        ROW(0x413F3A60u);compare(load(g(R::Eax)+g(R::Ecx),1),0,8);
        ROW(0x413F3A64u);if(equal())goto clear;
        ROW(0x413F3A66u);set(R::Eax,load(g(R::Esi)+0x4C));
        ROW(0x413F3A69u);{const U left=g(R::Eax),right=load(0x424F4B18);compare(left,right);}
        ROW(0x413F3A6Fu);if(!equal())goto miss;
        ROW(0x413F3A71u);set(R::Eax,load(g(R::Esi)+0x8C));
        ROW(0x413F3A77u);set(R::Esi,cpu.pop_word());
        ROW(0x413F3A78u);cpu.return_from_closed(parent.return_eip,12);return;
    clear:
        ROW(0x413F3A7Bu);store(g(R::Esi)+0x8C,0);
        ROW(0x413F3A85u);store(g(R::Esi)+0x58,0);
        ROW(0x413F3A8Cu);set(R::Eax,0);logical(0);
        ROW(0x413F3A8Eu);set(R::Esi,cpu.pop_word());
        ROW(0x413F3A8Fu);cpu.return_from_closed(parent.return_eip,12);return;
    miss:
        ROW(0x413F3A92u);set(R::Eax,g(R::Esi)+0x58);
        ROW(0x413F3A95u);cpu.reg(R::Ecx)=cpu.reg(R::Esi);
        ROW(0x413F3A97u);cpu.push_word(g(R::Eax));
        ROW(0x413F3A98u);cpu.push_word(load(g(R::Esp)+0x14,4,true));
        ROW(0x413F3A9Cu);cpu.push_word(load(g(R::Esp)+0x14,4,true));
        ROW(0x413F3AA0u);cpu.push_word(load(g(R::Esp)+0x14,4,true));
        ROW(0x413F3AA4u);reader(0x413F3AA4);
        ROW(0x413F3AA9u);store(g(R::Esi)+0x8C,g(R::Eax));
        ROW(0x413F3AAFu);set(R::Ecx,load(0x424F4B18));
        ROW(0x413F3AB5u);store(g(R::Esi)+0x4C,g(R::Ecx));
        ROW(0x413F3AB8u);set(R::Esi,cpu.pop_word());
        ROW(0x413F3AB9u);cpu.return_from_closed(parent.return_eip,12);
#undef ROW
    }
};
}
void read_candidate_feedback_compact_cached_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCacheNativeComponents& components) { CacheSource(call,cpu,fp,flags,components).compact(); }
void read_target_feedback_cached_with_abi_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCacheNativeComponents& components) { CacheSource(call,cpu,fp,flags,components).larger(); }
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCacheBaselineNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,&components).compact(); }
void read_target_feedback_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCacheBaselineNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,&components).larger(); }
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCachePolicyNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,nullptr,&components).compact(); }
void read_target_feedback_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,
    CandidateFeedbackCachePolicyNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,nullptr,&components).larger(); }
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackCacheConnectedNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,nullptr,nullptr,&components).compact(); }
void read_target_feedback_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackCacheConnectedNativeComponents& components) { CacheSource(call,cpu,fp,flags,components.common,nullptr,nullptr,&components).larger(); }
void read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackCacheConnectedNativeComponents& components,NativeFmodSharedNativeComponents& fmod) { CacheSource(call,cpu,fp,flags,components.common,nullptr,nullptr,&components,&fmod).compact(); }
void read_target_feedback_cached_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateFeedbackCacheConnectedNativeComponents& components,NativeFmodSharedNativeComponents& fmod) { CacheSource(call,cpu,fp,flags,components.common,nullptr,nullptr,&components,&fmod).larger(); }

}
