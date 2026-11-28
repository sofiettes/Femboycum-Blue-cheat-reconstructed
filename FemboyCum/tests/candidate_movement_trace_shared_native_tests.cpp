#include "fc/candidate_movement_trace_shared_native.hpp"
#include "fc/candidate_entry_collection.hpp"
#include "fc/wrapper_instruction_operands.hpp"
#include "fc/runtime_math_fixture_fp.hpp"
#include "scalar_five_fixture_fp.hpp"
#include "native_mulps_fixture.hpp"
#include "native_packed_add_sub_fixture.hpp"
#include "ucomiss_fixture_fp.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>
#include <xmmintrin.h>
namespace movement_trace_fixture {
using U=std::uint32_t;using W=std::uint64_t;using R=fc::CandidateNativeRegister;
using Entry=fc::CandidateNativePrimitiveEntry;using View=fc::CandidateNativeFpReadView;
using F=fc::CandidateNativeFpField;using Key=fc::CandidateNativeFpFieldKey;
std::size_t checks{};std::set<U> rows;
struct Failure:std::runtime_error{explicit Failure(const char* s="authored growth failure"):std::runtime_error(s){}};
void check(bool b,const char* why){++checks;if(!b)throw Failure(why);}
template<class Fn>void rejected(Fn fn,const char* why){bool hit=false;try{fn();}catch(const Failure&){hit=true;}catch(const fc::UnsupportedCandidateNativeAbiPath&){hit=true;}check(hit,why);}
std::array<std::uint8_t,4> bytes(U x){return{std::uint8_t(x),std::uint8_t(x>>8),std::uint8_t(x>>16),std::uint8_t(x>>24)};}
U word(std::span<const std::uint8_t> b){if(b.size()!=4)throw Failure("short fixture DWORD");return U(b[0])|(U(b[1])<<8)|(U(b[2])<<16)|(U(b[3])<<24);}
struct Memory:fc::CandidateStorageEffects {
 std::map<U,std::vector<std::uint8_t>> regions;std::map<U,U> reads,writes;std::optional<U> failed,short_at,missing;U prefix{};std::function<void(U,U)> before_read;
 void map(U a,U n,std::uint8_t x=0){if(!regions.emplace(a,std::vector<std::uint8_t>(n,x)).second)throw Failure("duplicate map");}
 std::span<std::uint8_t> raw(U a,U n){auto i=regions.upper_bound(a);if(i==regions.begin())throw Failure("unmapped bytes");--i;if(W(a)+n>W(i->first)+i->second.size())throw Failure("short region");return std::span(i->second).subspan(a-i->first,n);}
 std::span<std::uint8_t> bind_bytes(U,U)override{throw Failure("legacy binding forbidden");}
 std::span<const std::uint8_t> read_bytes(U a,U n)override{++reads[a];if(before_read)before_read(a,n);if(missing&&W(a)<=*missing&&*missing<W(a)+n)throw Failure("missing reached byte");const auto b=raw(a,n);return short_at==a?b.first(n-1):b;}
 void write_bytes(U a,std::span<const std::uint8_t> b)override{++writes[a];auto dst=raw(a,U(b.size()));for(U n=0;n<b.size();++n){if(failed==a&&n==prefix)throw Failure("partial source write");dst[n]=b[n];}}
 U allocate_41da7b7c(U)override{throw Failure("typed allocator forbidden");}void copy_4200c9a0(U,U,U)override{throw Failure("typed copy forbidden");}void dispose_41da7be5(U,U)override{throw Failure("typed free forbidden");}void dispose_aligned_41da7bf3(U,U,U)override{throw Failure("typed aligned free forbidden");}
 void put(U a,U x){const auto b=bytes(x);std::memcpy(raw(a,4).data(),b.data(),4);}U peek(U a){return word(raw(a,4));}
};
struct Phase{std::array<std::optional<U>,8> gp;std::vector<std::uint8_t> stack;U fs{},site{};};
struct Inputs:fc::CandidateNativeAbiInputs {
 std::optional<U> missing_stack;
 std::map<W,Phase> phases;std::vector<std::array<U,2>> reads;
 U register_after_call(fc::CandidateNativeCallPhase p,R r)override{auto& v=phases.at(p.ordinal);reads.push_back({v.site,U(r)});if(!v.gp[U(r)])throw Failure("missing current returned GP");return *v.gp[U(r)];}
 std::span<const std::uint8_t> stack_bytes_after_call(fc::CandidateNativeCallPhase p,U a,U n)override{if(a<0x1000||W(a)+n>0x10000||(missing_stack&&W(a)<=*missing_stack&&*missing_stack<W(a)+n))throw Failure("stack envelope");return std::span(phases.at(p.ordinal).stack).subspan(a-0x1000,n);}
 U exception_chain_head_at_entry()override{throw Failure("unused entry FS0");}U exception_chain_head_after_call(fc::CandidateNativeCallPhase p)override{return phases.at(p.ordinal).fs;}
};

using Op=fc::CandidateNativeFpOpcode;using Request=fc::CandidateNativeFpInstruction;using Bytes=fc::CandidateNativeFpBytes;
Bytes raw_word(U value){Bytes b{};b.size=4;for(U n=0;n<4;++n)b.bytes[n]=std::uint8_t(value>>(n*8));return b;}
struct FpPhase{std::array<std::array<std::uint8_t,16>,8> xmm{};U csr{};bool available=true;};
struct FpInputs:fc::CandidateNativeFpInputs {
 U csr=0x1F80,entry_xmm_reads{},entry_x87_reads{};std::map<W,FpPhase> phases;std::array<std::uint8_t,4> scratch{};
 std::span<const std::uint8_t> control(U value,U o,U n){if(o+n>4)throw Failure("short MXCSR");scratch=bytes(value);return{scratch.data()+o,n};}
 std::span<const std::uint8_t> bytes_at_entry(Key k,U o,U n)override{if(k.field==F::Mxcsr)return control(csr,o,n);if(k.field==F::XmmRegister)++entry_xmm_reads;else ++entry_x87_reads;throw Failure("unused incoming SIMD/x87 data acquired");}
 std::span<const std::uint8_t> bytes_after_call(fc::CandidateNativeCallPhase p,Key k,U o,U n)override{const auto& v=phases.at(p.ordinal);if(!v.available)throw Failure("unavailable actual returned FP");if(k.field==F::Mxcsr)return control(v.csr,o,n);if(k.field!=F::XmmRegister||k.index>=8||o+n>16)throw Failure("unexpected returned FP read");return{v.xmm[k.index].data()+o,n};}
};
// Authored single UCOMISD m64 adapter. It consumes exactly low64, admits only
// host-supported masked controls, and restores the saved host MXCSR. The
// original trace or engine code never executes.
struct Ucomisd8 final:fc::CandidateNativeFpInstructionBackend {
 U executions{};bool restored{};
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& i,const View& before)override{
  if(i.opcode!=Op::Ucomisd||i.operand_kind!=fc::CandidateNativeFpOperandKind::CapturedMemory||i.captured_operand.size!=8||i.xmm_destination>=8||i.xmm_source||i.logical_st_index)throw Failure("UCOMISD8 canonical instruction required");
  const auto control=before.read_field({F::Mxcsr,0},0,4);const U csr=word({control.bytes.data(),control.size});if((csr&0x1F80)!=0x1F80)throw Failure("unmasked UCOMISD is outside authored host binding");alignas(16)std::array<std::uint8_t,512> image{};auto* mask_image=image.data();__asm{mov eax,mask_image} __asm{fxsave [eax]} U mask=U(image[28])|(U(image[29])<<8)|(U(image[30])<<16)|(U(image[31])<<24);if(!mask)mask=0xFFBF;if(csr&~mask)throw Failure("unsupported host control");
  const auto left=before.read_field({F::XmmRegister,i.xmm_destination},0,8);const auto* lp=left.bytes.data();const auto* rp=i.captured_operand.bytes.data();const U host=_mm_getcsr();U condition{},status{};_mm_setcsr(csr);
  __asm{mov eax,lp} __asm{movq xmm0,qword ptr [eax]} __asm{mov eax,rp} __asm{ucomisd xmm0,qword ptr [eax]} __asm{pushfd} __asm{pop eax} __asm{mov condition,eax} __asm{stmxcsr status}
  _mm_setcsr(host);restored=_mm_getcsr()==host;++executions;fc::CandidateNativeFpInstructionEffects e{};e.completion=fc::CandidateNativeFpCompletion::Advanced;e.conditions={0x8D5,condition&0x8D5,0};e.writes[0]={{F::Mxcsr,0},0,raw_word(status)};e.write_count=1;return e;
 }
};
struct Numeric final:fc::CandidateNativeFpInstructionBackend {
 fc::RuntimeMathFixtureFp ordinary;fc::fixtures::ScalarFiveFixtureFp scalar;NativeMulpsFixture mul;NativePackedAddSubFixture packed;fc::fixtures::UcomissFixtureFp compare;Ucomisd8 wide;
 std::vector<Request> requests;U throw_site{};std::function<void(const Request&)> observer;
 fc::CandidateNativeFpInstructionEffects prepare_instruction(const Request& i,const View& v)override{requests.push_back(i);if(observer)observer(i);if(throw_site==i.origin.evidence_instruction)throw Failure("authored numeric preparation failure");if(i.opcode==Op::Ucomisd)return wide.prepare_instruction(i,v);if(i.opcode==Op::Ucomiss)return compare.prepare_instruction(i,v);if(i.opcode==Op::Addss||i.opcode==Op::Subss)return scalar.prepare_instruction(i,v);if(i.opcode==Op::Addps||i.opcode==Op::Subps)return packed.prepare_instruction(i,v);if(i.opcode==Op::Mulps)return mul.prepare_instruction(i,v);return ordinary.prepare_instruction(i,v);}
};
struct Common:fc::CandidateEntryCollectionEffects {
 U calls{};fc::CandidateCollectionCallFrame frame_for_call(U,U,U)override{throw Failure("synthetic frame forbidden");}U thread_epoch(U)override{throw Failure("unused TLS");}U peb_object()override{++calls;return 0x60000;}
 U actor_index_virtual28(U)override{throw Failure();}U integer_virtual34(U)override{throw Failure();}U float_virtual30_return_bits(U)override{throw Failure();}U context_41343b20(U)override{throw Failure();}U history_index_413341e0(U,U)override{throw Failure();}U history_4135f0e0(U,U)override{throw Failure();}U fallback_414f2d80_eax()override{throw Failure();}void format_41bc0660(U,U,U,U)override{throw Failure();}void fill_4200cf20(U,std::uint8_t,U)override{throw Failure();}
};
struct Operands:fc::WrapperInstructionOperands{U calls{},token=0x50000;bool missing{};U instruction_operand_word(U a)override{++calls;check(a==0x4146B288,"source consumes exact surviving runtime interface operand");if(missing)throw Failure("missing runtime operand");return token;}};
U bits(float x){return std::bit_cast<U>(x);}
U flags_add(U a,U b){const U out=a+b;U parity=0;for(U v=out&255;v;v>>=1)parity^=v&1;return(W(a)+b>0xFFFFFFFFu?1u:0u)|((~(a^b)&(a^out)&0x80000000u)?0x800u:0u)|(out==0?0x40u:0u)|((out&0x80000000u)?0x80u:0u)|((a^b^out)&0x10u)|(parity?0u:4u);}
struct Case;
struct Effects:fc::CandidateMovementTraceSharedNativeEffects{Case& c;explicit Effects(Case& c):c(c){}void engine_virtual14_from_target(const Entry&,const View&,U,U)override;};
void traced(const fc::CandidateNativeCallBoundary&,fc::CandidateNativeAbiState&,fc::CandidateNativeFpState&,fc::CandidateNativeConditionState&,fc::CandidateMovementTraceSharedNativeComponents&);
struct Case {
 static constexpr U owner=0x20000,start=0x30000,end=0x31000,out=0x32000,cookie=0xC37A519D;
 Memory m;Inputs inputs;FpInputs fpin;fc::CandidateNativeAbiState cpu;fc::CandidateNativeFpState fp;fc::CandidateNativeConditionState flags;Common common;Operands operands;Numeric numeric;Effects effects;fc::CandidateMovementTraceSharedNativeComponents c;fc::CandidateNativeCallBoundary parent;
 U q,bp,frame,calls{},last_phase{},mask=0x12345678,table=0x51000,target=0xE17C0014;bool trace,fail{},verify_ray=true;std::vector<std::uint8_t> actual_ray;std::function<void(const Entry&,Phase&,FpPhase&)> on_return;std::function<void(const Entry&)> on_engine;
 Case(bool trace,U q=0x6000):cpu(m,{0x1000,0x10000,"authored trace aligned and redirected stack"},inputs,132),fp(fpin,132),flags(132),effects(*this),c{common,effects,operands,numeric},q(q),bp(q-24),frame(((q-36)&~15u)-0x70),trace(trace){
  m.map(0x1000,0xF000,0xA5);m.map(owner,0x1000);m.map(start,0x100);m.map(end,0x100);m.map(out,0x100,0xCC);m.map(0x50000,0x100);m.map(0x51000,0x100);m.map(0x60000,0x1000);m.map(0x4205A000,0x1000);m.map(0x4206D000,0x1000);m.map(0x42260000,0x3000);
  for(U n=0;n<8;++n)cpu.define_register(R(n),0x11111111u*(n+1));cpu.define_register(R::Ecx,owner);cpu.define_register(R::Esp,q-16);m.put(q-16,start);m.put(q-12,end);m.put(q-8,0x12345678);m.put(q-4,out);parent=cpu.begin_call(0x4146B723,5);m.put(0x42262700,cookie);m.put(0x600A8,0x20);m.put(0x50000,table);m.put(table+0x14,target);
  constexpr std::array<float,3> a{1,2,3},b{5,8,11},low{-2,-4,-6},high{4,8,10};for(U n=0;n<3;++n){m.put(start+n*4,bits(a[n]));m.put(end+n*4,bits(b[n]));m.put(owner+0xC+n*4,bits(low[n]));m.put(owner+0x18+n*4,bits(high[n]));}m.put(0x4205A518,0x3F000000);m.put(0x4205A530,0xBF000000);for(U n=0;n<4;++n){m.put(0x4205A520+n*4,n<2?0x3F000000:0);m.put(0x4206D060+n*4,n<2?0xBF000000:0);}m.put(0x4206D050,0xA0B5ED8D);m.put(0x4206D054,0x3EB0C6F7);flags.apply({0x8D5,0x895,0});m.reads.clear();m.writes.clear();
 }
 void run(){if(trace)traced(parent,cpu,fp,flags,c);else fc::trace_candidate_movement_4146b100_with_abi_ordinary(parent,cpu,fp,flags,c);}
 void normal(){check(cpu.reg(R::Esp).read()==q&&cpu.reg(R::Esi).read()==0x22222222&&cpu.reg(R::Edi).read()==0x33333333&&cpu.reg(R::Ebx).read()==0x11111111&&cpu.reg(R::Ebp).read()==0x44444444,"trace restores four physical saves and its own RET16");check(cpu.reg(R::Eax).read()==0xA1B2C3D4&&flags.read(0x8D5)==0x44,"trace returns actual engine EAX and direct cookie CMP flags");check(calls==1&&operands.calls==1&&common.calls==1&&m.peek(out)==0xFEED0123,"trace issues exactly one actual native engine effect");check(fpin.entry_xmm_reads==0&&fpin.entry_x87_reads==0,"trace acquires no unused incoming SIMD or x87 data");check(numeric.wide.executions==1&&numeric.wide.restored&&numeric.packed.last_host_restored&&numeric.mul.last_host_restored,"authored one-instruction numerical bindings restore saved host controls");}
};
U arg(const Entry& e,U n){return word(e.stack_bytes(e.native().call.entry_esp+4+n*4,4));}
void put(const Entry& e,U a,U x){const auto b=bytes(x);e.native().storage.write_bytes(a,b);}
void Effects::engine_virtual14_from_target(const Entry& e,const View& before,U table,U target){++c.calls;const auto b=e.native().call;check(b.instruction==0x4146B2C2&&b.return_eip==0x4146B2C5&&word(e.stack_bytes(b.entry_esp,4))==0x4146B2C5,"trace virtual retains exact three-byte CALL and source return word");check(table==c.table&&target==c.target&&e.reg(R::Ecx).read()==0x50000,"trace passes exact captured interface table/target");check(arg(e,0)==c.frame+0x10&&arg(e,1)==c.mask&&arg(e,2)==Case::owner+0xF8&&arg(e,3)==Case::out,"engine consumes physical Ray/mask/context-filter/output formals");check(c.flags.read(0x8D5)==flags_add(Case::owner,0xF8),"CALL preserves literal last source ADD flags");const auto ray=e.stack_bytes(arg(e,0),72);c.actual_ray.assign(ray.begin(),ray.end());
 if(c.verify_ray){const std::array<std::array<U,3>,4> expected{{{0x40000000,0x40800000,0x40A00000},{0x40800000,0x40C00000,0x41000000},{0xBF800000,0xC0000000,0xC0000000},{0x40400000,0x40C00000,0x41000000}}};for(U vec=0;vec<4;++vec){for(U lane=0;lane<3;++lane)check(word(ray.subspan(vec*16+lane*4,4))==expected[vec][lane],"native Ray values match independent analytic start/delta/offset/extents");for(U n=12;n<16;++n)check(ray[vec*16+n]==0xA5,"native vector padding remains supplied backing");}check(word(ray.subspan(64,4))==0&&ray[68]==0&&ray[69]==1&&ray[70]==0xA5&&ray[71]==0xA5,"native Ray pointer/flag bytes preserve untouched trailing padding");}
 if(c.on_engine)c.on_engine(e);if(c.fail){put(e,Case::out,0xBAD0BAD0);throw Failure("actual engine failure");}put(e,arg(e,3),0xFEED0123);Phase p;for(U n=0;n<8;++n)p.gp[n]=e.reg(R(n)).read();p.gp[U(R::Esp)]=b.entry_esp+20;p.gp[U(R::Eax)]=0xA1B2C3D4;p.fs=0xFACE1234;p.site=b.instruction;FpPhase f;for(U n=0;n<8;++n){const auto v=before.read_field({F::XmmRegister,std::uint8_t(n)},0,16);std::copy_n(v.bytes.begin(),16,f.xmm[n].begin());}const auto csr=before.read_field({F::Mxcsr,0},0,4);f.csr=word({csr.bytes.data(),csr.size});for(U n=0;n<4;++n)f.xmm[7][n]=std::uint8_t(0xD0123456u>>(n*8));if(c.on_return)c.on_return(e,p,f);p.stack=c.m.regions.at(0x1000);c.inputs.phases.emplace(b.phase.ordinal,std::move(p));c.fpin.phases.emplace(b.phase.ordinal,std::move(f));c.last_phase=U(b.phase.ordinal);
}
}
#define FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE(va,cpu,fp,flags) (::movement_trace_fixture::rows.insert(va),(void)(cpu),(void)(fp),(void)(flags))
#define trace_candidate_movement_4146b100_with_abi_ordinary movement_trace_shared_traced
#include "../src/candidate_movement_trace_shared_native.cpp"
#undef trace_candidate_movement_4146b100_with_abi_ordinary
#undef FC_MOVEMENT_TRACE_SHARED_NATIVE_TRACE
namespace movement_trace_fixture {
void traced(const fc::CandidateNativeCallBoundary& b,fc::CandidateNativeAbiState& c,fc::CandidateNativeFpState& f,fc::CandidateNativeConditionState& s,fc::CandidateMovementTraceSharedNativeComponents& p){fc::movement_trace_shared_traced(b,c,f,s,p);}
void paths(bool trace){
 for(U mask:{0u,1u,0x80000000u,0xFFFFFFFFu}){Case c(trace);c.mask=mask;c.m.put(c.q-8,mask);c.run();c.normal();check(c.calls==1,"physical mask preserves all32 native bits");}
 for(U extra:{1u,3u}){Case c(trace);for(U n=0;n<3;++n){c.m.put(Case::start+extra+n*4,bits(float(n+1)));c.m.put(Case::end+extra+n*4,bits(float(5+n*3)));}c.m.put(c.q-16,Case::start+extra);c.m.put(c.q-12,Case::end+extra);c.run();c.normal();check(c.calls==1,"native scalar/pair pointees allow unaligned byte addresses");}
 for(U site:{0x4205A520u,0x4206D060u}){Case c(trace);c.m.put(site+8,0x7F801234);c.run();c.normal();const auto mx=c.fp.read_field({F::Mxcsr,0},0,4);check((word({mx.bytes.data(),4})&1)!=0,"packed high signaling-NaN lane contributes invalid status despite low-only Ray stores");}
 for(U high:{0x3B000000u,0x3B800000u}){Case c(trace);c.verify_ray=false;for(U n=0;n<3;++n){c.m.put(Case::owner+0xC+n*4,0);c.m.put(Case::owner+0x18+n*4,n?0:high);}c.run();c.normal();check(c.actual_ray[68]==U(high==0x3B000000u),"exact power-of-two extents fall on independently known sides of double1e-6 threshold");}
 {Case c(trace);U preserved{};c.numeric.observer=[&](const Request& i){check(!i.origin.virtual_instruction&&!i.origin.code_selector&&!i.origin.data_selector&&!i.origin.x87_opcode,"SSE requests do not invent x87 execution metadata");if(i.origin.evidence_instruction==0x4146B12D){check(c.flags.read(0x8C5)==0x80,"first SSE arithmetic retains literal cookie-XOR defined flags");rejected([&]{(void)c.flags.read(0x10);},"logical AF remains undefined across SSE preparation");++preserved;}if(i.origin.evidence_instruction==0x4146B1D5){check(c.flags.read(0x8D5)==0&&c.m.raw(c.frame+0x55,1)[0]==1,"scalar/packed arithmetic preserves UCOMISS flags through native SETNE");check(i.captured_operand.size==8&&i.origin.memory_token==0x4206D050u,"UCOMISD request consumes exactly native eight-byte threshold");++preserved;}};c.run();c.normal();check(preserved==2,"both independently observed integer flag prefixes reached");}

 for(U residue=0;residue<16;++residue){Case c(trace,0x6000+residue);const U host=_mm_getcsr();c.run();c.normal();check(_mm_getcsr()==host&&(c.frame&15)==0&&c.m.peek(c.frame+0x68)==(Case::cookie^c.bp),"native alignment/cookie and host control survive each caller residue");check(c.cpu.exception_chain_head()==0xFACE1234,"trace retains actual returned FS0 without an invented restoration");const auto fp=c.fp.read_field({F::XmmRegister,7},0,4);check(word({fp.bytes.data(),4})==0xD0123456,"source cookie preserves actual returned FP phase");}
 for(U rounding:{0u,0x2000u,0x4000u,0x6000u})for(U denorm:{0u,0x40u,0x8000u,0x8040u}){Case c(trace);c.fpin.csr=0x1F80|rounding|denorm;c.run();c.normal();const auto v=c.fp.read_field({F::Mxcsr,0},0,4);check((word({v.bytes.data(),4})&0xE040)==(rounding|denorm),"actual authored rounding/DAZ/FTZ controls survive native arithmetic and engine return");}
 {Case c(trace);c.verify_ray=false;c.m.put(c.q-12,Case::start);c.run();c.normal();check(c.actual_ray[69]==0&&word(std::span(c.actual_ray).subspan(16,4))==0,"equal start/end sets native not-swept flag and zero delta");}
 for(U special:{0x7FC01234u,0x7F801234u}){Case c(trace);c.verify_ray=false;c.m.put(Case::end,special);c.run();c.normal();check(c.actual_ray[69]==0,"unordered delta sum follows actual UCOMISS ZF and clears SETNE");const auto csr=c.fp.read_field({F::Mxcsr,0},0,4);if((special&0x400000)==0)check((word({csr.bytes.data(),4})&1)!=0,"masked signaling NaN retains literal invalid sticky status");}
 {Case c(trace);c.verify_ray=false;for(U n=0;n<3;++n){c.m.put(Case::owner+0xC+n*4,0);c.m.put(Case::owner+0x18+n*4,0);}c.run();c.normal();check(c.actual_ray[68]==1,"zero extents follow widened squared-length comparison against exact double threshold");}
 {Case c(trace);c.verify_ray=false;c.m.put(Case::owner+0x18,0x7FC01234);c.run();c.normal();check(c.actual_ray[68]==1,"unordered extents follow actual UCOMISD carry and set native is-ray byte");}
 for(bool call_alias:{false,true}){Case c(trace);c.table=c.frame-(call_alias?0x28u:0x24u);c.target=call_alias?0xA5A5A5A5u:c.frame+0x10;c.m.put(0x50000,c.table);c.run();c.normal();check(c.calls==1,"implicit target is captured after argument PUSH aliases and before CALL word alias");}
}
void current(bool trace){
 {Case c(trace);c.on_return=[](const Entry&,Phase& p,FpPhase&){for(R r:{R::Eax,R::Ebx,R::Ecx,R::Edx,R::Esi,R::Edi})p.gp[U(r)].reset();};c.run();check(c.cpu.reg(R::Esp).read()==c.q&&c.flags.read(0x8D5)==0x44,"unused returned GP remains lazy through actual cookie and physical epilogue");for(const auto& r:c.inputs.reads)check(r[1]!=U(R::Eax)&&r[1]!=U(R::Ebx)&&r[1]!=U(R::Ecx)&&r[1]!=U(R::Edx)&&r[1]!=U(R::Esi)&&r[1]!=U(R::Edi),"source never requests unrelated actual returned words");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){put(e,0x7068,Case::cookie^c.bp);p.gp[U(R::Esp)]=0x7000;};c.run();c.normal();check(c.inputs.phases.at(c.last_phase).gp[U(R::Esp)]==0x7000u,"cookie consumes current returned ESP while LEA uses independent current EBP");}
 {Case c(trace);c.on_return=[&](const Entry& e,Phase& p,FpPhase&){constexpr U next=0x7400;put(e,next-12,0x11223344);put(e,next-8,0x22334455);put(e,next-4,0x33445566);put(e,next,0x44556677);put(e,next+4,c.parent.return_eip);put(e,c.frame+0x68,Case::cookie^next);p.gp[U(R::Ebp)]=next;};c.run();check(c.cpu.reg(R::Esp).read()==0x7418&&c.cpu.reg(R::Esi).read()==0x11223344&&c.cpu.reg(R::Edi).read()==0x22334455&&c.cpu.reg(R::Ebx).read()==0x33445566&&c.cpu.reg(R::Ebp).read()==0x44556677,"current EBP controls native cookie and four physical POPs/RET16");}
 {Case c(trace);c.on_return=[](const Entry&,Phase&,FpPhase& p){p.available=false;};c.run();check(c.cpu.reg(R::Esp).read()==c.q,"unconsumed returned FP is not acquired during integer epilogue");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"actual missing returned FP remains unavailable after source completion");}
}
void failures(bool trace){
 {Case c(trace);c.inputs.missing_stack=c.frame+0x68;rejected([&]{c.run();},"missing actual postengine cookie word rejects at current ESP");check(c.calls==1&&c.m.peek(Case::out)==0xFEED0123&&c.m.peek(c.frame-4)==Case::out,"missing cookie input retains engine output and issues no cookie CALL");}
 for(U at:{0x4205A52Fu,0x4206D06Fu}){Case c(trace);c.m.missing=at;rejected([&]{c.run();},"missing last packed operand byte is required despite low-only Ray publication");check(c.calls==0,"packed width failure remains before actual engine call");}

 {Case c(trace);c.m.put(0x600A8,0x21);rejected([&]{c.run();},"PEB checksum alternative rejects after real Ray/FP prefix");check(c.calls==0&&c.operands.calls==0&&c.m.peek(c.frame+0xC)==0x20&&c.m.peek(c.frame+0x10)==bits(2)&&c.flags.read(0x8D5)==0x95,"failed guard retains final Ray and folded literal without an engine call");}
 {Case c(trace);c.operands.missing=true;rejected([&]{c.run();},"missing interface operand rejects at exact native MOV");check(c.calls==0&&c.m.peek(c.frame+0xC)==0x20&&c.flags.read(0x8D5)==0x44,"operand failure retains successful guard and Ray prefix");}
 {Case c(trace);c.m.short_at=c.table+0x14;rejected([&]{c.run();},"short target DWORD rejects after four physical pushes");check(c.calls==0&&c.cpu.reg(R::Esp).read()==c.frame-16&&c.m.peek(c.frame-16)==c.frame+16,"implicit target failure precedes actual engine CALL word");}
 {Case c(trace);c.fail=true;rejected([&]{c.run();},"actual native engine failure escapes");check(c.m.peek(Case::out)==0xBAD0BAD0&&c.m.peek(c.frame-20)==0x4146B2C5,"failed engine retains checked output and actual CALL prefix");rejected([&]{(void)c.cpu.reg(R::Esp).read();},"failed engine poisons GP");rejected([&]{(void)c.fp.read_field({F::XmmRegister,0},0,4);},"failed engine poisons FP");rejected([&]{(void)c.flags.read(1);},"failed engine poisons conditions");}
 for(R missing:{R::Esp,R::Ebp}){Case c(trace);c.on_return=[&](const Entry&,Phase& p,FpPhase&){p.gp[U(missing)].reset();};rejected([&]{c.run();},"missing actual ESP/EBP rejects at source cookie without fallback");check(c.calls==1&&c.m.peek(Case::out)==0xFEED0123,"returned GP failure preserves actual engine output");}
 {Case c(trace);c.on_engine=[&](const Entry& e){put(e,c.frame+0x68,0);};rejected([&]{c.run();},"direct cookie source rejects actual changed saved word");check(c.calls==1&&c.m.peek(c.frame-4)==0x4146B2D0&&c.cpu.reg(R::Esp).read()==c.frame-4,"cookie rejection retains its own physical issued CALL prefix");}
 {Case c(trace);c.on_engine=[&](const Entry& e){put(e,c.bp+4,0xBAD0BAD0);};rejected([&]{c.run();},"corrupt actual RET word rejects after physical restores");check(c.cpu.reg(R::Esi).read()==0x22222222&&c.cpu.reg(R::Ebp).read()==0x44444444&&c.cpu.reg(R::Esp).read()==c.bp+4&&c.flags.read(0x8D5)==0x44,"RET failure retains complete POP/cookie prefix and no fabricated argument cleanup");}
 for(U address:{0x4205A518u,0x4205A520u,0x4206D050u,0x4206D060u}){Case c(trace);c.m.short_at=address;rejected([&]{c.run();},"each short exact-width numerical memory operand rejects without padding");check(c.calls==0&&c.operands.calls==0,"short arithmetic source precedes runtime/engine boundaries");}
 for(U offset:{0x68u,0x28u,0x10u,0x54u})for(U prefix=0;prefix<(offset==0x10?8u:offset==0x54?1u:4u);++prefix){Case c(trace);c.m.failed=c.frame+offset;c.m.prefix=prefix;rejected([&]{c.run();},"partial native scalar/vector/flag store retains completed byte prefix");const std::array<U,2> values=offset==0x68?std::array<U,2>{Case::cookie^c.bp,0}:offset==0x28?std::array<U,2>{bits(8),0}:offset==0x10?std::array<U,2>{bits(2),bits(4)}:std::array<U,2>{0,0};for(U n=0;n<(offset==0x10?8u:offset==0x54?1u:4u);++n){const auto v=bytes(values[n/4]);check(c.m.raw(c.frame+offset+n,1)[0]==(n<prefix?v[n%4]:0xA5),"independent prefix/new and untouched suffix match exact native store width");}check(c.calls==0,"partial source-store failure issues no later actual engine call");}
 {Case c(trace);c.numeric.throw_site=0x4146B12D;rejected([&]{c.run();},"numeric preparation failure preserves source memory prefix");check(c.m.peek(c.frame+0x68)==(Case::cookie^c.bp)&&c.m.peek(c.frame+0x28)==0xA5A5A5A5&&c.calls==0,"failed first SUBSS follows saved cookie and precedes delta store/engine");}
 {Case c(trace);auto b=c.parent;++b.phase.ordinal;rejected([&]{fc::trace_candidate_movement_4146b100_with_abi_ordinary(b,c.cpu,c.fp,c.flags,c.c);},"forged trace boundary rejects before prologue");check(c.m.writes.empty(),"forged entry writes no native source prefix");}
 {Case c(trace);c.run();rejected([&]{c.run();},"closed trace boundary cannot be reused");}
}
}
int main(){using namespace movement_trace_fixture;try{for(bool trace:{false,true}){paths(trace);current(trace);failures(trace);}check(rows.size()==132,"all132 selected Movement trace source rows reached");std::ofstream out("movement-trace-shared-native-coverage.txt");for(U a:rows)out<<std::hex<<a<<'\n';std::cout<<"shared movement trace: "<<checks<<" checks passed; "<<rows.size()<<" rows\n";return 0;}catch(const std::exception& e){std::cerr<<"shared movement trace after "<<checks<<": "<<e.what()<<'\n';return 1;}}
