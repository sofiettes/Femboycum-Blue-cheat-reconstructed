#include "fc/candidate_entry_test.hpp"
#include "fc/candidate_entry_state.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <cmath>
#include <emmintrin.h>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {
using U=std::uint32_t;
using Frame=fc::CandidateCollectionCallFrame;
std::size_t checks{};
void check(bool value,const char* reason){++checks;if(!value)throw std::runtime_error(reason);}
U bits(float value){return std::bit_cast<U>(value);}
U load(std::span<const std::uint8_t> in){return U(in[0])|U(in[1])<<8|U(in[2])<<16|U(in[3])<<24;}
struct Binding{U token,count,before;};
struct Fixture final:fc::CandidateStorageEffects,fc::CandidateHistoryEffects,fc::WrapperInstructionOperands {
    static constexpr U entry=0x10000000,actor=0x20000000,context=0x30000000,history=0x31000000,owner=0x40000000,timing=0x41000000,peb=0x42000000,interface_object=0x43000000,interface_table=0x43001000,metadata=0x44000000,header=0x44001000;
    Frame frame{0x50000000,0x50000200};U next_frame=0x51000000;
    std::map<U,std::vector<std::uint8_t>> blocks;
    std::vector<U> calls,copy_dest,copy_src,copy_sizes,process_actors,process_matrices;
    std::vector<std::array<U,3>> frames,target0c;
    std::vector<std::array<U,2>> targets34,indices,history_arguments,history_receivers;
    std::vector<U> context_arguments;
    U blocked_token{};
    std::vector<std::array<std::uint8_t,0x30>> state_snapshots;
    std::vector<Binding> bindings;
    std::function<void(U)> hook;
    std::function<Frame(U,U,U)> supplied_frame;
    U operand=interface_object,entity_result=actor,index=1,context_result=context,history_index=0,history_result=history,mode=0,query_result=123,converted_result=77,current_epoch=1,formats{};
    bool operand_present=true,default_target0c=false,default_target34=false;std::uint8_t valid_actor=1;
    Fixture(){
        add(entry,0xF100,0);add(actor,0x3000,0);add(context,0x200,0);add(history,0x38,0);add(owner+0x10940,0x10940,0);add(timing,0x100,0);add(peb,0x100,0);add(interface_object,4,0);add(interface_table,0x40,0);add(metadata,0x100,0);add(header,0x100,0);add(frame.stack_base-0x100,0x500,0xA5);add(0x7FFE0000,0x300,0);
        global(0x424B004C,owner);global(0x424B1C74,100);global(0x424F4B7C,1);global(0x42518540,7);global(0x42500674,0);global(0x42500650,0x1800);global(0x42501CA4,0);global(0x42241C4C,0);global(0x424B03A8,0);global(0x424F4AE8,0x1000);global(0x4223CA04,timing);global(0x424AFD68,0x45000000);add(0x45000000,4,0);global(0x424FD7A8,0);global(0x424B0020,0x40);
        set(entry+0x3C,1);set(entry+0xB4,0x7FFFFFFF);set(entry+0xB8,0xBADC0FFE);set(entry,bits(1));set(entry+4,bits(2));set(entry+8,bits(3));set(entry+0x38,bits(4));set(actor,0x46000000);set(actor+8,0x46001000);set(actor+0x1000,metadata);set(actor+0x1808,bits(11));set(metadata,header);set(header+0x9C,2);set(context+0x4C,50);set(timing+0x18,64);set(timing+0x20,bits(1));set(peb+0xA8,0x20);set(interface_object,interface_table);set(interface_table+0xC,0x47000000);
        byte(history,0xA5);set(history+0xC,bits(2));set(history+0x1C,bits(3));set(history+0x20,bits(4));set(history+0x24,bits(5));set(history+0x28,bits(6));set(history+0x2C,bits(7));set(history+0x30,bits(8));set(history+0x34,bits(9));set(0x7FFE0000+0x270,0xDEADBEEF);
    }
    void add(U address,U size,std::uint8_t seed){check(blocks.emplace(address,std::vector<std::uint8_t>(size,seed)).second,"fixture duplicate block");}
    std::span<std::uint8_t> view(U address,U size){auto it=blocks.upper_bound(address);if(it==blocks.begin())throw std::runtime_error("unmapped fixture token");--it;U off=address-it->first;if(off>it->second.size()||size>it->second.size()-off)throw std::runtime_error("fixture extent at"+std::to_string(address));return std::span(it->second).subspan(off,size);}
    U get(U address){return load(view(address,4));}
    void set(U address,U value){auto out=view(address,4);for(unsigned i=0;i<4;++i)out[i]=static_cast<std::uint8_t>(value>>(i*8));}
    void byte(U address,std::uint8_t value){view(address,1)[0]=value;}
    void global(U address,U value){add(address,4,0);set(address,value);}
    void hit(U site){calls.push_back(site);if(hook)hook(site);}
    std::span<std::uint8_t> bind_bytes(U token,U count)override{if(blocked_token>=token&&blocked_token-token<count)throw std::runtime_error("missing consumed fixture bytes");auto bytes=view(token,count);bindings.push_back({token,count,count>=4?load(bytes):0});return bytes;}
    U allocate_41da7b7c(U)override{throw std::runtime_error("unexpected allocation");}
    void copy_4200c9a0(U to,U from,U count)override{copy_dest.push_back(to);copy_src.push_back(from);copy_sizes.push_back(count);hit(0x4200C9A0);auto a=view(to,count),b=view(from,count);std::memmove(a.data(),b.data(),count);}
    void dispose_41da7be5(U,U)override{throw std::runtime_error("unexpected free");}
    void dispose_aligned_41da7bf3(U,U,U)override{throw std::runtime_error("unexpected aligned free");}
    U instruction_operand_word(U cell)override{check(cell==0x41400188,"actual operand cell");hit(cell);if(!operand_present)throw std::runtime_error("missing actual interface operand");return operand;}
    Frame frame_for_call(U callee,U site,U parent)override{frames.push_back({callee,site,parent});if(supplied_frame)return supplied_frame(callee,site,parent);Frame result{next_frame,next_frame+0x200};next_frame+=0x1000;add(result.stack_base-0x100,0x500,0xA5);return result;}
    U thread_epoch(U tls)override{check(tls==7,"thread index");return current_epoch;}
    U peb_object()override{return peb;}
    U entity_virtual0c_from_target(U receiver,U target,U input_index)override{target0c.push_back({receiver,target,input_index});hit(0xC);if(default_target0c)return fc::CandidateHistoryEffects::entity_virtual0c_from_target(receiver,target,input_index);return entity_result;}
    U integer_virtual34_from_target(U receiver,U target)override{targets34.push_back({receiver,target});hit(0x34);if(default_target34)return fc::CandidateHistoryEffects::integer_virtual34_from_target(receiver,target);return mode;}
    U actor_index_virtual28_from_vtable(U receiver,U table)override{indices.push_back({receiver,table});hit(0x28);return index;}
    std::uint8_t actor_virtual278_al(U receiver)override{check(receiver==actor,"actor gate receiver");hit(0x278);return valid_actor;}
    U context_41343b20(U input)override{context_arguments.push_back(input);hit(0x41343B20);return context_result;}
    U history_index_413341e0(U delta,U input)override{history_arguments.push_back({delta,input});hit(0x413341E0);return history_index;}
    U history_4135f0e0(U receiver,U input)override{history_receivers.push_back({receiver,input});hit(0x4135F0E0);return history_result;}
    U query_413130e0(U input)override{check(input==0x40,"real getter query");hit(0x413130E0);return query_result;}
    U conversion_414f2a50(U input)override{check(input==query_result,"real getter conversion");hit(0x414F2A50);return converted_result;}
    void process_41b6d170(U input_actor,U matrices,U mask,U state,fc::CandidateStorageEffects& storage)override{check(mask==0x7FF00&&state==frame.stack_base+0x90&&&storage==static_cast<fc::CandidateStorageEffects*>(this),"actual process contract");process_actors.push_back(input_actor);process_matrices.push_back(matrices);std::array<std::uint8_t,0x30> snapshot;std::memcpy(snapshot.data(),view(state,0x30).data(),0x30);state_snapshots.push_back(snapshot);hit(0x41B6D170);}
    void format_41bc0660(U format,U studio,U table,U property)override{++formats;check(std::string(reinterpret_cast<const char*>(view(format,16).data()))=="%s %s %s is 0\n","diagnostic format");check(std::string(reinterpret_cast<const char*>(view(studio,16).data()))=="m_pStudioHdr","diagnostic member");check(std::string(reinterpret_cast<const char*>(view(table,32).data()))=="DT_BaseAnimating","diagnostic table");check(std::string(reinterpret_cast<const char*>(view(property,32).data()))=="m_hLightingOrigin","diagnostic property");hit(0x41BC0660);set(0x424F4AE8,0x1000);}
    U actor_index_virtual28(U)override{throw std::runtime_error("uncaptured index callback");}
    U integer_virtual34(U)override{throw std::runtime_error("uncaptured convar callback");}
    U float_virtual30_return_bits(U)override{throw std::runtime_error("unexpected float convar");}
    U fallback_414f2d80_eax()override{throw std::runtime_error("whole time fallback callback");}
    void fill_4200cf20(U,std::uint8_t,U)override{throw std::runtime_error("unexpected fill");}
    std::uint8_t test_413ffe80_al(U,U,U,fc::CandidateStorageEffects&)override{throw std::runtime_error("whole test result callback");}
    void state_41b65ac0(U,U,U,U,fc::CandidateStorageEffects&)override{throw std::runtime_error("unexpected whole state callback");}
    U entity_virtual0c(U,U)override{throw std::runtime_error("uncaptured entity callback");}
    U fmod_42031040_binary32(double,double)override{throw std::runtime_error("unexpected fmod");}
    U sin_420338d0_binary32(double)override{throw std::runtime_error("unexpected sin");}
    U cos_42030390_binary32(double)override{throw std::runtime_error("unexpected cos");}
    std::uint64_t atan2_4202f7d0_binary64(double,double)override{throw std::runtime_error("unexpected atan64");}
    U atan2_4202f7d0_binary32(double,double)override{throw std::runtime_error("unexpected atan32");}
    std::uint8_t run(U value=0x7FC12345,U option=0xABCDEF00){return fc::candidate_entry_test_al_ordinary(entry,value,option,frame,*this,*this,*this);}
    void convar(U receiver=0x48000000,U table=0x48001000,U target=0x48002000){add(receiver,4,0);add(table,0x40,0);set(receiver,table);set(table+0x34,target);set(0x42501CA4,receiver);}
    U state_word(U offset){return load(std::span<const std::uint8_t>(state_snapshots.at(0)).subspan(offset));}
};
template<class Call>void failure(Call call,const char* reason){bool caught=false;try{call();}catch(const std::exception&){caught=true;}check(caught,reason);}
void basic_and_false_paths(){
    {Fixture f;check(f.run()==1,"ordinary operative test");check(f.get(Fixture::entry+0xB4)==101&&f.get(Fixture::entry+0xB8)==50,"cache publication");check(f.copy_dest==std::vector<U>({Fixture::entry+0x78C0})&&f.copy_sizes[0]==96,"actual count48 copy");check(f.state_snapshots.size()==1,"actual process reached");check(f.state_snapshots[0][0]==0xA5&&f.state_snapshots[0][1]==0&&f.state_snapshots[0][2]==0&&f.state_snapshots[0][3]==0,"full state first DWORD defined");for(auto expected:std::vector<std::array<U,2>>{{4,bits(77)},{8,bits(5)},{0xC,bits(9)},{0x10,bits(8)},{0x14,bits(1)},{0x18,bits(2)},{0x1C,bits(3)},{0x20,bits(4)},{0x24,bits(7)},{0x28,bits(6)},{0x2C,bits(11)}})check(f.state_word(expected[0])==expected[1],"complete known48-byte state");check(std::any_of(f.bindings.begin(),f.bindings.end(),[&](auto b){return b.token==f.frame.stack_base+0x90&&b.before==0x79A719;}),"surviving wrapper checksum constant");check(f.get(0x7FFE0000+0x270)==0xDEADBEEF,"native KUSER is never patched for acceptance");check(f.frames.size()==1&&f.frames[0]==std::array<U,3>{0x414F2D80,0x41400390,f.frame.stack_base},"real time getter child frame");check(f.get(f.frame.frame_pointer+8)==0x7FC12345&&f.get(f.frame.frame_pointer+0xC)==0xABCDEF00,"raw DWORD arguments retained");}
    for(U kind:{0u,1u,2u,3u,4u}){Fixture f;if(kind==0)f.entity_result=0;if(kind==1)f.valid_actor=0;if(kind==2)f.context_result=0;if(kind==3)f.history_index=0x80000000;if(kind==4)f.history_result=0;check(f.run()==0,"actual false path");check(f.get(Fixture::entry+0xB4)==0x7FFFFFFF&&f.get(Fixture::entry+0xB8)==0xBADC0FFE,"false paths precede cache stores");check(f.copy_dest.empty(),"false paths skip all copies");}
    {Fixture f;f.set(Fixture::entry+0xB4,101);f.set(Fixture::entry+0xB8,50);check(f.run()==0,"same cache result");check(std::find(f.calls.begin(),f.calls.end(),0x413341E0u)==f.calls.end(),"cache equality avoids history lookup");}
}
void modes_and_raw_options(){
    for(U option:{0u,0xFFFFFF00u,1u,0xABCDEF01u,255u}){Fixture f;check(f.run(bits(2.5f),option)==1,"raw option case");check(f.state_word(4)==bits((option&255)?2.5f:77.0f),"only low option selects time");check(f.frames.size()==((option&255)?0u:1u),"unused fallback is lazy");check(f.get(f.frame.frame_pointer+0xC)==option,"option high24 preserved");}
    for(U mode:{0u,1u,0x100u,0x80000000u}){Fixture f;f.convar();f.mode=mode;f.set(Fixture::history+0x20,bits(12));check(f.run(bits(2.5f),1)==1,"full raw mode");check(f.state_word(0x10)==bits(mode?2.5f:8.0f)&&f.state_word(0xC)==bits(mode?14.0f:9.0f),"full DWORD mode not AL");}
    for(bool nan:{false,true}){Fixture f;f.set(0x42241C4C,1);if(nan)f.set(Fixture::entry+0x38,0x7FC12345);check(f.run(bits(2.5f),1)==1,"mode equal/unordered");check(f.state_word(0x10)==bits(8)&&f.state_word(0xC)==bits(9),"native JE includes unordered");}
    for(bool different:{false,true}){Fixture f;f.set(Fixture::context+0xB0,1);f.set(Fixture::context+0xA4,Fixture::context+0x100);f.set(Fixture::context+0xA8,2);f.set(Fixture::context+0xAC,0);f.set(Fixture::context+0x100,Fixture::entry);f.set(Fixture::entry+0x90,bits(different?5.0f:4.0f));check(f.run(bits(2.5f),1)==1,"ring state timing");check(f.state_word(0x10)==bits(different?3.0f:8.0f)&&f.state_word(0xC)==bits(different?6.0f:9.0f),"ring timing equal vs different");}
}
void targets_guards_and_failures(){
    {Fixture f;f.convar();U table=f.frame.stack_base+0x28;f.set(0x48000000,table);f.set(table+0x34,0xCAFEBABE);check(f.run(bits(2.5f),1)==1,"aliased convar dispatch");check(f.targets34==std::vector<std::array<U,2>>({{0x48000000,0xCAFEBABE}}),"dispatch target captured before time spill");check(f.get(f.frame.stack_base+0x5C)==bits(2.5f),"native time spill overwrites aliased target");}
    {Fixture f;f.operand=f.frame.stack_base-4;f.set(f.operand,Fixture::interface_table);check(f.run(bits(1),1)==1,"aliased interface receiver argument store");check(f.target0c==std::vector<std::array<U,3>>({{f.operand,0x47000000,1}}),"entity dispatch uses captured table after argument push");}
    for(U guard:{0u,1u,2u,3u,4u,5u,6u}){Fixture f;if(guard==0)f.set(Fixture::entry+0x3C,65);if(guard==1)f.set(Fixture::peb+0xA8,0);if(guard==2)f.set(Fixture::actor,0);if(guard==3)f.index=0;if(guard==4)f.index=65;if(guard==5)f.set(0x42500674,2);if(guard==6)f.set(0x424B03A8,2);failure([&]{f.run();},"explicit ordinary guard failure");check(f.process_actors.empty(),"guard skips actual process");if(guard>=5)check(f.get(Fixture::entry+0xB4)==101&&f.get(Fixture::entry+0xB8)==50,"early cache writes survive cold guard");else check(f.get(Fixture::entry+0xB4)==0x7FFFFFFF,"early guard retains cache");if(guard==5)check(f.get(f.frame.stack_base+0x38)==Fixture::history,"local38 write before state TLS branch");}
    {Fixture f;f.blocked_token=0x7FFE0000+0x2B0;failure([&]{f.run();},"surviving KUSER read still required");check(f.get(f.frame.stack_base+0x90)==0xA5A5A5A5&&f.target0c.empty(),"checksum missing-input prefix");}
    {Fixture f;f.operand_present=false;failure([&]{f.run();},"missing actual runtime operand");check(f.get(f.frame.stack_base+0x90)==0x20&&f.target0c.empty(),"missing operand has no captured-literal fallback");}
    {Fixture f;f.default_target0c=true;bool caught=false;try{f.run();}catch(const fc::UnsupportedCandidateHistoryPath&){caught=true;}check(caught&&f.target0c.size()==1,"missing target0C implementation fails at actual call");check(f.get(f.frame.stack_base-4)==1&&f.get(Fixture::entry+0xB4)==0x7FFFFFFF,"target0C failure retains argument stores");}
    {Fixture f;f.convar();f.default_target34=true;bool caught=false;try{f.run(bits(2.5f),1);}catch(const fc::UnsupportedCandidateHistoryPath&){caught=true;}check(caught&&f.targets34.size()==1,"missing target34 implementation fails at actual call");check(f.get(f.frame.stack_base+0x5C)==bits(2.5f)&&f.get(Fixture::entry+0xB4)==101&&f.copy_dest.empty(),"target34 failure retains early state and cache writes");}
    for(U site:{0xCu,0x413130E0u,0x34u,0x4200C9A0u,0x41B6D170u}){Fixture f;if(site==0x34)f.convar();bool reached=false;f.hook=[&](U called){if(called==site){reached=true;throw std::runtime_error("actual call failure");}};failure([&]{f.run();},"actual external failure");check(reached,"injected actual throw was reached");if(site!=0xC)check(f.get(Fixture::entry+0xB4)==101&&f.get(Fixture::entry+0xB8)==50,"actual throw retains published cache");if(site==0x413130E0)check(f.get(f.frame.stack_base+0x94)==0&&f.get(f.frame.stack_base+0xBC)==bits(11),"getter throw prefix");if(site==0x34)check(f.get(f.frame.stack_base+0x5C)==bits(77)&&f.get(f.frame.stack_base+0x9C)==0,"convar throw prefix");}
}
void flags_counts_and_aliases(){
    for(U flags:{0u,0x20u,0x40u,0x60u,0x80u,0xA0u,0xC0u,0xE0u}){Fixture f;f.set(Fixture::entry+0xB0,flags);check(f.run(bits(1),1)==1,"all matrix flag combinations");std::vector<U> expected{Fixture::entry+0x78C0};if(flags&0x20){expected.push_back(Fixture::entry+0x90C0);expected.push_back(Fixture::entry+0xA8C0);if(flags&0x80)expected.push_back(Fixture::entry+0xC0C0);}if(flags&0x40)expected.push_back(Fixture::entry+0xD8C0);check(f.copy_dest==expected&&f.process_matrices==expected,"actual matrix bank order");check(f.get(Fixture::entry+0xB4)==101,"test does not clear B4 like outer prepare");}
    for(auto c:std::vector<std::array<U,2>>{{0,0},{1,48},{128,6144},{129,6144},{0xFFFFFFFF,0xFFFFFFD0},{0x80000000,0}}){Fixture f;f.set(Fixture::header+0x9C,c[0]);if(c[0]==0xFFFFFFFF)failure([&]{f.run(bits(1),1);},"wrapped negative copy rejects missing extent");else check(f.run(bits(1),1)==1,"signed count clamp and modulo bytes");check(f.copy_sizes.size()==1&&f.copy_sizes[0]==c[1],"literal signed count byte conversion");}
    {Fixture f;f.set(0x424F4AE8,0);check(f.run(bits(1),1)==1&&f.formats==1,"zero metadata diagnostic path");check(f.get(f.frame.stack_base+0x34)==96,"diagnostic buffer reused as copy count");}
    {Fixture f;f.set(Fixture::entry+0xB0,0xE0);f.hook=[&](U site){if(site==0x4200C9A0&&f.copy_sizes.size()==1)f.set(f.frame.stack_base+0x34,0);};check(f.run(bits(1),1)==1,"live count after copy");check(f.copy_sizes==std::vector<U>({96,0,0,0,0})&&f.process_actors.size()==5,"zero later copies retain process calls");}
    {Fixture f;constexpr U second=0x11000000,third=0x12000000,fourth=0x13000000,new_actor=0x21000000;for(U token:{second,third,fourth}){f.add(token,0xF100,0);f.set(token+0xB0,0xE0);}f.add(new_actor,4,0);f.set(Fixture::entry+0xB0,0xE0);f.hook=[&](U site){if(site==0x41B6D170){U count=static_cast<U>(f.process_actors.size());if(count==1){f.set(f.frame.stack_base+0xC,second);f.set(f.frame.stack_base+0x3C,new_actor);}if(count==3)f.set(f.frame.stack_base+0xC,third);if(count==4)f.set(f.frame.stack_base+0xC,fourth);}};check(f.run(bits(1),1)==1,"cached/fresh process joins");check(f.copy_dest==std::vector<U>({Fixture::entry+0x78C0,second+0x90C0,second+0xA8C0,third+0xC0C0,third+0xD8C0}),"final40 uses cached entry rather than fresh frameC");check(f.process_actors==std::vector<U>({Fixture::actor,Fixture::actor,Fixture::actor,Fixture::actor,new_actor}),"middle actor cached final40 actor fresh");}
    {Fixture f;f.add(0x30001000,0x100,0);f.set(0x30001000+0x4C,60);f.hook=[&](U site){if(site==0x413341E0)f.set(f.frame.stack_base+0x34,0x30001000);};check(f.run(bits(1),1)==1,"history context spill may redirect");check(f.history_receivers==std::vector<std::array<U,2>>({{0x30001000,0}})&&f.get(Fixture::entry+0xB8)==60,"fresh context used at lookup and cache store");}
}
void integer_and_fp_boundaries(){
    for(U index:{0u,64u}){Fixture f;f.set(Fixture::entry+0x3C,index);f.add(Fixture::owner+index*0x10940+0x10930,4,0);check(f.run(bits(1),1)==1,"unsigned entry index boundaries");check(f.target0c[0][2]==index,"cached entry index passed to entity query");}
    for(U floor:{0u,100u,101u,102u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}){Fixture f;f.set(Fixture::owner+0x21270,floor);check(f.run(bits(1),1)==1,"signed tick maximum");U expected=std::bit_cast<std::int32_t>(floor)>101?floor:101;check(f.get(Fixture::entry+0xB4)==expected&&f.history_arguments[0][0]==expected-50,"selected tick and wrapped delta");}
    {Fixture f;f.set(0x424B1C74,0x7FFFFFFF);check(f.run(bits(1),1)==1,"tick sum wrap before signed max");check(f.get(Fixture::entry+0xB4)==0&&f.history_arguments[0][0]==0u-50,"wrapped tick chooses signed floor");}
    for(U value:{0u,0x80000000u,0x7F800000u,0xFF800000u,0x7FC12345u,0x7F812345u,1u,0x80000001u}){Fixture f;f.blocked_token=Fixture::timing+0x20;check(f.run(value,0xFFFFFF01)==1,"explicit raw time skips interval");check(f.state_word(4)==value,"MOVSS raw time preserves bits");}
    for(U interval:{0u,0x80000000u,0x7F800000u,0x7FC12345u,bits(-1)}){Fixture f;f.set(Fixture::timing+0x20,interval);check(f.run()==1,"fallback interval exceptional values");if(interval==0x7FC12345)check((f.state_word(4)&0x7F800000)==0x7F800000&&(f.state_word(4)&0x7FFFFF)!=0,"fallback NaN time");else check(f.state_word(4)==(interval==0x80000000?0x80000000u:interval==bits(-1)?bits(-77):interval),"fallback interval scalar result");}
}

