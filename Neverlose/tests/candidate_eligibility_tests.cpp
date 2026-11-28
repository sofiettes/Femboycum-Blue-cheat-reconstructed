#include "fc/candidate_eligibility.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
using U=std::uint32_t;
unsigned checks;
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Missing final:std::runtime_error{Missing():std::runtime_error("missing fixture input"){} };
std::string at(const char* kind,U address){return std::string(kind)+std::to_string(address);}

struct Fixture final:fc::CandidateEligibilityEffects,fc::WrapperInstructionOperands{
    static constexpr U entity=0x100000,other=0x200000,record=0x300000,cell=0x400000,
        resource_cell=0x500000,resource=0x600000,position=0x700000,angles=0x710000,bones=0x720000,
        convar=0x800000,peb=0x900000,timing=0xA00000,mode_object=0x28F36348,
        operative_mode=0xB00000,next_mode=0xB20000;
    std::map<U,std::uint8_t> memory;
    std::vector<std::string> events;
    std::function<void(const std::string&)> hook;
    std::array<std::span<std::uint8_t>,4> retained{};
    std::vector<std::array<U,3>> copies;
    std::vector<std::array<U,2>> mode_calls;
    std::vector<U> operands;
    U epoch{},tls_index=7,index=3,other_index=4,mode{},convar_value{},position_pointer=position,angle_pointer=angles;
    U relation_format_offset=0x200,update_format_offset=0x200,fail_read{};
    std::uint8_t allowed=1,dormant{};
    std::vector<std::uint8_t> dormant_sequence;
    unsigned dormant_calls{},epoch_calls{},formats{},relation_formats{},index_calls{};
    U operand_value=operative_mode;
    bool missing_operand{};
    Fixture(){
        constexpr U caches[]={0x424B1C7C,0x42500B7C,0x424B0408,0x42515D58,0x42515D90,
            0x42515CE0,0x42515DA8,0x424FDD98,0x42515D68,0x424FDDA0,0x424FD7AC,0x425006BC,0x424F6640};
        for(U address:caches)put(address,0);
        put(0x42518540,tls_index);put(0x424F4A88,0x100);put(0x42500B88,0x104);put(0x424F6398,0x108);
        put(0x42515CC4,0x120);put(0x42515DB0,0x130);put(0x424FDDBC,0x134);
        put(0x42515C80,resource_cell);put(resource_cell,resource);put(0x42515DA0,0x200);put(0x42515D80,0);
        put(0x424AFD68,cell);put(cell,other);put(0x4223CA04,timing);put(timing+0x18,64);
        put(entity,0x810000);put(entity+8,0x820000);put(other+8,0x830000);
        put(mode_object,0x840000);put(convar,0x850000);put(operative_mode,0xB10000);put(next_mode,0xB30000);
        put(entity+0x100,100);put(entity+0x104,0);put(entity+0x108,0);memory[(entity|1u)+0x120]=3;
        put(entity+0x130,5);put(other+0x130,5);put(entity+0x134,3);put(other+0x134,2);
        put(resource+0x200+index*4,9);put(resource+0x200+other_index*4,9);
        for(U offset:{0xA8u,0xA4u,0xB8u,0xBCu,0x64u})put(peb+offset,0);
        put(peb+0xA8,0x20);
        put(0x425006E8,0x200);put(0x424F4B24,0x240);put(0x425008C0,0x284);put(0x424B0010,0x290);
        for(U i=0;i<3;++i){put(position+i*4,0x7F812345u+i);put(angles+i*4,0xA1000000u+i);
            put(entity+0x240+i*4,0xB1000000u+i);put(entity+0x290+i*4,0xC1000000u+i);}
        for(U i=0;i<6;++i)put(entity+0x208+i*4,0xD1000000u+i);
        put(entity+0x284,0x7F812345);put(entity+0x2914,bones);put(entity+0x2920,1);
        for(U i=0;i<0x100;++i)memory[bones+i]=static_cast<std::uint8_t>(i);
        for(U i=0;i<0x200;++i)memory[record+i]=0xA5;
    }
    void put(U address,U value){for(unsigned i=0;i<4;++i)memory[address+i]=static_cast<std::uint8_t>(value>>(8*i));}
    U get(U address)const{U value=0;for(unsigned i=0;i<4;++i){const auto p=memory.find(address+i);if(p==memory.end())throw Missing{};value|=static_cast<U>(p->second)<<(8*i);}return value;}
    void event(std::string value){events.push_back(value);if(hook)hook(value);}
    U global_word(U address)override{events.push_back(at("g:",address));if(address==fail_read)throw Missing{};return get(address);}
    U thread_epoch(U supplied)override{check(supplied==tls_index,"TLS index acquisition differs");++epoch_calls;events.push_back("epoch");return epoch;}
    U read_word(U object,U offset)override{const U address=object+offset;events.push_back(at("r:",address));if(address==fail_read)throw Missing{};return get(address);}
    std::uint8_t read_byte(U object,U offset)override{const U address=object+offset;events.push_back(at("b:",address));if(address==fail_read)throw Missing{};auto p=memory.find(address);if(p==memory.end())throw Missing{};return p->second;}
    void write_word(U object,U offset,U value)override{put(object+offset,value);event(at("w:",object+offset));}
    U process_environment()override{events.push_back("peb");return peb;}
    U instruction_operand_word(U cell_address)override{
        check(cell_address==0x41B70B14,"actual game_type operand cell differs");operands.push_back(cell_address);events.push_back("operand");
        if(missing_operand)throw Missing{};return operand_value;
    }
    std::uint8_t virtual278_al(U receiver,U table)override{check(receiver==entity&&table==get(receiver),"virtual278 inputs differ");event("v278");return allowed;}
    std::uint8_t virtual24_al(U receiver,U table)override{
        check(receiver==entity+8&&table==get(receiver),"virtual24 inputs differ");
        const auto ordinal=dormant_calls++;event("v24");return ordinal<dormant_sequence.size()?dormant_sequence[ordinal]:dormant;
    }
    U virtual28_raw(U receiver,U table)override{
        check(table==get(receiver),"virtual28 captured vtable differs");
        if(receiver==entity){event("v28-position");return position_pointer;}
        ++index_calls;
        if(receiver==other+8){event("v28-other");return other_index;}
        check(receiver==entity+8,"unknown virtual28 receiver");event("v28-entity");return index;
    }
    U virtual2c_raw(U receiver,U table)override{check(receiver==entity&&table==get(receiver),"virtual2C inputs differ");event("v2c");return angle_pointer;}
    U virtual34_raw(U receiver,U table)override{
        check(table==get(receiver),"virtual34 captured vtable differs");
        if(receiver==mode_object||receiver==operative_mode||receiver==next_mode){mode_calls.push_back({receiver,table});event("mode");return mode;}
        check(receiver==convar,"unknown virtual34 receiver");event("convar");return convar_value;
    }
    void format_41bc0660(std::span<std::uint8_t> first,std::span<std::uint8_t> second,
        std::span<std::uint8_t> third,std::span<std::uint8_t> fourth)override{
        const bool relation=third.size()==32;
        const std::string member=relation?"m_iTeam":"m_Collision",table=relation?"DT_PlayerResource":"DT_BaseEntity";
        std::array<std::span<std::uint8_t>,4> buffers{first,second,third,fourth};
        const std::array<std::string,4> strings{"%s %s %s is 0\n",member,table,member};
        for(std::size_t i=0;i<4;++i){
            check(buffers[i].size()==(relation&&i==2?32u:16u),"format region extent differs");
            for(std::size_t k=0;k<buffers[i].size();++k)check(buffers[i][k]==(k<strings[i].size()?static_cast<std::uint8_t>(strings[i][k]):0u),"exact decoded format buffer bytes differ");
            if(relation&&relation_formats!=0)check(buffers[i].data()==retained[i].data(),"second relation warning replaced retained buffer storage");
        }
        retained=buffers;++formats;
        if(relation){++relation_formats;put(0x42515DA0,relation_format_offset);event("format-relation");}
        else{put(0x425006E8,update_format_offset);event("format-update");}
    }
    void copy_4200c9a0(U destination,U source,U bytes)override{
        copies.push_back({destination,source,bytes});event("copy");if(bytes>0x100)throw Missing{};
        for(U i=0;i<bytes;++i){auto p=memory.find(source+i);if(p==memory.end())throw Missing{};memory[destination+i]=p->second;}
    }
    U eligibility(){return fc::candidate_eligibility_return_bits_ordinary(entity,*this);}
    std::uint8_t relation(){return fc::candidate_relation_al_ordinary(entity,other,*this);}
    U eligibility_baseline(){return fc::candidate_eligibility_return_bits_baseline_ordinary(entity,*this,*this);}
    std::uint8_t relation_baseline(){return fc::candidate_relation_al_baseline_ordinary(entity,other,*this,*this);}
    void update(U destination=record){fc::update_candidate_history_ordinary(destination,entity,*this);}
    unsigned reads(const char* prefix,U address)const{return static_cast<unsigned>(std::count(events.begin(),events.end(),at(prefix,address)));}
};
template<class Error,class Action>bool throws(Action&& action){try{action();}catch(const Error&){return true;}return false;}

