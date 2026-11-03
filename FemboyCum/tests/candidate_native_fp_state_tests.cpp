#include "fc/candidate_native_fp.hpp"
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <memory>
#include <cstdlib>
#include <new>
#include <stdexcept>
#include <vector>

namespace allocation_fault {
bool tracking = false;
std::size_t count = 0;
std::size_t fail_at = static_cast<std::size_t>(-1);
void begin(std::size_t fail = static_cast<std::size_t>(-1)) { count=0; fail_at=fail; tracking=true; }
std::size_t end() { tracking=false; return count; }
}
void* operator new(std::size_t size) {
    if (allocation_fault::tracking && allocation_fault::count++ == allocation_fault::fail_at) {
        allocation_fault::tracking=false; throw std::bad_alloc();
    }
    if (void* p=std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* pointer) noexcept { std::free(pointer); }
void operator delete(void* pointer, std::size_t) noexcept { std::free(pointer); }
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete[](void* pointer) noexcept { std::free(pointer); }
void operator delete[](void* pointer, std::size_t) noexcept { std::free(pointer); }

namespace {
using namespace fc;
using U = std::uint32_t;
using W = std::uint64_t;
using Field = CandidateNativeFpField;
using Key = CandidateNativeFpFieldKey;
using Bytes = CandidateNativeFpBytes;
using Op = CandidateNativeFpOpcode;
using Completion = CandidateNativeFpCompletion;
using Writeback = CandidateNativeFpWriteback;
using Destination = CandidateNativeFpResultDestination;
using Reg = CandidateNativeRegister;
constexpr Key cw{Field::X87ControlWord, 0}, sw{Field::X87StatusWord, 0}, tag{Field::X87TagWord, 0};
constexpr Key mxcsr{Field::Mxcsr, 0}, ip{Field::X87InstructionPointer, 0};
constexpr U all_flags = 0x8D5;
int checks = 0;
void check(bool value, const char* why) {
    ++checks; if (!value) throw std::runtime_error(why);
}
template<class Fn> void rejected(Fn&& fn, const char* why) {
    bool did_throw = false;
    try { fn(); } catch (const UnsupportedCandidateNativeAbiPath&) { did_throw = true; }
    check(did_throw, why);
}
Bytes bytes(std::initializer_list<std::uint8_t> init) {
    Bytes b{}; b.size = static_cast<std::uint8_t>(init.size()); std::copy(init.begin(), init.end(), b.bytes.begin()); return b;
}
std::span<const std::uint8_t> span(const Bytes& b) { return {b.bytes.data(), b.size}; }
U word(const Bytes& b) {
    U result = 0; for (U i = 0; i < b.size && i < 4; ++i) result |= U(b.bytes[i]) << (i * 8); return result;
}
struct Request { W phase; Key key; U offset; U count; };
struct Inputs final : CandidateNativeFpInputs {
    std::vector<Request> calls;
    std::array<std::uint8_t, 16> scratch{};
    bool short_input = false;
    bool fail = false;
    std::span<const std::uint8_t> request(W phase, Key key, U offset, U count) {
        calls.push_back({phase, key, offset, count});
        if (fail) throw UnsupportedCandidateNativeAbiPath("authored missing FP input");
        for (U i = 0; i < count; ++i) scratch[i] = static_cast<std::uint8_t>(phase * 32 + static_cast<U>(key.field) * 3 + key.index + offset + i + 1);
        return {scratch.data(), count - (short_input && count ? 1U : 0U)};
    }
    std::span<const std::uint8_t> bytes_at_entry(Key key, U offset, U count) override { return request(0, key, offset, count); }
    std::span<const std::uint8_t> bytes_after_call(CandidateNativeCallPhase phase, Key key, U offset, U count) override { return request(phase.ordinal, key, offset, count); }
};
struct Storage final : CandidateStorageEffects {
    std::vector<std::uint8_t> data = std::vector<std::uint8_t>(0x10000, 0xA5);
    bool reject_write = false;
    std::size_t reads = 0, writes = 0;
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        if (token > data.size() || count > data.size() - token) throw UnsupportedCandidateNativeAbiPath("authored missing backing");
        return {data.data() + token, count};
    }
    std::span<const std::uint8_t> read_bytes(U token, U count) override { ++reads; return bind_bytes(token, count); }
    void write_bytes(U token, std::span<const std::uint8_t> value) override {
        ++writes;
        if (reject_write) throw UnsupportedCandidateNativeAbiPath("authored missing destination");
        auto to = bind_bytes(token, static_cast<U>(value.size())); std::copy(value.begin(), value.end(), to.begin());
    }
    U allocate_41da7b7c(U) override { throw UnsupportedCandidateNativeAbiPath("no allocation in state tests"); }
    void copy_4200c9a0(U, U, U) override { throw UnsupportedCandidateNativeAbiPath("no copy primitive in state tests"); }
    void dispose_41da7be5(U, U) override { throw UnsupportedCandidateNativeAbiPath("no disposal in state tests"); }
    void dispose_aligned_41da7bf3(U, U, U) override { throw UnsupportedCandidateNativeAbiPath("no aligned disposal in state tests"); }
};
struct AbiInputs final : CandidateNativeAbiInputs {
    std::array<std::uint8_t, 32> scratch{};
    std::vector<std::pair<W, Reg>> regs;
    std::vector<W> stacks;
    std::span<const std::uint8_t> stack_bytes_after_call(CandidateNativeCallPhase phase, U, U count) override {
        stacks.push_back(phase.ordinal);
        if (count > scratch.size()) throw UnsupportedCandidateNativeAbiPath("authored stack snapshot too short");
        std::fill(scratch.begin(), scratch.end(), static_cast<std::uint8_t>(phase.ordinal)); return {scratch.data(), count};
    }
    U register_after_call(CandidateNativeCallPhase phase, Reg reg) override {
        regs.emplace_back(phase.ordinal, reg);
        if (reg == Reg::Esp) return 0x3000 + static_cast<U>(phase.ordinal) * 0x100;
        return 0xB0000000 + static_cast<U>(phase.ordinal) * 0x100 + static_cast<U>(reg);
    }
    U exception_chain_head_at_entry() override { return 0x1200; }
    U exception_chain_head_after_call(CandidateNativeCallPhase phase) override { return 0x9000 + static_cast<U>(phase.ordinal); }
};
struct Fixture {
    Storage storage;
    AbiInputs abi_inputs;
    Inputs inputs;
    CandidateNativeAbiState cpu;
    CandidateNativeFpState fp;
    CandidateNativeConditionState conditions;
    Fixture() : cpu(storage, {0, 0x10000, "authored all reached CPU-stack storage"}, abi_inputs, 71), fp(inputs, 71), conditions(71) {
        for (U i = 0; i < 8; ++i) cpu.define_register(static_cast<Reg>(i), 0xA000 + i);
        cpu.define_register(Reg::Esp, 0x2000);
    }
};
CandidateNativeFpInstruction instruction(Op op) {
    CandidateNativeFpInstruction i{}; i.opcode = op; i.origin.evidence_instruction = 0x4204494F;
    i.operand_kind = CandidateNativeFpOperandKind::None; return i;
}
CandidateNativeFpInstructionEffects advanced() {
    CandidateNativeFpInstructionEffects e{}; e.completion = Completion::Advanced; return e;
}
struct Backend final : CandidateNativeFpInstructionBackend {
    std::function<CandidateNativeFpInstructionEffects(const CandidateNativeFpInstruction&, const CandidateNativeFpReadView&)> action;
    int calls = 0;
    CandidateNativeFpInstructionEffects prepare_instruction(const CandidateNativeFpInstruction& i, const CandidateNativeFpReadView& before) override {
        ++calls; return action(i, before);
    }
};
void store_effect(CandidateNativeFpInstructionEffects& e, Bytes b, Destination destination = Destination::MemoryOperand) {
    e.writeback = Writeback::Produced; e.result_destination = destination; e.result = b;
}
void write_effect(CandidateNativeFpInstructionEffects& e, Key key, Bytes b, U offset = 0) {
    e.writes[e.write_count++] = {key, offset, b};
}
void fields_and_laziness() {
    Inputs inputs; CandidateNativeFpState fp(inputs, 11);
    check(inputs.calls.empty(), "construction acquired an unused FP field");
    const auto low = bytes({0x3F}); fp.write_field(cw, 0, span(low));
    check(inputs.calls.empty(), "source write read old FP destination");
    check(word(fp.read_field(cw, 0, 2)) == 0x023F, "partial CW write did not preserve deferred high byte");
    check(inputs.calls.size() == 1 && inputs.calls[0].offset == 1 && inputs.calls[0].count == 1, "partial CW read acquired wrong run");
    check(word(fp.read_field(cw, 0, 2)) == 0x023F && inputs.calls.size() == 1, "FP materialization was not cached");
    check(fp.read_field(cw, 2, 0).size == 0 && inputs.calls.size() == 1, "empty FP read queried data");
    const Key xmm0{Field::XmmRegister, 0}, xmm1{Field::XmmRegister, 1};
    fp.copy_field(xmm1, 4, xmm0, 2, 8);
    check(inputs.calls.size() == 1, "MOV metadata copy materialized source");
    const auto replacement = bytes({0xFA, 0xFB}); fp.write_field(xmm0, 4, span(replacement));
    const auto copy = fp.read_field(xmm1, 4, 8);
    check(copy.bytes[2] != 0xFA && copy.bytes[3] != 0xFB, "deferred copy referred to a later mutable source slot");
    check(inputs.calls.back().key == xmm0 && inputs.calls.back().offset == 2 && inputs.calls.back().count == 8, "copied deferred lane acquired wrong original field");
    const auto before = inputs.calls.size(); (void)fp.read_field(xmm0, 2, 8);
    check(inputs.calls.size() == before, "shared deferred copies re-queried captured lane bytes");
    const auto snapshot = fp.snapshot_view();
    const auto original = snapshot->read_field(cw, 0, 2);
    const auto changed = bytes({0x7F, 0x1B}); fp.write_field(cw, 0, span(changed));
    check(word(snapshot->read_field(cw, 0, 2)) == word(original), "known snapshot changed with source assignment");
    check(word(fp.read_field(cw, 0, 2)) == 0x1B7F, "known CW source assignment lost bytes");
    const Key raw{Field::X87PhysicalRegister, 7};
    const auto raw80 = bytes({0x34,0x12,0,0,0,0,0,0x80,0xFF,0x7F});
    const auto raw_before = inputs.calls.size(); fp.write_field(raw, 0, span(raw80));
    check(fp.read_field(raw, 0, 10).bytes == raw80.bytes, "raw80 field was converted or padded");
    check(inputs.calls.size() == raw_before, "raw80 source write acquired tags/status");
    fp.unbind_environment_field(ip);
    rejected([&] { (void)fp.read_field(ip, 0, 4); }, "unbound actual FP origin silently fell back");
    rejected([&] { fp.unbind_environment_field(sw); }, "numeric/status field accepted unbinding");
    rejected([&] { (void)fp.read_field({Field::XmmRegister, 8}, 0, 1); }, "invalid XMM index accepted");
    rejected([&] { (void)fp.read_field({Field::X87ControlWord, 1}, 0, 1); }, "scalar FP field accepted physical index");
    rejected([&] { (void)fp.read_field(cw, 1, 2); }, "field overrun accepted");
    rejected([&] { fp.copy_field(xmm1, 15, xmm0, 0, 2); }, "copy overrun accepted");
    const auto sequence = bytes({1,2,3,4,5,6}); fp.write_field(xmm0, 0, span(sequence));
    fp.copy_field(xmm0, 2, xmm0, 0, 6);
    const auto overlap = fp.read_field(xmm0, 0, 8);
    check(overlap.bytes[0] == 1 && overlap.bytes[2] == 1 && overlap.bytes[7] == 6, "overlap metadata copy was not captured before write");
    Inputs short_inputs; short_inputs.short_input = true; CandidateNativeFpState short_fp(short_inputs, 12);
    rejected([&] { (void)short_fp.read_field(tag, 0, 2); }, "short actual FP input was zero-padded");
    short_inputs.short_input = false;
    check(short_fp.read_field(tag, 0, 2).size == 2 && short_inputs.calls.size() == 2, "short input falsely marked partial run known");
    std::unique_ptr<CandidateNativeFpReadView> expired;
    { CandidateNativeFpState owner(inputs, 13); owner.write_field(cw, 0, span(changed)); expired = owner.snapshot_view(); }
    rejected([&] { (void)expired->read_field(cw, 0, 2); }, "known snapshot survived expired invocation unchecked");
}
void tickets_and_joint_commit() {
    Fixture f;
    const auto initial = bytes({0,0}); f.fp.write_field(sw, 0, span(initial)); f.conditions.apply({all_flags, 1, 0});
    Backend backend;
    backend.action = [&](const auto&, const auto& before) {
        check(word(before.read_field(sw, 0, 2)) == 0, "backend saw wrong supplied FP state");
        auto e = advanced(); write_effect(e, sw, bytes({0x20,0x40})); e.conditions = {all_flags, 0x40, 0}; return e;
    };
    auto op = instruction(Op::Ucomisd); op.operand_kind = CandidateNativeFpOperandKind::XmmRegister;
    auto prepared = f.fp.prepare_instruction(op, backend, f.conditions);
    check(word(f.fp.read_field(sw, 0, 2)) == 0 && f.conditions.read(all_flags) == 1, "prepare applied FP/conditions before commit");
    check(prepared.completion() == Completion::Advanced && prepared.writeback() == Writeback::None, "prepared metadata changed");
    allocation_fault::begin(0); f.fp.commit_instruction(prepared, f.conditions);
    check(allocation_fault::end()==0,"joint FP/condition commit allocated after output exposure");
    check(word(f.fp.read_field(sw, 0, 2)) == 0x4020 && f.conditions.read(all_flags) == 0x40, "joint commit did not apply both states");
    rejected([&] { f.fp.commit_instruction(prepared, f.conditions); }, "double commit accepted");
    rejected([&] { (void)prepared.condition_writes(); }, "committed output accessor accepted");
    Backend noop; noop.action = [](const auto&, const auto& before) { (void)before.read_field({Field::XmmRegister, 6}, 2, 5); return advanced(); };
    auto waiting = f.fp.prepare_instruction(instruction(Op::Wait), noop, f.conditions);
    (void)f.fp.read_field({Field::XmmRegister, 6}, 0, 9);
    check(waiting.completion() == Completion::Advanced, "lazy materialization advanced semantic generation");
    f.fp.commit_instruction(waiting, f.conditions);
    auto stale_fp = f.fp.prepare_instruction(instruction(Op::Wait), noop, f.conditions);
    const auto new_cw = bytes({0x3F,0x1B}); f.fp.write_field(cw, 0, span(new_cw));
    rejected([&] { (void)stale_fp.result_bytes(); }, "FP write did not stale old output ticket");
    rejected([&] { f.fp.commit_instruction(stale_fp, f.conditions); }, "FP-stale commit accepted");
    auto stale_flags = f.fp.prepare_instruction(instruction(Op::Wait), noop, f.conditions);
    f.conditions.apply({1,1,0});
    rejected([&] { f.fp.commit_instruction(stale_flags, f.conditions); }, "condition-stale commit accepted");
    auto foreign = f.fp.prepare_instruction(instruction(Op::Wait), noop, f.conditions);
    Inputs other_inputs; CandidateNativeFpState other_fp(other_inputs, 71); CandidateNativeConditionState other_conditions(71);
    rejected([&] { other_fp.commit_instruction(foreign, f.conditions); }, "foreign FP owner accepted ticket");
    rejected([&] { f.fp.commit_instruction(foreign, other_conditions); }, "foreign conditions owner accepted ticket");
    f.fp.commit_instruction(foreign, f.conditions);
    auto move_from = f.fp.prepare_instruction(instruction(Op::Wait), noop, f.conditions);
    auto moved = std::move(move_from);
    rejected([&] { (void)move_from.completion(); }, "moved ticket accepted accessor");
    f.fp.commit_instruction(moved, f.conditions);
    std::unique_ptr<CandidateNativePreparedFpInstruction> expired;
    { CandidateNativeFpState owner(other_inputs, 88); CandidateNativeConditionState flags(88);
      expired = std::make_unique<CandidateNativePreparedFpInstruction>(owner.prepare_instruction(instruction(Op::Wait), noop, flags)); }
    rejected([&] { (void)expired->completion(); }, "expired output ticket accessed dead owner");
    f.conditions.apply({0,0,0x10});
    rejected([&] { (void)f.conditions.read(0x10); }, "undefined AF fabricated a condition bit");
    rejected([&] { f.conditions.apply({1,0,1}); }, "overlapping known/undefined masks accepted");
    rejected([&] { f.conditions.apply({2,2,0}); }, "non-six-bit condition update accepted");
    rejected([&] { (void)f.conditions.read(2); }, "unsupported condition consumer accepted");
}
void produced_store_and_validation() {
    Fixture f;
    f.fp.write_field(tag, 0, span(bytes({0xFC,0xFF})));
    f.fp.write_field({Field::X87PhysicalRegister,0}, 0, span(bytes({0,0,0,0,0,0,0,0x80,0xFF,0x7F})));
    Backend store;
    store.action = [](const auto& i, const auto& before) {
        check(i.opcode == Op::Fstp32, "FSTP32 reached a different opcode backend");
        check(before.read_field({Field::X87PhysicalRegister,0},0,10).size == 10, "FSTP32 did not consume direct raw80 state");
        auto e = advanced(); store_effect(e, bytes({0x34,0x12,0xC0,0x7F})); write_effect(e, tag, bytes({0xFF,0xFF})); return e;
    };
    auto ticket = f.fp.prepare_instruction(instruction(Op::Fstp32), store, f.conditions);
    check(ticket.result_bytes().size == 4 && word(ticket.result_bytes()) == 0x7FC01234, "FSTP32 prepared bytes changed");
    f.storage.reject_write = true;
    rejected([&] { f.cpu.storage().write_bytes(0x2200, span(ticket.result_bytes())); }, "authored missing destination did not fail");
    check(word(f.fp.read_field(tag,0,2)) == 0xFFFC, "failed destination invented an x87 pop");
    check(ticket.completion() == Completion::Advanced, "backing failure incorrectly consumed ticket");
    f.storage.reject_write = false; f.cpu.storage().write_bytes(0x2200, span(ticket.result_bytes())); f.fp.commit_instruction(ticket,f.conditions);
    check(word(f.fp.read_field(tag,0,2)) == 0xFFFF && f.storage.data[0x2202] == 0xC0, "store-before-pop order lost output or commit");
    Backend suppressed; suppressed.action = [](const auto&, const auto&) { auto e = advanced(); e.writeback = Writeback::Suppressed; e.result_destination = Destination::MemoryOperand; e.pending_x87_causes_after = std::uint16_t{1}; return e; };
    auto absent = f.fp.prepare_instruction(instruction(Op::Fstp32), suppressed, f.conditions);
    check(absent.result_bytes().size == 0 && absent.writeback() == Writeback::Suppressed, "suppressed result fabricated zero bytes");
    f.fp.commit_instruction(absent, f.conditions);
    check(word(f.fp.read_field(tag,0,2)) == 0xFFFF, "suppressed instruction invented a pop delta");
    const std::array<std::pair<Op,U>,5> stores{{{Op::Stmxcsr,4},{Op::Fnstcw,2},{Op::FnstswAx,2},{Op::Fst64,8},{Op::Fstp64,8}}};
    for (const auto [opcode,width] : stores) {
        Backend b; b.action = [=](const auto&,const auto&) { auto e = advanced(); Bytes result{}; result.size=static_cast<std::uint8_t>(width); store_effect(e,result,opcode==Op::FnstswAx?Destination::LowAx:Destination::MemoryOperand); return e; };
        auto t=f.fp.prepare_instruction(instruction(opcode),b,f.conditions); check(t.result_bytes().size==width,"valid native store width rejected"); f.fp.commit_instruction(t,f.conditions);
    }
    const auto assert_bad = [&](const std::function<void(CandidateNativeFpInstructionEffects&)>& change, Op opcode = Op::Wait) {
        Backend b; b.action = [&](const auto&,const auto&) { auto e=advanced(); change(e); return e; };
        auto i=instruction(opcode); if(opcode==Op::Ucomisd) i.operand_kind=CandidateNativeFpOperandKind::XmmRegister;
        rejected([&] { (void)f.fp.prepare_instruction(i,b,f.conditions); }, "malformed FP backend effect accepted");
    };
    assert_bad([](auto& e){e.completion=Completion::Unspecified;});
    assert_bad([](auto& e){e.write_count=13;});
    assert_bad([](auto& e){write_effect(e,cw,bytes({1,2}));write_effect(e,cw,bytes({3}),1);});
    assert_bad([](auto& e){e.unbound_environment_fields[0]=sw;e.unbound_environment_count=1;});
    assert_bad([](auto& e){write_effect(e,ip,bytes({1}));e.unbound_environment_fields[0]=ip;e.unbound_environment_count=1;});
    assert_bad([](auto& e){e.conditions={1,1,0};});
    assert_bad([](auto& e){e.conditions={all_flags,0x800,0};},Op::Ucomisd);
    assert_bad([](auto& e){store_effect(e,bytes({1,2,3}));},Op::Fstp32);
    assert_bad([](auto&){},Op::Fstp32);
    assert_bad([](auto& e){e.writeback=Writeback::Suppressed;e.result=bytes({0});},Op::Fstp32);
    assert_bad([](auto& e){e.delivery=CandidateNativeFpDelivery{};});
    assert_bad([](auto& e){e.completion=Completion::ExceptionDelivered;});
    Backend no_backend; no_backend.action=[](const auto&,const auto&){return advanced();};
    auto missing=instruction(Op::Fld64);
    rejected([&]{(void)f.fp.prepare_instruction(missing,no_backend,f.conditions);},"FLD accepted missing captured memory");
    check(no_backend.calls==0,"invalid operand reached instruction backend");
}
void pending_then_later_delivery() {
    Fixture f;
    auto parent=f.cpu.begin_call(0x42048A1B,5); f.cpu.push_word(f.cpu.reg(Reg::Ebp)); f.cpu.reg(Reg::Ebp)=f.cpu.reg(Reg::Esp);
    Backend set; set.action=[](const auto& i,const auto&){ auto e=advanced(); write_effect(e,cw,i.captured_operand);write_effect(e,sw,bytes({0x81,0})); e.pending_x87_causes_after=std::uint16_t{1};return e;};
    auto fldcw=instruction(Op::Fldcw);fldcw.captured_operand=bytes({0x3F,0x1B});fldcw.operand_kind=CandidateNativeFpOperandKind::CapturedMemory;
    auto changed=f.fp.prepare_instruction(fldcw,set,f.conditions);check(changed.completion()==Completion::Advanced,"pending control load delivered prematurely");f.fp.commit_instruction(changed,f.conditions);
    const auto queries=f.inputs.calls.size();
    f.cpu.reg(Reg::Eax)=0xFFFF1B3F;f.cpu.reg(Reg::Esp)=f.cpu.reg(Reg::Ebp);f.cpu.reg(Reg::Ebp)=f.cpu.pop_word();f.cpu.return_from_closed(parent.return_eip,0);
    check(f.cpu.reg(Reg::Esp).read()==0x2000 && f.cpu.reg(Reg::Eax).read()==0xFFFF1B3F,"pending FP cause blocked integer epilogue");
    check(f.inputs.calls.size()==queries && word(f.fp.read_field(sw,0,2))==0x81,"integer return changed pending FP state");
    Backend waiting; waiting.action=[](const auto& i,const auto& before){check(word(before.read_field(sw,0,2))==0x81,"WAIT did not see earlier pending cause");auto e=advanced();e.completion=Completion::ExceptionDelivered;write_effect(e,sw,bytes({0x81,0x80}));CandidateNativeFpDelivery d{};d.native_vector=16;d.unmasked_causes=1;d.delivery_origin=i.origin;auto detect=i.origin;detect.evidence_instruction=0x42044956;d.detection_origin=detect;e.delivery=d;return e;};
    auto wait=instruction(Op::Wait);wait.origin.evidence_instruction=0x42048A29;
    auto delivered=f.fp.prepare_instruction(wait,waiting,f.conditions);
    check(delivered.completion()==Completion::ExceptionDelivered && delivered.result_bytes().size==0,"delivery exposed a normal FP result");
    check(delivered.delivery()->detection_origin->evidence_instruction!=delivered.delivery()->delivery_origin.evidence_instruction,"pending detection collapsed into delivery origin");
    f.fp.commit_instruction(delivered,f.conditions);check(word(f.fp.read_field(sw,0,2))==0x8081,"delivery status was not committed");
}
void opaque_nesting_and_poison() {
    Fixture f;f.conditions.apply({all_flags,0x40,0});
    const auto a=f.cpu.begin_call(0x420301D0,5);CandidateNativeOpaqueFpCall outer(a,f.cpu,f.fp,f.conditions);
    check(f.inputs.calls.empty() && f.abi_inputs.regs.empty(),"opaque registration eagerly acquired CPU/FP data");
    check(outer.context().entry_gp.read_register(Reg::Eax)==0xA005,"reporter entry GP was not captured");
    const auto pre_a=f.fp.snapshot_view();
    f.cpu.reg(Reg::Esp)=0x2400;const auto b=f.cpu.begin_call(0x42048AE0,5);CandidateNativeOpaqueFpCall inner(b,f.cpu,f.fp,f.conditions);
    rejected([&]{(void)outer.context();},"non-current nested reporter context accepted");
    inner.complete();
    auto returned_b=f.cpu.reg(Reg::Eax);auto fp_b=f.fp.snapshot_view();
    check(f.inputs.calls.empty() && f.abi_inputs.regs.empty(),"opaque completion eagerly acquired returned CPU/FP data");
    outer.complete();
    const auto a_cw=f.fp.read_field(cw,0,2);check(f.inputs.calls.back().phase==1,"outer completion incorrectly lost to greater nested ordinal");
    const auto b_cw=fp_b->read_field(cw,0,2);check(f.inputs.calls.back().phase==2 && word(a_cw)!=word(b_cw),"retained nested FP phase followed later outer slots");
    check(returned_b.read()==0xB0000205 && f.abi_inputs.regs.back().first==2,"delayed nested GP snapshot lost its phase");
    check(f.cpu.reg(Reg::Eax).read()==0xB0000105 && f.abi_inputs.regs.back().first==1,"current GP did not use outer returned phase");
    (void)pre_a->read_field(cw,0,2);check(f.inputs.calls.back().phase==0,"retained entry FP view fell back to current phase");
    rejected([&]{(void)f.conditions.read(0x40);},"opaque return guessed preserved flags");
    const auto old_ret=f.cpu.read_stack_bytes(a.entry_esp,4);check(old_ret[0]==1 && f.abi_inputs.stacks.back()==1,"opaque old CALL cell was retained or same-RET checked");
    const auto c=f.cpu.begin_call(0x420301E0,5);check(c.phase.ordinal==3 && c.pre_call_esp==0x3100,"next call did not use actual outer ESP/next ordinal");
    {
        CandidateNativeOpaqueFpCall abandoned(c,f.cpu,f.fp,f.conditions);
        const auto data=bytes({0xF1,0xF2});abandoned.context().native.storage.write_bytes(0x2700,span(data));
    }
    check(f.storage.data[0x2700]==0xF1,"failed reporter rolled back backing writes");
    rejected([&]{(void)f.cpu.reg(Reg::Esp).read();},"abandoned guard left CPU usable");
    rejected([&]{(void)f.fp.read_field(cw,0,2);},"abandoned guard left FP usable");
    rejected([&]{(void)f.conditions.read(0);},"abandoned guard left conditions usable");
    rejected([&]{(void)fp_b->read_field(cw,0,2);},"failed invocation left known/deferred snapshot usable");
    Fixture nonlifo;const auto p=nonlifo.cpu.begin_call(0x420301D0,5);CandidateNativeOpaqueFpCall first(p,nonlifo.cpu,nonlifo.fp,nonlifo.conditions);
    const auto q=nonlifo.cpu.begin_call(0x42048AE0,5);CandidateNativeOpaqueFpCall second(q,nonlifo.cpu,nonlifo.fp,nonlifo.conditions);
    rejected([&]{first.complete();},"non-LIFO outer completion accepted");
    rejected([&]{(void)nonlifo.fp.read_field(cw,0,2);},"failed nested completion did not poison FP");
    rejected([&]{(void)nonlifo.cpu.reg(Reg::Esp).read();},"failed nested completion did not poison CPU");
    Fixture foreign;Inputs other;CandidateNativeFpState foreign_fp(other,72);const auto foreign_call=foreign.cpu.begin_call(0x420301D0,5);
    rejected([&]{CandidateNativeOpaqueFpCall bad(foreign_call,foreign.cpu,foreign_fp,foreign.conditions);},"foreign registration accepted");
    rejected([&]{(void)foreign.cpu.reg(Reg::Esp).read();},"partial registration left CPU usable");
    rejected([&]{(void)foreign_fp.read_field(cw,0,2);},"partial registration left FP usable");
    rejected([&]{(void)foreign.conditions.read(0);},"partial registration left conditions usable");
    Fixture cond_foreign;CandidateNativeConditionState bad_conditions(72);const auto cond_call=cond_foreign.cpu.begin_call(0x420301D0,5);
    rejected([&]{CandidateNativeOpaqueFpCall bad(cond_call,cond_foreign.cpu,cond_foreign.fp,bad_conditions);},"foreign conditions registration accepted after FP registration");
    rejected([&]{(void)cond_foreign.fp.read_field(cw,0,2);},"later registration failure did not poison already registered FP");
    Fixture wrong;auto wrong_call=wrong.cpu.begin_call(0x420301D0,5);wrong_call.return_eip^=1;
    rejected([&]{CandidateNativeOpaqueFpCall bad(wrong_call,wrong.cpu,wrong.fp,wrong.conditions);},"forged CPU call identity accepted");
    rejected([&]{(void)wrong.fp.read_field(cw,0,2);},"CPU validation failure did not poison FP");
    // A coordinator may be destroyed after its CPU object without dereferencing
    // the expired CPU; FP/conditions still become unusable.
    Storage backing;AbiInputs abi;Inputs input;CandidateNativeFpState fp(input,90);CandidateNativeConditionState condition(90);
    auto cpu=std::make_unique<CandidateNativeAbiState>(backing,CandidateNativeStackBounds{0,0x10000,"authored extent"},abi,90);
    cpu->define_register(Reg::Esp,0x2000);const auto expired_call=cpu->begin_call(0x420301D0,5);auto guard=std::make_unique<CandidateNativeOpaqueFpCall>(expired_call,*cpu,fp,condition);cpu.reset();
    rejected([&]{(void)guard->context();},"context dereferenced expired CPU invocation");guard.reset();
    rejected([&]{(void)fp.read_field(cw,0,2);},"expired CPU guard destruction left FP usable");
}
void allocation_failures_are_coordinated() {
    std::size_t completion_allocations=0;
    {
        Fixture f;const auto call=f.cpu.begin_call(0x420301D0,5);CandidateNativeOpaqueFpCall guard(call,f.cpu,f.fp,f.conditions);
        allocation_fault::begin();guard.complete();completion_allocations=allocation_fault::end();
    }
    check(completion_allocations>0,"completion allocation sweep had no allocation sites");
    for(std::size_t fail=0;fail<completion_allocations;++fail) {
        Fixture f;const auto call=f.cpu.begin_call(0x420301D0,5);CandidateNativeOpaqueFpCall guard(call,f.cpu,f.fp,f.conditions);
        const auto prefix=bytes({0xA7,0x39});guard.context().native.storage.write_bytes(0x2800,span(prefix));
        bool bad_alloc=false;allocation_fault::begin(fail);
        try {guard.complete();}catch(const std::bad_alloc&){bad_alloc=true;}
        allocation_fault::end();
        check(bad_alloc,"completion failed to reach recorded allocation site");
        check(f.storage.data[0x2800]==0xA7 && f.storage.data[0x2801]==0x39,"partial completion rolled back reporter backing prefix");
        rejected([&]{(void)f.cpu.reg(Reg::Esp).read();},"allocation failure left CPU partially usable");
        rejected([&]{(void)f.fp.read_field(cw,0,2);},"allocation failure left FP partially usable");
        rejected([&]{(void)f.conditions.read(0);},"allocation failure left conditions partially usable");
    }
    std::size_t registration_allocations=0;
    {
        Fixture f;const auto call=f.cpu.begin_call(0x420301D0,5);std::optional<CandidateNativeOpaqueFpCall> guard;
        allocation_fault::begin();guard.emplace(call,f.cpu,f.fp,f.conditions);registration_allocations=allocation_fault::end();guard->complete();
    }
    check(registration_allocations>0,"registration allocation sweep had no allocation sites");
    for(std::size_t fail=0;fail<registration_allocations;++fail) {
        Fixture f;const auto call=f.cpu.begin_call(0x420301D0,5);std::optional<CandidateNativeOpaqueFpCall> guard;
        bool bad_alloc=false;allocation_fault::begin(fail);
        try {guard.emplace(call,f.cpu,f.fp,f.conditions);}catch(const std::bad_alloc&){bad_alloc=true;}
        allocation_fault::end();
        check(bad_alloc,"registration failed to reach recorded allocation site");
        rejected([&]{(void)f.cpu.reg(Reg::Esp).read();},"registration allocation failure left CPU usable");
        rejected([&]{(void)f.fp.read_field(cw,0,2);},"registration allocation failure left FP usable");
        rejected([&]{(void)f.conditions.read(0);},"registration allocation failure left conditions usable");
    }
    std::cout << "allocation sites checked: registration=" << registration_allocations << ", completion=" << completion_allocations << '\n';
}
} // namespace
int main() {
    try {
        fields_and_laziness();tickets_and_joint_commit();produced_store_and_validation();pending_then_later_delivery();opaque_nesting_and_poison();allocation_failures_are_coordinated();
        std::cout << "candidate_native_fp_state_tests: " << checks << " checks passed\n";return 0;
    } catch(const std::exception& e) {std::cerr << "candidate_native_fp_state_tests failed after " << checks << " checks: " << e.what() << '\n';return 1;}
}
