#include "fc/candidate_pointer_insert_native.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace pointer_insert_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored pointer insertion input failure"):std::runtime_error(why) {}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U out=0;for(U n=0;n<4;++n)out|=U(b[n])<<(8*n);return out;}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;std::map<U,U> reads,writes;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure{};}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];if(before_read)before_read(a,n);if(missing==a)throw Failure{};scratch.clear();for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound byte "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}return {scratch.data(),short_at==a?n-1:n};}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);for(U n=0;n<4;++n)cells[a+n]=b[n];}
    U peek(U a){std::array<std::uint8_t,4>b{};for(U n=0;n<4;++n){if(!cells.contains(a+n))throw Failure{};b[n]=cells.at(a+n);}return word(b);}
};
struct Phase{std::array<std::optional<U>,8> gp;std::map<U,std::uint8_t> stack;U fp{},fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::uint8_t> scratch;U entry_fs_reads{};
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal)||!phases.at(p.ordinal).gp[U(r)])throw Failure{};return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(!phases.contains(p.ordinal))throw Failure{};const auto& cells=phases.at(p.ordinal).stack;scratch.clear();for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure{};scratch.push_back(cells.at(a+i));}return scratch;}
    U exception_chain_head_at_entry()override{++entry_fs_reads;throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    Inputs& inputs;explicit FpInputs(Inputs& i):inputs(i){}std::array<std::uint8_t,4> scratch{};U reads{};
    std::span<const std::uint8_t> value(U v,fc::CandidateNativeFpFieldKey k,U o,U n){++reads;if(k!=fc::CandidateNativeFpFieldKey{fc::CandidateNativeFpField::XmmRegister,0}||o||n!=4)throw Failure{};scratch=bytes(v);return scratch;}
    std::span<const std::uint8_t> bytes_at_entry(fc::CandidateNativeFpFieldKey k,U o,U n)override{return value(0x12345678,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,fc::CandidateNativeFpFieldKey k,U o,U n)override{if(!inputs.phases.contains(p.ordinal))throw Failure{};return value(inputs.phases.at(p.ordinal).fp,k,o,n);}
};
struct Case;
struct Effects final:fc::CandidatePointerInsertNativeEffects {
    Case& c;explicit Effects(Case& owner):c(owner){}
    void complete(const Entry&,const View&,std::optional<U> eax={});
    void allocate_41da7b7c(const Entry&,const View&)override;void copy_4200c9a0(const Entry&,const View&)override;void release_41da7be5(const Entry&,const View&)override;
    void length_failure_412a24c0(const Entry&,const View&)override;void invalid_header_42028cef(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidatePointerInsertNativeComponents&);
struct Case {
    static constexpr U descriptor=0x10000,source=0x20000,original=0x30000;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Effects effects;fc::CandidatePointerInsertNativeComponents components;fc::CandidateNativeCallBoundary parent;
    U q,frame,allocation=0x50003,expected_capacity=4,allocations{},copies{},releases{},throw_site{},last_phase{};
    bool trace,terminal_returns{};std::vector<U> sites;std::vector<std::array<U,3>> copy_args;std::vector<std::array<U,2>> release_args;
    std::function<void(const Entry&,Phase&)> on_return;std::function<void(U,const Entry&)> algorithm;
    Case(bool t,U top=0x6000,bool saved=true):fpin(inputs),cpu(m,{0x1000,0x10000,"authored full pointer-insertion native stack"},inputs,117),fp(fpin,117),flags(117),effects(*this),components{effects},q(top),frame(top-0x20),trace(t){
        for(U n=0;n<8;++n)if(saved||!(n==U(R::Ebp)||n==U(R::Ebx)||n==U(R::Edi)||n==U(R::Esi)))cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,descriptor);parent=cpu.begin_call(0x414C3D4D,5);
        m.put(q,original+8);m.put(q+4,source);m.put(source,0xAABBCCDD);m.put(descriptor,original);m.put(descriptor+4,original+8);m.put(descriptor+8,original+12);m.put(original,0x11223344);m.put(original+4,0x55667788);
        for(U a=frame-0x40;a<q-4;++a)if(!m.cells.contains(a))m.cells[a]=0xA5;flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::insert_candidate_entry_pointer_with_abi_ordinary(parent,cpu,fp,flags,components);}
    U buffer()const{return expected_capacity>=0x400?(allocation+0x23)&0xFFFFFFE0u:allocation;}
    void normal(U index=2){const U data=buffer();check(cpu.reg(R::Esp).read()==q+8,"source RET8 consumes both physical insertion formals");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"insertion restores four physical saved GP words");check(cpu.reg(R::Eax).read()==data+index*4,"return is source-owned inserted pointer from current stack");check(m.peek(descriptor)==data&&m.peek(descriptor+4)==data+12&&m.peek(descriptor+8)==data+expected_capacity*4,"source publishes actual begin/end/capacity cells in order");check(inputs.entry_fs_reads==0&&fpin.reads==0,"source consumes neither unused initial FS0 nor numerical FP fields");}
};
U argument(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void put(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::complete(const Entry& e,const View&,std::optional<U> eax){
    const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"each exact dependency owns its physical native CALL continuation");
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;if(eax)p.gp[U(R::Eax)]=*eax;p.fp=0xD0000000u|U(call.phase.ordinal);p.fs=0xF0000000u|U(call.phase.ordinal);
    if(c.on_return)c.on_return(e,p);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));
}
void Effects::allocate_41da7b7c(const Entry& e,const View& v){
    const U size=argument(e,0);check(size==(c.expected_capacity>=0x400?c.expected_capacity*4+0x23:c.expected_capacity*4),"native allocator byte count retains exact capacity/alignment grouping");++c.allocations;c.sites.push_back(e.native().call.instruction);
    const std::vector<std::uint8_t> fresh(size,0xCC);e.native().storage.write_bytes(c.allocation,fresh);if(c.algorithm)c.algorithm(0,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v,c.allocation);
}
void Effects::copy_4200c9a0(const Entry& e,const View& v){
    const U to=argument(e,0),from=argument(e,1),count=argument(e,2);c.copy_args.push_back({to,from,count});++c.copies;c.sites.push_back(e.native().call.instruction);
    if(count>0x10000)throw Failure{};std::vector<std::uint8_t> captured;if(count){const auto b=e.native().storage.read_bytes(from,count);captured.assign(b.begin(),b.end());e.native().storage.write_bytes(to,captured);}
    if(c.algorithm)c.algorithm(1,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v,to);
}
void Effects::release_41da7be5(const Entry& e,const View& v){++c.releases;c.release_args.push_back({argument(e,0),argument(e,1)});c.sites.push_back(e.native().call.instruction);if(c.algorithm)c.algorithm(2,e);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,v);}
void Effects::length_failure_412a24c0(const Entry& e,const View& v){c.sites.push_back(e.native().call.instruction);if(!c.terminal_returns)throw Failure{};complete(e,v);}
void Effects::invalid_header_42028cef(const Entry& e,const View& v){c.sites.push_back(e.native().call.instruction);if(!c.terminal_returns)throw Failure{};complete(e,v);}
} // namespace pointer_insert_fixture

