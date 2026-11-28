#include "fc/candidate_history_shared_native.hpp"
#include "fc/candidate_entry_state.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include <algorithm>
#include <bit>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
namespace history_shared_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using F=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
std::size_t checks{};std::set<U> coverage,context_rows;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Failure final:std::runtime_error{explicit Failure(const std::string& why="authored shared History failure"):std::runtime_error(why){}};
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure{};U value=0;for(U n=0;n<4;++n)value|=U(b[n])<<(n*8);return value;}
U bits(float value){return std::bit_cast<U>(value);}
struct Memory final:fc::CandidateStorageEffects {
    std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::vector<std::array<U,2>> read_runs;
    std::optional<U> missing,short_at,failed;U prefix{};std::function<void(U,U)> before_read;
    void map(U a,U count,std::uint8_t value=0){if(!regions.emplace(a,std::vector<std::uint8_t>(count,value)).second)throw Failure{};}
    std::span<std::uint8_t> raw(U a,U n){auto p=regions.upper_bound(a);if(p==regions.begin())throw Failure("unmapped History address "+std::to_string(a));--p;if(W(a)+n>W(p->first)+p->second.size())throw Failure("short History region at "+std::to_string(a));return std::span(p->second).subspan(a-p->first,n);}
    std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("unexpected legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];read_runs.push_back({a,n});if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&W(*missing)<W(a)+n)throw Failure{};const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
    void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];const auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure{};dst[n]=b[n];}}
    U allocate_41da7b7c(U)override{throw Failure{};}void copy_4200c9a0(U,U,U)override{throw Failure{};}void dispose_41da7be5(U,U)override{throw Failure{};}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure{};}
    void put(U a,U value){const auto b=bytes(value);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs final:fc::CandidateNativeAbiInputs {
    std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;
    U register_after_call(fc::CandidateNativeCallPhase p,R r)override{reads.push_back({phases.at(p.ordinal).site,U(r)});if(!phases.at(p.ordinal).gp[U(r)])throw Failure("unavailable actual History GP");return *phases.at(p.ordinal).gp[U(r)];}
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000)throw Failure{};return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
    U exception_chain_head_at_entry()override{throw Failure{};}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};
