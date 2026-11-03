#include "candidate_context_generator_native_fixture.hpp"
#include "fc/candidate_context_lookup_native.hpp"

namespace {
struct JoinedFixture final:NativeFixture,fc::CandidateContextLookupNativeEffects {
    static constexpr U CONTEXT=G-0xCE0u,LOOKUP_STACK=S+0x84u,CALLER_STACK=S+0xACu;
    static constexpr U OTHER_CONTEXT=G+0x1000u;
    Boundary lookup_call{};
    std::vector<U> lookup_sites;
    std::vector<std::array<U,3>> joined_frames;
    std::vector<std::array<U,6>> generator_prefix;
    JoinedFixture(){
        region(CONTEXT,0xCE0u);put(CONTEXT+4,1);
        put(G+0x224u,0x0131u);simple();
    }
    U instruction_operand_word(U site)override{
        if(site==0x4135F366u)return ENTITY;
        return NativeFixture::instruction_operand_word(site);
    }
    fc::CandidateCollectionCallFrame frame_for_call(U callee,U site,U parent)override{
        joined_frames.push_back({callee,site,parent});
        if(callee==0x41343200u){
            check(site==0x4135F495u&&parent==LOOKUP_STACK,"joined generator frame uses exact lookup call site and original frame token");
            generator_prefix.push_back({word(S+0x6Cu),word(S+0x70u),word(S+0x74u),word(S+0x78u),word(S+0x7Cu),word(S+0x80u)});
        }
        return NativeFixture::frame_for_call(callee,site,parent);
    }
    U entity_virtual0c_from_target(U receiver_word,U table,U target,U index,const Context& context)override{
        lookup_sites.push_back(context.call.instruction);
        check(receiver_word==ENTITY&&table==ET&&target==0x100Cu&&index==1,"joined actual lookup entity target and argument");
        const auto bytes=context.storage.read_bytes(context.call.entry_esp,4);U ret;std::memcpy(&ret,bytes.data(),4);
        check(ret==0x4135F396u,"joined lookup entity observes actual CALL return word");
        finish(context.call,4,ACTOR);return ACTOR;
    }
    std::uint8_t actor_virtual278_al_from_target(U receiver_word,U table,U target,const Context& context)override{
        lookup_sites.push_back(context.call.instruction);
        check(receiver_word==ACTOR&&table==AT&&target==0x1278u,"joined actual lookup AL target");
        finish(context.call,0,{},std::uint8_t(1));return 1;
    }
    U actor_network_virtual28_from_target(U receiver_word,U table,U target,const Context& context)override{
        lookup_sites.push_back(context.call.instruction);
        check(receiver_word==ACTOR+8&&table==AT&&target==0x1028u,"joined actual lookup integer target");
        finish(context.call,0,1);return 1;
    }
    void begin(Abi& abi,U requested){
        active=&abi;
        for(Reg reg:{Reg::Eax,Reg::Ebx,Reg::Ecx,Reg::Edx,Reg::Esi,Reg::Edi,Reg::Ebp})
            abi.define_register(reg,0xB0B00000u+static_cast<U>(reg));
        abi.define_register(Reg::Ecx,CONTEXT);abi.define_register(Reg::Esp,CALLER_STACK);
        abi.push_word(requested);lookup_call=abi.begin_call(0x41478619u,5);
        check(lookup_call.entry_esp-0x20u==LOOKUP_STACK,"joined lookup and generator derive the physical shared frame");
    }
    void run(Abi& abi){fc::find_candidate_history_with_abi_baseline_ordinary(lookup_call,abi,*this,*this,components,*this);}
    void returned(Abi& abi,U expected){
        check(abi.reg(Reg::Eax).read()==expected,"joined lookup returns source-generated selected record");
        check(abi.reg(Reg::Esp).read()==CALLER_STACK,"joined lookup RET4 returns through actual outer frame");
        for(Reg reg:{Reg::Ebx,Reg::Esi,Reg::Edi,Reg::Ebp})
            check(abi.reg(reg).read()==0xB0B00000u+static_cast<U>(reg),"joined outer saved GP words restored after real generator");
        check(lookup_sites==std::vector<U>{0x4135F393u,0x4135F3CEu,0x4135F3E5u},"joined lookup reaches its three exact actual native primitives");
        check(word(G+0x204u)==ACTOR,"joined actor cache survives real copy generator route");
    }
};
fc::CandidateNativeStackBounds joined_bounds(){return {STACK_BEGIN,std::uint64_t(STACK_BEGIN)+STACK_SIZE,"authored complete joined lookup/generator CPU-stack allocation"};}
void real_generator_and_lookup_scan(){
    for(U requested:{4u,6u}){
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x901u+requested);f.begin(abi,requested);f.run(abi);
        f.returned(abi,Fixture::B+3u*0x38u);
        check(f.word(Fixture::G+0x260u)==Fixture::B+4u*0x38u,"joined segment policy generates completed four-step block");
        check(f.generator_prefix.size()==1&&f.generator_prefix[0]==std::array<U,6>{4,1,0,requested,0x4135F49Au,4},
            "actual generator prologue owns SI DI BX BP saves, CALL continuation and steps cell");
        check(f.traces==0&&f.angles==0,"joined copied history reaches real generator without movement calls");
        check(std::find(f.primitive_sites.begin(),f.primitive_sites.end(),0x413432CCu)!=f.primitive_sites.end(),
            "joined source runs actual generator fill rather than a policy callback");
        for(U n=0;n<4;++n)check((f.word(Fixture::B+n*56u)&0xFFFFu)==0x0131u,"real generated record header is visible to reverse scan");
    }
}
void restored_limit_and_saved_context_are_live(){
    {
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x911u);f.begin(abi,4);unsigned mutations{};
        f.on_native_fill=[&](const Entry& entry){if(entry.native().call.instruction==0x413432CCu){++mutations;const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(U(1));entry.native().storage.write_bytes(Fixture::S+0x78u,bytes);}};
        f.run(abi);f.returned(abi,Fixture::B);
        check(mutations==1&&f.word(Fixture::G+0x260u)==Fixture::B+4*56,
            "generator saved-BP mutation changes lookup scan limit while preserving all generated records");
    }
    {
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x913u);f.begin(abi,4);
        f.put(JoinedFixture::OTHER_CONTEXT+0xF3Cu,Fixture::B);f.put(JoinedFixture::OTHER_CONTEXT+0xF40u,Fixture::B+56);
        f.on_native_fill=[&](const Entry& entry){if(entry.native().call.instruction==0x413432CCu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(JoinedFixture::OTHER_CONTEXT);entry.native().storage.write_bytes(JoinedFixture::LOOKUP_STACK,bytes);}};
        f.run(abi);f.returned(abi,Fixture::B);
        check(f.word(Fixture::G+0x260u)==Fixture::B+4*56,"fresh saved lookup context controls post-generator descriptor reads independently");
    }
}
void real_growth_then_lookup(){
    JoinedFixture f;Abi abi(f,joined_bounds(),f,0x921u);f.begin(abi,4);f.put(Fixture::G+0x264u,Fixture::B+56);
    f.run(abi);const U begin=f.word(Fixture::G+0x25Cu);f.returned(abi,begin+3*56);
    check(begin==0x800000u&&f.word(Fixture::G+0x260u)==begin+4*56,"joined real growth publishes source-owned begin/end");
    check(!f.regions.contains(Fixture::B)&&f.regions.contains(begin),"joined real growth executes actual disposal and allocation");
    check(std::find(f.primitive_sites.begin(),f.primitive_sites.end(),0x4134E463u)!=f.primitive_sites.end()&&
        std::find(f.primitive_sites.begin(),f.primitive_sites.end(),0x4134E4A4u)!=f.primitive_sites.end(),
        "joined generator calls real growth allocator and copy at exact native sites");
}
void return_corruption_and_actual_throw_prefixes(){
    {
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x931u);f.begin(abi,4);
        f.on_native_fill=[](const Entry& entry){if(entry.native().call.instruction==0x413432CCu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(U(0xDEADBEEF));entry.native().storage.write_bytes(Fixture::S+0x7Cu,bytes);}};
        bool failed{};try{f.run(abi);}catch(const fc::UnsupportedCandidateNativeAbiPath&){failed=true;}
        check(failed&&abi.reg(Reg::Esp).read()==Fixture::S+0x7Cu,"real generator RET corruption stops before lookup resumes");
        check(abi.reg(Reg::Ebp).read()==4&&abi.reg(Reg::Esi).read()==4,"generator consumes its saved BP/SI before failing actual RET");
        check(f.word(Fixture::G+0x260u)==Fixture::B+4*56,"generator RET failure retains completed record publication");
    }
    {
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x933u);f.begin(abi,4);
        f.on_native_fill=[](const Entry& entry){if(entry.native().call.instruction==0x413432CCu){const auto bytes=std::bit_cast<std::array<std::uint8_t,4>>(U(0xDEADBEEF));entry.native().storage.write_bytes(JoinedFixture::LOOKUP_STACK+0x20u,bytes);}};
        bool failed{};try{f.run(abi);}catch(const fc::UnsupportedCandidateNativeAbiPath&){failed=true;}
        check(failed&&abi.reg(Reg::Esp).read()==JoinedFixture::LOOKUP_STACK+0x20u,"outer RET corruption happens after generator return, scan, cookie and POPs");
        check(abi.reg(Reg::Eax).read()==Fixture::B+3*56&&abi.reg(Reg::Ebp).read()==0xB0B00003u,
            "outer RET failure retains selected generated record and restored parent BP");
    }
    {
        JoinedFixture f;Abi abi(f,joined_bounds(),f,0x935u);f.begin(abi,4);
        f.on_native_fill=[](const Entry& entry){if(entry.native().call.instruction==0x413432CCu)throw fc::UnsupportedCandidateContextGeneratorPath("authored actual joined fill throw");};
        bool failed{};try{f.run(abi);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}
        check(failed&&f.word(Fixture::G+0x260u)==Fixture::B,"actual joined fill throw retains descriptor before end publication");
        check(f.word(JoinedFixture::LOOKUP_STACK-8)==0x4135F49Au&&f.word(Fixture::S-4)==0x413432D1u,
            "actual throw keeps enclosing lookup/generator and primitive CALL words");
        bool poisoned{};try{(void)abi.reg(Reg::Esp).read();}catch(const fc::UnsupportedCandidateNativeAbiPath&){poisoned=true;}
        check(poisoned,"joined actual throw poisons uncertain call state without guessed unwind");
    }
}
void full_movement_join(){
    JoinedFixture f;Abi abi(f,joined_bounds(),f,0x941u);f.begin(abi,1);
    f.byte(Fixture::G+0x94u,0);f.put(Fixture::G,1);
    f.run(abi);
    const U flag=f.word(Fixture::B)&0xFF00u;
    f.returned(abi,flag?Fixture::B:0);
    check(f.traces>0&&f.angles==6&&f.tls_sites.empty()&&f.handle_calls==0&&f.resource_calls==0,
        "joined zero-command movement reaches one real angle entry and trace while skipping resource/TLS work");
    check(f.word(Fixture::G+0x260u)==Fixture::B+56,"joined movement publishes exactly one record");
    check(f.word(Fixture::B+4)==bits(0.15625f)&&f.word(Fixture::B+8)==bits(0)&&f.word(Fixture::B+0x10u)==bits(10),
        "joined movement record matches independent empty-world constant-velocity step");
}
void command_resource_movement_join(){
    JoinedFixture f;Abi abi(f,joined_bounds(),f,0x943u);f.begin(abi,1);
    f.byte(Fixture::G+0x94u,0);f.put(Fixture::G,1);
    f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,1);f.byte(Fixture::G+0x139u,1);
    f.fp(Fixture::MODEL+0x134u,1);f.put(Fixture::MODEL+0x1D0u,2);
    f.run(abi);const U flag=f.word(Fixture::B)&0xFF00u;f.returned(abi,flag?Fixture::B:0);
    check(f.traces>0&&f.angles==6&&f.handle_calls>0&&f.resource_calls>0&&
        f.tls_sites==std::vector<U>{0x4146C599u,0x41B690BFu,0x4146C627u,0x4146C66Fu},
        "explicit command/model inputs connect actual handle/resource/TLS source inside joined movement");
    check(f.word(Fixture::G+0x260u)==Fixture::B+56,"command resource path publishes one source-generated record");
    check(f.word(Fixture::B+4)==bits(0.156494140625f)&&f.word(Fixture::B+0x10u)==bits(10.015625f),
        "command/model acceleration matches independent analytic velocity and position step");
}
void classifier_fmod_then_lookup(){
    JoinedFixture f;Abi abi(f,joined_bounds(),f,0x945u);f.begin(abi,4);
    f.put(Fixture::G+0x38u,1);f.byte(Fixture::G+0x84u,1);f.put(Fixture::G+0x7Cu,2);
    f.fp(Fixture::G+0x3Cu,170);f.fp(Fixture::G+0x40u,190);f.fp(Fixture::G+0x24Cu,5);
    f.missing_gp=std::pair{0x41343483u,Reg::Eax};unsigned observed{};
    f.on_fmod=[&](double value,double modulus){++observed;check(value==195.0&&modulus==360.0,"joined real classifier passes independent finite fmod arguments");};
    f.run(abi);f.returned(abi,Fixture::B+3*56);
    check(observed==1&&f.word(Fixture::G+0x88u)==bits(-165),"joined classifier/fmod result follows literal angular normalization");
    check(f.word(Fixture::B+40)==0&&f.word(Fixture::B+56+40)==bits(-165),"native generator preserves prior phase in current record before next normalized value");
    check(std::find(f.primitive_sites.begin(),f.primitive_sites.end(),0x41343483u)!=f.primitive_sites.end(),"joined fmod executes actual named primitive after source classifier entries");
}
}
int main(){
    static_assert(sizeof(void*)==4,"authored joined native x86 fixture");
    try{_mm_setcsr(0x1F80u);real_generator_and_lookup_scan();restored_limit_and_saved_context_are_live();
        real_growth_then_lookup();return_corruption_and_actual_throw_prefixes();full_movement_join();
        command_resource_movement_join();classifier_fmod_then_lookup();
        std::cout<<"native lookup generator join: "<<checks<<" checks passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<"joined check "<<checks<<": "<<error.what()<<'\n';return 1;}
}
