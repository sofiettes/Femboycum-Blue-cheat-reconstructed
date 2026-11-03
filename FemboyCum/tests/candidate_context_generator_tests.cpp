#include "candidate_context_generator_fixture.hpp"

namespace {
void classification(){
    Fixture f;for(U high=0;high<0x10000u;++high)for(U low:{0u,1u,0xFFFFu}){
        const U x=(high<<16)|low;f.put(Fixture::G,x);const U exp=x&0x7F800000u,mantissa=x&0x7FFFFFu;
        const U expected=exp==0x7F800000u?(mantissa?2u:1u):(x&0x7FFFFFFFu)==0?0u:exp?0xFFFFFFFFu:0xFFFFFFFEu;
        check(fc::candidate_context_float_classification_return_bits_ordinary(Fixture::G,f)==expected,"independent full raw classifier oracle");
    }
    f.put(Fixture::G,0x3F800000u);f.missing_byte=Fixture::G;check(fc::candidate_context_float_classification_return_bits_ordinary(Fixture::G,f)==0xFFFFFFFFu,"normal does not read low WORD");
    f.missing_byte.reset();f.put(Fixture::G,0x7FC00000u);f.missing_byte=Fixture::G;check(fc::candidate_context_float_classification_return_bits_ordinary(Fixture::G,f)==2,"high mantissa NaN does not read low WORD");
    f.missing_byte.reset();f.put(Fixture::G,0x7F800000u);f.missing_byte=Fixture::G;unsupported([&]{(void)fc::candidate_context_float_classification_return_bits_ordinary(Fixture::G,f);});
}
void copied_history(){
    Fixture f;f.simple();f.put(Fixture::G+0x224u,0xBEEF7C31u);for(U n=4;n<0x38u;n+=4)f.put(Fixture::G+0x224u+n,0x3F000000u+n);
    f.put(Fixture::G+0x34u,0);f.put(Fixture::G+0x38u,4);f.fp(Fixture::G+0x240u,10);f.fp(Fixture::G+0x88u,25);f.run(2);
    check(f.word(Fixture::G+0x260u)==Fixture::B+112u,"complete two-record extent retained");
    check((f.word(Fixture::B)&0xFFFFu)==0x7C31u,"initial carried AH header retained");check((f.word(Fixture::B+56u)&0xFFFFu)==0x7C31u,"non-rollover carried AH retained");
    check((f.word(Fixture::B)&0xFFFF0000u)==0,"actual in-place zero fill initializes new padding");
    check(f.word(Fixture::B+0x1Cu)==bits(10.015625f)&&f.word(Fixture::B+56u+0x1Cu)==bits(10.03125f),"literal repeated time advance");
    for(U n:{4u,8u,12u,16u,20u,24u,32u,36u,44u,48u,52u})check(f.word(Fixture::B+n)==f.word(Fixture::G+0x224u+n),"native copied field");
    check(f.word(Fixture::B+40u)==bits(25),"saved phase value copied");check(f.sites.empty(),"simple branch does not acquire movement or growth");
}
void real_empty_world(){
    for(float dt:{0.015625f,0.1f})for(float vx:{-12.25f,0.0f,10.0f})for(float vy:{-3.0f,0.0f,7.5f}){
        Fixture f;f.fp(Fixture::TIME+0x20u,dt);f.fp(Fixture::G+0x120u,vx);f.fp(Fixture::G+0x124u,vy);f.run(3);
        float x=0,y=0;for(U n=0;n<3;++n){x=add(x,mul(vx,dt));y=add(y,mul(vy,dt));const U rec=Fixture::B+n*56u;check(f.word(rec+4u)==bits(x)&&f.word(rec+8u)==bits(y),"real movement and trace analytic empty-world recurrence");check(f.word(rec+0x10u)==bits(vx)&&f.word(rec+0x14u)==bits(vy),"zero acceleration/friction retains velocity");}
        check(f.angles>0&&f.traces>0,"real angle and trace controllers reached");check(f.word(Fixture::G+0x260u)==Fixture::B+3u*56u,"actual history extent after movement");
    }
}
void growth_and_wrapped_counts(){
    {Fixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.log_reads=true;
        f.on_allocate=[&]{check(std::find(f.reads.begin(),f.reads.end(),Fixture::S+0x24u)==f.reads.end(),"growth unused tag pointee not read");};
        f.run(3);const U p=f.word(Fixture::G+0x25Cu);check(p==0x800000u&&f.word(Fixture::G+0x260u)==p+168u&&f.word(Fixture::G+0x264u)==p+168u,"real growth publishes complete begin/end/capacity");
        check(f.sites==std::vector<U>{0x413432ACu},"real growth callsite frame");check(f.events==std::vector<std::string>{"allocate","fill","copy"},"actual growth allocation/fill/copy order");}
    {Fixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.run(74);const U p=f.word(Fixture::G+0x25Cu);
        check(p==0x800020u&&f.word(p-4u)==0x800000u,"real aligned growth header");check(f.word(Fixture::G+0x260u)==p+74u*56u&&f.word(Fixture::G+0x264u)==p+74u*56u,"real aligned extent");}
    {Fixture f;f.simple();f.regions.erase(Fixture::B);f.region(Fixture::B-0x1000u,0x11000u,0xA5);f.put(Fixture::G+0x25Cu,Fixture::B+56u);f.put(Fixture::G+0x260u,Fixture::B);f.put(Fixture::G+0x224u,0x7C31u);f.run(1);
        check(f.events.empty(),"signed negative count and unsigned borrow skip fill/growth");check((f.word(Fixture::B)&0xFFFF0000u)==0xA5A50000u,"raw borrow branch retains record padding");check(f.word(Fixture::G+0x260u)==Fixture::B+112u,"wrapped shrink end uses requested count");}
    {Fixture f;f.simple();f.put(Fixture::G+0x260u,Fixture::B+112u);const U seed=f.word(Fixture::S+0x10u);f.run(1);check(f.word(Fixture::G+0x260u)==Fixture::B+112u&&f.events.empty(),"signed not-needed count returns before resize");check(f.word(Fixture::S+0x10u)==seed,"early return retains untouched local");}
    {Fixture f;f.simple();f.put(0x4223DC24u,1);f.run(20);check(f.word(Fixture::G+0x260u)==Fixture::B+5u*56u,"wrapped cap multiplication uses signed five-times global");}
    {Fixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.put(0x4223DC24u,0x10000000u);const U seed=f.word(Fixture::S-0x18u);unsupported([&]{f.run(0x4924925u);});
        check(f.events.empty()&&f.word(Fixture::S-0x18u)==seed,"native growth size guard precedes local total store");check(f.word(Fixture::G+0x25Cu)==0,"failure before allocation retains descriptor");}
}
void phases_nonfinite_and_aliases(){
    {Fixture f;f.simple();f.put(Fixture::G+0x224u,0x7C31u);f.put(Fixture::G+0x38u,1);f.put(Fixture::G+0x34u,0xFFFFFFFFu);f.run(2);
        check((f.word(Fixture::B)&0xFFFFu)==0x7C31u&&(f.word(Fixture::B+56u)&0xFFFFu)==0x0131u,"wrapped phase counter preserves then explicitly sets carried AH");check(f.word(Fixture::G+0x30u)==1,"signed phase rollover index");}
    {Fixture f;f.simple();f.put(Fixture::G+0x224u,0x31u);f.byte(Fixture::G+0x84u,1);f.put(Fixture::G,1);f.put(Fixture::G+0x38u,1);f.put(Fixture::G+0x7Cu,2);f.fp(Fixture::G+0x3Cu,170);f.fp(Fixture::G+0x40u,190);f.fp(Fixture::G+0x24Cu,5);
        unsigned calls{};f.on_fmod=[&](double x,double y){check(x==(++calls==1?195.0:175.0)&&y==360.0,"exact widened fmod arguments and repeated phase reads");};f.run(2);
        check(calls==2&&f.word(Fixture::G+0x88u)==bits(175),"native classify/fmod/normalization phase path");check(f.word(Fixture::B+40u)==0&&f.word(Fixture::B+56u+40u)==bits(-165),"each record stores prior phase before rollover");}
    {Fixture f;f.simple();f.put(Fixture::G+0x240u,0x7F801234u);f.put(Fixture::G+0x88u,0x7F801111u);f.put(Fixture::G+0x228u,0x7FA12345u);f.run(1);
        check(f.word(Fixture::B+0x1Cu)==0x7FC01234u,"ADDSS quiets timestamp signaling NaN");check(f.word(Fixture::B+40u)==0x7F801111u&&f.word(Fixture::B+4u)==0x7FA12345u,"pure copied NaN bits retained");}
    {Fixture f;f.simple();const U redirected=Fixture::B+0x1000u;f.on_fill=[&]{f.put(Fixture::G+0x25Cu,redirected);};f.run(1);
        check(f.word(Fixture::G+0x260u)==Fixture::B+56u,"in-place end publication retains captured old end");check((f.word(redirected)&0xFFFF0000u)==0xA5A50000u&&f.word(Fixture::B)==0,"record writes reread redirected begin after actual fill");}
    {Fixture f;f.simple();f.put(Fixture::G+0x38u,1);f.put(Fixture::G+0x2Cu,0);unsupported([&]{f.run(1);});check(f.word(Fixture::G+0x34u)==0&&f.word(Fixture::G+0x30u)==1,"divide failure retains counter stores");check(f.word(Fixture::G+0x260u)==Fixture::B+56u&&f.word(Fixture::B)==0,"divide failure retains extent/fill but no record");}
}
void actual_movement_boundaries(){
    {Fixture f;f.actor_result=0;f.run(1);check(f.word(Fixture::G+0x204u)==0&&f.angles==0&&f.traces==0,"actual null entity early return");check(f.word(Fixture::B+4u)==0&&f.word(Fixture::B+12u)==bits(10),"early movement still publishes actual retained origin");}
    {Fixture f;f.player=false;f.run(1);check(f.traces==0&&f.angles==0&&f.word(Fixture::G+0x204u)==0,"actual non-player early return");}
    for(U invalid:{0u,65u}){Fixture f;f.index_result=invalid;unsigned calls{};f.on_index=[&]{++calls;};unsupported([&]{f.run(1);});check(calls==1,"invalid-index fixture reaches actual index primitive exactly once");check(f.word(Fixture::G+0x204u)==0&&f.word(Fixture::G+0x260u)==Fixture::B+56u,"actual actor-index failure prefix");}
    {Fixture f;f.missing_operand=0x4146B591u;unsupported([&]{f.run(1);});check(f.events==std::vector<std::string>{"fill","operand"},"runtime operand consumed only after native fill/page/PEB work");check(f.word(Fixture::B)==0,"missing operand retains completed zero-fill");}
    {Fixture f;f.put(Fixture::PEB+0xA8u,0);unsupported([&]{f.run(1);});check(f.events==std::vector<std::string>{"fill"},"source-bound fake-PEB guard precedes operand");}
    {Fixture f;f.on_trace=[&](U,U,U){throw fc::UnsupportedCandidateContextGeneratorPath("actual trace throw");};unsupported([&]{f.run(1);});check(f.traces==1&&f.angles>0,"actual trace throw follows real angles/ray preparation");check(f.word(Fixture::G+0x204u)==Fixture::ACTOR&&f.word(Fixture::B)==0,"trace throw retains movement prefix before record publication");}
    {Fixture f;f.on_trace=[&](U,U,U){f.put(0x42262700u,0x87654321u);};unsupported([&]{f.run(1);});check(f.traces==1,"fresh actual cookie comparator sees trace mutation");}
    {Fixture f;f.floor=true;f.fp(Fixture::G+0x104u,0);f.put(Fixture::G+0x174u,0);f.run(1);check((f.word(Fixture::G+0x174u)&1u)!=0&&f.surface_calls==1,"real downward collision sets ground and reaches actual surface primitive");check(f.word(Fixture::B+12u)==0&&f.word(Fixture::B+0x18u)==0,"analytic floor contact origin/vertical velocity");}
    {Fixture f;f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,1);f.byte(Fixture::G+0x139u,1);f.fp(Fixture::MODEL+0x134u,1);f.put(Fixture::MODEL+0x1D0u,2);f.run(1);
        check(f.handle_calls>0&&f.resource_calls>0,"real handle/resource wrappers reached by movement policy");}
    {Fixture f;f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,1);f.byte(Fixture::G+0x139u,1);f.put(0x424B03B4u,1);unsupported([&]{f.run(1);});
        check(f.handle_calls==1&&f.epochs_after_handle==1&&f.resource_calls==0,"cold resource failure reaches actual handle/epoch and stops before resource primitive");check(f.word(Fixture::G+0x260u)==Fixture::B+56u&&f.word(Fixture::B)==0,"cold resource failure retains fill/extent before record publication");}
}
void numeric_collision_and_commands(){
    for(float v:{-20.0f,20.0f})for(float friction:{1.0f,4.0f})for(float dt:{0.015625f,0.1f}){
        Fixture f;f.fp(Fixture::G+0x120u,v);f.fp(Fixture::G+0x160u,friction);f.fp(Fixture::TIME+0x20u,dt);f.run(1);
        const float speed=std::fabs(v),drop=mul(mul(speed,friction),dt);const float ratio=(speed-drop)/speed;const float expected=mul(v,ratio);
        check(f.word(Fixture::B+0x10u)==bits(expected),"independent one-axis ground-friction oracle");check(f.word(Fixture::B+4u)==bits(mul(expected,dt)),"friction result feeds actual sweep endpoint");
    }
    {Fixture f;f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,2);f.run(1);const float v=add(10,mul(mul(250,2),0.015625f));check(f.word(Fixture::B+0x10u)==bits(v),"native250 wish-speed floor in acceleration");}
    {Fixture f;f.put(Fixture::G+0xC8u,4);f.run(1);const float speed=mul(0.015625f,3);const float progress=mul(mul(number(0x3F4CCCCDu),speed),0.015625f);
        const float shape=mul(mul(mul(progress,progress),18),add(add(progress,progress),-3));const float height=add(shape,64);
        check(f.word(Fixture::G+0x190u)==bits(progress)&&f.word(Fixture::B+0x24u)==bits(height),"native duck progress and rounded cubic height grouping");}
    for(U axis:{0u,1u}){
        Fixture f;f.put(Fixture::G+0x174u,0);f.fp(Fixture::G+0x120u,axis==0?10.0f:0.0f);f.fp(Fixture::G+0x124u,axis==1?10.0f:0.0f);if(axis==0)f.wall_x=1.08f;else f.wall_y=1.08f;f.run(1);
        check(std::fabs(number(f.word(Fixture::B+4u+axis*4u))-0.08f)<0.000001f,"analytic swept hull hits wall plane");check(f.word(Fixture::B+0x10u+axis*4u)==0,"native collision plane clips inward velocity");check(f.traces>=2,"collision resolution uses repeated actual traces");
    }
    {Fixture f;f.put(Fixture::G+0x174u,0);f.fp(Fixture::G+0x120u,0x1p-130f);f.run(1);check(f.word(Fixture::B+0x10u)==bits(0x1p-130f),"zero squared-speed air branch retains subnormal velocity");check(f.word(Fixture::B+4u)==0,"zero rounded speed bypasses movement sweep without flushing stored velocity");}
}
void actual_aliases_and_failure_prefixes(){
    {Fixture f;f.simple();f.put(Fixture::G+0x25Cu,0);f.put(Fixture::G+0x260u,0);f.put(Fixture::G+0x264u,0);f.on_allocate=[&]{throw fc::UnsupportedCandidateContextGeneratorPath("actual allocation throw");};unsupported([&]{f.run(3);});check(f.word(Fixture::G+0x25Cu)==0&&f.events==std::vector<std::string>{"allocate"},"actual allocation failure has no fabricated publication/cleanup");}
    {Fixture f;f.simple();f.on_fill=[&]{throw fc::UnsupportedCandidateContextGeneratorPath("actual fill throw");};unsupported([&]{f.run(1);});check(f.word(Fixture::G+0x260u)==Fixture::B&&f.word(Fixture::B)==0xA5A5A5A5u,"fill throw precedes end publication and first record");}
    {Fixture f;f.simple();f.put(Fixture::G+0x264u,Fixture::B+56u);f.region(0x900000u,112u,0xCC);f.on_allocate=[&]{f.put(Fixture::S,2);};f.on_copy=[&]{f.put(Fixture::G+0x25Cu,0x900000u);f.put(Fixture::G+0x260u,0x900038u);f.put(Fixture::G+0x264u,0x900070u);f.put(Fixture::S,1);};f.on_dispose=[&]{f.put(Fixture::S-0x18u,224u);};f.run(3);
        const U p=f.word(Fixture::G+0x25Cu);check(p==0x800000u&&f.word(Fixture::G+0x260u)==p+112u&&f.word(Fixture::G+0x264u)==p+224u,"growth fresh request then held count and fresh byte-total publication");check(!f.regions.contains(0x900000u)&&f.regions.contains(Fixture::B),"growth free consumes fresh redirected descriptor");check((f.word(p+112u)&0xFFFF0000u)==0xDDDD0000u,"retained outer loop can populate third record beyond mutated end without extra zero fill");}
    {Fixture f;f.simple();f.put(Fixture::G+0x264u,Fixture::B+56u);f.on_copy=[&]{throw fc::UnsupportedCandidateContextGeneratorPath("actual copy throw");};unsupported([&]{f.run(3);});check(f.word(Fixture::G+0x25Cu)==Fixture::B&&f.regions.contains(0x800000u),"copy throw retains old descriptor and actual allocation prefix");check(f.word(0x800000u)==0,"copy throw occurs after native new-tail fill");}
    {Fixture f;f.simple();f.put(Fixture::G+0x264u,Fixture::B+56u);f.on_dispose=[&]{throw fc::UnsupportedCandidateContextGeneratorPath("actual free throw");};unsupported([&]{f.run(3);});check(f.word(Fixture::G+0x25Cu)==Fixture::B&&f.regions.contains(Fixture::B)&&f.regions.contains(0x800000u),"free throw retains pre-publication allocations with no guessed cleanup");}
    {Fixture f;f.simple();f.put(Fixture::G,1);f.put(Fixture::G+0x38u,1);f.byte(Fixture::G+0x84u,1);unsigned calls{};f.on_fmod=[&](double,double){if(++calls==1)f.fp(Fixture::S+0x30u,100);};f.run(2);check(f.word(Fixture::B+0x1Cu)==bits(100)&&f.word(Fixture::B+56u+0x1Cu)==bits(100.015625f),"actual fmod mutation reaches fresh saved time-vector reload before current copy publication");}
    for(U special:{0x7FC01234u,0x7F800000u}){Fixture f;f.simple();f.put(Fixture::G,1);f.put(Fixture::G+0x38u,1);f.byte(Fixture::G+0x84u,1);f.put(Fixture::G+0x3Cu,special);f.on_fmod=[&](double x,double y){check(x==0&&y==360,"actual classifier neutralizes NaN/infinity only at reached phase call");};f.run(1);check(f.word(Fixture::G+0x88u)==0,"classified nonfinite fmod argument yields supplied zero result");}
    {Fixture f;const U ms=Fixture::S-0x194u;f.expected_entity_table=ms-0x10u;f.expected_entity_target=1;f.put(Fixture::ENTITY,f.expected_entity_table);f.put(f.expected_entity_table+0xCu,0x7777u);f.on_entity=[&]{check(f.word(f.expected_entity_table+0xCu)==1,"preceding PUSH aliases implicit CALL target cell");};f.run(1);}
    {Fixture f;const U rs=Fixture::S-0x194u-0x30u;f.expected_resource_table=rs-0xCu;f.expected_resource_target=0x3333u;f.put(Fixture::RESOURCE,f.expected_resource_table);f.on_handle=[&]{f.put(f.expected_resource_table+8u,0x3333u);};f.fp(Fixture::G+0xBCu,100);f.fp(Fixture::G+0x164u,1);f.byte(Fixture::G+0x139u,1);f.fp(Fixture::MODEL+0x134u,1);f.on_resource=[&]{check(f.word(f.expected_resource_table+8u)==0,"resource PUSH overwrites target cell after explicit MOV capture");};f.run(1);check(f.resource_calls==1,"actual explicit register target case reached");}
    {Fixture f;unsigned observed{};f.on_trace=[&](U ray,U,U){++observed;for(U n=0;n<4;++n)check(f.word(ray+0xCu+n*16u)==f.ray_padding_seed[n],"real reused ray retains each live padding DWORD");check((f.word(ray+0x44u)&0xFFFF0000u)==f.ray_padding_seed[4],"ray flag writes retain final two padding bytes");};f.run(1);check(observed==f.traces&&observed>0,"padding checked within actual primitive invocation");}
}
}
int main(){try{_mm_setcsr(0x1F80u);classification();copied_history();real_empty_world();growth_and_wrapped_counts();phases_nonfinite_and_aliases();actual_movement_boundaries();numeric_collision_and_commands();actual_aliases_and_failure_prefixes();std::cout<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"check "<<checks<<": "<<e.what()<<'\n';return 1;}}
