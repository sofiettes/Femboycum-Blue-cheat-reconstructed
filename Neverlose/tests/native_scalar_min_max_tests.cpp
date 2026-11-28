#include "native_scalar_min_max_fixture.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>
namespace {
using U=std::uint32_t;using B=fc::CandidateNativeFpBytes;using F=fc::CandidateNativeFpField;
using K=fc::CandidateNativeFpFieldKey;using O=fc::CandidateNativeFpOpcode;
using I=fc::CandidateNativeFpInstruction;using E=fc::CandidateNativeFpInstructionEffects;
std::size_t checks{};
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn action){bool caught=false;try{action();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,"unsupported request or delta must fail");}
B bytes(U value,U size=4){B b{};b.size=std::uint8_t(size);for(U n=0;n<size;++n)b.bytes[n]=n<4?std::uint8_t(value>>(n*8)):std::uint8_t(0xA0+n);return b;}
U word(B b){check(b.size==4,"exact low32 or MXCSR word");U out=0;for(U n=0;n<4;++n)out|=U(b.bytes[n])<<(n*8);return out;}
struct Inputs final:fc::CandidateNativeFpInputs {
    U control,left,right;std::uint8_t destination,source;std::vector<K> reads;
    std::array<std::uint8_t,16> scratch{};
    Inputs(U c,U a,U b,U d,U s):control(c),left(a),right(b),destination(std::uint8_t(d)),source(std::uint8_t(s)){}
    std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U count)override{
        reads.push_back(key);B b{};
        if(key==K{F::Mxcsr,0})b=bytes(control);
        else if(key==K{F::XmmRegister,destination})b=bytes(left,16);
        else if(key==K{F::XmmRegister,source})b=bytes(right,16);
        else throw fc::UnsupportedCandidateNativeAbiPath("unneeded virtual FP field");
        if(offset+count>b.size)throw fc::UnsupportedCandidateNativeAbiPath("short field");
        std::copy_n(b.bytes.begin()+offset,count,scratch.begin());return {scratch.data(),count};
    }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("unexpected FP phase");}
};
struct Case {
    Inputs inputs;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;I instruction{};
    Case(O opcode,U control,U a,U b,U d=3,U s=7,bool memory=false):inputs(control,a,b,d,s),fp(inputs,3132),flags(3132){
        instruction.opcode=opcode;instruction.xmm_destination=std::uint8_t(d);instruction.xmm_source=memory?0:std::uint8_t(s);
        instruction.operand_kind=memory?fc::CandidateNativeFpOperandKind::CapturedMemory:fc::CandidateNativeFpOperandKind::XmmRegister;
        if(memory)instruction.captured_operand=bytes(b);instruction.origin.evidence_instruction=0x415738A6;
        instruction.origin.virtual_instruction=0x53132000;flags.apply({0x8D5,0x895,0});
    }
};
void execute(Case& c,NativeScalarMinMaxFixture& backend,U expected,U causes){
    auto t=c.fp.prepare_instruction(c.instruction,backend,c.flags);
    check(t.completion()==fc::CandidateNativeFpCompletion::Advanced&&t.result_bytes().size==0,"scalar selection has no external result");
    check(word(c.fp.read_field({F::XmmRegister,c.instruction.xmm_destination},0,4))==c.inputs.left,"preparation leaves low32 unchanged");
    c.fp.commit_instruction(t,c.flags);
    check(word(c.fp.read_field({F::XmmRegister,c.instruction.xmm_destination},0,4))==expected,"independent literal MIN/MAX result");
    check(word(c.fp.read_field({F::Mxcsr,0},0,4))==(c.inputs.control|causes),"only IE/DE can be newly set");
    const auto upper=c.fp.read_field({F::XmmRegister,c.instruction.xmm_destination},4,12);
    for(U n=0;n<12;++n)check(upper.bytes[n]==std::uint8_t(0xA4+n),"scalar selection preserves every upper destination byte");
    check(c.flags.read(0x8D5)==0x895&&backend.last_host_restored,"integer conditions and full host FP image preserved");
}
struct Canned final:fc::CandidateNativeFpInstructionBackend {
    E effect{};U calls{};E prepare_instruction(const I&,const fc::CandidateNativeFpReadView&)override{++calls;return effect;}
};
E normal(const I& i,U value,U control){E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.write_count=2;
    e.writes[0]={{F::XmmRegister,i.xmm_destination},0,bytes(value)};e.writes[1]={{F::Mxcsr,0},0,bytes(control)};return e;}
