#include "fc/candidate_feedback_vector_native.hpp"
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

namespace vector_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored feedback vector input failure"):std::runtime_error(why) {}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U out=0;for(U n=0;n<4;++n)out|=U(b[n])<<(8*n);return out;}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::uint8_t> cells;std::vector<std::uint8_t> scratch;std::map<U,U> reads,writes;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;std::function<void(U)> after_write;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure{};}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];if(before_read)before_read(a,n);if(missing==a)throw Failure{};scratch.clear();for(U i=0;i<n;++i){if(!cells.contains(a+i))throw Failure("unbound byte "+std::to_string(a+i));scratch.push_back(cells.at(a+i));}return {scratch.data(),short_at==a?n-1:n};}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};cells[a+n]=b[n];}if(after_write)after_write(a);}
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
    void allocate_41da7b7c(const Entry&,const View&)override;
    void copy_4200c9a0(const Entry&,const View&)override;
    void release_41da7be5(const Entry&,const View&)override;
    void length_failure_412a24c0(const Entry&,const View&)override;
    void invalid_header_42028cef(const Entry&,const View&)override;
};
void traced(bool,const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidatePointerInsertNativeComponents&);
struct Case {
    static constexpr U descriptor=0x10000,source=0x20000,original=0x30000;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Effects effects;fc::CandidatePointerInsertNativeComponents components;
    fc::CandidateNativeCallBoundary parent;U q,allocation=0x50003,allocations{},copies{},releases{},last_phase{};
    bool trace,append,terminal_returns{},throw_release{};std::vector<U> sites;
    std::vector<std::array<U,3>> copy_args;std::vector<std::array<U,2>> release_args;
    std::function<void(const Entry&,Phase&)> on_return;
    Case(bool t,bool a,U top=0x6000,bool saved=true):fpin(inputs),cpu(m,{0x1000,0x10000,"authored complete feedback vector native stack"},inputs,39),fp(fpin,39),flags(39),effects(*this),components{effects},q(top),trace(t),append(a){
        for(U n=0;n<8;++n)if(saved||!(n==U(R::Ebp)||n==U(R::Ebx)||n==U(R::Edi)||n==U(R::Esi)))cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,descriptor);parent=cpu.begin_call(0x413353F0,5);
        m.put(q,source);m.put(source,0xAABBCCDD);m.put(descriptor,original);m.put(descriptor+4,original+8);m.put(descriptor+8,original+12);m.put(original,0x11223344);m.put(original+4,0x55667788);m.put(original+8,0xDEADBEEF);
        for(U p=q-0x100;p<q-4;++p)if(!m.cells.contains(p))m.cells[p]=0xA5;
        flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void run(){if(trace)traced(append,parent,cpu,fp,flags,components);else if(append)fc::append_candidate_entry_pointer_with_abi_ordinary(parent,cpu,fp,flags,components);else fc::destroy_candidate_entry_pointer_vector_with_abi_ordinary(parent,cpu,fp,flags,components);}
};
U argument(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void put(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::complete(const Entry& e,const View&,std::optional<U> eax){
    const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"exact algorithm has actual physical CALL continuation");
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4;if(eax)p.gp[U(R::Eax)]=*eax;
    p.fp=0xD0000000u|U(call.phase.ordinal);p.fs=0xF0000000u|U(call.phase.ordinal);
    if(c.on_return)c.on_return(e,p);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));
}
void Effects::allocate_41da7b7c(const Entry& e,const View& v){
    check(e.native().call.instruction==0x412F0FD2&&argument(e,0)==12,"real nested growth requests three physical pointer slots");++c.allocations;c.sites.push_back(e.native().call.instruction);
    const std::vector<std::uint8_t> fresh(12,0xCC);e.native().storage.write_bytes(c.allocation,fresh);complete(e,v,c.allocation);
}
void Effects::copy_4200c9a0(const Entry& e,const View& v){
    const U to=argument(e,0),from=argument(e,1),count=argument(e,2);c.copy_args.push_back({to,from,count});++c.copies;c.sites.push_back(e.native().call.instruction);
    check(count<=8,"authored real nested prefix copy extent");if(count){const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> capture(b.begin(),b.end());e.native().storage.write_bytes(to,capture);}complete(e,v,to);
}
void Effects::release_41da7be5(const Entry& e,const View& v){
    ++c.releases;c.release_args.push_back({argument(e,0),argument(e,1)});c.sites.push_back(e.native().call.instruction);
    if(c.throw_release){put(e,Case::source+4,0x76543210);throw Failure{};}complete(e,v,0x87654321);
}
void Effects::length_failure_412a24c0(const Entry&,const View&){throw Failure("unexpected length failure");}
void Effects::invalid_header_42028cef(const Entry& e,const View& v){
    c.sites.push_back(e.native().call.instruction);if(!c.terminal_returns)throw Failure{};complete(e,v);
}
} // namespace vector_fixture