#define FC_POINTER_INSERT_NATIVE_TRACE(va,cpu,fp,flags) (::pointer_insert_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define insert_candidate_entry_pointer_with_abi_ordinary pointer_insert_test_trace
#include "../src/candidate_pointer_insert_native.cpp"
#undef insert_candidate_entry_pointer_with_abi_ordinary
#undef FC_POINTER_INSERT_NATIVE_TRACE
namespace pointer_insert_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidatePointerInsertNativeComponents& components){fc::pointer_insert_test_trace(call,cpu,fp,flags,components);}
void normal_and_alignment(bool trace){
    for(U index:{0u,1u,2u}){Case c(trace);c.m.put(c.q,Case::original+index*4);c.run();c.normal(index);const std::vector<U> expected=index==0?std::vector<U>{0xAABBCCDD,0x11223344,0x55667788}:index==1?std::vector<U>{0x11223344,0xAABBCCDD,0x55667788}:std::vector<U>{0x11223344,0x55667788,0xAABBCCDD};for(U n=0;n<3;++n)check(c.m.peek(c.buffer()+n*4)==expected[n],"actual prefix/suffix copies preserve source insertion order");check(c.allocations==1&&c.copies==(index==2?1u:2u)&&c.releases==1,"actual end/middle paths call exact allocator/copy/release occurrences");}
    for(U old_capacity:{0u,1u,2u,3u,4u,0x2AAu,0x2ABu,0x400u}){Case c(trace);c.m.put(Case::descriptor+8,Case::original+old_capacity*4);c.expected_capacity=std::max(3u,old_capacity+old_capacity/2);if(old_capacity>=0x400)c.m.put(Case::original-4,Case::original-0x10);c.run();c.normal();if(c.expected_capacity>=0x400)check(c.m.peek(c.buffer()-4)==c.allocation&&(c.buffer()&31u)==0,"aligned new allocation owns its actual raw-base header");}
    {Case c(trace);c.m.put(Case::descriptor,0);c.m.put(Case::descriptor+4,0);c.m.put(Case::descriptor+8,0);c.m.put(c.q,0);c.expected_capacity=1;c.run();check(c.cpu.reg(R::Eax).read()==c.allocation&&c.m.peek(c.allocation)==0xAABBCCDD&&c.releases==0,"empty vector insertion skips old release and retains first source word");check(c.copy_args==std::vector<std::array<U,3>>{{c.allocation,0,0}},"actual zero-length prefix copy keeps null source argument");}
    for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();}
    {Case c(trace);c.run();const auto b=c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);check(word({b.bytes.data(),4})==(0xD0000000u|c.last_phase)&&c.cpu.exception_chain_head()==(0xF0000000u|c.last_phase),"last actual opaque algorithm updates shared FP/FS0 phase without source snapshots");}
}
void live_arguments_and_metadata(bool trace){
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&){if(e.native().call.instruction!=0x412F0FD2u)return;put(e,c.q,Case::original+4);put(e,c.q+4,Case::source+4);put(e,Case::source+4,0x76543210);};c.run();c.normal(1);check(c.m.peek(c.buffer()+4)==0x76543210,"allocator-returned current argument cells determine index and inserted word");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x412F105Eu)return;p.gp[U(R::Esi)]=Case::descriptor+0x100;};c.run();check(c.m.peek(Case::descriptor)==Case::original&&c.m.peek(Case::descriptor+0x100)==c.buffer(),"publication follows actual release-returned descriptor register");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x412F0FD2u)return;const U f=0x8000;put(e,f,Case::original);put(e,f+8,3);put(e,f+0xC,0x22222222);put(e,f+0x10,0x33333333);put(e,f+0x14,0x11111111);put(e,f+0x18,0x44444444);put(e,f+0x1C,c.parent.return_eip);put(e,f+0x20,Case::original+8);put(e,f+0x24,Case::source);p.gp[U(R::Esp)]=f-4;};c.run();check(c.cpu.reg(R::Esp).read()==0x8028&&c.cpu.reg(R::Ebp).read()==0x44444444,"current returned ESP owns relocated formals, locals, saves and real RET8");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x412F102Cu)p.gp[U(R::Eax)].reset();};c.run();c.normal();check(c.cpu.reg(R::Eax).read()==c.buffer()+8,"unused actual memcpy EAX result stays lazily unavailable until source overwrites it");}
    {Case c(trace);c.algorithm=[&](U kind,const Entry& e){if(kind==1)put(e,Case::descriptor+8,Case::original+8);};c.run();c.normal();check(c.release_args==std::vector<std::array<U,2>>{{Case::original,8}},"release size uses fresh descriptor capacity after actual copy mutation");}
}
void failures_and_terminals(bool trace){
    for(U site:{0x412F0FD2u,0x412F1010u,0x412F102Cu,0x412F105Eu}){Case c(trace);if(site==0x412F1010)c.m.put(c.q,Case::original+4);c.throw_site=site;rejected([&]{c.run();},"exact named algorithm exception stops at source CALL");check(c.sites.back()==site,"no later algorithm runs after throw");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"opaque failure poisons shared ABI");rejected([&]{(void)c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);},"opaque failure poisons shared FP");}
    for(U count:{0xFFFFFFFEu,0x3FFFFFFFu})for(bool returns:{false,true}){Case c(trace);if(count==0xFFFFFFFE){c.m.put(Case::descriptor+4,Case::original-8);c.m.put(Case::descriptor+8,Case::original);}else c.m.put(Case::descriptor+8,Case::original+count*4);c.terminal_returns=returns;rejected([&]{c.run();},"native capacity/overflow terminal frontier has no successful insertion");check(c.allocations==0&&c.sites.front()==0x412F1081,"source reaches actual length terminal before allocation");if(returns)check(c.sites==std::vector<U>({0x412F1081,0x412F1086}),"authored unexpected terminal return follows original invalid/INT3 frontier");}
    for(U slack:{0x1Fu,0x20u}){Case c(trace);c.m.put(Case::descriptor+8,Case::original+0x1000);c.expected_capacity=0x600;c.m.put(Case::original-4,Case::original-4-slack);if(slack==0x20){rejected([&]{c.run();},"invalid old allocation header reaches actual nonreturning terminal");check(c.sites.back()==0x412F1086&&c.releases==0,"header terminal precedes actual release/publication");}else{c.run();c.normal();check(c.release_args==std::vector<std::array<U,2>>{{Case::original-4-slack,0x1023}},"valid large allocation retains raw base and adjusted byte size");}}
    {Case c(trace);c.m.put(Case::descriptor+4,Case::original-4);c.m.put(Case::descriptor+8,Case::original);c.m.put(c.q,Case::original-4);c.expected_capacity=0;rejected([&]{c.run();},"wrapped negative prefix reaches explicitly unsupported authored copy extent");check(c.allocations==0&&c.m.peek(0xFFFFFFFCu)==0xAABBCCDDu&&c.copy_args.back()[2]==0xFFFFFFFCu,"wrapped zero desired count keeps actual null allocation, inserted address and outgoing copy bytes");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.allocation=0x55667788;c.m.put(Case::descriptor,0x11223344);c.m.put(Case::descriptor+4,0x1122334C);c.m.put(Case::descriptor+8,0x11223354);c.m.put(0x11223344,0x12345678);c.m.put(0x11223348,0x9ABCDEF0);c.m.put(c.q,0x1122334C);c.expected_capacity=6;c.m.failed=Case::descriptor;c.m.prefix=prefix;rejected([&]{c.run();},"partial first descriptor publication keeps actual completed prefix");const auto old=bytes(0x11223344),next=bytes(c.allocation);for(U n=0;n<4;++n)check(c.m.cells[Case::descriptor+n]==(n<prefix?next[n]:old[n]),"descriptor exact new-byte prefix and old suffix");check(c.m.peek(Case::descriptor+4)==0x1122334C&&c.releases==1,"publication failure follows release and precedes new end/capacity stores");}
    for(U a:{Case::descriptor,Case::source}){Case c(trace);c.m.short_at=a;rejected([&]{c.run();},"short reached native DWORD has no zero fill");}
    {Case c(trace,0x6000,false);rejected([&]{c.run();},"missing actual saved EBP fails at first PUSH");check(c.m.writes.empty(),"missing saved register has no fabricated save prefix");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed insertion boundary cannot be reused");}
}
} // namespace pointer_insert_fixture
int main(){using namespace pointer_insert_fixture;try{for(bool trace:{false,true}){normal_and_alignment(trace);live_arguments_and_metadata(trace);failures_and_terminals(trace);}check(coverage.size()==117,"all117 raw native graph rows reached including authored terminal-return frontier");std::ofstream out("pointer-insert-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"pointer insertion native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"pointer insertion after "<<checks<<": "<<e.what()<<'\n';return 1;}}
