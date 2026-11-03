# Native runtime math and FP state

The reconstructed `42030090` math source is used directly by native Settings.
It owns **217 selected rows** across five bodies: dispatch 68, fallback 79,
control setter 18, classifier 41 and rounding 11. Source retains the actual
CALLs, argument memory, prologues, current registers, FP administration and
returns. It does not execute the original binary.

## Argument memory and return data

Settings stores each eight-byte argument before its actual CALL. Math reads
that argument above its current return word and retains all three fast rewrite
routes. These are observable writes to the shared stack, not just a numeric
ceiling result. The coupled Settings fixtures redirect the saved parent frame
through a real reporter and show a second math rewrite changing a later owned
Settings word read and final policy byte.

The mathematical result is captured x87 raw80 data. Settings' actual FSTP32
narrows it, then its scalar integer conversion runs. Native EAX remains the
actual source GP value and is never overwritten with those auxiliary result
bits. Reporters can change argument/frame data; the later reads use the actual
returned GP/ESP/FS0 and live checked storage rather than old frame seeds.

## Instruction and reporter boundaries

`candidate_native_fp.hpp` declares the shared FP and condition state, one-step
instruction backend and named reporter boundaries. Source captures each
reached operand, validates its architectural result/status shape and commits
the defined effects in order. It tracks x87 values/tags/control/status and
MXCSR/XMM metadata without replacing unknown inputs with zeroes.

Four appended scalar operations support Settings: CVTSI2SS, MULSS, CVTSS2SD and
CVTTSS2SI. They preserve unconsumed upper-lane metadata. A normal CVTTSS2SI
requires a produced full four-byte GP result. Delivered exceptions record
their specified status and leave the normal result flow.

The named precision/error reporter algorithms and native OS continuation are
still external boundaries. Their calls coordinate shared CPU, FP and condition
state, preserving actual CALL/argument mutations and failed prefixes. The
Settings index-error calls use the same failure-only joint guard and cannot
complete normally. Existing ABI/data interfaces and vtables remain unchanged.

## Diagnostic address trace

`runtime_math_trace.hpp` deliberately exposes `RuntimeMathSourceTrace` and
`evaluate_runtime_math_source_traced`. This diagnostic API records reached
source addresses without adding GP/FP input acquisition or a policy result.
It is distinct from the renamed Settings test-access copy. The ordinary math
entry uses the same source body with a null trace; the diagnostic API remains
available in the math library.

## Tests and limits

| Suite | Checks | Dynamic coverage |
| --- | ---: | --- |
| Runtime math | 278 | 208 of 217 selected source rows |
| FP state | 374 | State/result/condition contracts |
| Scalar SSE extension | 605 | Four scalar operations and sparse lanes |
| Native Settings | 1,217 | All 221 selected rows, both real math calls |

The nine unvisited code8 error-dispatch rows are `42048A52`, `42048A55`,
`42048A5B`, `42048A5C`, `42048A5F`, `42048A61`, `42048A65`, `42048A68` and
`42048A6A`. Their presence in source is not a dynamic acceptance claim.

`runtime_math_fixture_fp.cpp` and its fixture header are test-only. The backend
is compiled into the Settings, math and scalar test executables and is excluded
from production archives. Its authored instruction probes cover masked,
gradual-underflow numeric fixtures. They do not supply a full production/runtime
FP binding, complete control/status/trap/environment mapping, general unmasked
behavior, reporter algorithms or native OS/fault/SEH/unwind delivery.

The matching strict x86 checkpoint passes **66 suites / 381,920 checks** with
all 62 preceding counts unchanged. [Build commands](../BUILDING.md#native-settings-and-shared-math-targets)
and [validation scope](../VALIDATION.md#native-settings-runtime-math-and-fp-state-2026-11-03)
cover the independent targets. The full Worker, live runtime inputs, resolver,
ragebot, anti-aim and gameplay acceptance remain unfinished. The portable
release still uses the original compiled core; the excluded exponent table
continues to block a standalone full reconstructed DLL.
