#include "fc/candidate_native_leaf.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <vector>

namespace {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Abi=fc::CandidateNativeAbiState;using Call=fc::CandidateNativeCallBoundary;
using Entry=fc::CandidateNativePrimitiveEntry;
unsigned checks{};
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn&& fn,const char* why){bool fail{};try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){fail=true;}check(fail,why);}
U decode(std::span<const std::uint8_t> value){U n=0;for(U i=0;i<value.size();++i)n|=U(value[i])<<(8*i);return n;}
std::array<std::uint8_t,4> encode(U value){return {std::uint8_t(value),std::uint8_t(value>>8),std::uint8_t(value>>16),std::uint8_t(value>>24)};}
struct Event{U token,count;bool write;};
using Blocks=std::map<U,std::vector<std::uint8_t>>;
std::span<std::uint8_t> raw(Blocks& blocks,U token,U count){
    for(auto& [base,bytes]:blocks)if(token>=base&&W(token)-base+count<=bytes.size())return {bytes.data()+token-base,count};
    throw fc::UnsupportedCandidateNativeAbiPath("authored missing leaf storage");
}
struct Storage final:fc::CandidateStorageEffects{
    Blocks blocks{{0xF000,std::vector<std::uint8_t>(0x10000,0xA5)}, {0x20000,std::vector<std::uint8_t>(0x20000,0)},
        {0x42508430,std::vector<std::uint8_t>(4,0)},{0x42501CA4,std::vector<std::uint8_t>(4,0)},
        {0x42241C4C,std::vector<std::uint8_t>(4,0)},{0x42074868,std::vector<std::uint8_t>(16,0)}};
    std::vector<Event> events;std::optional<U> missing,short_read;
    std::span<std::uint8_t> bind_bytes(U,U)override{throw std::runtime_error("leaf fixture forbids legacy mutable binding");}
    std::span<const std::uint8_t> read_bytes(U token,U count)override{
        events.push_back({token,count,false});if(missing==token)throw fc::UnsupportedCandidateNativeAbiPath("authored missing leaf operand");
        auto b=raw(blocks,token,count);return short_read==token?b.first(count-1):b;
    }
    void write_bytes(U token,std::span<const std::uint8_t> value)override{
        events.push_back({token,static_cast<U>(value.size()),true});auto b=raw(blocks,token,static_cast<U>(value.size()));std::copy(value.begin(),value.end(),b.begin());
    }
    void put(U token,U value){const auto b=encode(value);auto to=raw(blocks,token,4);std::copy(b.begin(),b.end(),to.begin());}
    U get(U token){return decode(raw(blocks,token,4));}
    U allocate_41da7b7c(U)override{throw std::runtime_error("unused allocation");}
    void copy_4200c9a0(U,U,U)override{throw std::runtime_error("unused copy");}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unused dispose");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unused aligned dispose");}
};
struct Snapshot{Blocks blocks;std::array<std::optional<U>,8> gp;};
struct Inputs final:fc::CandidateNativeAbiInputs{
    std::map<W,Snapshot> phases;std::vector<std::pair<W,R>> queries;
    U register_after_call(fc::CandidateNativeCallPhase phase,R reg)override{
        queries.emplace_back(phase.ordinal,reg);auto value=phases.at(phase.ordinal).gp[static_cast<U>(reg)];
        if(!value)throw fc::UnsupportedCandidateNativeAbiPath("authored missing returned leaf GP");return *value;
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count)override{
        return raw(phases.at(phase.ordinal).blocks,token,count);
    }
    U exception_chain_head_at_entry()override{throw std::runtime_error("unused leaf FS0");}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{throw std::runtime_error("unused returned leaf FS0");}
};
struct Effects final:fc::CandidateNativeLeafEffects{
    std::function<U(const Entry&,U,U)> action;
    U integer_virtual34_from_target(const Entry& e,U table,U target)override{return action(e,table,target);}
};
struct Fixture{
    static constexpr U S=0x10000,E=0x20000,T=0x21000;
    Storage memory;Inputs inputs;Abi abi;Effects effects;Call call{};unsigned calls{};U result=0;
    std::function<void(const Entry&)> hook;
    explicit Fixture(W identity=900):abi(memory,{0xF000,0x11000,"authored complete reached leaf stack"},inputs,identity){
        for(U n=0;n<4;++n)memory.put(0x42074868+4*n,std::array<U,4>{0x413F45E3,0x413F45FB,0x413F4607,0x413F4603}[n]);
        memory.put(E,T);memory.put(T+0x34,0xCAFE0034);
        effects.action=[&](const Entry& entry,U table,U target){
            ++calls;const auto nested=entry.native().call;
            check(nested.instruction==0x41B8AD9C||nested.instruction==0x413F6DBC,"leaf called wrong actual virtual site");
            check(table==memory.get(E)&&target==0xCAFE0034,"leaf did not capture actual table/target");
            check(entry.reg(R::Ecx).read()==E&&entry.reg(R::Eax).read()==table,"generic leaf entry has wrong incoming GP values");
            check(decode(entry.stack_bytes(nested.entry_esp,4))==nested.return_eip,"actual leaf primitive sees wrong CALL word");
            if(hook)hook(entry);
            Snapshot snapshot{};snapshot.blocks=memory.blocks;snapshot.gp[static_cast<U>(R::Esp)]=nested.pre_call_esp;
            inputs.phases.emplace(nested.phase.ordinal,std::move(snapshot));return result;
        };
    }
    void enter(){abi.define_register(R::Esp,S+4);call=abi.begin_call(0x414785F0,5);check(call.entry_esp==S,"authored leaf entry CALL layout");}
    void suppressed(){fc::candidate_history_suppressed_with_abi_ordinary(call,abi,effects);}
    void fast(){fc::candidate_population_fast_gate_with_abi_ordinary(call,abi,effects);}
    void geometry(){fc::candidate_entry_geometry_with_abi_ordinary(call,abi);}
    void classifier(){fc::candidate_context_float_classification_with_abi_ordinary(call,abi);}
    void return_sp(U args=0){check(abi.reg(R::Esp).read()==S+4+args,"leaf actual physical RET/cleanup differs");}
    void classify_setup(U bits,U pointer=E){abi.define_register(R::Ebp,0xB1B17F80);abi.define_register(R::Esi,0x7FC01234);memory.put(pointer,bits);memory.put(S+4,pointer);}
};
void suppression_and_fast(){
    {Fixture f;f.enter();f.suppressed();check(f.calls==0&&f.abi.reg(R::Eax).read()==0,"null suppression did not define full zero");f.return_sp();}
    for(U value:{0u,1u,0x12340000u,0xABCDEF80u}){
        Fixture f;f.memory.put(0x42508430,Fixture::E);f.result=value;f.enter();f.suppressed();
        check(f.calls==1&&f.abi.reg(R::Eax).read()==((value&0xFFFFFF00u)|U(value!=0)),"suppression SETNE lost returned upper EAX bits");
        f.return_sp();check(f.inputs.queries.size()==1&&f.inputs.queries[0].second==R::Esp,"suppression acquired unused returned GP data");
    }
    for(U global:{0u,0x12340000u})for(bool known:{false,true}){
        Fixture f;f.memory.put(0x42241C4C,global);if(known)f.abi.define_register(R::Eax,0xAABBCCDD);f.enter();f.fast();
        check(f.calls==0&&f.abi.reg(R::Eax).read_masked(0xFF)==U(global==0),"null fast gate AL differs");
        if(known)check(f.abi.reg(R::Eax).read()==(0xAABBCC00u|U(global==0)),"null fast SETE lost preserved incoming upper EAX");
        else rejected([&]{(void)f.abi.reg(R::Eax).read_masked(0xFFFFFF00);},"null fast gate invented unbound incoming upper EAX");
        f.return_sp();check(f.inputs.queries.empty(),"null fast path acquired opaque inputs");
    }
    {Fixture f;f.memory.put(0x42501CA4,Fixture::E);f.result=1;f.memory.missing=0x42241C4C;f.enter();f.fast();
        check(f.abi.reg(R::Eax).read()==0&&f.calls==1,"nonzero virtual result failed to skip late global");f.return_sp();}
    {Fixture f;f.memory.put(0x42501CA4,Fixture::E);f.memory.put(0x42241C4C,1);f.hook=[](const Entry& e){const auto b=encode(0);e.native().storage.write_bytes(0x42241C4C,b);};
        f.enter();f.fast();check(f.abi.reg(R::Eax).read()==1,"fast gate used pre-call cached late global");f.return_sp();}
}
void primitive_aliases_and_failures(){
    {Fixture f;f.memory.put(0x42508430,Fixture::E);f.memory.put(Fixture::E,Fixture::S-0x38);f.memory.put(Fixture::S-4,0xCAFE0034);f.result=0xAABB0000;
        f.enter();f.suppressed();check(f.abi.reg(R::Eax).read()==0xAABB0001&&f.memory.get(Fixture::S-4)==0x41B8AD9F,"implicit virtual target/CALL-cell alias order differs");}
    {Fixture f;f.memory.put(0x42508430,Fixture::E);constexpr U shifted=Fixture::S+0x100;f.result=7;
        f.effects.action=[&](const Entry& e,U,U){++f.calls;f.memory.put(shifted,f.call.return_eip);Snapshot s{};s.blocks=f.memory.blocks;s.gp[static_cast<U>(R::Esp)]=shifted;f.inputs.phases.emplace(e.native().call.phase.ordinal,std::move(s));return f.result;};
        f.enter();f.suppressed();check(f.abi.reg(R::Esp).read()==shifted+4&&f.abi.reg(R::Eax).read()==1,"suppression ignored actual returned physical ESP/RET");}
    {Fixture f;f.memory.put(0x42508430,Fixture::E);f.hook=[](const Entry& e){const auto b=encode(0xDEADBEEF);e.native().storage.write_bytes(Fixture::S,b);};
        f.enter();rejected([&]{f.suppressed();},"corrupt leaf RET continued");check(f.abi.reg(R::Esp).read()==Fixture::S&&f.abi.reg(R::Eax).read()==0,"corrupt RET lost completed post-call SETNE prefix");}
    {Fixture f;f.memory.put(0x42508430,Fixture::E);f.hook=[](const Entry& e){const auto b=encode(0x12345678);e.native().storage.write_bytes(Fixture::E+8,b);throw fc::UnsupportedCandidateNativeAbiPath("authored actual leaf throw");};
        f.enter();rejected([&]{f.suppressed();},"actual primitive throw disappeared");check(f.memory.get(Fixture::E+8)==0x12345678&&f.memory.get(Fixture::S-4)==0x41B8AD9F,"throw rolled back actual backing/CALL prefix");
        rejected([&]{(void)f.abi.reg(R::Esp).read();},"actual leaf throw did not poison uncertain ABI");}
    {Fixture f;f.memory.put(0x42508430,Fixture::E);f.memory.short_read=Fixture::T+0x34;f.enter();rejected([&]{f.suppressed();},"short target was padded");
        check(f.calls==0&&f.abi.reg(R::Esp).read()==Fixture::S&&f.memory.get(Fixture::S-4)==0xA5A5A5A5,"missing target created a fake CALL prefix");}
}
void geometry_paths_and_aliases(){
    struct Case{U flags,option,selector,offset;};
    const Case cases[]={{0,0,0,0xC0},{0x40,1,0,0x60C0},{0x20,0,0,0xC0},{0x20,0,1,0x30C0},
        {0x20,0,2,0x18C0},{0x20,0,3,0x18C0},{0xA0,0,3,0x48C0},{0x20,0,0xFFFFFFFF,0xC0},{0xFF,1,1,0x60C0}};
    for(const auto& c:cases){
        Fixture f;f.abi.define_register(R::Ecx,Fixture::E);f.memory.put(Fixture::E+0xB0,c.flags);f.memory.put(Fixture::S+4,c.selector);f.memory.put(Fixture::S+8,c.option);
        const bool selector_used=!(c.option==1&&(c.flags&0x40))&&(c.flags&0x20);
        if(!selector_used)f.memory.missing=Fixture::S+4;
        f.enter();f.geometry();check(f.abi.reg(R::Eax).read()==Fixture::E+c.offset&&f.abi.reg(R::Ecx).read()==c.flags,"geometry branch/raw returned GP differs");f.return_sp(8);
        check(f.memory.get(Fixture::S-4)==0xA5A5A5A5,"geometry internal JMP wrote an extra CALL word");
        std::vector<U> reads;for(const auto& e:f.memory.events)if(!e.write)reads.push_back(e.token);
        std::vector<U> expected{Fixture::E+0xB0,Fixture::S+8};
        if(selector_used){expected.push_back(Fixture::S+4);if(c.selector<=3)expected.push_back(0x42074868+c.selector*4);}
        expected.push_back(Fixture::S);check(reads==expected,"geometry flags/option/selector/table/RET read order differs");
    }
    {Fixture f;f.abi.define_register(R::Ecx,Fixture::E);f.memory.put(Fixture::E+0xB0,0x20);f.memory.put(Fixture::S+4,1);f.memory.put(Fixture::S+8,0);f.memory.put(0x4207486C,0x413F45DB);
        f.enter();f.geometry();check(f.abi.reg(R::Eax).read()==Fixture::E,"geometry ignored actual closed-CFG table target");f.return_sp(8);}
    {Fixture f;constexpr U entry=Fixture::S+8-0xB0;f.abi.define_register(R::Ecx,entry);f.memory.put(Fixture::S+8,1);f.memory.missing=Fixture::S+4;
        f.enter();f.geometry();check(f.abi.reg(R::Eax).read()==entry+0xC0&&f.abi.reg(R::Ecx).read()==1,"geometry coherent option/flags alias differs");}
    for(U missing:{Fixture::E+0xB0,Fixture::S+8,Fixture::S+4,0x4207486Cu,Fixture::S}){
        Fixture f;f.abi.define_register(R::Ecx,Fixture::E);f.memory.put(Fixture::E+0xB0,0x20);f.memory.put(Fixture::S+4,1);f.memory.put(Fixture::S+8,0);f.enter();f.memory.missing=missing;
        rejected([&]{f.geometry();},"missing geometry operand/RET did not fail");check(f.abi.reg(R::Esp).read()==Fixture::S,"missing geometry operand invented cleanup");
        if(missing==Fixture::S)check(f.abi.reg(R::Eax).read()==Fixture::E+0x30C0,"missing RET lost completed geometry ADD");
    }
    {Fixture f;f.abi.define_register(R::Ecx,Fixture::E);f.memory.put(Fixture::E+0xB0,0x20);f.memory.put(Fixture::S+4,2);f.memory.put(Fixture::S+8,0);f.memory.put(0x42074870,0xDEADBEEF);
        f.enter();rejected([&]{f.geometry();},"unknown geometry JMP target accepted");check(f.abi.reg(R::Eax).read()==Fixture::E&&f.abi.reg(R::Edx).read()==2,"unknown JMP lost earlier native GP state");}
}
void classifier_paths_and_prefixes(){
    const std::pair<U,U> cases[]={{0,0},{0x80000000,0},{0x7F800000,1},{0xFF800000,1},{0x7FC01234,2},
        {0x7F800001,2},{0x3F800000,0xFFFFFFFF},{1,0xFFFFFFFE},{0x10000,0xFFFFFFFE}};
    for(const auto& [value,expected]:cases){
        Fixture f;f.classify_setup(value);f.enter();f.classifier();check(f.abi.reg(R::Eax).read()==expected,"full native classifier code differs");
        check(f.abi.reg(R::Ebp).read()==0xB1B17F80&&f.abi.reg(R::Esi).read()==0x7FC01234,"classifier native saved-register restore differs");f.return_sp();
        if(expected==2)check(f.memory.get(Fixture::S-8)==2,"NaN classifier omitted actual PUSH2 overwrite");
    }
    {Fixture f;f.classify_setup(0x3F800000);f.memory.missing=Fixture::E;f.enter();f.classifier();check(f.abi.reg(R::Eax).read()==0xFFFFFFFF,"normal classifier unnecessarily acquired low WORD");}
    {Fixture f;f.classify_setup(0x7FC00000);f.memory.missing=Fixture::E;f.enter();f.classifier();check(f.abi.reg(R::Eax).read()==2,"high-mantissa NaN unnecessarily acquired low WORD");}
    {Fixture f;f.classify_setup(0);f.memory.put(Fixture::S+4,Fixture::S-8);f.enter();f.classifier();
        check(f.abi.reg(R::Eax).read()==2&&f.abi.reg(R::Esi).read()==0x7FC01234&&f.memory.get(Fixture::S-8)==2,"saved-SI/input alias or NaN POP interleaving differs");
        const auto high=std::find_if(f.memory.events.begin(),f.memory.events.end(),[](const Event& e){return !e.write&&e.token==Fixture::S-6&&e.count==2;});
        const auto pop=std::find_if(high,f.memory.events.end(),[](const Event& e){return !e.write&&e.token==Fixture::S-8&&e.count==4;});
        const auto push=std::find_if(pop,f.memory.events.end(),[](const Event& e){return e.write&&e.token==Fixture::S-8;});
        check(high!=f.memory.events.end()&&pop!=f.memory.events.end()&&push!=f.memory.events.end(),"classifier did not read high WORD then POP SI then PUSH2");}
    {Fixture f;f.classify_setup(0x7F800000);f.memory.missing=Fixture::E+2;f.enter();rejected([&]{f.classifier();},"missing high WORD did not fail");
        check(f.abi.reg(R::Esp).read()==Fixture::S-8&&f.abi.reg(R::Esi).read()==0x7F80,"missing high WORD lost PUSH SI/SI overwrite prefix");}
    {Fixture f;f.classify_setup(0x7F800000);f.memory.missing=Fixture::E;f.enter();rejected([&]{f.classifier();},"missing required low WORD did not fail");
        check(f.abi.reg(R::Esp).read()==Fixture::S-4&&f.abi.reg(R::Esi).read()==0x7FC01234,"conditional low-WORD read preceded real POP SI");}
    {Fixture f;f.classify_setup(0x7FC00000);f.enter();f.memory.missing=Fixture::S;rejected([&]{f.classifier();},"missing classifier RET did not fail");
        check(f.abi.reg(R::Esp).read()==Fixture::S&&f.abi.reg(R::Ebp).read()==0xB1B17F80&&f.abi.reg(R::Eax).read()==2,"missing classifier RET lost POP BP/NaN result prefix");}
    {Fixture f;f.abi.define_register(R::Ebp,0x12345678);f.memory.put(Fixture::S+4,Fixture::E);f.enter();rejected([&]{f.classifier();},"missing pushed SI was invented");
        check(f.abi.reg(R::Esp).read()==Fixture::S-4&&f.memory.get(Fixture::S-4)==0x12345678,"missing SI consumed later classifier prefix");}
}
void issued_entry_guards(){
    for(U kind=0;kind<4;++kind){Fixture f;f.enter();const auto reads=f.memory.events.size();auto forged=f.call;forged.return_eip+=1;
        rejected([&]{switch(kind){case 0:fc::candidate_history_suppressed_with_abi_ordinary(forged,f.abi,f.effects);break;
            case 1:fc::candidate_population_fast_gate_with_abi_ordinary(forged,f.abi,f.effects);break;
            case 2:fc::candidate_entry_geometry_with_abi_ordinary(forged,f.abi);break;
            default:fc::candidate_context_float_classification_with_abi_ordinary(forged,f.abi);break;}},"forged leaf boundary executed");
        check(f.memory.events.size()==reads&&f.calls==0,"forged leaf boundary acquired data or wrote prefix");}
}
} // namespace
int main(){
    static_assert(sizeof(void*)==4,"authored x86 native leaf tests");
    try{suppression_and_fast();primitive_aliases_and_failures();geometry_paths_and_aliases();classifier_paths_and_prefixes();issued_entry_guards();
        std::cout<<"candidate native leaf cluster: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<"leaf check "<<checks<<": "<<e.what()<<'\n';return 1;}
}
