#include "native_double_sse_fixture.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <tuple>
#include <vector>
#include <xmmintrin.h>

namespace {
using U=std::uint32_t;using W=std::uint64_t;
using Op=fc::CandidateNativeFpOpcode;using Kind=fc::CandidateNativeFpOperandKind;
using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;using B=fc::CandidateNativeFpBytes;
using I=fc::CandidateNativeFpInstruction;using E=fc::CandidateNativeFpInstructionEffects;
using Completion=fc::CandidateNativeFpCompletion;using Writeback=fc::CandidateNativeFpWriteback;using Destination=fc::CandidateNativeFpResultDestination;
using Pair=std::array<W,2>;
constexpr K mx{F::Mxcsr,0};constexpr U All=0x8D5;
constexpr std::array<Op,8> operations{Op::Addsd,Op::Mulsd,Op::Subsd,Op::Divsd,Op::Addpd,Op::Mulpd,Op::Cvtdq2pd,Op::Cvtsd2si32};
std::size_t checks{};const char* stage="start";
[[noreturn]]void fail(const char* why){throw fc::UnsupportedCandidateNativeAbiPath(why);}
void check(bool yes,const char* why){++checks;if(!yes)fail(why);}
void expect(W actual,W expected,const char* why){++checks;if(actual!=expected){std::ostringstream out;out<<why<<": actual0x"<<std::hex<<actual<<", expected0x"<<expected;fail(out.str().c_str());}}
template<class Fn>void rejected(Fn fn,const char* why){bool caught=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,why);}
B bits(W value,U width=8){B out{};out.size=std::uint8_t(width);for(U n=0;n<width;++n)out.bytes[n]=std::uint8_t(value>>(8*n));return out;}
B pair(Pair values){B out{};out.size=16;for(U n=0;n<2;++n)for(U b=0;b<8;++b)out.bytes[n*8+b]=std::uint8_t(values[n]>>(b*8));return out;}
W lane(const B& b,U n=0){W out=0;for(U k=0;k<8;++k)out|=W(b.bytes[n*8+k])<<(8*k);return out;}
U word(const B& b){U out=0;for(U k=0;k<4;++k)out|=U(b.bytes[k])<<(8*k);return out;}
bool exact(Op op){return op==Op::Cvtdq2pd;}bool gp(Op op){return op==Op::Cvtsd2si32;}
bool packed(Op op){return op==Op::Addpd||op==Op::Mulpd;}
U source_width(Op op){return packed(op)?16u:8u;}
void put(fc::CandidateNativeFpState& fp,K k,B b,U offset=0){fp.write_field(k,offset,{b.bytes.data(),b.size});}
std::size_t executions(const NativeDoubleSseFixture& backend){std::size_t total=0;for(auto row:backend.executions)for(auto n:row)total+=n;return total;}
struct Inputs final:fc::CandidateNativeFpInputs {
    std::array<std::optional<B>,9> rows;std::vector<std::tuple<K,U,U>> reads;std::function<void()> on_read;
    static U key(K k){if(k.field==F::Mxcsr&&k.index==0)return 8;if(k.field==F::XmmRegister&&k.index<8)return k.index;fail("unrelated x87/environment field acquired");}
    void set(K k,B value){rows[key(k)]=value;}
    std::span<const std::uint8_t> bytes_at_entry(K k,U offset,U count)override{
        reads.emplace_back(k,offset,count);if(on_read)on_read();const auto& row=rows[key(k)];
        if(!row||offset+count>row->size)fail("unavailable old destination, upper lane, source or control run");return {row->bytes.data()+offset,count};
    }
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{fail("unexpected external phase");}
};
struct Outcome{B value;U control{};};
struct Case {
    Inputs input;fc::CandidateNativeFpState fp{input,5258};fc::CandidateNativeConditionState flags{5258};I request{};U control;
    Case(Op op,U csr,Pair left,Pair right,U destination=3,U source=7,bool memory=false):control(csr){
        flags.apply({All,0x895,0});request.opcode=op;request.xmm_destination=std::uint8_t(gp(op)?0:destination);request.xmm_source=std::uint8_t(memory?0:source);
        request.origin.evidence_instruction=0x73005258;request.origin.virtual_instruction=0x74005258;request.origin.code_selector=std::uint16_t{0x33};request.origin.data_selector=std::uint16_t{0x2B};
        request.operand_kind=memory?Kind::CapturedMemory:Kind::XmmRegister;
        if(!exact(op))input.set(mx,bits(csr,4));
        if(!exact(op)&&!gp(op))input.set({F::XmmRegister,std::uint8_t(destination)},packed(op)?pair(left):bits(left[0]));
        if(memory){request.origin.memory_token=packed(op)?0x88000u:0x88008u;request.captured_operand=packed(op)?pair(right):bits(right[0]);}
        else if(exact(op)||gp(op)||source!=destination)input.set({F::XmmRegister,std::uint8_t(source)},packed(op)?pair(right):bits(right[0]));
    }
    Outcome run(NativeDoubleSseFixture& backend){
        auto p=fp.prepare_instruction(request,backend,flags);check(p.completion()==Completion::Advanced&&backend.last_host_restored,"one isolated instruction advances and restores full captured host FX image");Outcome result{};
        if(gp(request.opcode)){check(p.writeback()==Writeback::Produced&&p.result_destination()==Destination::FullGp32&&p.result_bytes().size==4,"rounded double conversion exposes exactly external signed GP32 bytes");result.value=p.result_bytes();}
        else check(p.writeback()==Writeback::None&&p.result_destination()==Destination::None&&p.result_bytes().size==0,"XMM output remains state delta without an external result substitute");
        fp.commit_instruction(p,flags);check(flags.read(All)==0x895,"numeric instruction changes no native integer condition bits");
        if(!gp(request.opcode))result.value=fp.read_field({F::XmmRegister,request.xmm_destination},0,packed(request.opcode)||exact(request.opcode)?16u:8u);
        if(!exact(request.opcode))result.control=word(fp.read_field(mx,0,4));return result;
    }
};
void value(Outcome out,Pair expected,U status,U control,bool two=false){expect(lane(out.value),expected[0],"independent literal low binary64 result");if(two)expect(lane(out.value,1),expected[1],"independent literal high binary64 result");expect(out.control,control|status,"only actual supported sticky exception flags change");}

