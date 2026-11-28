#include "fc/target_feedback_compact_native.hpp"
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

namespace compact_native_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
std::size_t checks{};std::set<U> coverage;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure:std::runtime_error{Failure():std::runtime_error("authored compact native boundary failure") {}};
template<class F>void rejected(F&& action,const char* why){bool hit=false;try{action();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(8*n);return value;}
struct Memory final:fc::CandidateStorageEffects {
    struct Region{U address;std::vector<std::uint8_t> bytes;};
    std::vector<Region> regions{{0x1000u,std::vector<std::uint8_t>(0xF000u,0xA5u)},
        {0x100000u,std::vector<std::uint8_t>(0x100000u,0xA5u)},
        {0x424B1C98u,std::vector<std::uint8_t>(4u,0xA5u)}};
    std::map<U,U> reads,writes;std::optional<U> short_address,failed_address;U prefix{};
    std::function<void(U,U)> before_read;
    std::span<std::uint8_t> bind_bytes(U a,U n)override{for(auto& r:regions)if(W(a)>=r.address&&W(a)+n<=W(r.address)+r.bytes.size())return {r.bytes.data()+a-r.address,n};throw Failure{};}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];if(before_read)before_read(a,n);const auto b=bind_bytes(a,n);return short_address==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];auto out=bind_bytes(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed_address==a&&n==prefix)throw Failure{};out[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}
    void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::copy(b.begin(),b.end(),bind_bytes(a,4).begin());}
    U peek(U a){return word(bind_bytes(a,4));}
    void byte(U a,U value){bind_bytes(a,1)[0]=std::uint8_t(value);}
};
struct Phase{std::array<U,8> gp{};std::vector<std::uint8_t> stack;U fs{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(!phases.contains(p.ordinal)||a<0x1000u||W(a)+n>0x10000u)throw Failure{};return {phases.at(p.ordinal).stack.data()+a-0x1000u,n};}
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).gp[U(r)];}
    U exception_chain_head_at_entry()override{throw Failure{};}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{if(!phases.contains(p.ordinal))throw Failure{};return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    std::span<const std::uint8_t> bytes_at_entry(fc::CandidateNativeFpFieldKey,U,U)override{throw Failure{};}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,fc::CandidateNativeFpFieldKey,U,U)override{throw Failure{};}
};
struct Case;
struct Effects final:fc::TargetFeedbackCompactNativeEffects {
    Case& c;explicit Effects(Case& x):c(x){}
    void collect_414c3840(const Entry&,const View&)override;
    void release_41da7be5(const Entry&,const View&)override;
    void terminal_42028cef(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,
    fc::CandidateNativeConditionState&,Effects&);
struct Case {
    static constexpr U owner=0x120000u,context=0x130000u,begin=0x180000u,entry_fs=0x12345678u;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;
    fc::CandidateNativeConditionState flags;Effects effects;fc::CandidateNativeCallBoundary parent;
    U q=0x6000u,bp,vector_begin=begin,vector_end=begin,capacity=begin+0x80u,target=3;
    bool trace,fail_collect{},fail_release{},terminal_returns{};
    std::vector<std::array<U,2>> releases;std::vector<U> calls,entries;
    std::function<void(const Entry&,Phase&)> returned;
    explicit Case(bool t,U top=0x6000u):cpu(m,{0x1000u,0x10000u,"authored compact frame and returned-frame envelope"},inputs,770),
        fp(fpin,770),flags(770),effects(*this),q(top),bp(top-8),trace(t){
        for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));
        cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,context);cpu.define_exception_chain_head(entry_fs);
        parent=cpu.begin_call(0x413F88D3u,5);m.put(q,0xDEADBEEFu);m.put(q+4,target);m.put(0x424B1C98u,owner);
    }
    U entry(U state=2,U mode=0,U enabled=1,U filter=0,U selection=0){
        const U a=0x190000u+U(entries.size())*0x100u;entries.push_back(a);m.put(vector_end,a);vector_end+=4;
        m.put(a+0x14u,state);m.put(a+0x10u,mode);m.byte(a+0x1Cu,enabled);m.byte(a+0x1Bu,filter);m.put(a+0xCu,selection);
        m.byte(a+0x28u,0);m.put(a+0x3Cu,0x1A0000u);m.put(a+0x40u,0x1A0000u);return a;
    }
    void run(){if(trace)traced(parent,cpu,fp,flags,effects);else fc::read_target_feedback_compact_413fe770_with_abi_ordinary(parent,cpu,fp,flags,effects);}
    void normal(U result){check(cpu.reg(R::Eax).read()==result,"raw native result remains full EAX");check(cpu.reg(R::Esp).read()==q+8,"native RET8 consumes both physical formals");
        check(cpu.reg(R::Ebp).read()==0x44444444u&&cpu.reg(R::Ebx).read()==0x11111111u&&cpu.reg(R::Edi).read()==0x33333333u&&cpu.reg(R::Esi).read()==0x22222222u,"four actual saved GP words restored");
        check(cpu.exception_chain_head()==entry_fs,"native saved FS0 restored");check(m.reads[q]==0,"unused first formal never consumed");}
    Phase snapshot(const Entry& e,U argument_bytes){Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=e.native().call.entry_esp+4+argument_bytes;p.fs=0xABCD0000u+U(e.native().call.phase.ordinal);return p;}
    void publish(const Entry& e,Phase p){if(returned)returned(e,p);p.stack=m.regions.front().bytes;inputs.phases.emplace(e.native().call.phase.ordinal,std::move(p));}
};
void Effects::collect_414c3840(const Entry& e,const View&){
    const auto call=e.native().call;c.calls.push_back(call.instruction);
    check(call.instruction==0x413FE7D4u&&word(e.stack_bytes(call.entry_esp,4))==0x413FE7D9u,"exact issued collector CALL word");
    check(e.reg(R::Ecx).read()==Case::owner+(c.target<<6)+(c.target<<2),"actual SHL6 plus scaled-index4 owner slot");
    const U out=word(e.stack_bytes(call.entry_esp+4,4));
    check(out==c.bp-0x28u&&word(e.stack_bytes(call.entry_esp+8,4))==Case::context&&word(e.stack_bytes(call.entry_esp+12,4))==0,"physical collector descriptor/context/null arguments");
    for(U n=0;n<3;++n)check(word(e.stack_bytes(out+n*4,4))==0,"three actual output descriptor zero stores precede collector");
    const auto put=[&](U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);};
    put(out,c.vector_begin);put(out+4,c.vector_end);put(out+8,c.capacity);
    if(c.fail_collect){c.m.put(Case::context,0xFEED1234u);throw Failure{};}
    c.publish(e,c.snapshot(e,12));
}
void Effects::release_41da7be5(const Entry& e,const View&){
    const auto call=e.native().call;c.calls.push_back(call.instruction);
    check(call.instruction==0x413FE83Bu&&word(e.stack_bytes(call.entry_esp,4))==0x413FE840u,"exact issued release CALL word");
    c.releases.push_back({word(e.stack_bytes(call.entry_esp+4,4)),word(e.stack_bytes(call.entry_esp+8,4))});
    if(c.fail_release){c.m.put(Case::context,0xFEED5678u);throw Failure{};}
    c.publish(e,c.snapshot(e,0));
}
void Effects::terminal_42028cef(const Entry& e,const View&){c.calls.push_back(e.native().call.instruction);check(word(e.stack_bytes(e.native().call.entry_esp,4))==0x413FE946u,"terminal CALL has real continuation word");if(!c.terminal_returns)throw Failure{};}
}

