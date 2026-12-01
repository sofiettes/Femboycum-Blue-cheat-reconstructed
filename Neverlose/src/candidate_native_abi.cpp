#include "fc/candidate_native_abi.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace fc {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
constexpr W address_limit = W(1) << 32;
constexpr std::size_t register_count = 8;
using Register = CandidateNativeRegister;
using Phase = CandidateNativeCallPhase;
using Call = CandidateNativeCallBoundary;
class CheckedStorage;

struct Core {
    CandidateStorageEffects& backing;
    CandidateNativeAbiInputs& inputs;
    CandidateNativeStackBounds bounds;
    std::string coverage_contract;
    W invocation, next_ordinal{};
    bool poisoned{};
    std::map<W, bool> known;
    std::optional<Phase> byte_phase, fs_phase;
    std::optional<U> fs_known;
    std::vector<Call> calls;
    std::unique_ptr<CheckedStorage> checked;
    std::shared_ptr<unsigned char> lifetime = std::make_shared<unsigned char>(static_cast<unsigned char>(0));
    Core(CandidateStorageEffects& b, CandidateNativeStackBounds e,
        CandidateNativeAbiInputs& i, W identity);
    ~Core();
    void alive() const {
        if (poisoned) throw UnsupportedCandidateNativeAbiPath("ABI state requires a newly acquired boundary after opaque failure");
    }
};

struct PendingRegister {
    CandidateNativeAbiInputs* inputs;
    Phase phase;
    Register reg;
    std::optional<U> captured;
    U read() {
        if (!captured) captured = inputs->register_after_call(phase, reg);
        return *captured;
    }
};

W end_of(U token, std::size_t count) {
    if (count > std::numeric_limits<U>::max() || W(token) + count > address_limit)
        throw UnsupportedCandidateNativeAbiPath("ABI byte access crosses the normal flat address domain");
    return W(token) + count;
}
void require_stack(Core& core, U token, std::size_t count) {
    if (count == 0) return;
    core.alive();
    const auto end = end_of(token, count);
    if (W(token) < core.bounds.begin || end > core.bounds.end)
        throw UnsupportedCandidateNativeAbiPath("actual CPU-stack access is outside its supplied coverage envelope");
}
auto split(Core& core, W address) {
    auto upper = core.known.upper_bound(address);
    if (upper == core.known.begin())
        throw UnsupportedCandidateNativeAbiPath("ABI interval map has no containing extent");
    const auto previous = std::prev(upper);
    return core.known.emplace(address, previous->second).first;
}
void mark_known(Core& core, W begin, W end) {
    begin = (std::max)(begin, core.bounds.begin);
    end = (std::min)(end, core.bounds.end);
    if (begin >= end) return;
    const auto right = split(core, end);
    const auto left = split(core, begin);
    core.known.erase(std::next(left), right);
    left->second = true;
    auto at = left;
    if (at != core.known.begin() && std::prev(at)->second == at->second) {
        const auto previous = std::prev(at);
        core.known.erase(at); at = previous;
    }
    const auto next = std::next(at);
    if (next != core.known.end() && next->first != core.bounds.end && next->second == at->second)
        core.known.erase(next);
}
std::span<const std::uint8_t> read_bytes(Core& core, U token, U count) {
    if (count == 0) return {};
    core.alive();
    const auto end = end_of(token, count);
    const auto lower = (std::max)(W(token), core.bounds.begin);
    const auto upper = (std::min)(end, core.bounds.end);
    std::vector<std::pair<W, W>> unknown;
    if (lower < upper && core.byte_phase) {
        auto at = std::prev(core.known.upper_bound(lower));
        while (at->first < upper) {
            const auto next = std::next(at);
            const auto run_begin = (std::max)(lower, at->first);
            const auto run_end = (std::min)(upper, next->first);
            if (!at->second && run_begin < run_end) unknown.emplace_back(run_begin, run_end);
            at = next;
        }
    }
    for (const auto [begin, finish] : unknown) {
        const auto amount = static_cast<U>(finish - begin);
        const auto actual = core.inputs.stack_bytes_after_call(*core.byte_phase, static_cast<U>(begin), amount);
        if (actual.size() != amount)
            throw UnsupportedCandidateNativeAbiPath("actual post-call ABI byte binding has the wrong extent");
        // A provider may refer into this same backing; capture the run before
        // materializing it so overlap cannot change the supplied input bytes.
        const std::vector<std::uint8_t> captured(actual.begin(), actual.end());
        core.backing.write_bytes(static_cast<U>(begin), captured);
        mark_known(core, begin, finish);
    }
    const auto bytes = core.backing.read_bytes(token, count);
    if (bytes.size() != count)
        throw UnsupportedCandidateNativeAbiPath("ABI backing directional read has the wrong extent");
    return bytes;
}
void write_bytes(Core& core, U token, std::span<const std::uint8_t> captured) {
    if (captured.empty()) return;
    core.alive();
    const auto end = end_of(token, captured.size());
    core.backing.write_bytes(token, captured);
    mark_known(core, token, end);
}

