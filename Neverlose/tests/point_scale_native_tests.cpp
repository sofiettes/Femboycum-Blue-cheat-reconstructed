#include "fc/point_scale_native.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <iostream>
#include <map>
#include <optional>
#include <vector>

namespace {
using U=std::uint32_t;using Byte=std::uint8_t;
using Register=fc::CandidateNativeRegister;
using Call=fc::CandidateNativeCallBoundary;
std::size_t checks{};
void check(bool yes,const char* why){++checks;if(!yes)throw std::runtime_error(why);}
template<class F>void fails(F&& function){bool caught{};try{function();}catch(const std::exception&){caught=true;}check(caught,"required reached native failure");}
struct Region {U token;std::vector<Byte> bytes;bool operator==(const Region&)const=default;};
struct Event {bool write;U token,count;std::vector<Byte> value;bool operator==(const Event&)const=default;};
struct Backing final:fc::CandidateStorageEffects {
    std::vector<Region> regions;
    std::vector<Event> events;
    std::optional<std::size_t> reject_event;
    std::optional<U> short_read;
    Backing(){for(const auto [token,count]:std::array<std::pair<U,U>,9>{{
        {0x10000,0x10000},{0x50000,0x1000},{0x60000,0x1000},{0x70000,0x1000},
        {0x41478000,0x1000},{0x4205A000,0x1000},{0x424B0000,0x1000},
        {0x424F4000,0x1000},{0x42500000,0x20000}}})regions.push_back({token,std::vector<Byte>(count,0xA5)});}
    std::span<Byte> raw(U token,U count){
        for(auto& r:regions)if(token>=r.token&&std::uint64_t(token)+count<=std::uint64_t(r.token)+r.bytes.size())
            return {r.bytes.data()+token-r.token,count};
        throw std::runtime_error("missing authored bytes");
    }
    void event(Event value){events.push_back(std::move(value));if(reject_event&&events.size()==*reject_event+1)throw std::runtime_error("authored directional access failure");}
    std::span<Byte> bind_bytes(U,U)override{throw std::runtime_error("unexpected legacy mutable bind");}
    std::span<const Byte> read_bytes(U token,U count)override{
        event({false,token,count,{}});auto bytes=raw(token,count);
        return short_read&&*short_read==token&&count?bytes.first(count-1):bytes;
    }
    void write_bytes(U token,std::span<const Byte> value)override{
        event({true,token,static_cast<U>(value.size()),{value.begin(),value.end()}});
        auto out=raw(token,static_cast<U>(value.size()));std::copy(value.begin(),value.end(),out.begin());
    }
    U allocate_41da7b7c(U)override{throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U,U,U)override{throw std::runtime_error("unexpected copy");}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unexpected aligned disposal");}
    void put(U token,U value){auto out=raw(token,4);std::memcpy(out.data(),&value,4);}
    U word(U token){U value;auto in=raw(token,4);std::memcpy(&value,in.data(),4);return value;}
    bool read(U token)const{return std::any_of(events.begin(),events.end(),[&](const Event& e){return !e.write&&e.token==token;});}
    bool wrote(U token)const{return std::any_of(events.begin(),events.end(),[&](const Event& e){return e.write&&e.token==token;});}
};
struct Inputs final:fc::CandidateNativeAbiInputs {
    U gp{},stack{},head{},head_value=0xFACE0001;bool missing_head{};
    std::span<const Byte> stack_bytes_after_call(fc::CandidateNativeCallPhase,U,U)override{++stack;throw std::runtime_error("unexpected opaque stack phase");}
    U register_after_call(fc::CandidateNativeCallPhase,Register)override{++gp;throw std::runtime_error("unexpected opaque GP phase");}
    U exception_chain_head_at_entry()override{++head;if(missing_head)throw std::runtime_error("missing entry FS0");return head_value;}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase)override{throw std::runtime_error("unexpected opaque FS0 phase");}
};
struct Data final:fc::PointScaleNativeData {
    std::map<U,U> arrays{{0x413F7837,0x60000},{0x413F785B,0x60200},{0x413F7BDF,0x60400}};
    std::vector<U> calls;
    U tls_array_word_for_fs2c_load(U instruction)override{calls.push_back(instruction);return arrays.at(instruction);}
};
struct Fixture {
    Backing backing;Inputs inputs;Data data;fc::CandidateNativeAbiState abi;
    U p=0x18000,s=0x17F10;Call call{};
    explicit Fixture(U low=0,fc::CandidateNativeStackBounds bounds={0x10000,0x20000,"authored complete stack extent"})
        :abi(backing,bounds,inputs,0x5343414C45ull){
        p+=low;s=((p-0x14)&~15u)-0xD0;
        abi.define_register(Register::Esp,p);abi.define_register(Register::Ebp,0xB0B0B0B0);
        abi.define_register(Register::Ebx,0xB1B1B1B1);abi.define_register(Register::Esi,0x51515151);
        abi.define_register(Register::Edi,0xD1D1D1D1);abi.define_register(Register::Ecx,0x50000);
        backing.put(0x42501C9C,5);backing.put(0x42518540,2);backing.put(0x42501CA8,0x40);
        backing.put(0x424B03A8,5);backing.put(0x424F4AE8,0x48);
        backing.put(0x42501CB8,5);backing.put(0x42501CB0,0x44);backing.put(0x4205A554,0x3F800000);
        backing.put(0x50040,1);backing.put(0x50044,0x3F000000);backing.put(0x50048,0x70000);
        backing.put(0x70000,0x70100);backing.put(0x7019C,1);
        for(const auto [array,block,epoch]:std::array<std::array<U,3>,3>{{{0x60000,0x60600,10},{0x60200,0x60700,20},{0x60400,0x60800,30}}}){
            backing.put(array+8,block);backing.put(block+8,epoch);
        }
        call=abi.begin_call(0x41478C8E,5);backing.events.clear();
    }
    U run(){return fc::point_scale_fstp32_with_abi_ordinary(call,abi,data);}
};
void complete_paths_and_raw_values(){
    const std::array<U,12> values{0,0x80000000,0x00000001,0x807FFFFF,0x3F000000,0xBF800000,
        0x7F7FFFFF,0x7F800000,0xFF800000,0x7FC12345,0x7FA12345,0xFFA12345};
    for(U path=0;path!=3;++path)for(U value:values){
        Fixture f;f.backing.put(0x50044,value);
        if(path==0)f.backing.put(0x50040,0);
        if(path==2){f.backing.put(0x50048,0);f.backing.put(0x4205A554,value);}
        const U expected=((value&0x7F800000)==0x7F800000&&(value&0x7FFFFF))?value|0x400000:value;
        check(f.run()==expected,"masked FLD/caller FSTP value preserves raw finite/special payload policy");
        check(f.backing.word(f.s+0x8C)==value,"raw MOVSS spill precedes signaling NaN quieting");
        check(f.abi.reg(Register::Eax).read()==f.inputs.head_value,"native EAX is restored FS0 data, never numeric return bits");
        check(f.abi.reg(Register::Esp).read()==f.p&&f.abi.reg(Register::Ebp).read()==0xB0B0B0B0&&
            f.abi.reg(Register::Ebx).read()==0xB1B1B1B1&&f.abi.reg(Register::Esi).read()==0x51515151&&
            f.abi.reg(Register::Edi).read()==0xD1D1D1D1,"literal epilogue restores four saved GP words and plain RET ESP");
        check(f.abi.exception_chain_head()==f.inputs.head_value&&f.inputs.gp==0&&f.inputs.stack==0&&f.inputs.head==1,
            "closed body owns FS0 with no invented opaque GP or stack phase");
        const std::vector<U> expected_calls=path==1?std::vector<U>{0x413F7837,0x413F785B,0x413F7BDF}:std::vector<U>{0x413F7837,0x413F785B};
        check(f.data.calls==expected_calls,"only reached FS2C occurrences acquire actual arrays");
        check(f.backing.read(0x424F4AE8)==(path!=0)&&f.backing.read(0x4205A554)==(path!=0),
            "zero-state path avoids metadata and constant while nonzero paths load them literally");
    }
    for(U kind=0;kind!=3;++kind){
        Fixture f;
        if(kind==0)f.backing.put(0x50048,0);else if(kind==1)f.backing.put(0x70000,0);else f.backing.put(0x7019C,2);
        check(f.run()==0x3F800000,"each metadata admission failure returns actual loaded constant");
        check(!f.backing.read(0x42501CB8)&&!f.backing.read(0x42501CB0)&&f.data.calls.size()==2,
            "metadata early returns consume no scale epoch/property or third TLS occurrence");
        check(f.backing.read(0x70000)==(kind!=0)&&f.backing.read(0x7019C)==(kind==2),"nullable metadata reads are lazy and ordered");
    }
}
void alignment_and_source_frames(){
    for(U low=0;low!=16;++low){
        Fixture f(low);f.backing.put(0x50040,0);check(f.run()==0x3F000000,"every original ESP low nibble follows aligned source");
        check(f.backing.word(f.p-8)==0xB0B0B0B0&&f.backing.word(f.p-0xC)==0xB1B1B1B1&&
            f.backing.word(f.p-0x10)==0xD1D1D1D1&&f.backing.word(f.p-0x14)==0x51515151,
            "PUSH order uses actual physical cells before alignment");
        check(f.backing.word(f.s+0xB8)==f.p-8&&f.backing.word(f.s+0xBC)==f.s&&
            f.backing.word(f.s+0xC0)==f.inputs.head_value&&f.backing.word(f.s+0xC4)==0x41401180&&
            f.backing.word(f.s+0xC8)==0xFFFFFFFF,"literal saved BP/SP and SEH frame fields use derived aligned origin");
    }
}
void branches_constants_and_live_aliases(){
    {Fixture f;f.backing.put(0x50040,0);f.data.arrays.erase(0x413F7BDF);f.backing.put(0x424F4AE8,0);check(f.run()==0x3F000000,"zero state does not require metadata cache or third TLS binding");}
    {Fixture f;f.backing.put(0x42501CA8,0);f.backing.put(0x50000,0);f.backing.put(0x42501CB0,0);check(f.run()==0,"zero state/property offsets are real addresses without invented null-cache guard");}
    {Fixture f;f.backing.put(0x50040,0);f.backing.put(0x42501C9C,0xFFFFFFFF);f.backing.put(0x42501CB8,0xFFFFFFFF);
        f.backing.put(0x60608,0);f.backing.put(0x60708,0);check(f.run()==0x3F000000,"epoch comparisons preserve signed CMP/JG interpretation");}
    {Fixture f;f.abi.define_register(Register::Ecx,f.s+0xB8);f.backing.put(0x42501CA8,0);f.backing.put(0x42501CB0,0);
        f.backing.put(0x42501C9C,5);f.backing.put(0x424F4AE8,4);f.backing.put(f.s+0xB8,0);
        // B8 becomes the physical BP. Metadata cell at BC becomes S, whose
        // first DWORD is authored zero. Both values are real prefix stores.
        f.backing.put(f.s,0);check(f.run()==0x3F800000,"prologue BP/SP stores change aliased actor and metadata route");
        check(f.backing.word(f.s+0xB8)==f.p-8&&f.backing.read(f.s+0xBC)&&f.backing.read(f.s),"aliased loads see completed prologue stores");}
    {Fixture f;f.backing.put(0x50040,0);f.data.arrays[0x413F7837]=f.call.entry_esp-8;
        f.backing.put(f.call.return_eip+8,10);check(f.run()==0x3F000000,"TLS-array alias observes actual source CALL return word");
        check(f.abi.reg(Register::Edx).read()==f.call.entry_esp-8&&f.backing.read(f.call.entry_esp),"actual array GP and stack alias remain visible");}
    {Fixture f;f.backing.put(0x50048,0);f.backing.put(0x4205A554,0xBF800000);check(f.run()==0xBF800000,"default bits come from actual constant storage without hardcoded one fallback");}
}
void missing_successors_preserve_prefix(){
    for(U kind=0;kind!=5;++kind){
        Fixture f;
        if(kind==0)f.backing.put(0x42501C9C,11);
        if(kind==1)f.backing.put(0x424B03A8,21);
        if(kind==2)f.backing.put(0x424F4AE8,0);
        if(kind==3)f.backing.put(0x42501CB8,31);
        if(kind==4){f.backing.put(0x50040,0);f.backing.put(0x42501CB8,21);}
        fails([&]{(void)f.run();});
        check(f.abi.reg(Register::Esp).read()==f.s&&f.abi.exception_chain_head()==f.s+0xC0,
            "unsupported initialized successor leaves reached aligned frame and installed virtual FS0 intact");
        check(f.backing.wrote(f.s+0xC0)&&!f.backing.wrote(f.s+0x8C),"cold path retains completed SEH stores and never reaches numeric spill");
        check(f.data.calls.size()==(kind==0?1u:kind==3?3u:2u),"cold failure consumes only its reached TLS occurrences");
    }
    {Fixture f;f.data.arrays.erase(0x413F785B);fails([&]{(void)f.run();});check(f.abi.reg(Register::Eax).read()==2&&f.abi.exception_chain_head()==f.s+0xC0,"missing TLS binding stops after actual prior source reads without cleanup");}
    {Fixture f;f.inputs.missing_head=true;fails([&]{(void)f.run();});check(f.backing.wrote(f.s+0xC4)&&!f.backing.wrote(f.s+0xC0)&&f.data.calls.empty(),"missing FS0 stops after handler store before chain install/TLS");}
    {Fixture f;f.backing.short_read=f.s+0x8C;fails([&]{(void)f.run();});check(f.backing.word(f.s+0x8C)==0x3F000000&&f.abi.exception_chain_head()==f.inputs.head_value&&f.abi.reg(Register::Esp).read()==f.s,"FLD short read fails after raw spill and FS0 restore before epilogue");}
}
void exact_directional_failure_prefixes(){
    Fixture baseline;const auto initial=baseline.backing.regions;(void)baseline.run();const auto events=baseline.backing.events;
    for(std::size_t stop=0;stop<events.size();++stop){
        Fixture f;check(f.backing.regions==initial,"authored failure scenario starts from identical actual CALL bytes");
        f.backing.reject_event=stop;fails([&]{(void)f.run();});
        check(f.backing.events.size()==stop+1&&std::equal(f.backing.events.begin(),f.backing.events.end(),events.begin()),"directional failure stops at exact reached read/write with no retry or cleanup access");
        Backing expected;expected.regions=initial;
        for(std::size_t i=0;i<stop;++i)if(events[i].write){auto out=expected.raw(events[i].token,events[i].count);std::copy(events[i].value.begin(),events[i].value.end(),out.begin());}
        check(f.backing.regions==expected.regions,"only completed source stores survive each failed directional access");
    }
}
void entry_identity_missing_words_and_return(){
    {Fixture f;f.abi.define_register(Register::Esp,f.p+0x100);fails([&]{(void)f.run();});check(f.backing.events.empty()&&f.data.calls.empty()&&f.inputs.head==0&&f.inputs.gp==0&&f.abi.reg(Register::Esp).read()==f.p+0x100,"mismatched physical entry ESP fails before any callee effect");}
    {Fixture f;auto forged=f.call;forged.return_eip+=1;fails([&]{(void)fc::point_scale_fstp32_with_abi_ordinary(forged,f.abi,f.data);});check(f.backing.events.empty()&&f.data.calls.empty()&&f.inputs.head==0,"forged source CALL fails before any callee effect");}
    {Fixture f;f.backing.put(f.call.entry_esp,0xDEADBEEF);fails([&]{(void)f.run();});check(f.abi.reg(Register::Esp).read()==f.call.entry_esp&&f.abi.reg(Register::Ebp).read()==0xB0B0B0B0&&f.backing.wrote(f.s+0x8C)&&f.abi.exception_chain_head()==f.inputs.head_value,"mismatched physical RET fails only after reached raw spill, FS0 restore and all POPs");}
    {Fixture f(0,{0x17FF4,0x20000,"authored insufficient envelope"});fails([&]{(void)f.run();});check(f.backing.wrote(0x17FF8)&&f.backing.wrote(0x17FF4)&&!f.backing.wrote(0x17FF0)&&f.data.calls.empty(),"insufficient stack envelope rejects first uncovered PUSH after previous two saves");}
    for(Register missing:std::array<Register,4>{Register::Ebp,Register::Ebx,Register::Edi,Register::Esi}){
        Backing backing;Inputs input;Data data;fc::CandidateNativeAbiState abi(backing,{0x10000,0x20000,"authored complete stack extent"},input,91);
        abi.define_register(Register::Esp,0x18000);
        for(Register reg:std::array<Register,4>{Register::Ebp,Register::Ebx,Register::Edi,Register::Esi})if(reg!=missing)abi.define_register(reg,0x12345678);
        auto call=abi.begin_call(0x41478C8E,5);backing.events.clear();fails([&]{(void)fc::point_scale_fstp32_with_abi_ordinary(call,abi,data);});
        const U saved=missing==Register::Ebp?0:missing==Register::Ebx?1:missing==Register::Edi?2:3;
        check(backing.events.size()==saved&&input.gp==0&&data.calls.empty(),"unbound incoming save fails lazily after exactly its preceding PUSH stores");
    }
}
} // namespace
int main(){static_assert(sizeof(void*)==4);try{
    complete_paths_and_raw_values();alignment_and_source_frames();branches_constants_and_live_aliases();
    missing_successors_preserve_prefix();exact_directional_failure_prefixes();entry_identity_missing_words_and_return();
    std::cout<<"point scale native: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& error){std::cerr<<"after "<<checks<<": "<<error.what()<<'\n';return 1;}}
