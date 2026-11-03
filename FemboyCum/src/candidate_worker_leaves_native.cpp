#include "fc/candidate_worker_leaves_native.hpp"

#ifndef FC_WORKER_LEAF_SOURCE_TRACE
#define FC_WORKER_LEAF_SOURCE_TRACE(va) ((void)0)
#endif

namespace fc {
namespace {
using U=std::uint32_t;
using R=CandidateNativeRegister;
using Abi=CandidateNativeAbiState;
using Call=CandidateNativeCallBoundary;
U load(Abi& abi,U address,U width) {
    const auto bytes=abi.storage().read_bytes(address,width);
    if(bytes.size()!=width)
        throw UnsupportedCandidateNativeAbiPath("native worker leaf short operand");
    U value{};
    for(U i=0;i<width;++i)value|=U(bytes[i])<<(i*8u);
    return value;
}
void entered(const Call& call,Abi& abi) {
    (void)abi.primitive_context(call);
    if(abi.reg(R::Esp).read()!=call.entry_esp)
        throw UnsupportedCandidateNativeAbiPath("native worker leaf ESP differs from issued CALL");
}
} // namespace

void candidate_worker_condition_with_abi_ordinary(const Call& call,Abi& abi) {
    entered(call,abi);
    auto& ax=abi.reg(R::Eax);auto& cx=abi.reg(R::Ecx);auto& dx=abi.reg(R::Edx);
    bool carry{},zero{};
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2240u);cx=load(abi,0x424F639Cu,4);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2246u);carry=load(abi,cx.read()+0xC7Eu,1)<1u;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F224Du);dx=0xC7Du;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2252u);dx=dx.read()-U(carry);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2255u);ax.write_masked(0xFFu,1u);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2257u);zero=load(abi,cx.read()+dx.read(),1)==0;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F225Bu);if(zero)goto second_gate;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F225Du);abi.return_from_closed(call.return_eip,0);return;
second_gate:
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F225Eu);zero=load(abi,0x4223F42Cu,1)==0;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2265u);if(!zero)goto second_selection;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2267u);ax=load(abi,cx.read()+0xB48u,4);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F226Du);dx=load(abi,ax.read()+0x18Cu,1);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2274u);zero=load(abi,ax.read()+dx.read()*4u+0x184u,4)==2u;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F227Cu);if(!zero)goto false_result;
second_selection:
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F227Eu);carry=load(abi,cx.read()+0xB8Eu,1)<1u;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2285u);ax=0xB8Du;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F228Au);ax=ax.read()-U(carry);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F228Du);zero=load(abi,cx.read()+ax.read(),1)==0;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2291u);if(zero)goto false_result;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2293u);ax=load(abi,cx.read()+0xB48u,4);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F2299u);cx=load(abi,ax.read()+0x18Cu,1);
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F22A0u);zero=load(abi,ax.read()+cx.read()*4u+0x184u,4)==2u;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F22A8u);ax.write_masked(0xFFu,U(zero));
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F22ABu);abi.return_from_closed(call.return_eip,0);return;
false_result:
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F22ACu);ax=0u;
    FC_WORKER_LEAF_SOURCE_TRACE(0x414F22AEu);abi.return_from_closed(call.return_eip,0);return;
}

void candidate_actor_member_with_abi_ordinary(const Call& call,Abi& abi) {
    entered(call,abi);
    FC_WORKER_LEAF_SOURCE_TRACE(0x41B70930u);abi.reg(R::Eax)=load(abi,abi.reg(R::Ecx).read()+0x9960u,4);
    FC_WORKER_LEAF_SOURCE_TRACE(0x41B70936u);abi.return_from_closed(call.return_eip,0);
}
} // namespace fc