class CheckedStorage final : public CandidateStorageEffects {
    Core& core_;
public:
    explicit CheckedStorage(Core& core) : core_(core) {}
    std::span<std::uint8_t> bind_bytes(U token, U count) override {
        const auto bytes = fc::read_bytes(core_, token, count);
        return {const_cast<std::uint8_t*>(bytes.data()), bytes.size()};
    }
    std::span<const std::uint8_t> read_bytes(U token, U count) override {
        return fc::read_bytes(core_, token, count);
    }
    void write_bytes(U token, std::span<const std::uint8_t> captured) override {
        fc::write_bytes(core_, token, captured);
    }
    U allocate_41da7b7c(U) override {
        throw UnsupportedCandidateNativeAbiPath("actual allocation requires an explicit checked primitive call context");
    }
    void copy_4200c9a0(U, U, U) override {
        throw UnsupportedCandidateNativeAbiPath("actual copy requires an explicit checked primitive call context");
    }
    void dispose_41da7be5(U, U) override {
        throw UnsupportedCandidateNativeAbiPath("actual disposal requires an explicit checked primitive call context");
    }
    void dispose_aligned_41da7bf3(U, U, U) override {
        throw UnsupportedCandidateNativeAbiPath("actual aligned disposal requires an explicit checked primitive call context");
    }
};
Core::Core(CandidateStorageEffects& b, CandidateNativeStackBounds e,
    CandidateNativeAbiInputs& i, W identity)
    : backing(b), inputs(i), bounds(e), coverage_contract(e.coverage_contract), invocation(identity) {
    if (e.begin > e.end || e.end > address_limit)
        throw UnsupportedCandidateNativeAbiPath("invalid CPU-stack coverage envelope");
    if ((e.begin != 0 || e.end != address_limit) && coverage_contract.empty())
        throw UnsupportedCandidateNativeAbiPath("narrow CPU-stack envelope has no actual coverage contract");
    bounds.coverage_contract = coverage_contract;
    known.emplace(bounds.begin, true); known.emplace(bounds.end, true);
    checked = std::make_unique<CheckedStorage>(*this);
}
Core::~Core() { lifetime.reset(); }
bool same_call(const Call& a, const Call& b) {
    return a.phase == b.phase && a.instruction == b.instruction && a.return_eip == b.return_eip &&
        a.pre_call_esp == b.pre_call_esp && a.entry_esp == b.entry_esp;
}
void require_top(Core& core, const Call& call) {
    core.alive();
    if (core.calls.empty() || !same_call(core.calls.back(), call))
        throw UnsupportedCandidateNativeAbiPath("ABI call boundary is not the current issued invocation");
}
U decode(std::span<const std::uint8_t> bytes) {
    return U(bytes[0]) | U(bytes[1]) << 8 | U(bytes[2]) << 16 | U(bytes[3]) << 24;
}
std::array<std::uint8_t, 4> encode(U word) {
    return {static_cast<std::uint8_t>(word), static_cast<std::uint8_t>(word >> 8),
        static_cast<std::uint8_t>(word >> 16), static_cast<std::uint8_t>(word >> 24)};
}
std::size_t index(Register reg) { return static_cast<std::size_t>(reg); }
} // namespace

struct CandidateNativeDeferredWord::Impl {
    Core* owner;
    std::weak_ptr<unsigned char> lifetime;
    U known_bits{}, known_mask{};
    std::shared_ptr<PendingRegister> pending;
};
struct CandidateNativeAbiState::Impl {
    Core core;
    std::array<std::unique_ptr<CandidateNativeDeferredWord>, register_count> registers;
    Impl(CandidateStorageEffects& b, CandidateNativeStackBounds e,
        CandidateNativeAbiInputs& i, W identity) : core(b, e, i, identity) {}
};

