#include "fc/runtime_math_trace.hpp"
#include "fc/runtime_math_helpers.hpp"

#include <bit>
#include <cstring>
#include <vector>

namespace fc {
namespace {
using U = std::uint32_t;
using W = std::uint64_t;
using R = CandidateNativeRegister;
using O = CandidateNativeFpOpcode;
constexpr U CF = 1, PF = 4, AF = 0x10, ZF = 0x40, SF = 0x80, OF = 0x800;
constexpr U arithmetic_flags = CF | PF | AF | ZF | SF | OF;
constexpr U logical_flags = arithmetic_flags & ~AF;

[[noreturn]] void unsupported(const char* message) { throw UnsupportedCandidateNativeAbiPath(message); }
CandidateNativeFpBytes captured(std::span<const std::uint8_t> bytes) {
    if (bytes.size() > 16) unsupported("math captured operand exceeds16 bytes");
    CandidateNativeFpBytes value{};
    value.size = static_cast<std::uint8_t>(bytes.size());
    std::memcpy(value.bytes.data(), bytes.data(), bytes.size());
    return value;
}
W decode(CandidateNativeFpBytes bytes) {
    if (bytes.size > 8) unsupported("math integer operand exceeds8 bytes");
    W value = 0;
    for (U i = 0; i < bytes.size; ++i) value |= W(bytes.bytes[i]) << (i * 8);
    return value;
}
CandidateNativeFpBytes encoded(W value, U size) {
    if (size > 8) unsupported("math integer output exceeds8 bytes");
    CandidateNativeFpBytes bytes{}; bytes.size = static_cast<std::uint8_t>(size);
    for (U i = 0; i < size; ++i) bytes.bytes[i] = static_cast<std::uint8_t>(value >> (i * 8));
    return bytes;
}
std::span<const std::uint8_t> span(const CandidateNativeFpBytes& bytes) {
    return {bytes.bytes.data(), bytes.size};
}

class MathSource {
public:
    MathSource(const CandidateNativeCallBoundary& call, CandidateNativeAbiState& cpu,
        CandidateNativeFpState& fp, CandidateNativeConditionState& flags,
        CandidateNativeFpInstructionBackend& instructions,
        CandidateNativeMathReporterEffects& reporters, RuntimeMathSourceTrace* trace,
        const RuntimeMathRoundNativeOrigins* round_origins = nullptr)
        : cpu(cpu), fp(fp), flags(flags), instructions(instructions), reporters(reporters), trace(trace), round_origins(round_origins) {
        (void)cpu.primitive_context(call); // exact currently issued source call
        if (g(R::Esp) != call.entry_esp) unsupported("math source entry ESP disagrees with its issued call");
        frames.push_back(call);
    }

    void run(U entry);
private:
    CandidateNativeAbiState& cpu;
    CandidateNativeFpState& fp;
    CandidateNativeConditionState& flags;
    CandidateNativeFpInstructionBackend& instructions;
    CandidateNativeMathReporterEffects& reporters;
    RuntimeMathSourceTrace* trace;
    const RuntimeMathRoundNativeOrigins* round_origins;
    std::vector<CandidateNativeCallBoundary> frames;

    U g(R reg) { return cpu.reg(reg).read(); }
    void set(R reg, U value) { cpu.define_register(reg, value); }
    void copy(R destination, R source) { cpu.reg(destination) = cpu.reg(source); }
    U part(R reg, U width = 32, U shift = 0) {
        const U mask = width == 32 ? 0xFFFFFFFFu : ((U(1) << width) - 1);
        return (cpu.reg(reg).read_masked(mask << shift) >> shift) & mask;
    }
    void put_part(R reg, U value, U width, U shift = 0) {
        const U mask = ((U(1) << width) - 1) << shift;
        cpu.reg(reg).write_masked(mask, (value << shift) & mask);
    }
    U address(R base, U offset = 0) { return g(base) + offset; }
    CandidateNativeFpBytes load(U token, U count, bool stack) {
        return captured(stack ? cpu.read_stack_bytes(token, count) : cpu.storage().read_bytes(token, count));
    }
    W memory(U token, U count, bool stack = true) { return decode(load(token, count, stack)); }
    void store(U token, CandidateNativeFpBytes value, bool stack = true) {
        if (stack) cpu.write_stack_bytes(token, span(value));
        else cpu.storage().write_bytes(token, span(value));
    }
    void store(U token, W value, U count) { store(token, encoded(value, count)); }

    void arithmetic(U left, U right, U result, U width, bool addition, U carry = 0, bool preserve_cf = false) {
        const W mask = width == 32 ? 0xFFFFFFFFull : ((W(1) << width) - 1);
        const U sign = U(1) << (width - 1);
        left &= static_cast<U>(mask); right &= static_cast<U>(mask); result &= static_cast<U>(mask);
        const bool cf = addition ? W(left) + right + carry > mask : W(left) < W(right) + carry;
        const bool of = addition ? ((~(left ^ right) & (left ^ result) & sign) != 0) :
            (((left ^ right) & (left ^ result) & sign) != 0);
        U value = (cf ? CF : 0) | (of ? OF : 0) | (result == 0 ? ZF : 0) |
            ((result & sign) ? SF : 0) | (((left ^ right ^ result) & 0x10) ? AF : 0) |
            ((std::popcount(result & 0xFFu) % 2 == 0) ? PF : 0);
        const U defined = preserve_cf ? arithmetic_flags & ~CF : arithmetic_flags;
        flags.apply({defined, value, 0});
    }
    void logical(U result, U width) {
        const U mask = width == 32 ? 0xFFFFFFFFu : ((U(1) << width) - 1);
        result &= mask;
        const U value = (result == 0 ? ZF : 0) | ((result & (U(1) << (width - 1))) ? SF : 0) |
            ((std::popcount(result & 0xFFu) % 2 == 0) ? PF : 0);
        flags.apply({logical_flags, value, AF});
    }
    void cmp(U left, U right, U width = 32) { arithmetic(left, right, left - right, width, false); }
    void add(R reg, U right) { const U left = g(reg), result = left + right; set(reg, result); arithmetic(left, right, result, 32, true); }
    void sub(R reg, U right) { const U left = g(reg), result = left - right; set(reg, result); arithmetic(left, right, result, 32, false); }
    void inc(R reg) { const U left = g(reg), result = left + 1; set(reg, result); arithmetic(left, 1, result, 32, true, 0, true); }
    void neg(R reg) { const U right = g(reg), result = 0 - right; set(reg, result); arithmetic(0, right, result, 32, false); }
    void sbb(R destination, R source) {
        const U left = g(destination), right = g(source), carry = (flags.read(CF) & CF) != 0;
        const U result = left - right - carry; set(destination, result); arithmetic(left, right, result, 32, false, carry);
    }
    void bit_and(R reg, U right, U width = 32) {
        const U result = part(reg, width) & right;
        if (width == 32) set(reg, result); else put_part(reg, result, width);
        logical(result, width);
    }
    void bit_or(R reg, U right, U width) { const U result = part(reg, width) | right; put_part(reg, result, width); logical(result, width); }
    bool condition(const char* code) {
        if (std::strcmp(code, "je") == 0) return (flags.read(ZF) & ZF) != 0;
        if (std::strcmp(code, "jne") == 0) return (flags.read(ZF) & ZF) == 0;
        if (std::strcmp(code, "jnp") == 0) return (flags.read(PF) & PF) == 0;
        if (std::strcmp(code, "jl") == 0) { const U f = flags.read(SF | OF); return bool(f & SF) != bool(f & OF); }
        if (std::strcmp(code, "jg") == 0) { const U f = flags.read(ZF | SF | OF); return !(f & ZF) && bool(f & SF) == bool(f & OF); }
        unsupported("unknown closed math condition");
    }

