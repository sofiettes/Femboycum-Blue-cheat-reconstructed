#include "fc/candidate_feedback_gate_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace gate_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> reached;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{Failure():std::runtime_error("authored feedback-gate input failure") {}};
template<class Fn>void rejected(Fn action,const char* why){bool hit=false;try{action();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> value){if(value.size()!=4)throw Failure{};U out=0;for(U n=0;n<4;++n)out|=U(value[n])<<(n*8u);return out;}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::pair<U,U>> reads,writes;
    std::vector<std::uint8_t> scratch;std::optional<U> missing,short_at,failed_write;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure{};}
    std::span<const std::uint8_t> read_bytes(U address,U count)override{
        reads.emplace_back(address,count);if(before_read)before_read(address,count);if(missing==address)throw Failure{};
        scratch.clear();for(U n=0;n<count;++n){if(!cells.contains(address+n))throw Failure{};scratch.push_back(cells.at(address+n));}
        return {scratch.data(),short_at==address?count-1:count};
    }
    void write_bytes(U address,std::span<const std::uint8_t> value)override{
        writes.emplace_back(address,U(value.size()));for(U n=0;n<value.size();++n){if(failed_write==address&&n==prefix)throw Failure{};cells[address+n]=value[n];}
    }
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U address,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[address+n]=b[n];}
    void byte(U address,U value){cells[address]=std::uint8_t(value);}
    U peek(U address){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n)b[n]=cells.at(address+n);return word(b);}
};
struct Phase{std::array<std::optional<U>,8> gp;std::map<U,std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;U gp_reads{},stack_reads{},fs_reads{};
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{
        ++stack_reads;if(!phases.contains(p.ordinal))throw Failure{};scratch.clear();const auto& cells=phases.at(p.ordinal).stack;
        for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure{};scratch.push_back(cells.at(a+i));}return scratch;
    }
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{++gp_reads;if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
    U exception_chain_head_at_entry()override{++fs_reads;throw Failure{};}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{++fs_reads;if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    U reads{};
    std::span<const std::uint8_t> bytes_at_entry(fc::CandidateNativeFpFieldKey,U,U)override{++reads;throw Failure{};}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,fc::CandidateNativeFpFieldKey,U,U)override{++reads;throw Failure{};}
};
struct Data final:fc::CandidateEntryStateNativeData {
    std::vector<U> sites;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return 0x44000;}
};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::PointScalarArmorNativeEffects {
    Case& c;explicit Effects(Case& v):c(v){}
    void named(U,const Entry&);
    void thread_header_41da7c6a(const Entry& e,const View&)override{named(0,e);}
    void thread_footer_41da7ce4(const Entry& e,const View&)override{named(1,e);}
    void register_atexit_41da7e9b(const Entry& e,const View&)override{named(2,e);}
    void actor_virtual24_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
    void actor_virtual28_from_target(const Entry&,const View&,U,U)override{throw Failure{};}
    void diagnostic_formatter_41bc0660(const Entry&,const View&)override{throw Failure{};}
};
void traced(bool,const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,Data&,Effects&);
struct Case {
    static constexpr U profile=0x60000155,object=0x70000000,q=0x6000,fs=0x12349876;
    Memory m;Inputs input;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Data data;Effects effects;fc::CandidateNativeCallBoundary call;bool trace,tail;U bp=q-8,offset=0x120,throw_site{};bool skip_header{},table_repopulate=true;
    std::vector<U> calls;std::function<void(const Entry&,Phase&)> on_return;
    Case(bool t,bool direct_tail=false,bool saved=true):cpu(m,{0x1000,0x10000,"authored feedback-gate native stack"},input,88),fp(fpin,88),flags(88),effects(*this),trace(t),tail(direct_tail){
        for(U n=0;n<8;++n)if(saved||!(n==U(R::Ebp)||n==U(R::Ebx)||n==U(R::Edi)||n==U(R::Esi)))cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_exception_chain_head(fs);call=cpu.begin_call(0x413F8899,5);
        m.put(0x424F639C,profile);m.byte(profile+0x296D6,0);m.byte(profile+0x296D4,0);m.byte(profile+0x296D5,0);
        m.put(0x4223FE60,0x43000);m.put(0x43000,object);m.put(0x42502B50,0);m.put(0x42502B6C,offset);
        m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B1C50,0);m.byte(object+offset,0);m.byte(object,0);
        for(U a=call.entry_esp-0x100;a<call.entry_esp;++a)if(!m.cells.contains(a))m.byte(a,0xA5);
        seed();m.reads.clear();m.writes.clear();
    }
    void seed(){
        m.put(0x424F4B04,0x90000);m.put(0x424F4B08,0x9002C);m.put(0x424F4B0C,0x9002C);
        m.put(0x90000,0x89B4AE59);m.put(0x9000C,0);m.put(0x90010,0x91000);m.put(0x90014,0x91008);m.put(0x9001C,0x94000);m.put(0x90020,0x94000);
        m.put(0x91000,0x58FCC2A4);m.put(0x91004,0x95000);m.put(0x9502C,offset);
    }
    void cold(bool shared=false){m.put(0x42502B50,1);m.put(0x424B1C50,shared?1u:0u);}
    void run(){if(trace)traced(tail,call,cpu,fp,flags,data,effects);else if(tail)fc::candidate_feedback_property_gate_41b6cf80_with_abi_ordinary(call,cpu,fp,flags,data,effects,effects);else fc::candidate_feedback_gate_41b71c70_with_abi_ordinary(call,cpu,fp,flags,data,effects,effects);}
    void normal(){
        check(cpu.reg(R::Esp).read()==q,"plain RET consumes same issued gate boundary");
        check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"tail restores physical saved GP cells");
        check(cpu.exception_chain_head()==fs,"tail restores actual saved FS0");check(fpin.reads==0,"gate introduces no FP input acquisition");
    }
};
void Effects::named(U kind,const Entry& e){
    const auto call=e.native().call;const U argument=word(e.stack_bytes(call.entry_esp+4,4));
    check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"actual named CALL owns current physical continuation");
    const U expected=kind==2?0x412E8B30u:(call.instruction==0x41B6D090u||call.instruction==0x41B6D0D1u)?0x424B1C50u:0x42502B50u;
    check(argument==expected,"actual named primitive receives original physical argument");c.calls.push_back(call.instruction);
    if(kind==0)c.m.put(argument,c.skip_header?0u:0xFFFFFFFFu);
    if(kind==1){c.m.put(argument,0);if(argument==0x424B1C50u&&c.table_repopulate)c.seed();}
    if(call.instruction==c.throw_site){c.m.put(0x42502B6C,0x13579BDF);throw Failure{};}
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;p.fs=0xABCD0000u+U(call.phase.ordinal);
    if(c.on_return)c.on_return(e,p);p.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(p));
}
} // namespace gate_fixture