void numerical(NativeScalarMinMaxFixture& backend){
    // Independent legacy-SSE source preference. Unlike arithmetic, QNaNs signal
    // IE and source SNaN is selected without quieting it (Intel SDM table D-9).
    struct Literal{U a,b,maximum,minimum,flags;};
    const Literal cases[]{
        {0x3F800000,0x40000000,0x40000000,0x3F800000,0},
        {0xBF800000,0xC0000000,0xBF800000,0xC0000000,0},
        {0x7F800000,0xFF800000,0x7F800000,0xFF800000,0},
        {0,0x80000000,0x80000000,0x80000000,0},{0x80000000,0,0,0,0},
        {0x7FC12345,0x3F800000,0x3F800000,0x3F800000,1},
        {0x3F800000,0xFFC54321,0xFFC54321,0xFFC54321,1},
        {0x3F800000,0xFF854321,0xFF854321,0xFF854321,1},
        {0x7F812345,0x40000000,0x40000000,0x40000000,1},
        {0x7FC12345,0xFF854321,0xFF854321,0xFF854321,1}
    };
    for(O op:{O::Maxss,O::Minss})for(const auto c:cases)for(bool memory:{false,true}){
        Case f(op,0x1F80,c.a,c.b,2,6,memory);execute(f,backend,op==O::Maxss?c.maximum:c.minimum,c.flags);
    }
    for(O op:{O::Maxss,O::Minss})for(U d=0;d<8;++d)for(U s=0;s<8;++s){
        Case f(op,0x1F80,0x3F800000,0x40000000,d,s);execute(f,backend,d==s||op==O::Minss?0x3F800000:0x40000000,0);
    }
    const U daz_count=(backend.profile.mxcsr_mask&0x40)?2u:1u,ftz_count=(backend.profile.mxcsr_mask&0x8000)?2u:1u;
    for(O op:{O::Maxss,O::Minss})for(U rc=0;rc<4;++rc)for(U daz=0;daz<daz_count;++daz)for(U ftz=0;ftz<ftz_count;++ftz)
        for(U sticky:{0u,0x15u,0x3Fu})for(bool memory:{false,true}){
            const U control=0x1F80|(rc<<13)|(daz<<6)|(ftz<<15)|sticky;
            Case f(op,control,1,0x80000001,5,6,memory);
            execute(f,backend,daz?0x80000000u:op==O::Maxss?1u:0x80000001u,daz?0u:2u);
        }
}
void protocols(NativeScalarMinMaxFixture& backend){
    check(U(O::Maxss)==31&&U(O::Minss)==32,"scalar opcodes appended after stable Subps30");
    for(O op:{O::Maxss,O::Minss}){
        Case model(op,0x1F80,0,0);std::vector<I> invalid;
        for(U n:{0u,2u,8u,16u}){I i=model.instruction;i.operand_kind=fc::CandidateNativeFpOperandKind::CapturedMemory;i.xmm_source=0;i.captured_operand.size=std::uint8_t(n);invalid.push_back(i);}
        {I i=model.instruction;i.logical_st_index=1;invalid.push_back(i);}
        {I i=model.instruction;i.xmm_source=8;invalid.push_back(i);}
        {I i=model.instruction;i.operand_kind=fc::CandidateNativeFpOperandKind::CapturedMemory;i.captured_operand.size=4;invalid.push_back(i);}
        for(const auto i:invalid){Case f(op,0x1F80,0,0);Canned b;rejected([&]{(void)f.fp.prepare_instruction(i,b,f.flags);});check(b.calls==0&&f.inputs.reads.empty(),"malformed request precedes all providers");}
        for(U control:{0x1F00u,0x1E80u,0x11F80u}){Case f(op,control,0,0);const auto counts=backend.executions;rejected([&]{(void)f.fp.prepare_instruction(f.instruction,backend,f.flags);});check(backend.executions==counts&&f.inputs.reads.size()==1,"unsafe host request refused before XMM acquisition");}
        for(U cause:{4u,8u,0x10u,0x20u}){Case f(op,0x1F80,0,0);Canned b;b.effect=normal(f.instruction,1,0x1F80|cause);rejected([&]{(void)f.fp.prepare_instruction(f.instruction,b,f.flags);});}
        for(U width:{8u,16u}){Case f(op,0x1F80,0,0);Canned b;b.effect=normal(f.instruction,1,0x1F80);b.effect.writes[0].captured=bytes(1,width);rejected([&]{(void)f.fp.prepare_instruction(f.instruction,b,f.flags);});}
        for(U cause:{1u,2u}){const U control=0x1F80&~(cause<<7);Case f(op,control,0x3F800000,0);Canned b;
            b.effect.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;b.effect.write_count=1;b.effect.writes[0]={{F::Mxcsr,0},0,bytes(control|cause)};
            b.effect.delivery=fc::CandidateNativeFpDelivery{19,0,control|cause,cause,f.instruction.origin,f.instruction.origin};
            auto t=f.fp.prepare_instruction(f.instruction,b,f.flags);f.fp.commit_instruction(t,f.flags);
            check(word(f.fp.read_field({F::XmmRegister,3},0,4))==0x3F800000&&f.flags.read(0x8D5)==0x895,"protocol-only unmasked delivery suppresses low32 and preserves conditions");
        }
        Case stale(op,0x1F80,1,0);auto t=stale.fp.prepare_instruction(stale.instruction,backend,stale.flags);stale.flags.apply({1,1,0});rejected([&]{stale.fp.commit_instruction(t,stale.flags);});
    }
}
}
int main(){try{NativeScalarMinMaxFixture backend;numerical(backend);protocols(backend);for(const auto& op:backend.executions)for(U n=0;n<3;++n)check(op[n]!=0,"all six exact scalar machine adapters executed");std::cout<<"scalar MIN/MAX native: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"scalar MIN/MAX after "<<checks<<": "<<e.what()<<'\n';return 1;}}