#define FC_COMPACT_NATIVE_TRACE(va,cpu,fp,flags) (::compact_native_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define read_target_feedback_compact_413fe770_with_abi_ordinary compact_native_test_trace
#define read_target_feedback_compact_413fe770_with_abi_baseline_ordinary compact_native_baseline_test_trace
#include "../src/target_feedback_compact_native.cpp"
#undef read_target_feedback_compact_413fe770_with_abi_ordinary
#undef read_target_feedback_compact_413fe770_with_abi_baseline_ordinary
#undef FC_COMPACT_NATIVE_TRACE
namespace compact_native_fixture {
void traced(const fc::CandidateNativeCallBoundary& p,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,Effects& effects){fc::compact_native_test_trace(p,cpu,fp,flags,effects);}
void policies(bool trace){
    {Case c(trace);c.vector_begin=c.vector_end=c.capacity=0;c.run();c.normal(0);check(c.releases.empty(),"null empty vector skips allocation release");}
    {Case c(trace);c.run();c.normal(0);check(c.releases==std::vector<std::array<U,2>>{{Case::begin,0x80}},"nonnull empty vector releases capacity bytes");}
    for(U result:{0u,1u,0x80000000u,0xDEADBEEFu}){Case c(trace);c.entry(0);c.entry(2,0,0);const U a=c.entry();c.m.byte(a+0x28u,0x80);c.m.put(a+0x30u,result);c.run();c.normal(result);}
    for(U length:{0u,4u,8u,9u})for(U first:{0u,1u,2u}){Case c(trace);const U a=c.entry();c.m.put(a+0x40u,0x1A0000u+length);c.m.put(0x1A0000u,first);c.run();c.normal(U(length==8&&first==1));}
    {Case c(trace);c.entry(0,1,1);c.entry();c.run();c.normal(1);}
    {Case c(trace);c.entry(2,0,0);c.entry();c.run();c.normal(0);}
    {Case c(trace);const U a=c.entry();c.m.before_read=[&](U address,U){if(address==a+0x1Cu&&c.m.reads[address]>1)c.m.byte(address,0);};c.run();c.normal(0);check(c.m.reads[a+0x1Cu]>1,"second scan rereads live enabled flag after first selection");}
    {Case c(trace);c.entry(2,1);c.run();c.normal(1);}
    for(U count=0;count<5;++count){Case c(trace);for(U n=0;n<count;++n){c.entry(4+(n&1u),1);c.entry(4,0,0);}c.entry();c.entry();c.entry();c.run();c.normal(U(count<=2));}
    {Case c(trace);for(U n=0;n<4;++n)c.entry(4,1);c.run();c.normal(0);}
    for(U enabled:{0u,1u,0x80u})for(U state:{0u,2u,4u,5u,6u})for(U mode:{0u,1u,2u})for(U filter:{0u,1u})for(U selected:{0u,1u,2u,3u,0xFFFFFFFFu}){
        Case c(trace);c.entry();c.entry();c.entry(state,mode,enabled,filter,selected);const bool accepted=enabled&&(state&0xFFFFFFFEu)!=4&&mode!=1&&(!filter||selected-1<=1);c.run();c.normal(U(accepted));
    }
}
void boundaries(bool trace){
    for(U size:{0u,0xFFFu,0x1000u,0xFFFFFFFFu})for(U slack:{0u,0x1Fu}){Case c(trace);c.capacity=Case::begin+size;c.m.put(Case::begin-4,Case::begin-4-slack);c.run();c.normal(0);check(c.releases==std::vector<std::array<U,2>>{{size>=0x1000u?Case::begin-4-slack:Case::begin,size>=0x1000u?size+0x23u:size}},"literal large-allocation pointer and wrapped byte count");}
    for(bool returns:{false,true}){Case c(trace);c.capacity=Case::begin+0x1000u;c.m.put(Case::begin-4,Case::begin-0x24u);c.terminal_returns=returns;rejected([&]{c.run();},"terminal allocation guard does not return normally");check(c.releases.empty()&&c.calls.back()==0x413FE941u,"terminal happens after allocation metadata and before release");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"terminal failure poisons ABI state");}
    for(U residue=0;residue<16;++residue){Case c(trace,0x6000u+residue);c.run();c.normal(0);}
    {Case c(trace);c.target=0x80000001u;c.m.put(c.q+4,c.target);c.run();c.normal(0);}
    {Case c(trace);c.m.short_address=c.q;c.run();c.normal(0);}
    {Case c(trace);const U a=c.entry();c.m.byte(a+0x28u,1);c.m.put(a+0x30u,0xAABBCCDDu);c.returned=[&](const Entry& e,Phase&){if(e.native().call.instruction==0x413FE83Bu)c.m.put(c.bp-0x18u,0x12340000u);};c.run();check(c.cpu.exception_chain_head()==0x12340000u&&c.cpu.reg(R::Eax).read()==0xAABBCCDDu,"release-returned physical saved FS0 mutation remains live");}
    {Case c(trace);const U a=c.entry();c.m.byte(a+0x28u,1);c.m.put(a+0x30u,9);c.returned=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x413FE83Bu)p.gp[U(R::Esi)]=0xDEAD0001u;};c.run();check(c.cpu.reg(R::Eax).read()==0xDEAD0001u,"release-returned current ESI governs final raw result");}
}
void failures(bool trace){
    {Case c(trace);c.fail_collect=true;rejected([&]{c.run();},"collector failure stops with physical descriptor prefix");check(c.m.peek(c.bp-0x28u)==Case::begin&&c.releases.empty(),"collector output writes retained without guessed cleanup");rejected([&]{(void)c.cpu.exception_chain_head();},"collector exception poisons later ABI queries");}
    {Case c(trace);c.fail_release=true;rejected([&]{c.run();},"release primitive failure propagates");check(c.releases.size()==1&&c.m.peek(Case::context)==0xFEED5678u,"release partial effect and single invocation retained");}
    for(U address:{0x424B1C98u,Case::begin}){Case c(trace);c.entry();c.m.short_address=address;rejected([&]{c.run();},"short reached source reads fail");check(c.releases.empty(),"no invented exception cleanup after short source read");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed_address=c.bp-0x14u;c.m.prefix=prefix;rejected([&]{c.run();},"handler store retains physical byte failure prefix");const auto actual=c.m.bind_bytes(c.bp-0x14u,4);const auto expected=bytes(0x413F4D60u);for(U n=0;n<4;++n)check(actual[n]==(n<prefix?expected[n]:0xA5u),"exact handler publication prefix");check(c.calls.empty(),"handler failure precedes collector");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed issued parent cannot be reused");}
}
}
int main(){using namespace compact_native_fixture;try{for(bool t:{false,true}){policies(t);boundaries(t);failures(t);}std::ofstream out("compact-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';out.close();check(coverage.size()==149,"all149 reachable selected instructions reached; two alignmentNOPs are unreachable");std::cout<<"native compact: "<<checks<<" checks passed; "<<coverage.size()<<" reachable rows\n";return 0;}catch(const std::exception& e){std::cerr<<"native compact after "<<checks<<": "<<e.what()<<'\n';return 1;}}
