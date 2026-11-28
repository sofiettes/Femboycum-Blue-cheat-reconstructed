#include "fc/candidate_context_history_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace fc;
using U=std::uint32_t;using W=std::uint64_t;using Reg=CandidateNativeRegister;
using Call=CandidateNativeCallBoundary;using Context=CandidateNativePrimitiveCallContext;
int checks=0;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class F>void rejected(F&&f,const char*why){bool failed=false;try{f();}catch(const UnsupportedCandidateNativeAbiPath&){failed=true;}check(failed,why);}
std::array<std::uint8_t,4> encode(U v){return {static_cast<std::uint8_t>(v),static_cast<std::uint8_t>(v>>8),static_cast<std::uint8_t>(v>>16),static_cast<std::uint8_t>(v>>24)};}
U decode(std::span<const std::uint8_t>b){check(b.size()==4,"test DWORD extent changed");return U(b[0])|U(b[1])<<8|U(b[2])<<16|U(b[3])<<24;}
struct Event{char kind;U token,count;};
struct Backing final:CandidateStorageEffects{
    std::map<U,std::uint8_t> data;std::set<U> readonly;std::vector<std::uint8_t> scratch;std::vector<Event> events;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw UnsupportedCandidateNativeAbiPath("native route must use directional storage");}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        events.push_back({'R',token,count});scratch.resize(count);
        for(U i=0;i<count;++i){auto p=data.find(token+i);if(p==data.end())throw UnsupportedCandidateNativeAbiPath("authored missing byte");scratch[i]=p->second;}return scratch;
    }
    void write_bytes(U token,std::span<const std::uint8_t> bytes)override{
        events.push_back({'W',token,static_cast<U>(bytes.size())});
        for(U i=0;i<bytes.size();++i)if(readonly.count(token+i))throw UnsupportedCandidateNativeAbiPath("authored readonly destination");
        for(U i=0;i<bytes.size();++i)data[token+i]=bytes[i];
    }
    void put(U token,U value){const auto b=encode(value);for(U i=0;i<4;++i)data[token+i]=b[i];}
    U get(U token){return decode(read_bytes(token,4));}
    void erase(U token,U count){for(U i=0;i<count;++i)data.erase(token+i);}
    void protect(U token,U count){for(U i=0;i<count;++i)readonly.insert(token+i);}
    U allocate_41da7b7c(U)override{throw UnsupportedCandidateNativeAbiPath("unexpected allocation");}
    void copy_4200c9a0(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected copy");}
    void dispose_41da7be5(U,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected aligned disposal");}
};
struct Snapshot{std::map<U,std::uint8_t> stack;std::array<std::optional<U>,8> regs;};
struct Inputs final:CandidateNativeAbiInputs{
    std::map<W,Snapshot> snapshots;std::vector<std::pair<W,Reg>> registers;std::vector<std::tuple<W,U,U>> stack_reads;std::vector<std::uint8_t> scratch;
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase phase,U token,U count)override{
        stack_reads.emplace_back(phase.ordinal,token,count);const auto p=snapshots.find(phase.ordinal);if(p==snapshots.end())throw UnsupportedCandidateNativeAbiPath("missing actual phase");scratch.resize(count);
        for(U i=0;i<count;++i){const auto b=p->second.stack.find(token+i);if(b==p->second.stack.end())throw UnsupportedCandidateNativeAbiPath("missing actual phase byte");scratch[i]=b->second;}return scratch;
    }
    U register_after_call(CandidateNativeCallPhase phase,Reg reg)override{
        registers.emplace_back(phase.ordinal,reg);const auto p=snapshots.find(phase.ordinal);if(p==snapshots.end()||!p->second.regs[static_cast<std::size_t>(reg)])throw UnsupportedCandidateNativeAbiPath("missing actual returned GP");return *p->second.regs[static_cast<std::size_t>(reg)];
    }
    U exception_chain_head_at_entry()override{throw UnsupportedCandidateNativeAbiPath("unexpected FS0 entry read");}
    U exception_chain_head_after_call(CandidateNativeCallPhase)override{throw UnsupportedCandidateNativeAbiPath("unexpected returned FS0 read");}
};
struct Common final:CandidateEntryCollectionEffects{
    U peb=0x7000;int peb_reads=0;int frame_reads=0;
    CandidateCollectionCallFrame frame_for_call(U,U,U)override{++frame_reads;throw UnsupportedCandidateNativeAbiPath("native entry cannot invent frame binding");}
    U peb_object()override{++peb_reads;return peb;}
    U thread_epoch(U)override{throw UnsupportedCandidateNativeAbiPath("unexpected epoch");}
    U actor_index_virtual28(U)override{throw UnsupportedCandidateNativeAbiPath("unexpected actor index");}
    U integer_virtual34(U)override{throw UnsupportedCandidateNativeAbiPath("unexpected integer34");}
    U float_virtual30_return_bits(U)override{throw UnsupportedCandidateNativeAbiPath("unexpected float30");}
    U context_41343b20(U)override{throw UnsupportedCandidateNativeAbiPath("context policy fallback");}
    U history_index_413341e0(U,U)override{throw UnsupportedCandidateNativeAbiPath("index policy fallback");}
    U history_4135f0e0(U,U)override{throw UnsupportedCandidateNativeAbiPath("lookup policy fallback");}
    U fallback_414f2d80_eax()override{throw UnsupportedCandidateNativeAbiPath("unexpected fallback");}
    void format_41bc0660(U,U,U,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected format");}
    void fill_4200cf20(U,std::uint8_t,U)override{throw UnsupportedCandidateNativeAbiPath("unexpected fill");}
};
struct Operands final:WrapperInstructionOperands{
    bool missing=false;int calls=0;U value=0x8000;
    U instruction_operand_word(U cell)override{++calls;check(cell==0x4133428C,"wrong wrapper operand cell");if(missing)throw UnsupportedCandidateNativeAbiPath("missing runtime operand");return value;}
};
struct Effects final:CandidateContextHistoryNativeEffects{
    int calls=0;std::function<U(U,U,U,const Context&)> action;
    U engine_integer_virtual30_from_target(U receiver,U table,U target,const Context&context)override{++calls;return action(receiver,table,target,context);}
};
struct Fixture{
    Backing backing;Inputs inputs;Common common;Operands operands;Effects effects;
    CandidateNativeAbiState abi;Call call{};U stack=0,delta=0,target=0,result=5;
    std::array<std::optional<U>,8> returned{};std::function<void(const Context&)> before_return;
    Fixture(bool incoming=true):abi(backing,{0x1000,0x5000,"authored all reached CPU stack storage including alternate return frame"},inputs,81){
        abi.define_register(Reg::Esp,0x2000);
        if(incoming){abi.define_register(Reg::Edi,0xD1D1D1D1);abi.define_register(Reg::Esi,0x51515151);}
        effects.action=[this](U receiver,U table,U function,const Context&context){
            check(receiver==operands.value,"engine receiver was rederived");check(table==backing.get(receiver),"engine table was rederived");
            check(context.call.instruction==0x413342B8&&context.call.return_eip==0x413342BB,"engine CALL identity/size changed");
            check(context.call.entry_esp==stack-4,"engine CALL physical ESP changed");
            check(decode(context.storage.read_bytes(context.call.entry_esp,4))==0x413342BB,"engine did not observe own known return word");
            check(function!=0,"engine target was fabricated zero");
            if(before_return)before_return(context);
            inputs.snapshots[context.call.phase.ordinal]={backing.data,returned};return result;
        };
    }
    void index(U delta_value=9,U target_value=1){
        delta=delta_value;target=target_value;abi.push_word(target);abi.push_word(delta);call=abi.begin_call(0x41478602,5);stack=call.entry_esp-0x14;
        backing.put(0x42262700,0xA6A6CC11);backing.put(0x424B1C98,0x6000);
        backing.data[0x6000+target*0x44+8]=1;backing.data[0x6000+target*0x44+9]=1;
        returned[static_cast<std::size_t>(Reg::Esp)]=stack;returned[static_cast<std::size_t>(Reg::Edi)]=target;returned[static_cast<std::size_t>(Reg::Esi)]=delta;
        backing.events.clear();
    }
    void slow(){
        backing.data[0x6000+target*0x44+8]=0;backing.erase(0x6000+target*0x44+9,1);
        backing.put(common.peb+0xA8,32);for(U off:{0xA4U,0xB8U,0xBCU,0x64U})backing.put(common.peb+off,0);
        backing.put(operands.value,0x8100);backing.put(0x8130,0xBEEFF00D);
    }
    void run(){adjust_candidate_history_index_with_abi_baseline_ordinary(call,abi,common,effects,operands);}
};
void context_leaf(){
    for(U value:{0U,64U,65U,0xFFFFFFFFU}){
        Fixture f(false);f.abi.push_word(value);const auto call=f.abi.begin_call(0x414785C7,5);
        if(value<=64)f.backing.put(0x424F45B0+value*4,0x12340000+value);
        f.backing.protect(call.entry_esp,8);
        candidate_context_with_abi_ordinary(call,f.abi);
        check(f.abi.reg(Reg::Ecx).read()==value,"context ECX did not retain actual argument");
        check(f.abi.reg(Reg::Eax).read()==(value<=64?0x12340000+value:0),"context unsigned guard/table result changed");
        check(f.abi.reg(Reg::Esp).read()==0x1FFC,"context plain RET incorrectly consumed argument");
        check(f.inputs.registers.empty()&&f.inputs.stack_reads.empty(),"closed context requested opaque inputs");
    }
    Fixture missing(false);missing.abi.push_word(2);const auto call=missing.abi.begin_call(0x414785C7,5);missing.abi.define_register(Reg::Eax,0xDEADBEEF);missing.backing.erase(call.entry_esp+4,4);
    rejected([&]{candidate_context_with_abi_ordinary(call,missing.abi);},"context invented missing argument overlay");
    check(missing.abi.reg(Reg::Eax).read()==0xDEADBEEF,"missing context arg executed later XOR EAX");
    Fixture table(false);table.abi.push_word(4);const auto tc=table.abi.begin_call(0x414785C7,5);
    rejected([&]{candidate_context_with_abi_ordinary(tc,table.abi);},"context table read used fallback token");
    check(table.abi.reg(Reg::Eax).read()==0&&table.abi.reg(Reg::Ecx).read()==4,"missing context table lost completed prefix");
    Fixture corrupt(false);corrupt.abi.push_word(1);const auto cc=corrupt.abi.begin_call(0x414785C7,5);corrupt.backing.put(0x424F45B4,0xCAFEBABE);corrupt.backing.put(cc.entry_esp,0xBAD);
    rejected([&]{candidate_context_with_abi_ordinary(cc,corrupt.abi);},"context corrupted RET silently continued");
    check(corrupt.abi.reg(Reg::Eax).read()==0xCAFEBABE&&corrupt.abi.reg(Reg::Esp).read()==cc.entry_esp,"context RET failure discarded loaded result/prefix");
    Fixture mismatch(false);mismatch.abi.push_word(65);const auto mc=mismatch.abi.begin_call(0x414785C7,5);mismatch.abi.reg(Reg::Esp)+=4;
    rejected([&]{candidate_context_with_abi_ordinary(mc,mismatch.abi);},"context accepted invented physical entry frame");
}
void fast_paths_and_saved_aliases(){
    for(U flag9:{0U,1U,255U}){
        Fixture f;f.index();f.backing.data[0x6000+0x44+9]=static_cast<std::uint8_t>(flag9);f.backing.protect(f.stack+0x18,8);
        f.run();check(f.abi.reg(Reg::Eax).read()==9-U(flag9==0),"fast flag9 decrement changed");
        check(f.abi.reg(Reg::Esi).read()==0x51515151&&f.abi.reg(Reg::Edi).read()==0xD1D1D1D1,"index did not restore actual saved SI/DI");
        check(f.abi.reg(Reg::Esp).read()==f.call.entry_esp+4,"index plain RET consumed two caller arguments");
        check(f.common.peb_reads==0&&f.common.frame_reads==0&&f.operands.calls==0&&f.effects.calls==0,"fast index consumed unrelated bindings");
        check(f.backing.get(f.stack+8)==(0xA6A6CC11^f.stack),"index cookie was not source-written");
        check(f.backing.get(f.stack-4)==0x413342D2,"closed cookie CALL return word absent");
        check(f.inputs.registers.empty()&&f.inputs.stack_reads.empty(),"closed fast index used actual opaque snapshots");
    }
    Fixture alias;alias.abi.define_register(Reg::Esi,0xABCD0001);alias.index();
    const U owner=alias.stack+0xC-0x44-8;alias.backing.put(0x424B1C98,owner);
    alias.run();check(alias.abi.reg(Reg::Eax).read()==8,"owner flags did not observe prologue saved-SI bytes");
    check(alias.abi.reg(Reg::Esi).read()==0xABCD0001,"saved-SI alias lost actual POP data");
    Fixture cookie_alias;cookie_alias.index();const U base=cookie_alias.stack-0x50;cookie_alias.backing.put(0x424B1C98,base);cookie_alias.backing.data[cookie_alias.stack-4]=1;cookie_alias.backing.data[cookie_alias.stack-3]=0;
    cookie_alias.run();check(cookie_alias.abi.reg(Reg::Eax).read()==8,"first no-opaque cookie alias result changed");
    check(cookie_alias.backing.data[cookie_alias.stack-4]==0xD2&&cookie_alias.backing.data[cookie_alias.stack-3]==0x42,"closed cookie return did not alter aliased flags");
    cookie_alias.abi.reg(Reg::Esp)+=8;cookie_alias.abi.push_word(1);cookie_alias.abi.push_word(9);const auto next=cookie_alias.abi.begin_call(0x41478602,5);
    adjust_candidate_history_index_with_abi_baseline_ordinary(next,cookie_alias.abi,cookie_alias.common,cookie_alias.effects,cookie_alias.operands);
    check(cookie_alias.abi.reg(Reg::Eax).read()==9,"second alias call ignored preceding cookie CALL bytes");
}
void slow_returned_state_and_target_order(){
    Fixture ordinary;ordinary.index();ordinary.slow();ordinary.result=0;
    ordinary.run();check(ordinary.abi.reg(Reg::Eax).read()==9,"signed less engine result used wrong decrement");
    check(ordinary.effects.calls==1&&ordinary.common.peb_reads==1&&ordinary.common.frame_reads==0&&ordinary.operands.calls==1,"slow helper route substituted binding/policy");
    check(ordinary.backing.get(ordinary.stack)==32,"source PEB spill omitted");
    check(ordinary.inputs.registers.size()==3&&ordinary.inputs.registers[0].second==Reg::Edi&&ordinary.inputs.registers[1].second==Reg::Esi&&ordinary.inputs.registers[2].second==Reg::Esp,"post-engine GP consumption order changed");
    check(std::none_of(ordinary.inputs.registers.begin(),ordinary.inputs.registers.end(),[](auto r){return r.second==Reg::Eax||r.second==Reg::Ebx;}),"typed integer EAX or identity ROR demanded unrelated GP input");
    Fixture shifted;shifted.index(9,1);shifted.slow();shifted.result=60;
    shifted.returned[static_cast<std::size_t>(Reg::Esp)]=0x3000;shifted.returned[static_cast<std::size_t>(Reg::Edi)]=100;shifted.returned[static_cast<std::size_t>(Reg::Esi)]=50;
    shifted.before_return=[&](const Context& c){
        for(auto [token,value]:std::array<std::pair<U,U>,4>{{{0x3008,0xA6A6CC11^0x3000},{0x300C,0x11112222},{0x3010,0x33334444},{0x3014,shifted.call.return_eip}}}){const auto b=encode(value);c.storage.write_bytes(token,b);}
    };
    shifted.run();check(shifted.abi.reg(Reg::Eax).read()==50,"slow helper used pre-call target/delta rather than returned DI/SI");
    check(shifted.abi.reg(Reg::Esi).read()==0x11112222&&shifted.abi.reg(Reg::Edi).read()==0x33334444,"shifted ESP did not control POP cells");
    check(shifted.abi.reg(Reg::Esp).read()==0x3018,"shifted ESP did not control actual RET");
    check(shifted.backing.get(0x2FFC)==0x413342D2,"cookie CALL did not use actual returned ESP");
    check(shifted.inputs.stack_reads.size()==4&&std::get<1>(shifted.inputs.stack_reads[0])==0x3008&&std::get<1>(shifted.inputs.stack_reads[3])==0x3014,"returned stack reads used initial frame/old RET assumption");
    Fixture target_alias;target_alias.index();target_alias.slow();target_alias.backing.put(target_alias.operands.value,target_alias.stack-0x34);target_alias.backing.put(target_alias.stack-4,0xFACE1234);
    target_alias.effects.action=[&](U receiver,U table,U target,const Context& c){
        check(receiver==target_alias.operands.value&&table==target_alias.stack-0x34&&target==0xFACE1234,"implicit target was read after its own CALL overwrite");
        check(decode(c.storage.read_bytes(target_alias.stack-4,4))==0x413342BB,"target alias did not receive own CALL return bytes");
        target_alias.inputs.snapshots[c.call.phase.ordinal]={target_alias.backing.data,target_alias.returned};return 4U;
    };
    target_alias.run();check(target_alias.abi.reg(Reg::Eax).read()==8,"target-alias normal engine result changed");
}
void missing_prefixes_and_readonly(){
    Fixture di_missing(false);di_missing.index();const auto di_events=di_missing.backing.events.size();
    rejected([&]{di_missing.run();},"unbound incoming DI was replaced with initial zero");
    check(di_missing.abi.reg(Reg::Esp).read()==di_missing.call.entry_esp&&di_missing.backing.events.size()==di_events,"missing DI performed its PUSH first");
    Fixture si_missing(false);si_missing.abi.define_register(Reg::Edi,0x12345678);si_missing.index();
    rejected([&]{si_missing.run();},"unbound incoming SI was guessed");
    check(si_missing.abi.reg(Reg::Esp).read()==si_missing.call.entry_esp-4&&si_missing.backing.get(si_missing.call.entry_esp-4)==0x12345678,"missing SI lost completed DI PUSH");
    Fixture readonly;readonly.index();readonly.backing.protect(readonly.call.entry_esp-4,4);
    rejected([&]{readonly.run();},"readonly DI PUSH silently completed");
    check(readonly.abi.reg(Reg::Esp).read()==readonly.call.entry_esp,"failed DI write invented physical ESP update");
    for(U off:{0x1CU,0x18U}){
        Fixture f;f.index();f.backing.erase(f.stack+off,4);rejected([&]{f.run();},"missing native argument was overlaid");
        check(f.abi.reg(Reg::Esp).read()==f.stack,"missing argument discarded native prologue");
        check(!f.backing.data.count(f.stack+8),"missing argument initialized later cookie local");
        check(f.abi.reg(Reg::Edi).read()==(off==0x18?1U:0xD1D1D1D1U),"argument target/delta read order changed");
    }
    Fixture cookie_store;cookie_store.index();cookie_store.backing.protect(cookie_store.stack+8,4);
    rejected([&]{cookie_store.run();},"readonly cookie spill silently completed");
    check(cookie_store.abi.reg(Reg::Eax).read()==(0xA6A6CC11^cookie_store.stack)&&cookie_store.abi.reg(Reg::Esp).read()==cookie_store.stack,"failed cookie spill lost actual register prefix");
    Fixture bad_peb;bad_peb.index();bad_peb.slow();bad_peb.backing.put(bad_peb.common.peb+0xA8,33);
    rejected([&]{bad_peb.run();},"bad PEB guard silently continued");
    check(bad_peb.backing.get(bad_peb.stack)==32&&bad_peb.abi.reg(Reg::Eax).read()==32&&bad_peb.abi.reg(Reg::Ecx).read()==33,"bad PEB guard lost literal instruction/register stores");
    check(bad_peb.operands.calls==0&&bad_peb.effects.calls==0,"bad PEB guard reached later dependencies");
    Fixture operand;operand.index();operand.slow();operand.operands.missing=true;
    rejected([&]{operand.run();},"missing wrapper MOV used raw literal fallback");
    check(operand.backing.get(operand.stack)==32&&operand.abi.reg(Reg::Eax).read()==32&&operand.effects.calls==0,"missing runtime operand changed completed prefix");
    Fixture thrown;thrown.index();thrown.slow();thrown.before_return=[&](const Context& c){const auto b=encode(0xEFFECCAA);c.storage.write_bytes(thrown.stack+4,b);throw UnsupportedCandidateNativeAbiPath("actual engine throw");};
    rejected([&]{thrown.run();},"actual engine throw was converted to success");
    check(thrown.backing.get(thrown.stack+4)==0xEFFECCAA&&thrown.backing.get(thrown.stack-4)==0x413342BB,"actual engine throw lost completed storage/CALL prefix");
    rejected([&]{(void)thrown.abi.reg(Reg::Esp).read();},"actual engine throw left uncertain GP state usable");
    Fixture wrong;wrong.index();auto forged=wrong.call;forged.return_eip^=1;
    rejected([&]{adjust_candidate_history_index_with_abi_baseline_ordinary(forged,wrong.abi,wrong.common,wrong.effects,wrong.operands);},"forged issued entry accepted");
    check(wrong.abi.reg(Reg::Esp).read()==wrong.call.entry_esp,"forged entry wrote prologue");
}
void missing_returns_cookies_and_corruption(){
    for(Reg absent:{Reg::Edi,Reg::Esi,Reg::Esp}){
        Fixture f;f.index();f.slow();f.result=5;f.returned[static_cast<std::size_t>(absent)].reset();
        rejected([&]{f.run();},"missing returned GP silently used old pre-call value");
        check(f.inputs.registers.back().second==absent,"missing returned GP failed at wrong native consumer");
        check(f.backing.get(f.stack-4)==0x413342BB,"missing returned GP reached cookie CALL");
        if(absent==Reg::Edi)check(f.abi.reg(Reg::Eax).read()==5,"typed integer EAX not installed before missing EDI compare");
        if(absent==Reg::Esp)check(f.abi.reg(Reg::Esi).read()==8,"missing ESP happened before completed returned-ESI subtraction");
    }
    Fixture local;local.index();local.slow();local.before_return=[&](const Context&){local.backing.erase(local.stack+8,4);};
    rejected([&]{local.run();},"missing returned cookie bytes used old local seed");
    check(local.abi.reg(Reg::Esi).read()==8&&local.backing.get(local.stack-4)==0x413342BB,"missing cookie input lost preceding arithmetic or reached later CALL");
    Fixture fresh;fresh.index();fresh.slow();fresh.before_return=[&](const Context& c){const auto b=encode(0x55);c.storage.write_bytes(0x42262700,b);};
    rejected([&]{fresh.run();},"cookie comparator reused initial global instead of fresh value");
    check(fresh.backing.get(fresh.stack-4)==0x413342D2&&fresh.abi.reg(Reg::Esp).read()==fresh.stack-4,"cookie failure did not retain its actual CALL prefix");
    check(fresh.abi.reg(Reg::Eax).read()==1&&fresh.abi.reg(Reg::Esi).read()==8,"closed cookie fabricated Boolean EAX or executed later MOV EAX,ESI");
    Fixture corrupt;corrupt.index();corrupt.slow();corrupt.before_return=[&](const Context& c){const auto b=encode(0xBADF00D);c.storage.write_bytes(corrupt.stack+0x14,b);};
    rejected([&]{corrupt.run();},"corrupted index parent RET silently continued");
    check(corrupt.abi.reg(Reg::Eax).read()==8&&corrupt.abi.reg(Reg::Esi).read()==0x51515151&&corrupt.abi.reg(Reg::Edi).read()==0xD1D1D1D1,"parent RET corruption discarded completed result/POPs");
    check(corrupt.abi.reg(Reg::Esp).read()==corrupt.stack+0x14,"parent RET corruption invented cleanup");
    Fixture readonly;readonly.index();readonly.slow();readonly.before_return=[&](const Context&){readonly.backing.protect(readonly.stack-4,4);};
    rejected([&]{readonly.run();},"readonly cookie CALL cell silently completed");
    check(readonly.abi.reg(Reg::Esp).read()==readonly.stack&&readonly.abi.reg(Reg::Esi).read()==8,"readonly cookie return cell invented PUSH/POPs");
}
} // namespace
int main(){
    static_assert(sizeof(void*)==4,"authored x86 context/history tests");
    try{context_leaf();fast_paths_and_saved_aliases();slow_returned_state_and_target_order();missing_prefixes_and_readonly();missing_returns_cookies_and_corruption();
        std::cout<<"candidate native context/history: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"after "<<checks<<": "<<e.what()<<'\n';return 1;}
}