    CandidateNativeFpFieldKey xmm(U index) { return {CandidateNativeFpField::XmmRegister, static_cast<std::uint8_t>(index)}; }
    W xq(U index, U lane = 0) { return decode(fp.read_field(xmm(index), lane * 8, 8)); }
    U xd(U index, U lane = 0) { return static_cast<U>(decode(fp.read_field(xmm(index), lane * 4, 4))); }
    void xload(U index, CandidateNativeFpBytes bits, bool zero_high = false) {
        fp.write_field(xmm(index), 0, span(bits));
        if (zero_high) { const auto zero = encoded(0, 8); fp.write_field(xmm(index), 8, span(zero)); }
    }
    void xcopy(U destination, U source) { fp.copy_field(xmm(destination), 0, xmm(source), 0, 16); }
    void shift(U destination, W count, bool left) {
        const W a = xq(destination), b = xq(destination, 1);
        const auto low = encoded(count > 63 ? 0 : (left ? a << count : a >> count), 8);
        const auto high = encoded(count > 63 ? 0 : (left ? b << count : b >> count), 8);
        fp.write_field(xmm(destination), 0, span(low)); fp.write_field(xmm(destination), 8, span(high));
    }
    void psubd(U destination, U source) {
        std::array<U, 4> result{};
        for (U i = 0; i < 4; ++i) result[i] = xd(destination, i) - xd(source, i);
        for (U i = 0; i < 4; ++i) { const auto bytes = encoded(result[i], 4); fp.write_field(xmm(destination), i * 4, span(bytes)); }
    }
    void andpd(U destination, CandidateNativeFpBytes other) {
        auto value = fp.read_field(xmm(destination), 0, 16);
        for (U i = 0; i < 16; ++i) value.bytes[i] &= other.bytes[i];
        fp.write_field(xmm(destination), 0, span(value));
    }