UnsupportedCandidateNativeAbiPath::UnsupportedCandidateNativeAbiPath(const char* reason)
    : std::runtime_error(reason) {}
CandidateNativeDeferredWord::CandidateNativeDeferredWord(std::unique_ptr<Impl> value)
    : value_(std::move(value)) {}
CandidateNativeDeferredWord::~CandidateNativeDeferredWord() = default;
CandidateNativeDeferredWord::CandidateNativeDeferredWord(const CandidateNativeDeferredWord& source) {
    const auto lifetime = source.value_->lifetime.lock();
    if (!lifetime) throw UnsupportedCandidateNativeAbiPath("copied ABI word belongs to an expired invocation");
    source.value_->owner->alive();
    value_ = std::make_unique<Impl>(*source.value_);
}
U CandidateNativeDeferredWord::read() const { return read_masked(~U(0)); }
U CandidateNativeDeferredWord::read_masked(U mask) const {
    const auto lifetime = value_->lifetime.lock();
    if (!lifetime) throw UnsupportedCandidateNativeAbiPath("consumed ABI word belongs to an expired invocation");
    value_->owner->alive();
    const U known = value_->known_bits & mask;
    const U unknown = mask & ~value_->known_mask;
    if (unknown == 0) return known;
    const auto pending = value_->pending;
    if (pending)
        return known | (pending->read() & unknown);
    throw UnsupportedCandidateNativeAbiPath("consumed ABI register bits have no actual source input");
}
void CandidateNativeDeferredWord::write_masked(U mask, U captured) {
    const auto lifetime = value_->lifetime.lock();
    if (!lifetime) throw UnsupportedCandidateNativeAbiPath("assigned ABI word belongs to an expired invocation");
    value_->owner->alive();
    value_->known_bits = (value_->known_bits & ~mask) | (captured & mask);
    value_->known_mask |= mask;
    if (value_->known_mask == ~U(0)) value_->pending.reset();
}
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator=(U value) {
    const auto lifetime = value_->lifetime.lock();
    if (!lifetime) throw UnsupportedCandidateNativeAbiPath("assigned ABI word belongs to an expired invocation");
    value_->owner->alive(); value_->known_bits = value; value_->known_mask = ~U(0); value_->pending.reset(); return *this;
}
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator=(const CandidateNativeDeferredWord& source) {
    const auto lifetime = value_->lifetime.lock();
    const auto source_lifetime = source.value_->lifetime.lock();
    if (!lifetime || !source_lifetime)
        throw UnsupportedCandidateNativeAbiPath("source MOV uses an expired ABI invocation");
    value_->owner->alive();
    source.value_->owner->alive();
    if (value_->owner != source.value_->owner)
        throw UnsupportedCandidateNativeAbiPath("deferred source MOV crosses ABI invocations");
    value_->known_bits = source.value_->known_bits; value_->known_mask = source.value_->known_mask;
    value_->pending = source.value_->pending; return *this;
}
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator+=(U right) { return *this = read() + right; }
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator-=(U right) { return *this = read() - right; }
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator++() { return *this += 1; }
CandidateNativeDeferredWord& CandidateNativeDeferredWord::operator--() { return *this -= 1; }

