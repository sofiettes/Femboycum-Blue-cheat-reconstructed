// Reuse authored primitive data; the standalone update suite is not run here.
#pragma push_macro("main")
#undef main
#define main unused_update_native_suite
#include "target_feedback_update_source_native_tests.cpp"
#pragma pop_macro("main")
#include "fc/candidate_feedback_cache_native.hpp"
#include "fc/target_feedback_reader_native.hpp"
#include "fc/target_feedback_collection_native.hpp"
namespace update_join_fixture {
using namespace update_native_fixture;
struct Data final:fc::CandidateEntryStateNativeData {
 U tls_array_word_for_fs2c_load(U)override{return 0x44000;}
};
struct Bindings final:fc::WrapperInstructionOperands {
 std::vector<U> sites;
 U instruction_operand_word(U site)override{sites.push_back(site);check(site==0x413FEA3C||site==0x41313165,"connected reader/entity actual operand only");return site==0x413FEA3C?0x410000:0x420000;}
};
struct Algorithms final:fc::CandidateFeedbackQueryNativeEffects,fc::CandidateEntityHandleNativeEffects,
 fc::TargetFeedbackReaderNativeEffects,fc::TargetFeedbackCompactNativeEffects,fc::CandidateFeedbackCachedReaderNativeEffects,
 fc::TargetFeedbackCollectionNativeEffects,fc::CandidatePointerInsertNativeEffects,fc::CandidateResourceCrtNativeEffects,
 fc::PointScalarArmorNativeEffects,fc::TargetFeedbackSelectionNativeEffects,fc::CandidateAngleVectorsNativeEffects,
 fc::CandidateAngleNormalizationNativeEffects,fc::CandidateAngleDifferenceNativeEffects,fc::TargetFeedbackUpdateNativeEffects {
 Case& c;U queries{},entities{};explicit Algorithms(Case& value):c(value){}
 [[noreturn]]static void unused(){throw Failure("connected update route reached an unused completed-child callback");}
 void phase(const Entry& entry,const View& before,U eax,U cleanup){const auto call=entry.native().call;c.calls.push_back(call.instruction);
  check(word(entry.stack_bytes(call.entry_esp,4))==call.return_eip,"connected primitive receives actual physical CALL word");
  Phase out;for(U n=0;n<8;++n)out.gp[n]=entry.reg(R(n)).read();out.gp[U(R::Esp)]=call.entry_esp+4+cleanup;out.gp[U(R::Eax)]=eax;out.fs=0xABCD1234;
  FpPhase numeric=c.fpin.initial;for(auto key:keys())if(index(key)<20)numeric.fields[index(key)]=before.read_field(key,0,width(key));out.stack=c.m.cells;c.input.phases.emplace(call.phase.ordinal,std::move(out));c.fpin.phases.emplace(call.phase.ordinal,std::move(numeric));
 }
 void virtual20_from_target(const Entry& e,const View& v,U table,U target)override{++queries;check(e.native().call.instruction==0x413FEA7C&&table==0x411000&&target==0x412000&&c.arg(e,0)==3,"reader owns actual engine query and target formal");phase(e,v,0,8);}
 void virtual10_from_target(const Entry& e,const View& v,U table,U target)override{++entities;check(e.native().call.instruction==0x41313198&&table==0x421000&&target==0x422000&&c.arg(e,0)==0x12345678,"real entity leaf supplies its actual raw-handle virtual call");phase(e,v,Case::resource,4);}
 void history_413f3ac0(const Entry&,const View&)override{unused();}
 void bounds_412f6f30(const Entry&,const View&)override{unused();}
 void resource_41b68fe0(const Entry&,const View&)override{unused();}
 void scalar_4136df20(const Entry&,const View&)override{unused();}
 void trace_virtual14_from_target(const Entry& e,const View& v,U table,U target)override{c.effects.trace_virtual14_from_target(e,v,table,target);}
 void atan2_4202f7d0(const Entry& e,const View& v)override{c.effects.atan2_4202f7d0(e,v);}
 void fmod_42031040(const Entry& e,const View& v)override{c.effects.fmod_42031040(e,v);}
 void virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void selection_41348a60(const Entry&,const View&)override{unused();}
 void predicate_413353e0(const Entry&,const View&)override{unused();}
 void update_413fd8f0(const Entry&,const View&)override{unused();}
 void grow_insert_412f0f50(const Entry&,const View&)override{unused();}
 void append_41335240(const Entry&,const View&)override{unused();}
 void destroy_412a25c0(const Entry&,const View&)override{unused();}
 void runtime_fmod_42031040(const Entry&,const View&)override{unused();}
 void runtime_atan2_4202f7d0(const Entry&,const View&)override{unused();}
 void collect_414c3840(const Entry&,const View&)override{unused();}
 void release_41da7be5(const Entry&,const View&)override{unused();}
 void terminal_42028cef(const Entry&,const View&)override{unused();}
 void reader_413fe970(const Entry&,const View&)override{unused();}
 void grow_412f0f50(const Entry&,const View&)override{unused();}
 void allocate_41da7b7c(const Entry&,const View&)override{unused();}
 void copy_4200c9a0(const Entry&,const View&)override{unused();}
 void length_failure_412a24c0(const Entry&,const View&)override{unused();}
 void invalid_header_42028cef(const Entry&,const View&)override{unused();}
 void thread_header_41da7c6a(const Entry&,const View&)override{unused();}
 void thread_footer_41da7ce4(const Entry&,const View&)override{unused();}
 void register_atexit_41da7e9b(const Entry&,const View&)override{unused();}
 void diagnostic_formatter_41bc0660(const Entry&,const View&)override{unused();}
 void actor_virtual24_from_target(const Entry&,const View&,U,U)override{unused();}
 void actor_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void initial_virtual28_from_target(const Entry&,const View&,U,U)override{unused();}
 void engine_virtual48_from_target(const Entry&,const View&,U,U)override{unused();}
 void sin_420338d0(const Entry&,const View&)override{unused();}
 void cos_42030390(const Entry&,const View&)override{unused();}
};
template<class Read>void connected_update_using(Read read,U top=0x6000){
 Case c(false,true,top,0x414AB6CA);Data data;Bindings operands;Algorithms algorithms(c);
 constexpr U profile=0x220000,owner=0x230000,context=0x250000,reason=0x240000,time=0x260000,slot=owner+3*68;
 for(U n=0;n<0x1000;++n)c.m.byte(profile+n,0);for(U n=0;n<0x1200;++n)c.m.byte(owner+n,0);for(U n=0;n<0x1100;++n)c.m.byte(context+n,0);
 c.cpu.define_register(R::Ecx,Case::entry);c.m.put(c.q,Case::object);c.m.put(c.q+4,3);c.m.put(c.q+8,Case::reference);
 c.m.put(0x424F639C,profile);c.m.put(0x424B1C98,owner);c.m.put(0x424F4B18,1000);c.m.put(Case::entry+0x4C,999);c.m.byte(Case::entry+0xB0,0x20);
 c.m.byte(profile+0x5EC,1);c.m.put(owner+0x1144,0);c.m.put(0x424F45B0+3*4,context);
 c.m.put(context+0xF64,bits(100));c.m.put(time,bits(100));c.m.put(0x4223CA04,time);c.m.put(0x4223DC24,10);
 c.m.put(0x424FD7A8,0);c.m.put(0x424B0020,0x1000);c.m.put(Case::actor+0x1000,0x12345678);
 c.m.put(Case::entry+0x84,100);c.m.put(0x424F4B7C,100);c.m.put(0x42518540,3);c.m.put(0x4400C,0x45000);c.m.put(0x45008,0);
 c.m.put(0x410000,0x411000);c.m.put(0x411020,0x412000);c.m.put(0x420000,0x421000);c.m.put(0x421010,0x422000);
 c.m.put(slot+0x20,0x270000);c.m.put(slot+0x2C,0);c.m.put(slot+0x30,0);c.m.put(Case::entry+0x80,0);
 c.m.put(0x424FD7AC,0);c.m.put(0x424F4B24,0x2000);c.m.put(Case::actor+0x2000,0);c.m.put(Case::actor+0x2004,0);
 c.m.put(0x424B1C50,0);c.m.put(0x424FDDA0,0);c.m.put(0x425006E8,0x300);c.m.put(0x42508430,0);c.m.put(0x4205AC84,bits(5));
 c.m.put(reason,0xA5A5A5A5);c.backend.observer={};
 fc::CandidatePointerInsertNativeComponents growth{algorithms};
 fc::TargetFeedbackCollectionNativeComponents collection{data,algorithms,algorithms,algorithms,c.backend,{}};
 fc::TargetFeedbackCompactNativeComponents compact{collection,algorithms,growth};
 fc::TargetFeedbackReaderNativeComponents reader_common{c.common,data,algorithms,algorithms,algorithms,algorithms,algorithms,algorithms,operands,c.backend};
 fc::TargetFeedbackReaderBaselineNativeComponents reader_source{reader_common,compact};
 fc::CandidateAngleVectorsNativeComponents angles{algorithms,c.backend,{}};fc::CandidateAngleNormalizationNativeComponents normalization{algorithms,c.backend,{}};
 fc::CandidateAngleDifferenceNativeComponents difference{algorithms,c.backend,{}};
 fc::TargetFeedbackSelectionNativeComponents selection{c.common,data,algorithms,algorithms,algorithms,c.effects,angles,normalization,difference,c.transform,operands,c.backend};
 update_source_native_fixture::SourceCase source(c);
 fc::TargetFeedbackReaderPolicyNativeComponents reader{reader_source,selection,source.components,{},c.origins};
 fc::CandidateFeedbackCacheNativeComponents common{data,algorithms,algorithms,algorithms,algorithms};fc::CandidateFeedbackCachePolicyNativeComponents cache{common,compact,reader,{}};
 if(!read(c,source,cache))return;
 c.normal();
 check(c.cpu.reg(R::Esp).read()==c.q+12&&c.cpu.reg(R::Eax).read()==2,"cache->Reader->Update->emptyCollector returns raw2 through owned physical returns");
 check(c.m.peek(Case::entry+0x48)==2&&c.m.peek(Case::entry+0x8C)==2&&c.m.peek(Case::entry+0x4C)==1000&&c.m.peek(Case::entry+0x58)==5,"actual update decision, reason5 and current cache stamp are published");
 check(c.cpu.exception_chain_head()==0x12349876,"outer reader restores physical FS0 after both actual child sources");
 check(algorithms.queries==1&&algorithms.entities==1&&c.scalar_count==0&&c.bounds_count==0,"query/entity primitives and real child source replace whole calculation callbacks");
 check(operands.sites==std::vector<U>{0x413FEA3C,0x41313165},"actual reader/entity source requests both runtime operands separately");
 check(std::count(c.calls.begin(),c.calls.end(),0x41B690E9u)==1&&source.bounds_parents.size()>=2&&source.gate_count==1&&source.primary_count==1,"required Reader route executes real resource, Bounds and Scalar children");
 check(c.banks.empty()&&source.bindings.sites==std::vector<U>({0x412F701E,0x412F701E,0x413700B2}),"actual bounds and primary sources request their separate reached interfaces");
 check(std::count(c.calls.begin(),c.calls.end(),0x414C3920u)==1,"recovered collector atan2 CALL executes after update source");
 check(std::count_if(c.calls.begin(),c.calls.end(),[](U site){return site>=0x414C3840&&site<0x414C4460;})==4,"real empty collector owns one atan2 and three fmod calls");
}
void connected_update(){connected_update_using([](Case& c,update_source_native_fixture::SourceCase&,fc::CandidateFeedbackCachePolicyNativeComponents& cache){fc::read_target_feedback_cached_with_abi_baseline_ordinary(c.parent,c.cpu,c.fp,c.flags,cache);return true;});}
}
int main(){try{update_join_fixture::connected_update();std::cout<<"feedback update source join: "<<update_native_fixture::checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"update source join: "<<e.what()<<'\n';return 1;}}
