#pragma once

#include <cstdint>

namespace fc {

// Source-bound values written into native instruction operands by the
// October 22 wrapper. A cell identifies the immediate's original core address;
// its value is the actual resolved runtime token after successful setup.
// Acquisition is pure and lazy at the surviving native instruction. It
// preserves calculation inputs, aliases and FP controls. Missing consumed
// bindings fail explicitly; captured raw-image literals and zero values are
// not fallback runtime bindings. No interface discovery or image patching is
// performed by this contract.
class WrapperInstructionOperands {
public:
    virtual ~WrapperInstructionOperands() = default;
    virtual std::uint32_t instruction_operand_word(
        std::uint32_t immediate_cell) = 0;
};

} // namespace fc