void eligibility_gates(){
    Fixture null;check(fc::candidate_eligibility_return_bits_ordinary(0,null)==0&&null.events.empty(),"null entity was not lazy ordinaryfalse");
    Fixture accepted;const auto type=(Fixture::entity|1u)+0x120u;
    check(accepted.eligibility()==((type&0xFFFFFF00u)|1u)&&accepted.dormant_calls==2,"complete eligibility/real relation/type chain differs");
    for(U value:{0u,1u,7u,8u,9u,255u}){Fixture f;f.memory[type]=static_cast<std::uint8_t>(value);check(f.eligibility()==((type&0xFFFFFF00u)|static_cast<U>(value!=8)),"final type comparison lost actual pointer high24 or rawbyte");}
    for(U value:{0u,1u,0x80000000u,0xFFFFFFFFu}){Fixture f;f.put(Fixture::entity+0x100,value);const auto expected=static_cast<std::int32_t>(value)>0;check((f.eligibility()&0xFFu)==static_cast<U>(expected),"signed eligibility property gate differs");if(!expected)check(f.reads("g:",0x424AFD68)==0,"failed property eagerly demanded local actor");}
    for(U value:{0u,1u,0xFFFu,0x1000u,Fixture::entity}){
        Fixture f;f.put(Fixture::cell,value);
        if(value!=0&&value<=0xFFFu)check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{f.eligibility();}),"low nonnull local pointer was fabricated as ordinaryfalse");
        else if(value==0)check((f.eligibility()&0xFFu)==1&&std::count(f.events.begin(),f.events.end(),"mode")==0,"null local relation was not bypassed lazily");
        else if(value==Fixture::entity)check(f.eligibility()==0&&std::count(f.events.begin(),f.events.end(),"peb")==0,"identity relation did not reject before environment");
        else check(throws<Missing>([&]{f.eligibility();}),"missing valid-high local property was invented");
    }
    for(U index:{0u,1u,64u,65u,0x80000000u,0xFFFFFFFFu}){
        Fixture f;f.index=index;
        if(index==1||index==64)check((f.eligibility()&0xFFu)==1,"ordinary index was rejected");
        else check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{f.eligibility();}),"opaque index branch became ordinaryfalse");
        if(index==0||index>=0x80000000u)check(f.reads("g:",0x4223CA04)==0,"nonpositive index eagerly demanded limit");
    }
    Fixture zero_table;zero_table.put(Fixture::entity,0);check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{zero_table.eligibility();}),"zero entityvtable opaque path was accepted");
    Fixture denied;denied.allowed=0;check(denied.eligibility()==0&&denied.index_calls==0,"false virtual278 did not stop");
    Fixture dormant;dormant.dormant=255;check(dormant.eligibility()==0&&dormant.reads("g:",0x424B1C7C)==0,"raw dormant byte failed early rejection");
    for(U flag:{1u,0x40u,0x41u,0xFFu}){Fixture f;f.put(Fixture::entity+0x108,flag);check((f.eligibility()&0xFFu)==static_cast<U>((flag&0x40u)==0),"eligibility flags bit40 gate differs");}
    Fixture blocked;blocked.memory[Fixture::entity+0x104]=0x80;check(blocked.eligibility()==0&&blocked.reads("g:",0x42515D58)==0,"blocked byte demanded later typecache");
    Fixture fresh;fresh.index=65;fresh.hook=[&](const auto& e){if(e=="v278")fresh.put(Fixture::entity+8,0x12345678);if(e=="v28-entity")fresh.put(Fixture::timing+0x18,66);};
    check((fresh.eligibility()&0xFFu)==1,"post-query vtable/limit reads were cached too early");
}

