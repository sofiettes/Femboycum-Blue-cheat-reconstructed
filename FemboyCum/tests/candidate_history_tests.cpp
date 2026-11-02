#include "fc/candidate_history.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <functional>
#include <emmintrin.h>
#include <iostream>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace {
using U=std::uint32_t;
using Frame=fc::CandidateCollectionCallFrame;
std::size_t checks{};
void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
U bits(float value){return std::bit_cast<U>(value);}
float number(U value){return std::bit_cast<float>(value);}
struct Binding{U token,count;};
struct MissingOperand final:std::runtime_error{MissingOperand():std::runtime_error("missing actual runtime operand"){} };
struct MissingFrame final:std::runtime_error{MissingFrame():std::runtime_error("missing actual child frame"){} };
struct Fixture final:fc::CandidateStorageEffects,fc::CandidateHistoryEffects,fc::CandidateEntryStateEffects {
    static constexpr U slot=0x10000000,entry=0x12000000,actor=0x200000,context=0x13000000,owner=0x70000000,peb=0x60000000,timing=0x60001000,header=0x410000,metadata=0x400000;
    std::map<U,std::vector<std::uint8_t>> blocks;
    std::vector<Binding> binds;
    std::vector<U> calls,copy_dest,copy_source,copy_count,process_dest,process_actors;
    std::vector<U> operand_calls,float_receivers;
    std::vector<std::array<U,4>> tests,states;
    std::vector<std::array<U,3>> frame_calls;
    std::vector<std::array<U,2>> index_calls;
    std::vector<std::array<U,3>> captured_entities,captured_state_indices,captured_engines;
    std::map<U,U> composition_operands;
    std::vector<double> modulo_inputs;
    std::function<void(U)> hook;
    std::function<void(U)> operand_check;
    std::function<void()> peb_check;
    Frame outer{0x50000000,0x50000200};
    U expected_receiver=actor+8;
    U next_frame=0x51000000,index=1,context_result=context,position_result=0,integer_result=1,float_result=0,test_result=1,entity_result=actor,query_result=123,converted_result=77;
    U fmod_override_call{},fmod_override_value{};
    U format_offset=0x1000,formats{},processes{},mods{},sins{},cosines{},atan64s{},atan32s{};
    std::uint8_t actor_valid=1;
    static constexpr U operative_updater_receiver=0x2D000000,operative_window_receiver=0x2D001000;
    U updater_operand=operative_updater_receiver,window_operand=operative_window_receiver,missing_operand{};
    U expected_query_address=0x40;
    U missing_frame_site{},peb_reads{},process_index=1,expected_process_table=0x310008,expected_process_target=0xF00DBABE;
    bool composed_frames{};
    Fixture(){
        add(slot,0x10940,0);add(entry,0xF100,0);add(actor,0x2000,0);add(context,0x1200,0);add(header,0x200,0);add(metadata,0x100,0);add(0x420000,0x100,0);
        add(0x11000000,0x100,0);add(0x11100000,0x100,0);add(0x11200000,0x100,0);
        add(peb,0x100,0);add(timing,0x100,0);add(owner,0x100,0);add(owner+0x435940,8,0);add(0x2E18D9F8,4,0);add(0x2CF551DC,4,0);add(0x7FFE0000,0x300,0);add(outer.stack_base-0x100,0x500,0xA5);
        set(slot,0x11100000);set(0x11100000,0x11200000);set(0x11200000+4,0x11000000);set(0x11200000+8,2);set(slot+4,0x11000000);set(slot+8,2);set(slot+0xC,0);set(slot+0x10,1);set(0x11000000,entry);set(0x11000004,entry);
        set(actor,0x310000);set(actor+8,0x310008);set(actor+0x1000,metadata);set(metadata,header);set(metadata+0x30,0x420000);set(0x420000,0x100);set(header+0x9C,0);
        global(0x42518540,7);global(0x424B03A8,0);global(0x424FD7A8,0);global(0x424F4AE8,0x1000);global(0x42501CA4,0);global(0x42241C4C,0);global(0x424B1C74,100);global(0x424F4B7C,0);global(0x424F4B18,0x87654321);global(0x4223CA04,timing);global(0x424B004C,owner);global(0x4223F428,0x60002000);add(0x60002000,0x200,0);
        global(0x42501CBC,0);global(0x42500974,0);global(0x42500660,0);global(0x42501CB4,0);global(0x4223DC24,100);global(0x42508430,0);global(0x424AFD68,0x60003000);add(0x60003000,4,0);global(0x424B0020,0x40);
        set(peb+0xA8,0x20);set(timing+0x18,64);set(timing+0x20,bits(1));set(entry+0x94,bits(100));set(entry+0xB4,0x7FFFFFFF);set(entry+0x3C,1);set(0x7FFE0000+0x270,0xADB39A48);
    }
    void add(U address,U size,std::uint8_t fill){check(blocks.emplace(address,std::vector<std::uint8_t>(size,fill)).second,"fixture duplicate block");}
    std::span<std::uint8_t> quiet(U address,U count){auto it=blocks.upper_bound(address);if(it==blocks.begin())throw std::runtime_error("fixture unmapped bytes");--it;U offset=address-it->first;if(offset>it->second.size()||count>it->second.size()-offset)throw std::runtime_error("fixture byte extent address="+std::to_string(address)+" count="+std::to_string(count)+" base="+std::to_string(it->first)+" size="+std::to_string(it->second.size()));return std::span(it->second).subspan(offset,count);}
    void global(U address,U value){add(address,4,0);set(address,value);}
    U get(U address){auto in=quiet(address,4);return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
    void set(U address,U value){auto out=quiet(address,4);for(unsigned i=0;i<4;++i)out[i]=static_cast<std::uint8_t>(value>>(8*i));}
    void byte(U address,std::uint8_t value){quiet(address,1)[0]=value;}
    void hit(U site){calls.push_back(site);if(hook)hook(site);}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{binds.push_back({token,count});return quiet(token,count);}
    U allocate_41da7b7c(U)override{throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U to,U from,U count)override{copy_dest.push_back(to);copy_source.push_back(from);copy_count.push_back(count);hit(0x4200C9A0);auto input=quiet(from,count),out=quiet(to,count);std::memmove(out.data(),input.data(),count);}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unexpected disposal");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unexpected aligned disposal");}
    Frame frame_for_call(U callee,U site,U parent)override{frame_calls.push_back({callee,site,parent});
        if(site==missing_frame_site)throw MissingFrame{};
        if(composed_frames&&callee==0x41574070)return{parent-0x9C,0};
        Frame result{next_frame,next_frame+0x200};if(composed_frames&&callee==0x41B65AC0)result.frame_pointer=result.stack_base+0xC0;if(composed_frames&&callee==0x41B6D170)result.frame_pointer=result.stack_base+0x150;
        next_frame+=0x1000;add(result.stack_base-0x100,0x500,0xA5);return result;}
    U thread_epoch(U tls)override{check(tls==7,"TLS index");return 1;}
    U peb_object()override{++peb_reads;if(peb_check)peb_check();return peb;}
    U actor_index_virtual28(U receiver)override{check(receiver==expected_receiver,"index receiver");hit(0x28);return index;}
    U actor_index_virtual28_from_vtable(U receiver,U table)override{index_calls.push_back({receiver,table});return actor_index_virtual28(receiver);}
    U integer_virtual34(U)override{hit(0x34);return integer_result;}
    U float_virtual30_return_bits(U receiver)override{check(receiver==0x2E18D9F8||receiver==operative_updater_receiver||receiver==operative_window_receiver,"float receiver");float_receivers.push_back(receiver);hit(0x30);return float_result;}
    U instruction_operand_word(U cell)override{operand_calls.push_back(cell);if(operand_check)operand_check(cell);if(missing_operand==cell)throw MissingOperand{};
        if(cell==0x413F96CF)return updater_operand;if(cell==0x41400CDE)return window_operand;
        const auto found=composition_operands.find(cell);if(found==composition_operands.end())throw MissingOperand{};return found->second;}
    U actor_index_virtual28_from_target(U receiver,U table,U target)override{captured_state_indices.push_back({receiver,table,target});check((receiver==actor+8&&table==expected_process_table||receiver==0x220008&&table==0x320008)&&target==expected_process_target,"actual processor index target differs");hit(0xD541);return process_index;}
    U convar_integer_virtual34_from_target(U,U,U)override{throw std::runtime_error("unexpected actual processing convar");}
    std::uint8_t engine_virtual174_al_from_target(U receiver,U table,U target)override{captured_engines.push_back({receiver,table,target});hit(0x174);return 1;}
    U context_41343b20(U)override{hit(0x41343B20);return context_result;}
    U history_index_413341e0(U,U)override{hit(0x413341E0);return 0;}
    U history_4135f0e0(U,U)override{hit(0x4135F0E0);return position_result;}
    U fallback_414f2d80_eax()override{throw std::runtime_error("unexpected whole fallback callback");}
    void format_41bc0660(U format,U studio,U table,U property)override{++formats;check(std::string(reinterpret_cast<const char*>(quiet(format,16).data()))=="%s %s %s is 0\n","format bytes");check(std::string(reinterpret_cast<const char*>(quiet(studio,16).data()))=="m_pStudioHdr","studio bytes");check(std::string(reinterpret_cast<const char*>(quiet(table,32).data()))=="DT_BaseAnimating","table bytes");check(std::string(reinterpret_cast<const char*>(quiet(property,32).data()))=="m_hLightingOrigin","property bytes");hit(0x41BC0660);set(0x424F4AE8,format_offset);}
    void fill_4200cf20(U,std::uint8_t,U)override{throw std::runtime_error("unexpected fill");}
    std::uint8_t test_413ffe80_al(U object,U value,U option,fc::CandidateStorageEffects& storage)override{check(&storage==static_cast<fc::CandidateStorageEffects*>(this),"test shared storage");tests.push_back({object,value,option,0});hit(0x413FFE80);return static_cast<std::uint8_t>(test_result);}
    void state_41b65ac0(U output,U object,U time,U option,fc::CandidateStorageEffects& storage)override{check(&storage==static_cast<fc::CandidateStorageEffects*>(this),"state shared storage");states.push_back({output,object,time,option});byte(output,0);std::fill(quiet(output+4,0x2C).begin(),quiet(output+4,0x2C).end(),std::uint8_t{0});hit(0x41B65AC0);}
    void process_41b6d170(U object,U matrix,U mask,U,fc::CandidateStorageEffects& storage)override{check((object==actor||object==0x220000)&&mask==0x7FF00&&&storage==static_cast<fc::CandidateStorageEffects*>(this),"process contract");process_dest.push_back(matrix);process_actors.push_back(object);++processes;hit(0x41B6D170);}
    U query_413130e0(U address)override{check(address==expected_query_address,"time getter property address");hit(0x413130E0);return query_result;}
    U conversion_414f2a50(U value)override{check(value==query_result,"time getter conversion input");hit(0x414F2A50);return converted_result;}
    U entity_virtual0c(U receiver,U value)override{check(receiver==0x2CF551DC&&value==1,"entity lookup arguments");hit(0xC);return entity_result;}
    U entity_virtual0c_from_target(U receiver,U target,U value)override{captured_entities.push_back({receiver,target,value});hit(0xC);return entity_result;}
    std::uint8_t actor_virtual278_al(U value)override{check(value==actor,"actor gate receiver");hit(0x278);return actor_valid;}
    U fmod_42031040_binary32(double value,double modulus)override{check(modulus==360.0,"modulus");modulo_inputs.push_back(value);++mods;hit(0x42031040);return mods==fmod_override_call?fmod_override_value:bits(static_cast<float>(std::fmod(value,modulus)));}
    U sin_420338d0_binary32(double value)override{++sins;hit(0x420338D0);return bits(static_cast<float>(std::sin(value)));}
    U cos_42030390_binary32(double value)override{++cosines;hit(0x42030390);return bits(static_cast<float>(std::cos(value)));}
    std::uint64_t atan2_4202f7d0_binary64(double y,double x)override{++atan64s;hit(0x4202F7D0);return std::bit_cast<std::uint64_t>(std::atan2(y,x));}
    U atan2_4202f7d0_binary32(double y,double x)override{++atan32s;hit(0x4202F7D0);return bits(static_cast<float>(std::atan2(y,x)));}
    U select(U a=0){return fc::select_candidate_history_ordinary(slot,a,actor,outer,*this,*this);}
    U update(U a=0,U out=0x16000000){if(!blocks.contains(out))add(out,4,0xCC);return fc::update_candidate_history_state_ordinary(slot,a,actor,out,outer,*this,*this);}
    U update_baseline(U a=0,U out=0x16000000){if(!blocks.contains(out))add(out,4,0xCC);return fc::update_candidate_history_state_baseline_ordinary(slot,a,actor,out,outer,*this,*this,*this);}
    void baseline_inputs(){add(operative_updater_receiver,4,0);set(operative_updater_receiver,0x2D010000);add(operative_window_receiver,4,0);set(operative_window_receiver,0x2D011000);}
    void prepare(U value=0,U option=1){fc::prepare_candidate_history_entry_ordinary(entry,value,option,outer,*this,*this);}
    void prepare_baseline(U value=0,U option=1){fc::CandidateHistoryBaselineComponents components{*this,*this};fc::prepare_candidate_history_entry_baseline_ordinary(entry,value,option,outer,*this,*this,components);}
    U select_baseline(U a=0){fc::CandidateHistoryBaselineComponents components{*this,*this};return fc::select_candidate_history_baseline_ordinary(slot,a,actor,outer,*this,*this,components);}
    void heavy(){set(0x42241C4C,1);set(slot+0x10,0);set(context+0x4C,0);set(entry+0x94,bits(100));set(context+0xF04+0x1C,bits(100));}
    void pose(U pointer,float x,float y,float z,float time){set(pointer+4,bits(x));set(pointer+8,bits(y));set(pointer+0xC,bits(z));set(pointer+0x1C,bits(time));}
    void identity(U pointer,float x=0,float y=0,float z=0){for(U i=0;i<12;++i)set(pointer+i*4,0);set(pointer,bits(1));set(pointer+0x14,bits(1));set(pointer+0x28,bits(1));set(pointer+0xC,bits(x));set(pointer+0x1C,bits(y));set(pointer+0x2C,bits(z));}
};
template<class Call>void failure(Call call,const char* message){bool caught=false;try{call();}catch(const std::exception&){caught=true;}check(caught,message);}
float normalized(float x){if(!std::isfinite(x))x=0;float r=std::fmod(x,360.0f);if(r>180)r-=360;if(r<-180)r+=360;return r;}
void angular_cases(){
    Fixture f;
    for(int a=-1080;a<=1080;a+=37)for(int b=-900;b<=900;b+=83){float first=static_cast<float>(a),second=static_cast<float>(b);U result=fc::history_angular_delta_return_bits_ordinary(bits(first),bits(second),f.outer,f,f);float expected=normalized(normalized(first)-normalized(second));check(number(result)==expected,"independent angle grid");}
    for(U first:{0u,0x80000000u,1u,0x80000001u,0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u}){U result=fc::history_angular_delta_return_bits_ordinary(first,bits(7),f.outer,f,f);float expected=normalized(normalized(number(first))-7);check(number(result)==expected,"angle classification and raw signed input");check(f.get(f.outer.stack_base+0x24)==0&&f.get(f.outer.stack_base+0x28)==0&&f.get(f.outer.stack_base+0x2C)==0,"angle packed high lanes defined");}
    for(unsigned stop=1;stop<=3;++stop){Fixture x;unsigned seen{};x.hook=[&](U site){if(site==0x42031040&&++seen==stop)throw std::runtime_error("math failure");};failure([&]{fc::history_angular_delta_return_bits_ordinary(bits(720),bits(15),x.outer,x,x);},"angle actual failure");check(seen==stop,"angle failure position");if(stop==1)check(x.get(x.outer.stack_base+0x1C)==0xA5A5A5A5,"first narrowing retained on throw");else check(x.get(x.outer.stack_base+0x1C)==0,"first narrowing published");}
}
void short_and_metadata(){
    {Fixture f;f.set(Fixture::slot+0x10,0);check(f.select()==0&&f.calls.empty(),"empty selector is lazy");}
    for(U delta:{0u,1u,2u,3u,0xFFFFFFFFu,0xFFFFFFFEu,0x80000000u}){Fixture f;f.byte(Fixture::entry+0xB1,8);f.set(0x60002000+0x16C,delta);U expected=(delta<=2||delta>=0xFFFFFFFE)?Fixture::entry:0;check(f.select()==expected,"marked record magnitude");check(f.calls.empty(),"marked record skips all queries");if(expected)check(f.get(Fixture::entry+0xAC)==0x87654321,"marked current stamp");}
    {Fixture f;f.context_result=0;check(f.select()==0,"null selector context");check(f.calls==std::vector<U>({0x28,0x41343B20}),"null context read order");}
    {Fixture f;f.set(0x42241C4C,1);f.set(Fixture::context+0xB0,1);check(f.select()==0,"gated context count");}
    {Fixture f;f.set(0x424F4AE8,0);check(f.select()==Fixture::entry,"diagnostic then real updater fast branch");check(f.formats==1,"one diagnostic");check(f.get(f.outer.stack_base+0x30)==0,"updater output starts zero");}
    {Fixture f;f.set(Fixture::actor+0x1000,0);check(f.select()==0,"missing metadata pointer");check(std::find(f.calls.begin(),f.calls.end(),0x413341E0u)==f.calls.end(),"metadata rejection skips updater");}
    {Fixture f;f.set(0x424B03A8,2);failure([&]{f.select();},"cold selector cache");check(f.copy_dest.empty(),"cold selector retains matrices");}
    {Fixture f;check(f.update()==1,"updater ordinary fast mode");check(f.get(0x16000000)==0xCCCCCCCC,"fast updater retains output");check(f.calls==std::vector<U>({0x28,0x41343B20,0x28,0x28,0x413341E0,0x4135F0E0}),"updater index/query order");}
}
void updater_paths(){
    {Fixture f;f.heavy();f.pose(Fixture::context+0xF04,1,2,3,100);f.set(Fixture::context+0xF04+0x20,bits(17));f.set(Fixture::context+0xF04+0x28,bits(30));f.set(Fixture::context+0xF04+0x2C,bits(40));f.set(Fixture::entry+0x34,bits(7));f.set(Fixture::entry+0x38,bits(8));f.set(Fixture::entry+0x80,0xABCDEF00);f.byte(Fixture::context+0xF04,3);check(f.update()==2,"fallback state publication");check(f.get(Fixture::slot+0x1870)==bits(1)&&f.get(Fixture::slot+0x1878)==bits(3),"chosen pose origin");check(f.get(Fixture::slot+0x18A8)==bits(17)&&f.get(Fixture::slot+0x18D8)==bits(30)&&f.get(Fixture::slot+0x18D4)==bits(40),"later native overrides");check(f.get(Fixture::slot+0x18F0)==0xABCDEF03,"raw chosen byte OR");check(f.quiet(Fixture::slot+0x1915,2)[0]==1,"state ready byte");check(f.get(f.outer.stack_base+0x38)==0&&f.get(f.outer.stack_base+0x3C)==0&&f.get(f.outer.stack_base+0x40)==0,"updater full CVTT packed lanes");}
    {Fixture f;f.heavy();f.set(Fixture::peb+0xA8,0);failure([&]{f.update();},"updater PEB guard");check(f.get(f.outer.stack_base+0x48)==0x20,"guard spill before failure");check(f.copy_dest.empty(),"updater guard no copies");}
    {Fixture f;f.heavy();f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,100);f.pose(0x14000000,1,2,3,100);f.pose(0x14000038,0,0,0,101);f.byte(0x14000001,1);f.byte(0x14000039,1);check(f.update(100)==2,"reverse history chooses bounded sample");check(f.get(Fixture::slot+0x1870)==bits(1),"reverse sample published");}
    for(bool valid:{false,true}){Fixture f;f.heavy();f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1));f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,1);f.pose(0x14000000,1000,0,0,1);f.pose(0x14000038,0,0,0,1.01f);f.byte(0x14000001,1);f.byte(0x14000039,1);check(f.update(valid?101u:0u)==2,"reverse distance invokes real window");check(f.get(Fixture::slot+0x1904)==bits(valid?1.01f:1.0f),"real window selects candidate vs fallback");check(std::count(f.calls.begin(),f.calls.end(),0x30u)==2,"real window float call executed");check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x41400BF0&&c[1]==0x413F9AC3;}),"real window actual child frame");}
}
void diagnostic_argument_store_prefix(){
    for(bool prepare:{false,true})for(bool fail:{false,true}){
        Fixture f;f.set(0x424F4AE8,0);bool observed=false,caught=false;
        if(prepare){f.set(Fixture::entry+0xB4,0xFFFFFFFFu);f.test_result=0;}
        const U s=f.outer.stack_base;
        const std::array<U,4> expected=prepare?std::array<U,4>{s+0x90,s+0x70,s+0x40,s+0x60}:
            std::array<U,4>{s+0xB0,s+0x60,s+0x30,s+0x50};
        f.hook=[&](U site){if(site==0x41BC0660){
            observed=true;
            for(U i=0;i<4;++i)check(f.get(s-4*(i+1))==expected[i],"formatter native PUSH store prefix");
            if(prepare)check(f.states.size()==1&&f.copy_dest.empty(),"prepare formatter retains prior state before copy");
            if(fail)throw std::runtime_error("diagnostic formatter failure");
        }};
        try{if(prepare)f.prepare(bits(2),1);else check(f.select()==Fixture::entry,"selection diagnostic success");}
        catch(const std::exception&){caught=true;}
        check(observed&&caught==fail&&f.formats==1,"diagnostic formatter reached exact success/throw stage");
        if(fail){
            for(U i=0;i<4;++i)check(f.get(s-4*(i+1))==expected[i],"formatter throw retains native PUSH stores");
            check(f.get(0x424F4AE8)==0&&f.copy_dest.empty(),"formatter throw skips cache reload and copies");
            if(prepare)check(f.get(Fixture::entry+0xB4)==0xFFFFFFFFu,"formatter throw retains entry completion marker");
        }else if(prepare)check(f.processes==1&&f.get(Fixture::entry+0xB4)==0,"prepare diagnostic normal continuation");
    }
}

