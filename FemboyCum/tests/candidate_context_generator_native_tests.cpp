#include "candidate_context_generator_native_fixture.hpp"

namespace {
void native_copied_history(){NativeFixture f;f.simple();f.run_native(3);check(f.traces==0&&f.angles==0,"native copy branch avoids movement");check(f.word(Fixture::G+0x260u)==Fixture::B+3u*0x38u,"native copy produced all records");check(!f.phases.empty(),"native copy uses actual opaque phases");}
void native_movement(){
    // Movement receiver is G+FC, so its +78 flags DWORD is G+174. Native
    // TEST CL,1 at4146BCF1 takes C2E5/C3CA when set; clear takes BCFA/BD47.
    // These two angle calls are alternative branches, each makes six CRT calls.
    for(U flag:{0u,1u}){NativeFixture f;Fixture projection;f.put(Fixture::G+0x174u,flag);projection.put(Fixture::G+0x174u,flag);projection.run(1);
        f.missing_gp=std::pair{0x4146B5EAu,Reg::Eax};f.run_native(1);
        check(f.traces>0&&f.angles==6,"one reached native angle entry makes its six actual CRT calls");
        const U reached=flag?0x4146C3CAu:0x4146BD47u,skipped=flag?0x4146BD47u:0x4146C3CAu;
        check(std::count(f.sites.begin(),f.sites.end(),reached)==1&&std::count(f.sites.begin(),f.sites.end(),skipped)==0,"native angle branch follows corroborated flag input");
        check(f.handle_calls==projection.handle_calls&&f.resource_calls==projection.resource_calls,"native handle/resource graph agrees for disjoint ordinary fixture");
        check(f.word(Fixture::B+4u)==bits(0.15625f)&&f.word(Fixture::B+8u)==bits(0),"native empty-world output matches independent constant-velocity recurrence");
        check(std::equal(f.bind_bytes(Fixture::B,56).begin(),f.bind_bytes(Fixture::B,56).end(),projection.bind_bytes(Fixture::B,56).begin()),"native and body projection record bits agree as secondary disjoint check");
    }
}
void native_resource_and_tls(){NativeFixture f;f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,1);f.byte(Fixture::G+0x139u,1);f.fp(Fixture::MODEL+0x134u,1);f.put(Fixture::MODEL+0x1D0u,2);f.run_native(1);check(f.handle_calls>0&&f.resource_calls>0,"native actual handle/resource helpers reached by command input");check(!f.tls_sites.empty(),"native command path reaches actual TLS array/block MOVs");}
void native_zero_rotate_keeps_deferred_word(){NativeFixture f;f.missing_gp=std::pair{0x4146B2C2u,Reg::Edx};f.run_native(1);check(f.traces>0,"zero-rotate missing-GP fixture reaches actual trace");check(std::find(f.gp_read_words.begin(),f.gp_read_words.end(),std::pair{0x4146B2C2u,Reg::Edx})==f.gp_read_words.end(),"count32 rotates do not acquire dead returned EDX before source LEA overwrite");}
void native_classification_and_fmod(){NativeFixture f;f.simple();f.put(Fixture::G+0x224u,0x31u);f.byte(Fixture::G+0x84u,1);f.put(Fixture::G,1);f.put(Fixture::G+0x38u,1);f.put(Fixture::G+0x7Cu,2);f.fp(Fixture::G+0x3Cu,170);f.fp(Fixture::G+0x40u,190);f.fp(Fixture::G+0x24Cu,5);unsigned calls{};
    f.on_fmod=[&](double value,double modulus){check(value==(++calls==1?195.0:175.0)&&modulus==360.0,"native classifier/fmod consumes exact reached outgoing doubles");};f.run_native(2);check(calls==2&&f.word(Fixture::G+0x88u)==bits(175),"native complete classifier and historical FSTP result route");check(f.word(Fixture::B+40u)==0&&f.word(Fixture::B+96u)==bits(-165),"native phase records preserve source normalization order");}
