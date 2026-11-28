#include "native_cmple_fixture.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>
namespace {
using U=std::uint32_t;using V=std::array<U,4>;using B=fc::CandidateNativeFpBytes;using F=fc::CandidateNativeFpField;using K=fc::CandidateNativeFpFieldKey;
using O=fc::CandidateNativeFpOpcode;using I=fc::CandidateNativeFpInstruction;using E=fc::CandidateNativeFpInstructionEffects;using Kind=fc::CandidateNativeFpOperandKind;
std::size_t checks{};void check(bool ok,const char* why){++checks;if(!ok)throw std::runtime_error(why);}
template<class Fn>void rejected(Fn fn){bool yes=false;try{fn();}catch(const fc::UnsupportedCandidateNativeAbiPath&){yes=true;}check(yes,"invalid comparison protocol must fail");}
B encode(V values,U width=16){B b{};b.size=std::uint8_t(width);for(U n=0;n<width;++n)b.bytes[n]=std::uint8_t(values[n/4]>>((n%4)*8));return b;}
B word(U v){return encode({v,0,0,0},4);}
U lane(const B& b,U n=0){U value=0;for(U j=0;j<4;++j)value|=U(b.bytes[n*4+j])<<(j*8);return value;}
struct Inputs final:fc::CandidateNativeFpInputs {
 U csr,destination,source;V a,b;std::vector<std::array<U,4>> reads;std::array<std::uint8_t,16> scratch{};bool upper_missing{};
 Inputs(U csr,V a,V b,U d,U s):csr(csr),destination(d),source(s),a(a),b(b){}
 std::span<const std::uint8_t> bytes_at_entry(K k,U offset,U count)override{reads.push_back({U(k.field),k.index,offset,count});B value{};if(k==K{F::Mxcsr,0})value=word(csr);else if(k==K{F::XmmRegister,std::uint8_t(destination)})value=encode(a);else if(k==K{F::XmmRegister,std::uint8_t(source)})value=encode(b);else throw fc::UnsupportedCandidateNativeAbiPath("unused environment unavailable");if(offset+count>value.size||(upper_missing&&k.field==F::XmmRegister&&offset+count>4))throw fc::UnsupportedCandidateNativeAbiPath("unused scalar upper bytes unavailable");std::copy_n(value.bytes.begin()+offset,count,scratch.begin());return {scratch.data(),count};}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase,K,U,U)override{throw fc::UnsupportedCandidateNativeAbiPath("unexpected opaque phase");}
};
struct Case {
 Inputs inputs;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;I request{};U width;
 Case(O op,U csr,V a,V b,U d=2,U s=7,bool memory=false):inputs(csr,a,b,d,s),fp(inputs,3940),flags(3940),width(op==O::CmpLePs?16u:4u){request.opcode=op;request.xmm_destination=std::uint8_t(d);request.xmm_source=memory?0:std::uint8_t(s);request.operand_kind=memory?Kind::CapturedMemory:Kind::XmmRegister;if(memory)request.captured_operand=encode(b,width);request.origin.evidence_instruction=0x4136F2B5;request.origin.virtual_instruction=0x73940000;flags.apply({0x8D5,0x895,0});}
};
void execute(Case& c,NativeCmpLeFixture& backend,V masks,U causes){auto t=c.fp.prepare_instruction(c.request,backend,c.flags);check(t.completion()==fc::CandidateNativeFpCompletion::Advanced&&t.result_bytes().size==0,"legacy comparison produces register delta only");c.fp.commit_instruction(t,c.flags);const auto result=c.fp.read_field({F::XmmRegister,c.request.xmm_destination},0,c.width);for(U n=0;n<c.width/4;++n)check(lane(result,n)==masks[n],"independent literal signaling LE mask per lane");check(lane(c.fp.read_field({F::Mxcsr,0},0,4))==(c.inputs.csr|causes),"current controls and old sticky flags retained; IE/DE only");if(c.width==4){const auto high=c.fp.read_field({F::XmmRegister,c.request.xmm_destination},4,12);for(U n=0;n<3;++n)check(lane(high,n)==c.inputs.a[n+1],"scalar upper96 retained exactly");}check(c.flags.read(0x8D5)==0x895&&backend.last_host_restored,"integer flags and complete saved host image retained");}
struct Canned final:fc::CandidateNativeFpInstructionBackend{E value{};U calls{};std::function<void(const fc::CandidateNativeFpReadView&)> action;E prepare_instruction(const I&,const fc::CandidateNativeFpReadView& v)override{++calls;if(action)action(v);return value;}};
E normal(const Case& c,V masks,U csr){E e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.write_count=2;e.writes[0]={{F::XmmRegister,c.request.xmm_destination},0,encode(masks,c.width)};e.writes[1]={{F::Mxcsr,0},0,word(csr)};return e;}
void numerical(NativeCmpLeFixture& backend){
 // Intel SDM253666-082US table3-1: LE_OS predicate02 is ordered/signaling;
 // QNaN and SNaN both set IE and yield false. Denormals may set DE.
 // https://cdrdv2-public.intel.com/812383/253666-sdm-vol-2a.pdf
 struct Literal{V a,b,masks;U causes;};const Literal cases[]{
  {{0x3F800000,0x40000000,0xC0000000,0x7F800000},{0x40000000,0x3F800000,0xBF800000,0x7F800000},{0xFFFFFFFF,0,0xFFFFFFFF,0xFFFFFFFF},0},
  {{0,0x80000000,0xFF800000,0x7F800000},{0x80000000,0,0x7F800000,0xFF800000},{0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0},0},
  {{0x7FC12345,0x3F800000,0x7F812345,0x3F800000},{0x40000000,0xFFC54321,0x3F800000,0xFF854321},{0,0,0,0},1},
  {{1,0x80000001,0,1},{0,0,1,0x80000001},{0,0xFFFFFFFF,0xFFFFFFFF,0},2}
 };
 for(O op:{O::CmpLePs,O::CmpLeSs})for(const auto& v:cases)for(bool memory:{false,true}){Case c(op,0x1F80,v.a,v.b,2,7,memory);execute(c,backend,v.masks,v.causes);}
 for(O op:{O::CmpLePs,O::CmpLeSs})for(U d=0;d<8;++d)for(U s=0;s<8;++s){Case c(op,0x1F80,{0x3F800000,0x40000000,0xC0000000,0},{0x40000000,0x3F800000,0xBF800000,0x80000000},d,s);execute(c,backend,d==s?V{0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF}:V{0xFFFFFFFF,0,0xFFFFFFFF,0xFFFFFFFF},0);}
 for(O op:{O::CmpLePs,O::CmpLeSs})for(U d=0;d<8;++d)for(U nan:{0x7FC12345u,0x7F812345u}){Case c(op,0x1F80,{nan,nan,nan,nan},{},d,d);execute(c,backend,{},1);}
 {Case c(O::CmpLeSs,0x1F80,{0x3F800000,0x7F812345,1,0xFF854321},{0x40000000,0x7FC12345,0x80000001,0x7F812345});execute(c,backend,{0xFFFFFFFF,0,0,0},0);}
 const U daz_count=(backend.profile.mxcsr_mask&0x40)?2u:1u,ftz_count=(backend.profile.mxcsr_mask&0x8000)?2u:1u;
 for(O op:{O::CmpLePs,O::CmpLeSs})for(U rc=0;rc<4;++rc)for(U daz=0;daz<daz_count;++daz)for(U ftz=0;ftz<ftz_count;++ftz)for(U sticky:{0u,0x15u,0x3Fu})for(bool memory:{false,true}){Case c(op,0x1F80|(rc<<13)|(daz<<6)|(ftz<<15)|sticky,{1,0x80000001,0,1},{0,0,1,0x80000001},2,7,memory);execute(c,backend,daz?V{0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF,0xFFFFFFFF}:V{0,0xFFFFFFFF,0xFFFFFFFF,0},daz?0u:2u);}
 Case lazy(O::CmpLeSs,0x1F80,{0,0,0,0},{0,0,0,0});lazy.inputs.upper_missing=true;auto t=lazy.fp.prepare_instruction(lazy.request,backend,lazy.flags);lazy.fp.commit_instruction(t,lazy.flags);check(lane(lazy.fp.read_field({F::XmmRegister,2},0,4))==0xFFFFFFFF,"scalar comparison never acquires unavailable upper96");
}
void protocols(NativeCmpLeFixture& backend){
 check(U(O::CmpLePs)==39&&U(O::CmpLeSs)==40,"stable comparison opcode values39/40");
 for(O op:{O::CmpLePs,O::CmpLeSs}){Case model(op,0x1F80,{},{ });std::vector<I> invalid;for(U width:{0u,2u,4u,8u,16u})if(width!=model.width){auto r=model.request;r.operand_kind=Kind::CapturedMemory;r.xmm_source=0;r.captured_operand.size=std::uint8_t(width);invalid.push_back(r);}for(U type=0;type<3;++type){auto r=model.request;if(type==0)r.logical_st_index=1;if(type==1)r.xmm_destination=8;if(type==2){r.operand_kind=Kind::CapturedMemory;r.captured_operand.size=std::uint8_t(model.width);}invalid.push_back(r);}for(auto r:invalid){Case c(op,0x1F80,{},{});Canned b;rejected([&]{(void)c.fp.prepare_instruction(r,b,c.flags);});check(b.calls==0&&c.inputs.reads.empty(),"bad request precedes every provider");}
  for(U csr:{0x1F00u,0x1E80u,0x11F80u}){Case c(op,csr,{},{});auto before=backend.executions;rejected([&]{(void)c.fp.prepare_instruction(c.request,backend,c.flags);});check(backend.executions==before&&c.inputs.reads.size()==1,"unmasked/unsupported controls refused before XMM capture or host scratch restore");}
  for(U cause:{4u,8u,0x10u,0x20u}){Case c(op,0x1F80,{},{});Canned b;b.value=normal(c,{},0x1F80|cause);rejected([&]{(void)c.fp.prepare_instruction(c.request,b,c.flags);});}
  for(U n=0;n<model.width/4;++n){Case c(op,0x1F80,{},{});Canned b;V masks{0,0,0,0};masks[n]=0xFFFFFFFE;b.value=normal(c,masks,0x1F80);rejected([&]{(void)c.fp.prepare_instruction(c.request,b,c.flags);});}
  for(U variant=0;variant<7;++variant){Case c(op,0x1F80,{},{});Canned b;b.value=normal(c,{},0x1F80);if(variant==0)b.value.writes[0].captured.size=std::uint8_t(c.width==4?16u:4u);if(variant==1)b.value.writes[0].offset=4;if(variant==2)b.value.write_count=1;if(variant==3)b.value.conditions={1,1,0};if(variant==4)b.value.writes[1].captured=word(0x3F80);if(variant==5){b.value.unbound_environment_count=1;b.value.unbound_environment_fields[0]={F::X87Opcode,0};}if(variant==6)b.value.detected_x87_causes=std::uint16_t{1};rejected([&]{(void)c.fp.prepare_instruction(c.request,b,c.flags);});}
  for(U cause:{1u,2u}){const U csr=0x1F80&~(cause<<7);Case c(op,csr,{0x3F800000,2,3,4},{});Canned b;b.value.completion=fc::CandidateNativeFpCompletion::ExceptionDelivered;b.value.write_count=1;b.value.writes[0]={{F::Mxcsr,0},0,word(csr|cause)};b.value.delivery=fc::CandidateNativeFpDelivery{19,0,csr|cause,cause,c.request.origin,c.request.origin};auto t=c.fp.prepare_instruction(c.request,b,c.flags);c.fp.commit_instruction(t,c.flags);check(lane(c.fp.read_field({F::XmmRegister,2},0,4))==0x3F800000&&c.flags.read(0x8D5)==0x895,"protocol-only mapped #XM suppresses destination and integer flags");}
  Case stale(op,0x1F80,{},{});auto t=stale.fp.prepare_instruction(stale.request,backend,stale.flags);stale.flags.apply({1,1,0});rejected([&]{stale.fp.commit_instruction(t,stale.flags);});
  Case mutate(op,0x1F80,{},{});Canned b;b.value=normal(mutate,{},0x1F80);b.action=[&](const fc::CandidateNativeFpReadView& before){const auto changed=word(0x3F80);mutate.fp.write_field({F::Mxcsr,0},0,{changed.bytes.data(),4});check(lane(before.read_field({F::Mxcsr,0},0,4))==0x1F80,"retained snapshot resolves original lazy controls after provider changes live state");};rejected([&]{(void)mutate.fp.prepare_instruction(mutate.request,b,mutate.flags);});
 }
}
}
int main(){try{NativeCmpLeFixture backend;numerical(backend);protocols(backend);for(const auto& row:backend.executions)for(auto count:row)check(count>0,"all six exact predicate02 adapters executed");std::cout<<"CMPLEPS/CMPLESS native: "<<checks<<" checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"CMPLE after "<<checks<<": "<<e.what()<<'\n';return 1;}}