void prepare_paths(){
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(f.outer.stack_base+0xF0,0xDEADBEEF);f.set(f.outer.stack_base+0xF4,0xC0FFEE77);f.prepare(bits(2),1);check(f.tests.size()==1&&f.tests[0][1]==0xDEADBEEF&&f.tests[0][2]==0xC0FFEE00,"prepare independent raw nested seed");check(f.states.empty(),"test true skips prepare rest");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.entity_result=0;f.prepare();check(f.states.empty()&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF,"null entity retains entry");}
    for(U option:{0u,1u,0xFFFFFF00u,0xABCDEF01u}){Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.set(f.outer.stack_base+0xBC,0x123456FF);f.prepare(bits(2.5f),option);check(f.states.size()==1&&f.states[0][3]==0x12345601,"state constructor preserves own high24 seed");check(f.states[0][2]==bits((option&255)?2.5f:77.0f),"prepare low option byte only");check(f.processes==1&&f.get(Fixture::entry+0xB4)==0,"full prepare normal completion");check(f.get(f.outer.stack_base+0xD4)==f.get(Fixture::entry)&&f.get(f.outer.stack_base+0xE0)==f.get(Fixture::entry+0x38),"prepared packed entry state");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(Fixture::entry+0xB0,0xE0);f.test_result=0;f.prepare(bits(1),1);check(f.process_dest==std::vector<U>({Fixture::entry+0x78C0,Fixture::entry+0x90C0,Fixture::entry+0xA8C0,Fixture::entry+0xC0C0,Fixture::entry+0xD8C0}),"all prepare flag branches");check(f.copy_source==std::vector<U>({Fixture::entry+0xC0,Fixture::entry+0x18C0,Fixture::entry+0x30C0,Fixture::entry+0x48C0,Fixture::entry+0x60C0}),"prepare exact source order");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.add(0x15000000,0x100,0);f.set(0x15000000+0xB4,0xBADC0FFE);f.hook=[&](U site){if(site==0x41B6D170)f.set(f.outer.stack_base+0xC,0x15000000);};f.prepare();check(f.get(Fixture::entry+0xB4)==0&&f.get(0x15000000+0xB4)==0xBADC0FFE,"prepare restored entry cached before process");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.hook=[](U site){if(site==0x41B65AC0)throw std::runtime_error("state failure");};failure([&]{f.prepare(bits(3),1);},"state failure");check(f.states.size()==1,"injected state constructor throw was reached");check(f.get(f.outer.stack_base+0xB8)==bits(3)&&f.get(f.outer.stack_base+0xBC)==0xA5A5A501,"state failure initialized prefix");check(f.copy_dest.empty()&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF,"state failure skips copy/publication");}
}

