#include "candidate_history_time_native_fixture.hpp"
#include <fstream>
namespace {
U signed_bits(std::int32_t x){return std::bit_cast<U>(x);}
std::int32_t signed_value(U x){return std::bit_cast<std::int32_t>(x);}
U tick_oracle(U now,U input,U engine,U interval,bool hit,U cached=0,U factor=0x3A83126Fu){
 float x=mul(number(engine),number(factor));float clamped=std::isnan(x)?x:(x>0.0f?x:0.0f);
 // MINSS chooses its second operand for NaN and equal values.
 clamped=std::isnan(clamped)||!(clamped<1.0f)?1.0f:clamped;
 const float q=add(clamped/number(interval),0.5f);
 const U adjustment=!std::isfinite(q)||double(q)>=2147483648.0||double(q)<-2147483648.0?0x80000000u:signed_bits(static_cast<std::int32_t>(q));
 if(!hit)return now-input+adjustment;
 const U sum=input+cached,upper=now+2u*adjustment,alternate=now+adjustment-input+1u;
 return signed_value(sum)>signed_value(upper)||signed_value(sum)<signed_value(now)?alternate:cached;
}
void basic_complete_composition(){
 for(bool public_entry:{false,true}){TimeFixture f;f.run(0,0,public_entry);check(f.last_eax==321&&f.handle_calls==1&&f.resource_calls==0&&f.float_calls==0,"complete Time source composes real handle query and disabled controller");f.preserved(0);}
 {TimeFixture f;f.enabled();f.run(0);check(f.handle_calls==1&&f.resource_calls==1&&f.float_calls==0,"default false preset routes real resource predicate and skips tick");check(f.last_eax==321,"disabled limit returns source integer baseline");}
}
void predicate_branches_and_partial_al(){
 for(U value:{7u,9u,8u,0x12340007u,0xFFFFFFF0u}){TimeFixture f;f.put(Fixture::MODEL+0xC8u,value);f.run(2);const U difference=value-7u,expected=(difference&0xFFFFFF00u)|U((difference&0xFFFFFFFDu)!=0);check(f.last_eax==expected,"predicate SETNE updates only AL after full source subtraction");f.preserved(2);check(f.resource_calls==1,"predicate uses complete real resource query");}
 {TimeFixture f;f.unbound=Reg::Eax;f.run(2,0);check(f.last_eax==0&&f.resource_calls==0,"null predicate XOR defines EAX without incoming GP query");}
 for(U kind:{4u,10u}){TimeFixture f;f.byte(Fixture::ACTOR+0x20u,kind);f.byte(Fixture::ACTOR+0x24u,1);f.run(2);check(f.last_eax==0&&f.resource_calls==0,"flagged excluded resource kind skips query");}
 {TimeFixture f;f.byte(Fixture::ACTOR+0x20u,3);f.byte(Fixture::ACTOR+0x24u,1);f.run(2);check(f.last_eax==1&&f.resource_calls==1,"other flagged kind reaches resource query");}
 {TimeFixture f;f.resource_result=0;f.missing_gp=std::pair{0x41B690E9u,Reg::Eax};f.run(2);check(f.last_eax==0,"null real resource result defines predicate false");}
}
void settings_and_controller_branches(){
 for(unsigned gate=0;gate<5;++gate){TimeFixture f;f.enabled();switch(gate){case 0:f.byte(0x42500974u,0);break;case 1:f.byte(0x424B1C9Cu,1);break;case 2:f.put(0x42500660u,0);break;case 3:f.put(0x42500660u,0xFFFFFFFFu);break;case 4:f.byte(0x425009DCu,1);break;}
  f.run(1);check(f.last_eax==321&&f.resource_calls==0&&f.float_calls==0,"each controller setting gate exits before helper calls");f.preserved(1);}
 for(bool selected:{false,true}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Eu,selected);f.byte(TimeFixture::CONFIG+(selected?0xC7Du:0xC7Cu),1);f.run(1);const U input=8u;check(f.last_eax==tick_oracle(110,input,f.auxiliary,bits(0.015625f),false)+2u,"selected C7 index follows independent tick recurrence");check(f.reached(0x414F2B4Fu)&&f.float_calls==1,"selected preset routes first actual predicate CALL");}
 for(bool matching:{false,true}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,matching?10u:9u);f.put(0x4223FE28u,20);f.run(1);check((f.float_calls!=0)==matching,"first preset network guards use signed counter comparisons");}
 for(bool b8select:{false,true})for(bool forced:{false,true}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xB8Eu,b8select);f.byte(TimeFixture::CONFIG+(b8select?0xB8Du:0xB8Cu),1);f.byte(0x4223F42Cu,forced);f.put(Fixture::MODEL+0x184u,2);f.put(0x425007F8u,10);f.run(1);check(f.reached(0x414F2B4Fu)&&f.float_calls==1,"nested model and B8 source choices route first predicate path");}
 {TimeFixture f;f.enabled();f.byte(0x4223F42Cu,1);f.byte(TimeFixture::CONFIG+0xB8Cu,0);f.put(0x425057F4u,3);f.run(1);check(f.reached(0x414F2BADu)&&f.reached(0x414F2C37u)&&f.float_calls==1,"second predicate true selects bounded positive limit");check(f.last_eax==tick_oracle(110,6u,f.auxiliary,bits(0.015625f),false)+2u,"second predicate limit uses minimum source integer");}
 for(U limit:{0u,0xFFFFFFFFu}){TimeFixture f;f.enabled();f.put(0x425057F4u,limit);f.run(1);check(f.last_eax==321&&f.float_calls==0,"nonpositive second-path limit preserves integer baseline");}
 {TimeFixture f;f.enabled();f.put(Fixture::MODEL+0xC8u,7);f.put(0x425057F4u,3);f.run(1);check(f.last_eax==321&&f.float_calls==0,"false predicate AL prevents second-path tick");}
 for(U ring:{2u,8u,0u,0xFFFFFFFFu}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);f.put(0x4250580Cu,1);f.put(0x42505808u,17);f.put(0x42505810u,ring);f.run(1);const U selected=ring&&signed_value(ring)>0&&ring<5u?ring:5u;check(f.last_eax==tick_oracle(110,selected+3u,f.auxiliary,bits(0.015625f),false)+2u,"ring selector handles wrap index and signed positive minimum");}
}
void tick_numeric_branches(){
 for(std::int32_t counter:{0,1,149,150,151,-1,-149,-150,-151,2147483647,(-2147483647-1)})for(bool hit:{false,true}){
  TimeFixture f;f.put(TimeFixture::NETWORK+0x4D2Cu,signed_bits(counter));const std::int32_t remainder=counter%150;const U address=0x424F7E98u+signed_bits(remainder)*0x98u;
  f.put(address,hit?signed_bits(counter):~signed_bits(counter));f.put(address+4,109);f.run(3,4);
  check(f.last_eax==tick_oracle(110,4,f.auxiliary,bits(0.015625f),hit,109),"tick signed64 magic division/remainder matches independent signed modulo oracle");f.preserved(3);
  check(f.reached(hit?0x414E21B9u:0x414E2241u)&&f.float_calls==1,"signed counter selects correct actual virtual30 branch");
 }
 for(U engine:{bits(-1.0f),bits(-0.0f),bits(0.0f),bits(0.2f),bits(1.0f),bits(2.0f),0x7FC12345u,0x7F800000u,0xFF800000u})for(bool hit:{false,true}){
  TimeFixture f;f.auxiliary=engine;f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.put(0x424F7E9Cu+10u*0x98u,123);f.run(3,4);check(f.last_eax==tick_oracle(110,4,engine,bits(0.015625f),hit,123),"tick min/max NaN and signed-zero selection matches scalar oracle");
 }
 for(U interval:{bits(0.0f),bits(-0.0f),bits(1.0e-30f),bits(-0.25f),0x7FC12345u}){TimeFixture f;f.fp(Fixture::TIME+0x20u,number(interval));f.run(3,4);check(f.last_eax==tick_oracle(110,4,f.auxiliary,interval,false),"tick CVTT invalid and signed division preserve indefinite and wrap32");}
 for(U now:{0u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFEu})for(U input:{0u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu})for(U cache:{0u,110u,0x80000000u,0xFFFFFFFFu}){
  TimeFixture f;f.put(0x424B1C74u,now);f.put(0x424F4B7Cu,0);f.put(0x424F7E98u+10u*0x98u,10);f.put(0x424F7E9Cu+10u*0x98u,cache);f.run(3,input);check(f.last_eax==tick_oracle(now,input,f.auxiliary,bits(0.015625f),true,cache),"cache-hit wrap arithmetic and signed CMOV boundaries match independent oracle");
 }
}
void initial_failures(){
 for(unsigned route=0;route<4;++route){TimeFixture f;f.before_entry=[](Abi&,Boundary& c){++c.return_eip;};expect_failure([&]{f.run(route);});check(f.directional_writes.size()==(route?2u:1u),"forged call rejected before source prologue writes");}
 {TimeFixture f;f.before_entry=[](Abi& a,Boundary&){a.define_register(Reg::Esp,TimeFixture::P-8);};expect_failure([&]{f.run(0);});check(f.directional_writes.size()==1,"physical ESP mismatch has no callee effects");}
 {TimeFixture f;f.deny_reads=true;expect_failure([&]{f.run(0);});check(f.word(TimeFixture::P-8)==0xA0A00003u&&f.word(TimeFixture::P-0x14u)==0xA0A00001u,"write-only directional prefix completes four saves before first read");}
}
void complete_coverage_and_initialized_boundaries(){
 for(bool public_entry:{false,true}){TimeFixture f;f.put(Fixture::G+0x700u,Fixture::ACTOR);f.put(0x424B0020u,Fixture::G+0x710u-Fixture::ACTOR);f.put(0x424B03D4u,Fixture::G+0x720u-Fixture::ACTOR);f.run(0,0,public_entry);check(f.last_eax==321&&f.handle_calls==1,"nonnull large local pointer follows initialized wrapper joins");check(public_entry||(f.reached(0x414F2DBEu)&&f.reached(0x414F2A8Eu)),"both Time and controller pointer CMP/JA rows reached");}
 {TimeFixture f;f.enabled();f.put(0x425057F4u,3);f.after_phase=[&](NativeFixture::Phase& phase){if(phase.call.instruction==0x41B690E9u)f.put(0x42500660u,0);};f.run(1);check(f.reached(0x414F2C56u)&&f.float_calls==0,"post-resource changed integer limit reaches explicit final JMP");}
 for(unsigned route:{0u,1u}){TimeFixture f;f.put(Fixture::G+0x700u,0x3FFFFu);expect_failure([&]{f.run(route);});check((route==0||f.reached(0x414F2A8Eu))&&f.handle_calls==0&&f.resource_calls==0,"actual small nonzero local-pointer boundary retains prefix without helper");}
 const std::pair<unsigned,U> epochs[]={{0,0x424FD7A8u},{1,0x424B03BCu},{2,0x424B03B4u},{2,0x42500A04u},{3,0x425073E8u}};
 for(auto [route,global]:epochs){TimeFixture f;f.put(global,1);expect_failure([&]{f.run(route);});check(f.float_calls==0,"unselected cold epoch rejected before its external primitive");}
 for(unsigned route:{0u,1u,2u,3u}){TimeFixture f;for(U address:{0x424FD7A8u,0x424B03BCu,0x424B03B4u,0x42500A04u,0x425073E8u})f.put(address,0xFFFFFFFEu);f.put(0x701008u,0xFFFFFFFFu);f.run(route);f.preserved(route);check(f.float_calls==(route==3?1u:0u),"negative signed epoch comparison stays in initialized domain");}
}
void reserved_and_query_resource_prefixes(){
 {TimeFixture f;const U reserved=TimeFixture::P-0x2Cu;std::size_t begin{};f.before_read=[&](U a,U){if(a==0x424B03D4u){f.missing_read=reserved;begin=f.directional_reads.size();}};f.run(0);check(f.last_eax==321,"Time reserved DWORD remains unread after the real handle query");check(begin!=0&&std::none_of(f.directional_reads.begin()+begin,f.directional_reads.end(),[&](auto q){return q.first<=reserved&&std::uint64_t(reserved)<std::uint64_t(q.first)+q.second;}),"controller and final Time epilogue never acquire reserved cell");}
 {TimeFixture f;f.missing_frame=0x413130E0u;expect_failure([&]{f.run(0);});check(f.word(TimeFixture::P-0x2Cu)==0x414F2E26u&&f.handle_calls==0,"missing query frame occurs after its CALL/prologue and before dispatch");}
 {TimeFixture f;f.missing_frame=0x41B68FE0u;expect_failure([&]{f.run(2);});check(f.resource_calls==0,"missing resource frame preserves source prefix before dispatch");}
 {TimeFixture f;f.on_handle=[&]{f.put(0x42262700u,0xDEADBEEFu);};bool inspected{};f.on_failure=[&](Abi& abi){inspected=true;check(f.word(abi.reg(Reg::Esp).read())==0x413131A7u,"real cookie failure keeps its own actual CALL word");check(abi.reg(Reg::Esi).read()==Fixture::ACTOR,"cookie failure retains completed handle return before POPs");};expect_failure([&]{f.run(0);});check(inspected&&f.handle_calls==1,"closed cookie rereads changed global after actual handle call");}
 {TimeFixture f;f.put(Fixture::PEB+0xA8u,0);expect_failure([&]{f.run(0);});check(f.handle_calls==0,"real handle wrapper retains actual PEB checksum boundary");}
 for(U operand:{0x41313165u,0x41B6908Cu}){TimeFixture f;f.missing_operand=operand;expect_failure([&]{f.run(operand==0x41313165u?0u:2u);});check(f.handle_calls==0&&f.resource_calls==0,"actual query/resource instruction operand has no fallback");}
}
void target_spill_aliases_and_auxiliary_result(){
 for(bool hit:{false,true}){
  TimeFixture f;const U body=TimeFixture::tick_frame(),table=body+0x58u,target=0xFFFFFFFFu;f.expected_float_table=table;f.expected_float_target=target;f.put(TimeFixture::ENGINE,table);
  f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.put(0x424F7E9Cu+10u*0x98u,109);
  f.on_float=[&](const Entry& entry){check(f.word(table+0x30u)==0xFFFFFFFFu,"target cell aliases source-owned SI+88 state spill");check(entry.reg(Reg::Eax).read()==target,"CALL-EAX retains captured target across its preceding state spill");};
  f.missing_gp=std::pair{hit?0x414E21B9u:0x414E2241u,Reg::Eax};f.run(3,4);check(f.last_eax==tick_oracle(110,4,f.auxiliary,bits(0.015625f),hit,109),"auxiliary FSTP bits do not require unrelated returned EAX");
 }
 for(bool hit:{false,true}){TimeFixture f;const U body=TimeFixture::tick_frame();f.expected_float_table=body+0x58u;f.expected_float_target=0xFFFFFFFFu;f.put(TimeFixture::ENGINE,body+0x58u);f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);unsigned writes{};f.after_write=[&](U a,U){if(a==body+0x88u)++writes;};f.missing_read=body+0x88u;expect_failure([&]{f.run(3,4);});check(writes==1&&f.float_calls==0&&f.reached(hit?0x414E21ACu:0x414E2234u)&&!f.reached(hit?0x414E21AFu:0x414E2237u),"aliased target read failure precedes second state spill and CALL");}
 for(bool hit:{false,true}){TimeFixture f;const U body=TimeFixture::tick_frame(),slot=body+(hit?0x70u:0x74u);f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.missing_phase_stack=slot;f.run(3,4);check(f.word(slot)==f.auxiliary,"completed FSTP source write defines bytes without acquiring unknown phase destination");}
 {TimeFixture f;const U slot=TimeFixture::tick_frame()+0x74u;f.after_write=[&](U a,U){if(a==slot)f.missing_read=slot;};expect_failure([&]{f.run(3,4);});check(f.word(slot)==f.auxiliary&&f.reached(0x414E2246u)&&!f.reached(0x414E224Bu),"MOVSS performs a fresh checked read after committed FSTP store");}
 {TimeFixture f;f.on_float=[&](const Entry& entry){const Word incoming=entry.reg(Reg::Eax);f.active->define_register(Reg::Eax,0xDEADBEEFu);check(incoming.read()==f.expected_float_target&&entry.reg(Reg::Eax).read()==f.expected_float_target,"virtual30 entry retains immutable incoming GP metadata");};f.run(3,4);check(f.last_eax==122,"auxiliary-only engine result keeps independent known numeric oracle");}
}
void actual_returned_state_and_dynamic_epilogue(){
 for(bool hit:{false,true}){TimeFixture f;const U body=TimeFixture::tick_frame(),redirect=body-0x200u;f.put(redirect+0x80u,0x13572468u);f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.put(0x424F7E9Cu+10u*0x98u,109);
  f.after_phase=[&](NativeFixture::Phase& phase){phase.gp[1]=redirect;phase.gp[2]=500u;phase.gp[0]=hit?510u:7u;phase.gp[4]=TimeFixture::P-0x500u;};f.run(3,4);
  check(f.word(redirect+(hit?0x70u:0x74u))==f.auxiliary&&f.last_fs==0x13572468u,"actual returned SI redirects FSTP and FS0 load");
  check(f.last_eax==tick_oracle(500,hit?4u:7u,f.auxiliary,bits(0.015625f),hit,510),"current returned DI/BX drive tick arithmetic independently of entry seeds");check(f.last_esp==TimeFixture::P-4u,"tick source LEA ESP from actual BP overwrites unused opaque ESP");
 }
 for(Reg dead:{Reg::Eax,Reg::Ecx,Reg::Edx,Reg::Esp}){TimeFixture f;f.missing_gp=std::pair{0x414E2241u,dead};f.run(3,4);check(std::find(f.gp_read_words.begin(),f.gp_read_words.end(),*f.missing_gp)==f.gp_read_words.end(),"dead opaque return word is not eagerly acquired");}
 for(Reg required:{Reg::Esi,Reg::Edi,Reg::Ebx,Reg::Ebp}){TimeFixture f;f.missing_gp=std::pair{0x414E2241u,required};expect_failure([&]{f.run(3,4);});check(std::find(f.gp_read_words.begin(),f.gp_read_words.end(),*f.missing_gp)!=f.gp_read_words.end(),"required current opaque GP has no old-register fallback");}
 {TimeFixture f;const U redirected=TimeFixture::P-0x400u;U original_call{};f.after_phase=[&](NativeFixture::Phase& phase){original_call=phase.call.instruction;phase.gp[3]=redirected;auto put=[&](U a,U x){std::memcpy(phase.stack.data()+a-STACK_BEGIN,&x,4);};put(redirected-0xCu,0x11111111u);put(redirected-8u,0x22222222u);put(redirected-4u,0x33333333u);put(redirected,0x44444444u);put(redirected+4u,0xDEADBEEFu);};
  bool inspected{};f.on_failure=[&](Abi& abi){inspected=true;check(abi.reg(Reg::Esp).read()==redirected+4u,"dynamic tick RET reaches actual redirected cell");check(abi.reg(Reg::Esi).read()==0x11111111u&&abi.reg(Reg::Edi).read()==0x22222222u&&abi.reg(Reg::Ebx).read()==0x33333333u&&abi.reg(Reg::Ebp).read()==0x44444444u,"dynamic epilogue consumes all four actual POP cells in source order");};expect_failure([&]{f.run(3,4);});check(inspected&&original_call==0x414E2241u,"bad dynamic return rejects after completed source epilogue");}
 {TimeFixture f;f.after_phase=[&](NativeFixture::Phase& phase){const U cell=TimeFixture::P-4u;const U value=0x12345678u;std::memcpy(phase.stack.data()+cell-STACK_BEGIN,&value,4);};bool inspected{};f.on_failure=[&](Abi& abi){inspected=true;check(abi.reg(Reg::Esp).read()==TimeFixture::P-4u&&abi.exception_chain_head()==f.entry_fs,"outer Time RET corruption is observed after FS0 and all POPs");};expect_failure([&]{f.run(0);});check(inspected,"actual closed Time return word checked without synthetic cleanup");}
}
void missing_widths_constants_and_failures(){
 const std::tuple<unsigned,U,U> inputs[]={{1,0x42500974u,1},{2,Fixture::ACTOR+0x20u,2},{3,0x4205AA00u,4}};
 for(auto [route,address,width]:inputs)for(bool short_view:{false,true}){TimeFixture f;if(short_view)f.short_read=address;else f.missing_read=address;expect_failure([&]{f.run(route,route==2?Fixture::ACTOR:4u);});check(std::find(f.directional_reads.begin(),f.directional_reads.end(),std::pair{address,width})!=f.directional_reads.end(),"missing/short actual 1/2/4-byte source input rejects at its real width");}
 for(bool hit:{false,true})for(U address:{0x4205AA00u,0x4205A554u,0x4205A518u}){TimeFixture f;f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.missing_read=address;expect_failure([&]{f.run(3,4);});check(f.float_calls==1&&f.word(TimeFixture::tick_frame()+(hit?0x70u:0x74u))==f.auxiliary,"each of six live scalar constant reads follows committed auxiliary FSTP");}
 for(U address:{0x4205AA00u,0x4205A554u,0x4205A518u}){TimeFixture f;if(address==0x4205AA00u)f.fp(address,0.5f);if(address==0x4205A554u)f.fp(address,0.1f);if(address==0x4205A518u)f.fp(address,1.5f);f.run(3,4);check(f.last_eax==(address==0x4205AA00u?170u:address==0x4205A554u?112u:123u),"fresh scalar constant mutation changes actual tick numeric result");}
 {TimeFixture f;f.put(0x424F7E98u+10u*0x98u,10);f.missing_read=TimeFixture::P-4u;expect_failure([&]{f.run(3,4);});check(f.float_calls==0&&f.reached(0x414E2168u),"cache hit still reads actual input before consulting cached value");}
 {TimeFixture f;f.failed_write=TimeFixture::P-8u;expect_failure([&]{f.run(0);});check(f.directional_reads.empty()&&f.word(TimeFixture::P-4u)==0x41001005u,"read-only first save rejects with issued CALL prefix only");}
 {TimeFixture f;const U slot=TimeFixture::tick_frame()+0x74u;f.failed_write=slot;expect_failure([&]{f.run(3,4);});check(f.float_calls==1&&f.word(slot)==0xA5A5A5A5u&&!f.reached(0x414E2246u),"read-only FSTP destination rejects after actual opaque completion before MOVSS");}
 {TimeFixture f;const U slot=TimeFixture::tick_frame()+0x80u;f.missing_phase_stack=slot;expect_failure([&]{f.run(3,4);});check(f.word(TimeFixture::tick_frame()+0x74u)==f.auxiliary&&f.reached(0x414E227Cu),"missing phase SEH bytes reject only at current source load");}
 {TimeFixture f;bool poisoned{};f.on_float=[](const Entry&){throw std::runtime_error("authored actual engine failure");};f.on_failure=[&](Abi& abi){try{(void)abi.reg(Reg::Esp).read();}catch(const fc::UnsupportedCandidateNativeAbiPath&){poisoned=true;}};expect_failure([&]{f.run(3,4);});check(poisoned&&f.word(TimeFixture::tick_frame()-4u)==0x414E2243u&&f.word(TimeFixture::tick_frame()+0x74u)==0xA5A5A5A5u,"failed actual virtual30 poisons continuation and retains CALL without FSTP");}
}