void relation_modes_and_laziness(){
    Fixture null;check(fc::candidate_relation_al_ordinary(0,0,null)==0&&null.events.empty(),"relation null-other branch was not first");
    Fixture same;check(fc::candidate_relation_al_ordinary(Fixture::entity,Fixture::entity,same)==1&&same.events.empty(),"relation identity branch demanded inputs");
    for(U left:{0u,5u,0xFFFFFFFFu,0x80000000u})for(U right:{0u,5u,0xFFFFFFFFu,0x80000000u}){
        Fixture f;f.mode=6;f.put(Fixture::other+0x130,left);f.put(Fixture::entity+0x130,right);
        check(f.relation()==static_cast<std::uint8_t>(left!=0xFFFFFFFFu&&left==right),"mode6 sentinel/raw equality differs");
        check(f.reads("g:",0x42515D90)==(left==0xFFFFFFFFu?1u:2u)&&f.reads("g:",0x42515D68)==0,"mode6 cache/query laziness differs");
    }
    for(U query:{0u,1u,0xFFFFFFFFu})for(bool equal:{false,true}){
        Fixture f;f.put(Fixture::entity+0x134,equal?2u:3u);f.put(0x42515D80,Fixture::convar);f.convar_value=query;
        check(f.relation()==static_cast<std::uint8_t>(equal&&query==0),"normal property/finalconvar logic differs");
        check(std::count(f.events.begin(),f.events.end(),"convar")==static_cast<int>(equal),"mismatching properties queried finalconvar");
    }
    Fixture raw_mode;raw_mode.mode=0x10006;check(raw_mode.relation()==0&&raw_mode.dormant_calls==1,"mode comparison consumed AL instead of fullEAX");
    Fixture wrap;wrap.put(Fixture::peb+0xA8,0xFFFFFFFF);wrap.put(Fixture::peb+0xA4,0x21);check(wrap.relation()==0,"relation PEB sum lost wrapping");
    Fixture bad;bad.put(Fixture::peb+0xA8,0x21);check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{bad.relation();})&&std::count(bad.events.begin(),bad.events.end(),"mode")==0,"bad environment entered actual mode query");
    for(bool absent_cell:{false,true}){Fixture f;f.dormant=1;if(absent_cell)f.put(0x42515C80,0);else f.put(Fixture::resource_cell,0);check(f.relation()==0&&f.reads("g:",0x42515DA8)==0,"missing optional resource eagerly read arraycache");}
    for(bool match:{false,true}){Fixture f;f.dormant=1;f.put(Fixture::resource+0x200+f.index*4,match?9u:10u);check(f.relation()==static_cast<std::uint8_t>(match)&&f.index_calls==2,"resource-index comparison differs");}
    Fixture formatting;formatting.dormant=1;formatting.put(0x42515DA0,0);formatting.relation_format_offset=0;
    formatting.put(Fixture::resource+formatting.index*4,9);formatting.put(Fixture::resource+formatting.other_index*4,9);formatting.put(0x42515D80,Fixture::convar);
    bool observed=false;
    formatting.hook=[&](const auto& e){if(e=="format-relation"&&formatting.relation_formats==1)formatting.retained[1][0]=0xD7;
        if(e=="v28-other"){check(formatting.retained[1][0]==0xD7,"retained first format buffer was detached");observed=true;}
        if(e=="convar")check(formatting.retained[1][0]=='m',"second warning did not restore/live-retain exact buffers");};
    check(formatting.relation()==1&&formatting.formats==2&&observed,"both zero-offset warning paths did not execute real relation policy");
    Fixture mutation;mutation.dormant=1;mutation.put(Fixture::resource+0x300+mutation.index*4,9);mutation.put(Fixture::resource+0x400+mutation.index*4,10);
    mutation.hook=[&](const auto& e){if(e=="v28-other")mutation.put(0x42515DA0,0x300);if(e=="v28-entity"){
        mutation.put(0x42515DA0,0x400);mutation.put(Fixture::resource+0x200+mutation.other_index*4,99);}};
    check(mutation.relation()==1,"array bases/value snapshots or fresh second offset were moved across index calls");
}