void final_live_reads_and_partial_prefixes(){
    for(bool throws:{false,true}){Fixture f;f.set(0x424F4AE8,0);bool reached=false;f.hook=[&](U site){if(site==0x41BC0660){reached=true;check(f.get(f.frame.stack_base-4)==f.frame.stack_base+0xC0&&f.get(f.frame.stack_base-8)==f.frame.stack_base+0x70&&f.get(f.frame.stack_base-0xC)==f.frame.stack_base+0x40&&f.get(f.frame.stack_base-0x10)==f.frame.stack_base+0x60,"formatter native PUSH cells before actual call");if(throws)throw std::runtime_error("formatter failure");}};if(throws)failure([&]{f.run(bits(1),1);},"formatter actual failure");else check(f.run(bits(1),1)==1,"formatter actual success");check(reached,"formatter injected site reached");if(throws)check(f.copy_dest.empty()&&f.get(Fixture::entry+0xB4)==101&&f.get(f.frame.stack_base-0x10)==f.frame.stack_base+0x60,"formatter throw retains cache and all argument stores");}

    {Fixture f;f.hook=[&](U site){if(site==0x4135F0E0){f.set(f.frame.frame_pointer+8,bits(12));f.set(f.frame.frame_pointer+0xC,0x12345601);}};check(f.run()==1,"live argument cells after history call");check(f.state_word(4)==bits(12)&&f.frames.empty(),"fresh low option/value avoids getter");check(f.get(f.frame.frame_pointer+0xC)==0x12345601,"actual callback raw option remains");}
    {Fixture f;f.hook=[&](U site){if(site==0x414F2A50)f.set(f.frame.stack_base+0x5C,bits(2));};check(f.run()==1,"live interval after real getter");check(f.state_word(4)==bits(154),"getter multiplication rereads native interval spill");}
    {Fixture f;f.convar();f.mode=1;f.set(Fixture::history+0x20,bits(12));f.hook=[&](U site){if(site==0x34)f.set(Fixture::entry+0x38,bits(12));};check(f.run(bits(2.5f),1)==1,"entry angle reread after actual convar");check(f.state_word(0x20)==bits(4)&&f.state_word(0x10)==bits(8)&&f.state_word(0xC)==bits(9),"packed old angle retained while later comparison is fresh");}
    {Fixture f;f.set(0x42241C4C,1);check(f.run(bits(2.5f),1)==1,"null convar nonzero global mode");check(std::count_if(f.bindings.begin(),f.bindings.end(),[](auto b){return b.token==Fixture::entry+0x38;})==1,"null mode retains original angle read");}
    {Fixture f;f.convar();f.mode=0;f.add(0x32000000,0x38,0);f.set(0x32000000+0x30,bits(20));f.set(0x32000000+0x34,bits(21));f.hook=[&](U site){if(site==0x34)f.set(f.frame.stack_base+0x38,0x32000000);};check(f.run(bits(1),1)==1,"history pointer reread after actual convar");check(f.state_word(8)==bits(5)&&f.state_word(0x24)==bits(7)&&f.state_word(0x10)==bits(20)&&f.state_word(0xC)==bits(21),"early history fields cached later timing pointer live");}
    {Fixture f;f.set(0x424F4AE8,0);f.add(0x21000000,0x3000,0);f.add(0x44100000,0x100,0);f.set(0x21001000,0x44100000);f.set(0x44100000,Fixture::header);f.hook=[&](U site){if(site==0x41BC0660)f.set(f.frame.stack_base+0x3C,0x21000000);};check(f.run(bits(1),1)==1,"diagnostic caches actor before actual formatter");check(f.copy_sizes[0]==96&&f.process_actors==std::vector<U>({0x21000000}),"metadata actor cached process actor freshly restored");}
    for(bool inner:{false,true}){Fixture f;if(inner)f.set(Fixture::metadata,0);else f.set(Fixture::actor+0x1000,0);check(f.run(bits(1),1)==1,"missing metadata header defaults byte count");check(f.copy_sizes[0]==0x1800,"header null uses native default1800");}
    for(U epoch:{0u,1u,0xFFFFFFFFu,0x80000000u,2u,0x7FFFFFFFu}){Fixture f;f.set(0x42500674,epoch);bool unsupported=epoch==2||epoch==0x7FFFFFFF;if(unsupported)failure([&]{f.run(bits(1),1);},"signed cache epoch rejection");else check(f.run(bits(1),1)==1,"signed cache epoch acceptance");check(f.get(Fixture::entry+0xB4)==101,"cache guard stage retains early entry writes");}
    for(U index:{0u,0xFFFFFFFFu,0x80000000u,64u,65u}){Fixture f;f.index=index;if(index==64)check(f.run(bits(1),1)==1,"actor index inclusive upper bound");else failure([&]{f.run(bits(1),1);},"actor index signed/later timing constraints");check(f.indices.size()==1&&f.indices[0]==std::array<U,2>{Fixture::actor+8,0x46001000},"actual index receiver and captured table");}
    for(U stage:{1u,3u,5u}){Fixture f;f.set(Fixture::entry+0xB0,0xE0);bool reached=false;f.hook=[&](U site){if(site==0x41B6D170&&f.process_actors.size()==stage){reached=true;throw std::runtime_error("process bank failure");}};failure([&]{f.run(bits(1),1);},"process bank throw");check(reached&&f.copy_dest.size()==stage&&f.process_actors.size()==stage,"process failure reached exact bank");check(f.get(Fixture::entry+0xB4)==101&&f.get(Fixture::entry+0xB8)==50,"process failure retains native cache writes");}
}

}
namespace {
struct ProcessingFailure {};

struct ProcessingCase final : fc::CandidateEntryStateEffects {
    Fixture f;
    std::vector<std::array<U,3>> targets;
    std::vector<U> operand_calls;
    std::map<U,U> operands;
    std::function<void()> on_index;
    unsigned index_calls{},sin_calls{},cos_calls{};
    unsigned fail_index{},fail_trig{};
    U fail_frame_site{};
    static constexpr U masks=0x49000000u,network_table=0x46001000u;

