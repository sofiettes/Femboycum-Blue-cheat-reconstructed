#include "fc/candidate_angle_vectors_native.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace angle_native_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Field=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;using Bytes=fc::CandidateNativeFpBytes;
using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage,origin_sites;
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored native angle input failure"):std::runtime_error(why) {}};
template<class Fn>void rejected(Fn fn,const char* reason){bool caught=false;try{fn();}catch(const Failure&){caught=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){caught=true;}check(caught,reason);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8u);return value;}
U bits(float f){return std::bit_cast<U>(f);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;
    std::map<U,U> reads,writes;std::optional<U> missing,short_address,failed_address;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        ++reads[a];if(before_read)before_read(a,n);if(missing==a)throw Failure{};scratch.clear();
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound native angle byte at "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}
        return {scratch.data(),short_address==a?n-1:n};
    }
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];for(U n=0;n<b.size();++n){if(failed_address==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[a+n]=b[n];}
    void put64(U a,W value){for(U n=0;n<8;++n)cells[a+n]=std::uint8_t(value>>(n*8u));}
    void byte(U a,U value){cells[a]=std::uint8_t(value);}
    U peek(U a){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n){if(!cells.contains(a+n))throw Failure{};b[n]=cells.at(a+n);}return word(b);}
};
struct Phase{std::array<std::optional<U>,8> gp;std::map<U,std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(!phases.contains(p.ordinal))throw Failure{};const auto& m=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!m.contains(a+i))throw Failure{};scratch.push_back(m.at(a+i));}return scratch;}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
const std::vector<Key>& keys(){static const std::vector<Key> all=[] {std::vector<Key> v{{Field::X87ControlWord,0},{Field::X87StatusWord,0},{Field::X87TagWord,0}};for(U i=0;i<8;++i)v.push_back({Field::X87PhysicalRegister,std::uint8_t(i)});for(U i=0;i<8;++i)v.push_back({Field::XmmRegister,std::uint8_t(i)});v.push_back({Field::Mxcsr,0});for(auto f:{Field::X87Opcode,Field::X87InstructionPointer,Field::X87InstructionSelector,Field::X87DataPointer,Field::X87DataSelector})v.push_back({f,0});return v;}();return all;}
U index(Key key){const auto it=std::find(keys().begin(),keys().end(),key);if(it==keys().end())throw Failure{};return U(it-keys().begin());}
U width(Key key){if(key.field==Field::X87PhysicalRegister)return 10;if(key.field==Field::XmmRegister)return 16;if(key.field==Field::Mxcsr||key.field==Field::X87InstructionPointer||key.field==Field::X87DataPointer)return 4;return 2;}
struct FpPhase{std::array<Bytes,25> fields{};};
void put(FpPhase& p,Key key,U value){auto& b=p.fields[index(key)];b.size=std::uint8_t(width(key));if(b.size>4)throw Failure{};for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(value>>(n*8u));}
U get(const FpPhase& p,Key key){const auto& b=p.fields[index(key)];if(b.size>4)throw Failure{};U value=0;for(U n=0;n<b.size;++n)value|=U(b.bytes[n])<<(n*8u);return value;}
struct FpInputs final:fc::CandidateNativeFpInputs {
    FpPhase initial;std::map<W,FpPhase> phases;bool unavailable_initial_xmm0{};
    FpInputs(){for(auto k:keys())initial.fields[index(k)].size=std::uint8_t(width(k));put(initial,{Field::X87ControlWord,0},0x37F);put(initial,{Field::X87TagWord,0},0xFFFF);put(initial,{Field::Mxcsr,0},0x1F80);}
    std::span<const std::uint8_t> read(const FpPhase& p,Key k,U o,U n){const auto& b=p.fields[index(k)];if(o+n>b.size)throw Failure{};return {b.bytes.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(unavailable_initial_xmm0&&k==Key{Field::XmmRegister,0})throw Failure("unused incoming angle XMM0 was acquired");return read(initial,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{if(!phases.contains(p.ordinal))throw Failure{};return read(phases.at(p.ordinal),k,o,n);}
};
// This builds the exact extended representation of an authored binary32 return.
// It is no implementation or observation of the original CRT math algorithm.
void return_float(FpPhase& p,U value){
    const U sign=value>>31,exponent=(value>>23)&255,frac=value&0x7FFFFF;
    U tag=0,biased=0;W significand=0;
    if(exponent==255){biased=0x7FFF;significand=(W(1)<<63)|(W(frac)<<40);tag=2;}
    else if(exponent){biased=exponent-127+16383;significand=W(0x800000|frac)<<40;}
    else if(frac){const U count=std::bit_width(frac);biased=U(int(count)-150+16383);significand=W(frac)<<(64-count);}
    else tag=1;
    const U sw=get(p,{Field::X87StatusWord,0}),top=(((sw>>11)&7)+7)&7;
    put(p,{Field::X87StatusWord,0},(sw&~0x3800u)|(top<<11));const U tw=get(p,{Field::X87TagWord,0});put(p,{Field::X87TagWord,0},(tw&~(3u<<(top*2)))|(tag<<(top*2)));
    auto& b=p.fields[index({Field::X87PhysicalRegister,std::uint8_t(top)})];b.size=10;
    for(U n=0;n<8;++n)b.bytes[n]=std::uint8_t(significand>>(n*8u));b.bytes[8]=std::uint8_t(biased);b.bytes[9]=std::uint8_t((biased>>8)|(sign<<7));
}
struct Backend final:fc::CandidateNativeFpInstructionBackend {
    fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture packed;
    std::vector<Request> requests;std::function<void(const Request&)> observer;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{
        requests.push_back(r);if(observer)observer(r);if(r.opcode==Op::Mulps)return packed.prepare_instruction(r,v);
        if(r.opcode==Op::Addss||r.opcode==Op::Subss)return scalar.prepare_instruction(r,v);
        auto out=ordinary.prepare_instruction(r,v);
        if(r.opcode==Op::Fstp32&&out.completion==fc::CandidateNativeFpCompletion::Advanced){
            // The numerical fixture intentionally leaves virtual environment
            // fields unbound. This authored adapter additionally knows the six
            // separately supplied actual execution locations for this test.
            out.unbound_environment_count=0;
            const auto mapped=[&](Field field,U value,U count){Bytes b{};b.size=std::uint8_t(count);for(U n=0;n<count;++n)b.bytes[n]=std::uint8_t(value>>(n*8));out.writes[out.write_count++]={{field,0},0,b};};
            if(!r.origin.virtual_instruction||!r.origin.code_selector||!r.origin.memory_token||!r.origin.data_selector||!r.origin.x87_opcode)throw Failure("authored angle fixture requires each actual FSTP origin");
            mapped(Field::X87InstructionPointer,*r.origin.virtual_instruction,4);mapped(Field::X87InstructionSelector,*r.origin.code_selector,2);
            mapped(Field::X87DataPointer,*r.origin.memory_token,4);mapped(Field::X87DataSelector,*r.origin.data_selector,2);mapped(Field::X87Opcode,*r.origin.x87_opcode,2);
        }
        return out;
    }
};
struct Case;
struct Algorithms final:fc::CandidateAngleVectorsNativeEffects {
    Case& c;explicit Algorithms(Case& value):c(value){}
    void invoke(bool,const Entry&,const View&);
    void sin_420338d0(const Entry& e,const View& v)override{invoke(true,e,v);}
    void cos_42030390(const Entry& e,const View& v)override{invoke(false,e,v);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,
    fc::CandidateNativeConditionState&,fc::CandidateAngleVectorsNativeComponents&);
struct Case {
    static constexpr U angles=0x20000,out0=0x30000,out1=0x31000,out2=0x32000;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Backend backend;Algorithms algorithms;fc::CandidateAngleVectorsNativeComponents components;
    fc::CandidateNativeCallBoundary parent;U q,frame,throw_site{},empty_return_site{},last_phase{};bool trace;
    std::vector<U> sites,results;std::vector<double> arguments;
    std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
    Case(bool t,U top=0x6000,bool saved=true):cpu(m,{0x1000,0x10000,"authored angle helper and redirected stack envelope"},inputs,105),fp(fpin,105),flags(105),algorithms(*this),components{algorithms,backend,{}},q(top),frame(top-0x8C),trace(t){
        for(U n=0;n<8;++n)if(saved||n!=U(R::Ebp))cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(0x4134922B,5);
        m.put(q,angles);m.put(q+4,out0);m.put(q+8,out1);m.put(q+12,out2);for(U n=0;n<3;++n)m.put(angles+n*4,0);
        for(U a=frame-0x20;a<q-4;++a)m.byte(a,0xA5);for(U out:{out0,out1,out2})for(U n=0;n<12;++n)m.byte(out+n,0xA5);
        m.put(0x4206D040,0x3C8EFA35);for(U n=0;n<4;++n)m.put(0x4205A560+n*4,0x80000000);
        for(U n=0;n<6;++n){auto& origin=components.origins.result_stores[n];origin.virtual_instruction=0x71500000u+n*4;origin.code_selector=std::uint16_t{0x33};origin.data_selector=std::uint16_t{0x2B};origin.x87_opcode=std::uint16_t{0x15D};}
        constexpr std::array<U,6> stores{0x415740B4,0x415740D3,0x41574103,0x41574122,0x41574152,0x41574171};
        constexpr std::array<U,6> offsets{0x18,0x1C,8,0xC,0x10,0x14};
        backend.observer=[this,stores,offsets](const Request& r){if(r.opcode!=Op::Fstp32)return;const auto it=std::find(stores.begin(),stores.end(),r.origin.evidence_instruction);check(it!=stores.end(),"angle FSTP comes from actual six instruction sites");const U n=U(it-stores.begin());origin_sites.insert(*it);
            check(r.origin.virtual_instruction==0x71500000u+n*4&&r.origin.memory_token==frame+offsets[n],"separate actual FSTP origin and current ESP destination forwarded");
            check(r.origin.code_selector==std::uint16_t{0x33}&&r.origin.data_selector==std::uint16_t{0x2B}&&r.origin.x87_opcode==std::uint16_t{0x15D},"actual selectors/opcode retain supplied evidence-independent metadata");};
        flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::candidate_entry_angle_vectors_with_native_entry_ordinary(parent,cpu,fp,flags,components);}
    void normal(U returned_stack=0){
        check(cpu.reg(R::Esp).read()==(returned_stack?returned_stack:q),"angle plainRET leaves four physical formals for caller cleanup");
        check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"angle physically restores all four saved GP words");
        check(sites==std::vector<U>({0x415740AF,0x415740CE,0x415740FE,0x4157411D,0x4157414D,0x4157416C}),"six exact native trig CALL occurrences retain order");
        check(arguments.size()==6&&arguments[0]==arguments[1]&&arguments[2]==arguments[3]&&arguments[4]==arguments[5],"each cosine reads the exact saved widened argument of its sine");
        check(cpu.reg(R::Eax).read()==0xD0000000u+last_phase,"unused return EAX retains actual last algorithm phase rather than numeric result");
    }
};
void Algorithms::invoke(bool sine,const Entry& e,const View& before){
    const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"angle exact algorithm has physical CALL continuation");
    const auto arg=e.stack_bytes(call.entry_esp+4,8);W raw=0;for(U n=0;n<8;++n)raw|=W(arg[n])<<(8*n);const double value=std::bit_cast<double>(raw);
    c.sites.push_back(call.instruction);c.arguments.push_back(value);const U result=bits(float(sine?std::sin(value):std::cos(value)));c.results.push_back(result);
    if(c.throw_site==call.instruction){const auto b=bytes(0x76543210);e.native().storage.write_bytes(Case::angles+0x10,b);throw Failure{};}
    Phase returned;for(U n=0;n<8;++n)returned.gp[n]=e.reg(R(n)).read();returned.gp[U(R::Esp)]=call.entry_esp+4;returned.gp[U(R::Eax)]=0xD0000000u+U(call.phase.ordinal);returned.fs=0xF0000000u+U(call.phase.ordinal);
    FpPhase numerical=c.fpin.initial;for(auto key:keys())if(index(key)<20)numerical.fields[index(key)]=before.read_field(key,0,width(key));
    if(c.empty_return_site!=call.instruction)return_float(numerical,result);
    if(c.on_return)c.on_return(e,returned,numerical);returned.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(returned));c.fpin.phases.emplace(call.phase.ordinal,std::move(numerical));
}
} // namespace angle_native_fixture