void type_cache_and_cold_domains(){
    for(U entity:{0u,1u,2u,0xFFFFFFFFu})for(U offset:{0u,1u,0x12345678u,0xFFFFFFFFu}){
        Fixture f;f.put(0x42515CC4,offset);check(fc::candidate_type_object_ordinary(entity,f)==(entity|1u)+offset,"typegetter OR1/wrap/zerooffset differs");
    }
    for(U cache:{0x424B1C7Cu,0x42500B7Cu,0x424B0408u,0x42515D58u}){Fixture f;f.put(cache,1);check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{f.eligibility();}),"eligibility coldTLS was turned into an ordinary field");}
    for(U cache:{0x42515D90u,0x42515CE0u,0x42515DA8u,0x424FDD98u,0x42515D68u}){
        Fixture f;if(cache==0x42515D90)f.mode=6;else if(cache==0x42515CE0||cache==0x42515DA8)f.dormant=1;else f.put(Fixture::entity+0x134,2);
        f.put(cache,1);check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{f.relation();}),"relation coldTLS was invented as success/failure");
    }
}

void update_fields_and_effect_order(){
    Fixture f;f.update();
    for(U i=0;i<3;++i){check(f.get(Fixture::record+i*4)==0x7F812345u+i,"raw virtual vector bits were quieted/changed");
        check(f.get(Fixture::record+0xC+i*4)==0xB1000000u+i,"origin triplet differs");
        check(f.get(Fixture::record+0x3C+i*4)==0xA1000000u+i,"virtual2C triplet differs");
        check(f.get(Fixture::record+0x18+i*4)==0xC1000000u+i,"velocity triplet differs");}
    for(U i=0;i<6;++i)check(f.get(Fixture::record+0x24+i*4)==0xD1000000u+i,"cached collision fields differ");
    check(f.get(Fixture::record+0x48)==0&&f.get(Fixture::record+0x4C)==0x7F812345u,"flags/scalar raw fields differ");
    for(U i=0;i<48;++i)check(f.memory.at(Fixture::record+0x50+i)==static_cast<std::uint8_t>(i),"actual trailing copy did not receive native source");
    check(f.epoch_calls==3&&f.copies==std::vector<std::array<U,3>>{{Fixture::record+0x50,Fixture::bones,48}},"shared final epoch/copy args differ");
    std::vector<std::string> writes;for(const auto& e:f.events)if(e.starts_with("w:"))writes.push_back(e);
    std::vector<std::string> expected;for(U offset:{0u,4u,8u,0xCu,0x10u,0x14u,0x3Cu,0x40u,0x44u,0x24u,0x28u,0x2Cu,0x30u,0x34u,0x38u,0x48u,0x4Cu,0x18u,0x1Cu,0x20u})expected.push_back(at("w:",Fixture::record+offset));
    check(writes==expected&&f.events.back()=="copy","history updater field/copy order differs");
    Fixture fresh;fresh.hook=[&](const auto& e){if(e=="v28-position")fresh.put(0x425006E8,0x500);};fresh.update();
    check(fresh.get(Fixture::record+0x24)==0xD1000000u,"collision offset was reread after getter mutation");
    Fixture alias;alias.position_pointer=Fixture::record-4;alias.put(Fixture::record-4,0x11223344);alias.update();
    check(alias.get(Fixture::record)==0x11223344&&alias.get(Fixture::record+4)==0x11223344&&alias.get(Fixture::record+8)==0x11223344,"triplet read/write alias was replaced by a snapshot");
    Fixture formatted;formatted.put(0x425006E8,0);bool live=false;
    formatted.hook=[&](const auto& e){if(e=="v2c"){check(formatted.retained[2][0]=='D',"updater format buffer lifetime ended before later actual getter");live=true;}};formatted.update();
    check(formatted.formats==1&&live&&formatted.get(Fixture::record+0x24)==0xD1000000u,"updater warning/fresh offset path differs");
    Fixture zero;zero.put(0x425006E8,0);zero.update_format_offset=0;
    for(U offset=0xC;offset<=0x1C;offset+=4)zero.put(Fixture::entity+offset,0xD2000000u+offset);
    zero.update();
    check(zero.get(Fixture::record+0x24)==zero.get(Fixture::entity+8),"zero offset after warning was replaced or rejected");
}

