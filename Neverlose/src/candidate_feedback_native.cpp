#include "fc/candidate_feedback_native.hpp"
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/candidate_native_cookie.hpp"
#include <array>
#include <bit>

#ifndef FC_FEEDBACK_SOURCE_TRACE
#define FC_FEEDBACK_SOURCE_TRACE(va,cpu,fp,flags) ((void)0)
#endif
namespace fc { namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
using Field=CandidateNativeFpField;using Key=CandidateNativeFpFieldKey;
using Op=CandidateNativeFpOpcode;using Kind=CandidateNativeFpOperandKind;
constexpr U CF=1,PF=4,AF=0x10,ZF=0x40,SF=0x80,OF=0x800,All=0x8D5;
[[noreturn]] void unsupported(const char* reason){throw UnsupportedCandidateNativeAbiPath(reason);}
class FeedbackSource {
    CandidateNativeCallBoundary parent;
    CandidateNativeAbiState& cpu;CandidateNativeFpState& fp;CandidateNativeConditionState& flags;
    CandidateEntryCollectionEffects& common;CandidateFeedbackQueryNativeEffects& query_effects;
    CandidateEntryStateNativeData& data;CandidateResourceCrtNativeEffects& crt;
    PointScalarArmorNativeEffects& armor_effects;PointPrescreenNativeEffects& prescreen_effects;
    CandidateFeedbackCacheNativeComponents& caches;CandidateFeedbackCacheBaselineNativeComponents* baseline_caches;CandidateFeedbackCachePolicyNativeComponents* policy_caches;CandidateFeedbackCacheConnectedNativeComponents* connected_caches;WrapperInstructionOperands& operands;
    CandidateNativeFpInstructionBackend& backend;CandidateFeedbackNativeOrigins origins;NativeFmodSharedNativeComponents* fmod_source;
    U g(R r){return cpu.reg(r).read();}
    void set(R r,U value){cpu.define_register(r,value);}
    void copy(R to,R from){cpu.reg(to)=cpu.reg(from);}
    U load(U address,U width=4,bool stack=false){
        const auto b=stack?cpu.read_stack_bytes(address,width):cpu.storage().read_bytes(address,width);
        if(b.size()!=width)unsupported("Feedback short source read");
        U value=0;for(U n=0;n<width;++n)value|=U(b[n])<<(n*8u);return value;
    }
    void store(U address,U value,U width=4,bool stack=false){
        std::array<std::uint8_t,4> b{};for(U n=0;n<width;++n)b[n]=static_cast<std::uint8_t>(value>>(n*8u));
        if(stack)cpu.write_stack_bytes(address,{b.data(),width});else cpu.storage().write_bytes(address,{b.data(),width});
    }
    void arithmetic(U left,U right,U out,bool addition){
        const bool carry=addition?W(left)+right>0xFFFFFFFFull:left<right;
        const bool overflow=addition?((~(left^right)&(left^out)&0x80000000u)!=0):(((left^right)&(left^out)&0x80000000u)!=0);
        flags.apply({All,(carry?CF:0)|(overflow?OF:0)|(out==0?ZF:0)|((out&0x80000000u)?SF:0)|
            ((left^right^out)&AF)|((std::popcount(out&0xFFu)%2==0)?PF:0),0});
    }
    void logical(U value,U width=32){
        const U mask=width==8?0xFFu:0xFFFFFFFFu,sign=width==8?0x80u:0x80000000u;value&=mask;
        flags.apply({All&~AF,(value==0?ZF:0)|((value&sign)?SF:0)|((std::popcount(value&0xFFu)%2==0)?PF:0),AF});
    }
    void add(R r,U value){const U left=g(r),out=left+value;set(r,out);arithmetic(left,value,out,true);}
    void sub(R r,U value){const U left=g(r),out=left-value;set(r,out);arithmetic(left,value,out,false);}
    void bit_xor(R r,U value){const U out=g(r)^value;set(r,out);logical(out);}
    void compare(U left,U right){arithmetic(left,right,left-right,false);}
    bool equal(){return flags.read(ZF)!=0;}
    bool below(){return flags.read(CF)!=0;}
    bool less_equal(){const U f=flags.read(ZF|SF|OF);return (f&ZF)||bool(f&SF)!=bool(f&OF);}
    static Key xmm(U n){return {Field::XmmRegister,static_cast<std::uint8_t>(n)};}
    CandidateNativeFpBytes capture(U address,bool stack){
        const auto b=stack?cpu.read_stack_bytes(address,4):cpu.storage().read_bytes(address,4);
        if(b.size()!=4)unsupported("Feedback short FP input");CandidateNativeFpBytes out{};out.size=4;
        for(U n=0;n<4;++n)out.bytes[n]=b[n];return out;
    }
    void scalar_load(U address,U destination){
        const auto low=capture(address,true);std::array<std::uint8_t,16> b{};
        for(U n=0;n<4;++n)b[n]=low.bytes[n];fp.write_field(xmm(destination),0,b);
    }
    void numeric(U site,Op opcode,U destination,U source,Kind kind,U address=0,bool stack=false){
        CandidateNativeFpInstruction request{};request.opcode=opcode;request.origin.evidence_instruction=site;
        request.xmm_destination=static_cast<std::uint8_t>(destination);request.xmm_source=static_cast<std::uint8_t>(source);request.operand_kind=kind;
        if(kind==Kind::CapturedMemory||kind==Kind::CapturedSigned32){request.captured_operand=capture(address,stack);request.origin.memory_token=address;}
        if(opcode==Op::Fstp32){request.origin=site==0x414AB630u?origins.kind3_result_store:origins.kind2_result_store;request.origin.evidence_instruction=site;request.origin.memory_token=address;}
        auto prepared=fp.prepare_instruction(request,backend,flags);
        const auto completion=prepared.completion();
        if(prepared.writeback()==CandidateNativeFpWriteback::Produced){
            const auto b=prepared.result_bytes();
            if(prepared.result_destination()==CandidateNativeFpResultDestination::MemoryOperand)cpu.write_stack_bytes(address,{b.bytes.data(),b.size});
            else if(prepared.result_destination()==CandidateNativeFpResultDestination::FullGp32){
                U value=0;for(U n=0;n<4;++n)value|=U(b.bytes[n])<<(n*8u);set(R::Eax,value);
            }else unsupported("Feedback unexpected numeric output destination");
        }
        fp.commit_instruction(prepared,flags);
        if(completion==CandidateNativeFpCompletion::ExceptionDelivered)unsupported("Feedback FP exception delivered; native OS continuation is outside source scope");
    }
    void query(U site){const auto call=cpu.begin_call(site,5);query_candidate_feedback_with_abi_baseline_ordinary(call,cpu,fp,flags,common,query_effects,operands);}
    void prescreen(U site){const auto call=cpu.begin_call(site,5);prescreen_point_414793d0_with_abi_ordinary(call,cpu,fp,flags,data,crt,armor_effects,prescreen_effects,operands,backend,site==0x414AB62Bu?origins.kind3_prescreen:origins.kind2_prescreen);}
    void compact(U site){const auto call=cpu.begin_call(site,5);if(connected_caches){if(fmod_source)read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*connected_caches,*fmod_source);else read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*connected_caches);}else if(policy_caches)read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*policy_caches);else if(baseline_caches)read_candidate_feedback_compact_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*baseline_caches);else read_candidate_feedback_compact_cached_with_abi_ordinary(call,cpu,fp,flags,caches);}
    void larger(U site){const auto call=cpu.begin_call(site,5);if(connected_caches){if(fmod_source)read_target_feedback_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*connected_caches,*fmod_source);else read_target_feedback_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*connected_caches);}else if(policy_caches)read_target_feedback_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*policy_caches);else if(baseline_caches)read_target_feedback_cached_with_abi_baseline_ordinary(call,cpu,fp,flags,*baseline_caches);else read_target_feedback_cached_with_abi_ordinary(call,cpu,fp,flags,caches);}
    void cookie(U site){const auto call=cpu.begin_call(site,5);check_candidate_cookie_with_abi_ordinary(call,cpu,flags);}
