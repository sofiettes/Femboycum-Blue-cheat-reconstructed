#include "candidate_resource_native_fixture.hpp"
using namespace resource_fixture;
namespace {
void warm(bool trace){
 for(bool null:{false,true}){Case f(trace,false);if(null)f.storage.put(Case::cache,0);f.operands.missing=true;f.run();f.normal(null?0:Case::result);
  check(f.fp_inputs.reads.empty()&&f.inputs.fs_reads.empty()&&f.inputs.gp_reads.empty(),"warm administration needs no FP/FS0 or returned GP");
  check(f.storage.read_count[Case::Bptr]==(null?0u:1u),"null edge skips real second dereference");
  check(f.flags.read(All&~0x10u)==(null?0x44u:4u),"literal TEST/XOR final defined conditions");rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.flags.read(0x10);});
 }
}
void signed_epoch(bool trace){
 const std::array<std::pair<U,U>,8> pairs{{{0,0},{1,0},{0x80000000u,0},{0,0x80000000u},{0xFFFFFFFFu,0},{0,0xFFFFFFFFu},{0x7FFFFFFFu,0x80000000u},{0x80000000u,0x7FFFFFFFu}}};
 for(auto [guard,epoch]:pairs){Case f(trace);f.storage.put(Case::guard,guard);f.storage.put(Case::block+8,epoch);f.cold=std::bit_cast<std::int32_t>(guard)>std::bit_cast<std::int32_t>(epoch);f.run();f.normal();
  const std::array<U,4> order{Case::guard,Case::index,Case::array+12,Case::block+8};for(U i=0;i<4;++i)check(f.storage.reads[i].address==order[i]&&f.storage.reads[i].width==4,"real guard/index/TLS-pointer/epoch order");
 }
}
void header_skip(bool trace){Case f(trace);f.skip=true;f.operands.missing=true;f.on_first=[](Case&,const Entry& e){checked_put(e,Case::cache,Case::Cptr);};f.run();f.normal(0x99887766);check(f.storage.read_count[Case::guard]==2&&f.storage.read_count[Case::A]==0,"post-header guard reread precedes skipped operand/init branch");}
void two_dereferences(bool trace){
 Case f(trace);f.on_second=[](Case&,const Entry& e){checked_put(e,Case::cache,Case::Cptr);checked_put(e,Case::Cptr,0xDEADBEEF);};f.run();f.normal(0xDEADBEEF);
 check(f.storage.read_count[Case::A]==1&&f.storage.read_count[Case::Bptr]==0&&f.storage.read_count[Case::Cptr]==1,"first operand dereference and footer-changed final pointer remain separate");
 check(f.flags.read(All&~0x10u)==4,"final TEST flags come from positive cached Cptr, not negative returned DEADBEEF");
 rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.flags.read(0x10);});
 Case result_zero(trace);result_zero.on_second=[](Case&,const Entry& e){checked_put(e,Case::cache,Case::Cptr);checked_put(e,Case::Cptr,0);};result_zero.run();result_zero.normal(0);
 check(result_zero.flags.read(All&~0x10u)==4,"nonnull cached pointer TEST keeps ZF clear even when the returned EAX is zero");
 rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{result_zero.flags.read(0x10);});
 Case zero(trace);zero.storage.put(Case::A,0);zero.run();zero.normal(0);check(zero.storage.read_count[0]==0,"null initialized pointer is tested before second dereference");
}
void saved_slot(bool trace){Case f(trace);f.run();f.normal();check(f.storage.get(f.t)==Case::A,"runtime operand physically overwrites saved entry EAX slot");
 Case changed(trace);changed.on_second=[](Case& c,const Entry& e){checked_put(e,c.t,0xAABBCCDD);};changed.run();check(changed.cpu.reg(R::Ecx).read()==0xAABBCCDD,"actual footer-mutated saved slot determines POP ECX");}