#define FC_FEEDBACK_VECTOR_NATIVE_TRACE(va,cpu,fp,flags) (::vector_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define append_candidate_entry_pointer_with_abi_ordinary feedback_vector_test_append_trace
#define destroy_candidate_entry_pointer_vector_with_abi_ordinary feedback_vector_test_destroy_trace
#include "../src/candidate_feedback_vector_native.cpp"
#undef destroy_candidate_entry_pointer_vector_with_abi_ordinary
#undef append_candidate_entry_pointer_with_abi_ordinary
#undef FC_FEEDBACK_VECTOR_NATIVE_TRACE
namespace vector_fixture {
void traced(bool append,const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidatePointerInsertNativeComponents& parts){
    if(append)fc::feedback_vector_test_append_trace(call,cpu,fp,flags,parts);else fc::feedback_vector_test_destroy_trace(call,cpu,fp,flags,parts);
}
void append_fast(bool trace){
    for(U residue=0;residue<8;++residue){Case c(trace,true,0x6000+residue,false);c.run();check(c.cpu.reg(R::Esp).read()==c.q+4&&c.cpu.reg(R::Eax).read()==Case::original+8,"fast append RET4 and EAX keep actual old end");check(c.m.peek(Case::original+8)==0xAABBCCDD&&c.m.peek(Case::descriptor+4)==Case::original+12,"fast append stores source DWORD then advances end");check(c.flags.read(0x8D5)==4,"fast final ADD has literal arithmetic flags");check(c.allocations==0&&c.copies==0&&c.releases==0&&c.fpin.reads==0&&c.inputs.entry_fs_reads==0,"fast source does not acquire unused saved registers, FP or FS0");}
    {Case c(trace,true);c.m.put(Case::descriptor+4,Case::descriptor+4);c.m.put(Case::source,0x88888888);c.run();check(c.m.peek(Case::descriptor+4)==0x8888888C&&c.cpu.reg(R::Eax).read()==Case::descriptor+4,"aliased store is followed by a fresh memory ADD read");check(c.flags.read(0x8D5)==0x80,"aliased final ADD uses overwritten cell flags");}
    {Case c(trace,true);c.m.put(Case::descriptor+4,0xFFFFFFFC);c.m.put(Case::descriptor+8,0xFFFFFFF8);c.run();check(c.m.peek(Case::descriptor+4)==0&&c.m.peek(0xFFFFFFFC)==0xAABBCCDD&&c.flags.read(0x8D5)==0x55,"fast ADD wraps32 bits with literal carry/parity/auxiliary/zero flags");}
    {Case c(trace,true);c.m.put(c.q,c.q);c.run();check(c.m.peek(Case::original+8)==c.q,"physical source-word pointer may alias its formal slot");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace,true);c.m.failed=Case::original+8;c.m.prefix=prefix;rejected([&]{c.run();},"partial output store fails before end ADD");const auto old=bytes(0xDEADBEEF),next=bytes(0xAABBCCDD);for(U n=0;n<4;++n)check(c.m.cells[Case::original+8+n]==(n<prefix?next[n]:old[n]),"fast output retains completed byte prefix");check(c.m.peek(Case::descriptor+4)==Case::original+8,"failed output store never advances end");}
    {Case c(trace,true);c.m.after_write=[&](U a){if(a==Case::original+8)c.m.short_at=Case::descriptor+4;};rejected([&]{c.run();},"short second end read fails after completed output store");check(c.m.peek(Case::original+8)==0xAABBCCDD&&c.m.peek(Case::descriptor+4)==Case::original+8,"fresh end read failure retains output and old end");}
    {Case c(trace,true);c.m.put(Case::descriptor+4,c.q-4);c.m.put(Case::descriptor+8,c.q+8);rejected([&]{c.run();},"aliased return overwrite fails real checked RET");check(c.m.peek(c.q-4)==0xAABBCCDD&&c.m.peek(Case::descriptor+4)==c.q,"return mismatch retains completed store and ADD");}
    for(U address:{Case::source,Case::descriptor+8}){Case c(trace,true);c.m.short_at=address;rejected([&]{c.run();},"short reached fast DWORD is not zero filled");}
}
void append_real_growth(bool trace){
    for(bool redirect:{false,true}){Case c(trace,true);c.m.put(Case::descriptor+8,Case::original+8);
        if(redirect)c.on_return=[&](const Entry& e,Phase&){if(e.native().call.instruction==0x412F0FD2){put(e,c.q-8,Case::source+4);put(e,Case::source+4,0x76543210);}};
        c.run();check(c.allocations==1&&c.copies==1&&c.releases==1&&c.sites==std::vector<U>({0x412F0FD2,0x412F102C,0x412F105E}),"full append enters real117 growth at its exact actual algorithms");
        check(c.m.peek(Case::descriptor)==c.allocation&&c.m.peek(Case::descriptor+4)==c.allocation+12&&c.m.peek(Case::descriptor+8)==c.allocation+12,"real growth publishes three-element descriptor");
        check(c.m.peek(c.allocation)==0x11223344&&c.m.peek(c.allocation+4)==0x55667788&&c.m.peek(c.allocation+8)==(redirect?0x76543210u:0xAABBCCDDu),"real source insertion preserves prefix and live source word");
        check(c.cpu.reg(R::Eax).read()==c.allocation+8&&c.cpu.reg(R::Esp).read()==c.q+4,"real insertion RET8 followed by append RET4 returns inserted pointer");
        check(c.m.peek(c.q-16)==0x4133525E&&c.m.peek(c.q-12)==Case::original+8,"full branch has actual CALL and pushed end physical words");
        check(c.copy_args==std::vector<std::array<U,3>>{{c.allocation,Case::original,8}}&&c.release_args==std::vector<std::array<U,2>>{{Case::original,8}},"real nested copy and release use physical arguments");
    }
    {Case c(trace,true);c.m.put(Case::descriptor+8,Case::original+8);c.m.put(c.q,c.q-12);c.run();check(c.m.peek(c.allocation+8)==Case::original+8,"pushed old end replaces aliased source before real child reads it");}
    {Case c(trace,true);c.m.put(Case::descriptor+8,Case::original+8);c.throw_release=true;rejected([&]{c.run();},"nested real release failure propagates through append");check(c.m.peek(Case::source+4)==0x76543210&&c.m.peek(Case::descriptor)==Case::original,"nested release retains effects before descriptor publication");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"nested opaque failure poisons shared CPU");}
}
void destroy_policy(bool trace){
    {Case c(trace,false);c.m.put(Case::descriptor,0);c.m.missing=Case::descriptor+8;c.run();check(c.m.peek(Case::descriptor+4)==Case::original+8&&c.m.peek(Case::descriptor+8)==Case::original+12,"null begin preserves dirty end and capacity without reading capacity");check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Eax).read()==0x66666666,"null source physically restores ESI, plainRET and untouched EAX");check(c.flags.read(0x8C5)==0x44&&c.releases==0&&c.fpin.reads==0,"null TEST flags are literal and acquire no opaque FP state");rejected([&]{(void)c.flags.read(0x10);},"logical AF remains undefined");}
    for(U count:{0u,1u,0xFFFu,0x1000u,0xFFFFFFF0u})for(U slack:{0u,0x1Fu}){Case c(trace,false);c.m.put(Case::descriptor+8,Case::original+count);if(count>=0x1000)c.m.put(Case::original-4,Case::original-4-slack);c.run();const U base=count>=0x1000?Case::original-4-slack:Case::original;const U size=count>=0x1000?count+0x23:count;check(c.release_args==std::vector<std::array<U,2>>{{base,size}},"destruction unsigned threshold/header slack/wrapped size exact physical release arguments");check(c.m.peek(Case::descriptor)==0&&c.m.peek(Case::descriptor+4)==0&&c.m.peek(Case::descriptor+8)==0,"destruction publishes three zero cells after actual release");check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Eax).read()==0x87654321,"destruction preserves actual release EAX then physicalPOP/plainRET");}
    {Case c(trace,false);c.on_return=[&](const Entry&,Phase& p){p.gp[U(R::Eax)].reset();};c.run();check(c.m.peek(Case::descriptor)==0,"unused unavailable release EAX stays lazy through destruction");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"actual unavailable returned EAX remains missing for caller");}
    {Case c(trace,false);c.on_return=[&](const Entry&,Phase& p){p.gp[U(R::Esi)]=Case::descriptor+0x100;};c.run();check(c.m.peek(Case::descriptor)==Case::original&&c.m.peek(Case::descriptor+0x100)==0&&c.m.peek(Case::descriptor+0x108)==0,"zero stores follow current release-returned ESI");}
    {Case c(trace,false);c.on_return=[&](const Entry& e,Phase& p){put(e,0x8000,0xBAADF00D);put(e,0x8004,c.parent.return_eip);p.gp[U(R::Esp)]=0x7FF8;};c.run();check(c.cpu.reg(R::Esp).read()==0x8008&&c.cpu.reg(R::Esi).read()==0xBAADF00D,"actual returned ESP owns caller ADD, savedPOP and plainRET");}
    {Case c(trace,false);c.run();const auto b=c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);check(word({b.bytes.data(),4})==(0xD0000000u|c.last_phase)&&c.cpu.exception_chain_head()==(0xF0000000u|c.last_phase),"destructor exposes actual release FP/FS0 phase without eager snapshots");}
}
void destroy_failures(bool trace){
    for(bool returns:{false,true}){Case c(trace,false);c.m.put(Case::descriptor+8,Case::original+0x1000);c.m.put(Case::original-4,Case::original-0x24);c.terminal_returns=returns;rejected([&]{c.run();},"header slack32 reaches exact terminal and authored returned INT3 frontier");check(c.sites==std::vector<U>{0x412A2607}&&c.releases==0&&c.m.peek(Case::descriptor)==Case::original,"invalid header calls no release and clears no cells");if(!returns){rejected([&]{(void)c.cpu.reg(R::Esp).read();},"terminal exception poisons shared CPU");rejected([&]{(void)c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);},"terminal exception poisons shared FP");}}
    for(U field=0;field<3;++field)for(U prefix=0;prefix<4;++prefix){Case c(trace,false);c.m.failed=Case::descriptor+field*4;c.m.prefix=prefix;rejected([&]{c.run();},"partial descriptor clear retains earlier stores and current byte prefix");const std::array<U,3> old{Case::original,Case::original+8,Case::original+12};for(U f=0;f<3;++f){const auto b=bytes(old[f]);for(U n=0;n<4;++n)check(c.m.cells[Case::descriptor+f*4+n]==((f<field||(f==field&&n<prefix))?0:b[n]),"clear exact completed byte prefix with untouched suffix");}check(c.releases==1,"clear failure occurs after actual release");}
    {Case c(trace,false);c.throw_release=true;rejected([&]{c.run();},"release exception retains effects before clear");check(c.m.peek(Case::source+4)==0x76543210&&c.m.peek(Case::descriptor)==Case::original,"release exception has no synthesized zero publication");rejected([&]{(void)c.flags.read(1);},"release failure poisons shared conditions");}
    {Case c(trace,false);c.on_return=[&](const Entry&,Phase& p){p.gp[U(R::Esi)]=c.q-8;};rejected([&]{c.run();},"zeroed saved-word and continuation aliases reach actual RET mismatch");check(c.m.peek(c.q-8)==0&&c.m.peek(c.q-4)==0&&c.m.peek(c.q)==0&&c.cpu.reg(R::Esi).read()==0,"clear aliases are visible to physicalPOP and return check");}
    for(U a:{Case::descriptor,Case::descriptor+8,Case::original-4}){Case c(trace,false);if(a==Case::original-4){c.m.put(Case::descriptor+8,Case::original+0x1000);c.m.put(Case::original-4,Case::original-4);}c.m.short_at=a;rejected([&]{c.run();},"destruction short reached DWORD fails before release");check(c.releases==0,"short policy read cannot call release");}
    {Case c(trace,false,0x6000,false);rejected([&]{c.run();},"missing saved ESI fails at physical firstPUSH");check(c.m.writes.empty(),"missing ESI causes no fabricated save or descriptor effects");}
    {Case c(trace,false);c.run();rejected([&]{c.run();},"closed source boundary cannot be reused");}
}
}
int main(){using namespace vector_fixture;try{for(bool trace:{false,true}){append_fast(trace);append_real_growth(trace);destroy_policy(trace);destroy_failures(trace);}check(coverage.size()==39,"all39 append/destruction source rows reached including authored terminal-return frontier");std::ofstream out("feedback-vector-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"feedback vector native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"feedback vector after "<<checks<<": "<<e.what()<<'\n';return 1;}}
