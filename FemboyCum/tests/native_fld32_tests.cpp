#include "native_fld32_fixture.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;
using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;using B=CandidateNativeFpBytes;
using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using O=CandidateNativeFpOpcode;using C=CandidateNativeFpCompletion;using R=CandidateNativeRegister;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
constexpr U all=0x8D5;
std::size_t checks=0,hardware=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn&& fn,const char* why){bool caught=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B bytes(U n,U size){B b{};b.size=static_cast<std::uint8_t>(size);for(U i=0;i<size && i<4;++i)b.bytes[i]=static_cast<std::uint8_t>(n>>(8*i));return b;}
U integer(const B& b){U n=0;for(U i=0;i<b.size && i<4;++i)n|=U(b.bytes[i])<<(8*i);return n;}
std::span<const std::uint8_t> span(const B& b){return {b.bytes.data(),b.size};}
B literal(const char* hex){const std::string s=hex;B b{};b.size=static_cast<std::uint8_t>(s.size()/2);for(U i=0;i<b.size;++i)b.bytes[i]=static_cast<std::uint8_t>(std::stoul(s.substr(i*2,2),nullptr,16));return b;}
bool equal(const B& a,const B& b){return a.size==b.size && std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
I request(U bits=0x3F800000){I i{};i.opcode=O::Fld32;i.origin.evidence_instruction=0x4137118C;i.origin.memory_token=0x20AC;i.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand=bytes(bits,4);std::fill(i.captured_operand.bytes.begin()+4,i.captured_operand.bytes.end(),std::uint8_t{0xD5});return i;}
struct Read{W phase;K field;U offset,count;};
struct Inputs final:CandidateNativeFpInputs{
    U control=0x037F,status=0,tags=0xFFFF;bool allow_other=false,short_read=false;
    std::array<std::uint8_t,16> scratch{};std::vector<Read> reads;std::function<void(K)> on_read;
    std::span<const std::uint8_t> get(W phase,K key,U offset,U count){
        reads.push_back({phase,key,offset,count});if(on_read)on_read(key);
        U value=0;if(key==cw)value=control;else if(key==sw)value=status;else if(key==tw)value=tags;
        else{if(!allow_other)throw UnsupportedCandidateNativeAbiPath("unconsumed raw/XMM/MXCSR/environment unavailable");value=static_cast<U>(phase)+0xA1234500;}
        for(U n=0;n<count;++n)scratch[n]=static_cast<std::uint8_t>(value>>(((offset+n)%4)*8));
        return {scratch.data(),count-(short_read && count?1u:0u)};
    }
    std::span<const std::uint8_t> bytes_at_entry(K k,U o,U n)override{return get(0,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase p,K k,U o,U n)override{return get(p.ordinal,k,o,n);}
};
struct Case{Inputs in;CandidateNativeFpState fp{in,71};CandidateNativeConditionState flags{71};Case(){flags.apply({all,0x895,0});}};
struct Canned final:CandidateNativeFpInstructionBackend{E e{};std::size_t calls=0;std::function<void()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{++calls;if(action)action();return e;}};
E valid(){E e{};e.completion=C::Advanced;e.writes[e.write_count++]={sw,0,bytes(0x3800,2)};e.writes[e.write_count++]={tw,0,bytes(0x3FFF,2)};e.writes[e.write_count++]={{F::X87PhysicalRegister,7},0,literal("0000000000000080ff3f")};e.detected_x87_causes=std::uint16_t{0};e.pending_x87_causes_after=std::uint16_t{0};return e;}
void commit(Case& f,const I& i,CandidateNativeFpInstructionBackend& backend){auto p=f.fp.prepare_instruction(i,backend,f.flags);check(p.completion()==C::Advanced,"normal FLD32 completion");check(p.writeback()==CandidateNativeFpWriteback::None && p.result_bytes().size==0,"FLD32 never exports external result");f.fp.commit_instruction(p,f.flags);}
void sparse(const Inputs& in){check(in.reads.size()==3,"exactly three sparse numeric acquisitions");for(const auto& r:in.reads)check((r.field==cw||r.field==sw||r.field==tw)&&r.offset==0&&r.count==2,"only exact CW SW TW input words");}

struct Operand{U bits;const char* raw;U tag,cause;};
const std::array<Operand,19> operands{{
 {0x00000000,"00000000000000000000",1,0},{0x80000000,"00000000000000000080",1,0},
 {0x3F800000,"0000000000000080ff3f",0,0},{0xBF800000,"0000000000000080ffbf",0,0},
 {0x3FC00000,"00000000000000c0ff3f",0,0},{0x40000000,"00000000000000800040",0,0},
 {0x00800000,"0000000000000080813f",0,0},{0x80800000,"000000000000008081bf",0,0},
 {0x7F7FFFFF,"0000000000ffffff7e40",0,0},{0x00000001,"00000000000000806a3f",0,2},
 {0x80000001,"00000000000000806abf",0,2},{0x007FFFFF,"0000000000feffff803f",0,2},
 {0x7F800000,"0000000000000080ff7f",2,0},{0xFF800000,"0000000000000080ffff",2,0},
 {0x7FC00000,"00000000000000c0ff7f",2,0},{0xFFC12345,"00000000004523c1ffff",2,0},
 {0x7F800001,"00000000000100c0ff7f",2,1},{0xFF812345,"00000000004523c1ffff",2,1},
 {0x7FFFFFFF,"0000000000ffffffff7f",2,0}
}};
void enum_requests(){
    const std::array<O,28> values{O::Stmxcsr,O::Fnstcw,O::Wait,O::Fldcw,O::FnstswAx,O::Fld64,O::Fst64,O::Fstp64,O::Fstp32,O::Frndint,O::FxchSt,O::FaddSt,O::FucomSt,O::FstpSt,O::Addsd,O::CmpNlePd,O::Ucomisd,O::Cvtsi2ss,O::Mulss,O::Cvtss2sd,O::Cvttss2si,O::Ucomiss,O::Addss,O::Subss,O::Sqrtss,O::Divss,O::CmpLtSs,O::Fld32};
    for(U n=0;n<values.size();++n)check(static_cast<U>(values[n])==n,"all old opcode values retained, FLD32 appended27");
    for(U n=0;n<=17;++n)if(n!=4){Case f;Canned b;b.e=valid();auto i=request();i.captured_operand.size=static_cast<std::uint8_t>(n);rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"non-four captured operand rejected");check(b.calls==0&&f.in.reads.empty(),"malformed request rejected before backend/input");}
    for(auto kind:{CandidateNativeFpOperandKind::None,CandidateNativeFpOperandKind::XmmRegister,CandidateNativeFpOperandKind::CapturedSigned32}){Case f;Canned b;b.e=valid();auto i=request();i.operand_kind=kind;rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"foreign FLD32 operand kind");check(b.calls==0,"bad operand never reaches backend");}
    for(U index=1;index<=8;++index)for(U which=0;which<3;++which){Case f;Canned b;b.e=valid();auto i=request();if(which==0)i.xmm_destination=static_cast<std::uint8_t>(index);if(which==1)i.xmm_source=static_cast<std::uint8_t>(index);if(which==2)i.logical_st_index=static_cast<std::uint8_t>(index);rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"unused FLD32 index canonical zero");check(b.calls==0,"unused-index rejection precedes backend");}
}
void masked_matrix(){
    const auto indefinite=literal("00000000000000c0ffff");
    for(U top=0;top<8;++top)for(U target_tag=0;target_tag<4;++target_tag)
    for(U pc:{0u,2u,3u})for(U rc=0;rc<4;++rc)for(U sticky=0;sticky<8;++sticky)for(const auto& operand:operands){
        Case f;NativeFld32Fixture b;const U target=(top+7)&7;
        f.in.control=0x007F|(pc<<8)|(rc<<10);
        // Other full tags deliberately include all classes independently of
        // scratch occupancy, and every old raw payload remains unavailable.
        f.in.tags=(0xE4E4&~(3u<<(target*2)))|(target_tag<<(target*2));
        const U causes=(sticky&1?1u:0u)|(sticky&2?2u:0u)|(sticky&4?0x40u:0u);
        f.in.status=(top<<11)|causes|0x4700;
        auto i=request(operand.bits);auto p=f.fp.prepare_instruction(i,b,f.flags);
        check(b.last_host_restored&&b.executions==1,"one masked hardware instruction restores full host context");++hardware;
        check(p.completion()==C::Advanced&&p.writeback()==CandidateNativeFpWriteback::None&&p.result_bytes().size==0,"masked FLD raw destination only");
        check(integer(f.fp.read_field(sw,0,2))==f.in.status,"preparation does not commit status");
        f.fp.commit_instruction(p,f.flags);sparse(f.in);
        const bool occupied=target_tag!=3;const U cause=occupied?1:operand.cause;
        const U expected_tag=occupied?2:operand.tag;
        check(equal(f.fp.read_field({F::X87PhysicalRegister,static_cast<std::uint8_t>(target)},0,10),occupied?indefinite:literal(operand.raw)),"literal raw80 result including indefinite and NaN payload");
        check(integer(f.fp.read_field(tw,0,2))==((f.in.tags&~(3u<<(target*2)))|(expected_tag<<(target*2))),"only target full tag changes, all other virtual classes retained");
        const U status=integer(f.fp.read_field(sw,0,2));
        check((status&0x3F)==((f.in.status&0x3F)|cause),"sticky IE DE retained and stack overflow wins over denormal/SNaN");
        check((status&0x3A00)==((target<<11)|(occupied?0x200u:0u)),"TOP decrements and defined C1 follows overflow");
        check((status&0x40)==((f.in.status&0x40)|(occupied?0x40u:0u)),"old sticky SF retained");
        check(!(status&0x8080)&&f.flags.read(all)==0x895,"masked status coherent and all integer conditions unchanged");
        for(F field:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})
            rejected([&]{(void)f.fp.read_field({field,0},0,field==F::X87InstructionPointer||field==F::X87DataPointer?4:2);},"unknown runtime environment is explicitly unbound");
    }
}
void rejected_hardware_domains(){
    for(U mode=0;mode<5;++mode){Case f;NativeFld32Fixture b;if(mode==0)f.in.control&=~1u;if(mode==1)f.in.control=(f.in.control&~0x300u)|0x100;if(mode==2)f.in.status=0x8080;if(mode==3)f.in.control|=0x8000;if(mode==4)f.in.control&=~0x40u;
        rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"unsupported hardware domain rejected");check(b.executions==0&&f.flags.read(all)==0x895,"rejected hardware domain never loads host scratch");}
    Case f;f.in.short_read=true;NativeFld32Fixture b;rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"short current FP word rejected");check(b.executions==0,"short before input executes no hardware");
}
void malformed_effects(){
    std::vector<std::function<void(E&)>> bad{
      [](E& e){e.write_count=2;},[](E& e){e.writes[0].captured.size=1;},[](E& e){e.writes[1].captured.size=1;},
      [](E& e){e.writes[2].captured.size=9;},[](E& e){e.writes[2].field.index=6;},[](E& e){e.writes[2].captured.bytes[0]^=1;},
      [](E& e){e.writes[1].captured=bytes(0x7FFF,2);},[](E& e){e.writes[1].captured=bytes(0x3FFE,2);},
      [](E& e){e.writes[0].captured=bytes(0x3000,2);},[](E& e){e.writes[0].captured=bytes(0x3A00,2);},
      [](E& e){e.writes[0].captured=bytes(0x3840,2);},[](E& e){e.writes[0].captured=bytes(0x3802,2);},
      [](E& e){e.writes[e.write_count++]={cw,0,bytes(0x37F,2)};},[](E& e){e.writes[e.write_count++]={{F::Mxcsr,0},0,bytes(0x1F80,4)};},
      [](E& e){e.writes[e.write_count++]={{F::XmmRegister,0},0,bytes(0,4)};},[](E& e){e.writes[e.write_count++]=e.writes[2];},
      [](E& e){e.unbound_environment_fields[e.unbound_environment_count++]=sw;},
      [](E& e){e.conditions={1,0,0};},[](E& e){e.conditions={0,1,0};},
      [](E& e){e.writeback=CandidateNativeFpWriteback::Produced;e.result=bytes(1,4);},
      [](E& e){e.writeback=CandidateNativeFpWriteback::Suppressed;},[](E& e){e.detected_x87_causes.reset();},
      [](E& e){e.detected_x87_causes=std::uint16_t{1};},[](E& e){e.pending_x87_causes_after.reset();},[](E& e){e.pending_x87_causes_after=std::uint16_t{1};},
      [](E& e){e.delivery=CandidateNativeFpDelivery{};},[](E& e){e.completion=C::Unspecified;},
      [](E& e){e.writes[e.write_count++]={{F::X87InstructionPointer,0},0,bytes(0x4137118C,4)};}
    };
    for(const auto& change:bad){Case f;Canned b;b.e=valid();change(b.e);rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"malformed FLD32 delta rejected");check(integer(f.fp.read_field(sw,0,2))==0&&integer(f.fp.read_field(tw,0,2))==0xFFFF&&f.flags.read(all)==0x895,"malformed delta commits neither state");rejected([&]{(void)f.fp.read_field({F::X87PhysicalRegister,7},0,10);},"malformed delta publishes no target");}
    {Case f;Canned b;b.e=valid();b.e.writes[0].captured=bytes(0x7D00,2);commit(f,request(),b);check((integer(f.fp.read_field(sw,0,2))&0x4500)==0x4500,"undefined C0 C2 C3 observations not constrained");}
    {Case f;f.in.status=1;Canned b;b.e=valid();rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"already sticky IE cannot be cleared");}
}
void synthetic_unmasked_and_delivery(){
    // Protocol-only envelopes, never sent to the masked hardware adapter.
    {Case f;f.in.control=0x37E;Canned b;b.e=valid();b.e.write_count=1;b.e.writes[0].captured=bytes(0x8081,2);b.e.detected_x87_causes=std::uint16_t{1};b.e.pending_x87_causes_after=std::uint16_t{1};commit(f,request(0x7F800001),b);check(integer(f.fp.read_field(sw,0,2))==0x8081&&integer(f.fp.read_field(tw,0,2))==0xFFFF,"unmasked invalid suppresses raw/TW and TOP");rejected([&]{(void)f.fp.read_field({F::X87PhysicalRegister,7},0,10);},"suppressed invalid has no raw result");}
    {Case f;f.in.control=0x37D;Canned b;b.e=valid();b.e.writes[0].captured=bytes(0xB882,2);b.e.writes[2].captured=literal("00000000000000806a3f");b.e.detected_x87_causes=std::uint16_t{2};b.e.pending_x87_causes_after=std::uint16_t{2};commit(f,request(1),b);check(equal(f.fp.read_field({F::X87PhysicalRegister,7},0,10),literal("00000000000000806a3f")),"specific unmasked DE still pushes raw80");}
    {Case f;f.in.control=0x37E;f.in.tags=0x3FFF;Canned b;b.e=valid();b.e.write_count=1;b.e.writes[0].captured=bytes(0x82C1,2);b.e.detected_x87_causes=std::uint16_t{1};b.e.pending_x87_causes_after=std::uint16_t{1};commit(f,request(1),b);check(integer(f.fp.read_field(sw,0,2))==0x82C1&&integer(f.fp.read_field(tw,0,2))==0x3FFF,"synthetic unmasked stack invalid preserves TOP/tags and sets IE SF C1");}
    for(bool denormal:{false,true})for(bool missing_detection:{false,true}){Case f;f.in.status=denormal?2u:1u;Canned b;b.e=valid();b.e.writes[0].captured=bytes(0x3800|f.in.status,2);b.e.writes[1].captured=bytes(denormal?0x3FFF:0xBFFF,2);b.e.writes[2].captured=literal(denormal?"00000000000000806a3f":"00000000000100c0ff7f");b.e.detected_x87_causes=static_cast<std::uint16_t>(missing_detection?0u:f.in.status);if(missing_detection)rejected([&]{(void)f.fp.prepare_instruction(request(denormal?1u:0x7F800001u),b,f.flags);},"sticky exception is still newly detected, not set difference");else commit(f,request(denormal?1u:0x7F800001u),b);}
    for(U failure=0;failure<6;++failure){Case f;f.in.control=0x37E;f.in.status=0x8081;Canned b;b.e={};b.e.completion=C::ExceptionDelivered;b.e.detected_x87_causes=std::uint16_t{0};b.e.pending_x87_causes_after=std::uint16_t{1};auto i=request();b.e.delivery=CandidateNativeFpDelivery{16,0x8081,0,1,i.origin,{}};
        if(failure==1)b.e.delivery->native_vector=19;if(failure==2)b.e.delivery->unmasked_causes=0;if(failure==3)b.e.delivery->delivery_origin.memory_token=1;if(failure==4)b.e.detected_x87_causes=std::uint16_t{1};if(failure==5)b.e.writes[b.e.write_count++]={tw,0,bytes(0x3FFF,2)};
        if(failure)rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"bad synthetic delivery envelope");else{auto p=f.fp.prepare_instruction(i,b,f.flags);check(p.completion()==C::ExceptionDelivered&&p.delivery()->native_vector==16,"mapped prior pending delivery exposed");f.fp.commit_instruction(p,f.flags);check(f.in.reads.size()==2&&f.flags.read(all)==0x895,"delivered envelope demands only CW SW and leaves flags");}
    }
    {Case f;f.in.control=0x37D;Canned b;b.e=valid();b.e.write_count=1;b.e.writes[0].captured=bytes(0x8082,2);b.e.detected_x87_causes=std::uint16_t{2};b.e.pending_x87_causes_after=std::uint16_t{2};rejected([&]{(void)f.fp.prepare_instruction(request(1),b,f.flags);},"unmasked DE cannot be blanket-suppressed");}
}
void origins(){
    const std::array<F,5> fields{F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector,F::X87Opcode};
    const std::array<U,5> values{0x71234567,0x23,0x20AC,0x2B,0x186};
    for(U mask=0;mask<32;++mask){Case f;Canned b;b.e=valid();auto i=request();i.origin.memory_token.reset();
        if(mask&1)i.origin.virtual_instruction=values[0];if(mask&2)i.origin.code_selector=static_cast<std::uint16_t>(values[1]);if(mask&4)i.origin.memory_token=values[2];if(mask&8)i.origin.data_selector=static_cast<std::uint16_t>(values[3]);if(mask&16)i.origin.x87_opcode=static_cast<std::uint16_t>(values[4]);
        for(U n=0;n<5;++n)if(mask&(1u<<n))b.e.writes[b.e.write_count++]={{fields[n],0},0,bytes(values[n],n==0||n==2?4:2)};else b.e.unbound_environment_fields[b.e.unbound_environment_count++]={fields[n],0};
        commit(f,i,b);sparse(f.in);for(U n=0;n<5;++n)if(mask&(1u<<n))check(integer(f.fp.read_field({fields[n],0},0,n==0||n==2?4:2))==values[n],"exact genuinely mapped full-width origin field");else rejected([&]{(void)f.fp.read_field({fields[n],0},0,n==0||n==2?4:2);},"unmapped environment no evidence/zero/old fallback");
    }
    for(U bad=0;bad<4;++bad){Case f;Canned b;b.e=valid();auto i=request();i.origin.virtual_instruction=0x70000000;i.origin.x87_opcode=std::uint16_t{0x186};if(bad==0)b.e.writes[b.e.write_count++]={{F::X87InstructionPointer,0},0,bytes(0x4137118C,4)};if(bad==1)b.e.writes[b.e.write_count++]={{F::X87InstructionPointer,0},0,bytes(0,2)};if(bad==2){i.origin.x87_opcode=std::uint16_t{0x8186};b.e.writes[b.e.write_count++]={{F::X87Opcode,0},0,bytes(0x8186,2)};}if(bad==3){i.origin.virtual_instruction.reset();b.e.writes[b.e.write_count++]={{F::X87InstructionPointer,0},0,bytes(0,4)};}rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);},"invalid environment origin/width/FOP rejected");}
    {Case f;f.in.allow_other=true;Canned b;b.e=valid();auto i=request();i.origin.virtual_instruction=0x76543210;commit(f,i,b);sparse(f.in);check(integer(f.fp.read_field({F::X87InstructionPointer,0},0,4))==0xA1234500,"genuinely policy-preserved origin stays old lazy metadata even when new origin supplied");}
}
void generations_tickets(){
    for(bool fp_only:{false,true}){Case f;Canned b;b.e=valid();bool fired=false;f.in.on_read=[&](K){if(fired)return;fired=true;if(fp_only){const auto value=bytes(0xABCD,2);f.fp.write_field({F::XmmRegister,7},0,span(value));}else f.flags.apply({1,0,0});};
        rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"shape-valid validator callback mutation invalidates both-generation ticket");check(fired&&b.calls==1,"reentrancy occurs inside validator after canned backend");f.in.on_read={};check(integer(f.fp.read_field(sw,0,2))==0&&integer(f.fp.read_field(tw,0,2))==0xFFFF,"validator reentrancy never stages numeric writes");rejected([&]{(void)f.fp.read_field({F::X87PhysicalRegister,7},0,10);},"validator stale result never exposed");}
    for(bool fp_only:{false,true}){Case f;Canned b;b.e=valid();b.action=[&]{if(fp_only){auto n=bytes(1,1);f.fp.write_field({F::XmmRegister,6},0,span(n));}else f.flags.apply({1,0,0});};rejected([&]{(void)f.fp.prepare_instruction(request(),b,f.flags);},"backend generation mutation invalidates result");}
    {Case f;Canned b;b.e=valid();auto p=f.fp.prepare_instruction(request(),b,f.flags);auto moved=std::move(p);rejected([&]{(void)p.completion();},"moved FLD ticket");f.fp.commit_instruction(moved,f.flags);rejected([&]{f.fp.commit_instruction(moved,f.flags);},"double FLD commit");rejected([&]{(void)moved.result_bytes();},"committed output stale");}
    {Case f,g;Canned b;b.e=valid();auto p=f.fp.prepare_instruction(request(),b,f.flags);rejected([&]{g.fp.commit_instruction(p,g.flags);},"foreign FLD state commit");f.fp.commit_instruction(p,f.flags);}
    for(U mode=0;mode<2;++mode){Case f;Canned b;b.e=valid();auto p=f.fp.prepare_instruction(request(),b,f.flags);if(mode==0)f.flags.apply({1,0,0});if(mode==1){const auto n=bytes(1,1);f.fp.write_field({F::XmmRegister,0},0,span(n));}rejected([&]{(void)p.completion();},"stale or poisoned FLD accessor");rejected([&]{f.fp.commit_instruction(p,f.flags);},"stale or poisoned FLD commit");}
    std::unique_ptr<CandidateNativePreparedFpInstruction> expired;
    {Case f;Canned b;b.e=valid();expired=std::make_unique<CandidateNativePreparedFpInstruction>(f.fp.prepare_instruction(request(),b,f.flags));}
    rejected([&]{(void)expired->completion();},"expired FLD invocation");
}