#define FC_FEEDBACK_GATE_SOURCE_TRACE(va,cpu,fp,flags) (::gate_fixture::reached.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define candidate_feedback_gate_41b71c70_with_abi_ordinary fixture_gate
#define candidate_feedback_property_gate_41b6cf80_with_abi_ordinary fixture_tail
#include "../src/candidate_feedback_gate_native.cpp"
#undef candidate_feedback_gate_41b71c70_with_abi_ordinary
#undef candidate_feedback_property_gate_41b6cf80_with_abi_ordinary
#undef FC_FEEDBACK_GATE_SOURCE_TRACE
namespace gate_fixture {
void traced(bool tail,const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,Data& data,Effects& effects){if(tail)fc::fixture_tail(call,cpu,fp,flags,data,effects,effects);else fc::fixture_gate(call,cpu,fp,flags,data,effects,effects);}
void fast_and_tail(bool trace){
    for(U selector:{0u,1u,2u,255u})for(U enabled:{1u,2u,0x80u,255u}){
        Case f(trace,false,false);f.m.byte(Case::profile+0x296D6,selector);const U offset=selector?0x296D5u:0x296D4u;f.m.byte(Case::profile+offset,enabled);f.run();
        check(f.cpu.reg(R::Eax).read()==(Case::profile&0xFFFFFF00u)+1,"fast AL-only result retains actual profile high24");
        check(f.cpu.reg(R::Ecx).read()==offset,"CMP/SBB selector chooses exact original byte");check(f.cpu.reg(R::Esp).read()==Case::q,"fast return owns no hidden tail frame");
        check(f.calls.empty()&&f.data.sites.empty()&&f.m.writes.empty()&&f.fpin.reads==0,"fast true skips all tail/FP/stack-save inputs");
    }
    for(bool tail:{false,true})for(U selected:{0u,1u,0x80u,255u}){
        Case f(trace,tail);f.m.byte(Case::object+f.offset,selected);f.run();f.normal();check(f.cpu.reg(R::Eax).read()==0x100u+(selected?1u:0u),"tail SETNE preserves property offset high24");
        check(f.m.peek(f.bp-0x1C)==f.bp-0x20&&f.m.peek(f.bp-0x14)==0x41B73B60,"tail owns literal saved ESP and handler words");
        check(f.calls.empty()&&f.data.sites==std::vector<U>{0x41B6CFC7},"warm tail calls no external algorithm and uses one actual TLS load");
    }
    for(bool root_null:{false,true}){Case f(trace);f.m.put(root_null?0x4223FE60u:0x43000u,0);f.run();f.normal();check(f.cpu.reg(R::Eax).read()==0&&f.data.sites.empty(),"either null object path full-XORs EAX and skips all TLS");}
}
void cold_and_aliases(bool trace){
    for(bool shared:{false,true})for(bool skip:{false,true}){
        Case f(trace);f.cold(shared);f.skip_header=skip;f.run();f.normal();check(f.cpu.reg(R::Eax).read()==0x100,"cold property cache has real source result and AL zero");
        if(shared&&!skip)check(f.calls==std::vector<U>({0x41B6D000,0x41B6D090,0x41B6D0C4,0x41B6D0D1,0x41B6D07B}),"all five named cold calls remain in native order");
    }
    for(U offset:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}){Case f(trace);f.offset=offset;f.seed();f.m.byte(Case::object+offset,1);f.cold();f.run();f.normal();check(f.m.peek(0x42502B6C)==offset,"cold guard admits full unsigned positive/negative endpoint bits");check(f.cpu.reg(R::Eax).read()==(offset&0xFFFFFF00u)+1,"SETNE preserves property high24 after direct source lookup");}
    for(U offset:{0x12001u,0xFFFFFEFFu}){Case f(trace);f.offset=offset;f.seed();f.cold();rejected([&]{f.run();},"property false guard rejected at ordinary frontier");check(f.m.peek(0x42502B6C)==0x120&&f.calls==std::vector<U>{0x41B6D000},"guard failure precedes cache publication and footer");}
    {Case f(trace);f.cold();f.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x41B6D07Bu)return;f.m.put(f.bp-0x20,Case::object+0x1000);f.m.byte(Case::object+0x1000+f.offset,1);f.m.put(f.bp-0x18,0xDEADBEEF);p.gp[U(R::Esi)]=0xAAAAAAAA;};f.run();check(f.cpu.reg(R::Eax).read()==0x101&&f.cpu.exception_chain_head()==0xDEADBEEF,"footer-returned current saved object and FS0 cells remain live");}
    {Case f(trace);f.cold();f.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x41B6D000u)return;const U b=0x8000;f.m.put(b-0x18,Case::fs);f.m.put(b-0x10,0);f.m.put(b-12,0x3333);f.m.put(b-8,0x2222);f.m.put(b-4,0x1111);f.m.put(b,0x4444);f.m.put(b+4,f.call.return_eip);p.gp[U(R::Ebp)]=b;p.gp[U(R::Esp)]=b-0x24;f.m.put(0x42502B50,0);};f.run();check(f.cpu.reg(R::Esp).read()==0x8008&&f.cpu.reg(R::Esi).read()==0x3333&&f.cpu.reg(R::Ebp).read()==0x4444,"current returned ESP/EBP govern real POP/RET addresses without frame fallback");}
}
void failures_and_flags(bool trace){
    for(U site:{0x41B6D000u,0x41B6D090u,0x41B6D0C4u,0x41B6D0D1u,0x41B6D07Bu}){Case f(trace);f.cold(true);f.throw_site=site;rejected([&]{f.run();},"each exact named failure preserves its source prefix");check(f.calls.back()==site&&f.m.peek(0x42502B6C)==0x13579BDF,"binding writes remain after named failure");rejected([&]{(void)f.cpu.reg(R::Esp).read();},"opaque failure poisons subsequent ABI");}
    for(U width=0;width<4;++width){Case f(trace);f.m.failed_write=f.bp-0x14;f.m.prefix=width;rejected([&]{f.run();},"handler partial write rejects before FS0 install");const auto expected=bytes(0x41B73B60);for(U n=0;n<4;++n)check(f.m.cells[f.bp-0x14+n]==(n<width?expected[n]:0xA5),"handler exact completed prefix and original suffix");check(f.cpu.exception_chain_head()==Case::fs,"failed handler store precedes source FS0 publication");}
    for(U address:{0x424F639Cu,Case::profile+0x296D6u,Case::profile+0x296D4u,0x4223FE60u,0x42518540u,Case::object+0x120u}){Case f(trace);f.m.missing=address;rejected([&]{f.run();},"each reached input failure has no zero fallback");}
    for(U selected:{1u,0x7Fu,0x80u,0xFFu}){Case f(trace);f.m.byte(Case::profile+0x296D4,selected);f.run();const U expected=(selected&0x80u?0x80u:0u)|(std::popcount(selected)%2==0?4u:0u);check(f.flags.read(0x8D5)==expected,"fast return retains literal eight-bit CMP flags after MOV AL");}
    {Case f(trace);auto forged=f.call;++forged.phase.ordinal;rejected([&]{fc::candidate_feedback_gate_41b71c70_with_abi_ordinary(forged,f.cpu,f.fp,f.flags,f.data,f.effects,f.effects);},"forged gate boundary rejected before source");check(f.m.reads.empty()&&f.m.writes.empty(),"forged boundary has no source prefix");}
    {Case f(trace);f.run();const auto count=f.m.writes.size();rejected([&]{f.run();},"closed gate boundary cannot be reused");check(f.m.writes.size()==count,"closed boundary has no second frame saves");}
}
} // namespace gate_fixture
int main(){using namespace gate_fixture;try{for(bool trace:{false,true}){fast_and_tail(trace);cold_and_aliases(trace);failures_and_flags(trace);}check(reached.size()==88,"all88 selected gate/tail instructions reached");std::ofstream out("feedback-gate-coverage.txt");for(U va:reached)out<<std::hex<<va<<'\n';std::cout<<"feedback gate native: "<<checks<<" checks passed; "<<reached.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"feedback gate after "<<checks<<": "<<e.what()<<'\n';return 1;}}
