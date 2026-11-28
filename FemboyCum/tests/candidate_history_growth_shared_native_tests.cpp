#include "fc/candidate_history_growth_shared_native.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>
namespace growth_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using F=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
std::size_t checks{};std::set<U> rows;
struct Failure:std::runtime_error{explicit Failure(const char* s="authored growth failure"):std::runtime_error(s){}};
void check(bool b,const char* why){++checks;if(!b)throw Failure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U x){return{std::uint8_t(x),std::uint8_t(x>>8),std::uint8_t(x>>16),std::uint8_t(x>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure("short fixture DWORD");return U(b[0])|(U(b[1])<<8)|(U(b[2])<<16)|(U(b[3])<<24);}
struct Memory:fc::CandidateStorageEffects {
 std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::optional<U> failed,short_at,missing;U prefix{};
 void map(U a,U n,std::uint8_t x=0){if(!regions.emplace(a,std::vector<std::uint8_t>(n,x)).second)throw Failure("duplicate map");}
 std::span<std::uint8_t> raw(U a,U n){auto i=regions.upper_bound(a);if(i==regions.begin())throw Failure("unmapped bytes");--i;if(W(a)+n>W(i->first)+i->second.size())throw Failure("short region");return std::span(i->second).subspan(a-i->first,n);}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("legacy binding forbidden");}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];if(missing&&W(a)<=*missing&&*missing<W(a)+n)throw Failure("missing reached byte");const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
 void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure("partial source write");dst[n]=b[n];}}
 U allocate_41da7b7c(U)override{throw Failure("typed allocator forbidden");}void copy_4200c9a0(U,U,U)override{throw Failure("typed copy forbidden");}void dispose_41da7be5(U,U)override{throw Failure("typed free forbidden");}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure("typed aligned free forbidden");}
 void put(U a,U x){const auto b=bytes(x);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs:fc::CandidateNativeAbiInputs {
 std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;
 U register_after_call(fc::CandidateNativeCallPhase p,R r)override{auto& v=phases.at(p.ordinal);reads.push_back({v.site,U(r)});if(!v.gp[U(r)])throw Failure("missing current returned GP");return *v.gp[U(r)];}
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000)throw Failure("stack envelope");return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
 U exception_chain_head_at_entry()override{throw Failure("unused entry FS0");}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
struct FpInputs:fc::CandidateNativeFpInputs {
 std::array<std::uint8_t,16> scratch{};std::map<W,U> phases;U reads{};
 std::span<const std::uint8_t> bytes_at_entry(Key,U,U)override{++reads;throw Failure("growth acquired unused incoming FP");}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{++reads;if(k.field!=F::XmmRegister||o+n>16)throw Failure("unexpected returned FP read");const U x=0xD0000000u+phases.at(p.ordinal);for(U j=0;j<16;++j)scratch[j]=std::uint8_t(x>>((j%4)*8));return{scratch.data()+o,n};}
};
U arithmetic_flags(U a,U b,bool addition){const U v=addition?a+b:a-b;const bool of=addition?((~(a^b)&(a^v)&0x80000000u)!=0):(((a^b)&(a^v)&0x80000000u)!=0);U parity=0;for(U x=v&255;x;x>>=1)parity^=x&1;return (addition?(W(a)+b>0xFFFFFFFFu?1u:0u):(a<b?1u:0u))|(of?0x800u:0u)|(v==0?0x40u:0u)|((v&0x80000000u)?0x80u:0u)|((a^b^v)&0x10u)|(parity?0u:4u);}
struct Case;
struct Effects:fc::CandidateHistoryGrowthSharedNativeEffects {
 Case& c;explicit Effects(Case& c):c(c){};void start(const Entry&);void finish(const Entry&,std::optional<U> = {});
 void allocate_41da7b7c(const Entry&,const View&)override;void fill_4200cf20(const Entry&,const View&)override;void copy_4200c9a0(const Entry&,const View&)override;void dispose_41da7be5(const Entry&,const View&)override;
 void terminal(const Entry&,U);void terminal_runtime_412a24c0(const Entry& e,const View&)override{terminal(e,0x4134E4F6);}void terminal_runtime_412a3500(const Entry& e,const View&)override{terminal(e,0x4134E4FB);}void terminal_runtime_42028cef(const Entry& e,const View&)override{terminal(e,0x4134E500);}
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistoryGrowthSharedNativeComponents&);
struct Case {
 static constexpr U descriptor=0x20000,old_region=0x30000,new_region=0x50000;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Effects effects;fc::CandidateHistoryGrowthSharedNativeComponents components;
 fc::CandidateNativeCallBoundary parent;U q,frame,old,old_count,old_capacity,desired,new_raw=0x50003,throw_site{},terminal_site{},last_phase{},allocate_bytes{},fill_to{},fill_count{},copy_to{},copy_from{},copy_count{},free_pointer{},free_bytes{};bool trace,terminal_returns{};std::vector<U> calls;
 std::function<void(const Entry&,Phase&)> on_return;std::function<void(const Entry&)> on_allocate,on_fill,on_copy,on_dispose;
 Case(bool trace,U count=2,U capacity=4,U requested=5,U q=0x6000,bool bind_eax=true):cpu(m,{0x1000,0x10000,"authored growth stack and redirected caller frame"},inputs,811),fp(fpin,811),flags(811),effects(*this),components{effects},q(q),frame(q-32),old(capacity?(capacity>=74?0x30020u:0x30040u):0),old_count(count),old_capacity(capacity),desired(requested),trace(trace){
  m.map(0x1000,0xF000,0xA5);m.map(descriptor,0x100);m.map(old_region,0x18000,0xC7);m.map(new_region,0x18000,0xD3);
  for(U n=0;n<8;++n)if(bind_eax||R(n)!=R::Eax)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,descriptor);cpu.define_register(R::Esp,q-8);cpu.define_exception_chain_head(0x81234567);m.put(q-8,desired);m.put(q-4,0xBAADF00D);parent=cpu.begin_call(0x413432AC,5);m.put(descriptor,old);m.put(descriptor+4,old+count*56);m.put(descriptor+8,old+capacity*56);if(capacity>=74)m.put(old-4,old_region+3);for(U n=0;n<count*56&&n<0x10000;++n)m.raw(old+n,1)[0]=std::uint8_t(n*13+7);flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::grow_candidate_history_4134e3e0_with_abi_ordinary(parent,cpu,fp,flags,components);}
 U allocation(U capacity)const{return capacity?capacity>=74?(new_raw+35)&~31u:new_raw:0;}
 void normal(U capacity,U count,U expected_frame=0){const U local=expected_frame?expected_frame:frame,dst=allocation(capacity);check(cpu.reg(R::Esp).read()==local+32,"growth owns current physical POPs and RET8");check(cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Ebp).read()==0x44444444,"growth restores four actual saved GP words");check(m.peek(descriptor)==dst&&m.peek(descriptor+4)==dst+count*56&&m.peek(descriptor+8)==dst+capacity*56,"literal descriptor publication uses independent expected count/capacity");check(cpu.reg(R::Eax).read()==dst+capacity*56&&flags.read(0x8D5)==arithmetic_flags(local,4,true),"growth exposes current capacity-end EAX and final ADDESP flags");check(fpin.reads==0,"integer source does not acquire FP fields");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void put(const Entry& e,U a,U x){const auto b=bytes(x);e.native().storage.write_bytes(a,b);}
void Effects::start(const Entry& e){const auto b=e.native().call;c.calls.push_back(b.instruction);check(b.return_eip==b.instruction+5&&word(e.stack_bytes(b.entry_esp,4))==b.return_eip,"exact five-byte CALL writes its physical return before native effect");check(e.reg(R::Esp).read()==b.entry_esp,"primitive incoming ESP snapshot names its own CALL");if(c.throw_site==b.instruction){put(e,Case::descriptor+0x40,0x76543210);throw Failure("actual primitive throw");}}
void Effects::finish(const Entry& e,std::optional<U> eax){const auto b=e.native().call;Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=b.entry_esp+4;p.gp[U(R::Eax)]=eax?*eax:0xE0000000u+U(b.phase.ordinal);p.fs=0xF0000000u+U(b.phase.ordinal);p.site=b.instruction;if(c.on_return)c.on_return(e,p);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(b.phase.ordinal,std::move(p));c.last_phase=U(b.phase.ordinal);c.fpin.phases.emplace(b.phase.ordinal,c.last_phase);}
void Effects::allocate_41da7b7c(const Entry& e,const View&){start(e);c.allocate_bytes=arg(e,0);check(c.allocate_bytes<0x18000,"authored allocator extent stays in independently mapped region");if(c.on_allocate)c.on_allocate(e);finish(e,c.new_raw);}
void Effects::fill_4200cf20(const Entry& e,const View&){start(e);c.fill_to=arg(e,0);const U value=arg(e,1);c.fill_count=arg(e,2);check(value==0&&c.fill_count<0x18000,"real fill consumes literal zero and physical extent");const std::vector<std::uint8_t> zero(c.fill_count,0);if(c.fill_count)e.native().storage.write_bytes(c.fill_to,zero);if(c.on_fill)c.on_fill(e);finish(e,c.fill_to);}
void Effects::copy_4200c9a0(const Entry& e,const View&){start(e);c.copy_to=arg(e,0);c.copy_from=arg(e,1);c.copy_count=arg(e,2);check(c.copy_count<0x18000,"real copy consumes bounded authored physical extent");if(c.copy_count){const auto b=e.native().storage.read_bytes(c.copy_from,c.copy_count);const std::vector<std::uint8_t> copy(b.begin(),b.end());e.native().storage.write_bytes(c.copy_to,copy);}if(c.on_copy)c.on_copy(e);finish(e,c.copy_to);}
void Effects::dispose_41da7be5(const Entry& e,const View&){start(e);c.free_pointer=arg(e,0);c.free_bytes=arg(e,1);if(c.on_dispose)c.on_dispose(e);finish(e);}
void Effects::terminal(const Entry& e,U site){start(e);check(e.native().call.instruction==site,"three terminal effects retain distinct real source CALLs");c.terminal_site=site;put(e,Case::descriptor+0x44,0xDEAD0000u|(site&0xFFFF));if(c.terminal_returns){finish(e);return;}throw Failure("actual nonreturning runtime");}
}
#define FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::growth_fixture::rows.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define grow_candidate_history_4134e3e0_with_abi_ordinary growth_shared_traced
#include "../src/candidate_history_growth_shared_native.cpp"
#undef grow_candidate_history_4134e3e0_with_abi_ordinary
#undef FC_HISTORY_GROWTH_SHARED_NATIVE_TRACE
namespace growth_fixture {
void traced(const fc::CandidateNativeCallBoundary& b,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& s,fc::CandidateHistoryGrowthSharedNativeComponents& x){fc::growth_shared_traced(b,c,f,s,x);}
void paths(bool trace){
 for(U residue=0;residue<16;++residue){Case c(trace,2,4,5,0x6000+residue);c.run();c.normal(6,5);check(c.calls==std::vector<U>({0x4134E463,0x4134E492,0x4134E4A4,0x4134E4D2})&&c.allocate_bytes==336&&c.fill_to==c.new_raw+112&&c.fill_count==168&&c.copy_from==c.old&&c.copy_count==112&&c.free_pointer==c.old&&c.free_bytes==224,"small growth uses independent literal allocation/fill/copy/free triples");for(U n=0;n<280;++n)check(c.m.raw(c.new_raw+n,1)[0]==(n<112?std::uint8_t(n*13+7):0),"real primitive bytes preserve old records and zero exactly the new records");check(c.m.peek(c.frame)==336&&c.m.peek(c.q-4)==0xBAADF00D,"source capacity local and unused physical tag stay exact");check(c.cpu.exception_chain_head()==0xF0000000u+c.last_phase,"no source FS0 restore replaces actual final primitive phase");const auto b=c.fp.read_field({F::XmmRegister,7},0,4);check(word({b.bytes.data(),4})==0xD0000000u+c.last_phase,"unconsumed FP metadata belongs to actual final primitive");}
 for(U desired:{1u,2u,73u,74u,75u}){Case c(trace,0,0,desired);c.run();c.normal(desired,desired);check(c.allocate_bytes==desired*56+(desired>=74?35u:0u)&&c.free_pointer==0&&c.copy_count==0,"small/aligned cutoff and zero-copy/null old descriptor stay physical");if(desired>=74)check(c.m.peek(c.allocation(desired)-4)==c.new_raw,"aligned allocation stores actual raw EAX at aligned-4");}
 {Case c(trace,0,0,0);c.run();c.normal(0,0);check(c.calls==std::vector<U>{0x4134E4A4}&&c.m.peek(c.frame)==0,"zero capacity avoids allocation/fill/free but retains exact zero-byte copy CALL");}
 {Case c(trace,2,4,2);c.run();c.normal(6,2);check(c.fill_count==0&&c.calls==std::vector<U>({0x4134E463,0x4134E4A4,0x4134E4D2}),"equal requested/old size skips only fill");}
 for(U cap:{73u,74u,80u}){Case c(trace,2,cap,cap+1);c.run();c.normal(cap+cap/2,cap+1);check(c.free_pointer==(cap>=74?Case::old_region+3:c.old)&&c.free_bytes==cap*56+(cap>=74?35u:0u),"old allocation1000-byte threshold controls exact pointer and extent");}
}
void current(bool trace){
 {Case c(trace);c.on_allocate=[&](const Entry& e){put(e,c.q-8,3);};c.run();c.normal(6,3);check(c.fill_count==56,"fresh physical requested-count reload observes allocator mutation");}
 {Case c(trace);c.on_fill=[&](const Entry& e){put(e,Case::descriptor,c.old+56);put(e,Case::descriptor+4,c.old+112);};c.run();c.normal(6,5);check(c.copy_from==c.old+56&&c.copy_count==56&&c.free_pointer==c.old+56&&c.free_bytes==168,"copy/free reload changed descriptor after actual fill");for(U n=0;n<56;++n)check(c.m.raw(c.new_raw+n,1)[0]==std::uint8_t((n+56)*13+7),"changed live copy source controls actual bytes");}
 {Case c(trace);c.on_copy=[&](const Entry& e){put(e,Case::descriptor,0);};c.run();c.normal(6,5);check(c.calls.back()==0x4134E4A4&&c.free_pointer==0,"fresh null descriptor after copy suppresses disposal");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x4134E4D2){p.gp[U(R::Eax)].reset();p.gp[U(R::Ebp)].reset();p.gp[U(R::Ecx)].reset();p.gp[U(R::Edx)].reset();}};c.run();c.normal(6,5);for(const auto& r:c.inputs.reads)check(!(r[0]==0x4134E4D2&&(r[1]==U(R::Eax)||r[1]==U(R::Ebp)||r[1]==U(R::Ecx)||r[1]==U(R::Edx))),"unused returned GP stays unavailable until source overwrite or POP");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x4134E463)return;constexpr U next=0x7000;put(e,next,336);put(e,next+4,0x22222222);put(e,next+8,0x33333333);put(e,next+12,0x11111111);put(e,next+16,0x44444444);put(e,next+20,c.parent.return_eip);put(e,next+24,5);put(e,next+28,0xABCD1234);p.gp[U(R::Esp)]=next-4;};c.run();c.normal(6,5,0x7000);check(c.m.peek(0x701C)==0xABCD1234,"actual allocator returned ESP redirects later formals/locals/saves/RET8");}
 {Case c(trace);c.on_dispose=[&](const Entry& e){put(e,c.frame+4,0x99887766);};c.run();check(c.cpu.reg(R::Esi).read()==0x99887766,"saved-word alias governs native ESI POP");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x4134E4D2){p.gp[U(R::Esi)]=Case::descriptor+0x80;p.gp[U(R::Edi)]=c.new_raw+4;p.gp[U(R::Ebx)]=7;}};c.run();check(c.m.peek(Case::descriptor+0x80)==c.new_raw+4&&c.m.peek(Case::descriptor+0x84)==c.new_raw+4+392&&c.m.peek(Case::descriptor+0x88)==c.new_raw+4+336,"publication uses current returned ESI/EDI/EBX independently");}
}
void failure_paths(bool trace){
 {Case c(trace,2,4,5,0x6000,false);rejected([&]{c.run();},"actual incoming EAX is required by its PUSH despite later local overwrite");check(c.calls.empty()&&c.m.peek(c.frame)==0xA5A5A5A5&&c.cpu.reg(R::Esp).read()==c.frame+4&&c.m.reads[Case::descriptor]==0,"unavailable EAX stops after four physical saves and before descriptor/formal reads");}
 {Case c(trace);c.m.missing=c.q-4;c.run();c.normal(6,5);check(c.m.reads[c.q-4]==0,"unused physical tag is not speculatively acquired");}
 for(U n=0;n<4;++n){Case c(trace);c.m.failed=c.frame;c.m.prefix=n;rejected([&]{c.run();},"partial incoming EAX PUSH retains its actual completed byte prefix");const auto value=bytes(0x66666666);for(U b=0;b<4;++b)check(c.m.raw(c.frame+b,1)[0]==(b<n?value[b]:0xA5),"EAX PUSH prefix is independent of future capacity local");check(c.cpu.reg(R::Esp).read()==c.frame+4&&c.calls.empty(),"failed PUSH preserves prewrite ESP and reaches no primitive");}
 for(U n=0;n<4;++n){Case c(trace,2,74,75);const U at=c.allocation(111)-4;c.m.failed=at;c.m.prefix=n;rejected([&]{c.run();},"partial aligned raw-pointer header store retains allocation prefix");const auto raw=bytes(c.new_raw);for(U b=0;b<4;++b)check(c.m.raw(at+b,1)[0]==(b<n?raw[b]:0xD3),"header partial bytes retain original suffix");check(c.calls==std::vector<U>{0x4134E44B}&&c.m.peek(Case::descriptor)==c.old,"failed aligned header follows only actual allocation");}
 for(U field:{0u,4u,8u})for(U n=0;n<4;++n){Case c(trace);c.m.failed=Case::descriptor+field;c.m.prefix=n;rejected([&]{c.run();},"partial descriptor publication retains each actual source-store boundary");const std::array<U,3> old{c.old,c.old+112,c.old+224},next{c.new_raw,c.new_raw+280,c.new_raw+336};for(U f=0;f<3;++f)for(U b=0;b<4;++b){const auto before=bytes(old[f]),after=bytes(next[f]);check(c.m.raw(Case::descriptor+f*4+b,1)[0]==((f*4<field||(f*4==field&&b<n))?after[b]:before[b]),"all descriptor stores expose independently expected new prefix and old suffix");}check(c.calls.back()==0x4134E4D2,"source publication failure follows exact completed disposal");}
 {Case c(trace);c.on_return=[](const Entry& e,Phase& p){if(e.native().call.instruction==0x4134E463)p.gp[U(R::Esp)].reset();};rejected([&]{c.run();},"unavailable actual allocator ESP rejects at its source cleanup");check(c.calls==std::vector<U>{0x4134E463}&&c.m.peek(Case::descriptor)==c.old,"missing returned ESP does not use a calling-convention fallback");}

 for(U request:{0x4924925u,0xFFFFFFFFu}){Case c(trace,0,0,request);rejected([&]{c.run();},"request overflow reaches exact terminal runtime");check(c.terminal_site==0x4134E4FB&&c.calls==std::vector<U>{0x4134E4FB}&&c.m.peek(c.frame)==0x66666666,"incoming EAX was physically pushed before request validation and no allocation is fabricated");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"terminal throw poisons CPU");}
 {Case c(trace,0,0,0x4924924);rejected([&]{c.run();},"max aligned-capacity sentinel reaches length runtime");check(c.terminal_site==0x4134E4F6&&c.calls==std::vector<U>{0x4134E4F6},"length runtime has its own native CALL phase");}
 for(U distance:{32u,33u,0xFFFFFFFFu}){Case c(trace,2,74,75);c.m.put(c.old-4,c.old-4-distance);rejected([&]{c.run();},"invalid aligned header reaches actual terminal runtime");check(c.terminal_site==0x4134E500&&c.free_pointer==0&&c.m.peek(Case::descriptor)==c.old,"header runtime follows real allocate/fill/copy but precedes free/publication");}
 for(U which:{0u,1u,2u}){Case c(trace,0,0,which==0?0x4924925u:which==1?0x4924924u:1u);if(which==2){c.m.put(Case::descriptor,c.old=0x30020);c.m.put(Case::descriptor+4,c.old);c.m.put(Case::descriptor+8,c.old+4144);c.m.put(c.old-4,c.old-36);}c.terminal_returns=true;rejected([&]{c.run();},"unexpected normal terminal return stops at actual error-call prefix");check(c.terminal_site!=0&&c.calls.back()==c.terminal_site,"returning terminal never flows into adjacent error or next body");}
 for(U site:{0x4134E44Bu,0x4134E463u,0x4134E492u,0x4134E4A4u,0x4134E4D2u}){Case c(trace,2,site==0x4134E44B?74u:4u,site==0x4134E44B?75u:5u);c.throw_site=site;rejected([&]{c.run();},"actual named primitive failure escapes");check(c.calls.back()==site&&c.m.peek(Case::descriptor+0x40)==0x76543210&&c.m.peek(Case::descriptor)==c.old,"failed phase retains only completed native prefix and checked side effect");rejected([&]{(void)c.cpu.reg(R::Eax).read();},"failed joint poisons GP");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"failed joint poisons FP");rejected([&]{(void)c.flags.read(1);},"failed joint poisons flags");}
 for(U n=0;n<4;++n){Case c(trace);c.m.failed=Case::descriptor+4;c.m.prefix=n;rejected([&]{c.run();},"partial end publication retains completed prefix");check(c.m.peek(Case::descriptor)==c.new_raw,"begin publication precedes partial end store");const auto old=bytes(c.old+112),next=bytes(c.new_raw+280);for(U b=0;b<4;++b)check(c.m.raw(Case::descriptor+4+b,1)[0]==(b<n?next[b]:old[b]),"publication preserves independently expected new prefix/old suffix");check(c.m.peek(Case::descriptor+8)==c.old+224,"capacity publication does not follow failed end store");}
 for(bool unavailable:{false,true}){Case c(trace,2,unavailable?4u:74u,unavailable?5u:75u);if(unavailable)c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x4134E463)p.gp[U(R::Eax)].reset();};else c.new_raw=0;rejected([&]{c.run();},"missing/zero allocator EAX is consumed at its native instruction");check(c.calls==std::vector<U>{unavailable?0x4134E463u:0x4134E44Bu}&&c.fill_count==0,"allocation result failure keeps real prefix and never invents fill success");}
 {Case c(trace);c.m.short_at=Case::descriptor+8;rejected([&]{c.run();},"short descriptor DWORD is not padded");check(c.calls.empty()&&c.m.peek(c.frame)==0x66666666,"operand failure retains incoming EAX spill and no primitive");}
 {Case c(trace);c.on_dispose=[&](const Entry& e){put(e,c.frame+20,0xBAD0BAD0);};rejected([&]{c.run();},"actual corrupt return word rejects after all source POPs");check(c.m.peek(Case::descriptor)==c.new_raw&&c.cpu.reg(R::Esp).read()==c.frame+20&&c.cpu.reg(R::Ebp).read()==0x44444444,"bad RET retains complete publications/POPs without fabricated RET8 cleanup");}
 {Case c(trace);auto b=c.parent;++b.phase.ordinal;rejected([&]{fc::grow_candidate_history_4134e3e0_with_abi_ordinary(b,c.cpu,c.fp,c.flags,c.components);},"forged issued boundary rejects before source writes");check(c.m.writes.empty(),"forged growth entry has no prologue writes");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed growth boundary cannot be reused");}
}
}
int main(){using namespace growth_fixture;try{for(bool trace:{false,true}){paths(trace);current(trace);failure_paths(trace);}check(rows.size()==106,"all106 selected Growth source rows reached");std::ofstream out("history-growth-shared-native-coverage.txt");for(U a:rows)out<<std::hex<<a<<'\n';std::cout<<"shared history growth: "<<checks<<" checks passed; "<<rows.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared history growth after "<<checks<<": "<<e.what()<<'\n';return 1;}}