void live_aliases_and_exceptional_values(){
    {Fixture f;f.context_result=0;f.expected_receiver=f.outer.stack_base+0x4C;f.set(f.expected_receiver,0x12345678);check(fc::select_candidate_history_ordinary(Fixture::slot,0,f.outer.stack_base+0x44,f.outer,f,f)==0,"coherent frame actor alias");check(f.index_calls==std::vector<std::array<U,2>>({{f.expected_receiver,0x12345678}}),"selector captures vtable before saved network store");check(f.get(f.expected_receiver)==f.expected_receiver,"selector saved network store remains");}

    {Fixture f;f.binds.clear();f.select();check(f.binds.size()>7,"selector binding sequence");const U expected[]={f.outer.frame_pointer+8,f.outer.frame_pointer+0xC,Fixture::slot+0x10,Fixture::slot+8,Fixture::slot+0xC,Fixture::slot+4,0x11000000};for(unsigned i=0;i<7;++i)check(f.binds[i].token==expected[i],"native selector ring field acquisition order");}
    {Fixture f;f.add(0x210000,0x20,0);f.set(0x210008,0x12345678);f.hook=[&](U site){if(site==0x41343B20)f.set(f.outer.stack_base+0x68,0x210000);};check(f.update()==1,"redirected actor argument fast updater");check(f.index_calls==std::vector<std::array<U,2>>({{Fixture::actor+8,0x310008},{Fixture::actor+8,0x310008},{Fixture::actor+8,0x12345678}}),"third call cached receiver and fresh dispatch table");}
    {Fixture f;f.set(0x424F4AE8,0);f.add(0x15000000,0x100,0);f.hook=[&](U site){if(site==0x41BC0660)f.set(f.outer.stack_base+0x2C,0x15000000);};check(f.select()==Fixture::entry,"formatter cannot replace already cached entry");check(f.get(Fixture::entry+0xAC)==0x87654321&&f.get(0x15000000+0xAC)==0,"cached entry receives fast stamp");}
    {Fixture f;f.heavy();f.add(0x19000000,0xC0,0);f.set(0x19000000+0x94,bits(100));f.set(0x19000000+0x30,bits(33));f.hook=[&](U site){if(site==0x4135F0E0)f.set(f.outer.stack_base+0x14,0x19000000);};check(f.update()==2,"live saved latest entry after query");check(f.get(Fixture::slot+0x18A0)==bits(33),"publication uses fresh local14 entry");}
    for(U interval:{0u,0x7F800000u,0x7FC12345u,bits(-1)}){Fixture f;f.heavy();f.set(Fixture::timing+0x20,interval);check(f.update()==2,"exceptional interval ordinary control");check(f.get(f.outer.stack_base+0x38)==0&&f.get(f.outer.stack_base+0x3C)==0&&f.get(f.outer.stack_base+0x40)==0,"exceptional interval packed lanes");}
    {Fixture f;f.heavy();f.float_result=0x7FC12345;check(f.update()==2,"NaN virtual time follows MAXSS/CVTT path");check(f.get(f.outer.stack_base+0x34)==0xCF000000,"NaN conversion indefinite promoted tofloat");}
    for(std::array<U,3> input:std::vector<std::array<U,3>>{{0x80000000,0,0x80000000},{0,0x80000000,0},{bits(-360),0,0x80000000},{bits(360),0,0}}){Fixture f;check(fc::history_angular_delta_return_bits_ordinary(input[0],input[1],f.outer,f,f)==input[2],"angle raw signed zero");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.hook=[&](U site){if(site==0x413FFE80)f.set(f.outer.frame_pointer+0xC,0);};f.prepare(bits(2.5f),1);check(f.states[0][2]==bits(77),"prepare option reread after nested test");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.test_result=0;f.set(Fixture::entry+0xB0,0xE0);f.set(Fixture::header+0x9C,128);unsigned copies{};f.hook=[&](U site){if(site==0x4200C9A0&&++copies==1)f.set(f.outer.stack_base+0x38,0);};f.prepare();check(f.copy_count==std::vector<U>({0x1800,0,0,0,0}),"subsequent prepare copies reread byte count");check(f.processes==5,"zero copies still invoke actual process");}
    {Fixture f;f.heavy();f.set(Fixture::entry+0x40,0);f.set(0x60002000+0x16C,1);f.set(0x42501CBC,100);f.set(Fixture::context+0xF04+0x10,bits(3));f.global(0x310100,0);f.set(0x42501CA4,0x310100);unsigned integers{};f.hook=[&](U site){if(site==0x34&&++integers==2){f.integer_result=0;f.set(0x42241C4C,0);f.set(Fixture::slot+0x18B0,3);}};check(f.update()==2,"late convar mode update");check(integers==2&&f.quiet(Fixture::slot+0x1916,1)[0]==1,"late convar reloads live state18B0");}
    for(bool valid:{false,true}){Fixture f;f.heavy();f.set(Fixture::slot+0x10,3);f.set(Fixture::slot+8,4);f.set(0x11200000+8,4);f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1.01f));f.pose(Fixture::context+0xF04,0,0,0,1);f.add(0x18000000,0xA0,0);f.set(0x11000004,0x18000000);f.set(0x18000000,bits(1000));f.set(0x18000000+0x94,bits(1.02f));f.add(0x16001000,4,0xDD);f.add(0x1A000000,0x10940,0);f.add(0x1B000000,0x38,0);f.pose(0x1B000000,4,5,6,1);unsigned floats{};f.hook=[&](U site){if(site==0x30){++floats;if(floats==1&&valid){f.set(f.outer.stack_base+0x64,101);f.set(f.outer.stack_base+0x6C,0x16001000);}if(floats==2&&!valid){f.set(f.outer.stack_base+0x2C,0x1A000000);f.set(f.outer.stack_base+0x1C,0x1B000000);}}};check(f.update(0)==(valid?1u:2u),"ring discontinuity real window result");check(floats==2,"ring discontinuity calls real window");if(valid){check(f.get(0x16001000)==Fixture::entry&&f.get(0x16000000)==0xCCCCCCCC,"successful ring uses live output pointer");}else{check(f.get(0x1A000000+0x1904)==bits(1)&&f.quiet(0x1A000000+0x1916,1)[0]==1&&f.get(0x1A000000+0x1870)==bits(4)&&f.get(Fixture::slot+0x1904)==0,"unsuccessful ring restores live2C/1C and carries ordered comparison");}}
}

