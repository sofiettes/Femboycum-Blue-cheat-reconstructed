#include "fc/candidate_angle_difference_native.hpp"
#include "native_fld32_fixture.hpp"
#include "native_raw80_fixture.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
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

namespace difference_native_fixture {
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
    fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeFld32Fixture load32;NativeRaw80Fixture raw80;
    std::vector<Request> requests;std::function<void(const Request&)> observer;
    fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& r,const View& v)override{
        requests.push_back(r);if(observer)observer(r);
        if(r.opcode==Op::Fld80||r.opcode==Op::Fstp80)return raw80.prepare_instruction(r,v);
        if(r.opcode==Op::Addss||r.opcode==Op::Subss||r.opcode==Op::CmpLtSs)return scalar.prepare_instruction(r,v);
        auto out=r.opcode==Op::Fld32?load32.prepare_instruction(r,v):ordinary.prepare_instruction(r,v);
        if((r.opcode==Op::Fstp32||r.opcode==Op::Fld32)&&out.completion==fc::CandidateNativeFpCompletion::Advanced){
            out.unbound_environment_count=0;const auto mapped=[&](Field f,U n,U count){Bytes b{};b.size=std::uint8_t(count);for(U k=0;k<count;++k)b.bytes[k]=std::uint8_t(n>>(k*8));out.writes[out.write_count++]={{f,0},0,b};};
            if(!r.origin.virtual_instruction||!r.origin.code_selector||!r.origin.memory_token||!r.origin.data_selector||!r.origin.x87_opcode)throw Failure("difference fixture needs each actual x87 execution origin");
            mapped(Field::X87InstructionPointer,*r.origin.virtual_instruction,4);mapped(Field::X87InstructionSelector,*r.origin.code_selector,2);mapped(Field::X87DataPointer,*r.origin.memory_token,4);mapped(Field::X87DataSelector,*r.origin.data_selector,2);mapped(Field::X87Opcode,*r.origin.x87_opcode,2);
        }return out;
    }
};
struct Case;
struct Algorithms final:fc::CandidateAngleDifferenceNativeEffects {
    Case& c;explicit Algorithms(Case& value):c(value){}
    void fmod_42031040(const Entry&,const View&)override;
};
Bytes literal(const char* hex){const std::string s=hex;Bytes b{};b.size=std::uint8_t(s.size()/2);for(U n=0;n<b.size;++n)b.bytes[n]=std::uint8_t(std::stoul(s.substr(n*2,2),nullptr,16));return b;}
bool equal(const Bytes& a,const Bytes& b){return a.size==b.size&&std::equal(a.bytes.begin(),a.bytes.begin()+a.size,b.bytes.begin());}
struct Case {
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Backend backend;Algorithms algorithms;fc::CandidateAngleDifferenceNativeComponents components;fc::CandidateNativeCallBoundary parent;
    U q,frame,throw_site{},last_phase{};bool trace;std::vector<U> sites;std::vector<std::array<double,2>> arguments;
    std::function<void(const Entry&,Phase&,FpPhase&)> on_return;
    Case(bool t,U first=0x41200000,U second=0x41A00000,U top=0x6000):cpu(m,{0x1000,0x10000,"authored difference native and redirected stack envelope"},inputs,127),fp(fpin,127),flags(127),algorithms(*this),components{algorithms,backend,{}},q(top),frame(top-0x40),trace(t){
        for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(0x12349876);parent=cpu.begin_call(0x41348D1A,5);
        m.put(q,first);m.put(q+4,second);for(U a=frame-0x20;a<q-4;++a)m.byte(a,0xA5);
        m.put(0x42262700,0x8F27AC14);m.put64(0x4206CDC8,0x4076800000000000ull);m.put(0x4206CDD0,0xC3B40000);m.put(0x4206CDD4,0x43340000);m.put(0x4206CDD8,0x43B40000);m.put(0x4206CDDC,0xC3340000);
        constexpr std::array<U,6> locations{0x41573CAF,0x41573D5D,0x41573E0C,0x41573E5F,0x41573E63,0x41573E72},offsets{0x1C,0x18,0x10,0x14,0x20,0x20};
        for(U n=0;n<6;++n){auto& o=components.origins.memory_instructions[n];o.virtual_instruction=0x72000000u+n*4;o.code_selector=std::uint16_t{0x33};o.data_selector=std::uint16_t{0x2B};o.x87_opcode=std::uint16_t(n<3?0x15C:n==3?0x144:n==4?0x37C:0x36C);}
        backend.observer=[this,locations,offsets](const Request& r){if(r.opcode!=Op::Fstp32&&r.opcode!=Op::Fld32&&r.opcode!=Op::Fstp80&&r.opcode!=Op::Fld80)return;const auto it=std::find(locations.begin(),locations.end(),r.origin.evidence_instruction);check(it!=locations.end(),"difference x87 request maps to an actual source instruction");const U n=U(it-locations.begin());origin_sites.insert(*it);check(r.origin.virtual_instruction==0x72000000u+n*4&&r.origin.memory_token==frame+offsets[n],"separate real x87 PCs retain actual current stack destinations");check(r.origin.code_selector==std::uint16_t{0x33}&&r.origin.data_selector==std::uint16_t{0x2B}&&r.origin.x87_opcode==components.origins.memory_instructions[n].x87_opcode,"x87 real selectors/opcode remain required separate supplied inputs");};
        flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void run(){if(trace)traced();else fc::history_angular_delta_with_abi_ordinary(parent,cpu,fp,flags,components);}
    void traced();
    void normal(const char* result,U returned_stack=0,U expected_top=7){check(cpu.reg(R::Esp).read()==(returned_stack?returned_stack:q)&&cpu.reg(R::Esi).read()==0x22222222,"difference physically restores ESI and plainRET without consuming two formals");check(sites==std::vector<U>({0x41573CAA,0x41573D58,0x41573E07}),"all three actual fmod boundaries occur in source order");check(equal(fp.read_field({Field::X87PhysicalRegister,std::uint8_t(expected_top)},0,10),literal(result)),"difference returns exact literal full80-bit ST0 without caller narrowing");const auto sw=fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==(expected_top<<11),"final actual FLD80 returns one value on current x87 stack");check(backend.raw80.loads==1&&backend.raw80.stores==1,"physical cookie spill and return load each execute one actual80-bit transfer");}
};
void Algorithms::fmod_42031040(const Entry& e,const View& before){const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"difference fmod has real physical CALL return word");std::array<double,2> args{};for(U a=0;a<2;++a){const auto b=e.stack_bytes(call.entry_esp+4+a*8,8);W raw=0;for(U n=0;n<8;++n)raw|=W(b[n])<<(n*8);args[a]=std::bit_cast<double>(raw);}c.sites.push_back(call.instruction);c.arguments.push_back(args);
    if(c.throw_site==call.instruction){const auto b=bytes(0x76543210);e.native().storage.write_bytes(c.q+8,b);throw Failure{};}
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.gp[U(R::Eax)]=0xD0000000u+U(call.phase.ordinal);p.fs=0xF0000000u+U(call.phase.ordinal);
    FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));return_float(numeric,bits(float(std::fmod(args[0],args[1]))));
    if(c.on_return)c.on_return(e,p,numeric);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
}
}
#define FC_ANGLE_DIFFERENCE_NATIVE_TRACE(va,cpu,fp,flags) (::difference_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define history_angular_delta_with_abi_ordinary angular_difference_native_test_trace
#include "../src/candidate_angle_difference_native.cpp"
#undef history_angular_delta_with_abi_ordinary
#undef FC_ANGLE_DIFFERENCE_NATIVE_TRACE
namespace difference_native_fixture {
void Case::traced(){fc::angular_difference_native_test_trace(parent,cpu,fp,flags,components);}
void normal_paths(bool trace){
    constexpr std::array<U,8> final_flags{0,4,4,0,4,0,0,4};
    for(U residue=0;residue<8;++residue){Case c(trace,0x41200000,0x41A00000,0x6000+residue);c.run();c.normal("00000000000000a002c0");check(c.flags.read(0x8D5)==final_flags[residue],"difference final ADD ESP has independently literal six flags for stack residue");}
    for(U top=0;top<8;++top){Case c(trace);put(c.fpin.initial,{Field::X87StatusWord,0},top<<11);c.run();c.normal("00000000000000a002c0",0,(top+7)&7);}
    struct Test{float first,second;const char* raw;};const Test tests[]{{10,20,"00000000000000a002c0"},{350,0,"00000000000000a002c0"},{0,350,"00000000000000a00240"},{180,0,"00000000000000b40640"},{-180,0,"00000000000000b406c0"},{540,0,"00000000000000b40640"},{-540,0,"00000000000000b406c0"},{720,-45,"00000000000000b40440"}};
    for(const auto& t:tests){Case c(trace,bits(t.first),bits(t.second));c.run();c.normal(t.raw);check(std::all_of(c.arguments.begin(),c.arguments.end(),[](const auto& a){return a[1]==360;}),"three actual fmod physical modulus arguments remain binary64 360");}
    for(U input:{0x7FC12345u,0x7F812345u,0x7F800000u,0xFF800000u}){Case c(trace,input,bits(10));c.run();c.normal("00000000000000a002c0");check(c.arguments.front()[0]==0,"actual classifier source replaces each first nonfinite input before widening");}
    for(U input:{0x7FC12345u,0x7F812345u,0x7F800000u,0xFF800000u}){Case c(trace,0,input);c.run();c.normal("00000000000000000000");check(c.arguments[1][0]==0,"actual second classifier replaces NaN/infinity before second fmod");}
    {Case c(trace,0x80000000,0);c.run();c.normal("00000000000000000080");}
    {Case c(trace,1,0);c.run();c.normal("00000000000000806a3f");}
    {Case c(trace,0,bits(1));c.m.put64(0x4206CDC8,0x7FF8000000000000ull);c.run();const auto result=c.fp.read_field({Field::X87PhysicalRegister,7},0,10);check((result.bytes[8]==0xFF&&(result.bytes[9]&0x7F)==0x7F),"live NaN modulus reaches third actual classifier NaN corridor and real NaN return");}
    {Case c(trace,bits(200),0);c.m.put(0x4206CDD0,0x7F800000);c.run();c.normal("00000000000000000000");check(c.arguments.back()[0]==0,"live infinity normalization operand reaches third classifier infinity sanitization");}
    {Case c(trace,0,0);c.fpin.unavailable_initial_xmm0=true;c.run();c.normal("00000000000000000000");}
}
void live_state_and_failures(bool trace){
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&,FpPhase&){if(e.native().call.instruction!=0x41573CAA)return;const auto b=bytes(bits(30));e.native().storage.write_bytes(c.q+4,b);};c.run();c.normal("00000000000000a003c0");check(c.arguments[1][0]==30,"second physical formal is freshly read after first actual fmod");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){if(e.native().call.instruction!=0x41573CAA)return;const auto old=e.native().storage.read_bytes(c.frame,0x48);const std::vector<std::uint8_t> image(old.begin(),old.end());c.frame=0x7800;e.native().storage.write_bytes(c.frame,image);const auto cookie=bytes(0x8F27AC14u^c.frame);e.native().storage.write_bytes(c.frame+0x34,cookie);p.gp[U(R::Esi)]=c.frame+0x30;p.gp[U(R::Esp)]=c.frame;};c.run();c.normal("00000000000000a002c0",0x7840);}
    for(U site:{0x41573CAAu,0x41573D58u,0x41573E07u}){Case c(trace);c.throw_site=site;rejected([&]{c.run();},"actual fmod exception retains source prefix and stops helper");check(c.sites.back()==site&&c.m.peek(c.q+8)==0x76543210,"fmod completed mutation survives without later callback");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"fmod failure poisons shared CPU");rejected([&]{(void)c.fp.read_field({Field::Mxcsr,0},0,4);},"fmod failure poisons shared FP");}
    for(U prefix=0;prefix<10;++prefix){Case c(trace);std::array<std::uint8_t,10> old{};
        // Arm only at the actual80-bit store, after the earlier MOVUPS writes.
        auto observer=c.backend.observer;c.backend.observer=[&](const Request& r){observer(r);if(r.opcode==Op::Fstp80){for(U n=0;n<10;++n)old[n]=c.m.cells[c.frame+0x20+n];c.m.failed_address=c.frame+0x20;c.m.prefix=prefix;}};rejected([&]{c.run();},"partial80-bit cookie spill fails before pop commit");const auto raw=literal("00000000000000a002c0");for(U n=0;n<10;++n)check(c.m.cells[c.frame+0x20+n]==(n<prefix?raw.bytes[n]:old[n]),"FSTP80 retains exact completed10-byte prefix and old suffix");const auto sw=c.fp.read_field({Field::X87StatusWord,0},0,2);check(((U(sw.bytes[0])|(U(sw.bytes[1])<<8))&0x3800)==0x3800,"partial FSTP80 has no invented stack pop or cookie call");}
    {Case c(trace);auto observer=c.backend.observer;c.backend.observer=[&](const Request& r){observer(r);if(r.opcode==Op::Fstp80){const auto b=bytes(0);c.cpu.write_stack_bytes(c.frame+0x34,b);}};rejected([&]{c.run();},"real cookie source rejects corrupted physical savedcookie");check(c.backend.raw80.stores==1&&c.backend.raw80.loads==0,"cookie failure follows actual80-bit spill and precedes reload");}
    {Case c(trace);auto observer=c.backend.observer;c.backend.observer=[&](const Request& r){observer(r);if(r.opcode==Op::Fstp80)c.m.short_address=c.frame+0x20;};rejected([&]{c.run();},"short current80-bit cookie reload rejects before native FLD");check(c.backend.raw80.stores==1&&c.backend.raw80.loads==0&&c.flags.read(0x8D5)==0x44&&c.cpu.reg(R::Esp).read()==c.frame,"reload failure retains completed physicalcookie/CMP and original spilled-pop state");}
    {Case c(trace);const auto changed=literal("0100000000000000ff3f");c.m.before_read=[&](U a,U){if(a==0x42262700&&c.m.reads[a]==2)c.cpu.write_stack_bytes(c.frame+0x20,{changed.bytes.data(),10});};c.run();c.normal("0100000000000000ff3f");check(c.backend.raw80.loads==1,"final FLD80 reads current entire unsupported encoding without a caller narrowing");}
    {Case c(trace);c.m.short_address=c.frame+0x32;rejected([&]{c.run();},"real classifier high-word short read fails without fmod result");check(c.sites.empty(),"short classifier operand precedes first fmod");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed difference source boundary cannot be reused");}
}
}
int main(){using namespace difference_native_fixture;try{for(bool trace:{false,true}){normal_paths(trace);live_state_and_failures(trace);}check(coverage.size()==127,"all127 difference source instructions executed through real public entry");check(origin_sites.size()==6,"all six actual x87 memory-origin mappings exercised");std::ofstream out("angle-difference-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"angle difference native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"angle difference after "<<checks<<": "<<e.what()<<'\n';return 1;}}