void linked_public_time_full_graph(){
 for(U engine:{bits(-1.0f),bits(-0.0f),bits(0.0f),bits(0.25f),bits(1.0f),bits(2.0f),0x7FC12345u,0x7F800000u})for(bool hit:{false,true}){
  TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);f.auxiliary=engine;f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.put(0x424F7E9Cu+10u*0x98u,109);
  f.run(0);check(f.handle_calls==1&&f.resource_calls==1&&f.float_calls==1,"linked public Time entry executes real query/resource/tick closure");check(f.last_eax==tick_oracle(110,8,engine,bits(0.015625f),hit,109)+2u,"linked public Time entry matches independent numeric composition");f.preserved(0);
 }
 for(std::int32_t counter:{-151,-150,-1,0,149,150,2147483647,(-2147483647-1)}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,signed_bits(counter));f.put(TimeFixture::NETWORK+0x4D2Cu,signed_bits(counter));const U cell=0x424F7E98u+signed_bits(counter%150)*0x98u;f.put(cell,~signed_bits(counter));f.run(0);check(f.last_eax==120&&f.float_calls==1,"linked public Time uses signed magic-division cache lookup for all signed counter classes");}
 for(bool hit:{false,true})for(U missing:{0x4205AA00u,0x4205A554u,0x4205A518u}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.missing_read=missing;expect_failure([&]{f.run(0);});check(f.handle_calls==1&&f.resource_calls==1&&f.float_calls==1,"linked public missing actual scalar preserves completed real graph prefix");}
 {TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);bool poisoned{};f.on_float=[](const Entry&){throw std::runtime_error("actual public Time engine boundary failure");};f.on_failure=[&](Abi& abi){try{(void)abi.reg(Reg::Esi).read();}catch(const fc::UnsupportedCandidateNativeAbiPath&){poisoned=true;}};expect_failure([&]{f.run(0);});check(poisoned&&f.handle_calls==1&&f.resource_calls==1&&f.float_calls==1,"linked public Time propagates opaque failure without guessed unwind");}
 for(bool hit:{false,true}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);const U frame=TimeFixture::P-0x100u;f.expected_float_table=frame+0x58u;f.expected_float_target=0xFFFFFFFFu;f.put(TimeFixture::ENGINE,frame+0x58u);f.put(0x424F7E98u+10u*0x98u,hit?10u:0xFFFFFFFFu);f.put(0x424F7E9Cu+10u*0x98u,109);f.on_float=[&](const Entry& entry){check(entry.reg(Reg::Esi).read()==frame&&entry.reg(Reg::Eax).read()==0xFFFFFFFFu,"linked public Time preserves exact nested frame and aliased target across state spill");};f.run(0);check(f.last_eax==tick_oracle(110,8,f.auxiliary,bits(0.015625f),hit,109)+2u,"linked public target/spill alias reaches real numeric continuation");}
}