void update_failures_counts_and_shared_epoch(){
    Fixture missing;missing.fail_read=Fixture::position+4;check(throws<Missing>([&]{missing.update();})&&missing.get(Fixture::record)==0x7F812345u&&missing.get(Fixture::record+4)==0xA5A5A5A5u&&missing.copies.empty(),"missing getter cell lost interleaved write prefix");
    constexpr U alias_record=0x425006BCu-0x48u;
    Fixture shared;shared.put(Fixture::entity+0x108,1);
    check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{shared.update(alias_record);})&&shared.get(0x425006BC)==1&&shared.reads("g:",0x425008C0)==0&&shared.copies.empty(),"record alias did not alter next cache check against captured epoch");
    for(U count:{0u,1u,2u,0x80000000u,0xFFFFFFFFu}){
        Fixture f;f.put(Fixture::entity+0x2920,count);const U bytes=(count<<4)*3u;
        if(bytes>0x100)check(throws<Missing>([&]{f.update();}),"unsupported large actual copy was skipped");else f.update();
        check(f.copies==std::vector<std::array<U,3>>{{Fixture::record+0x50,Fixture::bones,bytes}}&&f.get(Fixture::record+0x20)==0xC1000002u,"wrapped count/copy invocation or prefix differs");
    }
    Fixture zero;zero.put(Fixture::entity+0x2920,0);zero.fail_read=Fixture::entity+0x2914;
    check(throws<Missing>([&]{zero.update();})&&zero.copies.empty()&&zero.get(Fixture::record+0x4C)==0x7F812345u,"zero copy bypassed actual source-pointer read or lost populated prefix");
    Fixture copy;copy.hook=[&](const auto& e){if(e=="copy"){copy.memory[Fixture::record+0x50]=0xDD;throw Missing{};}};
    check(throws<Missing>([&]{copy.update();})&&copy.memory.at(Fixture::record+0x50)==0xDD&&copy.get(Fixture::record+0x18)==0xC1000000u,"actual copy exception invented rollback/cleanup");
}