void all_registers_and_arms(NativeDoubleSseFixture& backend){
    for(U operation=0;operation<6;++operation)for(U destination=0;destination<8;++destination)for(U arm=0;arm<3;++arm){
        const Op op=operations[operation];const U source=arm==0?destination:(destination+3)&7;Case c(op,0x1F80,{0x4000000000000000ull,0x4010000000000000ull},{0x4008000000000000ull,0x4000000000000000ull},destination,source,arm==2);
        Pair expected{};if(operation==0||operation==4)expected=arm==0?Pair{0x4010000000000000ull,0x4020000000000000ull}:Pair{0x4014000000000000ull,0x4018000000000000ull};
        if(operation==1||operation==5)expected=arm==0?Pair{0x4010000000000000ull,0x4030000000000000ull}:Pair{0x4018000000000000ull,0x4020000000000000ull};
        if(operation==2)expected={arm==0?0ull:0xBFF0000000000000ull,0};
        if(operation==3)expected={arm==0?0x3FF0000000000000ull:0x3FE5555555555555ull,0};
        const auto out=c.run(backend);value(out,expected,operation==3&&arm!=0?0x20u:0u,0x1F80,packed(op));
        if(!packed(op)){for(const auto& [key,offset,count]:c.input.reads)if(key.field==F::XmmRegister)check(offset==0&&count==8,"scalar arithmetic never acquires an upper64 byte");rejected([&]{(void)c.fp.read_field({F::XmmRegister,std::uint8_t(destination)},8,8);},"unavailable scalar upper64 remains lazy after result");}
    }
    for(Op op:{Op::Addsd,Op::Mulsd,Op::Subsd,Op::Divsd}){Case c(op,0x1F80,{0x4000000000000000ull,0},{0x3FF0000000000000ull,0});put(c.fp,{F::XmmRegister,3},bits(0x0123456789ABCDEFull),8);c.run(backend);expect(lane(c.fp.read_field({F::XmmRegister,3},8,8)),0x0123456789ABCDEFull,"defined high64 retains exact arbitrary bits without acquisition");}
}
void literal_arithmetic(NativeDoubleSseFixture& backend){
    struct Row{Op op;W a,b,result;U flags;};constexpr Row rows[]{
        {Op::Addsd,0x3FF8000000000000ull,0x4002000000000000ull,0x400E000000000000ull,0},
        {Op::Mulsd,0xC000000000000000ull,0x4008000000000000ull,0xC018000000000000ull,0},
        {Op::Subsd,0x400C000000000000ull,0x4014000000000000ull,0xBFF8000000000000ull,0},
        {Op::Divsd,0x401C000000000000ull,0x4000000000000000ull,0x400C000000000000ull,0},
        {Op::Mulsd,0x8000000000000000ull,0x4000000000000000ull,0x8000000000000000ull,0},
        {Op::Divsd,0x8000000000000000ull,0x4000000000000000ull,0x8000000000000000ull,0},
        {Op::Subsd,0x8000000000000000ull,0,0x8000000000000000ull,0},
        {Op::Subsd,0x3FF0000000000000ull,0x3FF0000000000001ull,0xBCB0000000000000ull,0},
        {Op::Divsd,0x3FF0000000000000ull,0,0x7FF0000000000000ull,4},
        {Op::Divsd,0xBFF0000000000000ull,0,0xFFF0000000000000ull,4},
        {Op::Mulsd,0x7FF0000000000000ull,0x4000000000000000ull,0x7FF0000000000000ull,0},
    };
    for(auto row:rows)for(bool memory:{false,true}){Case c(row.op,0x1F80,{row.a,0},{row.b,0},3,7,memory);value(c.run(backend),{row.result,0},row.flags,0x1F80);}
    for(U rc=0;rc<4;++rc){const U csr=0x1F80|(rc<<13);
        {Case c(Op::Addsd,csr,{0x3FF0000000000000ull,0},{0x3CA0000000000000ull,0});value(c.run(backend),{rc==2?0x3FF0000000000001ull:0x3FF0000000000000ull,0},0x20,csr);}
        {Case c(Op::Addsd,csr,{0xBFF0000000000000ull,0},{0xBCA0000000000000ull,0});value(c.run(backend),{rc==1?0xBFF0000000000001ull:0xBFF0000000000000ull,0},0x20,csr);}
        {Case c(Op::Divsd,csr,{0x3FF0000000000000ull,0},{0x4008000000000000ull,0});value(c.run(backend),{rc==2?0x3FD5555555555556ull:0x3FD5555555555555ull,0},0x20,csr);}
        {Case c(Op::Divsd,csr,{0xBFF0000000000000ull,0},{0x4008000000000000ull,0});value(c.run(backend),{rc==1?0xBFD5555555555556ull:0xBFD5555555555555ull,0},0x20,csr);}
        {Case c(Op::Mulsd,csr,{0x7FEFFFFFFFFFFFFFull,0},{0x4000000000000000ull,0});value(c.run(backend),{rc==0||rc==2?0x7FF0000000000000ull:0x7FEFFFFFFFFFFFFFull,0},0x28,csr);}
        {Case c(Op::Mulsd,csr,{0xFFEFFFFFFFFFFFFFull,0},{0x4000000000000000ull,0});value(c.run(backend),{rc<=1?0xFFF0000000000000ull:0xFFEFFFFFFFFFFFFFull,0},0x28,csr);}
        {Case c(Op::Addsd,csr,{0,0},{0x8000000000000000ull,0});value(c.run(backend),{rc==1?0x8000000000000000ull:0ull,0},0,csr);}
        {Case c(Op::Subsd,csr,{0x4000000000000000ull,0},{0,0},3,3);value(c.run(backend),{rc==1?0x8000000000000000ull:0ull,0},0,csr);}
    }
}
struct Observation{Op op;W left,right,result;U status;};std::vector<Observation> nan_observations;
void nan_and_packed(NativeDoubleSseFixture& backend){
    constexpr W q=0x7FF8000000000123ull,s=0x7FF0000000000321ull,q2=0xFFF8000000000456ull;
    for(Op op:{Op::Addsd,Op::Mulsd,Op::Subsd,Op::Divsd})for(bool memory:{false,true}){
        {Case c(op,0x1F80,{q,0},{0x3FF0000000000000ull,0},3,7,memory);value(c.run(backend),{q,0},0,0x1F80);}
        {Case c(op,0x1F80,{0x3FF0000000000000ull,0},{s,0},3,7,memory);value(c.run(backend),{s|0x8000000000000ull,0},1,0x1F80);}
        {Case c(op,0x1F80,{s,0},{0,0},3,3,memory);if(!memory)value(c.run(backend),{s|0x8000000000000ull,0},1,0x1F80);}
        {Case c(op,0x1F80,{q,0},{q2,0},3,7,memory);auto out=c.run(backend);check((lane(out.value)&0x7FF8000000000000ull)==0x7FF8000000000000ull,"dual quiet NaNs remain quiet NaN on observed host");expect(out.control,0x1F80,"quiet NaN pair raises no IE");nan_observations.push_back({op,q,q2,lane(out.value),out.control&0x3F});}
    }
    for(Op op:{Op::Addsd,Op::Subsd,Op::Mulsd,Op::Divsd}){W a=0,b=0;if(op==Op::Addsd){a=0x7FF0000000000000ull;b=0xFFF0000000000000ull;}if(op==Op::Subsd){a=b=0x7FF0000000000000ull;}if(op==Op::Mulsd)a=0x7FF0000000000000ull;
        Case c(op,0x1F80,{a,0},{b,0});auto out=c.run(backend);expect(lane(out.value),0xFFF8000000000000ull,"masked invalid indefinite is the observed host default QNaN");expect(out.control,0x1F81,"masked invalid sets IE only");}
    {Case c(Op::Addpd,0x1F80,{0x3FF0000000000000ull,0x7FF0000000000000ull},{0x4000000000000000ull,0xFFF0000000000000ull});value(c.run(backend),{0x4008000000000000ull,0xFFF8000000000000ull},1,0x1F80,true);}
    {Case c(Op::Mulpd,0x1F80,{0x4000000000000000ull,0x7FF0000000000000ull},{0x4008000000000000ull,0});value(c.run(backend),{0x4018000000000000ull,0xFFF8000000000000ull},1,0x1F80,true);}
    {Case c(Op::Mulpd,0x1F80,{0x7FEFFFFFFFFFFFFFull,0x0010000000000000ull},{0x4000000000000000ull,0x0010000000000000ull});value(c.run(backend),{0x7FF0000000000000ull,0},0x38,0x1F80,true);}
}
void controls_and_denormals(NativeDoubleSseFixture& backend){
    for(U rc=0;rc<4;++rc)for(U mode:{0u,0x40u,0x8000u,0x8040u}){const U csr=0x1F80|(rc<<13)|mode;if(csr&~backend.profile.mxcsr_mask)continue;const bool daz=(mode&0x40)!=0,ftz=(mode&0x8000)!=0;
        for(bool memory:{false,true}){
            {Case c(Op::Mulsd,csr,{0x0010000000000000ull,0},{0x3FE0000000000000ull,0},3,7,memory);value(c.run(backend),{ftz?0ull:0x0008000000000000ull,0},ftz?0x30u:0u,csr);}
            {Case c(Op::Mulsd,csr,{1,0},{0x3FF0000000000000ull,0},3,7,memory);value(c.run(backend),{daz||ftz?0ull:1ull,0},daz?0u:ftz?0x32u:2u,csr);}
            {Case c(Op::Divsd,csr,{1,0},{0x4000000000000000ull,0},3,7,memory);value(c.run(backend),{!daz&&!ftz&&rc==2?1ull:0ull,0},daz?0u:0x32u,csr);}
            {Case c(Op::Subsd,csr,{0x0010000000000000ull,0},{0x000FFFFFFFFFFFFFull,0},3,7,memory);value(c.run(backend),{daz?0x0010000000000000ull:ftz?0ull:1ull,0},daz?0u:ftz?0x32u:2u,csr);}
            for(Op op:{Op::Addpd,Op::Mulpd}){Case c(op,csr,{0x3FF0000000000000ull,0x0010000000000000ull},{op==Op::Addpd?0x3FF0000000000000ull:0x4000000000000000ull,0x0010000000000000ull},3,7,memory);
                value(c.run(backend),{0x4000000000000000ull,op==Op::Addpd?0x0020000000000000ull:(!ftz&&rc==2?1ull:0ull)},op==Op::Addpd?0u:0x30u,csr,true);}
        }
        for(Op op:{Op::Addsd,Op::Mulsd,Op::Subsd,Op::Divsd,Op::Addpd,Op::Mulpd}){Case c(op,csr|0x3F,{0x4000000000000000ull,0x4000000000000000ull},{0x4000000000000000ull,0x4000000000000000ull});auto out=c.run(backend);expect(out.control,csr|0x3F,"every current RC/DAZ/FTZ/sticky bit survives exact masked arithmetic");}
    }
}
void exact_signed_pair(NativeDoubleSseFixture& backend){
    struct Row{W input;Pair output;};constexpr Row rows[]{
        {0x7FFFFFFF80000000ull,{0xC1E0000000000000ull,0x41DFFFFFFFC00000ull}},
        {0x00000000FFFFFFFFull,{0xBFF0000000000000ull,0}},
        {0xFFFFFFFE00000001ull,{0x3FF0000000000000ull,0xC000000000000000ull}}};
    for(auto row:rows)for(U destination=0;destination<8;++destination)for(U arm=0;arm<3;++arm){Case c(Op::Cvtdq2pd,0,{},{row.input,0},destination,arm==0?destination:(destination+3)&7,arm==2);auto out=c.run(backend);
        expect(lane(out.value),row.output[0],"signed low DWORD converts to exact binary64");expect(lane(out.value,1),row.output[1],"signed high DWORD converts to exact binary64");
        for(auto [key,offset,count]:c.input.reads)check(key.field==F::XmmRegister&&key.index==c.request.xmm_source&&offset==0&&count==8,"exact pair conversion consumes only its low8 source, never destination/MXCSR/upper64");
        check(c.input.reads.size()==U(arm!=2),"captured integer-pair conversion requires no virtual field acquisition");rejected([&]{(void)c.fp.read_field(mx,0,4);},"exact integer conversion does not manufacture a virtual control word");}
    struct HostControl{U previous=_mm_getcsr();~HostControl(){_mm_setcsr(previous);}} host;
    for(U rc=0;rc<4;++rc)for(U mode:{0u,0x40u,0x8000u,0x8040u}){const U csr=0x1F80|(rc<<13)|mode|0x3F;if(csr&~backend.profile.mxcsr_mask)continue;_mm_setcsr(csr);
        Case c(Op::Cvtdq2pd,0,{},{0x7FFFFFFF80000000ull,0});auto out=c.run(backend);expect(lane(out.value),0xC1E0000000000000ull,"exact conversion result ignores current host rounding and denormal controls");expect(_mm_getcsr(),csr,"exact conversion restores complete current host MXCSR");}
}
void rounded_signed_conversion(NativeDoubleSseFixture& backend){
    struct Row{W input;std::array<U,4> value,flags;};constexpr Row rows[]{
        {0x3FF8000000000000ull,{2,1,2,1},{0x20,0x20,0x20,0x20}},
        {0xBFF8000000000000ull,{0xFFFFFFFE,0xFFFFFFFE,0xFFFFFFFF,0xFFFFFFFF},{0x20,0x20,0x20,0x20}},
        {0x41DFFFFFFFE00000ull,{0x80000000,0x7FFFFFFF,0x80000000,0x7FFFFFFF},{1,0x20,1,0x20}},
        {0xC1E0000000100000ull,{0x80000000,0x80000000,0x80000000,0x80000000},{0x20,1,0x20,0x20}},
        {0xC1E0000000000000ull,{0x80000000,0x80000000,0x80000000,0x80000000},{0,0,0,0}},
        {0,{0,0,0,0},{0,0,0,0}}, {0x8000000000000000ull,{0,0,0,0},{0,0,0,0}},
        {0x7FF0000000000000ull,{0x80000000,0x80000000,0x80000000,0x80000000},{1,1,1,1}},
        {0x7FF8000000000123ull,{0x80000000,0x80000000,0x80000000,0x80000000},{1,1,1,1}},
        {0x7FF0000000000321ull,{0x80000000,0x80000000,0x80000000,0x80000000},{1,1,1,1}}};
    for(auto row:rows)for(U rc=0;rc<4;++rc)for(U source=0;source<8;++source)for(bool memory:{false,true}){const U csr=0x1F80|(rc<<13);Case c(Op::Cvtsd2si32,csr,{},{row.input,0},0,source,memory);auto out=c.run(backend);expect(word(out.value),row.value[rc],"literal signed32 conversion honors current MXCSR rounding and range");expect(out.control,csr|row.flags[rc],"masked invalid and exact INT_MIN are distinguished by IE versus PE/status0");
        for(auto [key,offset,count]:c.input.reads)if(key.field==F::XmmRegister)check(key.index==source&&offset==0&&count==8,"GP conversion consumes exact source8 without old XMM destination");}
    for(U rc=0;rc<4;++rc)for(U mode:{0u,0x40u,0x8000u,0x8040u}){const U csr=0x1F80|(rc<<13)|mode;if(csr&~backend.profile.mxcsr_mask)continue;
        Case c(Op::Cvtsd2si32,csr,{},{1,0});auto out=c.run(backend);expect(word(out.value),!(mode&0x40)&&rc==2?1u:0u,"tiny rounded conversion applies DAZ and current directed rounding");expect(out.control,csr|((mode&0x40)?0u:0x20u),"double-to-int denormal input uses PE or DAZ zero, never DE");}
    for(U rc=0;rc<4;++rc)for(U mode:{0u,0x40u,0x8000u,0x8040u}){const U csr=0x1F80|(rc<<13)|mode;if(csr&~backend.profile.mxcsr_mask)continue;
        Case c(Op::Cvtsd2si32,csr,{},{0x8000000000000001ull,0});auto out=c.run(backend);expect(word(out.value),!(mode&0x40)&&rc==1?0xFFFFFFFFu:0u,"negative tiny rounded conversion honors downwards rounding and DAZ");expect(out.control,csr|((mode&0x40)?0u:0x20u),"negative denormal conversion has PE-only and no FTZ-dependent integer result");}
}
struct GuardView final:fc::CandidateNativeFpReadView {
    mutable U reads{};std::optional<U> csr;
    B read_field(K k,U o,U n)const override{++reads;if(csr&&k==mx&&!o&&n==4)return bits(*csr,4);fail("malformed or unsafe request acquired an operand");}
};
void invalid_and_sparse(NativeDoubleSseFixture& backend){
    for(Op op:operations)for(U fault=0;fault<10;++fault){Case c(op,0x1F80,{0x3FF0000000000000ull,0},{0x4000000000000000ull,0},3,7,true);I r=c.request;switch(fault){case 0:r.xmm_destination=8;break;case 1:r.xmm_source=8;break;case 2:r.logical_st_index=1;break;case 3:r.captured_operand.size=std::uint8_t(source_width(op)-1);break;case 4:r.captured_operand.size=std::uint8_t(source_width(op)+1);break;case 5:r.xmm_source=1;break;case 6:r.operand_kind=Kind::None;break;case 7:r.operand_kind=Kind::CapturedSigned32;break;case 8:r.operand_kind=Kind::XmmRegister;break;case 9:r.opcode=static_cast<Op>(255);break;}
        GuardView view;const auto count=executions(backend);rejected([&]{(void)backend.prepare_instruction(r,view);},"malformed request rejected before hardware and state acquisition");check(view.reads==0&&executions(backend)==count,"bad operand shape executes no machine arm and queries no FP state");}
    for(Op op:operations){if(exact(op))continue;for(U masks=0;masks<63;++masks){Case c(op,0x1F80,{},{},3,7);GuardView view;view.csr=masks<<7;const auto count=executions(backend);rejected([&]{(void)backend.prepare_instruction(c.request,view);},"numeric backend rejects every partially unmasked control profile");check(view.reads==1&&executions(backend)==count,"unsafe controls reject before any operand acquisition or host execution");}}
    {Case c(Op::Mulsd,0x1F80,{0x3FF0000000000000ull,0},{0x4000000000000000ull,0});GuardView view;view.csr=0x11F80;const auto count=executions(backend);rejected([&]{(void)backend.prepare_instruction(c.request,view);},"unsupported reserved MXCSR bits never reach FXRSTOR");check(executions(backend)==count,"reserved controls execute no native probe");}
    {Case c(Op::Mulsd,0x1F80,{0x3FF0000000000000ull,0},{0x4000000000000000ull,0});GuardView view;view.csr=0x21F80;const auto count=executions(backend);rejected([&]{(void)backend.prepare_instruction(c.request,view);},"hardware-specific extended MXCSR controls remain outside the declared16-bit virtual protocol");check(view.reads==1&&executions(backend)==count,"extended controls reject before operands or native execution even when present in host mask");}
    {Case c(Op::Cvtsd2si32,0x1F80,{},{0,0});auto request=c.request;request.xmm_destination=1;GuardView view;const auto count=executions(backend);rejected([&]{(void)backend.prepare_instruction(request,view);},"unused GP-conversion destination index must be canonical zero");check(view.reads==0&&executions(backend)==count,"noncanonical GP index rejects before controls, sources or hardware");}
    for(Op op:operations){Case c(op,0x1F80,{0x3FF0000000000000ull,0},{0x4000000000000000ull,0});const U target=exact(op)||gp(op)?7u:3u;c.input.rows[target]->size=std::uint8_t(source_width(op)-1);const auto count=executions(backend);rejected([&]{(void)c.run(backend);},"short consumed field rejects before machine input restore");check(executions(backend)==count,"short source cannot produce a hardware result");}
    {Case c(Op::Mulsd,0x1F80,{0x3FF0000000000000ull,0},{0x4000000000000000ull,0});auto p=c.fp.prepare_instruction(c.request,backend,c.flags);put(c.fp,mx,bits(0x1F84,4));rejected([&]{c.fp.commit_instruction(p,c.flags);},"stale numerical ticket cannot overwrite a later caller control mutation");expect(word(c.fp.read_field(mx,0,4)),0x1F84,"stale commit retains caller control prefix");}
}
struct Constructed final:fc::CandidateNativeFpInstructionBackend {E effect{};E prepare_instruction(const I&,const fc::CandidateNativeFpReadView&)override{return effect;}};
void protocol_only_faults(){
    for(Op op:operations){if(exact(op))continue;const U csr=0x1F00;Case c(op,csr,{0x3FF0000000000000ull,0},{0x3FF0000000000000ull,0});Constructed stub;stub.effect.completion=Completion::ExceptionDelivered;stub.effect.write_count=1;stub.effect.writes[0]={mx,0,bits(csr|1,4)};stub.effect.delivery=fc::CandidateNativeFpDelivery{19,0,csr|1,1,c.request.origin,c.request.origin};
        auto ticket=c.fp.prepare_instruction(c.request,stub,c.flags);check(ticket.completion()==Completion::ExceptionDelivered&&ticket.writeback()==Writeback::None,"constructed unmasked #XM suppresses every external result without a host trap");c.fp.commit_instruction(ticket,c.flags);expect(word(c.fp.read_field(mx,0,4)),csr|1,"constructed immediate invalid delivery updates status only");check(c.flags.read(All)==0x895,"constructed delivery preserves integer conditions");}
}
void write_profile(const NativeDoubleSseFixture& backend){
    std::ofstream out("native-double-sse-profile.json");const auto& p=backend.profile;
    out<<"{\n  \"vendor\": "<<std::quoted(std::string(p.vendor.data()))<<",\n  \"family\": "<<p.family<<", \"model\": "<<p.model<<", \"stepping\": "<<p.stepping<<",\n  \"cpuid1_eax\": "<<p.cpuid1_eax<<", \"cpuid1_ecx\": "<<p.cpuid1_ecx<<", \"cpuid1_edx\": "<<p.cpuid1_edx<<",\n  \"hardware_mxcsr_mask\": "<<p.mxcsr_mask<<",\n  \"admitted_mxcsr_mask\": 65535,\n  \"checks\": "<<checks<<",\n  \"scope\": \"Masked supported low16 controls only; wider hardware controls such as bit17 are rejected rather than normalized. Exact integer conversion uses private1F80 scratch independently of virtual controls. NaN payload/default-indefinite observations are qualified to this host profile. Unmasked cases are constructed protocol evidence, never host traps.\",\n  \"executions\": [";
    for(U n=0;n<8;++n){if(n)out<<',';out<<'['<<backend.executions[n][0]<<','<<backend.executions[n][1]<<','<<backend.executions[n][2]<<']';}out<<"],\n  \"dual_nan_observations\": [";
    for(U n=0;n<nan_observations.size();++n){if(n)out<<',';const auto& row=nan_observations[n];out<<"{\"opcode\":"<<U(row.op)<<",\"left\":\""<<std::hex<<row.left<<"\",\"right\":\""<<row.right<<"\",\"result\":\""<<row.result<<"\",\"status\":"<<std::dec<<row.status<<'}';}out<<"]\n}\n";
}
}
int main(){try{NativeDoubleSseFixture backend;stage="aliases/arms";all_registers_and_arms(backend);stage="literal/rounding";literal_arithmetic(backend);stage="NaNs/packed";nan_and_packed(backend);stage="denormals/controls";controls_and_denormals(backend);stage="exact signed pair";exact_signed_pair(backend);stage="signed rounded GP";rounded_signed_conversion(backend);stage="malformed/lazy";invalid_and_sparse(backend);stage="constructed unmasked";protocol_only_faults();
    for(U n=0;n<8;++n){check(backend.executions[n][0]&&backend.executions[n][2],"every register/self and captured-memory arm executed");if(n!=7)check(backend.executions[n][1]!=0,"every applicable distinct-register arm executed");}
    write_profile(backend);std::cout<<"native double SSE: "<<checks<<" checks passed; 23 isolated machine arms; masked host profile only\n";return 0;
}catch(const std::exception& e){std::cerr<<"native double SSE after "<<checks<<" ("<<stage<<"): "<<e.what()<<'\n';return 1;}}