void setup_correction(Fixture& f,U flags=0){f.heavy();f.set(Fixture::slot+0x10,1);f.set(Fixture::context+0xB0,2);f.set(Fixture::context+0xA0,0x11100000);f.set(Fixture::context+0xAC,1);f.add(0x17000000,4,0);f.set(0x11000004,0x17000000);f.set(Fixture::entry,bits(1000));f.pose(Fixture::context+0xF04,10,20,30,100);f.set(Fixture::context+0xF04+0x28,bits(90));f.set(Fixture::entry+0xB0,flags);f.set(Fixture::header+0x9C,1);for(U off:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})f.identity(Fixture::entry+off,1000,0,0);}
void final_call_and_math_edges(){
    {Fixture f;setup_correction(f);bool changed_pitch=false,changed_translation=false;f.hook=[&](U site){if(site==0x420338D0&&!f.frame_calls.empty()){U current=f.frame_calls.back()[0],stack=f.next_frame-0x1000;if(current==0x41573520&&!changed_pitch){f.set(f.get(stack+0x78),bits(30));changed_pitch=true;}if(current==0x415730C0&&!changed_translation){f.set(f.get(stack+0x80),bits(1234));changed_translation=true;}}};check(f.select()==Fixture::slot+0x1870,"CRT mutated live angle and translation cells");check(changed_pitch&&changed_translation,"both actual CRT mutations applied");check(std::fabs(number(f.get(Fixture::slot+0x1950))+0.5f)<0.001f&&f.get(Fixture::slot+0x193C)==bits(1234),"later angle/translation acquisitions remain live");}

    {Fixture f;f.hook=[&](U site){if(site==0x42031040&&f.mods==1)f.set(f.outer.stack_base+0x44,bits(30));};check(fc::history_angular_delta_return_bits_ordinary(bits(90),bits(0),f.outer,f,f)==bits(60),"CRT mutation reaches fresh second angular input");}
    {Fixture f;f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(Fixture::entry+0xB0,0xE0);f.test_result=0;f.add(0x220000,0x2000,0);f.hook=[&](U site){if(site==0x41B6D170&&f.processes==1)f.set(f.outer.stack_base+0x3C,0x220000);};f.prepare();check(f.process_actors==std::vector<U>({Fixture::actor,Fixture::actor,Fixture::actor,Fixture::actor,0x220000}),"middle process actors cached and final40 freshly restored");}
    for(bool nan:{false,true}){Fixture f;setup_correction(f);for(U i=0;i<12;++i)f.set(Fixture::entry+0xC0+i*4,0);f.set(Fixture::entry+0xCC,bits(1000));if(nan)f.set(Fixture::entry+0xC0,0x7FC12345);check(f.select()==Fixture::slot+0x1870,"epsilon/unordered matrix path completes");check(f.atan64s==2&&f.atan32s==0,"epsilon/unordered branch skips roll atan2");if(nan)check(std::isnan(number(f.get(Fixture::slot+0x1930))),"unordered matrix result remains NaN");else check(std::fabs(number(f.get(Fixture::slot+0x1930))-1)<0.001f,"zero matrix angle fallback rebuilds identity");}
    {Fixture f;setup_correction(f);f.fmod_override_call=3;f.fmod_override_value=0x7FC12345;check(f.select()==Fixture::slot+0x1870,"NaN delta native unordered early return");check(f.sins==0&&f.cosines==0&&f.atan64s==0&&f.atan32s==0,"NaN delta skips all matrix math calls");check(f.get(Fixture::slot+0x1930)==bits(1)&&f.get(Fixture::slot+0x193C)==bits(10),"NaN delta retains orientation after translation");}
    {Fixture f;setup_correction(f,0xE0);f.hook=[](U site){if(site==0x420338D0)throw std::runtime_error("matrix CRT failure");};failure([&]{f.select();},"matrix actual call failure");check(f.sins==1,"injected first matrix CRT throw was reached");check(f.copy_dest.size()==5&&f.get(Fixture::slot+0x193C)==bits(10),"matrix failure retains completed copies and translation");check(f.get(Fixture::slot+0x1924)==0xFFFFFFFF&&f.get(Fixture::slot+0x1920)==0,"matrix failure skips final flags/counter");}
    for(bool no_change:{false,true}){Fixture f;setup_correction(f);if(no_change){f.set(Fixture::entry,0);f.set(Fixture::context+0xAC,0);f.set(0x11000004,Fixture::entry);f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);f.pose(0x14100000,0,0,0,100);f.pose(0x14000000,0,0,0,100);f.pose(0x14000038,0,0,0,101);f.byte(0x14000001,1);f.byte(0x14000039,1);f.set(Fixture::context+0xF04+0x28,0);}f.add(0x1A000000,0x10940,0xA5);f.add(0x1C000000,12,0);f.hook=[&](U site){if(site==0x413FFE80){f.set(f.outer.stack_base+0x4C,0x1C000000);f.set(f.outer.stack_base+0x90,0x1A000000);}};check(f.select(no_change?100u:0u)==0x1C000000,"final prepare returns fresh redirected4C");check(f.tests.size()==1&&f.tests[0][0]==Fixture::slot+0x1870,"prepare receives pre-call captured pointer");check(f.get(Fixture::slot+0x1924)==0x7FFFFFFF&&f.get(0x1A000000+0x1924)==0xA5A5A5A5,"final counter uses cached slot despite90 mutation");if(no_change)check(f.sins==0&&f.get(f.outer.stack_base+0x90)==0x1A000000,"no-correction final path retains incoming pair until callback");}
}
void selection_correction(){
    for(bool rotate:{false,true}){Fixture f;f.heavy();f.set(Fixture::slot+0x10,1);f.set(Fixture::context+0xB0,2);f.set(Fixture::context+0xA0,0x11100000);f.set(Fixture::context+0xAC,1);f.add(0x17000000,4,0);f.set(0x11000004,0x17000000);f.set(Fixture::entry,bits(1000));f.pose(Fixture::context+0xF04,10,20,30,100);f.set(Fixture::context+0xF04+0x28,bits(rotate?90.0f:0.0f));f.set(Fixture::entry+0xB0,0xE0);f.set(Fixture::header+0x9C,1);for(U off:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})f.identity(Fixture::entry+off,1000,0,0);f.set(f.outer.stack_base+0xD8,0xDEADBEEF);f.set(f.outer.stack_base+0xDC,0x12345678);check(f.select()==Fixture::slot+0x1870,"corrected selector returns live summary token");check(f.copy_dest.size()==5,"all corrected source matrix copies");check(f.get(Fixture::slot+0x1920)==0xE0&&f.get(Fixture::slot+0x1924)==0x7FFFFFFF,"correction final flags and counter");for(U off:{0x1930u,0x3130u,0x4930u,0x6130u,0x7930u}){check(std::fabs(number(f.get(Fixture::slot+off+0xC))-10)<0.001f&&std::fabs(number(f.get(Fixture::slot+off+0x1C))-20)<0.001f&&std::fabs(number(f.get(Fixture::slot+off+0x2C))-30)<0.001f,"actual rotation preserves translated center");check(std::fabs(number(f.get(Fixture::slot+off))-(rotate?0.0f:1.0f))<0.001f,"actual rotation basis");}check(f.sins==(rotate?30u:0u)&&f.cosines==f.sins,"actual six trig calls per matrix");check(f.atan64s==(rotate?10u:0u)&&f.atan32s==(rotate?5u:0u),"actual atan2 narrowing sites");check(std::count_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x413F4620;})==1,"real special transform frame");auto prepare_frame=std::find_if(f.frame_calls.begin(),f.frame_calls.end(),[](auto c){return c[0]==0x413F3AC0;});check(prepare_frame!=f.frame_calls.end(),"real prepare dependency");check(f.get(f.outer.stack_base-8)==0xDEADBEEF&&f.get(f.outer.stack_base-4)==0x12345600,"selection own independent seed");}
}

