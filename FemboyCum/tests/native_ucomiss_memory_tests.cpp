#include "native_ucomiss_memory_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;using C=CandidateNativeFpCompletion;
using R=CandidateNativeRegister;using O=CandidateNativeFpOpcode;
using Adapter=fixtures::UcomissMemoryFixtureFp;
constexpr K mx{F::Mxcsr,0};constexpr U all=0x8D5;
std::size_t checks=0,memory_hardware=0,register_comparisons=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class Fn>std::string rejected(Fn&& fn,const char* why){try{fn();}catch(const UnsupportedCandidateNativeAbiPath& e){check(true,why);return e.what();}check(false,why);return {};}
B bits(U value){B b{};b.size=4;for(U n=0;n<4;++n)b.bytes[n]=static_cast<std::uint8_t>(value>>(8*n));return b;}
U word(const B& b){check(b.size==4,"exact observed4");U v=0;for(U n=0;n<4;++n)v|=U(b.bytes[n])<<(8*n);return v;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
void define(CandidateNativeFpState& fp,K k,U value){const auto b=bits(value);fp.write_field(k,0,span(b));}
I request(U right=0x40000000,U left_index=1,U site=0x4148ECC8,U token=0x4206CDC0){I i{};i.opcode=O::Ucomiss;i.xmm_destination=static_cast<std::uint8_t>(left_index);i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bits(right);std::fill(i.captured_operand.bytes.begin()+4,i.captured_operand.bytes.end(),std::uint8_t{0xD7});i.origin.evidence_instruction=site;i.origin.memory_token=token;return i;}
struct Read{W phase;K key;U offset,count;};
struct Inputs final:CandidateNativeFpInputs{
    U control=0x1F80,left=0x3F800000,left_index=1;W phase=0;bool others=false;int missing=-1,short_field=-1;U short_size=3;
    std::array<std::uint8_t,16> scratch{};std::vector<Read> reads;std::function<void(K)> callback;
    std::span<const std::uint8_t> get(W p,K key,U at,U n){
        reads.push_back({p,key,at,n});if(callback)callback(key);if(p!=phase)throw UnsupportedCandidateNativeAbiPath("wrong actual FP phase");
        const int which=key==mx?0:(key==K{F::XmmRegister,static_cast<std::uint8_t>(left_index)}&&at==0&&n==4?1:-1);
        if(which>=0){if(which==missing)throw UnsupportedCandidateNativeAbiPath("missing current memory comparison input");const auto b=bits(which==0?control:left);scratch=b.bytes;return {scratch.data(),which==short_field?short_size:n};}
        if(!others)throw UnsupportedCandidateNativeAbiPath("unused sourceXMM/high96/x87/environment unavailable");
        for(U j=0;j<n;++j)scratch[j]=static_cast<std::uint8_t>(0x50+p+at+j+key.index);return {scratch.data(),n};
    }
    std::span<const std::uint8_t> bytes_at_entry(K k,U at,U n)override{return get(0,k,at,n);}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K k,U at,U n)override{return get(p.ordinal,k,at,n);}
};
struct Case{Inputs in;CandidateNativeFpState fp{in,71};CandidateNativeConditionState flags{71};Case(){flags.apply({all,0x895,0});}};
struct Canned final:CandidateNativeFpInstructionBackend{E effect{};std::size_t calls=0;std::function<void()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{++calls;if(action)action();return effect;}};
E normal(U status=0x1F80,U flags=1){E e{};e.completion=C::Advanced;e.writes[e.write_count++]={mx,0,bits(status)};e.conditions={all,flags,0};return e;}
void sparse(const Inputs& in){check(in.reads.size()==2,"only two actual numeric acquisitions");for(const auto& r:in.reads)check(r.phase==in.phase&&r.offset==0&&r.count==4&&(r.key==mx||r.key==K{F::XmmRegister,static_cast<std::uint8_t>(in.left_index)}),"current MXCSR4 and leftlow4 only");}
struct Pair{U left,right,flags0,flags_daz,cause0;};
std::vector<Pair> pairs(){
    std::vector<Pair> p{
      {0x3F800000,0x40000000,1,1,0},{0x40000000,0x3F800000,0,0,0},{0x3FC00000,0x3FC00000,0x40,0x40,0},
      {0xBF800000,0xC0000000,0,0,0},{0xC0000000,0xBF800000,1,1,0},
      {0,0x80000000,0x40,0x40,0},{0x80000000,0,0x40,0x40,0},
      {0x7F800000,0x7F800000,0x40,0x40,0},{0xFF800000,0xFF800000,0x40,0x40,0},
      {0x7F800000,0xFF800000,0,0,0},{0xFF800000,0x7F800000,1,1,0},{0x7F7FFFFF,0x7F800000,1,1,0},
      {0x7FC12345,0x3F800000,0x45,0x45,0},{0x3F800000,0xFFC54321,0x45,0x45,0},
      {0x7F812345,0x3F800000,0x45,0x45,1},{0x3F800000,0xFF854321,0x45,0x45,1},
      {0x7FC12345,0xFF854321,0x45,0x45,1},{0x7F812345,0xFFC54321,0x45,0x45,1},
      {0x7FC12345,1,0x45,0x45,0},{1,0xFFC54321,0x45,0x45,0},
      {0x7F812345,1,0x45,0x45,1},{1,0xFF854321,0x45,0x45,1},
      {1,0,0,0x40,2},{0,1,1,0x40,2},{0x80000001,0,1,0x40,2},{0,0x80000001,0,0x40,2},
      {1,1,0x40,0x40,2},{0x00800000,1,0,0,2}};
    // Independent tagged NaN literals: comparisons return flags45, not a NaN
    // result payload. Expected cause follows explicit S/Q table labels.
    const std::array<std::pair<U,bool>,8> nan{{{0x7FC00000,false},{0x7FC12345,false},{0xFFC54321,false},{0xFFFFFFFF,false},{0x7F800001,true},{0x7F812345,true},{0xFF800001,true},{0xFFBFFFFF,true}}};
    for(const auto& a:nan)for(U b:{0u,0x80000000u,1u,0x80000001u,0x3F800000u,0x7F800000u}){const U cause=a.second?1u:0u;p.push_back({a.first,b,0x45,0x45,cause});p.push_back({b,a.first,0x45,0x45,cause});}
    for(const auto& a:nan)for(const auto& b:nan)p.push_back({a.first,b.first,0x45,0x45,a.second||b.second?1u:0u});
    std::set<std::pair<U,U>> used;std::vector<Pair> unique;for(const auto& x:p)if(used.emplace(x.left,x.right).second)unique.push_back(x);return unique;
}
void requests_and_capabilities(){
    check(static_cast<U>(O::Ucomiss)==21&&static_cast<U>(O::Fld32)==27,"accepted enum values unchanged");
    check(fixtures::ucomiss_memory_effective_mask(0)==0xFFBF&&!(fixtures::ucomiss_memory_effective_mask(0)&0x40),"zero-mask fallback synthetic only, DAZ not fabricated");
    check(fixtures::ucomiss_memory_effective_mask(0xFFFF)==0xFFFF,"nonzero genuine mask retained");
    const auto& cap=fixtures::ucomiss_memory_host_info();check((cap.cpuid1_edx&0x07000000u)==0x07000000u&&cap.effective_mxcsr_mask==fixtures::ucomiss_memory_effective_mask(cap.raw_mxcsr_mask),"genuine CPUID and FXSAVE support recorded");
    for(U n=0;n<=17;++n)if(n!=4){Case f;Canned b;b.effect=normal();auto i=request();i.captured_operand.size=static_cast<std::uint8_t>(n);rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"memory width must be exact4");check(!b.calls&&f.in.reads.empty(),"bad width stops before backend/provider");}
    for(U field=0;field<3;++field)for(U index=1;index<=8;++index){if(field==0&&index<8)continue;Case f;Canned b;b.effect=normal();auto i=request();if(field==0)i.xmm_destination=static_cast<std::uint8_t>(index);if(field==1)i.xmm_source=static_cast<std::uint8_t>(index);if(field==2)i.logical_st_index=static_cast<std::uint8_t>(index);rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"new memory unused indices canonical");check(!b.calls,"malformed memory request not dispatched");}
    for(auto kind:{CandidateNativeFpOperandKind::None,CandidateNativeFpOperandKind::CapturedSigned32}){Case f;Canned b;b.effect=normal();auto i=request();i.operand_kind=kind;rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"wrong memory operand kind");check(!b.calls,"bad kind precedes backend");}
    for(U control:{0x1F00u,0x1E80u,0x80001F80u}){Case f;f.in.control=control;Adapter b;rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"unmasked/unsupported hardware request rejected");check(!b.executions&&f.in.reads.size()==1&&f.flags.read(all)==0x895,"preflight occurs before left consumption/host scratch");}
    for(int field=0;field<2;++field)for(U size=0;size<=4;++size){Case f;f.in.short_field=field;f.in.short_size=size;if(size==4)f.in.missing=field;Adapter b;rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"missing or short current input");check(!b.executions&&f.in.reads.size()==static_cast<std::size_t>(field+1),"consumption stops on exact failed input");}
}
void masked_matrix(){
    const auto& cap=fixtures::ucomiss_memory_host_info();const auto table=pairs();Adapter backend;
    for(U rc=0;rc<4;++rc)for(U ftz:{0u,0x8000u})for(U daz:{0u,0x40u}){
        const U controls=0x1F80|(rc<<13)|ftz|daz;if(controls&~cap.effective_mxcsr_mask)continue;
        for(U sticky=0;sticky<64;++sticky)for(const auto& pair:table){
            Case f;f.in.control=controls|sticky;f.in.left=pair.left;f.in.left_index=(sticky+rc)%8;const auto i=request(pair.right,f.in.left_index);
            const U expected_flags=daz?pair.flags_daz:pair.flags0,cause=daz&&pair.cause0==2?0:pair.cause0;
            const auto prior=backend.executions;auto p=f.fp.prepare_instruction(i,backend,f.flags);
            check(backend.executions==prior+1&&backend.last_host_restored,"one real m32 operation restores hostFX state");++memory_hardware;
            check(p.completion()==C::Advanced&&p.writeback()==CandidateNativeFpWriteback::None&&p.result_bytes().size==0,"compare advances with no FP external result");
            const auto w=p.condition_writes();check(w.known_mask==all&&!w.undefined_mask&&w.value==expected_flags,"literal six-condition oracle including cleared AF OF SF");
            check(f.flags.read(all)==0x895&&word(f.fp.read_field(mx,0,4))==f.in.control,"prepare publishes neither flags nor status");
            f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==expected_flags&&word(f.fp.read_field(mx,0,4))==(f.in.control|cause),"exact literal flags and sticky/control effects");sparse(f.in);
            check(word(f.fp.read_field({F::XmmRegister,static_cast<std::uint8_t>(f.in.left_index)},0,4))==pair.left,"comparison writes no left XMM bytes");
            rejected([&]{(void)f.fp.read_field({F::XmmRegister,static_cast<std::uint8_t>(f.in.left_index)},4,12);},"unused high96 remains unavailable");
            check(backend.last_instruction.captured_operand.size==4&&word(backend.last_instruction.captured_operand)==pair.right,"owned4 source captured without padding demand");
        }
    }
}
void malformed_effects_and_oldreg(){
    std::vector<std::function<void(E&)>> changes{
      [](E& e){e.write_count=0;},[](E& e){e.writes[1]=e.writes[0];e.write_count=2;},[](E& e){e.writes[0].captured.size=2;},[](E& e){e.writes[0].offset=1;},
      [](E& e){e.writes[0].field={F::XmmRegister,1};},[](E& e){e.writes[0].field={F::X87StatusWord,0};e.writes[0].captured.size=2;},
      [](E& e){e.unbound_environment_fields[e.unbound_environment_count++]={F::X87Opcode,0};},[](E& e){e.detected_x87_causes=std::uint16_t{1};},[](E& e){e.pending_x87_causes_after=std::uint16_t{1};},
      [](E& e){e.writeback=CandidateNativeFpWriteback::Suppressed;},[](E& e){e.writeback=CandidateNativeFpWriteback::Produced;e.result=bits(1);e.result_destination=CandidateNativeFpResultDestination::MemoryOperand;},
      [](E& e){e.conditions.known_mask=0;},[](E& e){e.conditions={all&~0x10u,1,0x10};},[](E& e){e.conditions.value=0x80;},[](E& e){e.conditions.value=0x800;},[](E& e){e.conditions.value=0x10;},
      [](E& e){e.conditions.value=0;},[](E& e){e.writes[0].captured=bits(0x1F81);},[](E& e){e.writes[0].captured=bits(0x1FC0);},[](E& e){e.writes[0].field.index=1;},
      [](E& e){e.completion=C::Unspecified;},[](E& e){e.delivery=CandidateNativeFpDelivery{};},[](E& e){e.result=bits(0);}
    };
    for(const auto& mutate:changes){Case f;Canned b;b.effect=normal();mutate(b.effect);rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"malformed memory effect rejected");check(f.flags.read(all)==0x895&&word(f.fp.read_field(mx,0,4))==0x1F80,"malformed delta commits neither state");}
    {Case f;f.in.control=0x1FBC;Canned b;b.effect=normal();rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"old sticky flags cannot be cleared");}
    // Old register validation remains pure and keeps its original unused-index
    // admission. New memory validation must never acquire these sparse fields.
    {Case f;Canned b;b.effect=normal(0x1F80,0x40);auto i=request();i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;i.captured_operand={};i.xmm_source=7;i.logical_st_index=7;auto p=f.fp.prepare_instruction(i,b,f.flags);check(f.in.reads.empty(),"old register effect validation remains pure");f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==0x40,"old register unused indices remain accepted");}
    // The old fixture itself still rejects canonical memory requests unchanged.
    {Case f;fixtures::UcomissFixtureFp old;rejected([&]{(void)f.fp.prepare_instruction(request(),old,f.flags);},"old register helper stays register-only");check(f.in.reads.empty(),"old helper rejection retains old laziness");}
}
E delivered(const I& i,U status,U cause){auto e=normal(status,0);e.completion=C::ExceptionDelivered;e.conditions={};e.delivery=CandidateNativeFpDelivery{19,0,status,cause,i.origin,{}};return e;}
void synthetic_delivery(){
    for(U kind=0;kind<4;++kind)for(bool known:{false,true}){
        Inputs input;input.left=kind==0?0x7F812345:0;input.control=kind==0?0x1F00:0x1E80;if(kind>=2)input.control|=kind==2?1u:2u;
        CandidateNativeFpState fp(input,71);CandidateNativeConditionState flags(71);if(known)flags.apply({all,0x895,0});auto i=request(kind==0?0u:1u);const U cause=kind==0?1u:2u;
        Canned b;b.effect=delivered(i,input.control|cause,cause);auto p=fp.prepare_instruction(i,b,flags);check(p.completion()==C::ExceptionDelivered&&p.condition_writes().known_mask==0,"synthetic IE/DE delivery has no flag update");fp.commit_instruction(p,flags);check(word(fp.read_field(mx,0,4))==(input.control|cause),"synthetic delivery exact status");if(known)check(flags.read(all)==0x895,"delivery retains prior six flags");else rejected([&]{(void)flags.read(1);},"delivery retains unknown flag metadata");
    }
    for(U fault=0;fault<16;++fault){Case f;f.in.control=0x1F00;f.in.left=0x7F812345;auto i=request(0);i.origin.virtual_instruction=0x70000123;i.origin.code_selector=std::uint16_t{0x23};i.origin.data_selector=std::uint16_t{0x2B};i.origin.x87_opcode=std::uint16_t{0x123};Canned b;b.effect=delivered(i,0x1F01,1);
        switch(fault){case 0:b.effect.delivery->native_vector=16;break;case 1:b.effect.delivery->mxcsr_status=0;break;case 2:b.effect.delivery->unmasked_causes=2;break;case 3:b.effect.delivery->delivery_origin.memory_token=0;break;case 4:b.effect.delivery->delivery_origin.virtual_instruction=0;break;case 5:b.effect.delivery->delivery_origin.code_selector=std::uint16_t{0};break;case 6:b.effect.delivery->delivery_origin.data_selector=std::uint16_t{0};break;case 7:b.effect.delivery->delivery_origin.x87_opcode=std::uint16_t{0};break;case 8:b.effect.delivery->detection_origin=i.origin;b.effect.delivery->detection_origin->memory_token=1;break;case 9:b.effect.conditions={1,1,0};break;case 10:b.effect.delivery->x87_status=1;break;case 11:b.effect.completion=C::Advanced;b.effect.delivery.reset();b.effect.conditions={all,0x45,0};break;case 12:b.effect.writes[0].captured=bits(0x1F03);break;case 13:b.effect.delivery->delivery_origin.evidence_instruction++;break;case 14:b.effect.delivery->detection_origin=i.origin;b.effect.delivery->detection_origin->evidence_instruction++;break;default:b.effect.delivery->delivery_origin.virtual_instruction.reset();break;}
        rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"synthetic malformed origin/cause/delivery rejected");check(f.flags.read(all)==0x895,"bad delivery cannot publish flags");
    }
    {Case f;f.in.control=0x1F01;Canned b;b.effect=normal(0x1F01,1);auto p=f.fp.prepare_instruction(request(),b,f.flags);f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==1,"old unmasked sticky IE is not pending");}
    {Case f;f.in.control=0x1F01;f.in.left=0x7F800001;auto i=request(0);Canned b;b.effect=delivered(i,0x1F01,1);auto p=f.fp.prepare_instruction(i,b,f.flags);f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==0x895,"newly detected sticky IE still delivers without flag set difference");}
    {Case f;Canned b;b.effect=delivered(request(),0x1F81,1);rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"no forged delivery from masked/benign request");}
    {Case f;f.in.control=0x1F00;f.in.left=0x7F800001;auto i=request(0);i.origin.virtual_instruction=0x71234567;i.origin.code_selector=std::uint16_t{0x23};i.origin.data_selector=std::uint16_t{0x2B};i.origin.x87_opcode=std::uint16_t{0x123};Canned b;b.effect=delivered(i,0x1F01,1);b.effect.delivery->detection_origin=i.origin;auto p=f.fp.prepare_instruction(i,b,f.flags);f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==0x895,"matching full delivery and immediate detection origins accepted synthetically");}
    {Case f;f.flags.apply({0,0,all});Adapter b;auto p=f.fp.prepare_instruction(request(),b,f.flags);f.fp.commit_instruction(p,f.flags);check(f.flags.read(all)==1,"normal comparison defines allsix flags without consuming old unknown conditions");++memory_hardware;}
}
void same_field_and_condition_callbacks(){
    for(bool actual_adapter:{false,true})for(U mutation=0;mutation<3;++mutation){
        Case f;Canned canned;canned.effect=normal();Adapter adapter;bool fired=false;
        f.in.callback=[&](K key){if(fired||key!=(mutation==1?K{F::XmmRegister,1}:mx))return;fired=true;if(mutation==0)define(f.fp,mx,0x1F9C);else if(mutation==1)define(f.fp,{F::XmmRegister,1},0x40400000);else f.flags.apply({1,0,0});};
        CandidateNativeFpInstructionBackend& backend=actual_adapter?static_cast<CandidateNativeFpInstructionBackend&>(adapter):static_cast<CandidateNativeFpInstructionBackend&>(canned);
        const auto error=rejected([&]{(void)f.fp.prepare_instruction(request(),backend,f.flags);},"same consumed-field or condition callback must stale memory ticket safely");
        check(fired&&error.find("stale")!=std::string::npos,"valid captured bytes reach generation rejection rather than mutated live-cell semantics");f.in.callback={};
        check(word(f.fp.read_field(mx,0,4))==(mutation==0?0x1F9Cu:0x1F80u),"retain provider MXCSR mutation, no rollback or staged status");
        check(word(f.fp.read_field({F::XmmRegister,1},0,4))==(mutation==1?0x40400000u:0x3F800000u),"retain provider same-left mutation without stale writeback");
        check(f.flags.read(all)==(mutation==2?0x894u:0x895u),"retain genuine condition mutation and no comparison publication");
        if(actual_adapter){check(adapter.executions==1&&adapter.last_host_restored,"backend uses stable snapshot then rejects after real masked instruction");++memory_hardware;}else check(canned.calls==1,"canned no-read backend forces validator provider path");
    }
}
void tickets(){
    {Case f;Canned b;b.effect=normal();auto p=f.fp.prepare_instruction(request(),b,f.flags);auto moved=std::move(p);rejected([&]{(void)p.completion();},"moved memory ticket");f.fp.commit_instruction(moved,f.flags);rejected([&]{f.fp.commit_instruction(moved,f.flags);},"double memory commit");rejected([&]{(void)moved.result_bytes();},"committed accessor");}
    {Case f,g;Canned b;b.effect=normal();auto p=f.fp.prepare_instruction(request(),b,f.flags);rejected([&]{g.fp.commit_instruction(p,g.flags);},"foreign memory commit");f.fp.commit_instruction(p,f.flags);}
    for(bool fp_change:{false,true}){Case f;Canned b;b.effect=normal();auto p=f.fp.prepare_instruction(request(),b,f.flags);if(fp_change)define(f.fp,{F::XmmRegister,6},0);else f.flags.apply({1,0,0});rejected([&]{(void)p.completion();},"stale memory output");rejected([&]{f.fp.commit_instruction(p,f.flags);},"stale memory commit");}
    std::unique_ptr<CandidateNativePreparedFpInstruction> expired;{Case f;Canned b;b.effect=normal();expired=std::make_unique<CandidateNativePreparedFpInstruction>(f.fp.prepare_instruction(request(),b,f.flags));}rejected([&]{(void)expired->completion();},"expired memory invocation");
}

