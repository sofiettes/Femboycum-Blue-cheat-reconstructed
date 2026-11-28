#include "candidate_property_lookup_native_test_access.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>
namespace fc::property_tests {
std::set<std::uint32_t> reached;
bool capture=false;
std::vector<std::uint32_t> observed;
void row(std::uint32_t va){reached.insert(va);if(capture)observed.push_back(va);}
}
namespace {
using namespace fc;using U=std::uint32_t;using W=std::uint64_t;using R=CandidateNativeRegister;
constexpr U All=0x8D5,AF=0x10;std::size_t checks=0;
void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class F>void rejected(F&& f,const char* why){bool yes=false;try{f();}catch(const UnsupportedCandidateNativeAbiPath&){yes=true;}check(yes,why);}
[[noreturn]]void missing(){throw UnsupportedCandidateNativeAbiPath("authored unavailable property input");}
struct Event{bool write;U address,count,esp;std::array<std::uint8_t,4> value{};};
struct Page{std::vector<std::uint8_t> bytes=std::vector<std::uint8_t>(0x10000,0xA5);std::vector<bool> known=std::vector<bool>(0x10000,false);};
struct Memory final:CandidateStorageEffects{
    std::map<U,Page> pages;std::vector<Event> events;CandidateNativeAbiState* cpu=nullptr;
    std::optional<std::size_t> fail;U cut=0;bool fail_write=false;
    Page& page(U a){return pages[a>>16];}
    void put(U a,U v){for(U j=0;j<4;++j){auto& p=page(a+j);p.bytes[(a+j)&0xFFFFu]=static_cast<std::uint8_t>(v>>(j*8u));p.known[(a+j)&0xFFFFu]=true;}}
    U get(U a){U v=0;for(U j=0;j<4;++j){auto& p=page(a+j);if(!p.known[(a+j)&0xFFFFu])missing();v|=U(p.bytes[(a+j)&0xFFFFu])<<(j*8u);}return v;}
    std::uint8_t raw(U a){return page(a).bytes[a&0xFFFFu];}
    std::span<std::uint8_t> bind_bytes(U,U)override{missing();}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{
        if(n!=4 || W(a)+n>(W(1)<<32) || (a&0xFFFFu)+n>0x10000u)missing();
        events.push_back({false,a,n,cpu?cpu->reg(R::Esp).read():0,{}});
        auto& p=page(a);for(U j=0;j<n;++j)if(!p.known[(a&0xFFFFu)+j])missing();
        const U actual=fail && *fail==events.size()-1 && !fail_write?cut:n;
        return {p.bytes.data()+(a&0xFFFFu),actual};
    }
    void write_bytes(U a,std::span<const std::uint8_t> b)override{
        if(b.size()!=4 || W(a)+b.size()>(W(1)<<32))missing();
        Event e{true,a,4,cpu?cpu->reg(R::Esp).read():0,{}};std::copy(b.begin(),b.end(),e.value.begin());events.push_back(e);
        const bool stop=fail && *fail==events.size()-1 && fail_write;
        const U n=stop?cut:4u;
        for(U j=0;j<n;++j){auto& p=page(a+j);p.bytes[(a+j)&0xFFFFu]=b[j];p.known[(a+j)&0xFFFFu]=true;}
        if(stop)missing();
    }
    U allocate_41da7b7c(U)override{missing();}
    void copy_4200c9a0(U,U,U)override{missing();}
    void dispose_41da7be5(U,U)override{missing();}
    void dispose_aligned_41da7bf3(U,U,U)override{missing();}
};
struct Inputs final:CandidateNativeAbiInputs{
    U queries=0;
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase,U,U)override{++queries;missing();}
    U register_after_call(CandidateNativeCallPhase,R)override{++queries;missing();}
    U exception_chain_head_at_entry()override{++queries;missing();}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{++queries;missing();}
};
struct FpInputs final:CandidateNativeFpInputs{
    U queries=0;
    std::span<const std::uint8_t> bytes_at_entry(CandidateNativeFpFieldKey,U,U)override{++queries;missing();}
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase,CandidateNativeFpFieldKey,U,U)override{++queries;missing();}
};
struct Case{
    Memory m;Inputs inputs;FpInputs fpin;CandidateNativeAbiState cpu;CandidateNativeConditionState flags{71};CandidateNativeFpState fp;
    CandidateNativeCallBoundary call;bool outer,trace;U s;
    Case(bool o,bool t,U lo=0x8000):cpu(m,{lo,0x10000,"authored bounded reached physical stack"},inputs,71),fp(fpin,71),outer(o),trace(t){
        m.cpu=&cpu;cpu.define_register(R::Esp,0xF000);cpu.define_register(R::Ebp,0x11111010);cpu.define_register(R::Ebx,0x22222020);
        cpu.define_register(R::Edi,0x33333030);cpu.define_register(R::Esi,0x44444040);if(outer)cpu.define_register(R::Ecx,0x1000);
        call=cpu.begin_call(0x41401234,5);s=call.entry_esp;m.events.clear();
    }
    void args(U a=0x2000,U b=0x99,U c=0x7000){m.put(s+4,a);m.put(s+8,b);m.put(s+12,c);}
    void record(U r,U offset=0){m.put(r+0xC,offset);m.put(r+0x10,0x4000);m.put(r+0x14,0x4000);m.put(r+0x1C,0x3000);m.put(r+0x20,0x3000);}
    void leaf(U r,U slot=0x4000,U ptr=0x6000,U offset=0x40){m.put(r+0x10,slot);m.put(r+0x14,slot+8);m.put(slot,0x99);m.put(slot+4,ptr);m.put(ptr+0x2C,offset);}
    void run(){if(outer){if(trace)fixture_only_property_outer(call,cpu,flags);else lookup_property_41b89800_with_abi_ordinary(call,cpu,flags);}
        else{if(trace)fixture_only_property_child(call,cpu,flags);else lookup_property_child_41b89240_with_abi_ordinary(call,cpu,flags);}}
    U result(){return cpu.reg(R::Eax).read();}
    void normal(U expected){check(result()==expected,"literal expected full EAX");check(cpu.reg(R::Esp).read()==s+4+(outer?12u:0u),"actual RET/RET12 physical ESP");check(inputs.queries==0&&fpin.queries==0,"no opaque GP/stack/FP/FS0 acquisition");}
};
void setup(Case& f,U mode){
    f.args(f.outer?7u:0x2000u);f.record(0x2000,0x100);
    if(f.outer){f.m.put(0x1000,0x2000);f.m.put(0x1004,0x202C);f.m.put(0x2000,7);}
    if(mode==0){if(f.outer){f.m.put(0x1004,0x2000);}return;}
    if(mode==1){f.leaf(0x2000);return;}
    if(mode==2){f.m.put(0x2000+0x20,0x302C);f.record(0x3000,0x20);f.m.put(0x3008,0x99);f.m.put(0x3004,0x6000);f.m.put(0x600C,0x500);return;}
    f.m.put(0x2020,0x3058);f.record(0x3000);f.m.put(0x3008,1);f.record(0x302C,0x20);f.m.put(0x3034,2);
    if(mode==3){f.m.put(0x3048,0x3100);f.m.put(0x304C,0x312C);f.record(0x3100,3);f.m.put(0x3108,1);f.leaf(0x3100,0x4010,0x6000,0x10);return;}
    f.m.put(0x4000,0x98);f.m.put(0x2014,0x4008);
}
void values_and_laziness(bool trace){
    {Case f(true,trace);f.m.put(0x1000,0x90000000);f.m.put(0x1004,0x90000000);f.run();f.normal(0);check(f.flags.read(All)==0x44,"empty outer final CMP has known AF0");}
    {Case f(true,trace);f.m.put(0x1000,0xFFFFFFF0);f.m.put(0x1004,0x1C);f.m.put(0xFFFFFFF0,8);f.m.put(f.s+4,7);f.m.put(f.s+8,0x99);f.run();f.normal(0);rejected([&]{(void)f.flags.read(AF);},"exhausted XOR leaves AF unavailable");}
    for(U mode=0;mode<5;++mode){Case f(false,trace);setup(f,mode);f.run();const std::array<U,5> expected{0,0x140,0x120,0x133,0};f.normal(expected[mode]);}
    for(U mode=1;mode<5;++mode){Case f(true,trace);setup(f,mode);f.run();const std::array<U,5> expected{0,0x140,0x120,0x133,0};f.normal(expected[mode]);check(f.cpu.reg(R::Ebp).read()==0x11111010&&f.cpu.reg(R::Ebx).read()==0x22222020,"outer physical saved words restored");}
    {Case f(false,trace);setup(f,1);f.m.put(f.s+12,0);f.run();f.normal(0x140);check(std::count_if(f.m.events.begin(),f.m.events.end(),[](const Event& e){return !e.write&&e.address==0x4004;})==1,"null output skips only first leaf-pointer load");}
    {Case f(false,trace);f.args(0x2000,0x99,0);f.record(0x2000,0x100);f.m.put(0x2020,0x302C);f.record(0x3000,0x20);f.m.put(0x3008,0x99);
        const auto optional_unknown=[&]{for(U i=0;i<4;++i)if(f.m.page(0x3004).known[0x3004+i])return false;return true;};
        check(optional_unknown(),"nested direct null output starts with all four optional-pointer bytes unavailable");
        property_tests::observed.clear();property_tests::capture=trace;f.run();property_tests::capture=false;f.normal(0x120);
        check(optional_unknown(),"nested direct null output leaves optional-pointer bytes unavailable");
        check(std::none_of(f.m.events.begin(),f.m.events.end(),[](const Event& e){return !e.write&&e.address==0x3004;}),"nested direct null output skips the optional-pointer read");
        check(std::none_of(f.m.events.begin(),f.m.events.end(),[](const Event& e){return e.write&&e.address==0;}),"nested direct null output skips the optional output store");
        check(f.flags.read(All)==0,"nested direct null output has literal flags from 0x20 plus 0x100");
        if(trace){const std::array<U,3> branch{0x41B892B3,0x41B892B5,0x41B892BC};
            check(std::search(property_tests::observed.begin(),property_tests::observed.end(),branch.begin(),branch.end())!=property_tests::observed.end(),"nested direct null output follows actual B3 B5 BC edge");
            check(std::none_of(property_tests::observed.begin(),property_tests::observed.end(),[](U va){return va==0x41B892B7||va==0x41B892BA;}),"nested direct null output does not reach B7 or BA");
        }else check(property_tests::observed.empty(),"public child executes without supplementary trace callbacks");
        std::ofstream edge("property-null-nested-edge.txt",trace?std::ios::app:std::ios::trunc);
        edge<<"entry="<<(trace?"renamed-trace":"public-child")<<" arg3=0 result=0x120 flags=0 optional3004through3007=unavailable\nrows";
        for(U va:property_tests::observed)edge<<" 0x"<<std::hex<<va;edge<<"\naccesses";
        for(const auto& event:f.m.events)edge<<' '<<(event.write?'W':'R')<<"0x"<<std::hex<<event.address;edge<<'\n';
        check(edge.good(),"nested direct null output edge evidence is written");
    }
    {Case f(false,trace);setup(f,1);f.m.put(0x2014,0x4010);f.m.put(0x4000,0x98);f.m.put(0x4008,0x99);f.m.put(0x400C,0x6000);f.run();f.normal(0x140);}
    {Case f(false,trace);f.args();f.m.put(0x2010,0x4000);f.m.put(0x2014,0x4008);f.m.put(0x200C,0);f.m.put(0x4000,0x99);f.m.put(0x4004,0x6000);f.m.put(0x602C,3);f.run();f.normal(3);check(true,"leaf priority needs no missing nested vector header");}
    {Case f(false,trace);setup(f,0);f.m.put(0x2010,0xFFFFFFF8);f.m.put(0x2014,0);f.m.put(0xFFFFFFF8,1);f.run();f.normal(0);}
    {Case f(false,trace);setup(f,0);f.m.put(0x2014,0x400C);f.m.put(0x4000,1);f.m.put(0x4008,1);rejected([&]{f.run();},"unaligned vector end is not normalized into a count");check(f.m.events.back().address==0x4010,"failure is reached third key read");}
}
void outputs_and_frames(bool trace){
    {Case f(false,trace);setup(f,1);f.m.put(f.s+12,0x4004);f.run();f.normal(0x140);check(f.m.get(0x4004)==0x6000,"exact pointer-cell output alias is idempotent");check(std::count_if(f.m.events.begin(),f.m.events.end(),[](const Event& e){return !e.write&&e.address==0x4004;})==2,"two actual leaf-pointer reads remain");}
    {Case f(false,trace);setup(f,1);f.m.put(f.s+12,0x4005);f.m.put(0x60002C,0x70);f.run();f.normal(0x170);check(f.m.get(0x4004)==0x600000,"unaligned partial overlap genuinely changes reloaded pointer");}
    {Case f(false,trace);setup(f,1);f.m.put(f.s+12,0x200C);f.run();f.normal(0x6040);}
    {Case f(false,trace);setup(f,2);f.m.put(f.s+12,f.s+4);f.run();f.normal(0x520);check(f.m.get(f.s+4)==0x6000,"direct match reloads current physical parent argument");}
    {Case f(false,trace);setup(f,3);f.m.put(f.s+12,f.s+4);f.m.put(0x600C,0x500);f.run();f.normal(0x533);check(f.m.get(f.s+4)==0x6000,"recursive nonzero path reloads current parent argument");}
    const std::array<R,4> saved{R::Ebp,R::Ebx,R::Edi,R::Esi};
    for(U j=0;j<4;++j){Case f(false,trace);setup(f,1);f.m.put(f.s+12,f.s-4*(j+1));f.run();f.normal(0x140);check(f.cpu.reg(saved[j]).read()==0x6000,"POP consumes aliased physical saved GP word");}
    {Case f(false,trace);setup(f,1);f.m.put(f.s+12,f.s);rejected([&]{f.run();},"actual changed RET cell rejects ordinary continuation");check(f.m.get(f.s)==0x6000&&f.result()==0x140&&f.cpu.reg(R::Esp).read()==f.s,"failed RET retains output/result and physical POP prefix");}
    {Case f(true,trace);setup(f,1);f.m.put(0x200C,0xFFFFFFFF);f.m.put(0x602C,1);f.m.put(0x1004,0x2058);f.record(0x202C);f.m.put(0x202C,7);f.leaf(0x202C,0x4010,0x6100,0x55);f.run();f.normal(0x55);std::vector<U> outputs;for(const auto& e:f.m.events)if(e.write&&e.address==0x7000)outputs.push_back(U(e.value[0])|(U(e.value[1])<<8)|(U(e.value[2])<<16)|(U(e.value[3])<<24));check(outputs==std::vector<U>{0x6000,0x6100},"wrap-to-zero preserves first output and continues literal outer search");}
    {Case f(false,trace);setup(f,2);f.m.put(0x200C,0xFFFFFFE0);f.run();f.normal(0);check(f.flags.read(All)==0x45,"literal carry/zero/parity/AF after wrapping offset ADD");}
    {Case f(false,trace);setup(f,1);f.m.put(0x200C,0x7FFFFFFF);f.m.put(0x602C,1);f.run();f.normal(0x80000000);check(f.flags.read(All)==0x894,"literal signed overflow/sign/parity/AF after offset ADD");}
    {Case f(false,trace);setup(f,1);f.run();auto it=std::find_if(f.m.events.begin(),f.m.events.end(),[&](const Event& e){return !e.write&&e.address==0x4004;});check(it!=f.m.events.end(),"leaf read exists");const auto second=std::find_if(it+1,f.m.events.end(),[&](const Event& e){return !e.write&&e.address==0x4004;});check(second!=f.m.events.end(),"second read exists independently");Case fail(false,trace);setup(fail,1);fail.m.fail=static_cast<std::size_t>(second-f.m.events.begin());fail.m.cut=3;rejected([&]{fail.run();},"second actual pointer read can fail after completed optional store");check(fail.m.get(0x7000)==0x6000,"second-read failure preserves output prefix");}
}
void failures(bool trace){
    for(bool outer:{false,true})for(U mode=0;mode<5;++mode){
        Case good(outer,trace);setup(good,mode);good.run();const auto events=good.m.events;
        for(std::size_t at=0;at<events.size();++at)for(U cut=0;cut<4;++cut){
            Case f(outer,trace);setup(f,mode);std::map<U,std::uint8_t> expected;
            for(std::size_t j=0;j<at;++j)if(events[j].write)for(U k=0;k<4;++k)expected[events[j].address+k]=events[j].value[k];
            for(U k=0;k<4;++k)if(!expected.contains(events[at].address+k))expected[events[at].address+k]=f.m.raw(events[at].address+k);
            if(events[at].write)for(U k=0;k<cut;++k)expected[events[at].address+k]=events[at].value[k];
            f.m.fail=at;f.m.cut=cut;f.m.fail_write=events[at].write;
            rejected([&]{f.run();},"every reached DWORD read/store rejects each short/partial prefix");
            check(f.m.events.size()==at+1&&f.cpu.reg(R::Esp).read()==events[at].esp,"failure stops at exact access with pre-access physical ESP");
            for(const auto& [address,value]:expected)check(f.m.raw(address)==value,"completed write bytes remain exact without rollback");
            check(f.inputs.queries==0&&f.fpin.queries==0,"failure cannot invent opaque/FP/FS0 input");
        }
    }
    {Case f(true,trace);setup(f,1);auto forged=f.call;++forged.phase.ordinal;rejected([&]{lookup_property_41b89800_with_abi_ordinary(forged,f.cpu,f.flags);},"forged issued boundary rejects before saves");check(f.m.events.empty(),"forged entry writes no prefix");}
    {Case f(false,trace);setup(f,1);f.cpu.define_register(R::Esp,f.s+4);rejected([&]{f.run();},"mismatching actual entryESP rejects before mutation");check(f.m.events.empty(),"wrong entryESP writes no prefix");}
    {Case f(false,trace);setup(f,1);f.cpu.fail_opaque_call(f.call);rejected([&]{f.run();},"poisoned invocation cannot enter source");}
    for(R reg:{R::Ebp,R::Ebx,R::Edi,R::Esi}){
        Memory m;Inputs in;CandidateNativeAbiState cpu(m,{0x8000,0x10000,"missing saved GP case"},in,71);CandidateNativeConditionState flags(71);m.cpu=&cpu;cpu.define_register(R::Esp,0xF000);
        for(R r:{R::Ebp,R::Ebx,R::Edi,R::Esi})if(r!=reg)cpu.define_register(r,0x1234);
        const auto call=cpu.begin_call(0x41401234,5);m.events.clear();rejected([&]{lookup_property_child_41b89240_with_abi_ordinary(call,cpu,flags);},"source PUSH genuinely requires every incoming saved register");
    }
}
void depth(bool trace){
    for(bool narrow:{false,true}){Case f(false,trace,narrow?0xEF80u:0x8000u);f.args(0x2000,0x99,0);constexpr U n=40;
        for(U i=0;i<n;++i){const U r=0x2000+i*0x2C;f.record(r,1);f.m.put(r+8,1);if(i+1<n){f.m.put(r+0x1C,r+0x2C);f.m.put(r+0x20,r+0x58);}else f.leaf(r,0x4000,0x6000,1);}
        if(narrow){rejected([&]{f.run();},"deep recursion fails only at reached checked stack boundary");check(f.cpu.reg(R::Esp).read()>=0xEF80&&f.m.events.size()>15,"deep stack failure preserves physical prefix");}
        else{f.run();f.normal(41);const auto next=f.cpu.begin_call(0x41401240,5);check(next.phase.ordinal==41,"forty owned recursive frames have actual issued identities");}
    }
}
}
int main(){try{
    for(bool trace:{false,true}){values_and_laziness(trace);outputs_and_frames(trace);failures(trace);depth(trace);}
    const std::set<U> expected{
        0x41B89800,0x41B89801,0x41B89802,0x41B89803,0x41B89804,0x41B89806,0x41B89809,0x41B8980B,0x41B8980D,0x41B8980F,0x41B89813,0x41B89817,0x41B89820,0x41B89823,0x41B89825,0x41B89827,0x41B89829,0x41B8982B,0x41B8982F,0x41B89830,0x41B89831,0x41B89836,0x41B89839,0x41B8983B,0x41B8983D,0x41B8983F,0x41B89841,0x41B89842,0x41B89843,0x41B89844,0x41B89845,
        0x41B89240,0x41B89241,0x41B89242,0x41B89243,0x41B89244,0x41B89248,0x41B8924C,0x41B89250,0x41B89253,0x41B89256,0x41B89258,0x41B8925A,0x41B89260,0x41B89262,0x41B89264,0x41B89267,0x41B89269,0x41B8926B,0x41B8926E,0x41B89271,0x41B89273,0x41B89275,0x41B89280,0x41B89283,0x41B89285,0x41B89286,0x41B89287,0x41B89288,0x41B8928D,0x41B89290,0x41B89292,0x41B89294,0x41B89297,0x41B89299,0x41B8929B,0x41B8929D,0x41B8929F,0x41B892A1,0x41B892A3,0x41B892A6,0x41B892A8,0x41B892AB,0x41B892AE,0x41B892B1,0x41B892B3,0x41B892B5,0x41B892B7,0x41B892BA,0x41B892BC,0x41B892BF,0x41B892C3,0x41B892C6,0x41B892C8,0x41B892CC,0x41B892CF,0x41B892D1,0x41B892D3,0x41B892D4,0x41B892D5,0x41B892D6,0x41B892D7};
    check(property_tests::reached==expected,"supplementary trace covers exactly all92 selected rows");std::ofstream coverage("property-lookup-coverage.txt");for(U va:property_tests::reached)coverage<<std::hex<<va<<'\n';
    std::cout<<"property native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"property native after "<<checks<<": "<<e.what()<<'\n';return 1;}}