struct FpInputs final:fc::CandidateNativeFpInputs {
    std::array<std::uint8_t,16> scratch{};std::map<W,U> phases;U acquisitions{};bool incoming_xmm_forbidden=true;
    std::span<const std::uint8_t> value(U phase,Key k,U o,U n){++acquisitions;U v=0;if(k.field==F::Mxcsr)v=0x1F80;else if(k.field==F::XmmRegister)v=0xD0000000u+phase;else throw Failure("History acquired unused x87 field");for(U j=0;j<16;++j)scratch[j]=std::uint8_t(v>>((j%4)*8));if(o+n>16)throw Failure{};return {scratch.data()+o,n};}
    std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(incoming_xmm_forbidden&&k.field==F::XmmRegister)throw Failure("source acquired unused incoming XMM");return value(0,k,o,n);}
    std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{return value(phases.at(p.ordinal),k,o,n);}
};
struct Common final:fc::CandidateEntryCollectionEffects {
    U count{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure{};}U thread_epoch(U)override{throw Failure{};}U peb_object()override{++count;return 0x20000;}
    U actor_index_virtual28(U)override{throw Failure{};}U integer_virtual34(U)override{throw Failure{};}U float_virtual30_return_bits(U)override{throw Failure{};}U context_41343b20(U)override{throw Failure{};}U history_index_413341e0(U,U)override{throw Failure{};}U history_4135f0e0(U,U)override{throw Failure{};}U fallback_414f2d80_eax()override{throw Failure{};}void format_41bc0660(U,U,U,U)override{throw Failure{};}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure{};}
};
struct Data final:fc::CandidateEntryStateNativeData{std::vector<U> sites;U tls_array_word_for_fs2c_load(U a)override{sites.push_back(a);return 0x44000;}};
struct Operands final:fc::WrapperInstructionOperands{bool missing{};std::vector<U> sites;U instruction_operand_word(U cell)override{sites.push_back(cell);if(cell!=0x413F3DDE||missing)throw Failure{};return 0x50000;}};
struct Case;
struct Effects final:fc::CandidateHistorySharedNativeEffects,fc::CandidateResourceCrtNativeEffects,fc::CandidateHistorySuppressionNativeEffects {
    Case& c;explicit Effects(Case& v):c(v){}void start(const Entry&);void finish(const Entry&,std::optional<U>,U=0);
    void entry_test_413ffe80(const Entry&,const View&)override;void time_414f2d80(const Entry&,const View&)override;
    void construct_state_41b65ac0(const Entry&,const View&)override;void process_matrices_41b6d170(const Entry&,const View&)override;
    void formatter_41bc0660(const Entry&,const View&)override;void copy_4200c9a0(const Entry&,const View&)override;void register_atexit_41da7e9b(const Entry&,const View&)override;
    void entity_list_virtual0c_from_target(const Entry&,const View&,U,U)override;void actor_virtual278_from_target(const Entry&,const View&,U,U)override;void actor_index_virtual28_from_target(const Entry&,const View&,U,U)override;
    void thread_header_41da7c6a(const Entry&,const View&)override;void thread_footer_41da7ce4(const Entry&,const View&)override;void virtual34_from_target(const Entry&,const View&,U,U)override;
};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateHistorySharedNativeComponents&);
void context_traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeConditionState&);
struct Case {
    static constexpr U record=0x100000,actor=0x200000,context=0x300000,ring=0x310000,history=0x320000,fs=0x12349876;
    Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;
    Common common;Data data;Operands operands;Effects effects;fc::RuntimeMathFixtureFp numeric;fc::CandidateHistorySharedNativeComponents components;fc::CandidateNativeCallBoundary parent;
    U q,bp,frame,value=bits(3),option=1,test_al{},player_al=1,entity_result=actor,index=1,time=7,property=0x178,throw_site{},last_phase{},suppression_result=1,copy_count{},process_count{},entity_table=0x51000,entity_target=0xE17C000C;
    bool trace,skip_header{},repopulate=true;std::vector<U> calls,constructor_args,state_words;std::vector<std::array<U,4>> copies;std::vector<std::string> strings;
    std::function<void(const Entry&,Phase&)> on_return;
    Case(bool t,U top=0x6000):cpu(m,{0x1000,0x10000,"authored full History and redirected frame stack"},inputs,634),fp(fpin,634),flags(634),effects(*this),components{common,data,effects,effects,effects,operands,numeric},q(top),bp(top-0x10),frame(((top-0x1C)&~15u)-0x110),trace(t){
        m.map(0x1000,0xF000,0xA5);m.map(0x20000,0x1000);m.map(0x44000,0x100);m.map(0x45000,0x100);m.map(0x48000,0x100);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(0x52000,0x100);
        m.map(record,0xF100);m.map(actor,0x1000);m.map(context,0x1000);m.map(ring,0x100);m.map(history,0x1000);m.map(0x820000,0x300);m.map(0x830000,0x100);m.map(0x90000,0x100);m.map(0x91000,0x100);m.map(0x95000,0x100);
        m.map(0x7FFE0000,0x1000);m.map(0x42230000,0x300000);
        for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,record);cpu.define_register(R::Esp,q-8);cpu.define_exception_chain_head(fs);m.put(q-8,value);m.put(q-4,option);parent=cpu.begin_call(0x413FE2BC,5);
        m.put(0x200A8,0x20);m.put(0x42508430,0);m.put(record+0xB4,0xFFFFFFFF);m.put(record+0xB0,0xE0);m.put(record+0x3C,0);m.put(record,bits(1));m.put(record+4,bits(2));m.put(record+8,bits(3));m.put(record+0x38,bits(4));m.put(record+0xB8,0xBADC0FFE);
        for(U bank=0;bank<5;++bank)for(U n=0;n<0x1800/4;++n)m.put(record+0xC0+bank*0x1800+n*4,0xA0000000u+bank*0x10000+n);
        m.put(0x50000,0x51000);m.put(0x5100C,0xE17C000C);m.put(actor,0x820000);m.put(0x820278,0xA278);m.put(actor+8,0x830000);m.put(0x830028,0xA028);m.put(0x4223CA04,0x48000);m.put(0x48018,64);m.put(0x48020,bits(0.25f));
        m.put(0x424F45B0,context);m.put(context+0xB0,1);m.put(context+0xA4,ring);m.put(context+0xA8,2);m.put(context+0xAC,3);m.put(ring+4,history);m.put(history+0x38,0xFE);m.put(history+0x94,bits(9));m.put(context+0xB4,bits(5));m.put(context+0xB8,bits(6));m.put(history+0x2C,bits(7));m.put(history+0x28,bits(8));
        m.put(0x42518540,3);m.put(0x4400C,0x45000);m.put(0x45008,0);m.put(0x424B03A8,0);m.put(0x424B1C50,0);m.put(0x424F4AE8,0x180);m.put(actor+0x180,0);
        m.put(frame+0xF0,bits(2));m.put(frame+0xF4,0xAABBCC44);m.put(frame+0xBC,0xDDEEFF44);seed();flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
    }
    void seed(fc::CandidateStorageEffects* s=nullptr){const auto put=[&](U a,U v){if(s){const auto b=bytes(v);s->write_bytes(a,b);}else m.put(a,v);};put(0x424F4B04,0x90000);put(0x424F4B08,0x9002C);put(0x424F4B0C,0x9002C);put(0x90000,0xBF9A8BCF);put(0x9000C,0);put(0x90010,0x91000);put(0x90014,0x91008);put(0x9001C,0);put(0x90020,0);put(0x91000,0xB8BC46D7);put(0x91004,0x95000);put(0x9502C,property);}
    void cold(bool shared=false){m.put(0x424B03A8,1);m.put(0x424B1C50,shared?1u:0u);}
    void run(){if(trace)traced(parent,cpu,fp,flags,components);else fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(parent,cpu,fp,flags,components);}
    void normal(){check(cpu.reg(R::Esp).read()==q&&cpu.reg(R::Ebp).read()==0x44444444&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333,"History exact physical POPs and RET8");check(cpu.reg(R::Eax).read()==fs&&cpu.exception_chain_head()==fs,"History residual EAX is current saved FS0, independent of last algorithm result");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void put(const Entry& e,U a,U value){const auto b=bytes(value);e.native().storage.write_bytes(a,b);}
void Effects::start(const Entry& e){const auto call=e.native().call;check(word(e.stack_bytes(call.entry_esp,4))==call.return_eip,"History actual named algorithm has exact physical continuation");c.calls.push_back(call.instruction);if(c.throw_site==call.instruction){put(e,Case::record+0xB8,0x76543210);throw Failure{};}}
void Effects::finish(const Entry& e,std::optional<U> eax,U cleanup){const auto call=e.native().call;Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=call.entry_esp+4+cleanup;p.gp[U(R::Eax)]=eax?*eax:0xD0000000u+U(call.phase.ordinal);p.fs=0xF0000000u+U(call.phase.ordinal);p.site=call.instruction;if(c.on_return)c.on_return(e,p);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(call.phase.ordinal,std::move(p));c.last_phase=U(call.phase.ordinal);c.fpin.phases.emplace(call.phase.ordinal,c.last_phase);}
void Effects::entry_test_413ffe80(const Entry& e,const View& v){start(e);check(e.reg(R::Ecx).read()==Case::record&&arg(e,0)==bits(2)&&arg(e,1)==0xAABBCC00,"EntryTest receives full current F0/F4 pair, independent of parent arguments");const auto b=v.read_field({F::XmmRegister,0},0,16);check(word({b.bytes.data(),4})==bits(2)&&word({b.bytes.data()+4,4})==0xAABBCC00&&word({b.bytes.data()+8,4})==0&&word({b.bytes.data()+12,4})==0,"MOVQ clears high64 before exact EntryTest immutable FP snapshot");finish(e,0xABCD0000u|c.test_al,8);}
void Effects::entity_list_virtual0c_from_target(const Entry& e,const View&,U table,U target){start(e);check(table==c.entity_table&&target==c.entity_target&&arg(e,0)==c.m.peek(Case::record+0x3C)&&e.reg(R::Ecx).read()==0x50000&&e.native().call.return_eip==0x413F3E12,"actual entity virtual0C consumes captured target and physical index/three-byte CALL");finish(e,c.entity_result,4);}
void Effects::actor_virtual278_from_target(const Entry& e,const View&,U table,U target){start(e);check(table==0x820000&&target==0xA278&&e.reg(R::Ecx).read()==Case::actor&&e.native().call.return_eip==0x413F3E4C,"actual player virtual278 keeps six-byte CALL");finish(e,0xABCD0000u|c.player_al);}
void Effects::actor_index_virtual28_from_target(const Entry& e,const View&,U table,U target){start(e);check(table==0x830000&&target==0xA028&&e.reg(R::Ecx).read()==Case::actor+8,"actual actor network index receiver is actor+8");finish(e,c.index);}
void Effects::time_414f2d80(const Entry& e,const View&){start(e);finish(e,c.time);}
void Effects::construct_state_41b65ac0(const Entry& e,const View&){start(e);check(e.reg(R::Ecx).read()==c.frame+0xC0&&arg(e,0)==Case::actor&&arg(e,2)==0xDDEEFF01,"constructor receives physical actor/time/complete BC word and frame destination");c.constructor_args={arg(e,0),arg(e,1),arg(e,2)};for(U n=0;n<12;++n)put(e,e.reg(R::Ecx).read()+n*4,0xCC000000u+n);finish(e,{},12);}
void Effects::process_matrices_41b6d170(const Entry& e,const View&){start(e);check(e.reg(R::Ecx).read()==Case::actor&&arg(e,1)==0x7FF00&&arg(e,2)==c.frame+0xC0,"matrix child gets physical actor, mask and current state pointer");++c.process_count;const auto b=e.native().storage.read_bytes(arg(e,2),48);if(c.state_words.empty())for(U n=0;n<12;++n)c.state_words.push_back(word(b.subspan(n*4,4)));put(e,arg(e,0),0xB0000000u+c.process_count);finish(e,{},12);}
void Effects::copy_4200c9a0(const Entry& e,const View&){start(e);const U to=arg(e,0),from=arg(e,1),count=arg(e,2);check(count<=0x1800,"authored memcpy limits independently expected matrix extent");c.copies.push_back({e.native().call.instruction,to,from,count});const auto b=e.native().storage.read_bytes(from,count);const std::vector<std::uint8_t> copy(b.begin(),b.end());e.native().storage.write_bytes(to,copy);++c.copy_count;finish(e,to);}
void Effects::formatter_41bc0660(const Entry& e,const View&){start(e);for(U n=0;n<4;++n){const auto b=e.native().storage.read_bytes(arg(e,n),n==0?16u:32u);const auto end=std::find(b.begin(),b.end(),std::uint8_t{0});check(end!=b.end(),"source decoded formatter argument has bounded NUL");c.strings.emplace_back(reinterpret_cast<const char*>(b.data()),std::size_t(end-b.begin()));}put(e,0x424F4AE8,0x180);finish(e,{});}
void Effects::thread_header_41da7c6a(const Entry& e,const View&){start(e);const U a=arg(e,0);check(a==0x424B03A8||a==0x424B1C50,"cold header gets exact one of two physical guard pointers");put(e,a,c.skip_header?0u:0xFFFFFFFFu);finish(e,{});}
void Effects::thread_footer_41da7ce4(const Entry& e,const View&){start(e);const U a=arg(e,0);check(a==0x424B03A8||a==0x424B1C50,"cold footer gets exact one of two physical guard pointers");put(e,a,0);if(a==0x424B1C50&&c.repopulate)c.seed(&e.native().storage);finish(e,{});}
void Effects::register_atexit_41da7e9b(const Entry& e,const View&){start(e);check(arg(e,0)==0x412E8B30,"actual shared-property registration gets physical destructor");finish(e,{});}
void Effects::virtual34_from_target(const Entry& e,const View&,U table,U target){start(e);check(table==0x52000&&target==0xA034&&e.native().call.instruction==0x41B8AD9C,"History enters actual source suppression virtual34");finish(e,c.suppression_result);}
}
namespace fc {void history_context_shared_traced(const CandidateNativeCallBoundary&,CandidateNativeAbiState&,CandidateNativeConditionState&);}
#define FC_HISTORY_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::history_shared_fixture::coverage.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define FC_HISTORY_CONTEXT_SHARED_TRACE(va,cpu,flags) (::history_shared_fixture::context_rows.insert(va),(void)(cpu),(void)(flags))
#define prepare_candidate_history_entry_with_abi_baseline_ordinary history_shared_native_traced
#define candidate_context_with_abi_ordinary history_context_shared_traced
#include "../src/candidate_context_shared_native.cpp"
#include "../src/candidate_history_shared_native.cpp"
#undef prepare_candidate_history_entry_with_abi_baseline_ordinary
#undef candidate_context_with_abi_ordinary
#undef FC_HISTORY_SHARED_NATIVE_TRACE
#undef FC_HISTORY_CONTEXT_SHARED_TRACE
namespace history_shared_fixture {
void traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeFpState& fp,fc::CandidateNativeConditionState& flags,fc::CandidateHistorySharedNativeComponents& c){fc::history_shared_native_traced(call,cpu,fp,flags,c);}
void context_traced(const fc::CandidateNativeCallBoundary& call,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeConditionState& flags){fc::history_context_shared_traced(call,cpu,flags);}
void normal_paths(bool trace){
    {Case c(trace);c.run();c.normal();check(c.copies.size()==5&&c.process_count==5,"all five matrix banks are copied and processed");check(c.m.peek(Case::record+0xB4)==0&&c.constructor_args[1]==bits(3),"parent value drives time and final source publication");check(c.m.peek(c.frame+0xF4)==0xAABBCC00&&c.m.peek(c.frame+0xBC)==0xDDEEFF01,"source preserves both independently supplied high24 words");check(c.operands.sites==std::vector<U>{0x413F3DDE}&&c.common.count==1,"runtime operand and PEB acquired only at surviving source sites");
        constexpr std::array<U,5> from{0xC0,0x18C0,0x30C0,0x48C0,0x60C0},to{0x78C0,0x90C0,0xA8C0,0xC0C0,0xD8C0};for(U n=0;n<5;++n){check(c.copies[n][1]==Case::record+to[n]&&c.copies[n][2]==Case::record+from[n]&&c.copies[n][3]==0x1800,"five literal physical memcpy source/destination/count triples");check(c.m.peek(Case::record+to[n])==0xB0000001u+n&&c.m.peek(Case::record+to[n]+4)==0xA0000001u+n*0x10000,"actual memcpy bytes and exact named matrix write compose");}
        check(c.state_words==std::vector<U>({0xCC000000,0xCC000001,bits(9),bits(6),bits(5),bits(1),bits(2),bits(3),bits(4),bits(8),bits(7),0xCC00000B}),"literal constructed state reflects actual context low byte, swapped pair and packed XYZ/time fields");const auto b=c.fp.read_field({F::XmmRegister,7},0,4);check(word({b.bytes.data(),4})==0xD0000000u+c.last_phase,"unconsumed XMM retains actual last child returned phase");rejected([&]{(void)c.flags.read(1);},"last actual opaque matrix flags remain unavailable without a later defining instruction");}
    {Case c(trace);c.m.put(c.q-4,0);c.run();c.normal();check(c.constructor_args[1]==bits(1.75f),"source actual integer time converts and multiplies live interval through shared numeric backend");}
    for(bool shared:{false,true})for(bool skip:{false,true}){Case c(trace);c.cold(shared);c.skip_header=skip;c.run();c.normal();check(c.copy_count==5,"cold property initialization rejoins all five real caller routes");if(!skip)check(c.m.peek(0x424F4AE8)==c.property+8,"cold actual property result is increased by8 before publication");}
    {Case c(trace);c.m.put(0x424F4AE8,0);c.run();c.normal();check(c.strings==std::vector<std::string>({"%s %s %s is 0\n","m_pStudioHdr","DT_BaseAnimating","m_hLightingOrigin"}),"source performs literal encrypted string decoding before actual formatter boundary");}
}
void corridors(bool trace){
    for(U count:{0u,1u,3u,127u,128u,129u}){Case c(trace);c.m.put(Case::actor+0x180,0x52000);c.m.put(0x52000,0x51000);c.m.put(0x5109C,count);c.run();c.normal();check(c.copies.size()==5&&c.copies[0][3]==std::min(count,128u)*48,"signed CMOVL and actual SHL/LEA derive literal capped matrix count including zero");}
    {Case c(trace);c.m.put(Case::actor+0x180,0x52000);c.m.put(0x52000,0);c.run();c.normal();check(c.copies[0][3]==0x1800,"nonnull first-level pointer and null model use source default extent");}
    for(U option:{0u,0x20u,0x40u,0x80u,0xE0u,0x100u,0x120u,0xFFFFFFE0u}){Case c(trace);c.m.put(Case::record+0xB0,option);c.run();c.normal();const U expected=1+((option&0x20)?2u:0u)+((option&0x40)?1u:0u)+((option&0xA0)==0xA0?1u:0u);check(c.process_count==expected&&c.copy_count==expected,"low-byte bank flags choose independent literal process/copy counts");}
    for(U mode=0;mode<6;++mode){Case c(trace);if(mode==0)c.m.put(Case::record+0xB4,0x7FFFFFFF);if(mode==1){c.m.put(0x42508430,0x50000);c.m.put(0x50000,0x52000);c.m.put(0x52034,0xA034);}if(mode==2)c.test_al=1;if(mode==3)c.entity_result=0;if(mode==4)c.player_al=0;if(mode==5)c.m.put(Case::record+0xB4,0);c.run();c.normal();check(c.copy_count==0&&c.constructor_args.empty()&&c.m.peek(Case::record+0xB4)==(mode==0?0x7FFFFFFFu:mode==5?0u:0xFFFFFFFFu),"six actual early-return corridors avoid publication/constructor/copy work");}
    for(U index:{64u,65u,0xFFFFFFFFu}){Case c(trace);c.m.put(Case::record+0x3C,index);if(index<=64)c.m.put(0x424F45B0+index*4,Case::context);c.m.put(Case::context+0xB0,0);c.run();c.normal();check(c.state_words[0]==0xCC000000&&c.state_words[2]==0xCC000002,"real context table boundary or disabled ring leaves constructor state bytes intact");}
    for(U low:{0u,1u,0x7Fu,0x80u,0xFFu}){Case c(trace);c.m.put(c.q-4,low<<24);c.run();c.normal();check(c.constructor_args[1]==bits(1.75f),"parent option consumes only actual low byte, not nonzero high24");}
    for(U property:{0u,0x12000u,0xFFFFFF00u,0xFFFFFFFFu}){Case c(trace);c.property=property;c.seed();c.cold();c.throw_site=0x413F4529;rejected([&]{c.run();},"supported wrap endpoints reach authored footer failure after publication");check(c.m.peek(0x424F4AE8)==property+8&&c.calls.back()==0x413F4529,"cold History property wrap endpoints retain actual ADD8 publication before footer");}
    for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);c.run();c.normal();check((c.frame&15u)==0&&c.m.peek(c.frame+0xF8)==c.bp&&c.m.peek(c.frame+0xFC)==c.frame,"source aligns actual initial ESP while preserving both physical EBP/ESP cells");}
}
void current_phases(bool trace){
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x413F3E64)return;const U next=0x7000;const auto original=e.native().storage.read_bytes(c.frame,0x110);const std::vector<std::uint8_t> image(original.begin(),original.end());e.native().storage.write_bytes(next,image);put(e,next+0x100,0xBEEFC0DE);c.frame=next;p.gp[U(R::Esi)]=next;p.gp[U(R::Esp)]=0x6F00;};c.run();check(c.cpu.reg(R::Esp).read()==c.q&&c.cpu.reg(R::Eax).read()==0xBEEFC0DE&&c.cpu.exception_chain_head()==0xBEEFC0DE,"actual returned ESI and ESP own relocated locals/stack calls and final saved FS0");check(c.m.peek(c.frame+0xBC)==0xDDEEFF01,"relocated actual frame receives only BC low-byte store");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x413F3E64)return;const U argpair=0x7100;put(e,argpair,bits(6));put(e,argpair+4,0xAABBCC01);p.gp[U(R::Edi)]=argpair;};c.run();c.normal();check(c.constructor_args[1]==bits(6)&&c.m.peek(c.bp+8)==bits(3),"current returned EDI redirects parent pair independently of original physical formal");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction!=0x413F3E64)return;constexpr U next=0x7400;put(e,next-12,0x11223344);put(e,next-8,0x22334455);put(e,next-4,0x33445566);put(e,next,0x44556677);put(e,next+4,c.parent.return_eip);p.gp[U(R::Ebp)]=next;p.gp[U(R::Esp)]=0x7300;};c.run();check(c.cpu.reg(R::Esp).read()==0x7410&&c.cpu.reg(R::Esi).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x22334455&&c.cpu.reg(R::Ebx).read()==0x33445566&&c.cpu.reg(R::Ebp).read()==0x44556677,"current returned EBP drives four physical POPs and RET8 after independent current ESP calls");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x413F447B)p.gp[U(R::Eax)].reset();};c.run();c.normal();check(std::none_of(c.inputs.reads.begin(),c.inputs.reads.end(),[](auto r){return r==std::array<U,2>{0x413F447B,U(R::Eax)};}),"unconsumed unavailable final matrix EAX does not get acquired before source FS0 overwrite");}
    for(bool push:{false,true}){Case c(trace);c.entity_table=c.frame-(push?0x10u:0x14u);c.entity_target=push?0u:bits(2);c.m.put(0x50000,c.entity_table);c.run();c.normal();check(c.copy_count==5,"actual implicit entity target survives PUSH/CALL returnword aliases");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&){if(e.native().call.instruction==0x413F435F){put(e,Case::record+0xB0,0);put(e,c.frame+0x38,0);}};c.run();c.normal();check(c.copies.size()==1&&c.process_count==1,"fresh option read after actual copy suppresses all later bank routes");}
}
void failures(bool trace){
    {Case c(trace);c.m.put(0x200A8,0x21);rejected([&]{c.run();},"retained PEB checksum guard rejects completed frame/FP prefix");check(c.calls==std::vector<U>{0x413F3B50}&&c.operands.sites.empty()&&c.cpu.exception_chain_head()==0xF0000000u+c.last_phase,"checksum rejection precedes runtime operand/entity but retains actual child-returned FS0");}
    {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"reached History runtime operand is required");check(c.calls.size()==1&&c.data.sites.empty(),"missing runtime operand retains exact pre-entity prefix");}
    {Case c(trace);c.m.put(Case::actor,0);rejected([&]{c.run();},"zero actor table opaque guard remains explicit");check(c.calls.size()==2&&c.copy_count==0,"actor table guard precedes player/index/state");}
    for(U index:{0u,0xFFFFFFFFu,65u,0x7FFFFFFFu}){Case c(trace);c.index=index;rejected([&]{c.run();},"nonpositive or excessive actual actor index rejects at source guard");check(c.calls.back()==0x413F3E64&&c.constructor_args.empty(),"actor index rejection has no invented caller success");}
    for(U property:{0x12001u,0xFFFFFEFFu}){Case c(trace);c.property=property;c.seed();c.cold();rejected([&]{c.run();},"cold property unsupported offset interval rejects before publication");check(c.m.peek(0x424F4AE8)==0x180&&c.calls.back()==0x413F4494,"actual property result guard keeps prior cache and no footer");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase& p){if(e.native().call.instruction==0x413F3EF2){p.gp[U(R::Ebx)]=Case::record+4;put(e,Case::record+0x40,0);}};rejected([&]{c.run();},"actual UNPCKLPD object memory operand requires sixteen-byte alignment");check(c.copy_count==0&&std::none_of(c.m.read_runs.begin(),c.m.read_runs.end(),[](auto r){return r==std::array<U,2>{Case::record+4,16};}),"misaligned vector operand rejects before its full sixteen-byte read");}
    for(U site:{0x413F3B50u,0x413F3E0Fu,0x413F3E46u,0x413F3E64u,0x413F3EB5u,0x413F3EF2u,0x413F4306u,0x413F435Fu,0x413F4386u,0x413F43AFu,0x413F43C6u,0x413F43E1u,0x413F43FBu,0x413F4420u,0x413F443Au,0x413F4460u,0x413F447Bu,0x413F4494u,0x413F4529u,0x413F453Eu,0x413F4576u,0x413F4583u}){Case c(trace);if(site==0x413F3EB5)c.m.put(c.q-4,0);if(site==0x413F4306)c.m.put(0x424F4AE8,0);if(site>=0x413F4494)c.cold(true);c.throw_site=site;rejected([&]{c.run();},"actual named child throw has no fabricated cleanup");check(c.calls.back()==site&&c.m.peek(Case::record+0xB8)==0x76543210,"actual failed named call retains completed side effect and no later call");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"throwing opaque child poisons shared GP");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"throwing opaque child poisons shared FP");rejected([&]{(void)c.flags.read(1);},"throwing opaque child poisons shared conditions");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.m.failed=c.frame+0x104;c.m.prefix=prefix;rejected([&]{c.run();},"partial handler DWORD preserves completed source bytes");const auto b=bytes(0x413F9DC0);for(U n=0;n<4;++n)check(c.m.raw(c.frame+0x104+n,1)[0]==(n<prefix?b[n]:0xA5),"exact handler prefix and original suffix preserved");check(c.cpu.exception_chain_head()==Case::fs&&c.calls.empty(),"handler failure precedes FS0 installation and all child calls");}
    for(U prefix=0;prefix<4;++prefix){Case c(trace);c.cold();c.property=0x40;c.seed();c.m.failed=0x424F4AE8;c.m.prefix=prefix;rejected([&]{c.run();},"partial cold offset publication preserves actual source prefix");const auto old=bytes(0x180),next=bytes(0x48);for(U n=0;n<4;++n)check(c.m.raw(0x424F4AE8+n,1)[0]==(n<prefix?next[n]:old[n]),"partial publication has new prefix and old suffix");check(c.calls.back()==0x413F4494,"failed source publication precedes actual footer");}
    {Case c(trace);c.m.short_at=0x42518540;rejected([&]{c.run();},"short reached TLS integer operand is not padded");check(c.copy_count==0&&c.constructor_args.size()==3,"short TLS preserves constructor prefix and blocks first copy");}
    {Case c(trace);c.m.missing=c.frame+0xF5;rejected([&]{c.run();},"F4 high24 must be supplied independently despite source low-byte zero");check(c.calls.empty(),"missing incoming high24 precedes actual EntryTest call");}
    {Case c(trace);c.on_return=[&](const Entry& e,Phase&){if(e.native().call.instruction==0x413F447B)put(e,c.bp+4,0xDEADC0DE);};rejected([&]{c.run();},"corrupt actual return word rejects after source epilogue prefix");check(c.cpu.exception_chain_head()==Case::fs&&c.cpu.reg(R::Eax).read()==Case::fs&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Esp).read()==c.bp+4,"bad RET retains restored FS0/EAX/all four POPs without callee cleanup");}
    {Case c(trace);auto forged=c.parent;++forged.phase.ordinal;rejected([&]{fc::prepare_candidate_history_entry_with_abi_baseline_ordinary(forged,c.cpu,c.fp,c.flags,c.components);},"forged History CALL rejects before source prefix");check(c.m.writes.empty(),"forged boundary writes no source frame");}
    {Case c(trace);c.run();rejected([&]{c.run();},"closed History boundary cannot be reused");}
}
void direct_context(bool trace){
    constexpr std::array<U,5> values{0,1,64,65,0xFFFFFFFF},expected_flags{0x85,0x81,0x44,0,0x80};
    for(U n=0;n<values.size();++n){Case c(trace);c.cpu.define_register(R::Esp,0x7000);c.m.put(0x7000,values[n]);if(values[n]<=64)c.m.put(0x424F45B0+values[n]*4,0x12340000+values[n]);const auto call=c.cpu.begin_call(0x413F3EFA,5);if(trace)context_traced(call,c.cpu,c.flags);else fc::candidate_context_with_abi_ordinary(call,c.cpu,c.flags);check(c.cpu.reg(R::Esp).read()==0x7000&&c.cpu.reg(R::Eax).read()==(values[n]<=64?0x12340000+values[n]:0u),"shared six-row context owns physical argument/table boundary/plainRET");check(c.flags.read(0x8D5)==expected_flags[n],"context exposes literal final CMP flags for unsigned boundary values");check(c.fpin.acquisitions==0,"pure integer context does not acquire floating-point input");}
}
}
int main(){using namespace history_shared_fixture;try{for(bool trace:{false,true}){normal_paths(trace);corridors(trace);current_phases(trace);failures(trace);direct_context(trace);}check(coverage.size()==634&&context_rows.size()==6,"all634 projected History rows and all6 source context rows reached");std::ofstream out("history-shared-native-coverage.txt");for(U va:coverage)out<<std::hex<<va<<'\n';std::cout<<"shared History native: "<<checks<<" checks passed; "<<coverage.size()<<" rows + "<<context_rows.size()<<" context\n";return 0;}catch(const std::exception& e){std::cerr<<"shared History after "<<checks<<": "<<e.what()<<'\n';return 1;}}