void source_bound_baseline_relation_and_eligibility(){
    {Fixture f;check((f.eligibility_baseline()&255)==1,"operative eligibility real relation/type chain differs");
        check(f.operands==std::vector<U>{0x41B70B14}&&f.mode_calls==std::vector<std::array<U,2>>{{Fixture::operative_mode,0xB10000}},"operative relation used captured raw receiver or missed actual binding");
        auto peb=std::find(f.events.begin(),f.events.end(),"peb"),last=std::find(f.events.begin(),f.events.end(),at("r:",Fixture::peb+0x64)),operand=std::find(f.events.begin(),f.events.end(),"operand");
        check(peb<last&&last<operand&&operand<std::find(f.events.begin(),f.events.end(),"mode"),"runtime receiver acquisition moved before retained PEB reads or after actual call");
    }
    {Fixture f;check((f.eligibility()&255)==1&&f.operands.empty()&&f.mode_calls==std::vector<std::array<U,2>>{{Fixture::mode_object,0x840000}},"raw eligibility implicitly selected available operative bindings");}
    for(U mode:{0u,6u,0x10006u,0xFFFFFFFFu})for(bool dormant:{false,true})for(bool matching:{false,true}){
        Fixture raw,baseline;raw.mode=baseline.mode=mode;raw.dormant=baseline.dormant=static_cast<std::uint8_t>(dormant);
        for(Fixture* f:{&raw,&baseline}){f->put(Fixture::entity+0x130,matching?5u:7u);f->put(Fixture::entity+0x134,matching?2u:3u);f->put(Fixture::resource+0x200+f->index*4,matching?9u:10u);}
        check(raw.relation()==baseline.relation_baseline(),"shared operative mode/property/resource policy differs from same-input raw reference");
        check(raw.dormant_calls==baseline.dormant_calls&&raw.index_calls==baseline.index_calls&&raw.formats==baseline.formats,"operative route changed actual child query policy");
        check(baseline.operands.size()==1&&baseline.mode_calls[0][0]==Fixture::operative_mode,"operative branch lost mandatory actual receiver");
    }
    for(U path:{0u,1u,2u,3u,4u,5u}){
        Fixture f;f.missing_operand=true;
        if(path==0)check(fc::candidate_relation_al_baseline_ordinary(0,0,f,f)==0,"operative null relation differs");
        if(path==1)check(fc::candidate_relation_al_baseline_ordinary(Fixture::entity,Fixture::entity,f,f)==1,"operative identity relation differs");
        if(path==2)check(fc::candidate_eligibility_return_bits_baseline_ordinary(0,f,f)==0,"operative null eligibility differs");
        if(path==3){f.allowed=0;check(f.eligibility_baseline()==0,"operative denied actor differs");}
        if(path==4){f.put(Fixture::cell,0);check((f.eligibility_baseline()&255)==1,"operative null local relation differs");}
        if(path==5){f.put(Fixture::cell,Fixture::entity);check(f.eligibility_baseline()==0,"operative identical local relation differs");}
        check(f.operands.empty()&&f.mode_calls.empty(),"early operative path eagerly demanded otherwise-unused receiver");
    }
    {Fixture f;f.missing_operand=true;check(throws<Missing>([&]{f.eligibility_baseline();}),"missing actual receiver silently fell back to raw literal");
        check(f.operands.size()==1&&f.events.back()=="operand"&&f.mode_calls.empty()&&f.reads("g:",0x42500B7C)==0,"missing receiver has wrong lazy failure prefix");
    }
    {Fixture f;f.put(Fixture::peb+0xA8,0x21);check(throws<fc::UnsupportedCandidateEligibilityPath>([&]{f.relation_baseline();}),"operative failed effective PEB guard became ordinary result");
        check(f.operands.empty()&&f.mode_calls.empty()&&f.events.back()==at("r:",Fixture::peb+0x64),"failed effective PEB guard consumed later receiver");
    }
    {Fixture f;f.fail_read=Fixture::peb+0xB8;check(throws<Missing>([&]{f.relation_baseline();})&&f.operands.empty()&&f.mode_calls.empty(),"missing effective PEB field was bypassed for operative receiver");}
    {Fixture f;f.fail_read=Fixture::operative_mode;check(throws<Missing>([&]{f.relation_baseline();})&&f.operands.size()==1&&f.events.back()==at("r:",Fixture::operative_mode)&&f.mode_calls.empty(),"missing actual receiver vtable had raw/default fallback");}
    {Fixture f;f.hook=[&](const auto& site){if(site=="mode"){f.operand_value=Fixture::next_mode;f.put(Fixture::entity+0x134,2);}};
        check(f.relation_baseline()==1&&f.operands.size()==1&&f.mode_calls[0][0]==Fixture::operative_mode,"actual mode query mutation was cached early or retconned its captured receiver");
        check(f.relation_baseline()==1&&f.operands.size()==2&&f.mode_calls[1]==std::array<U,2>{Fixture::next_mode,0xB30000},"next operative invocation reused earlier actual runtime operand");
    }
    {Fixture f;bool reached=false;f.hook=[&](const auto& site){if(site=="mode"){reached=true;f.put(Fixture::entity+0x134,0xDEADBEEF);throw Missing{};}};
        check(throws<Missing>([&]{f.eligibility_baseline();})&&reached&&f.get(Fixture::entity+0x134)==0xDEADBEEF&&f.events.back()=="mode","actual operative convar throw rolled back partial effect or continued");
        check(f.reads("g:",0x42500B7C)==0&&f.mode_calls.size()==1,"operative convar failure entered later eligibility policy");
    }
    {Fixture f;f.dormant=1;f.put(0x42515DA0,0);f.relation_format_offset=0;
        f.put(Fixture::resource+f.index*4,9);f.put(Fixture::resource+f.other_index*4,9);
        check(f.relation_baseline()==1&&f.formats==2&&f.operands.size()==1,"operative route substituted full relation/format policy");
    }
}
} // namespace

int main(){try{eligibility_gates();relation_modes_and_laziness();type_cache_and_cold_domains();
    update_fields_and_effect_order();update_failures_counts_and_shared_epoch();
    source_bound_baseline_relation_and_eligibility();
    std::cout<<"candidate eligibility: "<<checks<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"candidate eligibility failed after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