struct Storage final:CandidateStorageEffects{
    std::array<std::uint8_t,0x10000> data{};std::vector<char> events;U fail_store=4,short_count=4;std::function<void(U)> before_read;
    std::span<std::uint8_t> bind_bytes(U a,U n)override{if(a>data.size()||n>data.size()-a)throw UnsupportedCandidateNativeAbiPath("component backing missing");return {data.data()+a,n};}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{events.push_back('R');if(before_read)before_read(a);return bind_bytes(a,std::min(n,short_count));}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{events.push_back('W');for(U n=0;n<b.size();++n){if(n==fail_store)throw UnsupportedCandidateNativeAbiPath("component partial store");data[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unused");}void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused");}
};
struct Abi final:CandidateNativeAbiInputs{
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{throw UnsupportedCandidateNativeAbiPath("unused component stack phase");}
    U register_after_call(CandidateNativeCallPhase,R r)override{return r==R::Esp?0x3000:0x4000;}
    U exception_chain_head_at_entry()override{throw UnsupportedCandidateNativeAbiPath("unused component entry FS0");}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{throw UnsupportedCandidateNativeAbiPath("unused component returned FS0");}
};
// Actual authored component corridor only. These two instructions do not imply
// full adjustment402/prescreen185/secondary99 integration or OS fault priority.
void corridor(CandidateNativeAbiState& cpu,Case& f,NativeFld32Fixture& backend,U site,U xmm,std::function<void()> after_capture={}){
    const bool adjustment=site==0x4137118C;const U address=cpu.reg(adjustment?R::Esi:R::Ebp).read()+(adjustment?0xACu:0xFFFFFFD4u);
    const auto low=f.fp.read_field({F::XmmRegister,static_cast<std::uint8_t>(xmm)},0,4);
    cpu.write_stack_bytes(address,span(low));
    auto i=request();i.origin.evidence_instruction=site;i.origin.memory_token=address;
    const U read_address=cpu.reg(adjustment?R::Esi:R::Ebp).read()+(adjustment?0xACu:0xFFFFFFD4u);
    i.origin.memory_token=read_address;
    const auto captured=cpu.read_stack_bytes(read_address,4);if(captured.size()!=4)throw UnsupportedCandidateNativeAbiPath("short component FLD read");
    i.captured_operand={};i.captured_operand.size=4;std::copy_n(captured.begin(),4,i.captured_operand.bytes.begin());
    if(after_capture)after_capture();commit(f,i,backend);
}
void source_corridors(){
    for(U site:{0x4137118Cu,0x41479522u,0x4148C799u})for(U mode=0;mode<13;++mode){
        Storage storage;Abi abi;CandidateNativeAbiState cpu(storage,{0,0x10000,"authored component checked aliases"},abi,71);cpu.define_register(R::Esi,0x2000);cpu.define_register(R::Ebp,0x2200);
        Case f;NativeFld32Fixture backend;const U xmm=site==0x4137118C?3u:1u,address=site==0x4137118C?0x20ACu:0x21D4u;
        const auto value=bytes(0x3F800000,4);f.fp.write_field({F::XmmRegister,static_cast<std::uint8_t>(xmm)},0,span(value));
        const std::array<std::uint8_t,4> sentinel{0xA1,0xB2,0xC3,0xD4};std::copy(sentinel.begin(),sentinel.end(),storage.data.begin()+address);
        for(U n=0;n<4;++n)check(sentinel[n]!=value.bytes[n],"component prefix sentinel differs at every byte");
        if(mode<4){storage.fail_store=mode;rejected([&]{corridor(cpu,f,backend,site,xmm);},"component store prefix stops before FLD");for(U n=0;n<4;++n)check(storage.data[address+n]==(n<mode?value.bytes[n]:sentinel[n]),"exact retained store prefix");check(backend.executions==0&&storage.events==std::vector<char>{'W'},"failed store has no later read or numeric push");}
        else if(mode<8){storage.short_count=mode-4;rejected([&]{corridor(cpu,f,backend,site,xmm);},"separate short FLD read");check(std::equal(value.bytes.begin(),value.bytes.begin()+4,storage.data.begin()+address)&&backend.executions==0,"completed MOVSS store retained after short read");}
        else if(mode==8){storage.before_read=[&](U a){const auto changed=bytes(0x40000000,4);std::copy_n(changed.bytes.begin(),4,storage.data.begin()+a);};corridor(cpu,f,backend,site,xmm);check(equal(f.fp.read_field({F::X87PhysicalRegister,7},0,10),literal("00000000000000800040")),"FLD separately consumes changed current backing, not earlier XMM");++hardware;}
        else if(mode==9){corridor(cpu,f,backend,site,xmm,[&]{std::fill_n(storage.data.begin()+address,4,std::uint8_t{0});});check(equal(f.fp.read_field({F::X87PhysicalRegister,7},0,10),literal("0000000000000080ff3f")),"captured4 owns borrowed bytes after backing changes");++hardware;}
        else if(mode>=11){if(mode==11)f.in.control=0x37E;else f.in.short_read=true;rejected([&]{corridor(cpu,f,backend,site,xmm);},"prepare failure after completed store and captured4");check(std::equal(value.bytes.begin(),value.bytes.begin()+4,storage.data.begin()+address)&&backend.executions==0,"prepare failure retains source memory without numeric push");}
        else{corridor(cpu,f,backend,site,xmm);check(storage.events==std::vector<char>({'W','R'}),"source MOVSS precedes independent FLD read");check(equal(f.fp.read_field({F::X87PhysicalRegister,7},0,10),literal("0000000000000080ff3f")),"component literal raw80 result");++hardware;}
    }
}
void opaque_phase(){
    {Storage backing;Abi inputs;CandidateNativeAbiState state(backing,{0,0x10000,"authored poison aliases"},inputs,71);state.define_register(R::Esp,0x1800);Case f;Canned b;b.e=valid();auto p=f.fp.prepare_instruction(request(),b,f.flags);const auto call=state.begin_call(0x41370E0B,3);CandidateNativeOpaqueFpCall issued(call,state,f.fp,f.flags);issued.fail();rejected([&]{(void)p.completion();},"joint opaque failure poisons prepared FLD output");rejected([&]{f.fp.commit_instruction(p,f.flags);},"joint opaque failure poisons FLD commit");}

    Storage storage;Abi abi;CandidateNativeAbiState cpu(storage,{0,0x10000,"authored phase aliases"},abi,71);cpu.define_register(R::Esp,0x1000);for(U n=0;n<8;++n)if(n!=static_cast<U>(R::Esp))cpu.define_register(static_cast<R>(n),0x5000+n);
    Case f;f.in.allow_other=true;const auto call=cpu.begin_call(0x41370E0B,3);CandidateNativeOpaqueFpCall opaque(call,cpu,f.fp,f.flags);opaque.complete();f.flags.apply({all,0x40,0});
    NativeFld32Fixture backend;commit(f,request(),backend);++hardware;sparse(f.in);for(const auto& read:f.in.reads)check(read.phase==call.phase.ordinal,"numeric words come from exact current opaque phase");
    check(integer(f.fp.read_field({F::X87PhysicalRegister,0},0,4))==0xA1234501,"untouched raw metadata retains original returned phase");check(integer(f.fp.read_field({F::XmmRegister,6},0,4))==0xA1234501,"untouched XMM retains returned phase without earlier acquisition");
}
}
int main(){try{enum_requests();masked_matrix();rejected_hardware_domains();malformed_effects();synthetic_unmasked_and_delivery();origins();generations_tickets();source_corridors();opaque_phase();
    std::ofstream report("fld32-component-evidence.json");report<<"{\"component\":\"ordinary FLD32 only\",\"checks\":"<<checks<<",\"masked_hardware_instructions\":"<<hardware<<",\"full402_185_99_integration\":false,\"unmasked_hardware\":false,\"original_execution\":false}\n";check(report.good(),"component evidence written");
    std::cout<<"FLD32 checks: "<<checks<<"\n";return 0;}catch(const std::exception& e){std::cerr<<"FLD32 failure after "<<checks<<" checks: "<<e.what()<<"\n";return 1;}}