void redirected(bool trace){
 Case f(trace);const U h=f.t+0x20,late=f.t+0x40;f.first.gp[static_cast<U>(R::Esp)]=h-4;f.second.gp[static_cast<U>(R::Esp)]=late-4;
 f.on_second=[late](Case& c,const Entry& e){checked_put(e,late,0xEEFF0011);checked_put(e,late+4,c.parent.return_eip);};f.run();
 check(f.calls[1].entry==h-8&&f.storage.get(h)==Case::A,"D8 and footer CALL use header returned physical ESP");
 check(f.cpu.reg(R::Esp).read()==late+8&&f.cpu.reg(R::Ecx).read()==0xEEFF0011,"footer current ESP controls POP and RET");
 Case outside(trace);outside.second.gp[static_cast<U>(R::Esp)]=0x80000;rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{outside.run();});check(outside.calls.size()==2&&outside.cpu.reg(R::Esp).read()==0x80004,"late POP cannot use mapped object backing outside stack envelope");
}
void aliases_and_prefixes(bool trace){
 Case alias(trace);alias.operands.value=alias.t;alias.run();check(alias.storage.get(Case::cache)==alias.t&&alias.cpu.reg(R::Eax).read()==alias.t,"D8 operand aliases its own dereference and cached final address through checked backing");
 Case valid_redirect(trace);const U valid=valid_redirect.t+0x20;valid_redirect.first.gp[static_cast<U>(R::Esp)]=valid-4;valid_redirect.second.gp[static_cast<U>(R::Esp)]=valid-4;
 valid_redirect.storage.put(valid+4,valid_redirect.parent.return_eip);valid_redirect.run();
 check(valid_redirect.cpu.reg(R::Esp).read()==valid+8&&valid_redirect.cpu.reg(R::Ecx).read()==Case::A&&valid_redirect.cpu.reg(R::Eax).read()==Case::result,"fresh footer prefix frame has a valid successful physical continuation");
 struct Site{U address_kind,occurrence,va,value;};
 const std::array<Site,7> sites{{{0,1,0x41B6C670,Case::initial_eax},{1,1,0x41B6C69F,Case::guard},{2,1,0x41B6C6A4,0x41B6C6A9},{0,2,0x41B6C6D8,Case::A},{3,1,0x41B6C6E0,Case::Bptr},{1,2,0x41B6C6E5,Case::guard},{2,2,0x41B6C6EA,0x41B6C6EF}}};
 for(auto site:sites)for(U done=0;done<4;++done){Case f(trace);U addr=site.address_kind==3?Case::cache:f.t-4*site.address_kind;
  U occurrence=site.occurrence;
  U prior=site.occurrence==2&&site.address_kind==0?Case::initial_eax:f.storage.get(addr);
  if(site.address_kind==3){prior=0xA1B2C3D4u;f.storage.put(Case::cache,prior);}
  const bool fresh_footer=site.occurrence==2&&(site.address_kind==1||site.address_kind==2);
  U fresh{};
  if(fresh_footer){
   fresh=f.t+0x20;f.first.gp[static_cast<U>(R::Esp)]=fresh-4;f.second.gp[static_cast<U>(R::Esp)]=fresh-4;
   f.storage.put(fresh+4,f.parent.return_eip); // Valid reached parent RET at the redirected physical frame.
   addr=fresh-4*site.address_kind;occurrence=1;prior=0xA1B2C3D4u;f.storage.put(addr,prior);
  }
  const auto old=bytes(prior),new_bytes=bytes(site.value);
  check(std::none_of(old.begin(),old.end(),[&](auto byte){return std::find(new_bytes.begin(),new_bytes.end(),byte)!=new_bytes.end();}),"all four pre-store bytes are distinct from every planned new byte");
  f.storage.failed_write=std::pair{addr,occurrence};f.storage.write_prefix=done;rejected<Failure>([&]{f.run();});
  for(U i=0;i<4;++i)check(f.storage.bind_bytes(addr+i,1)[0]==(i<done?new_bytes[i]:old[i]),"every source store retains exact discriminating 0..3 byte prefix");
  if(fresh_footer){check(f.storage.get(fresh)==Case::A,"redirected header cleanup selects the real D8 scratch word before footer stores");check(f.cpu.reg(R::Esp).read()==(site.address_kind==1?fresh:fresh-4),"failed footer PUSH or CALL leaves the actual preceding physical ESP");}
  check(f.storage.writes.back().address==addr&&f.storage.writes.back().width==4,"source store failure exact DWORD");if(trace)check(f.reached.back()==site.va,"source prefix ends at actual instruction");
 }
}
void immutable_and_lazy(bool trace){
 Case f(trace);f.observe_ecx=true;f.first.gp[static_cast<U>(R::Ecx)]=0xCAFEBABE;f.run();f.normal();check(f.held_ecx->read()==Case::block,"retained header ECX is immutable TLS block metadata");
 Case lazy(trace);lazy.run();lazy.normal();check(lazy.inputs.gp_reads.size()==2&&std::all_of(lazy.inputs.gp_reads.begin(),lazy.inputs.gp_reads.end(),[](auto r){return r.reg==R::Esp;}),"only returned ESP acquired; zero rotates and overwritten results preserve optional metadata lazily");
 Case missing(trace,true,0x3000,false,true);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{missing.run();});check(missing.storage.writes.empty()&&missing.storage.reads.empty()&&missing.data.calls.empty(),"missing entry EAX fails before first PUSH without fallback");
 Case noesp(trace);noesp.first.gp[static_cast<U>(R::Esp)].reset();rejected<Failure>([&]{noesp.run();});check(noesp.calls.size()==1&&noesp.operands.calls.empty(),"missing header ESP fails at cleanup only");
 Case nofooter(trace);nofooter.second.gp[static_cast<U>(R::Esp)].reset();rejected<Failure>([&]{nofooter.run();});check(nofooter.calls.size()==2&&nofooter.storage.get(Case::cache)==Case::Bptr,"missing footer ESP fails at its reached cleanup after actual init store");
}
void fp_and_fs0(bool trace){
 Case f(trace);auto retained=f.fp.snapshot_view();f.observe_fp=true;f.run();f.normal();
 auto current=f.fp.read_field({Field::XmmRegister,0},0,4),entry=retained->read_field({Field::XmmRegister,0},0,4);
 check(word({current.bytes.data(),current.size})==f.second.fp_word&&word({entry.bytes.data(),entry.size})==f.fp_inputs.initial,"returned FP phase distinct from retained invocation entry");
 check(f.cpu.exception_chain_head()==f.second.fs&&f.inputs.fs_reads==std::vector<W>{3},"FS0 remains deferred until actual later footer-phase consumption");
 check(std::all_of(f.fp_inputs.reads.begin(),f.fp_inputs.reads.end(),[](auto r){return r.key==Key{Field::XmmRegister,0}&&r.offset==0&&r.count==4;}),"named FP reader acquires exactly one reached low field");
 Case lazy(trace);lazy.run();check(lazy.fp_inputs.reads.empty()&&lazy.inputs.fs_reads.empty(),"cold administration does not eagerly acquire FP or FS0");
}
void conditions(bool trace){
 if(!trace)return;
 Case f(true);U seen=0;f.observer=[&](U va,fc::CandidateNativeAbiState&,fc::CandidateNativeConditionState& flags){if(va==0x41B6C6BD||va==0x41B6C6C0||va==0x41B6C6D0){check(flags.read(All)==0x44,"zero rotates preserve full CMP-equal condition knowledge");++seen;}};f.run();check(seen==3,"all three zero rotate observations reached");
 Case overflow(true,true,0x3000,true);overflow.skip=true;overflow.storage.regions.push_back({0x7FFF0000,std::vector<std::uint8_t>(0x20000,0xA5)});overflow.first.gp[static_cast<U>(R::Esp)]=0x7FFFFFFCu;
 overflow.on_first=[](Case& c,const Entry& e){checked_put(e,0x80000000u,0x10101010);checked_put(e,0x80000004u,c.parent.return_eip);};
 U observed=0;overflow.observer=[&](U va,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeConditionState& flags){if(va==0x41B6C6AC){check(cpu.reg(R::Esp).read()==0x80000000u&&flags.read(All)==0x894,"redirected header cleanup ADD exposes signed overflow before CMP overwrite");++observed;}};overflow.run();check(observed==1&&overflow.cpu.reg(R::Esp).read()==0x80000008u,"overflow redirected epilogue uses actual high stack");
 Case carry(true,true,0x3000,true);carry.second.gp[static_cast<U>(R::Esp)]=0xFFFFFFFCu;carry.on_second=[](Case& c,const Entry& e){checked_put(e,0,0x20202020);checked_put(e,4,c.parent.return_eip);};
 carry.observer=[&](U va,fc::CandidateNativeAbiState& cpu,fc::CandidateNativeConditionState& flags){if(va==0x41B6C6F2){check(cpu.reg(R::Esp).read()==0&&flags.read(All)==0x55,"footer cleanup wrapping ADD exposes carry/zero before TEST overwrite");++observed;}};carry.run();check(observed==2&&carry.cpu.reg(R::Esp).read()==8,"wrapping footer epilogue uses actual low stack");
}
void pure_and_missing(bool trace){
 Case tls(trace);tls.data.missing=true;rejected<Failure>([&]{tls.run();});check(tls.storage.writes.size()==1&&tls.storage.reads.size()==2&&tls.calls.empty(),"missing TLS stops after physical save and two globals");
 Case operand(trace);operand.operands.missing=true;rejected<Failure>([&]{operand.run();});check(operand.calls.size()==1&&operand.storage.get(operand.t)==Case::initial_eax&&operand.storage.read_count[Case::A]==0,"missing consumed runtime operand has no folded/raw/zero fallback");
 Case pure(trace,false);pure.run();check(pure.data.calls.size()==1&&pure.fp_inputs.reads.empty()&&pure.inputs.fs_reads.empty(),"pure TLS preserves invocation data/control context without opaque phase");
}
void opaque_failure(bool trace){for(bool footer:{false,true}){Case f(trace);auto fail=[](Case&,const Entry& e){checked_put(e,Case::Cptr,0xAABBCCDD);throw Failure{};};if(footer)f.on_second=fail;else f.on_first=fail;rejected<Failure>([&]{f.run();});f.poisoned();check(f.storage.get(Case::Cptr)==0xAABBCCDD&&f.calls.size()==(footer?2u:1u),"uncertain named CRT mutation retained before joint poison, no guessed tail");}}
void identities_and_short_words(bool trace){
 for(U kind=0;kind<7;++kind){Case f(trace);switch(kind){case 0:++f.parent.phase.ordinal;break;case 1:++f.parent.instruction;break;case 2:++f.parent.return_eip;break;case 3:++f.parent.pre_call_esp;break;case 4:++f.parent.entry_esp;break;case 5:++f.parent.phase.invocation;break;default:f.cpu.define_register(R::Esp,f.s-4);break;}rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run();});check(f.storage.writes.empty()&&f.storage.reads.empty()&&f.data.calls.empty(),"forged parent/currentESP rejected before source effects");}
 Case stale(trace);stale.run();const auto writes=stale.storage.writes.size();rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{stale.run();});check(stale.storage.writes.size()==writes,"closed parent call cannot replay");
 for(bool wrong_fp:{false,true}){Case f(trace);fc::CandidateNativeFpState other_fp(f.fp_inputs,99);fc::CandidateNativeConditionState other_flags(99);rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.run(wrong_fp?&other_fp:nullptr,wrong_fp?nullptr:&other_flags);});
  check(f.storage.writes.size()==3&&f.calls.empty(),"mismatched invocation fails at reached child after actual PUSH/PUSH/CALL prefix");rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{f.cpu.define_register(R::Eax,0);});
  const auto zero=bytes(0);auto& target=wrong_fp?other_fp:f.fp;rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{target.write_field({Field::XmmRegister,0},0,zero);});auto& cond=wrong_fp?f.flags:other_flags;rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{cond.apply({All,0,0});});
 }
 struct Read{U address,occurrence,site;};
 const std::array<Read,8> reads{{{Case::guard,1,0x41B6C671},{Case::index,1,0x41B6C676},{Case::array+12,1,0x41B6C683},{Case::block+8,1,0x41B6C686},{Case::guard,2,0x41B6C6AC},{Case::A,1,0x41B6C6DE},{Case::cache,1,0x41B6C68E},{Case::Bptr,1,0x41B6C697}}};
 for(auto r:reads)for(U n=0;n<5;++n){Case f(trace);if(n==4)f.storage.missing_read=std::pair{r.address,r.occurrence};else{f.storage.short_read=std::pair{r.address,r.occurrence};f.storage.short_count=n;}rejected<std::exception>([&]{f.run();});check(f.storage.reads.back().address==r.address&&f.storage.reads.back().width==4,"every reached data load demands exact actual DWORD");if(trace)check(f.reached.back()==r.site,"missing/short data stops at exact source load");}
 for(U n=0;n<5;++n){Case f(trace);if(n==4)f.storage.missing_read=std::pair{f.t,1u};else{f.storage.short_read=std::pair{f.t,1u};f.storage.short_count=n;}rejected<std::exception>([&]{f.run();});check(f.calls.size()==1&&f.storage.get(f.t)==Case::A,"D8 write survives exact short C6DB stack reread");if(trace)check(f.reached.back()==0x41B6C6DB,"short scratch word fails at DB");}
 for(U phase:std::array<U,2>{2,3})for(U offset:std::array<U,2>{0,4})for(U n=0;n<5;++n){Case f(trace);const U address=phase==2?f.t-8+offset:f.t-8+offset;
  // Both actual bindings consume their CALL and argument words through stack_bytes.
  if(phase==2)f.on_first=[](Case&,const Entry&){};
  // Source CALL/argument stores are known until completion; inject short backing reads.
  if(n==4)f.storage.missing_read=std::pair{address,phase==2?1u:2u};else{f.storage.short_read=std::pair{address,phase==2?1u:2u};f.storage.short_count=n;}
  rejected<std::exception>([&]{f.run();});check(f.calls.size()<(phase==2?1u:2u),"short actual CRT entry CALL/formal word blocks named method before completion");
 }
 for(bool null_tail:{false,true})for(U offset:std::array<U,2>{0,4})for(U n=0;n<5;++n){Case f(trace);if(null_tail)f.storage.put(Case::A,0);const U address=f.t+offset;if(n==4)f.inputs.missing_stack=std::pair{W(3),address};else{f.inputs.short_stack=std::pair{W(3),address};f.inputs.short_count=n;}rejected<std::exception>([&]{f.run();});check(f.calls.size()==2&&f.cpu.reg(R::Esp).read()==address,"every late phase POP/RET short word stops before advancing ESP");}
 Case ret(trace);ret.on_second=[](Case& c,const Entry& e){checked_put(e,c.s,0x11112222);};rejected<fc::UnsupportedCandidateNativeAbiPath>([&]{ret.run();});check(ret.cpu.reg(R::Esp).read()==ret.s,"wrong real return word leaves ESP at reached RET");
}
}
int main(){try{
 for(bool trace:{false,true}){warm(trace);signed_epoch(trace);header_skip(trace);two_dereferences(trace);saved_slot(trace);redirected(trace);aliases_and_prefixes(trace);immutable_and_lazy(trace);fp_and_fs0(trace);conditions(trace);pure_and_missing(trace);opaque_failure(trace);identities_and_short_words(trace);}
 std::ofstream coverage("resource53-native-coverage.json");coverage<<"{\"rows\":[";bool first=true;for(U va:rows){if(!first)coverage<<',';first=false;coverage<<va;}coverage<<"],\"public_entries\":"<<public_entries<<",\"trace_entries\":"<<trace_entries<<",\"fixture_groups\":13}\n";
 check(rows.size()==53,"supplementary trace union covers all effective53 nodes");check(public_entries>100&&trace_entries>100,"real public entry and supplementary trace are both exercised");
 std::cout<<"native resource53: "<<checks<<" checks passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<"resource53 after "<<checks<<": "<<e.what()<<'\n';return 1;}}