    void fp_operation(U va, O opcode, std::optional<U> memory_token = {}, U memory_input_bytes = 0,
        bool stack = true, U destination = 0, U source = 0, U st_index = 0,
        CandidateNativeFpOperandKind operand = CandidateNativeFpOperandKind::None) {
        CandidateNativeFpInstruction request{};
        request.opcode = opcode; request.origin.evidence_instruction = va; request.origin.memory_token = memory_token;
        if (round_origins) {
            constexpr std::array<U,4> sites{0x4205153A,0x4205153D,0x4205153F,0x42051542};
            for (U index=0;index<sites.size();++index) if (sites[index]==va) {
                request.origin=round_origins->instructions[index];
                request.origin.evidence_instruction=va;
                request.origin.memory_token=memory_token;
            }
        }
        request.xmm_destination = static_cast<std::uint8_t>(destination); request.xmm_source = static_cast<std::uint8_t>(source);
        request.logical_st_index = static_cast<std::uint8_t>(st_index); request.operand_kind = operand;
        if (memory_input_bytes) { request.captured_operand = load(*memory_token, memory_input_bytes, stack); request.operand_kind = CandidateNativeFpOperandKind::CapturedMemory; }
        auto prepared = fp.prepare_instruction(request, instructions, flags);
        if (prepared.writeback() == CandidateNativeFpWriteback::Produced) {
            const auto output = prepared.result_bytes();
            if (prepared.result_destination() == CandidateNativeFpResultDestination::MemoryOperand) {
                if (!memory_token) unsupported("FP memory output has no native operand token");
                store(*memory_token, output, stack);
            } else if (prepared.result_destination() == CandidateNativeFpResultDestination::LowAx) {
                put_part(R::Eax, static_cast<U>(decode(output)), 16);
            } else unsupported("FP produced output has no native destination");
        }
        const auto completion = prepared.completion();
        fp.commit_instruction(prepared, flags);
        if (completion == CandidateNativeFpCompletion::ExceptionDelivered)
            unsupported("native FP exception delivered at reached math instruction; native OS continuation is not modeled");
    }
    void actual_reporter(U va, U size, U target) {
        const auto call = cpu.begin_call(va, size);
        CandidateNativeOpaqueFpCall guard(call, cpu, fp, flags);
        if (target == 0x420454D7) reporters.report_420454d7(guard.context());
        else if (target == 0x42027064) reporters.report_42027064(guard.context());
        else unsupported("unknown actual math reporter");
        guard.complete();
    }
    bool source_return(U& pc) {
        const auto call = frames.back();
        cpu.return_from_closed(call.return_eip, 0); frames.pop_back();
        if (frames.empty()) return true;
        pc = call.return_eip; return false;
    }
};

void MathSource::run(U entry) {
    U pc = entry;
    for (;;) {
        if (trace) trace->instruction(pc);
        switch (pc) {
        case 0x42030090u: { // cmp dword ptr [0x42528b28], 0
            cmp(static_cast<U>(memory(0x42528B28u, 4, false)), 0x0u, 32);
            pc = 0x42030097u;
            break;
        }
        case 0x42030097u: { // je 0x42048a07
            pc = condition("je") ? 0x42048A07u : 0x4203009Du;
            break;
        }
        case 0x4203009Du: { // sub esp, 8
            sub(R::Esp, 0x8u);
            pc = 0x420300A0u;
            break;
        }
        case 0x420300A0u: { // stmxcsr dword ptr [esp + 4]
            fp_operation(0x420300A0u, O::Stmxcsr, address(R::Esp, 0x4u), 0, true);
            pc = 0x420300A5u;
            break;
        }
        case 0x420300A5u: { // mov eax, dword ptr [esp + 4]
            set(R::Eax, static_cast<U>(memory(address(R::Esp, 0x4u), 4, true)));
            pc = 0x420300A9u;
            break;
        }
        case 0x420300A9u: { // and eax, 0x7f80
            bit_and(R::Eax, 0x7F80u, 32);
            pc = 0x420300AEu;
            break;
        }
        case 0x420300AEu: { // cmp eax, 0x1f80
            cmp(g(R::Eax), 0x1F80u, 32);
            pc = 0x420300B3u;
            break;
        }
        case 0x420300B3u: { // jne 0x420300c4
            pc = condition("jne") ? 0x420300C4u : 0x420300B5u;
            break;
        }
        case 0x420300B5u: { // fnstcw word ptr [esp]
            fp_operation(0x420300B5u, O::Fnstcw, address(R::Esp, 0x0u), 0, true);
            pc = 0x420300B8u;
            break;
        }
        case 0x420300B8u: { // mov ax, word ptr [esp]
            put_part(R::Eax, static_cast<U>(memory(address(R::Esp, 0x0u), 2, true)), 16, 0);
            pc = 0x420300BCu;
            break;
        }
        case 0x420300BCu: { // and ax, 0x7f
            bit_and(R::Eax, 0x7Fu, 16);
            pc = 0x420300C0u;
            break;
        }
        case 0x420300C0u: { // cmp ax, 0x7f
            cmp(part(R::Eax, 16, 0), 0x7Fu, 16);
            pc = 0x420300C4u;
            break;
        }
        case 0x420300C4u: { // lea esp, [esp + 8]
            set(R::Esp, address(R::Esp, 0x8u));
            pc = 0x420300C8u;
            break;
        }
        case 0x420300C8u: { // jne 0x42048a07
            pc = condition("jne") ? 0x42048A07u : 0x420300CEu;
            break;
        }
        case 0x420300CEu: { // jmp 0x420300d0
            pc = 0x420300D0u;
            break;
        }
        case 0x420300D0u: { // movq xmm0, qword ptr [esp + 4]
            xload(0, load(address(R::Esp, 0x4u), 8, true), true);
            pc = 0x420300D6u;
            break;
        }
        case 0x420300D6u: { // movapd xmm2, xmmword ptr [0x421656a0]
            if constexpr ((0x421656A0u & 15u) != 0) unsupported("math MOVAPD token is unaligned");
            xload(2, load(0x421656A0u, 16, false));
            pc = 0x420300DEu;
            break;
        }
        case 0x420300DEu: { // movapd xmm1, xmm0
            xcopy(1, 0);
            pc = 0x420300E2u;
            break;
        }
        case 0x420300E2u: { // movapd xmm7, xmm0
            xcopy(7, 0);
            pc = 0x420300E6u;
            break;
        }
        case 0x420300E6u: { // psrlq xmm0, 0x34
            shift(0, 52, false);
            pc = 0x420300EBu;
            break;
        }
        case 0x420300EBu: { // movd eax, xmm0
            set(R::Eax, xd(0));
            pc = 0x420300EFu;
            break;
        }
        case 0x420300EFu: { // andpd xmm0, xmmword ptr [0x421656c0]
            andpd(0, load(0x421656C0u, 16, false));
            pc = 0x420300F7u;
            break;
        }
        case 0x420300F7u: { // psubd xmm2, xmm0
            psubd(2, 0);
            pc = 0x420300FBu;
            break;
        }
        case 0x420300FBu: { // psrlq xmm1, xmm2
            shift(1, xq(2), false);
            pc = 0x420300FFu;
            break;
        }
        case 0x420300FFu: { // test eax, 0x800
            logical(g(R::Eax) & 0x800u, 32);
            pc = 0x42030104u;
            break;
        }
        case 0x42030104u: { // je 0x42030152
            pc = condition("je") ? 0x42030152u : 0x42030106u;
            break;
        }
        case 0x42030106u: { // cmp eax, 0xbff
            cmp(g(R::Eax), 0xBFFu, 32);
            pc = 0x4203010Bu;
            break;
        }
        case 0x4203010Bu: { // jl 0x4203018a
            pc = condition("jl") ? 0x4203018Au : 0x4203010Du;
            break;
        }
        case 0x4203010Du: { // psllq xmm1, xmm2
            shift(1, xq(2), true);
            pc = 0x42030111u;
            break;
        }
        case 0x42030111u: { // cmp eax, 0xc32
            cmp(g(R::Eax), 0xC32u, 32);
            pc = 0x42030116u;
            break;
        }
        case 0x42030116u: { // jg 0x42030123
            pc = condition("jg") ? 0x42030123u : 0x42030118u;
            break;
        }
        case 0x42030118u: { // movq qword ptr [esp + 4], xmm1
            store(address(R::Esp, 0x4u), xq(1), 8);
            pc = 0x4203011Eu;
            break;
        }
        case 0x4203011Eu: { // fld qword ptr [esp + 4]
            fp_operation(0x4203011Eu, O::Fld64, address(R::Esp, 0x4u), 8, true);
            pc = 0x42030122u;
            break;
        }
        case 0x42030122u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42030123u: { // ucomisd xmm7, xmm7
            fp_operation(0x42030123u, O::Ucomisd, {}, 0, true, 7, 7, 0, CandidateNativeFpOperandKind::XmmRegister);
            pc = 0x42030127u;
            break;
        }
        case 0x42030127u: { // jnp 0x4203014d
            pc = condition("jnp") ? 0x4203014Du : 0x42030129u;
            break;
        }
        case 0x42030129u: { // mov edx, 0x3ec
            set(R::Edx, 0x3ECu);
            pc = 0x4203012Eu;
            break;
        }
        case 0x4203012Eu: { // sub esp, 0x10
            sub(R::Esp, 0x10u);
            pc = 0x42030131u;
            break;
        }
        case 0x42030131u: { // mov dword ptr [esp + 0xc], edx
            store(address(R::Esp, 0xCu), g(R::Edx), 4);
            pc = 0x42030135u;
            break;
        }
        case 0x42030135u: { // mov edx, esp
            copy(R::Edx, R::Esp);
            pc = 0x42030137u;
            break;
        }
        case 0x42030137u: { // add edx, 0x14
            add(R::Edx, 0x14u);
            pc = 0x4203013Au;
            break;
        }
        case 0x4203013Au: { // mov dword ptr [esp + 8], edx
            store(address(R::Esp, 0x8u), g(R::Edx), 4);
            pc = 0x4203013Eu;
            break;
        }
        case 0x4203013Eu: { // mov dword ptr [esp + 4], edx
            store(address(R::Esp, 0x4u), g(R::Edx), 4);
            pc = 0x42030142u;
            break;
        }
        case 0x42030142u: { // mov dword ptr [esp], edx
            store(address(R::Esp, 0x0u), g(R::Edx), 4);
            pc = 0x42030145u;
            break;
        }
        case 0x42030145u: { // call 0x420454d7
            actual_reporter(0x42030145u, 5, 0x420454D7u);
            pc = 0x4203014Au;
            break;
        }
        case 0x4203014Au: { // add esp, 0x10
            add(R::Esp, 0x10u);
            pc = 0x4203014Du;
            break;
        }
        case 0x4203014Du: { // fld qword ptr [esp + 4]
            fp_operation(0x4203014Du, O::Fld64, address(R::Esp, 0x4u), 8, true);
            pc = 0x42030151u;
            break;
        }
        case 0x42030151u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42030152u: { // movq xmm0, qword ptr [esp + 4]
            xload(0, load(address(R::Esp, 0x4u), 8, true), true);
            pc = 0x42030158u;
            break;
        }
        case 0x42030158u: { // psllq xmm1, xmm2
            shift(1, xq(2), true);
            pc = 0x4203015Cu;
            break;
        }
        case 0x4203015Cu: { // movapd xmm3, xmm0
            xcopy(3, 0);
            pc = 0x42030160u;
            break;
        }
        case 0x42030160u: { // cmpnlepd xmm0, xmm1
            fp_operation(0x42030160u, O::CmpNlePd, {}, 0, true, 0, 1, 0, CandidateNativeFpOperandKind::XmmRegister);
            pc = 0x42030165u;
            break;
        }
        case 0x42030165u: { // cmp eax, 0x3ff
            cmp(g(R::Eax), 0x3FFu, 32);
            pc = 0x4203016Au;
            break;
        }
        case 0x4203016Au: { // jl 0x42030191
            pc = condition("jl") ? 0x42030191u : 0x4203016Cu;
            break;
        }
        case 0x4203016Cu: { // cmp eax, 0x432
            cmp(g(R::Eax), 0x432u, 32);
            pc = 0x42030171u;
            break;
        }
        case 0x42030171u: { // jg 0x42030123
            pc = condition("jg") ? 0x42030123u : 0x42030173u;
            break;
        }
        case 0x42030173u: { // andpd xmm0, xmmword ptr [0x42165690]
            andpd(0, load(0x42165690u, 16, false));
            pc = 0x4203017Bu;
            break;
        }
        case 0x4203017Bu: { // addsd xmm1, xmm0
            fp_operation(0x4203017Bu, O::Addsd, {}, 0, true, 1, 0, 0, CandidateNativeFpOperandKind::XmmRegister);
            pc = 0x4203017Fu;
            break;
        }
        case 0x4203017Fu: { // movq qword ptr [esp + 4], xmm1
            store(address(R::Esp, 0x4u), xq(1), 8);
            pc = 0x42030185u;
            break;
        }
        case 0x42030185u: { // fld qword ptr [esp + 4]
            fp_operation(0x42030185u, O::Fld64, address(R::Esp, 0x4u), 8, true);
            pc = 0x42030189u;
            break;
        }
        case 0x42030189u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x4203018Au: { // fld qword ptr [0x421656d0]
            fp_operation(0x4203018Au, O::Fld64, 0x421656D0u, 8, false);
            pc = 0x42030190u;
            break;
        }
        case 0x42030190u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42030191u: { // cmpnlepd xmm3, xmmword ptr [0x421656b0]
            fp_operation(0x42030191u, O::CmpNlePd, 0x421656B0u, 16, false, 3);
            pc = 0x4203019Au;
            break;
        }
        case 0x4203019Au: { // andpd xmm3, xmmword ptr [0x42165690]
            andpd(3, load(0x42165690u, 16, false));
            pc = 0x420301A2u;
            break;
        }
        case 0x420301A2u: { // movq qword ptr [esp + 4], xmm3
            store(address(R::Esp, 0x4u), xq(3), 8);
            pc = 0x420301A8u;
            break;
        }
        case 0x420301A8u: { // fld qword ptr [esp + 4]
            fp_operation(0x420301A8u, O::Fld64, address(R::Esp, 0x4u), 8, true);
            pc = 0x420301ACu;
            break;
        }
        case 0x420301ACu: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x420447EFu: { // mov edi, edi
            copy(R::Edi, R::Edi);
            pc = 0x420447F1u;
            break;
        }
        case 0x420447F1u: { // push ebp
            cpu.push_word(g(R::Ebp));
            pc = 0x420447F2u;
            break;
        }
        case 0x420447F2u: { // mov ebp, esp
            copy(R::Ebp, R::Esp);
            pc = 0x420447F4u;
            break;
        }
        case 0x420447F4u: { // cmp dword ptr [ebp + 0xc], 0x7ff00000
            cmp(static_cast<U>(memory(address(R::Ebp, 0xCu), 4, true)), 0x7FF00000u, 32);
            pc = 0x420447FBu;
            break;
        }
        case 0x420447FBu: { // mov eax, dword ptr [ebp + 8]
            set(R::Eax, static_cast<U>(memory(address(R::Ebp, 0x8u), 4, true)));
            pc = 0x420447FEu;
            break;
        }
        case 0x420447FEu: { // jne 0x42044807
            pc = condition("jne") ? 0x42044807u : 0x42044800u;
            break;
        }
        case 0x42044800u: { // test eax, eax
            logical(g(R::Eax) & g(R::Eax), 32);
            pc = 0x42044802u;
            break;
        }
        case 0x42044802u: { // jne 0x42044819
            pc = condition("jne") ? 0x42044819u : 0x42044804u;
            break;
        }
        case 0x42044804u: { // inc eax
            inc(R::Eax);
            pc = 0x42044805u;
            break;
        }
        case 0x42044805u: { // pop ebp
            set(R::Ebp, cpu.pop_word());
            pc = 0x42044806u;
            break;
        }
        case 0x42044806u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42044807u: { // cmp dword ptr [ebp + 0xc], 0xfff00000
            cmp(static_cast<U>(memory(address(R::Ebp, 0xCu), 4, true)), 0xFFF00000u, 32);
            pc = 0x4204480Eu;
            break;
        }
        case 0x4204480Eu: { // jne 0x42044819
            pc = condition("jne") ? 0x42044819u : 0x42044810u;
            break;
        }
        case 0x42044810u: { // test eax, eax
            logical(g(R::Eax) & g(R::Eax), 32);
            pc = 0x42044812u;
            break;
        }
        case 0x42044812u: { // jne 0x42044819
            pc = condition("jne") ? 0x42044819u : 0x42044814u;
            break;
        }
        case 0x42044814u: { // push 2
            cpu.push_word(0x2u);
            pc = 0x42044816u;
            break;
        }
        case 0x42044816u: { // pop eax
            set(R::Eax, cpu.pop_word());
            pc = 0x42044817u;
            break;
        }
        case 0x42044817u: { // pop ebp
            set(R::Ebp, cpu.pop_word());
            pc = 0x42044818u;
            break;
        }
        case 0x42044818u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42044819u: { // mov cx, word ptr [ebp + 0xe]
            put_part(R::Ecx, static_cast<U>(memory(address(R::Ebp, 0xEu), 2, true)), 16, 0);
            pc = 0x4204481Du;
            break;
        }
        case 0x4204481Du: { // mov edx, 0x7ff8
            set(R::Edx, 0x7FF8u);
            pc = 0x42044822u;
            break;
        }
        case 0x42044822u: { // and cx, dx
            bit_and(R::Ecx, part(R::Edx, 16, 0), 16);
            pc = 0x42044825u;
            break;
        }
        case 0x42044825u: { // cmp cx, dx
            cmp(part(R::Ecx, 16, 0), part(R::Edx, 16, 0), 16);
            pc = 0x42044828u;
            break;
        }
        case 0x42044828u: { // jne 0x4204482e
            pc = condition("jne") ? 0x4204482Eu : 0x4204482Au;
            break;
        }
        case 0x4204482Au: { // push 3
            cpu.push_word(0x3u);
            pc = 0x4204482Cu;
            break;
        }
        case 0x4204482Cu: { // jmp 0x42044816
            pc = 0x42044816u;
            break;
        }
        case 0x4204482Eu: { // mov edx, 0x7ff0
            set(R::Edx, 0x7FF0u);
            pc = 0x42044833u;
            break;
        }
        case 0x42044833u: { // cmp cx, dx
            cmp(part(R::Ecx, 16, 0), part(R::Edx, 16, 0), 16);
            pc = 0x42044836u;
            break;
        }
        case 0x42044836u: { // jne 0x4204484e
            pc = condition("jne") ? 0x4204484Eu : 0x42044838u;
            break;
        }
        case 0x42044838u: { // test dword ptr [ebp + 0xc], 0x7ffff
            logical(static_cast<U>(memory(address(R::Ebp, 0xCu), 4, true)) & 0x7FFFFu, 32);
            pc = 0x4204483Fu;
            break;
        }
        case 0x4204483Fu: { // jne 0x4204484a
            pc = condition("jne") ? 0x4204484Au : 0x42044841u;
            break;
        }
        case 0x42044841u: { // neg eax
            neg(R::Eax);
            pc = 0x42044843u;
            break;
        }
        case 0x42044843u: { // sbb eax, eax
            sbb(R::Eax, R::Eax);
            pc = 0x42044845u;
            break;
        }
        case 0x42044845u: { // and eax, 4
            bit_and(R::Eax, 0x4u, 32);
            pc = 0x42044848u;
            break;
        }
        case 0x42044848u: { // pop ebp
            set(R::Ebp, cpu.pop_word());
            pc = 0x42044849u;
            break;
        }
        case 0x42044849u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x4204484Au: { // push 4
            cpu.push_word(0x4u);
            pc = 0x4204484Cu;
            break;
        }
        case 0x4204484Cu: { // jmp 0x42044816
            pc = 0x42044816u;
            break;
        }
        case 0x4204484Eu: { // xor eax, eax
            set(R::Eax, 0);
            logical(0, 32);
            pc = 0x42044850u;
            break;
        }
        case 0x42044850u: { // pop ebp
            set(R::Ebp, cpu.pop_word());
            pc = 0x42044851u;
            break;
        }
        case 0x42044851u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42044935u: { // mov edi, edi
            copy(R::Edi, R::Edi);
            pc = 0x42044937u;
            break;
        }
        case 0x42044937u: { // push ebp
            cpu.push_word(g(R::Ebp));
            pc = 0x42044938u;
            break;
        }
        case 0x42044938u: { // mov ebp, esp
            copy(R::Ebp, R::Esp);
            pc = 0x4204493Au;
            break;
        }
        case 0x4204493Au: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x4204493Bu;
            break;
        }
        case 0x4204493Bu: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x4204493Cu;
            break;
        }
        case 0x4204493Cu: { // wait 
            fp_operation(0x4204493Cu, O::Wait);
            pc = 0x4204493Du;
            break;
        }
        case 0x4204493Du: { // fnstcw word ptr [ebp - 4]
            fp_operation(0x4204493Du, O::Fnstcw, address(R::Ebp, 0xFFFFFFFCu), 0, true);
            pc = 0x42044940u;
            break;
        }
        case 0x42044940u: { // mov ecx, dword ptr [ebp + 0xc]
            set(R::Ecx, static_cast<U>(memory(address(R::Ebp, 0xCu), 4, true)));
            pc = 0x42044943u;
            break;
        }
        case 0x42044943u: { // mov eax, dword ptr [ebp + 8]
            set(R::Eax, static_cast<U>(memory(address(R::Ebp, 0x8u), 4, true)));
            pc = 0x42044946u;
            break;
        }
        case 0x42044946u: { // not ecx
            set(R::Ecx, ~g(R::Ecx));
            pc = 0x42044948u;
            break;
        }
        case 0x42044948u: { // and cx, word ptr [ebp - 4]
            const CandidateNativeDeferredWord left(cpu.reg(R::Ecx));
            const U token=address(R::Ebp,0xFFFFFFFCu);
            const U right=static_cast<U>(memory(token,2,true))&0xFFFFu;
            const U value=left.read_masked(right)&right;
            put_part(R::Ecx,value,16,0);logical(value,16);
            pc = 0x4204494Cu;
            break;
        }
        case 0x4204494Cu: { // and eax, dword ptr [ebp + 0xc]
            const CandidateNativeDeferredWord left(cpu.reg(R::Eax));
            const U token=address(R::Ebp,0xCu);
            const U right=static_cast<U>(memory(token,4,true));
            const U value=left.read_masked(right)&right;
            set(R::Eax,value);logical(value,32);
            pc = 0x4204494Fu;
            break;
        }
        case 0x4204494Fu: { // or cx, ax
            bit_or(R::Ecx, part(R::Eax, 16, 0), 16);
            pc = 0x42044952u;
            break;
        }
        case 0x42044952u: { // mov word ptr [ebp - 8], cx
            store(address(R::Ebp, 0xFFFFFFF8u), part(R::Ecx, 16, 0), 2);
            pc = 0x42044956u;
            break;
        }
        case 0x42044956u: { // fldcw word ptr [ebp - 8]
            fp_operation(0x42044956u, O::Fldcw, address(R::Ebp, 0xFFFFFFF8u), 2, true);
            pc = 0x42044959u;
            break;
        }
        case 0x42044959u: { // movsx eax, word ptr [ebp - 4]
            set(R::Eax, static_cast<U>(static_cast<std::int32_t>(std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(static_cast<U>(memory(address(R::Ebp, 0xFFFFFFFCu), 2, true)))))));
            pc = 0x4204495Du;
            break;
        }
        case 0x4204495Du: { // leave 
            copy(R::Esp, R::Ebp);
            set(R::Ebp, cpu.pop_word());
            pc = 0x4204495Eu;
            break;
        }
        case 0x4204495Eu: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42048A07u: { // mov edi, edi
            copy(R::Edi, R::Edi);
            pc = 0x42048A09u;
            break;
        }
        case 0x42048A09u: { // push ebp
            cpu.push_word(g(R::Ebp));
            pc = 0x42048A0Au;
            break;
        }
        case 0x42048A0Au: { // mov ebp, esp
            copy(R::Ebp, R::Esp);
            pc = 0x42048A0Cu;
            break;
        }
        case 0x42048A0Cu: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x42048A0Du;
            break;
        }
        case 0x42048A0Du: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x42048A0Eu;
            break;
        }
        case 0x42048A0Eu: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc = 0x42048A0Fu;
            break;
        }
        case 0x42048A0Fu: { // push esi
            cpu.push_word(g(R::Esi));
            pc = 0x42048A10u;
            break;
        }
        case 0x42048A10u: { // mov esi, 0xffff
            set(R::Esi, 0xFFFFu);
            pc = 0x42048A15u;
            break;
        }
        case 0x42048A15u: { // push esi
            cpu.push_word(g(R::Esi));
            pc = 0x42048A16u;
            break;
        }
        case 0x42048A16u: { // push 0x1b3f
            cpu.push_word(0x1B3Fu);
            pc = 0x42048A1Bu;
            break;
        }
        case 0x42048A1Bu: { // call 0x42044935
            frames.push_back(cpu.begin_call(0x42048A1Bu, 5));
            pc = 0x42044935u;
            break;
        }
        case 0x42048A20u: { // fld qword ptr [ebp + 8]
            fp_operation(0x42048A20u, O::Fld64, address(R::Ebp, 0x8u), 8, true);
            pc = 0x42048A23u;
            break;
        }
        case 0x42048A23u: { // mov ebx, eax
            copy(R::Ebx, R::Eax);
            pc = 0x42048A25u;
            break;
        }
        case 0x42048A25u: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048A26u;
            break;
        }
        case 0x42048A26u: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048A27u;
            break;
        }
        case 0x42048A27u: { // movzx ecx, word ptr [ebp + 0xe]
            set(R::Ecx, static_cast<U>(memory(address(R::Ebp, 0xEu), 2, true)));
            pc = 0x42048A2Bu;
            break;
        }
        case 0x42048A2Bu: { // mov eax, 0x7ff0
            set(R::Eax, 0x7FF0u);
            pc = 0x42048A30u;
            break;
        }
        case 0x42048A30u: { // and ecx, eax
            bit_and(R::Ecx, g(R::Eax), 32);
            pc = 0x42048A32u;
            break;
        }
        case 0x42048A32u: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x42048A33u;
            break;
        }
        case 0x42048A33u: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x42048A34u;
            break;
        }
        case 0x42048A34u: { // fstp qword ptr [esp]
            fp_operation(0x42048A34u, O::Fstp64, address(R::Esp, 0x0u), 0, true);
            pc = 0x42048A37u;
            break;
        }
        case 0x42048A37u: { // cmp cx, ax
            cmp(part(R::Ecx, 16, 0), part(R::Eax, 16, 0), 16);
            pc = 0x42048A3Au;
            break;
        }
        case 0x42048A3Au: { // jne 0x42048a82
            pc = condition("jne") ? 0x42048A82u : 0x42048A3Cu;
            break;
        }
        case 0x42048A3Cu: { // call 0x420447ef
            frames.push_back(cpu.begin_call(0x42048A3Cu, 5));
            pc = 0x420447EFu;
            break;
        }
        case 0x42048A41u: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048A42u;
            break;
        }
        case 0x42048A42u: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048A43u;
            break;
        }
        case 0x42048A43u: { // sub eax, 1
            sub(R::Eax, 0x1u);
            pc = 0x42048A46u;
            break;
        }
        case 0x42048A46u: { // je 0x42048a76
            pc = condition("je") ? 0x42048A76u : 0x42048A48u;
            break;
        }
        case 0x42048A48u: { // sub eax, 1
            sub(R::Eax, 0x1u);
            pc = 0x42048A4Bu;
            break;
        }
        case 0x42048A4Bu: { // je 0x42048a76
            pc = condition("je") ? 0x42048A76u : 0x42048A4Du;
            break;
        }
        case 0x42048A4Du: { // sub eax, 1
            sub(R::Eax, 0x1u);
            pc = 0x42048A50u;
            break;
        }
        case 0x42048A50u: { // je 0x42048a76
            pc = condition("je") ? 0x42048A76u : 0x42048A52u;
            break;
        }
        case 0x42048A52u: { // fld qword ptr [ebp + 8]
            fp_operation(0x42048A52u, O::Fld64, address(R::Ebp, 0x8u), 8, true);
            pc = 0x42048A55u;
            break;
        }
        case 0x42048A55u: { // fld qword ptr [0x42076800]
            fp_operation(0x42048A55u, O::Fld64, 0x42076800u, 8, false);
            pc = 0x42048A5Bu;
            break;
        }
        case 0x42048A5Bu: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc = 0x42048A5Cu;
            break;
        }
        case 0x42048A5Cu: { // sub esp, 0x10
            sub(R::Esp, 0x10u);
            pc = 0x42048A5Fu;
            break;
        }
        case 0x42048A5Fu: { // fadd st(1)
            fp_operation(0x42048A5Fu, O::FaddSt, {}, 0, true, 0, 0, 1);
            pc = 0x42048A61u;
            break;
        }
        case 0x42048A61u: { // fstp qword ptr [esp + 8]
            fp_operation(0x42048A61u, O::Fstp64, address(R::Esp, 0x8u), 0, true);
            pc = 0x42048A65u;
            break;
        }
        case 0x42048A65u: { // fstp qword ptr [esp]
            fp_operation(0x42048A65u, O::Fstp64, address(R::Esp, 0x0u), 0, true);
            pc = 0x42048A68u;
            break;
        }
        case 0x42048A68u: { // push 0xc
            cpu.push_word(0xCu);
            pc = 0x42048A6Au;
            break;
        }
        case 0x42048A6Au: { // push 8
            cpu.push_word(0x8u);
            pc = 0x42048A6Cu;
            break;
        }
        case 0x42048A6Cu: { // call 0x42027064
            actual_reporter(0x42048A6Cu, 5, 0x42027064u);
            pc = 0x42048A71u;
            break;
        }
        case 0x42048A71u: { // add esp, 0x1c
            add(R::Esp, 0x1Cu);
            pc = 0x42048A74u;
            break;
        }
        case 0x42048A74u: { // jmp 0x42048ac1
            pc = 0x42048AC1u;
            break;
        }
        case 0x42048A76u: { // push esi
            cpu.push_word(g(R::Esi));
            pc = 0x42048A77u;
            break;
        }
        case 0x42048A77u: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc = 0x42048A78u;
            break;
        }
        case 0x42048A78u: { // call 0x42044935
            frames.push_back(cpu.begin_call(0x42048A78u, 5));
            pc = 0x42044935u;
            break;
        }
        case 0x42048A7Du: { // fld qword ptr [ebp + 8]
            fp_operation(0x42048A7Du, O::Fld64, address(R::Ebp, 0x8u), 8, true);
            pc = 0x42048A80u;
            break;
        }
        case 0x42048A80u: { // jmp 0x42048abf
            pc = 0x42048ABFu;
            break;
        }
        case 0x42048A82u: { // call 0x42051533
            frames.push_back(cpu.begin_call(0x42048A82u, 5));
            pc = 0x42051533u;
            break;
        }
        case 0x42048A87u: { // fst qword ptr [ebp - 8]
            fp_operation(0x42048A87u, O::Fst64, address(R::Ebp, 0xFFFFFFF8u), 0, true);
            pc = 0x42048A8Au;
            break;
        }
        case 0x42048A8Au: { // fld qword ptr [ebp + 8]
            fp_operation(0x42048A8Au, O::Fld64, address(R::Ebp, 0x8u), 8, true);
            pc = 0x42048A8Du;
            break;
        }
        case 0x42048A8Du: { // add esp, 8
            add(R::Esp, 0x8u);
            pc = 0x42048A90u;
            break;
        }
        case 0x42048A90u: { // fucom st(1)
            fp_operation(0x42048A90u, O::FucomSt, {}, 0, true, 0, 0, 1);
            pc = 0x42048A92u;
            break;
        }
        case 0x42048A92u: { // fnstsw ax
            fp_operation(0x42048A92u, O::FnstswAx);
            pc = 0x42048A94u;
            break;
        }
        case 0x42048A94u: { // test ah, 0x44
            logical(part(R::Eax, 8, 8) & 0x44u, 8);
            pc = 0x42048A97u;
            break;
        }
        case 0x42048A97u: { // jnp 0x42048ab1
            pc = condition("jnp") ? 0x42048AB1u : 0x42048A99u;
            break;
        }
        case 0x42048A99u: { // test bl, 0x20
            logical(part(R::Ebx, 8, 0) & 0x20u, 8);
            pc = 0x42048A9Cu;
            break;
        }
        case 0x42048A9Cu: { // jne 0x42048ab1
            pc = condition("jne") ? 0x42048AB1u : 0x42048A9Eu;
            break;
        }
        case 0x42048A9Eu: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc = 0x42048A9Fu;
            break;
        }
        case 0x42048A9Fu: { // sub esp, 0x10
            sub(R::Esp, 0x10u);
            pc = 0x42048AA2u;
            break;
        }
        case 0x42048AA2u: { // fxch st(1)
            fp_operation(0x42048AA2u, O::FxchSt, {}, 0, true, 0, 0, 1);
            pc = 0x42048AA4u;
            break;
        }
        case 0x42048AA4u: { // fstp qword ptr [esp + 8]
            fp_operation(0x42048AA4u, O::Fstp64, address(R::Esp, 0x8u), 0, true);
            pc = 0x42048AA8u;
            break;
        }
        case 0x42048AA8u: { // fstp qword ptr [esp]
            fp_operation(0x42048AA8u, O::Fstp64, address(R::Esp, 0x0u), 0, true);
            pc = 0x42048AABu;
            break;
        }
        case 0x42048AABu: { // push 0xc
            cpu.push_word(0xCu);
            pc = 0x42048AADu;
            break;
        }
        case 0x42048AADu: { // push 0x10
            cpu.push_word(0x10u);
            pc = 0x42048AAFu;
            break;
        }
        case 0x42048AAFu: { // jmp 0x42048a6c
            pc = 0x42048A6Cu;
            break;
        }
        case 0x42048AB1u: { // push esi
            cpu.push_word(g(R::Esi));
            pc = 0x42048AB2u;
            break;
        }
        case 0x42048AB2u: { // fstp st(1)
            fp_operation(0x42048AB2u, O::FstpSt, {}, 0, true, 0, 0, 1);
            pc = 0x42048AB4u;
            break;
        }
        case 0x42048AB4u: { // push ebx
            cpu.push_word(g(R::Ebx));
            pc = 0x42048AB5u;
            break;
        }
        case 0x42048AB5u: { // fstp st(0)
            fp_operation(0x42048AB5u, O::FstpSt, {}, 0, true, 0, 0, 0);
            pc = 0x42048AB7u;
            break;
        }
        case 0x42048AB7u: { // call 0x42044935
            frames.push_back(cpu.begin_call(0x42048AB7u, 5));
            pc = 0x42044935u;
            break;
        }
        case 0x42048ABCu: { // fld qword ptr [ebp - 8]
            fp_operation(0x42048ABCu, O::Fld64, address(R::Ebp, 0xFFFFFFF8u), 8, true);
            pc = 0x42048ABFu;
            break;
        }
        case 0x42048ABFu: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048AC0u;
            break;
        }
        case 0x42048AC0u: { // pop ecx
            set(R::Ecx, cpu.pop_word());
            pc = 0x42048AC1u;
            break;
        }
        case 0x42048AC1u: { // pop esi
            set(R::Esi, cpu.pop_word());
            pc = 0x42048AC2u;
            break;
        }
        case 0x42048AC2u: { // pop ebx
            set(R::Ebx, cpu.pop_word());
            pc = 0x42048AC3u;
            break;
        }
        case 0x42048AC3u: { // leave 
            copy(R::Esp, R::Ebp);
            set(R::Ebp, cpu.pop_word());
            pc = 0x42048AC4u;
            break;
        }
        case 0x42048AC4u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        case 0x42051533u: { // mov edi, edi
            copy(R::Edi, R::Edi);
            pc = 0x42051535u;
            break;
        }
        case 0x42051535u: { // push ebp
            cpu.push_word(g(R::Ebp));
            pc = 0x42051536u;
            break;
        }
        case 0x42051536u: { // mov ebp, esp
            copy(R::Ebp, R::Esp);
            pc = 0x42051538u;
            break;
        }
        case 0x42051538u: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x42051539u;
            break;
        }
        case 0x42051539u: { // push ecx
            cpu.push_word(g(R::Ecx));
            pc = 0x4205153Au;
            break;
        }
        case 0x4205153Au: { // fld qword ptr [ebp + 8]
            fp_operation(0x4205153Au, O::Fld64, address(R::Ebp, 0x8u), 8, true);
            pc = 0x4205153Du;
            break;
        }
        case 0x4205153Du: { // frndint 
            fp_operation(0x4205153Du, O::Frndint);
            pc = 0x4205153Fu;
            break;
        }
        case 0x4205153Fu: { // fstp qword ptr [ebp - 8]
            fp_operation(0x4205153Fu, O::Fstp64, address(R::Ebp, 0xFFFFFFF8u), 0, true);
            pc = 0x42051542u;
            break;
        }
        case 0x42051542u: { // fld qword ptr [ebp - 8]
            fp_operation(0x42051542u, O::Fld64, address(R::Ebp, 0xFFFFFFF8u), 8, true);
            pc = 0x42051545u;
            break;
        }
        case 0x42051545u: { // leave 
            copy(R::Esp, R::Ebp);
            set(R::Ebp, cpu.pop_word());
            pc = 0x42051546u;
            break;
        }
        case 0x42051546u: { // ret 
            if (source_return(pc)) return;
            break;
        }
        default: unsupported("math source leaves the closed217-row graph");
        }
    }
}
} // namespace

