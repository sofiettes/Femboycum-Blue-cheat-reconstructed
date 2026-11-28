#include "native_raw80_fixture.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <string>
#include <vector>
namespace {
using namespace fc;using U=std::uint32_t;using F=CandidateNativeFpField;using K=CandidateNativeFpFieldKey;
using B=CandidateNativeFpBytes;using I=CandidateNativeFpInstruction;using E=CandidateNativeFpInstructionEffects;
using O=CandidateNativeFpOpcode;using C=CandidateNativeFpCompletion;using WB=CandidateNativeFpWriteback;
constexpr K cw{F::X87ControlWord,0},sw{F::X87StatusWord,0},tw{F::X87TagWord,0};
std::size_t checks{},loads{},stores{};
void check(bool p,const char* why){++checks;if(!p)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
B bytes(U value,U n=2){B b{};b.size=std::uint8_t(n);for(U k=0;k<n;++k)b.bytes[k]=std::uint8_t(value>>(8*k));return b;}
U integer(const B& b){U v=0;for(U n=0;n<b.size&&n<4;++n)v|=U(b.bytes[n])<<(8*n);return v;}
B raw(const char* h){const std::string s=h;B b{};b.size=10;for(U n=0;n<10;++n)b.bytes[n]=std::uint8_t(std::stoul(s.substr(n*2,2),nullptr,16));return b;}
bool equal(const B& a,const B& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
struct Inputs final:CandidateNativeFpInputs {
    U control=0x37F,status{},tags=0xFFFF;B source=raw("0000000000000080ff3f");bool short_read{},missing_tags{};
    std::array<std::uint8_t,16> scratch{};std::vector<K> reads;
    std::span<const std::uint8_t> bytes_at_entry(K key,U offset,U n)override{
        reads.push_back(key);B b{};
        if(key==cw)b=bytes(control);else if(key==sw)b=bytes(status);else if(key==tw){if(missing_tags)throw UnsupportedCandidateNativeAbiPath("pending route must not read tags");b=bytes(tags);}
        else if(key==K{F::X87PhysicalRegister,std::uint8_t((status>>11)&7)})b=source;
        else throw UnsupportedCandidateNativeAbiPath("unconsumed raw80/XMM/MXCSR/environment unavailable");
        if(offset+n>b.size)throw UnsupportedCandidateNativeAbiPath("raw80 fixture wrong input extent");std::copy_n(b.bytes.begin()+offset,n,scratch.begin());return {scratch.data(),short_read?n-1:n};
    }
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,K,U,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected raw80 opaque phase");}
};
struct Case{Inputs in;CandidateNativeFpState fp{in,80};CandidateNativeConditionState flags{80};Case(){flags.apply({0x8D5,0x895,0});}};
I request(bool loading=true,B value=raw("0000000000000080ff3f")){I i{};i.opcode=loading?O::Fld80:O::Fstp80;i.origin.evidence_instruction=loading?0x41573E72u:0x41573E63u;
    i.origin.memory_token=0x6040;i.operand_kind=loading?CandidateNativeFpOperandKind::CapturedMemory:CandidateNativeFpOperandKind::None;if(loading)i.captured_operand=value;return i;}
struct Canned final:CandidateNativeFpInstructionBackend{E e{};U calls{};std::function<void()> action;E prepare_instruction(const I&,const CandidateNativeFpReadView&)override{++calls;if(action)action();return e;}};
void unbind(E& e){for(F f:{F::X87Opcode,F::X87InstructionPointer,F::X87InstructionSelector,F::X87DataPointer,F::X87DataSelector})e.unbound_environment_fields[e.unbound_environment_count++]={f,0};}
E valid(){E e{};e.completion=C::Advanced;e.writes[e.write_count++]={sw,0,bytes(0x3800)};e.writes[e.write_count++]={tw,0,bytes(0x3FFF)};e.writes[e.write_count++]={{F::X87PhysicalRegister,7},0,raw("0000000000000080ff3f")};e.detected_x87_causes=std::uint16_t{0};e.pending_x87_causes_after=std::uint16_t{0};unbind(e);return e;}
struct Value{const char* hex;U tag;};
const std::array<Value,18> values{{
 {"00000000000000000000",1},{"00000000000000000080",1},{"0000000000000080ff3f",0},{"0000000000000080ffbf",0},
 {"fffffffffffffffffe7f",0},{"01000000000000000000",2},{"ffffffffffffff7f0000",2},
 {"00000000000000800000",2},{"01000000000000800000",2},{"0000000000000000ff3f",2},
 {"0100000000000000ff3f",2},{"0000000000000000ff7f",2},{"0100000000000000ff7f",2},
 {"0100000000000080ff7f",2},{"efcdab89674523c1ff7f",2},{"0000000000000080ff7f",2},
 {"0000000000000080ffff",2},{"ffffffffffffffffffff",2}
}};
void hardware_matrix(){
    for(bool loading:{true,false})for(U top=0;top<8;++top)for(U pc=0;pc<4;++pc)for(U rc=0;rc<4;++rc)for(const auto& v:values){
        Case c;NativeRaw80Fixture backend;const U target=(top+7)&7;c.in.control=0x7F|(pc<<8)|(rc<<10);c.in.status=(top<<11)|0x4725;
        c.in.tags=loading?(0xE4E4u&~(3u<<(target*2)))|(3u<<(target*2)):(0xE4E4u&~(3u<<(top*2)))|(v.tag<<(top*2));c.in.source=raw(v.hex);
        const auto i=request(loading,c.in.source);auto ticket=c.fp.prepare_instruction(i,backend,c.flags);check(backend.last_host_restored,"one raw80 instruction restores complete authored host FP state");
        check(ticket.completion()==C::Advanced,"masked raw80 completes normally");check(integer(c.fp.read_field(sw,0,2))==c.in.status,"raw80 preparation retains current status until commit");
        if(!loading)check(ticket.writeback()==WB::Produced&&equal(ticket.result_bytes(),raw(v.hex)),"FSTP80 produces literal unchanged10 including SNaN/unsupported/pseudo encodings");
        c.fp.commit_instruction(ticket,c.flags);
        const U next_top=loading?target:(top+1)&7;check((integer(c.fp.read_field(sw,0,2))&0xBAFFu)==(((c.in.status&~0x3A00u)|(next_top<<11))&0xBAFFu),"raw80 changes only definedTOP/C1 and retains sticky causes/SF");
        check(c.flags.read(0x8D5)==0x895,"x87 raw80 transfer preserves all integer conditions");
        if(loading){check(equal(c.fp.read_field({F::X87PhysicalRegister,std::uint8_t(target)},0,10),raw(v.hex)),"FLD80 copies literal full10 bytes without quieting or normalizing");check(integer(c.fp.read_field(tw,0,2))==((c.in.tags&~(3u<<(target*2)))|(v.tag<<(target*2))),"FLD80 actual full tag agrees with explicit encoding class");++loads;}
        else{check(integer(c.fp.read_field(tw,0,2))==(c.in.tags|(3u<<(top*2))),"FSTP80 marks only current top empty");++stores;}
        check(std::none_of(c.in.reads.begin(),c.in.reads.end(),[](K k){return k.field==F::Mxcsr||k.field==F::XmmRegister;}),"raw80 does not acquire SSE state");
    }
}
void stack_faults(){
    for(bool loading:{true,false})for(U top=0;top<8;++top){Case c;NativeRaw80Fixture b;const U target=(top+7)&7;c.in.status=top<<11;c.in.tags=loading?(0xFFFFu&~(3u<<(target*2))):0xFFFF;
        auto p=c.fp.prepare_instruction(request(loading),b,c.flags);if(!loading)check(equal(p.result_bytes(),raw("00000000000000c0ffff")),"masked empty FSTP80 stores literal extended indefinite");c.fp.commit_instruction(p,c.flags);
        const U result=integer(c.fp.read_field(sw,0,2));check((result&0x3A41)==(((loading?target:(top+1)&7)<<11)|(loading?0x241u:0x41u)),"raw80 masked overflow/underflow has literalIE/SF/C1/TOP");
        if(loading)check(equal(c.fp.read_field({F::X87PhysicalRegister,std::uint8_t(target)},0,10),raw("00000000000000c0ffff")),"masked occupied FLD80 pushes indefinite");
    }
}
void malformed(){
    check(U(O::Fld80)==33&&U(O::Fstp80)==34&&U(O::Minss)==32,"raw80 opcodes append after stable0..32 values");
    for(bool loading:{true,false})for(U width=0;width<=16;++width)if(width!=(loading?10u:0u)){Case c;Canned b;b.e=valid();auto i=request(loading);i.captured_operand.size=std::uint8_t(width);rejected([&]{(void)c.fp.prepare_instruction(i,b,c.flags);},"raw80 wrong captured extent rejects");check(b.calls==0&&c.in.reads.empty(),"wrong raw80 request rejects before callback/input");}
    const std::vector<std::function<void(E&)>> mutations{
        [](E& e){e.write_count=2;},[](E& e){e.writes[0].captured=bytes(0x3000);},[](E& e){e.writes[0].captured=bytes(0x3A00);},
        [](E& e){e.writes[0].captured=bytes(0x3802);},[](E& e){e.writes[1].captured=bytes(0xBFFF);},[](E& e){e.writes[2].captured.size=9;},
        [](E& e){e.writes[2].captured.bytes[0]^=1;},[](E& e){e.writes[2].field.index=6;},[](E& e){e.detected_x87_causes=std::uint16_t{2};},
        [](E& e){e.pending_x87_causes_after=std::uint16_t{1};},[](E& e){e.unbound_environment_count=4;},[](E& e){e.conditions={1,1,0};}
    };
    for(const auto& mutate:mutations){Case c;Canned b;b.e=valid();mutate(b.e);rejected([&]{(void)c.fp.prepare_instruction(request(),b,c.flags);},"raw80 malformed destination/status/tag/origin delta rejects");check(integer(c.fp.read_field(sw,0,2))==0&&c.flags.read(0x8D5)==0x895,"rejected raw80 delta commits no state");}
    {Case c;Canned b;b.e=valid();b.action=[&]{c.flags.apply({1,1,0});};rejected([&]{(void)c.fp.prepare_instruction(request(),b,c.flags);},"raw80 callback condition mutation invalidates prepared generation");check(integer(c.fp.read_field(sw,0,2))==0&&c.flags.read(1)==1,"callback prefix survives without raw80commit");}
    {Case c;Canned b;b.e=valid();auto p=c.fp.prepare_instruction(request(),b,c.flags);c.fp.write_field(cw,0,{bytes(0x27F).bytes.data(),2});rejected([&]{c.fp.commit_instruction(p,c.flags);},"raw80 stale FP generation cannot commit");}
    {Case c;NativeRaw80Fixture b;c.in.short_read=true;rejected([&]{(void)c.fp.prepare_instruction(request(),b,c.flags);},"raw80 short reached field rejects before hostexecution");check(b.loads==0&&b.stores==0,"short raw80 input executes no instruction");}
}
void pending_and_origins(){
    for(bool loading:{true,false}){Case c;c.in.control=0x37E;if(loading)c.in.tags=0x3FFF;Canned b;b.e.completion=C::Advanced;
        b.e.writes[b.e.write_count++]={sw,0,bytes(loading?0x82C1u:0x80C1u,2)};b.e.detected_x87_causes=std::uint16_t{1};b.e.pending_x87_causes_after=std::uint16_t{1};unbind(b.e);
        if(!loading)b.e.writeback=WB::Suppressed;auto p=c.fp.prepare_instruction(request(loading),b,c.flags);check(p.completion()==C::Advanced&&p.result_bytes().size==0,"authored unmasked stack fault records pending cause without delivered exception or numeric output");c.fp.commit_instruction(p,c.flags);
        check(integer(c.fp.read_field(sw,0,2))==(loading?0x82C1u:0x80C1u)&&integer(c.fp.read_field(tw,0,2))==c.in.tags,"unmasked stack fault preserves TOP/fulltags and defined stack-fault status");
        check(std::none_of(c.in.reads.begin(),c.in.reads.end(),[](K k){return k.field==F::X87PhysicalRegister;}),"suppressed raw80 stack fault does not acquire an unused source/destination payload");}
    for(bool loading:{true,false}){Case c;c.in.control=0x37E;c.in.status=0x8081;c.in.missing_tags=true;Canned b;auto i=request(loading);b.e.completion=C::ExceptionDelivered;b.e.detected_x87_causes=std::uint16_t{0};b.e.pending_x87_causes_after=std::uint16_t{1};b.e.delivery=CandidateNativeFpDelivery{16,0x8081,0,1,i.origin,{}};
        auto p=c.fp.prepare_instruction(i,b,c.flags);check(p.completion()==C::ExceptionDelivered&&p.writeback()==WB::None&&p.result_bytes().size==0,"raw80 pending delivery exports no source result");c.fp.commit_instruction(p,c.flags);check(integer(c.fp.read_field(sw,0,2))==0x8081&&c.flags.read(0x8D5)==0x895,"raw80 pending delivery leaves source status/flags unchanged and acquires no tags");}
    {Case c;NativeRaw80Fixture b;auto i=request();i.origin.virtual_instruction=0x71000000;i.origin.code_selector=std::uint16_t{0x33};i.origin.data_selector=std::uint16_t{0x2B};i.origin.x87_opcode=std::uint16_t{0x36C};auto p=c.fp.prepare_instruction(i,b,c.flags);c.fp.commit_instruction(p,c.flags);check(integer(c.fp.read_field({F::X87InstructionPointer,0},0,4))==0x71000000&&integer(c.fp.read_field({F::X87DataPointer,0},0,4))==0x6040,"raw80 genuine source instruction/data mapping is retained");}
    {Case c;NativeRaw80Fixture b;auto p=c.fp.prepare_instruction(request(),b,c.flags);c.fp.commit_instruction(p,c.flags);rejected([&]{(void)c.fp.read_field({F::X87InstructionPointer,0},0,4);},"raw80 missing actual runtimePC is unbound instead of evidenceVA");}
    for(U mode=0;mode<5;++mode){Case c;c.in.tags=0xFFFC;NativeRaw80Fixture actual;Canned b;b.e=actual.prepare_instruction(request(false),c.fp);if(mode==0)b.e.result.size=9;if(mode==1)b.e.result.bytes[0]^=1;if(mode==2)b.e.writeback=WB::Suppressed;if(mode==3)b.e.result_destination=CandidateNativeFpResultDestination::FullGp32;if(mode==4)b.e.writes[1].captured=bytes(0xFFFC,2);rejected([&]{(void)c.fp.prepare_instruction(request(false),b,c.flags);},"FSTP80 malformed result width/identity/direction/pop rejected");check(integer(c.fp.read_field(sw,0,2))==0,"rejected FSTP80 result never commits its pop");}
    for(bool loading:{true,false})for(U n=0;n<=17;++n)if(n!=(loading?10u:0u)){Case c;Canned b;b.e=valid();auto i=request(loading);i.captured_operand.size=std::uint8_t(n);rejected([&]{(void)c.fp.prepare_instruction(i,b,c.flags);},"raw80 malformed request extent rejected before backend");check(b.calls==0&&c.in.reads.empty(),"malformed raw80 request has no numerical acquisitions or instruction execution");}
}
}
int main(){try{hardware_matrix();stack_faults();malformed();pending_and_origins();std::cout<<"raw80 transfer: "<<checks<<" checks passed; "<<loads<<" loads / "<<stores<<" stores\n";return 0;}catch(const std::exception& e){std::cerr<<"raw80 after "<<checks<<": "<<e.what()<<'\n';return 1;}}