struct Storage final:CandidateStorageEffects{
    std::map<U,std::uint8_t> cells;std::array<std::uint8_t,16> scratch{};std::vector<std::pair<U,U>> reads;std::vector<U> writes;U available=4;std::function<void(U)> observer;
    void put(U address,U value){for(U n=0;n<4;++n)cells[address+n]=static_cast<std::uint8_t>(value>>(8*n));}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("no untracked mutable source bind");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{reads.emplace_back(a,n);if(observer)observer(a);const U count=(std::min)(n,available);for(U j=0;j<count;++j){const auto at=cells.find(a+j);if(at==cells.end())throw UnsupportedCandidateNativeAbiPath("unavailable actual source byte");scratch[j]=at->second;}return {scratch.data(),count};}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{writes.push_back(a);for(U n=0;n<b.size();++n)cells[a+n]=b[n];}
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unused allocation");}void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused copy");}void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unused disposal");}void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused aligned disposal");}
};
struct CpuInputs final:CandidateNativeAbiInputs{
    U ecx=0x90000000;std::vector<R> gp;
    U register_after_call(CandidateNativeCallPhase,R r)override{gp.push_back(r);if(r==R::Esp)return 0x3000;if(r==R::Ecx)return ecx;throw UnsupportedCandidateNativeAbiPath("unused actual GP");}
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused stack phase");}
    U exception_chain_head_at_entry()override{throw UnsupportedCandidateNativeAbiPath("unused FS0");}U exception_chain_head_after_call(CandidateNativeCallPhase)override{throw UnsupportedCandidateNativeAbiPath("unused returned FS0");}
};
// Actual memory comparison and its immediate source branch only. It does not
// implement worker278 or replace any adjacent MULPS/prescreen algorithm.
U corridor(CandidateNativeAbiState& cpu,Case& f,Adapter& b,U site,std::function<void()> after_capture={}){
    const U address=site==0x4148ECC8?0x4206CDC0u:site==0x4148ED08?0x4206CEE4u:cpu.reg(R::Ecx).read()+0xDCu;
    const U left=site==0x4148ECC8?1u:0u;auto i=request(0,left,site,address);
    const auto actual=cpu.storage().read_bytes(address,4);i.captured_operand={};i.captured_operand.size=4;std::copy_n(actual.begin(),4,i.captured_operand.bytes.begin());if(after_capture)after_capture();
    auto p=f.fp.prepare_instruction(i,b,f.flags);const auto completion=p.completion();f.fp.commit_instruction(p,f.flags);
    if(completion!=C::Advanced)throw UnsupportedCandidateNativeAbiPath("delivered comparison does not enter normal branch");
    const bool taken=f.flags.read(site==0x4148ECC8?0x41u:1u)!=0;return taken?0x4148EF2Au:site==0x4148ECC8?0x4148ECD5u:site==0x4148ED08?0x4148ED15u:0x4148ED87u;
}
void source_corridors(){
    for(U site:{0x4148ECC8u,0x4148ED08u,0x4148ED7Au})for(U ecx:{0x1000u,0xFFFFFF24u,0xFFFFFF25u}){
        if(site!=0x4148ED7A&&ecx!=0x1000)continue;
        for(U mode=0;mode<8;++mode){Storage memory;CpuInputs inputs;CandidateNativeAbiState cpu(memory,{0x1000,0x4000,"authored source component aliases"},inputs,71);cpu.define_register(R::Ecx,ecx);Case f;f.in.left_index=site==0x4148ECC8?1u:0u;Adapter b;
            const U address=site==0x4148ECC8?0x4206CDC0u:site==0x4148ED08?0x4206CEE4u:ecx+0xDCu;memory.put(address,0x40000000);
            if(mode<4){memory.available=mode;rejected([&]{(void)corridor(cpu,f,b,site);},"source short0..3 capture stops before prepare/branch");check(!b.executions&&f.in.reads.empty()&&f.flags.read(all)==0x895&&memory.writes.empty(),"short capture introduces no store or comparison effects");}
            else if(mode==4){memory.observer=[&](U a){memory.put(a,0x3F000000);};const U next=corridor(cpu,f,b,site);check(next!=(0x4148EF2Au),"changed source before capture produces greater/fallthrough");++memory_hardware;}
            else if(mode==5){const U next=corridor(cpu,f,b,site,[&]{memory.put(address,0);std::fill(memory.scratch.begin(),memory.scratch.end(),std::uint8_t{0});});check(next==0x4148EF2A&&word(b.last_instruction.captured_operand)==0x40000000,"borrowed source changes after capture cannot change owned4");++memory_hardware;}
            else if(mode==6){f.in.control=0x1F00;rejected([&]{(void)corridor(cpu,f,b,site);},"unsupported hardware prepare preserves source capture prefix");check(memory.reads==std::vector<std::pair<U,U>>{{address,4}}&&!b.executions&&memory.writes.empty()&&f.flags.read(all)==0x895,"no invented memory write or branch on prepare failure");}
            else{const U next=corridor(cpu,f,b,site);check(next==0x4148EF2A&&b.last_instruction.origin.memory_token==address&&b.last_instruction.origin.evidence_instruction==site,"actual source token/site and less branch");++memory_hardware;}
            check(inputs.gp.empty(),"absolute sites query no GP, defined dynamic ECX needs no opaque provider");
        }
        for(const auto& comparison:std::array<std::pair<U,U>,4>{{{0x3F000000,0},{0x40000000,1},{0x3F800000,0x40},{0x7FC12345,0x45}}}){
            Storage memory;CpuInputs inputs;CandidateNativeAbiState cpu(memory,{0x1000,0x4000,"actual branch component"},inputs,71);cpu.define_register(R::Ecx,ecx);Case f;f.in.left_index=site==0x4148ECC8?1u:0u;Adapter b;
            const U address=site==0x4148ECC8?0x4206CDC0u:site==0x4148ED08?0x4206CEE4u:ecx+0xDCu;memory.put(address,comparison.first);
            const bool expected_taken=site==0x4148ECC8?comparison.second!=0:comparison.second==1||comparison.second==0x45;
            check((corridor(cpu,f,b,site)==0x4148EF2A)==expected_taken&&f.flags.read(all)==comparison.second,"real memory comparison feeds literal greater less equal unordered JBE/JB consumer");++memory_hardware;
        }
    }
    // Include the genuine third-corridor prefix, with no invented right scratch.
    for(U prefix=0;prefix<=4;++prefix){Storage memory;CpuInputs inputs;CandidateNativeAbiState cpu(memory,{0x1000,0x4000,"real prefix component"},inputs,71);Case f;f.in.left_index=0;Adapter b;memory.put(0x42505204,0xFFFFFF25);memory.put(0x4205A518,0x3F800000);memory.put(1,0x40000000);
        const auto pointer=cpu.storage().read_bytes(0x42505204,4);B saved{};saved.size=4;std::copy_n(pointer.begin(),4,saved.bytes.begin());cpu.define_register(R::Ecx,word(saved));
        const auto low=cpu.storage().read_bytes(0x4205A518,4);std::array<std::uint8_t,16> moved{};std::copy_n(low.begin(),4,moved.begin());f.fp.write_field({F::XmmRegister,0},0,moved);
        memory.available=prefix;
        if(prefix<4){rejected([&]{(void)corridor(cpu,f,b,0x4148ED7A);},"short comparison capture retains actual MOV ECX/MOVSS prefix");check(!b.executions&&f.in.reads.empty()&&cpu.reg(R::Ecx).read()==0xFFFFFF25&&word(f.fp.read_field({F::XmmRegister,0},0,4))==0x3F800000&&f.flags.read(all)==0x895,"real source prefix effects survive failed following capture without rollback");}
        else{check(corridor(cpu,f,b,0x4148ED7A)==0x4148EF2A,"real MOV ECX/MOVSS prefix plus dynamic memory comparison");++memory_hardware;}
        check(memory.reads==std::vector<std::pair<U,U>>({{0x42505204,4},{0x4205A518,4},{1,4}})&&memory.writes.empty(),"real prefix order and no memory stores");}
}
void phases_and_poisoning(){
    for(U site:{0x4148ECC8u,0x4148ED08u,0x4148ED7Au}){Storage memory;CpuInputs inputs;CandidateNativeAbiState cpu(memory,{0x1000,0x4000,"phase component aliases"},inputs,71);cpu.define_register(R::Esp,0x2000);Case f;f.in.left_index=site==0x4148ECC8?1u:0u;f.in.phase=1;
        const auto call=cpu.begin_call(0x41000100,5);CandidateNativeOpaqueFpCall issued(call,cpu,f.fp,f.flags);issued.complete();f.flags.apply({all,0x895,0});const U address=site==0x4148ECC8?0x4206CDC0u:site==0x4148ED08?0x4206CEE4u:inputs.ecx+0xDCu;memory.put(address,0x40000000);memory.writes.clear();Adapter b;
        check(corridor(cpu,f,b,site)==0x4148EF2A,"current returned FP and dynamic GP phase");++memory_hardware;sparse(f.in);check(inputs.gp.size()==(site==0x4148ED7A?1u:0u),"GP acquired only for actual dynamic EA");f.in.others=true;const auto high=f.fp.read_field({F::XmmRegister,static_cast<std::uint8_t>(f.in.left_index)},4,12);check(high.bytes[0]==0x55+f.in.left_index&&f.in.reads.back().phase==1,"untouched high96 retains returned phase metadata");check(memory.writes.empty(),"numeric component invents no stores");
    }
    {Storage memory;CpuInputs inputs;CandidateNativeAbiState cpu(memory,{0x1000,0x4000,"poison aliases"},inputs,71);cpu.define_register(R::Esp,0x2000);Case f;Canned b;b.effect=normal();auto p=f.fp.prepare_instruction(request(),b,f.flags);const auto call=cpu.begin_call(0x41000100,5);CandidateNativeOpaqueFpCall issued(call,cpu,f.fp,f.flags);issued.fail();rejected([&]{(void)p.completion();},"joint opaque failure poisons memory output");rejected([&]{f.fp.commit_instruction(p,f.flags);},"joint opaque failure poisons memory commit");}
}
struct RegisterInputs final:CandidateNativeFpInputs{
    U left,right,control;std::array<std::uint8_t,16> scratch{};
    RegisterInputs(U a,U b,U c):left(a),right(b),control(c){}
    std::span<const std::uint8_t> get(K k,U at,U n){if(at||n!=4)throw UnsupportedCandidateNativeAbiPath("unused oldreg field");const auto b=bits(k==mx?control:k==K{F::XmmRegister,0}?left:k==K{F::XmmRegister,1}?right:throw UnsupportedCandidateNativeAbiPath("unused oldreg field"));scratch=b.bytes;return {scratch.data(),4};}
    std::span<const std::uint8_t> bytes_at_entry(K k,U at,U n)override{return get(k,at,n);}std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused oldreg phase");}
};
void compare_old_register_adapter(){
    fixtures::UcomissFixtureFp old;Adapter memory;const auto table=pairs();
    for(std::size_t n=0;n<28;++n){const auto& pair=table[n];RegisterInputs in(pair.left,pair.right,0x1F80);CandidateNativeFpState fp(in,71);CandidateNativeConditionState flags(71);auto i=request();i.xmm_destination=0;i.xmm_source=1;i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;i.captured_operand={};auto p=fp.prepare_instruction(i,old,flags);fp.commit_instruction(p,flags);++register_comparisons;
        Case f;f.in.left=pair.left;auto q=f.fp.prepare_instruction(request(pair.right),memory,f.flags);f.fp.commit_instruction(q,f.flags);check(flags.read(all)==f.flags.read(all)&&word(fp.read_field(mx,0,4))==word(f.fp.read_field(mx,0,4)),"unchanged oldreg adapter and genuine memory form agree on literal flags/status");++memory_hardware;}
}
}
int main(){try{requests_and_capabilities();masked_matrix();malformed_effects_and_oldreg();synthetic_delivery();same_field_and_condition_callbacks();tickets();source_corridors();phases_and_poisoning();compare_old_register_adapter();const auto& h=fc::fixtures::ucomiss_memory_host_info();
    std::ofstream report("ucomiss-memory21-component-evidence.json");report<<"{\"component\":\"same opcode21 memory4 only\",\"checks\":"<<(checks+1)<<",\"memory_hardware_instructions\":"<<memory_hardware<<",\"old_register_comparisons\":"<<register_comparisons<<",\"literal_base_pairs\":28,\"full278_integration\":false,\"unmasked_hardware\":false,\"cpuid1_eax\":"<<h.cpuid1_eax<<",\"cpuid1_ecx\":"<<h.cpuid1_ecx<<",\"cpuid1_edx\":"<<h.cpuid1_edx<<",\"raw_mxcsr_mask\":"<<h.raw_mxcsr_mask<<",\"effective_mxcsr_mask\":"<<h.effective_mxcsr_mask<<"}\n";check(report.good(),"memory21 evidence written");std::cout<<"memory UCOMISS checks: "<<checks<<"\n";return 0;
}catch(const std::exception& e){std::cerr<<"memory UCOMISS failure after "<<checks<<" checks: "<<e.what()<<"\n";return 1;}}