void evaluate_runtime_math_42030090_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu, CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions, CandidateNativeMathReporterEffects& reporters) {
    MathSource(call, cpu, fp, conditions, instructions, reporters, nullptr).run(0x42030090u);
}
void evaluate_runtime_math_source_traced(RuntimeMathSourceEntry entry,
    const CandidateNativeCallBoundary& call, CandidateNativeAbiState& cpu, CandidateNativeFpState& fp,
    CandidateNativeConditionState& conditions, CandidateNativeFpInstructionBackend& instructions,
    CandidateNativeMathReporterEffects& reporters, RuntimeMathSourceTrace& trace) {
    MathSource(call, cpu, fp, conditions, instructions, reporters, &trace).run(static_cast<U>(entry));
}
void classify_runtime_math_420447ef_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu, CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions, CandidateNativeMathReporterEffects& reporters) {
    MathSource(call, cpu, fp, conditions, instructions, reporters, nullptr).run(0x420447EFu);
}
void round_runtime_math_42051533_ordinary(const CandidateNativeCallBoundary& call,
    CandidateNativeAbiState& cpu, CandidateNativeFpState& fp, CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions, CandidateNativeMathReporterEffects& reporters,
    RuntimeMathRoundNativeOrigins origins) {
    MathSource(call, cpu, fp, conditions, instructions, reporters, nullptr, &origins).run(0x42051533u);
}
// FC_CONTROLWORD_ORDINARY_ADDITIVE_EXPORT_BEGIN
void update_runtime_math_control_42044935_ordinary(
    const CandidateNativeCallBoundary& call,CandidateNativeAbiState& cpu,
    CandidateNativeFpState& fp,CandidateNativeConditionState& conditions,
    CandidateNativeFpInstructionBackend& instructions,
    CandidateNativeMathReporterEffects& reporters) {
    MathSource(call,cpu,fp,conditions,instructions,reporters,nullptr).run(0x42044935u);
}
// FC_CONTROLWORD_ORDINARY_ADDITIVE_EXPORT_END
} // namespace fc