void reverse_window_inputs(Fixture& f){
    f.heavy();f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1));
    f.add(0x14000000,0x100,0);f.add(0x14100000,0x100,0);f.position_result=0x14100000;
    f.set(Fixture::context+0xF3C,0x14000000);f.set(Fixture::context+0xF40,0x14000070);
    f.pose(0x14100000,0,0,0,1);f.pose(0x14000000,1000,0,0,1);f.pose(0x14000038,0,0,0,1.01f);
    f.byte(0x14000001,1);f.byte(0x14000039,1);
}
void ring_window_inputs(Fixture& f){
    f.heavy();f.set(Fixture::slot+0x10,3);f.set(Fixture::slot+8,4);f.set(0x11200000+8,4);
    f.set(Fixture::timing+0x20,bits(0.01f));f.set(Fixture::entry+0x94,bits(1.01f));f.pose(Fixture::context+0xF04,0,0,0,1);
    f.add(0x18000000,0xA0,0);f.set(0x11000004,0x18000000);f.set(0x18000000,bits(1000));f.set(0x18000000+0x94,bits(1.02f));
}
void operative_updater_receiver_and_windows(){
    {Fixture f;f.missing_operand=0x413F96CF;f.blocks.erase(Fixture::peb);
        check(f.update_baseline()==1&&f.operand_calls.empty()&&f.float_receivers.empty(),"fast operative updater demanded unused PEB/receiver input");
        check(f.get(0x16000000)==0xCCCCCCCC,"fast operative updater changed retained output");
    }
    {Fixture raw,baseline;raw.heavy();baseline.heavy();baseline.baseline_inputs();
        baseline.operand_check=[&](U cell){check(cell==0x413F96CF&&baseline.get(baseline.outer.stack_base+0x48)==0x20&&baseline.get(baseline.outer.stack_base+0x30)==0xA5A5A5A5,"actual updater MOV consumed before retained guard/spill or after float return");};
        check(raw.update()==2&&baseline.update_baseline()==2,"operative updater full publication differs");
        check(baseline.operand_calls==std::vector<U>{0x413F96CF}&&baseline.float_receivers==std::vector<U>{Fixture::operative_updater_receiver},"operative updater used captured raw receiver");
        check(std::equal(raw.quiet(Fixture::slot,0x10940).begin(),raw.quiet(Fixture::slot,0x10940).end(),baseline.quiet(Fixture::slot,0x10940).begin()),"same-input operative updater changed real inline publication policy");
        check(baseline.get(baseline.outer.stack_base+0x48)==Fixture::operative_updater_receiver,"actual receiver was not stored to native local48");
    }
    {Fixture f;f.heavy();f.baseline_inputs();check(f.update()==2&&f.operand_calls.empty()&&f.float_receivers==std::vector<U>{0x2E18D9F8},"raw updater implicitly selected available operative provider");}
    for(bool valid:{false,true}){
        Fixture raw,baseline;reverse_window_inputs(raw);reverse_window_inputs(baseline);baseline.baseline_inputs();const U a=valid?101u:0u;
        check(raw.update(a)==2&&baseline.update_baseline(a)==2,"operative reverse-window ordinary result differs");
        check(baseline.operand_calls==std::vector<U>({0x413F96CF,0x41400CDE})&&baseline.float_receivers==std::vector<U>({Fixture::operative_updater_receiver,Fixture::operative_window_receiver}),"reverse-window child silently selected raw window receiver");
        check(std::any_of(baseline.frame_calls.begin(),baseline.frame_calls.end(),[](auto frame){return frame[0]==0x41400BF0&&frame[1]==0x413F9AC3;}),"operative reverse-window lost actual child frame binding");
        check(baseline.get(Fixture::slot+0x1904)==bits(valid?1.01f:1.0f)&&std::equal(raw.quiet(Fixture::slot,0x10940).begin(),raw.quiet(Fixture::slot,0x10940).end(),baseline.quiet(Fixture::slot,0x10940).begin()),"operative reverse-window replaced actual selection/publication policy");
    }
    {Fixture f;reverse_window_inputs(f);f.baseline_inputs();unsigned floats{};
        f.hook=[&](U site){if(site==0x30&&++floats==1)f.window_operand=Fixture::operative_updater_receiver;};
        f.operand_check=[&](U cell){if(cell==0x41400CDE){const U child=f.next_frame-0x1000;check(f.get(child)==bits(101)&&f.get(child+4)==bits(0.01f)&&f.get(child+0xC)==0x20&&f.get(child+8)==0xA5A5A5A5,"nested receiver acquired before actual child conversion/guard");}};
        check(f.update_baseline(101)==2&&f.float_receivers==std::vector<U>({Fixture::operative_updater_receiver,Fixture::operative_updater_receiver}),"child runtime receiver was acquired before actual parent callback mutation");
        check(f.operand_calls==std::vector<U>({0x413F96CF,0x41400CDE})&&f.get(Fixture::slot+0x1904)==bits(1.01f),"late child acquisition changed actual inline selection");
    }
    for(bool valid:{false,true}){
        Fixture f;ring_window_inputs(f);f.baseline_inputs();f.add(0x16001000,4,0xDD);f.add(0x1A000000,0x10940,0);f.add(0x1B000000,0x38,0);f.pose(0x1B000000,4,5,6,1);unsigned floats{};
        f.hook=[&](U site){if(site==0x30){++floats;if(floats==1&&valid){f.set(f.outer.stack_base+0x64,101);f.set(f.outer.stack_base+0x6C,0x16001000);}if(floats==2&&!valid){f.set(f.outer.stack_base+0x2C,0x1A000000);f.set(f.outer.stack_base+0x1C,0x1B000000);}}};
        check(f.update_baseline(0)==(valid?1u:2u)&&floats==2,"operative ring-window did not execute real child policy");
        check(f.operand_calls==std::vector<U>({0x413F96CF,0x41400CDE})&&f.float_receivers==std::vector<U>({Fixture::operative_updater_receiver,Fixture::operative_window_receiver}),"ring-window child lost same required operand provider");
        check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto frame){return frame[0]==0x41400BF0&&frame[1]==0x413F9A6B;}),"operative ring-window actual callsite differs");
        if(valid)check(f.get(0x16001000)==Fixture::entry&&f.get(0x16000000)==0xCCCCCCCC,"operative successful ring-window ignored live output pointer");
        else check(f.get(0x1A000000+0x1870)==bits(4)&&f.get(0x1A000000+0x1904)==bits(1)&&f.get(Fixture::slot+0x1904)==0,"operative rejected window lost live parent pointer restoration");
    }
}
void operative_updater_partial_failures(){
    {Fixture f;f.heavy();f.baseline_inputs();f.missing_operand=0x413F96CF;bool caught=false;try{f.update_baseline();}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>{0x413F96CF}&&f.float_receivers.empty(),"missing updater runtime operand had fallback or failed before actual MOV");
        check(f.get(f.outer.stack_base+0x48)==0x20&&f.get(f.outer.stack_base+0x30)==0xA5A5A5A5&&f.get(f.outer.stack_base+0x44)==100&&f.get(0x16000000)==0xCCCCCCCC,"missing updater operand lost native partial prefix");
    }
    {Fixture f;f.heavy();f.baseline_inputs();f.set(Fixture::peb+0xA8,0);failure([&]{f.update_baseline();},"operative updater invalid effective PEB input");
        check(f.operand_calls.empty()&&f.float_receivers.empty()&&f.get(f.outer.stack_base+0x48)==0x20,"operative failed PEB guard consumed later receiver");
    }
    {Fixture f;f.heavy();f.baseline_inputs();f.blocks.erase(Fixture::operative_updater_receiver);failure([&]{f.update_baseline();},"missing actual updater vtable");
        check(f.operand_calls==std::vector<U>{0x413F96CF}&&f.get(f.outer.stack_base+0x48)==Fixture::operative_updater_receiver&&f.float_receivers.empty()&&f.get(f.outer.stack_base+0x30)==0xA5A5A5A5,"unbound runtime receiver lost store-before-vtable failure prefix");
    }
    {Fixture f;reverse_window_inputs(f);f.baseline_inputs();f.missing_operand=0x41400CDE;bool caught=false;try{f.update_baseline(100);}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>({0x413F96CF,0x41400CDE})&&f.float_receivers==std::vector<U>{Fixture::operative_updater_receiver},"missing nested window operand fell back or skipped real updater");
        const U window_frame=f.next_frame-0x1000;
        check(f.frame_calls.back()[1]==0x413F9AC3&&f.get(window_frame)==bits(100)&&f.get(window_frame+4)==bits(0.01f)&&f.get(window_frame+0xC)==0x20&&f.get(window_frame+8)==0xA5A5A5A5,"nested operand failure lost actual window partial scratch writes");
        check(f.get(0x16000000)==0xCCCCCCCC&&f.get(Fixture::slot+0x1870)==0,"nested operand failure guessed later output/publication");
    }
    {Fixture f;ring_window_inputs(f);f.baseline_inputs();f.missing_operand=0x41400CDE;bool caught=false;try{f.update_baseline(0);}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>({0x413F96CF,0x41400CDE})&&f.float_receivers==std::vector<U>{Fixture::operative_updater_receiver},"ring child missing operand silently selected raw window");
        const U child=f.next_frame-0x1000;
        check(f.frame_calls.back()[1]==0x413F9A6B&&f.get(child)==0&&f.get(child+4)==bits(0.01f)&&f.get(child+0xC)==0x20&&f.get(child+8)==0xA5A5A5A5,"ring child missing operand lost its actual argument/scratch prefix");
        check(f.get(0x16000000)==0xCCCCCCCC&&f.get(f.outer.stack_base+0x1C)==Fixture::context+0xF04,"ring child failure lost retained output/position prefix");
    }
    {Fixture f;f.heavy();f.baseline_inputs();bool reached=false;f.hook=[&](U site){if(site==0x30){reached=true;f.set(f.outer.stack_base+0x48,0xDEADBEEF);throw std::runtime_error("actual updater float failure");}};
        failure([&]{f.update_baseline();},"operative actual virtual30 failure");check(reached&&f.float_receivers==std::vector<U>{Fixture::operative_updater_receiver}&&f.get(f.outer.stack_base+0x48)==0xDEADBEEF&&f.get(f.outer.stack_base+0x30)==0xA5A5A5A5,"actual float throw prefix lost receiver mutation or invented FSTP");
    }
    {Fixture f;reverse_window_inputs(f);f.baseline_inputs();unsigned floats{};f.hook=[&](U site){if(site==0x30&&++floats==2){f.set(f.outer.stack_base+0x64,0xDEADBEEF);throw std::runtime_error("actual window float failure");}};
        failure([&]{f.update_baseline(101);},"operative child virtual30 failure");check(floats==2&&f.float_receivers.back()==Fixture::operative_window_receiver&&f.get(f.outer.stack_base+0x64)==0xDEADBEEF&&f.get(0x16000000)==0xCCCCCCCC,"actual child float failure did not retain parent alias effects");
    }
}