CandidateNativeAbiState::CandidateNativeAbiState(CandidateStorageEffects& backing,
    CandidateNativeStackBounds bounds, CandidateNativeAbiInputs& inputs, W identity)
    : impl_(std::make_unique<Impl>(backing, bounds, inputs, identity)) {
    for (std::size_t i = 0; i < register_count; ++i) {
        auto value = std::make_unique<CandidateNativeDeferredWord::Impl>();
        value->owner = &impl_->core;
        value->lifetime = impl_->core.lifetime;
        impl_->registers[i].reset(new CandidateNativeDeferredWord(std::move(value)));
    }
}
CandidateNativeAbiState::~CandidateNativeAbiState() = default;
CandidateStorageEffects& CandidateNativeAbiState::storage() noexcept { return *impl_->core.checked; }
CandidateNativeDeferredWord& CandidateNativeAbiState::reg(Register reg) noexcept {
    const auto i = index(reg); if (i >= register_count) std::terminate(); return *impl_->registers[i];
}
void CandidateNativeAbiState::define_register(Register reg, U value) { this->reg(reg) = value; }
std::span<const std::uint8_t> CandidateNativeAbiState::read_stack_bytes(U token, U count) {
    require_stack(impl_->core, token, count); return storage().read_bytes(token, count);
}
void CandidateNativeAbiState::write_stack_bytes(U token, std::span<const std::uint8_t> value) {
    require_stack(impl_->core, token, value.size()); storage().write_bytes(token, value);
}
Call CandidateNativeAbiState::begin_call(U instruction, U size) {
    auto& core = impl_->core; core.alive();
    if (size == 0 || size > 15 || core.next_ordinal == std::numeric_limits<W>::max())
        throw UnsupportedCandidateNativeAbiPath("invalid source CALL identity");
    const auto esp = reg(Register::Esp).read();
    const Call call{{core.invocation, core.next_ordinal + 1}, instruction, instruction + size, esp, esp - 4};
    const auto captured = encode(call.return_eip);
    write_stack_bytes(call.entry_esp, captured);
    reg(Register::Esp) = call.entry_esp;
    core.next_ordinal = call.phase.ordinal;
    core.calls.push_back(call);
    return call;
}
// FC_CAPTURED_STACK_CALL_ADDITIVE_DEFINE_BEGIN
Call CandidateNativeAbiState::begin_call_with_captured_esp(U instruction, U size, U captured_esp) {
    auto& core = impl_->core; core.alive();
    if (size == 0 || size > 15 || core.next_ordinal == std::numeric_limits<W>::max())
        throw UnsupportedCandidateNativeAbiPath("invalid source CALL identity");
    const auto esp = captured_esp;
    require_stack(core, esp - 4, 4);
    const auto ordinal = core.next_ordinal;
    const auto depth = core.calls.size();
    const auto top = depth ? std::optional<Call>{core.calls.back()} : std::optional<Call>{};
    if (depth == core.calls.max_size())
        throw UnsupportedCandidateNativeAbiPath("source CALL registry is exhausted");
    core.calls.reserve(depth + 1);
    const Call call{{core.invocation, ordinal + 1}, instruction, instruction + size, esp, esp - 4};
    const auto captured = encode(call.return_eip);
    write_stack_bytes(call.entry_esp, captured);
    core.alive();
    if (core.next_ordinal != ordinal || core.calls.size() != depth ||
        (top && !same_call(core.calls.back(), *top)))
        throw UnsupportedCandidateNativeAbiPath("captured source CALL registry changed during checked write");
    reg(Register::Esp) = call.entry_esp;
    core.next_ordinal = call.phase.ordinal;
    core.calls.push_back(call);
    return call;
}
// FC_CAPTURED_STACK_CALL_ADDITIVE_DEFINE_END
CandidateNativePrimitiveCallContext CandidateNativeAbiState::primitive_context(const Call& call) {
    require_top(impl_->core, call); return {call, storage()};
}
void CandidateNativeAbiState::complete_opaque_call(const Call& call) {
    auto& core = impl_->core; require_top(core, call);
    try {
        std::array<std::shared_ptr<PendingRegister>, register_count> pending;
        for (std::size_t i = 0; i < register_count; ++i)
            pending[i] = std::make_shared<PendingRegister>(PendingRegister{&core.inputs, call.phase, static_cast<Register>(i), {}});
        std::map<W, bool> unknown{{core.bounds.begin, false}, {core.bounds.end, true}};
        core.known.swap(unknown); core.byte_phase = call.phase;
        for (std::size_t i = 0; i < register_count; ++i) {
            impl_->registers[i]->value_->known_bits = 0;
            impl_->registers[i]->value_->known_mask = 0;
            impl_->registers[i]->value_->pending = std::move(pending[i]);
        }
        core.fs_known.reset(); core.fs_phase = call.phase; core.calls.pop_back();
    } catch (...) { core.poisoned = true; throw; }
}
void CandidateNativeAbiState::fail_opaque_call(const Call&) noexcept { impl_->core.poisoned = true; }
void CandidateNativeAbiState::push_word(U captured) {
    const auto esp = reg(Register::Esp).read();
    const auto bytes = encode(captured);
    write_stack_bytes(esp - 4, bytes); reg(Register::Esp) = esp - 4;
}
// FC_CAPTURED_STACK_PUSH_ADDITIVE_DEFINE_BEGIN
void CandidateNativeAbiState::push_word_with_captured_esp(U captured_esp, U captured_value) {
    impl_->core.alive();
    const auto esp = captured_esp;
    auto& core = impl_->core;
    require_stack(core, esp - 4, 4);
    const auto ordinal = core.next_ordinal;
    const auto depth = core.calls.size();
    const auto top = depth ? std::optional<Call>{core.calls.back()} : std::optional<Call>{};
    const auto bytes = encode(captured_value);
    write_stack_bytes(esp - 4, bytes);
    core.alive();
    if (core.next_ordinal != ordinal || core.calls.size() != depth ||
        (top && !same_call(core.calls.back(), *top)))
        throw UnsupportedCandidateNativeAbiPath("captured source PUSH registry changed during checked write");
    reg(Register::Esp) = esp - 4;
}
// FC_CAPTURED_STACK_PUSH_ADDITIVE_DEFINE_END
U CandidateNativeAbiState::pop_word() {
    const auto esp = reg(Register::Esp).read();
    const auto value = decode(read_stack_bytes(esp, 4));
    reg(Register::Esp) = esp + 4; return value;
}
void CandidateNativeAbiState::return_from_closed(U expected, U arguments) {
    auto& core = impl_->core;
    const auto esp = reg(Register::Esp).read();
    const auto reached = decode(read_stack_bytes(esp, 4));
    if (reached != expected)
        throw UnsupportedCandidateNativeAbiPath("closed source RET leaves its proved ordinary continuation");
    if (!core.calls.empty() && core.calls.back().return_eip != expected)
        throw UnsupportedCandidateNativeAbiPath("closed source RET does not match its current issued call");
    reg(Register::Esp) = esp + 4 + arguments;
    if (!core.calls.empty()) core.calls.pop_back();
}
U CandidateNativeAbiState::exception_chain_head() {
    auto& core = impl_->core; core.alive();
    if (core.fs_known) return *core.fs_known;
    const auto captured_phase = core.fs_phase;
    const U captured = captured_phase ?
        core.inputs.exception_chain_head_after_call(*captured_phase) : core.inputs.exception_chain_head_at_entry();
    // A provider can synchronously install a different current FS0 word or
    // complete another opaque phase. Preserve that new metadata while this
    // reached read still returns its own captured reply. Only an unchanged,
    // still-unknown current source may cache the reply.
    if (!core.fs_known && core.fs_phase == captured_phase) core.fs_known = captured;
    return captured;
}
void CandidateNativeAbiState::define_exception_chain_head(U value) {
    auto& core = impl_->core; core.alive(); core.fs_known = value; core.fs_phase.reset();
}
CandidateNativePrimitiveEntry::CandidateNativePrimitiveEntry(const Call& call,
    CandidateNativeAbiState& abi)
    : native_(abi.primitive_context(call)), abi_(abi),
      eax_(abi.reg(Register::Eax)), ebx_(abi.reg(Register::Ebx)),
      ecx_(abi.reg(Register::Ecx)), edx_(abi.reg(Register::Edx)),
      esi_(abi.reg(Register::Esi)), edi_(abi.reg(Register::Edi)),
      ebp_(abi.reg(Register::Ebp)), esp_(abi.reg(Register::Esp)) {}
void CandidateNativePrimitiveEntry::require_live() const {
    // The held word validates owner lifetime and poison without acquiring ESP.
    // This check precedes every use of abi_ or its captured storage reference.
    (void)esp_.read_masked(0);
}
const CandidateNativePrimitiveCallContext& CandidateNativePrimitiveEntry::native() const {
    require_live(); return native_;
}
const CandidateNativeDeferredWord& CandidateNativePrimitiveEntry::reg(Register reg) const {
    require_live();
    switch (reg) {
    case Register::Eax: return eax_; case Register::Ebx: return ebx_;
    case Register::Ecx: return ecx_; case Register::Edx: return edx_;
    case Register::Esi: return esi_; case Register::Edi: return edi_;
    case Register::Ebp: return ebp_; case Register::Esp: return esp_;
    }
    throw UnsupportedCandidateNativeAbiPath("primitive entry requested an invalid GP register");
}
std::span<const std::uint8_t> CandidateNativePrimitiveEntry::stack_bytes(U token,U count) const {
    require_live(); return abi_.read_stack_bytes(token,count);
}
} // namespace fc