#define FC_ANGLE_VECTORS_NATIVE_TRACE(va,cpu,fp,flags) (::angle_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_entry_angle_vectors_with_native_entry_ordinary angle_vectors_native_test_trace
#include "../src/candidate_angle_vectors_native.cpp"
#undef candidate_entry_angle_vectors_with_native_entry_ordinary
#undef FC_ANGLE_VECTORS_NATIVE_TRACE
namespace angle_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateAngleVectorsNativeComponents& parts){fc::angle_vectors_native_test_trace(call,cpu,fp,flags,parts);}
void zero_outputs(Case& c,U a=Case::out0,U b=Case::out1,U d=Case::out2){
    const std::array<U,9> expected{0x3F800000,0,0x80000000,0,0xBF800000,0x80000000,0,0,0x3F800000};
    for(U n=0;n<3;++n){check(c.m.peek(a+n*4)==expected[n],"zero-angle forward literal IEEE bits");check(c.m.peek(b+n*4)==expected[n+3],"zero-angle right literal IEEE bits");check(c.m.peek(d+n*4)==expected[n+6],"zero-angle up literal IEEE bits");}
}
void normal_paths(bool trace){
    constexpr std::array<U,8> final_flags{0,4,4,0,0x14,0x10,0x10,0x14};
    for(U residue=0;residue<8;++residue){Case c(trace,0x6000+residue);c.run();c.normal();zero_outputs(c);check(c.flags.read(0x8D5)==final_flags[residue],"final ADD ESP flags are literal for each stack residue");}
    {Case c(trace);c.m.put(Case::angles,0x42B40000);c.m.put(Case::angles+4,0x42340000);c.m.put(Case::angles+8,0xC1F00000);c.run();c.normal();
        check(c.arguments[0]==double(std::bit_cast<float>(0x3FC90FDBu))&&c.arguments[2]==double(std::bit_cast<float>(0x3F490FDBu))&&c.arguments[4]==double(std::bit_cast<float>(0xBF060A92u)),"actual binary32 degree scaling then exact widening feeds physical CRT arguments");
        check(c.results==std::vector<U>({0x3F800000,0xB33BBD2E,0x3F3504F3,0x3F3504F3,0xBF000000,0x3F5DB3D7}),"authored trig fixture returns literal binary32 values for the three widened arguments");
        const std::array<U,9> expected{0xB304C063,0xB304C063,0xBF800000,0x3F7746EA,0xBE8483ED,0xB2BBBD2E,0x3E8483ED,0x3F7746EA,0xB3229634};
        for(U n=0;n<9;++n)check(c.m.peek((n<3?Case::out0:n<6?Case::out1:Case::out2)+(n%3)*4)==expected[n],"nonzero orientation has independently grouped literal binary32 vector outputs");
        const auto st=c.fp.read_field({Field::X87StatusWord,0},0,2),tags=c.fp.read_field({Field::X87TagWord,0},0,2);check((U(st.bytes[0])|(U(st.bytes[1])<<8))==0&&(U(tags.bytes[0])|(U(tags.bytes[1])<<8))==0xFFFF,"six real FSTP transactions consume returned ST0 and restore empty stack");
    }
    {Case c(trace);c.run();check(c.cpu.exception_chain_head()==0xF0000000u+c.last_phase,"actual last returned FS0 survives frameless angle helper");const auto ip=c.fp.read_field({Field::X87InstructionPointer,0},0,4),dp=c.fp.read_field({Field::X87DataPointer,0},0,4);check(word({ip.bytes.data(),4})==0x71500014&&word({dp.bytes.data(),4})==c.frame+0x14,"last actual FSTP retains genuine instruction/data pointers");}
    {Case c(trace);c.fpin.unavailable_initial_xmm0=true;c.run();c.normal();zero_outputs(c);check(c.arguments.front()==0,"initial memory MOVSS defines full XMM0 without old-lane acquisition");}
}
void live_arguments(bool trace){
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction!=0x415740AF)return;const auto a=bytes(0x42B40000),b=bytes(0x42340000);e.native().storage.write_bytes(Case::angles+4,a);e.native().storage.write_bytes(Case::angles+8,b);};c.run();c.normal();check(c.arguments[0]==0&&c.arguments[2]==double(std::bit_cast<float>(0x3FC90FDBu))&&c.arguments[4]==double(std::bit_cast<float>(0x3F490FDBu)),"later angle pointees remain live after earlier sine callback");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction!=0x4157416C)return;p.gp[U(R::Ebx)]=Case::out0+0x100;p.gp[U(R::Edi)]=Case::out1+0x100;p.gp[U(R::Esi)]=Case::out2+0x100;};c.run();c.normal();zero_outputs(c,Case::out0+0x100,Case::out1+0x100,Case::out2+0x100);check(c.m.peek(Case::out0)==0xA5A5A5A5,"output pointers use actual returned GP state without typed overlay");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction!=0x415740AF)return;const auto old=e.native().storage.read_bytes(c.frame,0x8C);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7800;e.native().storage.write_bytes(c.frame,image);p.gp[U(R::Esp)]=c.frame;};c.run();c.normal(0x788C);zero_outputs(c);}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction==0x4157416C)p.gp[U(R::Eax)].reset();};c.run();check(c.cpu.reg(R::Esp).read()==c.q,"unconsumed missing final EAX does not block source RET");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"final actual unavailable EAX stays missing");}
    {Case c(trace);c.m.put(c.q+4,c.frame+0x68);c.run();c.normal();check(c.m.peek(Case::out2)==0x3F800000&&c.m.peek(Case::out2+8)==0x3F800000,"first output alias changes later fresh local pitch-vector read");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction!=0x415740AF)return;const auto b=bytes(0);e.native().storage.write_bytes(c.q,b);e.native().storage.write_bytes(c.q+4,b);e.native().storage.write_bytes(c.q+8,b);e.native().storage.write_bytes(c.q+12,b);};c.run();c.normal();zero_outputs(c);check(c.m.peek(c.q)==0,"four formals were consumed by actual ordered prologue loads before trig calls");}
}
void failures(bool trace){
    for(U site:{0x415740AFu,0x415740CEu,0x415740FEu,0x4157411Du,0x4157414Du,0x4157416Cu}){Case c(trace);c.throw_site=site;rejected([&]{c.run();},"actual trig algorithm exception propagates before its FSTP");check(c.sites.back()==site&&c.m.peek(Case::angles+0x10)==0x76543210,"trig exception retains completed checked effects with no later call");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"trig failure poisons shared CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"trig failure poisons shared FP");rejected([&]{(void)c.flags.read(1);},"trig failure poisons shared conditions");}
    constexpr std::array<U,6> offsets{0x18,0x1C,8,0xC,0x10,0x14};
    for(U n=0;n<6;++n)for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed_address=c.frame+offsets[n];c.m.prefix=prefix;rejected([&]{c.run();},"partial FSTP write retains prefix before numeric-state commit");const auto b=bytes(n%2?0x3F800000u:0u);for(U k=0;k<4;++k)check(c.m.cells[c.frame+offsets[n]+k]==(k<prefix?b[k]:0xA5),"actual FSTP returned-ST0 output prefix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3800,"failed FSTP output has no invented x87 pop");check(c.sites.size()==n+1,"failed FSTP precedes next actual trig call");}
    for(U prefix=0;prefix<8;++prefix){Case c(trace);c.m.failed_address=Case::out0;c.m.prefix=prefix;rejected([&]{c.run();},"first MOVLPS partial store retains actual output prefix");const std::array<std::uint8_t,8> result{0,0,0x80,0x3F,0,0,0,0};for(U n=0;n<8;++n)check(c.m.cells[Case::out0+n]==(n<prefix?result[n]:0xA5),"MOVLPS eight-byte publication prefix exact");check(c.m.peek(Case::out1)==0xA5A5A5A5,"partial first output precedes all later vector stores");}
    for(U address:{Case::angles,0x4206D040u,0x4205A560u}){Case c(trace);c.m.short_address=address;rejected([&]{c.run();},"reached short angle memory operand is never zero padded");check(c.m.peek(Case::out1)==0xA5A5A5A5,"short input leaves later output untouched");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase& p){if(e.native().call.instruction!=0x415740AF)return;put(p,{Field::X87ControlWord,0},0x37E);put(p,{Field::X87StatusWord,0},0x3881);};rejected([&]{c.run();},"pending x87 invalid cause delivers at actual first waiting FSTP");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check((U(sw.bytes[0])|(U(sw.bytes[1])<<8))==0x3881&&c.m.peek(c.frame+0x18)==0xA5A5A5A5,"delivered FSTP writes no numeric result and invents no pop");check(c.sites.size()==1&&c.cpu.reg(R::Esp).read()==c.frame,"delivered FP exception retains actual completed CALL without invented RET or nextcall");}
    {Case c(trace);c.m.put(c.q+12,c.q-4);rejected([&]{c.run();},"last output return-word alias reaches actual checked RET mismatch");check(c.m.peek(c.q-4)==0&&c.m.peek(Case::out1+4)==0xBF800000,"checked RET failure retains all completed vector stores");}
    {Case c(trace,0x6000,false);rejected([&]{c.run();},"unavailable saved EBP fails at first physical PUSH");check(c.m.writes.empty(),"missing saved register has no fabricated prologue prefix");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed angle source boundary cannot be reused");}
}
}
int main(){using namespace angle_native_fixture;try{for(bool trace:{false,true}){normal_paths(trace);live_arguments(trace);failures(trace);}check(coverage.size()==105,"all105 original angle source instructions executed");check(origin_sites.size()==6,"all6 genuine FSTP origin mappings exercised");std::ofstream out("angle-vectors-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"angle vectors native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"angle vectors after "<<checks<<": "<<e.what()<<'\n';return 1;}}