void exact_original_factor_and_explicit_unit_mutation(){
 for(U factor:{0x3A83126Fu,bits(1.0f)})for(U engine:{bits(0.25f),bits(7.8125f),bits(23.4375f),bits(249.99998f),bits(250.0f),bits(500.0f),bits(1000.0f),bits(2000.0f)}){
  TimeFixture f;f.auxiliary=engine;f.put(0x4205AA00u,factor);f.run(3,4);check(f.last_eax==tick_oracle(110,4,engine,bits(0.015625f),false,0,factor),"actual 0.001 binary32 factor and explicit unit-factor mutation match independent rounding oracle");
 }
 for(U engine:{bits(7.8124995f),bits(7.8125f),bits(7.812501f),bits(23.437498f),bits(23.4375f),bits(23.437502f),bits(999.99994f),bits(1000.0f)}){TimeFixture f;f.enabled();f.byte(TimeFixture::CONFIG+0xC7Cu,1);f.put(0x425007F8u,10);f.auxiliary=engine;f.run(0);check(f.word(0x4205AA00u)==0x3A83126Fu&&f.last_eax==tick_oracle(110,8,engine,bits(0.015625f),false)+2u,"linked public Time consumes original factor bits at rounding and clamp boundaries");}
}

}
int main(){try{basic_complete_composition();predicate_branches_and_partial_al();settings_and_controller_branches();tick_numeric_branches();initial_failures();complete_coverage_and_initialized_boundaries();reserved_and_query_resource_prefixes();target_spill_aliases_and_auxiliary_result();actual_returned_state_and_dynamic_epilogue();missing_widths_constants_and_failures();linked_public_time_full_graph();exact_original_factor_and_explicit_unit_mutation();check(all_time_rows.size()==317,"all317 selected Time source rows dynamically reached");
 std::ofstream out("native-time-dynamic-rows.txt");for(U va:all_time_rows)out<<std::hex<<va<<'\n';std::cout<<checks<<" checks passed; "<<all_time_rows.size()<<" selected Time rows dynamically reached\n"<<"linked public Time invocations: "<<public_time_invocations<<"; successful: "<<public_time_successes<<"; traced Time copies: "<<traced_time_invocations<<"; helper copies: "<<helper_invocations<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"Time fixture failure after "<<checks<<" checks: "<<e.what()<<'\n';return 1;}}