public:
    FeedbackSource(const CandidateNativeCallBoundary& p,CandidateNativeAbiState& c,CandidateNativeFpState& f,CandidateNativeConditionState& conditions,CandidateEntryCollectionEffects& co,CandidateFeedbackQueryNativeEffects& q,CandidateEntryStateNativeData& d,CandidateResourceCrtNativeEffects& runtime,PointScalarArmorNativeEffects& armor,PointPrescreenNativeEffects& screen,CandidateFeedbackCacheNativeComponents& cache,WrapperInstructionOperands& o,CandidateNativeFpInstructionBackend& b,CandidateFeedbackNativeOrigins locations,CandidateFeedbackCacheBaselineNativeComponents* baseline=nullptr,CandidateFeedbackCachePolicyNativeComponents* policy=nullptr,CandidateFeedbackCacheConnectedNativeComponents* connected=nullptr,NativeFmodSharedNativeComponents* fmod=nullptr)
        :parent(p),cpu(c),fp(f),flags(conditions),common(co),query_effects(q),data(d),crt(runtime),armor_effects(armor),prescreen_effects(screen),caches(cache),baseline_caches(baseline),policy_caches(policy),connected_caches(connected),operands(o),backend(b),origins(locations),fmod_source(fmod){
        (void)cpu.primitive_context(parent);if(g(R::Esp)!=parent.entry_esp)unsupported("Feedback entry ESP differs from issued CALL");
    }
    void run();
};
void FeedbackSource::run(){
#define ROW(va) FC_FEEDBACK_SOURCE_TRACE(va,cpu,fp,flags)
    ROW(0x414AB5D0u);cpu.push_word(g(R::Ebp));
    ROW(0x414AB5D1u);copy(R::Ebp,R::Esp);
    ROW(0x414AB5D3u);cpu.push_word(g(R::Ebx));
    ROW(0x414AB5D4u);cpu.push_word(g(R::Edi));
    ROW(0x414AB5D5u);cpu.push_word(g(R::Esi));
    ROW(0x414AB5D6u);{const U out=g(R::Esp)&0xFFFFFFF8u;set(R::Esp,out);logical(out);}
    ROW(0x414AB5D9u);sub(R::Esp,0x168u);
    ROW(0x414AB5DFu);copy(R::Esi,R::Ecx);
    ROW(0x414AB5E1u);set(R::Eax,load(0x42262700u));
    ROW(0x414AB5E6u);bit_xor(R::Eax,g(R::Ebp));
    ROW(0x414AB5E8u);store(g(R::Esp)+0x160u,g(R::Eax),4,true);
    ROW(0x414AB5EFu);set(R::Ecx,load(g(R::Ecx)));
    ROW(0x414AB5F1u);set(R::Eax,g(R::Esp)+8u);
    ROW(0x414AB5F5u);cpu.push_word(g(R::Eax));
    ROW(0x414AB5F6u);query(0x414AB5F6u);
    ROW(0x414AB5FBu);set(R::Ebx,load(g(R::Esp)+0x144u,1,true));
    ROW(0x414AB603u);store(g(R::Esi)+0xE0u,0);
    ROW(0x414AB60Du);store(g(R::Esi)+0xDCu,0);
    ROW(0x414AB617u);store(g(R::Esi)+0xE4u,0);
    ROW(0x414AB621u);logical(load(g(R::Esi)+0x58u,1)&4u,8);
    ROW(0x414AB625u);if(equal())goto kind2;
    ROW(0x414AB627u);copy(R::Ecx,R::Esi);
    ROW(0x414AB629u);cpu.push_word(3);
    ROW(0x414AB62Bu);prescreen(0x414AB62Bu);
    ROW(0x414AB630u);numeric(0x414AB630u,Op::Fstp32,0,0,Kind::None,g(R::Esp)+4u,true);
    ROW(0x414AB634u);numeric(0x414AB634u,Op::Cvtsi2ss,1,0,Kind::CapturedSigned32,g(R::Esi)+0x54u);
    ROW(0x414AB639u);scalar_load(g(R::Esp)+4u,0);
    ROW(0x414AB63Fu);numeric(0x414AB63Fu,Op::Ucomiss,0,1,Kind::XmmRegister);
    ROW(0x414AB642u);if(below())goto kind2;
    ROW(0x414AB644u);numeric(0x414AB644u,Op::Cvttss2si,0,0,Kind::XmmRegister);
    ROW(0x414AB648u);{const U left=load(g(R::Esi)+0x50u),right=g(R::Eax);compare(left,right);}
    ROW(0x414AB64Bu);if(less_equal())goto qualified;
kind2:
    ROW(0x414AB64Du);logical(load(g(R::Esi)+0x58u,1)&2u,8);
    ROW(0x414AB651u);if(equal())goto unqualified;
    ROW(0x414AB653u);copy(R::Ecx,R::Esi);
    ROW(0x414AB655u);cpu.push_word(2);
    ROW(0x414AB657u);prescreen(0x414AB657u);
    ROW(0x414AB65Cu);numeric(0x414AB65Cu,Op::Fstp32,0,0,Kind::None,g(R::Esp),true);
    ROW(0x414AB65Fu);{const std::array<std::uint8_t,16> zero{};fp.write_field(xmm(1),0,zero);}
    ROW(0x414AB662u);numeric(0x414AB662u,Op::Cvtsi2ss,1,0,Kind::CapturedSigned32,g(R::Esi)+0x54u);
    ROW(0x414AB667u);scalar_load(g(R::Esp),0);
    ROW(0x414AB66Cu);numeric(0x414AB66Cu,Op::Ucomiss,0,1,Kind::XmmRegister);
    ROW(0x414AB66Fu);if(below())goto unqualified;
    ROW(0x414AB671u);numeric(0x414AB671u,Op::Cvttss2si,0,0,Kind::XmmRegister);
    ROW(0x414AB675u);{const U left=load(g(R::Esi)+0x50u),right=g(R::Eax);compare(left,right);}
    ROW(0x414AB678u);if(less_equal())goto qualified;
unqualified:
    ROW(0x414AB67Au);store(g(R::Esi)+0x19u,0,1);
    ROW(0x414AB67Eu);set(R::Eax,load(g(R::Esi)+4u));
    ROW(0x414AB681u);set(R::Ecx,0xFFFFFBFFu);
    ROW(0x414AB686u);{const U left=g(R::Ecx),right=load(g(R::Eax)+0xB0u),out=left&right;set(R::Ecx,out);logical(out);}
    ROW(0x414AB68Cu);goto publish;
qualified:
    ROW(0x414AB68Eu);store(g(R::Esi)+0x19u,1,1);
    ROW(0x414AB692u);set(R::Eax,load(g(R::Esi)+4u));
    ROW(0x414AB695u);set(R::Ecx,0x400u);
    ROW(0x414AB69Au);{const U left=g(R::Ecx),right=load(g(R::Eax)+0xB0u),out=left|right;set(R::Ecx,out);logical(out);}
publish:
    ROW(0x414AB6A0u);add(R::Eax,0xB0u);
    ROW(0x414AB6A5u);store(g(R::Eax),g(R::Ecx));
    ROW(0x414AB6A7u);logical(cpu.reg(R::Ebx).read_masked(0xFFu),8);
    ROW(0x414AB6A9u);if(!equal())goto finish;
    ROW(0x414AB6ABu);set(R::Edi,load(g(R::Ebp)+8u,4,true));
    ROW(0x414AB6AEu);set(R::Ecx,load(g(R::Esi)+4u));
    ROW(0x414AB6B1u);cpu.push_word(load(g(R::Esi)+0x4Cu));
    ROW(0x414AB6B4u);cpu.push_word(load(g(R::Esi)));
    ROW(0x414AB6B6u);compact(0x414AB6B6u);
    ROW(0x414AB6BBu);store(g(R::Esi)+0xE0u,g(R::Eax));
    ROW(0x414AB6C1u);set(R::Ecx,load(g(R::Esi)+4u));
    ROW(0x414AB6C4u);cpu.push_word(g(R::Edi));
    ROW(0x414AB6C5u);cpu.push_word(load(g(R::Esi)+0x4Cu));
    ROW(0x414AB6C8u);cpu.push_word(load(g(R::Esi)));
    ROW(0x414AB6CAu);larger(0x414AB6CAu);
    ROW(0x414AB6CFu);store(g(R::Esi)+0xDCu,g(R::Eax));
    ROW(0x414AB6D5u);set(R::Eax,load(g(R::Esi)+4u));
    ROW(0x414AB6D8u);set(R::Eax,load(g(R::Eax)+0x58u));
    ROW(0x414AB6DBu);store(g(R::Esi)+0xE4u,g(R::Eax));
finish:
    ROW(0x414AB6E1u);set(R::Ecx,load(g(R::Esp)+0x160u,4,true));
    ROW(0x414AB6E8u);bit_xor(R::Ecx,g(R::Ebp));
    ROW(0x414AB6EAu);cookie(0x414AB6EAu);
    ROW(0x414AB6EFu);set(R::Esp,g(R::Ebp)-0xCu);
    ROW(0x414AB6F2u);set(R::Esi,cpu.pop_word());
    ROW(0x414AB6F3u);set(R::Edi,cpu.pop_word());
    ROW(0x414AB6F4u);set(R::Ebx,cpu.pop_word());
    ROW(0x414AB6F5u);set(R::Ebp,cpu.pop_word());
    ROW(0x414AB6F6u);cpu.return_from_closed(parent.return_eip,4);
#undef ROW
}
} // namespace
void prepare_candidate_feedback_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& query_effects,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor_effects,PointPrescreenNativeEffects& prescreen_effects,CandidateFeedbackCacheNativeComponents& caches,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,CandidateFeedbackNativeOrigins origins){FeedbackSource(parent,cpu,fp,flags,common,query_effects,data,crt,armor_effects,prescreen_effects,caches,operands,backend,origins).run();}
void prepare_candidate_feedback_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& query_effects,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor_effects,PointPrescreenNativeEffects& prescreen_effects,CandidateFeedbackCacheBaselineNativeComponents& caches,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,CandidateFeedbackNativeOrigins origins){FeedbackSource(parent,cpu,fp,flags,common,query_effects,data,crt,armor_effects,prescreen_effects,caches.common,operands,backend,origins,&caches).run();}

