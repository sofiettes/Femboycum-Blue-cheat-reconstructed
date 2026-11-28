#include "native_rsqrtss_fixture.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <functional>
#include <iostream>
#include <xmmintrin.h>
#include <vector>
namespace {
using U=std::uint32_t;using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using B=fc::CandidateNativeFpBytes;using I=fc::CandidateNativeFpInstruction;using E=fc::CandidateNativeFpInstructionEffects;
using O=fc::CandidateNativeFpOpcode;using Kind=fc::CandidateNativeFpOperandKind;
std::size_t checks{};
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B bytes(U value){B b{};b.size=4;for(U n=0;n<4;++n)b.bytes[n]=std::uint8_t(value>>(n*8));return b;}
U word(B b){check(b.size==4,"exact unary low32 output");U value=0;for(U n=0;n<4;++n)value|=U(b.bytes[n])<<(n*8);return value;}
struct Inputs final:fc::CandidateNativeFpInputs {
    U source,destination,source_value;bool missing_destination{};std::vector<std::array<U,4>> reads;
    std::array<std::uint8_t,16> scratch{};std::function<void()> hook;
    Inputs(U d,U s,U value):source(s),destination(d),source_value(value){}
    std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{
        reads.push_back({U(key.field),key.index,offset,count});
        if(key.field!=F::XmmRegister||(key.index!=source&&key.index!=destination)||offset+count>16)
            throw fc::UnsupportedCandidateNativeAbiPath("unconsumed virtual control/environment unavailable");
        if(missing_destination&&key.index==destination&&source!=destination&&offset==0)
            throw fc::UnsupportedCandidateNativeAbiPath("unconsumed old destination unavailable");
        const U value=key.index==source?source_value:0xDEADBEEF;
        for(U n=0;n<16;++n)scratch[n]=n<4?std::uint8_t(value>>(n*8)):std::uint8_t(0xA0+n);
        if(hook)hook();return {scratch.data()+offset,count};
    }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("unissued unary phase");}
};
struct Case {
    Inputs input;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;I instruction{};
    Case(U source,U destination=3,U source_register=7,bool memory=false):input(destination,source_register,source),fp(input,36),flags(36){
        instruction.opcode=O::Rsqrtss;instruction.xmm_destination=std::uint8_t(destination);
        instruction.xmm_source=memory?0:std::uint8_t(source_register);
        instruction.operand_kind=memory?Kind::CapturedMemory:Kind::XmmRegister;
        if(memory)instruction.captured_operand=bytes(source);flags.apply({0x8D5,0x895,0});
    }
};
U execute(Case& c,NativeRsqrtssFixture& backend){
    auto ticket=c.fp.prepare_instruction(c.instruction,backend,c.flags);
    const auto expected=c.instruction.operand_kind==Kind::CapturedMemory?std::vector<std::array<U,4>>{}:
        std::vector<std::array<U,4>>{{U(F::XmmRegister),c.instruction.xmm_source,0,4}};
    check(c.input.reads==expected,"unary source alone is acquired; no destination, high lane, MXCSR or x87 input");
    check(ticket.completion()==fc::CandidateNativeFpCompletion::Advanced&&ticket.result_bytes().size==0,"unary instruction has no external memory or delivered-FP result");
    c.fp.commit_instruction(ticket,c.flags);const U result=word(c.fp.read_field({F::XmmRegister,c.instruction.xmm_destination},0,4));
    check(c.flags.read(0x8D5)==0x895&&backend.last_host_restored,"unary result preserves shared conditions and saved host context");
    const auto upper=c.fp.read_field({F::XmmRegister,c.instruction.xmm_destination},4,12);
    for(U n=0;n<12;++n)check(upper.bytes[n]==0xA4+n,"all upper96 destination bytes retain their lazy source");return result;
}
void numerical(NativeRsqrtssFixture& backend){
    struct Literal{U source,result;};
    constexpr Literal literals[]{{0,0x7F800000},{0x80000000,0xFF800000},{1,0x7F800000},{0x80000001,0xFF800000},
        {0x007FFFFF,0x7F800000},{0x807FFFFF,0xFF800000},{0x7F800000,0},{0xFF800000,0xFFC00000},
        {0xBF800000,0xFFC00000},{0x7FC12345,0x7FC12345},{0xFFC54321,0xFFC54321},{0x7F812345,0x7FC12345},{0xFF812345,0xFFC12345}};
    for(const auto& row:literals)for(U d=0;d<8;++d)for(U form=0;form<3;++form){
        Case c(row.source,d,form?((d+3)&7):d,form==2);c.input.missing_destination=form!=0;
        check(execute(c,backend)==row.result,"literal signedzero/denormal/negative/infinity/NaN unary bits");
    }
    U random=0xF17AB395;
    for(U n=0;n<384;++n){random=random*1664525u+1013904223u;const U source=0x00800000u+(random%0x7F000000u);
        U expected=0;for(U form=0;form<3;++form){Case c(source,n&7,form?((n+3)&7):(n&7),form==2);const U result=execute(c,backend);
            if(form==0)expected=result;else check(result==expected,"self/distinct/captured4 forms produce identical actual estimate");}
        const double actual=double(std::bit_cast<float>(expected)),input=double(std::bit_cast<float>(source));
        check(std::abs(actual*std::sqrt(input)-1.0)<=1.5/4096.0+1e-12,"independent positive-normal estimate obeys IntelSDM relative-error bound");
    }
    const U saved=_mm_getcsr();U expected=0;
    try{for(U rc=0;rc<4;++rc)for(U daz=0;daz<2;++daz)for(U ftz=0;ftz<2;++ftz)for(U sticky:{0u,0x3Fu}){
        const U control=0x1F80|(rc<<13)|(daz<<6)|(ftz<<15)|sticky;
        if(control&~backend.mxcsr_mask)continue;
        _mm_setcsr(control);
        Case c(0x40400000);const U result=execute(c,backend);check(_mm_getcsr()==control,"actual host control/sticky image restored after unary adapter");
        if(!expected)expected=result;check(result==expected,"RSQRTSS estimate is independent of current host RC/DAZ/FTZ and sticky status");
    }}catch(...){_mm_setcsr(saved);throw;}_mm_setcsr(saved);
}
struct Canned final:fc::CandidateNativeFpInstructionBackend {
    E effect{};U calls{};E prepare_instruction(const I&,const fc::CandidateNativeFpReadView&)override{++calls;return effect;}
};
E normal(){E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.writes[0]={{F::XmmRegister,3},0,bytes(0x3F800000)};e.write_count=1;return e;}
void protocol(NativeRsqrtssFixture& hardware){
    check(U(O::Rsqrtss)==36&&U(O::CmpEqPs)==35,"new opcode appends stable values");
    Case example(0x3F800000);std::vector<I> bad;
    for(Kind kind:{Kind::None,Kind::CapturedSigned32}){auto i=example.instruction;i.operand_kind=kind;bad.push_back(i);}
    for(U count:{0u,1u,3u,8u,16u}){auto i=example.instruction;i.operand_kind=Kind::CapturedMemory;i.xmm_source=0;i.captured_operand.size=std::uint8_t(count);bad.push_back(i);}
    {auto i=example.instruction;i.xmm_destination=8;bad.push_back(i);}
    {auto i=example.instruction;i.logical_st_index=1;bad.push_back(i);}
    {auto i=example.instruction;i.captured_operand.size=4;bad.push_back(i);}
    {auto i=example.instruction;i.operand_kind=Kind::CapturedMemory;i.captured_operand=bytes(0);bad.push_back(i);}
    for(const auto& i:bad){Case c(0);Canned backend;backend.effect=normal();rejected([&]{(void)c.fp.prepare_instruction(i,backend,c.flags);},"malformed unary request rejects before provider");check(!backend.calls&&c.input.reads.empty(),"invalid unary request has no numerical acquisition");}
    const std::vector<std::function<void(E&)>> corrupt{
        [](E& e){e.write_count=0;},[](E& e){e.writes[0].captured.size=16;},[](E& e){e.writes[0].offset=4;},
        [](E& e){e.writes[0].field.index=7;},[](E& e){e.writes[1]={{F::Mxcsr,0},0,bytes(0x1F80)};e.write_count=2;},
        [](E& e){e.conditions.known_mask=1;},[](E& e){e.detected_x87_causes=std::uint16_t{0};},
        [](E& e){e.unbound_environment_count=1;e.unbound_environment_fields[0]={F::X87Opcode,0};},
        [](E& e){e.writeback=fc::CandidateNativeFpWriteback::Suppressed;},[](E& e){e.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;}
    };
    for(const auto& alter:corrupt){Case c(0);Canned backend;backend.effect=normal();alter(backend.effect);rejected([&]{(void)c.fp.prepare_instruction(c.instruction,backend,c.flags);},"unary delta cannot alter conditions/environment/MXCSR/upper96 or deliverFP");check(c.flags.read(0x8D5)==0x895&&c.input.reads.empty(),"malformed output leaves state and lazy control fields untouched");}
    {Case c(0x3F800000);auto ticket=c.fp.prepare_instruction(c.instruction,hardware,c.flags);c.flags.apply({1,1,0});rejected([&]{c.fp.commit_instruction(ticket,c.flags);},"condition mutation rejects stale unary commit");}
    {Case c(0x3F800000);bool entered=false;c.input.hook=[&]{if(entered)return;entered=true;const auto b=bytes(0xABCDEF12);c.fp.write_field({F::XmmRegister,7},0,{b.bytes.data(),4});};rejected([&]{(void)c.fp.prepare_instruction(c.instruction,hardware,c.flags);},"retained unary snapshot rejects provider replacement without dangling fields");check(word(c.fp.read_field({F::XmmRegister,7},0,4))==0xABCDEF12,"only actual provider mutation survives rejected unary preparation");}
}
}
int main(){try{NativeRsqrtssFixture hardware;numerical(hardware);protocol(hardware);for(U n=0;n<3;++n)check(hardware.executions[n]!=0,"all three exact unary adapters executed");std::cout<<"native RSQRTSS: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"RSQRTSS after "<<checks<<": "<<e.what()<<'\n';return 1;}}
