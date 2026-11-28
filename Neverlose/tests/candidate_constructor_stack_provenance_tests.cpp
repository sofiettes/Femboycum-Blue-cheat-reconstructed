#include "candidate_entry_state_constructor_native_fixture.hpp"
namespace {
struct StopAfterTime{};
struct Probe final:NativeCase,fc::CandidateEntryStateConstructorNativeEffects {
 static constexpr U actor_argument=S+0xC8u,entry=actor_argument-4u,body=S;
 std::vector<std::pair<U,U>> reads,writes;
 unsigned index_reads{};bool reject_time{},short_option{};
 bool reached_stop{},stack_rejected{};U observed_sp{},observed_fs{};
 std::uint8_t engine_virtual174_al_from_target(const Entry&,U,U)override{throw std::runtime_error("unreached actual engine binding");}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{
  reads.emplace_back(a,n);
  if(a==0x42518540u&&++index_reads==2)throw StopAfterTime{};
  if(reject_time&&std::uint64_t(a)<std::uint64_t(actor_argument)+8u&&std::uint64_t(a)+n>std::uint64_t(actor_argument)+4u)
   throw std::runtime_error("unneeded incoming time bytes read");
  const auto bytes=NativeCase::read_bytes(a,n);
  return short_option&&a==actor_argument+8u?bytes.first(0):bytes;
 }
 void write_bytes(U a,std::span<const std::uint8_t> bytes)override{
  writes.emplace_back(a,static_cast<U>(bytes.size()));NativeCase::write_bytes(a,bytes);
 }
 void run(U option,U value,std::uint64_t end){
  // Independent incoming bytes are seeded before the issued CALL, without a
  // checked caller argument overlay that would reject the intended bad envelope.
  put(actor_argument,Case::actor);put(actor_argument+4u,value);put(actor_argument+8u,option);
  Abi abi(*this,{stack_begin,end,"deliberately bounded hand-issued constructor entry"},*this,0x43535052u);active=&abi;
  abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);abi.define_register(Reg::Ebp,saved_bp);
  abi.define_register(Reg::Ecx,Case::out);abi.define_register(Reg::Esp,actor_argument);
  const auto call=abi.begin_call(0x413F3EF2u,5);
  try{fc::construct_candidate_entry_state_with_abi_baseline_ordinary(call,abi,*this,*this,*this,*this);throw std::runtime_error("fixture should stop after early source time field");}
  catch(const StopAfterTime&){reached_stop=true;}
  catch(const fc::UnsupportedCandidateNativeAbiPath&){stack_rejected=true;}
  observed_sp=abi.reg(Reg::Esp).read();observed_fs=abi.exception_chain_head();active=nullptr;
 }
 bool read(U a,U n)const{return std::find(reads.begin(),reads.end(),std::pair{a,n})!=reads.end();}
};
void invalid_argument_envelope(){
 Probe p;p.run(1,0x7F801234u,Probe::actor_argument+4u);
 check(p.get(Probe::entry)==0x413F3EF7u,"actual issued CALL word remains valid");
 check(p.get(Probe::entry-4u)==NativeCase::saved_bp&&p.get(Probe::entry-8u)==NativeCase::saved_bx&&p.get(Probe::entry-12u)==NativeCase::saved_di&&p.get(Probe::entry-16u)==NativeCase::saved_si,"complete owned four-save prefix is in declared envelope");
 check(p.observed_sp==Probe::body&&p.observed_fs==Probe::body+0xA0u,"source owns aligned B0 frame and installed FS0 at failure/stop");
 check(p.read(Probe::actor_argument,4)&&p.getb(Case::out)==1,"actual actor argument and property read precede option access");
 check(p.stack_rejected&&!p.reached_stop,"fixed public constructor rejects outside option byte at its exact source load");
 check(!p.read(Probe::actor_argument+8u,1)&&!p.read(Probe::actor_argument+4u,4),"bounds rejection happens before backing reads of outside argument bytes");
 check(p.get(Case::out+4u)==0&&p.index_reads==1,"fixed rejection retains earlier zero stores without the time store or later TLS-index read");
}
void conditional_argument_or_object(){
 for(U option:{0u,0x12340000u,1u,0xAABBCC02u})for(U value:{0x80000000u,0x7F801234u}){
  Probe p;p.reject_time=(option&255u)==0;p.run(option,value,Probe::actor_argument+9u);
  check(p.reached_stop&&!p.stack_rejected,"one source option byte is sufficient; high option bytes are outside the envelope and unread");
  check(p.read(Probe::actor_argument+8u,1)&&!p.read(Probe::actor_argument+9u,1),"exact source flag read stays byte-sized");
  check(p.get(Case::out+4u)==((option&255u)?value:bits(2)),"source CMOV choice preserves raw argument bits or object clock bits");
  check(p.read(Probe::actor_argument+4u,4)==((option&255u)!=0),"option-zero never acquires unneeded incoming time DWORD");
  check(p.read(Case::timing+0x10u,4)==((option&255u)==0),"option-zero object clock remains usable outside CPU-stack bounds");
 }
}
struct FullDiagnostics final:NativeCase,fc::CandidateEntryStateConstructorNativeEffects {
 std::uint8_t engine_virtual174_al_from_target(const Entry& entry,U captured_table,U captured_target)override{
  start(entry);check(captured_table==Case::table&&captured_target==0x12345678u,"real six-byte engine target used by full diagnostic control");finish(entry);return 0;
 }
 void run_all(){
  put(Case::local_cell,Case::actor);put(Case::actor+0x170u,0);
  for(U global:{0x42500658u,0x425008D0u,0x425006E8u,0x424FDD7Cu})put(global,0);
  before_actual=[&](const Entry& entry){switch(entry.native().call.instruction){case 0x41B65E49u:put(0x42500658u,0x110u);break;case 0x41B6611Fu:put(0x425008D0u,0x114u);break;case 0x41B663A5u:put(0x425006E8u,0x130u);break;case 0x41B66771u:put(0x424FDD7Cu,0x160u);break;default:break;}};
  constexpr U arg=Probe::actor_argument;put(arg,Case::actor);put(arg+4,bits(1));put(arg+8,1);
  Abi abi(*this,{stack_begin,std::uint64_t(stack_begin)+stack_size,"complete real constructor diagnostic CPU stack"},*this,0x43535046u);active=&abi;
  abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);abi.define_register(Reg::Ebp,saved_bp);abi.define_register(Reg::Ecx,Case::out);abi.define_register(Reg::Esp,arg);
  const auto call=abi.begin_call(0x413F3EF2u,5);fc::construct_candidate_entry_state_with_abi_baseline_ordinary(call,abi,*this,*this,*this,*this);
  check(abi.reg(Reg::Esp).read()==arg+12&&abi.exception_chain_head()==entry_fs,"complete real public constructor owns RET12 and FS0 after all diagnostics");
  check(actual_sites==std::vector<U>{0x41B65E49u,0x41B6611Fu,0x41B663A5u,0x41B664E4u,0x41B66771u},"all four actual formatter calls and engine call complete without constructor policy callback");
  const std::array<float,11> values{1,3,4,5,6,7,8,9,13,14,15};for(U i=0;i<values.size();++i)check(get(Case::out+4+4*i)==bits(values[i]),"independent complete diagnostic constructor fields remain exact");
  check(format_text.size()==4&&frame_calls.empty(),"four source diagnostic blocks need no supplied constructor frame");active=nullptr;
 }
};
void complete_diagnostic_control(){FullDiagnostics f;f.run_all();}

}
namespace {
struct WrappedCase final:NativeCase,fc::CandidateEntryStateConstructorNativeEffects {
 static constexpr U argument=0xFFFFFFFCu,entry=0xFFFFFFF8u,bp=0xFFFFFFF4u,frame=0xFFFFFF30u;
 std::vector<std::pair<U,U>> reads;unsigned indices{};bool stop{},rejected{},forbid_time{};
 U actual_sp{},actual_bp{},actual_fs{},actual_cx{};
 WrappedCase(){map(0xFFFFF000u,0x1000u,0xC7u);map(0u,0x100u,0xA5u);}
 std::uint8_t engine_virtual174_al_from_target(const Entry&,U,U)override{throw std::runtime_error("unreached engine boundary");}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{
  reads.emplace_back(a,n);if(a==0x42518540u&&++indices==2)throw StopAfterTime{};
  if(forbid_time&&a<4u)throw std::runtime_error("unneeded wrapped time argument");
  return NativeCase::read_bytes(a,n);
 }
 bool read(U a,U n)const{return std::find(reads.begin(),reads.end(),std::pair{a,n})!=reads.end();}
 void run(U option,U time){
  // Integer tokens name small authored backing regions. No process memory or
  // operating-system mapping is accessed at these numerical addresses.
  put(argument,Case::actor);put(0u,time);put(4u,option);
  Abi abi(*this,{4u,0x100000000ull,"sparse authored wrapping argument envelope"},*this,0x57524150u);active=&abi;
  abi.define_register(Reg::Ebx,saved_bx);abi.define_register(Reg::Esi,saved_si);abi.define_register(Reg::Edi,saved_di);abi.define_register(Reg::Ebp,saved_bp);
  abi.define_register(Reg::Ecx,Case::out);abi.define_register(Reg::Esp,argument);
  const auto call=abi.begin_call(0x413F3EF2u,5);
  try{fc::construct_candidate_entry_state_with_abi_baseline_ordinary(call,abi,*this,*this,*this,*this);throw std::runtime_error("fixture stop not reached");}
  catch(const StopAfterTime&){stop=true;}
  catch(const fc::UnsupportedCandidateNativeAbiPath&){rejected=true;}
  actual_sp=abi.reg(Reg::Esp).read();actual_bp=abi.reg(Reg::Ebp).read();actual_fs=abi.exception_chain_head();actual_cx=abi.reg(Reg::Ecx).read();active=nullptr;
 }
 void prefix(){
  check(get(entry)==0x413F3EF7u,"actual issued CALL word in the high sparse backing");
  check(get(bp)==saved_bp&&get(bp-4u)==saved_bx&&get(bp-8u)==saved_di&&get(bp-12u)==saved_si,"source saves remain inside declared envelope");
  check(actual_bp==bp&&actual_sp==frame&&actual_fs==frame+0xA0u,"source high frame, current BP/SP and installed FS0 survive the reached stop");
  check(read(argument,4u)&&read(4u,1u),"actor DWORD and option byte are individually within bounds");
  check(!read(4u,4u)&&!read(5u,1u),"only the source low option byte is read");
 }
};
void independent_wrapped_scalar_boundary(){
 for(U option:{1u,0xAABBCC02u})for(U time:{0x80000000u,0x7F801234u,0x40200000u}){
  WrappedCase f;f.run(option,time);f.prefix();
  check(f.rejected&&!f.stop&&f.indices==1,"corrected public entry rejects scalar at its own source access");
  check(!f.read(0u,4u)&&f.get(Case::out+4u)==0u,"corrected scalar rejection precedes backing access and output publication");
  check(f.actual_cx==0u&&f.getb(Case::out)==1u,"actual CMOV-selected current ECX and completed earlier output flag are retained");
 }
}
void wrapped_option_zero_clock(){
 for(U option:{0u,0x12340000u}){
  WrappedCase f;f.forbid_time=true;f.run(option,0x7F801234u);f.prefix();
  check(f.stop&&!f.rejected&&f.indices==2,"option zero remains valid with the same wrapping argument placement");
  check(!f.read(0u,4u)&&f.read(Case::timing+0x10u,4u),"source clock object chosen without acquiring the out-of-envelope time argument");
  check(f.actual_cx==Case::timing+0x10u&&f.get(Case::out+4u)==bits(2.0f),"actual object token and independent clock bits are preserved");
 }
}
}
int main(){try{invalid_argument_envelope();conditional_argument_or_object();complete_diagnostic_control();independent_wrapped_scalar_boundary();wrapped_option_zero_clock();std::cout<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}catch(...){std::cerr<<"unexpected fixture exception\n";return 1;}}
