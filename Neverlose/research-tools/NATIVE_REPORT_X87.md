# Additional x87 math instruction contracts

This component extends the shared FP instruction protocol with five selected
forms needed by the remaining math error helpers. Existing opcode values
0..67 and the request/effects layouts stay unchanged.

| ID | Form | Numeric destination / completed stack change |
| ---: | --- | --- |
| 68 | FUCOMP ST1 | C3/C2/C0 comparison; pop old ST0 |
| 69 | FMULP ST1 | old ST1 times old ST0 into physical old ST1; pop old ST0 |
| 70 | FISTP signed m32 | Four integer bytes in the memory-result channel; pop old ST0 |
| 71 | FDIVRP ST1 | old ST0 divided by old ST1 into physical old ST1; pop old ST0 |
| 72 | FLDPI | Push an RC-rounded extended-precision constant |

The indexed forms accept exactly ST1; FISTP32 and FLDPI use canonical index
zero. All five require zero unused XMM indices and no captured input operand.
FISTP32's memory token describes an output, whose old bytes are never read.
The FUCOMIP-specific observed processor profile does not apply to these forms.

## Exception and state boundaries

Register arithmetic distinguishes pre-computation I/D/Z suppression from
committed O/U/P results. FISTP32 admits I/P, rather than the floating-store
cause set. Newly unmasked invalid suppresses its output and pop; an isolated
unmasked precision cause retains the rounded integer output and pop, leaving
the exception pending for a later waiting instruction. Identical `80000000`
result bytes can represent either valid INT_MIN or masked invalid; the cause
audit distinguishes them. These rules follow the instruction and exception
contracts in [Intel SDM volume 2A](https://cdrdv2-public.intel.com/929353/253666-093-sdm-vol-2a.pdf)
and [volume 1](https://cdrdv2-public.intel.com/929351/253665-093-sdm-vol-1.pdf).

FUCOMP treats a QNaN alone as unordered without invalid. The selected C1-zero
interpretation is an inference from its same-operations statement and FCOM's
explicit C1-zero rule. The FUCOMP flags table explicitly specifies only the
stack-underflow case; it does not independently state a normal C1 rule. See
[the instruction descriptions](https://cdrdv2-public.intel.com/929353/253666-093-sdm-vol-2a.pdf#page=443).
Separate masked observations on reported CPUID `00B40F40`, family 26/model
68/stepping 0 under Microsoft Hv corroborate clear C1 across the recorded
corpus. They are not a universal processor guarantee.

FLDPI needs current RC even on a normal push, ignores PC for its constant,
and does not raise PE for rounding that constant. Nearest/up use significand
`C90FDAA22168C235`, while down/toward-zero use `C90FDAA22168C234`, with exponent
`4000`. Its later narrowing store is a separate instruction. C1 records stack
overflow rather than constant rounding. The constant derives from
[the documented internal approximation](https://cdrdv2-public.intel.com/929351/253665-093-sdm-vol-1.pdf#page=227).

All forms retain the shared snapshot and prepared-ticket contract. Prior
pending delivery preserves operands, tags, TOP and detecting metadata without
requiring numerical inputs. Completed instructions update genuine code-origin
fields or explicitly unbind missing mappings. Register/constant forms preserve
data-origin fields; FISTP32 updates them from the supplied current output
token and selector. Unrelated raw registers, XMM/MXCSR, CW and native integer
conditions remain outside the permitted delta.

Callers must publish checked FISTP32 output before committing the prepared
FP result/pop; the validator does not perform memory writes. A failed write
must retain completed model bytes without committing the prepared FP state.
This protocol does not provide native page-fault
continuation or establish competing page-fault/pending-exception priority.

## Independent build

From the `Neverlose` source directory:

```powershell
cmake -S . -B build/report-x87 -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/report-x87 --config Debug --target fc_native_report_x87_protocol_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/report-x87 -C Debug --output-on-failure -R '^research\.(native_report_x87_protocol|candidate_native_fp_state)$'
```

The focused tests supply constructed instruction effects. They contain no
original-module execution, native numerical probe, whole helper or reporter.
Numerical results remain the responsibility of an individual-instruction
backend; this checkpoint does not supply its native numerical fixture.
Constructed literal results are contract examples, not numerical execution
evidence. Ignored PC does not qualify a reserved-PC native arithmetic profile.
The complete reporter algorithms, their source joins and the separate 28-byte
environment instructions still require implementation and validation.