void prepare_candidate_feedback_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& query_effects,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor_effects,PointPrescreenNativeEffects& prescreen_effects,CandidateFeedbackCachePolicyNativeComponents& caches,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,CandidateFeedbackNativeOrigins origins){FeedbackSource(parent,cpu,fp,flags,common,query_effects,data,crt,armor_effects,prescreen_effects,caches.common,operands,backend,origins,nullptr,&caches).run();}
void prepare_candidate_feedback_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& query_effects,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor_effects,PointPrescreenNativeEffects& prescreen_effects,CandidateFeedbackCacheConnectedNativeComponents& caches,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,CandidateFeedbackNativeOrigins origins){FeedbackSource(parent,cpu,fp,flags,common,query_effects,data,crt,armor_effects,prescreen_effects,caches.common,operands,backend,origins,nullptr,nullptr,&caches).run();}
void prepare_candidate_feedback_with_abi_baseline_ordinary(const CandidateNativeCallBoundary& parent,CandidateNativeAbiState& cpu,CandidateNativeFpState& fp,CandidateNativeConditionState& flags,CandidateEntryCollectionEffects& common,CandidateFeedbackQueryNativeEffects& query_effects,CandidateEntryStateNativeData& data,CandidateResourceCrtNativeEffects& crt,PointScalarArmorNativeEffects& armor_effects,PointPrescreenNativeEffects& prescreen_effects,CandidateFeedbackCacheConnectedNativeComponents& caches,WrapperInstructionOperands& operands,CandidateNativeFpInstructionBackend& backend,NativeFmodSharedNativeComponents& fmod,CandidateFeedbackNativeOrigins origins){FeedbackSource(parent,cpu,fp,flags,common,query_effects,data,crt,armor_effects,prescreen_effects,caches.common,operands,backend,origins,nullptr,nullptr,&caches,&fmod).run();}

}