void composed_history_inputs(Fixture& f){
    f.composed_frames=true;f.baseline_inputs();f.converted_result=1;f.expected_query_address=Fixture::actor+0x40;
    f.add(Fixture::owner+0x21270,4,0);
    auto global=[&](U address,U value){if(f.blocks.contains(address))f.set(address,value);else f.global(address,value);};
    for(auto input:std::array<std::array<U,2>,20>{{
        {0x424B0408,0},{0x424F6398,0x100},{0x424B03C0,0},{0x424B03D0,0x104},
        {0x425006FC,0},{0x42500658,0x110},{0x4250070C,0},{0x425008D0,0x114},
        {0x424FD7AC,0},{0x424F4B24,0x120},{0x424FDDA0,0},{0x425006E8,0x130},
        {0x42506C90,0},{0x42506C8C,0x170},{0x425008C4,0},{0x424FDD7C,0x160},
        {0x42500674,0},{0x42500650,0x150},{0x42241C4C,0},{0x424B03A8,0}}})global(input[0],input[1]);
    f.set(Fixture::actor+0x100,0);for(U offset:{0x10Cu,0x110u,0x114u,0x120u,0x124u,0x128u,0x14Cu,0x150u,0x154u,0x158u,0x160u,0x164u,0x168u,0x170u})f.set(Fixture::actor+offset,0);
    f.set(0x60003000,Fixture::actor);f.set(Fixture::timing+0x10,bits(1));f.set(Fixture::timing+0x20,bits(1));
    constexpr U interface_object=0x2D200000,interface_table=0x2D201000,engine=0x2D100000,engine_table=0x2D101000;
    f.add(interface_object,4,0);f.add(interface_table,0x40,0);f.set(interface_object,interface_table);f.set(interface_table+0xC,0x2D211111);
    f.add(engine,4,0);f.add(engine_table,0x200,0);f.set(engine,engine_table);f.set(engine_table+0x174,0x2D111111);
    f.add(0x310008,0x30,0);f.set(0x310030,f.expected_process_target);
    f.composition_operands.emplace(0x41400188,interface_object);f.composition_operands.emplace(0x413F3DDE,interface_object);f.composition_operands.emplace(0x41B664BC,engine);
    f.set(Fixture::header+0x9C,1);f.set(0x420000,0x7FF00);
    for(auto input:std::array<std::array<U,2>,4>{{{0x424B3510,1},{0x424B3514,0},{0x424B351C,0},{0x424B3520,1}}})global(input[0],input[1]);
    f.set(Fixture::entry+0xB4,0xFFFFFFFF);f.set(Fixture::entry+0xB0,0);f.set(0x7FFE0000+0x270,0xDEADBEEF);
    for(U offset:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})f.identity(Fixture::entry+offset,0,0,10);
}
void operative_preparation_and_state_graph(){
    {Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,0xE0);
        f.peb_check=[&]{if(f.peb_reads==2)check(f.get(f.outer.stack_base+0xC0)==0x79A719,"operative preparation lost surviving checksum literal before effective PEB");};
        f.hook=[&](U site){if(site==0x174){check(f.get(f.outer.stack_base+0xC4)==bits(1)&&f.get(f.outer.stack_base+0xE0)==0,"actual engine callback cannot observe intermediate caller-owned state writes");f.byte(f.outer.stack_base+0xC1,0x7B);}};
        f.prepare_baseline(bits(1),0xABCD0001);
        check(f.get(Fixture::entry+0xB4)==0&&f.tests.empty()&&f.states.empty()&&f.process_dest.empty(),"operative preparation used whole test/state/process policy callback");
        check(f.operand_calls==std::vector<U>({0x41400188,0x413F3DDE,0x41B664BC}),"operative preparation/state runtime operands or lazy order differ");
        check(f.captured_entities==std::vector<std::array<U,3>>({{0x2D200000,0x2D211111,1},{0x2D200000,0x2D211111,1}}),"real entry test/preparation dispatch targets differ");
        check(f.captured_engines==std::vector<std::array<U,3>>({{0x2D100000,0x2D101000,0x2D111111}})&&f.captured_state_indices.size()==5&&f.sins==15&&f.cosines==15,"actual780/667/angle graph was skipped or substituted");
        const std::vector<U> banks{Fixture::entry+0x78C0,Fixture::entry+0x90C0,Fixture::entry+0xA8C0,Fixture::entry+0xC0C0,Fixture::entry+0xD8C0};
        check(f.copy_dest==banks,"operative preparation native bank order changed");
        for(U bank:banks)check(f.get(bank+0x2C)==bits(-4),"real processor analytic vertical correction differs");
        std::vector<U> sites;for(auto frame:f.frame_calls)if(frame[0]==0x413FFE80||frame[0]==0x41B65AC0||frame[0]==0x41B6D170)sites.push_back(frame[1]);
        check(sites==std::vector<U>({0x413F3B50,0x413F3EF2,0x413F4386,0x413F43C6,0x413F43FB,0x413F443A,0x413F447B}),"operative preparation actual child frame sites differ");
        check(f.get(f.outer.stack_base+0xC0)==0x2D207B00&&f.get(f.outer.stack_base+0xC4)==bits(1),"real state retained callback padding/time fields differ");
        check(f.get(0x7FFE0000+0x270)==0xDEADBEEF,"operative preparation fabricated native-page acceptance writes");
    }
    {Fixture f;composed_history_inputs(f);f.position_result=Fixture::context+0xF04;f.missing_operand=0x413F3DDE;
        for(U offset:{0u,0xCu,0x20u,0x24u,0x28u,0x2Cu,0x30u,0x34u})f.set(f.position_result+offset,0);
        f.set(Fixture::entry+0xB0,0xE0);f.prepare_baseline(bits(9),1);
        check(f.get(Fixture::entry+0xB4)==100&&f.captured_state_indices.size()==5&&f.captured_engines.empty(),"real entry-test true path did not process before outer early return");
        check(f.operand_calls==std::vector<U>{0x41400188}&&f.tests.empty()&&f.states.empty()&&f.process_dest.empty(),"operative true entry-test path used raw policy or outer state fallback");
        std::vector<U> sites;for(auto frame:f.frame_calls)if(frame[0]==0x41B6D170)sites.push_back(frame[1]);
        check(sites==std::vector<U>({0x41400892,0x414008D2,0x41400907,0x41400946,0x41400980}),"real entry-test actual processing frame sites differ");
        for(U bank:{0x78C0u,0x90C0u,0xA8C0u,0xC0C0u,0xD8C0u})check(f.get(Fixture::entry+bank+0x2C)==bits(-4),"entry-test real processor correction differs");
    }
    {Fixture f;composed_history_inputs(f);setup_correction(f,0xE0);
        f.add(0x18100000,8,0);f.set(0x18100000,Fixture::entry);f.set(0x18100004,Fixture::entry);f.set(Fixture::context+0xA4,0x18100000);f.set(Fixture::context+0xA8,2);
        const U result=f.select_baseline();
        check(result==Fixture::slot+0x1870&&f.get(Fixture::slot+0x1924)==0x7FFFFFFF,"operative selector full correction/preparation result differs");
        check(f.operand_calls.front()==0x413F96CF&&std::find(f.operand_calls.begin(),f.operand_calls.end(),0x413F3DDEu)!=f.operand_calls.end()&&f.captured_state_indices.size()==5,"selector did not connect same operative updater/preparation/state graph");
        check(f.tests.empty()&&f.states.empty()&&f.process_dest.empty(),"operative selector delegated completed child policy to callbacks");
        check(std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto frame){return frame[0]==0x413F9580&&frame[1]==0x413FA2D8;})&&std::any_of(f.frame_calls.begin(),f.frame_calls.end(),[](auto frame){return frame[0]==0x413F3AC0&&frame[1]==0x413FA7B1;}),"operative selector lost actual child callsite bindings");
    }
}
void operative_preparation_lazy_inputs_and_failures(){
    {Fixture f;f.missing_operand=0x41400188;f.prepare_baseline();check(f.operand_calls.empty()&&f.frame_calls.empty(),"sentinel preparation eagerly consumed entry-test/state inputs");}
    {Fixture f;f.set(Fixture::slot+0x10,0);check(f.select_baseline()==0&&f.operand_calls.empty()&&f.frame_calls.empty(),"empty operative selector demanded children");}
    {Fixture f;f.byte(Fixture::entry+0xB1,8);check(f.select_baseline()==Fixture::entry&&f.operand_calls.empty()&&f.frame_calls.empty(),"marked operative selector demanded later bundle inputs");}
    {Fixture f;composed_history_inputs(f);f.hook=[&](U site){if(site==0x4135F0E0)f.set(Fixture::entry+0xB4,777);};f.prepare_baseline(bits(1),1);
        check(f.get(Fixture::entry+0xB4)==777&&f.operand_calls==std::vector<U>{0x41400188}&&f.captured_entities.size()==1&&f.captured_engines.empty(),"preparation failed to reread B4 after real false entry test");
        check(f.get(f.outer.stack_base+0xC0)==0xA5A5A5A5,"late entry-cache return performed later wrapper guard stores");
    }
    {Fixture f;composed_history_inputs(f);f.missing_operand=0x41400188;bool caught=false;try{f.prepare_baseline();}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>{0x41400188}&&f.captured_entities.empty(),"missing real entry-test receiver was bypassed or failed at another stage");
        const U child=f.next_frame-0x1000;check(f.get(child+0x90)==0x20&&f.get(f.outer.stack_base+0xC0)==0xA5A5A5A5,"entry-test binding failure lost child/parent partial stores");
        check(f.get(f.outer.stack_base-8)==0xA5A5A5A5&&f.get(f.outer.stack_base-4)==0xA5A5A500&&f.get(child+0x208)==0xA5A5A5A5&&f.get(child+0x20C)==0xA5A5A500,"real entry-test invocation lost independent incoming F0/F4 raw arguments");
    }
    {Fixture f;composed_history_inputs(f);f.missing_operand=0x413F3DDE;bool caught=false;try{f.prepare_baseline();}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>({0x41400188,0x413F3DDE})&&f.captured_entities.size()==1&&f.captured_engines.empty(),"missing outer receiver selected raw fallback or wrong stage");
        check(f.get(f.outer.stack_base+0xC0)==0x20&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF&&f.copy_dest.empty(),"missing outer receiver lost retained guard/entry prefix");
    }
    {Fixture f;composed_history_inputs(f);f.hook=[&](U site){if(site==0x4135F0E0)f.set(Fixture::peb+0xA8,0);};bool caught=false;try{f.prepare_baseline();}catch(const fc::UnsupportedCandidateHistoryPath&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>{0x41400188}&&f.get(f.outer.stack_base+0xC0)==0x20&&f.captured_entities.size()==1,"outer retained PEB guard was bypassed or moved before real child effects");
    }
    {Fixture f;composed_history_inputs(f);f.missing_frame_site=0x413F3EF2;bool caught=false;try{f.prepare_baseline(bits(1),0xABCD0001);}catch(const MissingFrame&){caught=true;}
        check(caught&&f.frame_calls.back()[1]==0x413F3EF2&&f.captured_engines.empty()&&f.get(f.outer.stack_base+0xC4)==0xA5A5A5A5,"missing genuine state frame performed invented state initialization");
        check(f.get(f.outer.stack_base-0xC)==Fixture::actor&&f.get(f.outer.stack_base-8)==bits(1)&&f.get(f.outer.stack_base-4)==0xA5A5A501,"state-frame acquisition failure lost actual independent BC high24 push prefix");
    }
    {Fixture f;composed_history_inputs(f);f.missing_operand=0x41B664BC;bool caught=false;try{f.prepare_baseline(bits(1),0xABCD0001);}catch(const MissingOperand&){caught=true;}
        check(caught&&f.operand_calls==std::vector<U>({0x41400188,0x413F3DDE,0x41B664BC})&&f.captured_engines.empty(),"missing state engine receiver had raw/success fallback");
        const U child=f.next_frame-0x1000;check(f.get(child)==0x20&&f.get(child+0xD0)==0xA5A5A501&&f.get(f.outer.stack_base+0xC4)==bits(1)&&f.get(f.outer.stack_base+0xE0)==0,"missing state engine input lost genuine constructor writes/raw option");
        check(f.copy_dest.empty()&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF&&f.tests.empty()&&f.states.empty(),"failed real state construction guessed later processing or used raw policy callback");
    }
    const std::array<U,5> sites{0x413F4386,0x413F43C6,0x413F43FB,0x413F443A,0x413F447B};
    const std::array<U,5> banks{0x78C0,0x90C0,0xA8C0,0xC0C0,0xD8C0};
    for(std::size_t stop=0;stop<sites.size();++stop){Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,0xE0);f.missing_frame_site=sites[stop];bool caught=false;try{f.prepare_baseline(bits(1),1);}catch(const MissingFrame&){caught=true;}
        check(caught&&f.frame_calls.back()[1]==sites[stop]&&f.copy_dest.size()==stop+1&&f.captured_state_indices.size()==stop,"missing processor frame lost exact bank-prefix order");
        check(f.get(Fixture::entry+0xB4)==0xFFFFFFFF&&f.get(Fixture::entry+banks[stop]+0x2C)==bits(10),"missing processor frame cleared entry or fabricated current-bank processing");
        for(std::size_t i=0;i<stop;++i)check(f.get(Fixture::entry+banks[i]+0x2C)==bits(-4),"missing later frame lost earlier real matrix corrections");
        check(f.get(f.outer.stack_base-4)==f.outer.stack_base+0xC0&&f.get(f.outer.stack_base-8)==0x7FF00&&f.get(f.outer.stack_base-0xC)==Fixture::entry+banks[stop],"missing processor frame lost actual caller argument writes");
    }
}
void operative_preparation_aliases_and_flags(){
    {Fixture f;composed_history_inputs(f);f.composition_operands[0x413F3DDE]=f.outer.stack_base-4;bool observed=false;
        f.hook=[&](U site){if(site==0x4135F0E0)f.set(f.outer.stack_base-4,0x2D201000);if(site==0xC&&f.captured_entities.size()==2){observed=true;check(f.get(f.outer.stack_base-4)==1,"native push did not overwrite aliased interface object");}};
        f.prepare_baseline(bits(1),1);
        check(observed&&f.captured_entities[1]==std::array<U,3>{f.outer.stack_base-4,0x2D211111,1}&&f.get(Fixture::entry+0xB4)==0,"operative prepare redispatched through receiver changed by native argument push");
        check(f.get(f.outer.stack_base+0xC0)==((f.outer.stack_base-4)&0xFFFFFF00u),"state construction lost actual aliased runtime receiver padding");
    }
    {Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,0xE0);f.add(0x220000,0x2000,0);f.add(0x320008,0x30,0);f.set(0x220008,0x320008);f.set(0x320030,f.expected_process_target);f.set(0x221000,Fixture::metadata);
        f.hook=[&](U site){if(site==0xD541&&f.captured_state_indices.size()==1)f.set(f.outer.stack_base+0x3C,0x220000);};f.prepare_baseline(bits(1),1);
        check(f.captured_state_indices.size()==5,"real cached/fresh actor fixture skipped actual processors");
        for(std::size_t i=0;i<5;++i)check(f.captured_state_indices[i][0]==(i==4?0x220008u:Fixture::actor+8),"middle actors were reloaded early or final40 actor was cached");
        check(f.get(Fixture::entry+0xD8EC)==bits(-4)&&f.get(Fixture::entry+0xB4)==0,"fresh final actor did not execute real processing/final entry clear");
    }
    for(bool during_copy:{false,true}){Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,0xE0);f.add(0x1E000000,0xC0,0);f.set(0x1E0000B4,0xBADC0FFE);bool changed=false;
        f.hook=[&](U site){if(during_copy?site==0x4200C9A0&&f.copy_dest.size()==5:site==0xD541&&f.captured_state_indices.size()==5){changed=true;f.set(f.outer.stack_base+0xC,0x1E000000);}};f.prepare_baseline(bits(1),1);
        check(changed&&f.get(f.outer.stack_base+0xC)==0x1E000000&&f.get(Fixture::entry+0xD8EC)==bits(-4),"final clear alias fixture missed actual last bank or lost real processing");
        check(f.get(Fixture::entry+0xB4)==(during_copy?0xFFFFFFFFu:0u)&&f.get(0x1E0000B4)==(during_copy?0u:0xBADC0FFEu),"final B4 clear did not retain entry loaded after copy and before actual processor");
    }
    for(std::size_t stop:{std::size_t{1},std::size_t{3},std::size_t{5}}){Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,0xE0);bool reached=false;
        f.hook=[&](U site){if(site==0xD541&&f.captured_state_indices.size()==stop){reached=true;throw std::runtime_error("actual processor index failure");}};
        failure([&]{f.prepare_baseline(bits(1),1);},"actual composed processor failure");
        const std::array<U,5> banks{0x78C0,0x90C0,0xA8C0,0xC0C0,0xD8C0};
        check(reached&&f.captured_state_indices.size()==stop&&f.copy_dest.size()==stop&&f.get(Fixture::entry+0xB4)==0xFFFFFFFF,"actual processor throw lost native caller prefix or guessed final clear");
        const U child=f.next_frame-0x1000;check(f.get(child+0x138)==0xFFFFFFFF&&f.get(Fixture::entry+banks[stop-1]+0x2C)==bits(10),"actual processor throw lost child pre-call store or fabricated matrix correction");
        for(std::size_t i=0;i+1<stop;++i)check(f.get(Fixture::entry+banks[i]+0x2C)==bits(-4),"actual processor throw rolled back earlier genuine corrections");
    }
    for(U flags:{0u,0x20u,0x40u,0x60u,0x80u,0xA0u,0xC0u,0xE0u}){Fixture f;composed_history_inputs(f);f.set(Fixture::entry+0xB0,flags);f.prepare_baseline(bits(1),1);
        std::vector<U> expected{Fixture::entry+0x78C0};if(flags&0x20){expected.push_back(Fixture::entry+0x90C0);expected.push_back(Fixture::entry+0xA8C0);if(flags&0x80)expected.push_back(Fixture::entry+0xC0C0);}if(flags&0x40)expected.push_back(Fixture::entry+0xD8C0);
        check(f.copy_dest==expected&&f.captured_state_indices.size()==expected.size()&&f.tests.empty()&&f.states.empty()&&f.process_dest.empty(),"operative flag policy skipped real processor or used completed-policy callback");
        for(U bank:expected)check(f.get(bank+0x2C)==bits(-4),"operative flag path lost actual analytic matrix correction");
    }
}
}
int main(){try{check((_mm_getcsr()&0xFFC0u)==0x1F80u,"required SSE2 nearest/even masked gradual FP controls");angular_cases();short_and_metadata();updater_paths();prepare_paths();live_aliases_and_exceptional_values();final_call_and_math_edges();selection_correction();diagnostic_argument_store_prefix();operative_updater_receiver_and_windows();operative_updater_partial_failures();operative_preparation_and_state_graph();operative_preparation_lazy_inputs_and_failures();operative_preparation_aliases_and_flags();std::cout<<checks<<" candidate history checks passed\n";return 0;}catch(const std::exception& error){std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}}