    ProcessingCase() {
        // The nested native frames share one seeded backing region with their
        // caller, including real PUSH argument aliases. No callee seed/result
        // is supplied by the frame binding.
        f.blocks.erase(f.frame.stack_base-0x100);
        f.add(f.frame.stack_base-0x1000,0x1400,0xA5);
        f.add(network_table,0x40,0);f.set(network_table+0x28,0xABCDEF12u);
        f.blocks.at(Fixture::header).resize(0x400,0);
        f.add(masks,0x400,0);f.set(Fixture::metadata+0x30,masks);
        f.add(0x424B34C8u,0xD8,0);f.byte(0x424B34C8u+72u,1);
        f.global(0x42501CB4u,0);f.global(0x4223DC24u,0);f.global(0x42508430u,0);
        f.byte(Fixture::history,0);
        for(U off:{0xCu,0x1Cu,0x20u,0x24u,0x28u,0x2Cu,0x30u,0x34u})f.set(Fixture::history+off,0);
        for(U off:{0u,4u,8u,0x38u})f.set(Fixture::entry+off,0);
        f.set(Fixture::actor+0x1808,0);
        for(U bank:{0xC0u,0x18C0u,0x30C0u,0x48C0u,0x60C0u})for(U row=0;row<2;++row) {
            const U base=Fixture::entry+bank+row*48;
            for(U word=0;word<12;++word)f.set(base+word*4,0);
            f.set(base,bits(1));f.set(base+0x14,bits(1));f.set(base+0x28,bits(1));
            f.set(base+0x2C,bits(10.0f+10.0f*static_cast<float>(row)));
            f.set(masks+row*4,0x7FF00);
        }
        f.supplied_frame=[&](U callee,U site,U parent) -> Frame {
            if(site==fail_frame_site)throw ProcessingFailure{};
            if(callee==0x41B6D170u) {
                check(parent==f.frame.stack_base,"entry processing frame used a different parent stack");
                const U bp=parent-0x14u;return{((bp-12u)&~15u)-0x140u,bp};
            }
            if(callee==0x41574070u)return{parent-0x9Cu,0};
            if(callee==0x107E7560u){const U argument_base=parent-0x14u,bp=(argument_base-8u)&~15u;return{bp-0x50u,bp};}
            if(callee==0x107E7780u){const U argument_base=parent-0x1Cu,bp=(argument_base-8u)&~15u;return{bp-0xD0u,bp};}
            if(callee==0x107E73A0u){const U bp=parent-0x10u;return{bp,bp};}
            throw ProcessingFailure{};
        };
    }
    std::uint8_t run() {
        return fc::candidate_entry_test_with_processing_al_ordinary(Fixture::entry,bits(1),1,
            f.frame,f,f,f,*this);
    }
    U instruction_operand_word(U cell)override {
        operand_calls.push_back(cell);
        const auto found=operands.find(cell);if(found==operands.end())throw ProcessingFailure{};
        return found->second;
    }
    U actor_index_virtual28_from_target(U receiver,U table,U target)override {
        targets.push_back({receiver,table,target});++index_calls;
        check((receiver==Fixture::actor+8||receiver==0x22000008u)&&table==network_table&&target==0xABCDEF12u,
            "entry processing lost actual receiver/table/captured target");
        if(on_index)on_index();
        if(index_calls==fail_index)throw ProcessingFailure{};
        return receiver==Fixture::actor+8?1u:2u;
    }
    U convar_integer_virtual34_from_target(U,U,U)override{throw ProcessingFailure{};}
    std::uint8_t engine_virtual174_al_from_target(U,U,U)override{throw ProcessingFailure{};}
    U sin_420338d0_binary32(double angle)override {
        ++sin_calls;if(sin_calls+cos_calls==fail_trig)throw ProcessingFailure{};
        return bits(static_cast<float>(std::sin(angle)));
    }
    U cos_42030390_binary32(double angle)override {
        ++cos_calls;if(sin_calls+cos_calls==fail_trig)throw ProcessingFailure{};
        return bits(static_cast<float>(std::cos(angle)));
    }
};

void real_processing_composition() {
    const std::array<U,5> destinations{0x78C0,0x90C0,0xA8C0,0xC0C0,0xD8C0};
    const std::array<U,5> sites{0x41400892,0x414008D2,0x41400907,0x41400946,0x41400980};
    for(U flags:{0u,0x20u,0x80u,0x40u,0xE0u}) {
        ProcessingCase c;c.f.set(Fixture::entry+0xB0,flags);
        check(c.run()==1,"entry test with real processing did not complete");
        std::vector<U> selected{0};
        if(flags&0x20){selected.push_back(1);selected.push_back(2);if(flags&0x80)selected.push_back(3);}
        if(flags&0x40)selected.push_back(4);
        check(c.index_calls==selected.size()&&c.f.process_matrices.empty()&&
            c.sin_calls==selected.size()*3&&c.cos_calls==c.sin_calls,
            "entry test substituted a processing result or skipped actual matrix/angle policy");
        std::vector<U> actual_sites;
        for(const auto& call:c.f.frames)if(call[0]==0x41B6D170u)actual_sites.push_back(call[1]);
        check(actual_sites.size()==selected.size()&&c.f.copy_dest.size()==selected.size(),
            "entry test processing call/frame count differs");
        for(std::size_t n=0;n<selected.size();++n){
            const U bank=selected[n];
            check(actual_sites[n]==sites[bank]&&c.f.copy_dest[n]==Fixture::entry+destinations[bank],
                "entry test processing used a different native call site or matrix bank");
            for(U row=0;row<2;++row)check(c.f.get(Fixture::entry+destinations[bank]+row*48+0x2C)==
                bits(-4.0f+10.0f*static_cast<float>(row)),"composed matrix translation differs from analytic vertical correction");
        }
        check(c.f.get(Fixture::entry+0xB4)==101&&c.f.get(Fixture::entry+0xB8)==50,
            "real processing lost the entry test's earlier cache publication");
    }
    for(unsigned stage=1;stage<=5;++stage) {
        ProcessingCase c;c.f.set(Fixture::entry+0xB0,0xE0);c.fail_index=stage;bool caught=false;
        try{c.run();}catch(const ProcessingFailure&){caught=true;}
        check(caught&&c.index_calls==stage&&c.f.copy_dest.size()==stage&&c.f.process_matrices.empty(),
            "composed processing failure did not stop at its actual bank");
        for(unsigned bank=0;bank<stage;++bank)check(c.f.get(Fixture::entry+destinations[bank]+0x2C)==
            bits(bank+1==stage?10.0f:-4.0f),"composed processing throw lost copied/current or completed earlier banks");
        check(c.f.get(Fixture::entry+0xB4)==101&&c.f.get(Fixture::entry+0xB8)==50,
            "composed processing throw rolled back cache writes");
    }
    ProcessingCase frame;frame.fail_frame_site=0x41400892;bool caught=false;
    try{frame.run();}catch(const ProcessingFailure&){caught=true;}
    check(caught&&frame.index_calls==0&&frame.f.copy_dest.size()==1&&
        frame.f.get(frame.f.frame.stack_base-4)==frame.f.frame.stack_base+0x90&&
        frame.f.get(frame.f.frame.stack_base-8)==0x7FF00&&
        frame.f.get(frame.f.frame.stack_base-0xC)==Fixture::entry+0x78C0,
        "missing actual process frame lost preceding copy/PUSH stores or invoked backend");
    ProcessingCase trig;trig.fail_trig=2;caught=false;
    try{trig.run();}catch(const ProcessingFailure&){caught=true;}
    check(caught&&trig.index_calls==1&&trig.sin_calls+trig.cos_calls==2&&trig.f.copy_dest.size()==1&&
        trig.f.get(Fixture::entry+0x78C0+0x2C)==bits(10),
        "actual processing CRT throw invented output correction or skipped partial call prefix");

    ProcessingCase live;live.f.add(0x22000000,0x3000,0);live.f.set(0x22000008,ProcessingCase::network_table);
    live.f.set(0x22001000,Fixture::metadata);live.f.byte(0x424B34C8u+144u,1);
    live.on_index=[&]{if(live.index_calls==1){
        live.f.set(live.f.frame.stack_base+0x3C,0x22000000);
        live.f.set(Fixture::entry+0xB0,0xE0);
    }};
    check(live.run()==1&&live.targets.size()==5,"actual processor mutation did not affect later bank decisions");
    for(unsigned bank=0;bank<5;++bank)check(live.targets[bank][0]==(bank==4?0x22000008u:Fixture::actor+8),
        "entry test lost cached middle actors or fresh final actor across real processing");
}

void real_processing_client_composition() {
    const auto setup=[](ProcessingCase& c,bool second){
        c.f.set(Fixture::header+0x9C,3);c.f.set(Fixture::entry+0x38,bits(3));c.f.byte(Fixture::history,1);
        const U bank=0x424B34C8u+72u;
        c.f.set(bank+0xC,second?3u:2u);c.f.set(bank+0x10,second?2u:3u);
        c.f.set(Fixture::header+0x11C,1);c.f.set(Fixture::header+0x120,0x200);
        c.f.set(Fixture::header+0x20C,0x40);c.f.set(Fixture::header+0x240,0);
        c.f.set(Fixture::header+0x25C,1);c.f.set(Fixture::header+0x278,2);
        for(U row=0;row<3;++row){
            const U matrix=Fixture::entry+0xC0+row*48;
            for(U word=0;word<12;++word)c.f.set(matrix+word*4,0);
            c.f.set(matrix,bits(1));c.f.set(matrix+0x14,bits(1));c.f.set(matrix+0x28,bits(1));
            c.f.set(matrix+0xC,bits(static_cast<float>(row)));c.f.set(matrix+0x1C,bits(row==1?1.0f:0.0f));
            c.f.set(ProcessingCase::masks+row*4,0x7FF00);
        }
        c.operands.emplace(second?0x41B6DC3Du:0x41B6DBE5u,0xD00001u);
    };
    for(bool second:{false,true}) {
        ProcessingCase c;setup(c,second);
        check(c.run()==1&&c.f.process_matrices.empty(),"entry test did not use real processing/client tail");
        check(c.operand_calls==std::vector<U>{second?0x41B6DC3Du:0x41B6DBE5u},
            "composed processing consumed an unused or different client signature operand");
        check(std::count_if(c.f.frames.begin(),c.f.frames.end(),[](const auto& call){return call[0]==0x107E7560u;})==1&&
            std::count_if(c.f.frames.begin(),c.f.frames.end(),[](const auto& call){return call[0]==0x107E7780u;})==1,
            "composed entry test skipped actual client wrapper/solver");
        const U matrices=Fixture::entry+0x78C0;
        check(c.f.get(matrices+0x2C)==bits(-1)&&c.f.get(matrices+96+0xC)==bits(2)&&
            c.f.get(matrices+96+0x1C)==0&&c.f.get(matrices+96+0x2C)==0,
            "composed processing/client math changed root translation or retained target endpoint");
        const auto distance=[&](U a,U b){double squared=0;for(U off:{0xCu,0x1Cu,0x2Cu}){
            const double delta=static_cast<double>(std::bit_cast<float>(c.f.get(matrices+a*48+off)))-
                static_cast<double>(std::bit_cast<float>(c.f.get(matrices+b*48+off)));squared+=delta*delta;
        }return std::sqrt(squared);};
        check(std::abs(distance(0,1)-std::sqrt(2.0))<0.0005&&std::abs(distance(1,2)-std::sqrt(3.0))<0.0005,
            "composed client solve changed independently measured segment lengths");
    }
    ProcessingCase missing;setup(missing,false);missing.operands.clear();bool caught=false;
    try{missing.run();}catch(const ProcessingFailure&){caught=true;}
    check(caught&&missing.f.copy_dest.size()==1&&missing.f.get(Fixture::entry+0xB4)==101&&
        missing.f.get(Fixture::entry+0x78C0+0x2C)==bits(-1)&&
        std::none_of(missing.f.frames.begin(),missing.f.frames.end(),[](const auto& call){return call[0]==0x107E7560u;}),
        "missing actual client operand lost preceding translations/cache or invented client result");
}
}

int main(){try{check((_mm_getcsr()&0xFFC0u)==0x1F80u,"required strict SSE2 FP controls");basic_and_false_paths();modes_and_raw_options();targets_guards_and_failures();flags_counts_and_aliases();integer_and_fp_boundaries();final_live_reads_and_partial_prefixes();real_processing_composition();real_processing_client_composition();std::cout<<checks<<" candidate entry test checks passed\n";return 0;}catch(const std::exception& error){std::cerr<<"after "<<checks<<" checks: "<<error.what()<<'\n';return 1;}}
