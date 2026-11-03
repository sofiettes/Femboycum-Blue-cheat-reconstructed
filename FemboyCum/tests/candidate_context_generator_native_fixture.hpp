#pragma once
#include "candidate_context_generator_fixture.hpp"
#include <memory>

namespace {
using Abi=fc::CandidateNativeAbiState;using Reg=fc::CandidateNativeRegister;
using Word=fc::CandidateNativeDeferredWord;using Entry=fc::CandidateContextGeneratorPrimitiveEntry;
using Boundary=fc::CandidateNativeCallBoundary;using Context=fc::CandidateNativePrimitiveCallContext;
constexpr U STACK_BEGIN=Fixture::S-0x10000u,STACK_SIZE=0x20000u;
struct NativeFixture :Fixture,fc::CandidateNativeAbiInputs {
    struct Phase {
        Boundary call;
        std::array<Word,8> gp;
        std::vector<std::uint8_t> stack;
        U fs;
        Phase(Abi& abi,Boundary c,U pop,std::vector<std::uint8_t> bytes)
            :call(c),gp{abi.reg(Reg::Ebx),abi.reg(Reg::Esi),abi.reg(Reg::Edi),abi.reg(Reg::Ebp),
            abi.reg(Reg::Esp),abi.reg(Reg::Eax),abi.reg(Reg::Ecx),abi.reg(Reg::Edx)},stack(std::move(bytes)),fs(abi.exception_chain_head()){
            gp[4]=c.pre_call_esp+pop;
        }
        Phase(const Entry& entry,U chain,std::vector<std::uint8_t> bytes)
            :call(entry.native().call),gp{entry.reg(Reg::Ebx),entry.reg(Reg::Esi),entry.reg(Reg::Edi),entry.reg(Reg::Ebp),
            entry.reg(Reg::Esp),entry.reg(Reg::Eax),entry.reg(Reg::Ecx),entry.reg(Reg::Edx)},stack(std::move(bytes)),fs(chain){
            gp[4]=call.pre_call_esp;
        }
    };
    Abi* active{};
    std::map<std::uint64_t,std::unique_ptr<Phase>> phases;
    std::vector<U> primitive_sites,tls_sites,gp_queries;
    std::vector<std::pair<U,Reg>> gp_read_words;
    std::optional<U> missing_read,missing_frame;
    std::optional<std::pair<U,Reg>> missing_gp;
    std::function<void(const Entry&)> on_native_fill,on_native_copy,on_native_trace;
    std::function<void(Boundary&)> before_native_entry;
    std::function<void(Phase&)> after_phase;
    std::function<void(Abi&)> on_native_failure;
    unsigned entry_math_calls{},old_math_calls{};
    std::function<void(const Entry&)> before_native_math;
    std::function<void(const Entry&,bool,double)> on_native_math;
    U entry_fs=0x11223344u;
    NativeFixture(){region(0x700000u,0x100u);region(0x701000u,0x100u);put(0x700000u,0x701000u);put(0x701008u,0);}
    std::span<const std::uint8_t> read_bytes(U a,U n) override {
        if(missing_read&&std::uint64_t(a)<=*missing_read&&*missing_read<std::uint64_t(a)+n)throw fc::UnsupportedCandidateContextGeneratorPath("native fixture missing directional read");
        return Fixture::bind_bytes(a,n);
    }
    void write_bytes(U a,std::span<const std::uint8_t> captured) override {
        const auto out=Fixture::bind_bytes(a,static_cast<U>(captured.size()));std::memmove(out.data(),captured.data(),captured.size());
    }
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent) override {
        if(missing_frame==callee){sites.push_back(site);throw fc::UnsupportedCandidateContextGeneratorPath("native fixture missing reached frame");}
        if(callee==0x41343200u){sites.push_back(site);return{S,0xDEADBEEFu};}
        return Fixture::frame_for_call(callee,site,parent);
    }
    U tls_array_word_for_fs2c_load(U site) override {tls_sites.push_back(site);return 0x700000u;}
    U exception_chain_head_at_entry() override{return entry_fs;}
    U exception_chain_head_after_call(fc::CandidateNativeCallPhase phase) override{return phases.at(phase.ordinal)->fs;}
    U register_after_call(fc::CandidateNativeCallPhase phase,Reg reg) override {
        auto& snapshot=*phases.at(phase.ordinal);gp_queries.push_back(snapshot.call.instruction);
        gp_read_words.emplace_back(snapshot.call.instruction,reg);
        if(missing_gp==std::pair{snapshot.call.instruction,reg})throw fc::UnsupportedCandidateNativeAbiPath("native fixture missing reached GP");
        return snapshot.gp[static_cast<unsigned>(reg)].read();
    }
    std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase phase,U token,U count) override {
        auto& snapshot=*phases.at(phase.ordinal);if(token<STACK_BEGIN||std::uint64_t(token)+count>std::uint64_t(STACK_BEGIN)+STACK_SIZE)throw fc::UnsupportedCandidateNativeAbiPath("native fixture phase stack range");
        return std::span(snapshot.stack).subspan(token-STACK_BEGIN,count);
    }
    U read_word(const Entry& entry,U token){const auto v=entry.stack_bytes(token,4);U x;std::memcpy(&x,v.data(),4);return x;}
    U arg(const Entry& entry,U index){return read_word(entry,entry.native().call.entry_esp+4u+4u*index);}
    U receiver(const Entry& entry){return entry.reg(Reg::Ecx).read();}
    void finish(Boundary call,U pop=0,std::optional<U> eax={},std::optional<std::uint8_t> al={}){
        primitive_sites.push_back(call.instruction);auto value=std::make_unique<Phase>(*active,call,pop,regions.at(STACK_BEGIN));
        if(eax)value->gp[5]=*eax;if(al)value->gp[5].write_masked(0xFFu,*al);if(after_phase)after_phase(*value);phases.emplace(call.phase.ordinal,std::move(value));
    }
    U allocate_41da7b7c_with_abi(const Entry& entry) override {
        const U n=arg(entry,0);events.emplace_back("allocate");const U out=allocation;allocation+=(n+0xFFu)&~0xFFu;region(out,n,0xDD);finish(entry.native().call,0,out);return out;
    }
    void fill_4200cf20_with_abi(const Entry& entry) override {
        const U dst=arg(entry,0),value=arg(entry,1),count=arg(entry,2);events.emplace_back("fill");
        if(on_native_fill)on_native_fill(entry);if(count){const std::vector<std::uint8_t> bytes(count,static_cast<std::uint8_t>(value));entry.native().storage.write_bytes(dst,bytes);}finish(entry.native().call,0,dst);
    }
    void copy_4200c9a0_with_abi(const Entry& entry) override {
        const U dst=arg(entry,0),src=arg(entry,1),count=arg(entry,2);events.emplace_back("copy");if(on_native_copy)on_native_copy(entry);
        if(count){const auto view=entry.native().storage.read_bytes(src,count);const std::vector<std::uint8_t> bytes(view.begin(),view.end());entry.native().storage.write_bytes(dst,bytes);}finish(entry.native().call,0,dst);
    }
    void dispose_41da7be5_with_abi(const Entry& entry) override {
        const U allocation_word=arg(entry,0),count=arg(entry,1);check(regions.contains(allocation_word)&&count!=0,"native actual free allocation/extent");events.emplace_back("dispose");regions.erase(allocation_word);finish(entry.native().call);
    }
    U entity_list_virtual0c_from_target_with_abi(const Entry& entry,U table,U target) override {
        const U out=Fixture::entity_list_virtual0c_from_target(receiver(entry),table,target,arg(entry,0));finish(entry.native().call,4,out);return out;
    }
    U entity_list_virtual10_from_target_with_abi(const Entry& entry,U table,U target) override {
        const U out=Fixture::entity_list_virtual10_from_target(receiver(entry),table,target,arg(entry,0));finish(entry.native().call,4,out);return out;
    }
    std::uint8_t actor_virtual278_al_from_target_with_abi(const Entry& entry,U table,U target) override {
        const auto out=Fixture::actor_virtual278_al_from_target(receiver(entry),table,target);finish(entry.native().call,0,{},out);return out;
    }
    U actor_index_virtual28_from_target_with_abi(const Entry& entry,U table,U target) override {
        const U out=Fixture::actor_index_virtual28_from_target(receiver(entry),table,target);finish(entry.native().call,0,out);return out;
    }
    U resource_virtual08_from_target_with_abi(const Entry& entry,U table,U target) override {
        const U out=Fixture::resource_virtual08_from_target(receiver(entry),table,target,arg(entry,0));finish(entry.native().call,4,out);return out;
    }
    void surface_virtual10_from_target_with_abi(const Entry& entry,U table,U target) override {
        check(receiver(entry)==SURFACE&&table==ST&&target==0x2010u,"native captured surface receiver/table/target");
        (void)arg(entry,0);check(arg(entry,1)==0&&arg(entry,2)==0&&arg(entry,4)==0,"native actual surface zero args");const U out=arg(entry,3);++surface_calls;
        const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(bits(0.8f));entry.native().storage.write_bytes(out,bytes);finish(entry.native().call,20);
    }
    void trace_virtual14_from_target_with_abi(const Entry& entry,U table,U target) override {
        const U ray=arg(entry,0),mask=arg(entry,1),filter=arg(entry,2),out=arg(entry,3);
        check(receiver(entry)==TRACE&&table==TT&&target==0x3014u,"native trace receiver/table/target");check(mask!=0&&filter==G+0x1F4u,"native trace mask/filter");
        ++traces;const auto bytes=entry.stack_bytes(ray,72);std::memcpy(last_ray.data(),bytes.data(),72);if(on_native_trace)on_native_trace(entry);
        std::array<float,3> start{},delta{},center{},extent{};for(U n=0;n<3;++n){center[n]=number(last_ray[n]);extent[n]=number(last_ray[12u+n]);start[n]=add(center[n],number(last_ray[8u+n]));delta[n]=number(last_ray[4u+n]);}
        std::array<U,21> result{};float fraction=1;
        if(floor&&delta[2]<0&&add(start[2],delta[2])<0){fraction=std::clamp(-start[2]/delta[2],0.0f,1.0f);result[8]=bits(1);}
        for(U n=0;n<2;++n){const auto wall=n==0?wall_x:wall_y;if(wall&&delta[n]>0&&add(add(center[n],delta[n]),extent[n])>*wall){const float t0=std::clamp((*wall-extent[n]-center[n])/delta[n],0.0f,1.0f);if(t0<fraction){fraction=t0;result[6]=result[7]=result[8]=0;result[6u+n]=bits(-1);}}}
        for(U n=0;n<3;++n){result[n]=bits(start[n]);result[3u+n]=bits(add(start[n],mul(delta[n],fraction)));}result[11]=bits(fraction);result[16]=7;
        const auto captured=std::bit_cast<std::array<std::uint8_t,84>>(result);entry.native().storage.write_bytes(out,captured);finish(entry.native().call,16);
    }
    U fmod_42031040_binary32_with_abi(const Entry& entry) override {
        const auto bytes=entry.stack_bytes(entry.native().call.entry_esp+4u,16);std::array<double,2> args;std::memcpy(args.data(),bytes.data(),16);
        const U out=Fixture::fmod_42031040_binary32(args[0],args[1]);finish(entry.native().call);return out;
    }
    U math_entry(const Entry& entry,bool cosine){
        ++entry_math_calls;if(before_native_math)before_native_math(entry);
        const auto bytes=entry.stack_bytes(entry.native().call.entry_esp+4u,8);double value;std::memcpy(&value,bytes.data(),8);
        if(on_native_math)on_native_math(entry,cosine,value);++angles;
        const U out=bits(static_cast<float>(cosine?std::cos(value):std::sin(value)));
        const auto call=entry.native().call;primitive_sites.push_back(call.instruction);
        auto phase=std::make_unique<Phase>(entry,active->exception_chain_head(),regions.at(STACK_BEGIN));
        if(after_phase)after_phase(*phase);phases.emplace(call.phase.ordinal,std::move(phase));return out;
    }
    U sin_420338d0_binary32_with_native_entry(const Entry& entry) override{return math_entry(entry,false);}
    U cos_42030390_binary32_with_native_entry(const Entry& entry) override{return math_entry(entry,true);}
    U sin_420338d0_binary32_with_abi(double,const Context&) override{++old_math_calls;throw std::runtime_error("old context-only sine binding queried");}
    U cos_42030390_binary32_with_abi(double,const Context&) override{++old_math_calls;throw std::runtime_error("old context-only cosine binding queried");}
    void run_native(U count,U receiver_word=G){
        Abi abi(*this,{STACK_BEGIN,std::uint64_t(STACK_BEGIN)+STACK_SIZE,"native fixture complete CPU stack allocation"},*this,0x777u);active=&abi;
        for(Reg reg:{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp})abi.define_register(reg,0xA0A00000u+static_cast<U>(reg));
        abi.define_register(Reg::Ecx,receiver_word);abi.define_register(Reg::Esp,S+0x84u);abi.push_word(count);auto call=abi.begin_call(0x4135F495u,5);if(before_native_entry)before_native_entry(call);
        try{fc::generate_candidate_context_history_with_abi_ordinary(call,0xEEEE0000u,abi,*this,components,*this);}catch(...){if(on_native_failure)on_native_failure(abi);active=nullptr;throw;}
        check(abi.reg(Reg::Esp).read()==S+0x84u,"native generator RET4 leaves actual caller ESP");
        check(abi.exception_chain_head()==entry_fs,"native movement/resource restore actual virtual FS0");
        for(Reg reg:{Reg::Ebx,Reg::Esi,Reg::Edi,Reg::Ebp})check(abi.reg(reg).read()==0xA0A00000u+static_cast<U>(reg),"native generator consumes actual saved GP cells");
        active=nullptr;
    }
};
} // namespace
