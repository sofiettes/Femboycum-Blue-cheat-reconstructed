#include "fc/candidate_actor_resource_native.hpp"
#include "fc/candidate_entry_state.hpp"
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

namespace actor_resource_fixture {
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
struct Common final:fc::CandidateEntryCollectionEffects {
    U reads{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}
    U peb_object()override{++reads;return 0x20000;}U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Data final:fc::CandidateEntryStateNativeData{std::vector<U> sites;U tls_array_word_for_fs2c_load(U site)override{sites.push_back(site);return 0x44000;}};
struct Operands final:fc::WrapperInstructionOperands{std::vector<U> sites;bool missing{};U token=0x50000;U instruction_operand_word(U cell)override{sites.push_back(cell);if(cell!=0x41B6908C||missing)throw Failure{};return token;}};
struct Case;
struct Effects final:fc::CandidateResourceCrtNativeEffects,fc::CandidateActorResourceNativeEffects {
    Case& c;explicit Effects(Case& value):c(value){}
    void complete(const Entry&,std::optional<U>,U cleanup=0);
    void resource_virtual08_from_target(const Entry&,const View&,U,U)override;
    void register_atexit_41da7e9b(const Entry&,const View&)override;
    void thread_header_41da7c6a(const Entry&,const View&)override;
    void thread_footer_41da7ce4(const Entry&,const View&)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateActorResourceNativeComponents&);
struct Case {
    static constexpr U receiver=0x10000,peb=0x20000,resource=0x50000,table=0x51000,result=0x60000,fs=0x12349876;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Common common;Data data;Operands operands;Effects effects;fc::CandidateActorResourceNativeComponents components;fc::CandidateNativeCallBoundary parent;
    U q,bp,frame,offset=0x120,property=0x120,index=0x8123,expected_target=0x41234567,throw_site{},last_phase{};bool trace,skip_header{},repopulate=true;
    std::vector<U> calls,indices;std::function<void(const Entry&,Phase&)> on_return;
    Case(bool t,U top=0x6000,bool saved=true):fpin(inputs),cpu(m,{0x1000,0x10000,"authored actor-resource physical and redirected stack"},inputs,133),fp(fpin,133),flags(133),effects(*this),components{common,data,effects,effects,operands},q(top),bp(top-8),frame(top-0x30),trace(t){
        for(U n=0;n<8;++n)if(saved||n!=U(R::Ebp))cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Esp,q);cpu.define_register(R::Ecx,receiver);cpu.define_exception_chain_head(fs);parent=cpu.begin_call(0x413FDDAF,5);
        for(U a=frame-0x100;a<q-4;++a)m.cells[a]=0xA5;
        for(U n:{0xA8u,0xA4u,0xB8u,0xBCu,0x64u})m.put(peb+n,n==0xA8?0x20u:0u);
        m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B03B4,0);m.put(0x424B1C50,0);m.put(0x424B0028,offset);
        m.put(resource,table);m.put(table+8,0x41234567);m.put(receiver+offset,index);seed();flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void seed(fc::CandidateStorageEffects* checked=nullptr){const auto put=[&](U a,U value){if(checked){const auto b=bytes(value);checked->write_bytes(a,b);}else m.put(a,value);};
        put(0x424F4B04,0x90000);put(0x424F4B08,0x9002C);put(0x424F4B0C,0x9002C);put(0x90000,0xA6703EE9);put(0x9000C,0);put(0x90010,0x91000);put(0x90014,0x91008);put(0x9001C,0x94000);put(0x90020,0x94000);put(0x91000,0xE443550A);put(0x91004,0x95000);put(0x9502C,property);
    }
    void cold(bool shared=false){m.put(0x424B03B4,1);m.put(0x424B1C50,shared?1u:0u);}
    void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::query_candidate_actor_resource_with_abi_baseline_ordinary(parent,cpu,fp,flags,components);}
    void normal(){check(cpu.reg(R::Esp).read()==q,"resource source owns plainRET after exact virtualRET4");check(cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Esi).read()==0x22222222,"resource physically restores four saved registers");check(cpu.reg(R::Eax).read()==result&&cpu.exception_chain_head()==fs,"resource keeps actual current EAX and restores saved physical FS0");check(common.reads==1&&operands.sites==std::vector<U>{0x41B6908C}&&fpin.reads==0,"source uses exact pure PEB/operand acquisition and no numerical FP fields");}
};
U arg(const Entry& e){return word(e.stack_bytes(e.native().call.entry_esp+4,4));}
void put(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::complete(const Entry& e,std::optional<U> eax,U cleanup){const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"resource algorithm has physical actualCALL continuation");
    Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;if(eax)p.gp[U(R::Eax)]=*eax;p.fp=0xD0000000u+U(call.phase.ordinal);p.fs=0xF0000000u+U(call.phase.ordinal);
    if(c.on_return)c.on_return(e,p);p.stack=c.m.cells;c.last_phase=U(call.phase.ordinal);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));
}
void Effects::resource_virtual08_from_target(const Entry& e,const View&,U table,U target){check(e.native().call.instruction==0x41B690E9&&e.native().call.return_eip==0x41B690EB,"resource retains original two-byte register-indirect CALL size");check(e.reg(R::Ecx).read()==c.operands.token&&table==c.m.peek(c.operands.token)&&target==c.expected_target,"actual loaded virtual receiver/table/target preserved across outgoing stores");c.calls.push_back(e.native().call.instruction);c.indices.push_back(arg(e));if(c.throw_site==e.native().call.instruction){put(e,0x424B0028,0x76543210);throw Failure{};}complete(e,Case::result,4);}
void Effects::thread_header_41da7c6a(const Entry& e,const View&){const U address=arg(e);check(address==(e.native().call.instruction==0x41B69102?0x424B03B4u:0x424B1C50u),"resource cold header receives exact actual guard word");c.calls.push_back(e.native().call.instruction);put(e,address,c.skip_header?0:0xFFFFFFFF);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,{});}
void Effects::thread_footer_41da7ce4(const Entry& e,const View&){const U address=arg(e);check(address==(e.native().call.instruction==0x41B69194?0x424B03B4u:0x424B1C50u),"resource cold footer receives exact actual guard word");c.calls.push_back(e.native().call.instruction);put(e,address,0);if(address==0x424B1C50&&c.repopulate)c.seed(&e.native().storage);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,{});}
void Effects::register_atexit_41da7e9b(const Entry& e,const View&){check(arg(e)==0x412E8B30,"resource actualatexit receives shared table destructor address");c.calls.push_back(e.native().call.instruction);if(c.throw_site==e.native().call.instruction)throw Failure{};complete(e,{});}
}
#define FC_ACTOR_RESOURCE_NATIVE_TRACE(va,cpu,fp,flags) (::actor_resource_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define query_candidate_actor_resource_with_abi_baseline_ordinary actor_resource_native_test_trace
#include "../src/candidate_actor_resource_native.cpp"
#undef query_candidate_actor_resource_with_abi_baseline_ordinary
#undef FC_ACTOR_RESOURCE_NATIVE_TRACE
namespace actor_resource_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateActorResourceNativeComponents& c){fc::actor_resource_native_test_trace(call,cpu,fp,flags,c);}
void warm_and_cold(bool trace){
    constexpr std::array<U,8> final_flags{0,4,4,0,0x14,0x10,0x10,0x14};
    for(U residue=0;residue<8;++residue){Case c(trace,0x6000+residue);c.run();c.normal();check(c.flags.read(0x8D5)==final_flags[residue],"resource final ADD ESP retains literal six flags per stack residue");}
    for(U index:{0u,1u,0x7FFFu,0x8000u,0xFFFFu}){Case c(trace);c.m.put(Case::receiver+c.offset,index);c.run();c.normal();check(c.indices==std::vector<U>{(index&0x8000u)?index|0xFFFF0000u:index},"source sign extends actual live WORD into physical virtual argument");check(c.calls==std::vector<U>{0x41B690E9}&&c.data.sites==std::vector<U>{0x41B690BF},"warm route has one exact TLS load and one actual virtual call");}
    for(bool shared:{false,true})for(bool skip:{false,true}){Case c(trace);c.cold(shared);c.skip_header=skip;c.run();c.normal();check(c.indices==std::vector<U>{0xFFFF8123},"cold direct property route retains captured original raw receiver offset");if(shared&&!skip)check(c.calls==std::vector<U>({0x41B69102,0x41B691AC,0x41B691E4,0x41B691F1,0x41B69194,0x41B690E9}),"resource all six exact cold native algorithm calls retain original order");}
    for(U property:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}){Case c(trace);c.property=property;c.seed();c.m.put(Case::receiver+property,c.index);c.cold();c.run();c.normal();check(c.m.peek(0x424B0028)==property,"cold direct property lookup preserves unsigned wrap guard endpoints");}
    {Case c(trace);c.run();const auto b=c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);check(word({b.bytes.data(),4})==0xD0000000u+c.last_phase,"actual virtual algorithm owns shared FP returnphase without body snapshots");}
    for(const auto& pair:std::array<std::array<U,2>,3>{{{0xFFFFFFFE,0xFFFFFFFF},{0x80000000,0x7FFFFFFF},{0x7FFFFFFF,0x80000000}}}){Case c(trace);c.skip_header=true;c.m.put(0x424B03B4,pair[0]);c.m.put(0x45008,pair[1]);c.run();c.normal();const bool cold=pair[0]==0x7FFFFFFF;check((c.calls.size()==2)==cold,"source signed TLS epoch branch retains OF/SF relation across unsigned endpoints");}
}
void current_metadata(bool trace){
    {Case c(trace);const U table=c.frame-0x10;c.m.put(c.operands.token,table);c.expected_target=0xA5A5A5A5;c.run();c.normal();check(c.m.peek(table+8)==0x41B690EB,"original explicit virtual target survives its later aliased CALL return-word store");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x41B690E9)return;const U b=0x8000;put(e,b-0x18,0xDEADBEEF);put(e,b-0xC,0x22222222);put(e,b-8,0x33333333);put(e,b-4,0x11111111);put(e,b,0x44444444);put(e,b+4,c.parent.return_eip);p.gp[U(R::Ebp)]=b;p.gp[U(R::Esp)]=b-0x28;};c.run();check(c.cpu.reg(R::Esp).read()==0x8008&&c.cpu.exception_chain_head()==0xDEADBEEF&&c.cpu.reg(R::Esi).read()==0x22222222,"actual returned EBP/ESP select current FS0 cell and physicalPOPs/plainRET");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x41B690E9)p.gp[U(R::Eax)].reset();};c.run();check(c.cpu.reg(R::Esp).read()==c.q,"unconsumed unavailable actual virtual EAX does not prevent helper return");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"returned actual virtual EAX remains unavailable to caller");}
    {Case c(trace);c.cold();c.on_return=[&](const Entry& e,Phase&){if(e.native().call.instruction==0x41B69194){put(e,c.bp-0x28,Case::receiver+4);put(e,Case::receiver+4+c.property,0xFFFF);}};c.run();c.normal();check(c.indices==std::vector<U>{0xFFFFFFFF},"current cold saved ESI cell determines later fresh signed WORD read");}
}
void failures(bool trace){
    {Case c(trace);c.m.put(Case::peb+0xA8,0);rejected([&]{c.run();},"retained PEB checksum branch rejects after native frame/FS0 prefix");check(c.operands.sites.empty()&&c.calls.empty()&&c.cpu.exception_chain_head()==c.bp-0x18,"checksum rejection precedes runtimeoperand and preserves source installed FS0");}
    {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"surviving runtimeoperand requires actual binding");check(c.calls.empty()&&c.data.sites.empty(),"missing operand precedes all actual TLS/call work");}
    for(U property:{0x12001u,0xFFFFFEFFu}){Case c(trace);c.property=property;c.seed();c.cold();rejected([&]{c.run();},"cold property opaque guard has no invented alternative");check(c.calls==std::vector<U>{0x41B69102}&&c.m.peek(0x424B0028)==c.offset,"property guard rejection precedes offset publication/footer/virtual call");}
    for(U site:{0x41B69102u,0x41B691ACu,0x41B691E4u,0x41B691F1u,0x41B69194u,0x41B690E9u}){Case c(trace);c.cold(true);c.throw_site=site;rejected([&]{c.run();},"resource actual named callback failure retains reached prefix");check(c.calls.back()==site,"resource no later callback after exact failure");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"resource opaque failure poisons CPU");rejected([&]{(void)c.fp.read_field({fc::CandidateNativeFpField::XmmRegister,0},0,4);},"resource opaque failure poisons FP");rejected([&]{(void)c.flags.read(1);},"resource opaque failure poisons conditions");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.bp-0x14;c.m.prefix=prefix;rejected([&]{c.run();},"resource partialhandler write retains exact prefix before FS0 install");const auto b=bytes(0x41B72900);for(U n=0;n<4;++n)check(c.m.cells[c.bp-0x14+n]==(n<prefix?b[n]:0xA5),"handler actual byte prefix retains original suffix");check(c.cpu.exception_chain_head()==Case::fs,"handler failure precedes FS0 installation");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.cold();c.property=0x40;c.seed();c.m.put(0x424B0028,0x11223344);c.m.failed=0x424B0028;c.m.prefix=prefix;rejected([&]{c.run();},"cold resource property publication retains completed DWORD prefix");const auto old=bytes(0x11223344),next=bytes(0x40);for(U n=0;n<4;++n)check(c.m.cells[0x424B0028+n]==(n<prefix?next[n]:old[n]),"property publication precise new-byte prefix and old suffix");check(c.calls==std::vector<U>{0x41B69102},"publication failure follows direct property but precedes footer and virtual");}
    for(U address:{0x42518540u,Case::receiver+0x120u,Case::table+8u}){Case c(trace);c.m.short_at=address;rejected([&]{c.run();},"resource reached short integer input never padded");check(c.calls.empty(),"short current operand precedes virtual call");}
    {Case c(trace,0x6000,false);rejected([&]{c.run();},"missing saved EBP rejects at first physical PUSH");check(c.m.writes.empty(),"missing EBP fabricates no save prefix");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed actor-resource source boundary cannot be reused");}
}
}
int main(){using namespace actor_resource_fixture;try{for(bool trace:{false,true}){warm_and_cold(trace);current_metadata(trace);failures(trace);}check(coverage.size()==133,"all133 selected resource rows including44 cold instructions reached");std::ofstream out("actor-resource-native-coverage.txt");for(U a:coverage)out<<std::hex<<a<<'\n';std::cout<<"actor resource native: "<<checks<<" checks passed; "<<coverage.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"actor resource after "<<checks<<": "<<e.what()<<'\n';return 1;}}
