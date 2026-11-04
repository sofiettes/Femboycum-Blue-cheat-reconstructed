#include "point_scalar_armor_native_fixture.hpp"
#include "point_scalar_armor_native_literals.hpp"
using namespace armor_fixture;
namespace {
constexpr std::array<U,8> lookup_sites{0x4136D5A2,0x4136D63C,0x4136D6DB,0x4136D78E,0x4136D4E4,0x4136D304,0x4136D425,0x4136D82A};
constexpr std::array<U,8> guard_sites{0x4136D5B3,0x4136D64D,0x4136D6EC,0x4136D79F,0x4136D4F5,0x4136D315,0x4136D438,0x4136D83D};
constexpr std::array<U,8> cache_indices{0,1,2,3,2,3,4,4};
constexpr std::array<U,8> publication_sites{0x4136D5C6,0x4136D66B,0x4136D709,0x4136D7BA,0x4136D517,0x4136D7BA,0x4136D850,0x4136D850};
constexpr std::array<std::array<U,3>,8> clear_sites{{
 {0x4136D93C,0x4136D946,0x4136D950},{0x4136D993,0x4136D99D,0x4136D9A7},
 {0x4136D9EA,0x4136D9F4,0x4136D9FE},{0x4136DA41,0x4136DA4B,0x4136DA55},
 {0x4136D8E5,0x4136D8EF,0x4136D8F9},{0x4136D884,0x4136D88E,0x4136D898},
 {0x4136DB03,0x4136DB0D,0x4136DB17},{0x4136DAA2,0x4136DAAC,0x4136DAB6}}};
std::array<std::size_t,2> sentinel_completed{},sentinel_faults{};
std::vector<Config> coverage_configs(){std::vector<Config> out;for(U s=0;s<8;++s){out.push_back(state_config(s,true));out.push_back(state_config(s,false));}Config c;c.network=true;c.cache_zero=true;c.kind=6;out.push_back(c);c.resource_cold=true;out.push_back(c);c={};c.cold_mask=31;c.shared_cold=true;c.network=true;c.kind=6;out.push_back(c);return out;}
bool called(const Case& f,U site){return std::any_of(f.calls.begin(),f.calls.end(),[&](const auto& c){return c.site==site;});}
void ordinary_values(bool trace){
 for(bool net:{false,true})for(bool res:{false,true})for(U kind:std::array<U,11>{0,1,2,3,4,5,6,7,8,9,0xFFFFFFFFu})for(U helmet:{0u,0x80u})for(U heavy:{0u,1u}){
  Config c;c.network=net;c.resource=res;c.kind=kind;c.helmet=helmet;c.heavy=heavy;Case f(trace,c);f.run();f.normal();
  const bool yes=(kind<=8&&((0x13Du>>kind)&1u))||(kind==1&&helmet)||heavy;
  const bool direct=(kind<=8&&((0x13Du>>kind)&1u))||(kind==1&&helmet);
  const U address=(net&&res?Case::resource:Case::actor)+0x200;
  const U expected=direct?((address&0xFFFFFF00u)|1u):(0x300u|(yes?1u:0u));
  check(f.cpu.reg(R::Eax).read()==expected,"literal full EAX retains high bytes through MOVAL/SETNE");
  check(f.fpin.reads.empty(),"warm/noformatter never materializes numeric/FP inputs");
  check(f.operands.calls.empty(),"warm source resource does not consume runtime immediate");
  if(kind<=8&&((0x13Du>>kind)&1u)){check(f.flags.read(0x41)==(1u|(kind==8?0x40u:0u)),"BT defines CF and preserves comparison ZF");for(U bit:{0x800u,0x80u,0x10u,4u})rejected([&]{(void)f.flags.read(bit);},"BT arithmetic flags are undefined");}
 }
 for(U armor:{0u,0xFFFFFFFFu,0x80000000u}){Config c;c.network=true;c.armor=armor;Case f(trace,c);f.run();f.normal();check(f.cpu.reg(R::Eax).read()==0,"signed nonpositive armor executes full XOR EAX");}
 for(U i=0;i<16;++i){Config c;c.q+=i;Case f(trace,c);f.run();f.normal();check((f.frame&15)==0&&peek(f.m,f.frame+0xA8)==f.bp&&peek(f.m,f.frame+0xAC)==f.frame,"all entry residues retain exact source alignment/frame words");check(peek(f.m,f.frame+0xB4)==0x41370100&&peek(f.m,f.frame+0xB0)==0x12349876,"physical SEH cells are actual stored words");}
}
void cold_and_children(bool trace){
 for(U state=0;state<8;++state)for(bool shared:{false,true}){
  Config c=state_config(state,shared);Case f(trace,c);f.run();f.normal();const U index=cache_indices[state];
  check(peek(f.m,Case::caches[index])==(shared?0u:Case::offsets[index]),"actual default property source publishes literal offset/emptytable zero");
  if(trace)check(std::find(f.rows.begin(),f.rows.end(),lookup_sites[state])!=f.rows.end(),"each of eight real property CALL rows reached");
  check(std::none_of(f.calls.begin(),f.calls.end(),[](const auto& x){return x.site==0x41B89800;}),"no lookup result sidecar exists");
  if(shared){check(peek(f.m,Case::object)==0&&peek(f.m,Case::object+4)==0&&peek(f.m,Case::object+8)==0,"fullycold shared table stays genuinely cleared");check(std::any_of(f.calls.begin(),f.calls.end(),[](const auto& x){return x.arg==0x412E8B30;}),"actual atexit registration reached without callback execution");}
 }
 for(U state=0;state<8;++state){Config c=state_config(state,false);c.metadata_mode=1;c.lookup_offset=0x120;Case f(trace,c);
  const bool local=state>=2;const U key=state==1?1u:state==3||state==5?2u:state==6||state==7?3u:0u;
  const U forbidden=0x91000+(local?0x100u:0u)+key*0x2C+4;
  f.m.missing_read=std::pair{forbidden,1u};f.run();f.normal();check(f.m.read_count[forbidden]==0,"real nested direct-match output0 never reads unavailable record+4");check(peek(f.m,Case::caches[cache_indices[state]])==0x120,"nested direct match actual parent/child offset addition");
 }
 for(U state=0;state<8;++state){Config c=state_config(state,false);c.metadata_mode=2;c.lookup_offset=0x120;Case f(trace,c);f.run();f.normal();check(peek(f.m,Case::caches[cache_indices[state]])==0x120,"actual recursive property source closes its own frames and RET12");}
 for(bool skip:{false,true}){Config c;c.network=true;c.resource_cold=true;c.kind=8;c.skip_headers=skip;Case f(trace,c);f.run();f.normal();check(f.operands.calls==(skip?std::vector<U>{}:std::vector<U>{0x41B6C6B6}),"full resource cold/skip runtime operand demand stays inside sourcechild");check(called(f,0x41B6C6A4)&&called(f,0x41B6C6EA)==!skip,"resource source invokes only actual CRT sites");}
 {Config c;c.network=true;c.network_word=0xAABBCC80;Case f(trace,c);f.run();f.normal();check(peek(f.m,f.frame-8)==c.network_word,"actual default source resource PUSH stores the genuine whole virtual-return DWORD");check(std::count_if(f.inputs.gp_reads.begin(),f.inputs.gp_reads.end(),[](auto r){return r.reg==R::Eax;})>=1,"masked TESTAL acquires actual whole phase units without inventing an AL-only provider");}
}
void exact_guards(bool trace){
 for(U state=0;state<8;++state)for(U value:std::array<U,6>{0,0x12000,0xFFFFFF00u,0xFFFFFFFFu,0x12001,0xFFFFFEFFu}){
  Config c=state_config(state,false);c.lookup_offset=value;Case f(trace,c);
  if(value==0x12001||value==0xFFFFFEFFu){rejected([&]{f.run();},"exact rejected offset interval fails at source JA");check(f.cpu.reg(R::Eax).read()==value,"rejected guard retains actual returned property source EAX");if(trace)check(f.rows.back()==guard_sites[state],"guard failure retains completed exact source prefix");}
  else{f.run();f.normal();check(peek(f.m,Case::caches[cache_indices[state]])==value,"zero/small/highnegative accepted offsets not warmed or narrowed");}
 }
}
void vectors_and_phases(bool trace){
 Config c;c.network=true;c.cache_zero=true;c.kind=6;Case f(trace,c);std::size_t vector_index=0;
 if(trace)f.observer=[&](U site,auto&,auto& fp,auto&){
  const std::array<U,10> stores{0x4136CD5C,0x4136CE3F,0x4136CE4B,0x4136CEC7,0x4136CF43,0x4136D044,0x4136D127,0x4136D133,0x4136D1AF,0x4136D22B};
  if(std::find(stores.begin(),stores.end(),site)!=stores.end()){const auto x=fp.read_field({Field::XmmRegister,0},0,16);check(std::equal(x.bytes.begin(),x.bytes.begin()+16,armor_literals::vectors.at(vector_index).begin()),"independent literal16-byte intermediate vector oracle");++vector_index;}};
 f.run();f.normal();check(f.formatter_sites==std::vector<U>{0x4136CF5A,0x4136D242},"both actual diagnostic formatter boundaries retain physical arguments");
 check(f.fpin.reads.empty(),"all source triples overwrite XMM0 before use and formatter sees owned source bytes");
 check(f.formatter_xmm.size()==2&&f.formatter_xmm[0]==armor_literals::vectors[4]&&f.formatter_xmm[1]==armor_literals::vectors[9],"both actual formatter entry XMM0 values match literal golden");if(trace)check(vector_index==10,"all ten vector store oracles observed");
 const std::array<U,5> offsets{0x90,0x60,0x70,0x30,0x50};for(U i=0;i<5;++i)check(std::equal(armor_literals::vectors[i+5].begin(),armor_literals::vectors[i+5].end(),f.m.bind_bytes(f.frame+offsets[i],16).begin()),"literal final physical diagnostic buffers");
 {Config p;p.network=true;p.observe_fp=true;Case test(trace,p);const std::array<std::uint8_t,16> init{1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};test.fp.write_field({Field::XmmRegister,0},0,init);test.run();test.normal();check(!test.fpin.reads.empty()&&std::all_of(test.fpin.reads.begin(),test.fpin.reads.end(),[](auto r){return r.key==Key{Field::XmmRegister,0}&&r.count==4;}),"named algorithms alone request exact phase-bound FP fields");}
 {Config p;p.network=true;p.cache_zero=true;Case test(trace,p);test.on_return=[](Case& x,const Entry& e,Phase& phase){if(e.native().call.instruction==0x4136CC75){x.current_frame=x.frame+1;phase.gp[static_cast<U>(R::Esi)]=x.current_frame;}};rejected([&]{test.run();},"current unaligned ESI fails at first reached MOVAPS");check(test.fpin.reads.empty()&&std::none_of(test.m.reads.begin(),test.m.reads.end(),[](const auto& r){return r.width==16;}),"alignment precedes packed memory and FP provider acquisition");if(trace)check(test.rows.back()==0x4136CD52,"unaligned failure occurs after actual scalar initialization prefix");}
}
void targets_frames_and_AL(bool trace){
 for(U alias:{24u,28u}){Config c;c.network=true;c.target_alias=alias;Case f(trace,c);f.run();f.normal();const auto it=std::find_if(f.calls.begin(),f.calls.end(),[&](const auto& x){return x.site==(alias==24?0x4136CC75u:0x4136CF78u);});check(it!=f.calls.end(),"target alias site reached");check(it->entry==f.frame-4&&it->target==(alias==24?0x71000u:0x4136CC85u),"target captured before aliased CALL store from literal current physical word");const auto encoded=bytes(it->return_eip);check(std::any_of(f.storage.writes.begin(),f.storage.writes.end(),[&](const auto& w){return w.address==it->entry&&w.value==std::vector<std::uint8_t>(encoded.begin(),encoded.end());}),"actual CALL write retained in physical byte history");}
 for(U value:{0u,1u}){Config c;c.kind=6;c.heavy=value;Case f(trace,c);f.m.put(Case::caches[4],0xFFFFFF00);f.m.byte(Case::actor-0x100,value);f.run();f.normal();check(f.cpu.reg(R::Eax).read()==(0xFFFFFF00u|value),"actual SETNEAL preserves nonzero high bytes for both false and true returns");}
 for(U word:{0xAABBCC01u,0x11223380u,0x99887700u}){Config c;c.network=true;c.network_word=word;Case f(trace,c);f.run();f.normal();check((word&0xFFu)?std::any_of(f.data.calls.begin(),f.data.calls.end(),[](U s){return s==0x41B6C67C;}):std::none_of(f.data.calls.begin(),f.data.calls.end(),[](U s){return s==0x41B6C67C;}),"TESTAL obeys low byte of genuine whole actual phase DWORD");}
 {Case f(trace);const U new_frame=f.frame+0x500,new_bp=0x5000;f.on_return=[&](Case& x,const Entry& e,Phase& p){if(e.native().call.instruction!=0x4136CC75)return;auto put=[&](U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);};put(new_frame+0xB0,0xABCDEF12);put(new_bp-12,0x101);put(new_bp-8,0x202);put(new_bp-4,0x303);put(new_bp,0x404);put(new_bp+4,x.parent.return_eip);put(new_bp+8,Case::actor);put(new_bp+12,1);p.gp[static_cast<U>(R::Esp)]=x.frame+0x300;p.gp[static_cast<U>(R::Esi)]=new_frame;p.gp[static_cast<U>(R::Ebp)]=new_bp;x.current_frame=new_frame;x.current_bp=new_bp;};f.run();check(f.cpu.reg(R::Esp).read()==new_bp+8&&f.cpu.reg(R::Esi).read()==0x101&&f.cpu.reg(R::Edi).read()==0x202&&f.cpu.reg(R::Ebx).read()==0x303&&f.cpu.reg(R::Ebp).read()==0x404,"actual returned frames and physical save cells own epilogue");check(f.cpu.exception_chain_head()==0xABCDEF12,"FS0 restored through current ESI memory");}
 {Config c;c.missing_fs0=true;Case f(trace,c);rejected([&]{f.run();},"missing actual entryFS0 fails only at reached source load");check(f.calls.empty()&&peek(f.m,f.frame+0xB4)==0x41370100&&f.inputs.fs_reads==std::vector<W>{0},"FS0 failure preserves earlier actual prologue words");}
}
void TLS_and_failures(bool trace){
 for(U state=0;state<8;++state)for(U epoch:{0x80000000u,0xFFFFFFFFu,0u,0x7FFFFFFFu})for(U guard:{0x80000000u,0xFFFFFFFFu,0u,1u,0x7FFFFFFFu}){
  Config c=state_config(state,true);Case f(trace,c);f.m.put(0x41008,epoch);for(U cell:Case::guards)f.m.put(cell,0x80000000);f.m.put(0x42515CE0,0x80000000);const U cell=Case::guards[cache_indices[state]];f.m.put(cell,guard);f.m.put(Case::shared_guard,guard);f.run();f.normal();
  const bool expected=std::bit_cast<std::int32_t>(guard)>std::bit_cast<std::int32_t>(epoch);
  const bool actual=std::any_of(f.calls.begin(),f.calls.end(),[&](const auto& x){return x.arg==cell;});
  if(actual!=expected)std::cerr<<"signed initializer pair state="<<state<<" epoch="<<epoch<<" guard="<<guard<<" actual="<<actual<<'\n';
  check(actual==expected,"each actual outer initializer compares signed captured guard/epoch pairs");
 }
 for(U state=0;state<8;++state){Config c=state_config(state,true);c.skip_headers=true;Case f(trace,c);f.run();f.normal();check(peek(f.m,Case::caches[cache_indices[state]])==Case::offsets[cache_indices[state]],"post-header guard !=FFFFFFFF skips initializer without artificial cache fill");check(std::none_of(f.calls.begin(),f.calls.end(),[](const auto& x){return x.arg==0x412E8B30;}),"skipped source initializer never registers callback");}
 for(U epoch:{0x80000000u,0x7FFFFFFFu}){Config c;c.network=false;c.cold_mask=31;Case f(trace,c);f.m.put(0x41008,epoch);f.run();f.normal();const bool headers=std::any_of(f.calls.begin(),f.calls.end(),[](const auto& x){return x.arg!=0;});check(headers==(epoch==0x80000000u),"signed epoch comparisons differ from unsigned narrowing");}
 {Config c;c.network=true;Case f(trace,c);f.m.put(0x4400C,0x45000);f.m.put(0x45008,0x7FFFFFFF);f.data.overrides[0x4136CC8B]=0x44000;f.run();f.normal();check(std::any_of(f.m.reads.begin(),f.m.reads.end(),[](auto x){return x.address==0x4400C;}),"each FS2C occurrence uses its own pure data binding");}
 const auto configs=coverage_configs();std::map<U,Config> sites;
 for(const auto& cfg:configs){Case base(trace,cfg);base.run();base.normal();for(const auto& c:base.calls)sites.try_emplace(c.site,cfg);
  std::set<std::pair<W,R>> demands;for(const auto& r:base.inputs.gp_reads)demands.insert({r.phase,r.reg});
  for(const auto& [phase,reg]:demands){const auto it=std::find_if(base.calls.begin(),base.calls.end(),[&](const auto& c){return c.phase==phase;});check(it!=base.calls.end(),"every required actual phase word belongs to a named algorithm, never a closed-child completion");const U site=it->site;Case f(trace,cfg);f.on_return=[&](Case&,const Entry& e,Phase& p){if(e.native().call.instruction==site)p.gp[static_cast<U>(reg)].reset();};rejected([&]{f.run();},"missing each individually reached whole returned GP word rejects without preserved-register fallback");check(std::any_of(f.inputs.gp_reads.begin(),f.inputs.gp_reads.end(),[&](const auto& r){return r.phase==phase&&r.reg==reg;}),"missing GP fails at the genuine recorded phase and register");}
 }
 for(const auto& [site,cfg]:sites){Config bad=cfg;bad.throw_site=site;Case f(trace,bad);rejected([&]{f.run();},"actual named algorithm throw keeps failure boundary");check(peek(f.m,0x42500800)==0x13579BDF,"algorithm's completed checked mutation survives failure");f.poisoned();}
 for(const auto& [site,cfg]:sites){Case f(trace,cfg);const U new_bp=0x5500;f.on_return=[&](Case& x,const Entry& e,Phase& p){if(e.native().call.instruction!=site)return;auto put=[&](U a,U v){const auto b=bytes(v);e.native().storage.write_bytes(a,b);};put(new_bp-12,0x11221122);put(new_bp-8,0x33443344);put(new_bp-4,0x55665566);put(new_bp,0x77887788);put(new_bp+4,x.parent.return_eip);put(new_bp+8,Case::actor);put(new_bp+12,cfg.kind);p.gp[static_cast<U>(R::Ebp)]=new_bp;x.current_bp=new_bp;
   const U returned_sp=e.native().call.entry_esp+4+0x100;p.gp[static_cast<U>(R::Esp)]=returned_sp;
   if(site==0x41B6C6A4||site==0x41B6C6EA){put(returned_sp+4,cfg.network_word);put(returned_sp+8,0x4136CC85);}
  };f.run();check(f.cpu.reg(R::Esp).read()==new_bp+8&&f.cpu.reg(R::Esi).read()==0x11221122&&f.cpu.reg(R::Edi).read()==0x33443344&&f.cpu.reg(R::Ebx).read()==0x55665566&&f.cpu.reg(R::Ebp).read()==0x77887788,"every actual opaque site consumes returned ESP and current EBP save/argument/RET cells");check(f.cpu.exception_chain_head()==cfg.entry_fs0,"current EBP redirects preserve actual ESI-bound FS0 restoration");}
 {Case f(trace);auto wrong=f.parent;++wrong.phase.ordinal;rejected([&]{fc::armor_predicate_4136cc20_with_abi_ordinary(wrong,f.cpu,f.fp,f.flags,f.data,f.effects,f.effects,f.operands);},"forged parent identity rejects before saves");check(f.storage.writes.empty(),"forged entry has no source prefix");}
 {Case f(trace);f.cpu.define_register(R::Esp,f.s+4);rejected([&]{f.run();},"wrong actual entry ESP rejects");check(f.storage.writes.empty(),"badESP entry writes nothing");}
 {Case f(trace);FpInputs in;fc::CandidateNativeFpState foreign(in,780);rejected([&]{f.run(&foreign);},"foreign FP invocation rejects at actual joint call");rejected([&]{f.cpu.reg(R::Esp).read();},"joint constructor failure poisons CPU");}
 {Case f(trace);fc::CandidateNativeConditionState foreign(780);rejected([&]{f.run(nullptr,&foreign);},"foreign conditions reject at reached joint boundary");check(f.calls.empty(),"foreign conditions do not acquire an algorithm result");}
 {Config c;c.network=true;c.kind=2;c.index1=5;c.index2=3;Case f(trace,c);f.run();f.normal();check(std::any_of(f.m.reads.begin(),f.m.reads.end(),[](const auto& r){return r.address==Case::resource+0x100+5&&r.width==1;}),"first actual index uses byte stride");check(std::any_of(f.m.reads.begin(),f.m.reads.end(),[](const auto& r){return r.address==Case::resource+0x200+12&&r.width==4;}),"second actual index independently uses DWORD stride");}
 {Config c;c.entry_fs0=0;Case f(trace,c);f.run();f.normal();check(peek(f.m,f.frame+0xB0)==0,"zero FS0 is genuine reached input, not missing-state fallback");}
 {Config c;c.network=true;Case f(trace,c);f.on_return=[](Case&,const Entry& e,Phase& p){if(e.native().call.instruction==0x4136CC75)p.gp[static_cast<U>(R::Esp)]=0x1000;};rejected([&]{f.run();},"source resource CALL stack underflow rejects after actual virtual return");check(f.cpu.reg(R::Esp).read()==0x1000&&f.calls.size()==1,"failed CALL store retains pre-access ESP and earlier completed algorithm");}
 {Config c;c.network=true;c.read_entry_gp=true;std::optional<fc::CandidateNativeDeferredWord> retained;{auto f=std::make_unique<Case>(trace,c);f->run();f->normal();check(f->held.has_value(),"actual immutable entry GP copy retained");retained.emplace(*f->held);check(retained->read()==0x70000,"retained actual table word survives later source EAX writes");}rejected([&]{(void)retained->read();},"retained actual entry GP expires with owning invocation");}
}
void prefixes(bool trace){
 // Public and trace use the same concrete captures. Each store oracle starts
 // from actual prebytes plus earlier completed captured writes; no count-only pass.
 auto configs=coverage_configs();Config warm;configs.push_back(warm);
 for(const auto& cfg:configs){Case base(trace,cfg);base.run();const auto writes=base.storage.writes;const auto reads=base.m.reads;
  for(std::size_t at=0;at<writes.size();++at)for(U prefix=0;prefix<writes[at].width;++prefix){Case f(trace,cfg);const auto& w=writes[at];std::vector<std::uint8_t> expected(f.m.bind_bytes(w.address,w.width).begin(),f.m.bind_bytes(w.address,w.width).end());
   for(std::size_t i=0;i<at;++i)for(U k=0;k<writes[i].width;++k){const W a=W(writes[i].address)+k;if(a>=w.address&&a<W(w.address)+w.width)expected[static_cast<std::size_t>(a-w.address)]=writes[i].value[k];}
   if(w.algorithm_effect)++algorithm_store_prefixes;else ++source_store_prefixes;
   if(std::equal(expected.begin(),expected.end(),w.value.begin()))++idempotent_store_prefixes;else ++discriminative_store_prefixes;
   std::copy_n(w.value.begin(),prefix,expected.begin());f.m.failed_write=std::pair{w.address,w.occurrence};f.m.write_prefix=prefix;rejected([&]{f.run();},"all directional store byte prefixes reject without rollback");check(std::equal(expected.begin(),expected.end(),f.m.bind_bytes(w.address,w.width).begin()),"completed literal byte prefix and untouched suffix are exact");}
  for(const auto& r:reads)for(U count=0;count<r.width;++count){if(std::find(base.storage.verification_reads.begin(),base.storage.verification_reads.end(),r)!=base.storage.verification_reads.end())++binding_read_prefixes;else ++source_read_prefixes;Case f(trace,cfg);f.m.short_read=std::pair{r.address,r.occurrence};f.m.short_count=count;rejected([&]{f.run();},"every reached short checked read, including explicit binding verification, rejects at use");check(f.m.read_count[r.address]==r.occurrence,"no later same-address read after missing prefix");}
  for(const auto& r:base.inputs.stack_reads)for(U count=0;count<r.count;++count){Case f(trace,cfg);f.inputs.short_stack=std::pair{r.phase,r.address};f.inputs.short_count=count;rejected([&]{f.run();},"each actual returned-stack capture rejects all missing byte prefixes");const auto last=f.inputs.stack_reads.back();check(last.phase==r.phase&&last.address==r.address,"missing phase stack input fails at its genuine reached identity");}
 }
}
void publication_sentinels(bool trace){
 // All eight real predecessor contexts; two pairs converge to shared stores.
 // The cold guards reach each clear/publication before these old values are read.
 const std::array<U,4> sentinels{0xA1B2C3D4,0xB1C2D3E4,0xC1D2E3F4,0xD1E2F3A4};
 for(U state=0;state<8;++state){const Config cfg=state_config(state,true);const U cache=Case::caches[cache_indices[state]];const std::array<U,4> addresses{cache,Case::object,Case::object+4,Case::object+8};const std::array<U,4> sites{publication_sites[state],clear_sites[state][0],clear_sites[state][1],clear_sites[state][2]};
  auto seed=[&](Case& x){for(U i=0;i<4;++i)x.m.put(addresses[i],sentinels[i]);};
  Case base(trace,cfg);seed(base);base.run();base.normal();++sentinel_completed[trace?1u:0u];
  for(U i=0;i<4;++i){check(peek(base.m,addresses[i])==0,"successful cold source continuation clears each genuine sentinel target");if(trace)check(std::find(base.rows.begin(),base.rows.end(),sites[i])!=base.rows.end(),"each literal clear/publication VA is reached through its actual predecessor context");
   const auto w=std::find_if(base.storage.writes.begin(),base.storage.writes.end(),[&](const auto& event){return event.address==addresses[i];});check(w!=base.storage.writes.end()&&w->width==4&&!w->algorithm_effect&&w->prior_reads==0,"source clear/publication precedes consumption of the invalid old sentinel value");check(std::count_if(base.storage.writes.begin(),base.storage.writes.end(),[&](const auto& event){return event.address==addresses[i];})==1,"one actual selected clear/publication occurrence per target in each recipe");
   for(U prefix=0;prefix<4;++prefix){Case f(trace,cfg);seed(f);f.m.failed_write=std::pair{addresses[i],w->occurrence};f.m.write_prefix=prefix;auto expected=bytes(sentinels[i]);std::fill_n(expected.begin(),prefix,std::uint8_t{0});rejected([&]{f.run();},"all fully value-discriminative clear/publication byte prefixes reject at the actual source store");++sentinel_faults[trace?1u:0u];check(std::equal(expected.begin(),expected.end(),f.m.bind_bytes(addresses[i],4).begin()),"all four distinct old bytes prove exact completed zeros and untouched suffix");if(trace)check(f.rows.back()==sites[i],"sentinel failure retains exact static source store frontier");}
  }
 }
}
}
int main(){try{
 for(bool trace:{false,true}){ordinary_values(trace);cold_and_children(trace);exact_guards(trace);vectors_and_phases(trace);targets_frames_and_AL(trace);TLS_and_failures(trace);prefixes(trace);publication_sentinels(trace);}
 const std::set<U> expected(armor_literals::rows.begin(),armor_literals::rows.end());check(reached==expected,"supplementary coverage reaches exactly779 selected source rows");
 for(U site:armor_literals::calls)check(reached.contains(site),"all52 actual source CALL rows covered");for(U site:armor_literals::guards)check(reached.contains(site),"all8 exact guard rows covered");
 for(auto n:complete_formatter_bindings)check(n>0,"both actual formatter calls have complete literal checks in public and trace cases");
 std::ofstream sentinel_report("armor-publication-prefixes.json");sentinel_report<<"{\"lookup_predecessor_contexts\":8,\"static_cache_publication_VAs\":6,\"static_shared_table_clear_VAs\":24,\"public_successful_continuations\":"<<sentinel_completed[0]<<",\"trace_successful_continuations\":"<<sentinel_completed[1]<<",\"public_per_byte_sentinel_failures\":"<<sentinel_faults[0]<<",\"trace_per_byte_sentinel_failures\":"<<sentinel_faults[1]<<",\"all_four_prebytes_nonzero_distinct\":true,\"old_targets_not_read_before_store\":true,\"invented_table_population\":false}\n";
 std::ofstream accounting("armor-binding-verification.json");accounting<<"{\"parent_source_rows\":779,\"source_calls\":52,\"source_guards\":8,\"additional_formatter_algorithm_recovered\":false,\"complete_public_first\":"<<complete_formatter_bindings[0]<<",\"complete_public_second\":"<<complete_formatter_bindings[1]<<",\"complete_trace_first\":"<<complete_formatter_bindings[2]<<",\"complete_trace_second\":"<<complete_formatter_bindings[3]<<",\"literal_binding_reads\":"<<literal_verification_reads<<",\"literal_binding_bytes_compared\":"<<literal_verification_bytes<<",\"source_read_prefix_cases\":"<<source_read_prefixes<<",\"binding_verification_read_prefix_cases\":"<<binding_read_prefixes<<",\"source_store_prefix_cases\":"<<source_store_prefixes<<",\"actual_algorithm_store_prefix_cases\":"<<algorithm_store_prefixes<<",\"intrinsically_idempotent_store_prefix_cases\":"<<idempotent_store_prefixes<<",\"value_discriminative_store_prefix_cases\":"<<discriminative_store_prefixes<<"}\n";
 std::ofstream coverage("armor-coverage.txt");for(U va:reached)coverage<<std::hex<<va<<'\n';std::cout<<"armor native: "<<(checks+resource_fixture::checks)<<" checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"armor after "<<checks<<": "<<e.what()<<'\n';return 1;}}