void native_actual_return_data(){
    {NativeFixture f;f.simple();f.missing_read=Fixture::S+0x114u;f.after_phase=[](NativeFixture::Phase& phase){if(phase.call.instruction==0x413432CCu)phase.gp[4]=Fixture::S+0x100u;};bool inspected{};f.on_native_failure=[&](Abi& abi){inspected=true;check(abi.reg(Reg::Esp).read()==Fixture::S+0x100u,"post-fill source consumes actual returned ESP");};bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed&&inspected,"shifted-stack first reload fails at actual ESP+14");check(f.word(Fixture::G+0x260u)==Fixture::B&&f.word(Fixture::S-4u)==0x413432D1u,"actual ESP failure retains CALL/fill but no end publication");}
    for(Reg changed:{Reg::Ebx,Reg::Esi}){NativeFixture f;f.simple();f.missing_read=Fixture::S+0x30u;f.after_phase=[changed](NativeFixture::Phase& phase){if(phase.call.instruction==0x413432CCu)phase.gp[static_cast<unsigned>(changed)]=changed==Reg::Ebx?Fixture::B+0x1000u:Fixture::G+0x1000u;};bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed,"actual nonvolatile publication stops at following missing vector reload");if(changed==Reg::Ebx)check(f.word(Fixture::G+0x260u)==Fixture::B+0x1038u,"source uses actual post-fill EBX for end publication");else check(f.word(Fixture::G+0x1260u)==Fixture::B+56u&&f.word(Fixture::G+0x260u)==Fixture::B,"source uses actual post-fill ESI receiver");}
}
void native_dynamic_trace_epilogue(){
    NativeFixture f;bool redirected{},inspected{};U alternate{};
    f.after_phase=[&](NativeFixture::Phase& phase){if(phase.call.instruction!=0x4146B2C2u||redirected)return;redirected=true;const U original=phase.gp[3].read();alternate=original-0x400u;
        const auto put=[&](U token,U value){std::memcpy(phase.stack.data()+token-STACK_BEGIN,&value,4);};
        phase.gp[3]=alternate;put(phase.gp[4].read()+0x68u,0x12345678u^alternate);
        put(alternate-0xCu,0x11111111u);put(alternate-8u,0x22222222u);put(alternate-4u,0x33333333u);put(alternate,0x44444444u);put(alternate+4u,0xDEADBEEFu);
    };
    f.on_native_failure=[&](Abi& abi){if(!redirected)return;inspected=true;check(abi.reg(Reg::Esp).read()==alternate+4u,"trace LEA and four POPs reach actual redirected RET cell");check(abi.reg(Reg::Esi).read()==0x11111111u&&abi.reg(Reg::Edi).read()==0x22222222u&&abi.reg(Reg::Ebx).read()==0x33333333u&&abi.reg(Reg::Ebp).read()==0x44444444u,"trace dynamic epilogue consumes all supplied saved cells in native order");check(abi.exception_chain_head()==Fixture::S-0x20u,"closed RET failure performs no guessed movement SEH restoration");};
    bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateNativeAbiPath&){failed=true;}check(failed&&redirected&&inspected,"redirected trace RET rejects actual wrong word after completed POPs");
}
void native_growth_and_terminal_prefix(){
    {NativeFixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.run_native(74);const U begin=f.word(Fixture::G+0x25Cu);check(begin==0x800020u&&f.word(begin-4u)==0x800000u,"native aligned growth stores exact allocation header");check(f.word(Fixture::G+0x260u)==begin+74u*56u,"native aligned growth publishes complete extent");}
    {NativeFixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.put(0x4223DC24u,0x10000000u);bool inspected{};f.on_native_failure=[&](Abi& abi){inspected=true;check(abi.reg(Reg::Esp).read()==Fixture::S-0x1Cu,"native growth terminal CALL owns physical return cell");};bool failed=false;try{f.run_native(0x4924925u);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed&&inspected&&f.primitive_sites.empty(),"native growth bound fails before an actual allocation");check(f.word(Fixture::S-0x1Cu)==0x4134E500u&&f.word(Fixture::S-0x14u)==Fixture::G,"growth terminal retains CALL word and saved SI prefix");}
}
void native_forged_entry(){for(unsigned field=0;field<3;++field){NativeFixture f;f.before_native_entry=[field](Boundary& call){if(field==0)++call.phase.ordinal;else if(field==1)++call.instruction;else ++call.return_eip;};bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateNativeAbiPath&){failed=true;}check(failed,"native forged boundary rejected before source prologue");for(U offset:{0x6Cu,0x70u,0x74u,0x78u})check(f.word(Fixture::S+offset)==0xA5A5A5A5u,"forged boundary writes no callee save cell");check(f.sites.empty()&&f.primitive_sites.empty(),"forged boundary performs no frame/primitive acquisition");check(f.word(Fixture::S+0x7Cu)==0x4135F49Au,"forged boundary retains issued caller CALL word");}}
template<class T>void receiver_alias(T& fixture,U receiver,bool grow){if(grow){fixture.put(Fixture::G+0x25Cu,0);fixture.put(Fixture::G+0x260u,0);fixture.put(Fixture::G+0x264u,0);}const auto view=fixture.bind_bytes(Fixture::G,0x300u);const std::vector<std::uint8_t> captured(view.begin(),view.end());fixture.write_bytes(receiver,captured);}
void native_call_and_saved_si_branch_aliases(){
    for(bool grow:{false,true}){
        const U receiver=Fixture::S-(grow?0xA8u:0x98u);NativeFixture native;Fixture old;receiver_alias(native,receiver,grow);receiver_alias(old,receiver,grow);
        bool old_movement{};old.at_call=[&](U site){if(site==0x41343753u){old_movement=true;throw fc::UnsupportedCandidateContextGeneratorPath("body projection branch counterexample stop");}};
        bool stopped{};try{fc::generate_candidate_context_history_baseline_ordinary(receiver,1,{Fixture::S,0},old,old,old.components,old);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){stopped=true;}
        check(stopped&&old_movement,"body-only omitted CPU stores select the old movement branch");
        native.run_native(1,receiver);check(native.traces==0&&native.angles==0,"complete source-owned CALL/save data selects copied history instead");
        const U observed=native.word(receiver+0x94u);
        check((observed&0xFFu)==(grow?(receiver&0xFFu):0xD1u),"branch consumes actual saved-SI or fill-CALL low byte");
        if(grow)check(observed==receiver,"growth saves exact generator SI at receiver+94");else check(observed==0x413432D1u,"fill return word aliases exact receiver+94 DWORD");
        const U begin=native.word(receiver+0x25Cu);check(native.word(receiver+0x260u)==begin+56u,"alias fixture completes the selected copied record");
    }
}
void native_missing_frame(){NativeFixture f;f.missing_frame=0x41343200u;bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed,"native missing frame fails after complete prefix");check(f.word(Fixture::S+0x7Cu)==0x4135F49Au,"native missing frame retains enclosing CALL word");check(f.word(Fixture::S+0x6Cu)==0xA0A00001u,"native missing frame retains saved SI");check(f.primitive_sites.empty(),"missing generator frame does not invoke a primitive");}
void native_missing_argument(){NativeFixture f;f.simple();f.missing_read=Fixture::S;bool failed=false;try{f.run_native(1);}catch(const fc::UnsupportedCandidateContextGeneratorPath&){failed=true;}check(failed,"native missing actual fill argument fails in backend");check(f.word(Fixture::S-4u)==0x413432D1u,"native argument failure retains actual fill CALL word");check(f.primitive_sites.empty(),"failed backend argument read never records normal completion");}
}
int main(){const auto legacy_checks=checks;try{_mm_setcsr(0x1F80u);native_copied_history();native_movement();native_resource_and_tls();native_zero_rotate_keeps_deferred_word();native_classification_and_fmod();native_actual_return_data();native_dynamic_trace_epilogue();native_growth_and_terminal_prefix();native_forged_entry();native_missing_frame();native_missing_argument();native_call_and_saved_si_branch_aliases();std::cout<<"native generator "<<(checks-legacy_checks)<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"native generator check "<<(checks-legacy_checks)<<": "<<e.what()<<'\n';return 1;}}
