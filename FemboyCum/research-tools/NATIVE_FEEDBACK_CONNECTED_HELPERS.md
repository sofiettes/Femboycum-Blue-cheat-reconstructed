# Connected native history, bounds and scalar helpers

I connected update's actual history, bounds and scalar CALLs to their recovered
source bodies. The required reader policy bundle now requires that update
source bundle, so the same route is available through both caches and Feedback.
Recovered children receive the current CPU, floating-point and condition state;
each owns its frame and return without an enclosing opaque completion.
The earlier ordinary APIs retain their explicit child boundaries.

The combined focused checkpoint passes **43 suites / 3,843,815 authored
checks** under strict MSVC x86/SSE2. This includes the preceding 37 focused
suites and six added helper/join suites; it is separate from the historical
80-suite record.

| Source entry | Selected instructions | Instruction bytes | CALL sites | Authored checks |
| --- | ---: | ---: | ---: | ---: |
| History `413F3AC0` | 634 | 2,571 | 25 | 5,217 |
| Context lookup `41343B20` | 6 | 19 | 0 | Included with history |
| Entry test `413FFE80` | 738 | 3,068 | 31 | 3,365 |
| Time outer entry `414F2D80` | 83 | 349 | 8 | 897 |
| Scalar `4136DF20` | 978 | 4,525 | 24 | 3,371 |

Counts describe the selected ordinary successful-wrapper graphs, including
their cold initializers. They exclude callee instructions. Executed address
sets match the selected graphs, and independent reviews checked the pinned
core bytes, wrapper changes and source semantics. Unsupported opaque branches
reject after their completed prefixes.

## Required update route

`TargetFeedbackUpdateSourceNativeComponents` requires the existing update
components plus bounds527, history634 and scalar978. It carries independent
origins for both scalar children. Source dispatch happens immediately after
the actual CALL store, before any opaque-call guard can be created.

The direct update fixture passes 101 checks. Real bounds source reads its
model/header data and produces the geometric output. History takes its actual
sentinel return. Scalar reads an initial value of 10, issues its actual trace
and target-gate calls and returns through FLD32; a later scalar invocation
reads the current zero value. This produces action 2. A separate case with
both initial values zero produces action 1. Whole-history, bounds, scalar and
resource callbacks throw if reached. These cases establish the connected
paths; they do not cover every combination of the children's branches.

The cache/reader/update fixture passes 47 checks through these same required
children and the real empty-ring collector. It publishes action/result 2,
reason 5 and the current cache timestamp. The cache/full-Feedback selection
fixture retains 110 checks. Both paths reject completed reader, selection or
update callbacks. Actual query, entity, model, trace and other named primitives
provide only their own issued call's physical effects and returned metadata.

## Helper behavior

History preserves both raw input pairs, including their high bytes, builds
the inline state and performs the five physical matrix copy/process sequences.
Suppression10, property92 and context6 enter source directly. The context leaf
is a separate library and exports the native CMP conditions without acquiring
floating-point data.

Entry test includes its two cold properties, decoded formatter arguments,
five matrix banks, actual AL-only true return and full-EAX false returns.
Its shuffle operations capture only selected lanes before the final write.
Time includes both cold initializers and the real entity76/property92 calls;
its integer instructions leave FP input lazy and preserve the actual
controller result through the current stack/FS0 epilogue.

Scalar includes both cold property routes, the 54-byte trace copy, signed
counter/modulo arithmetic, branch-specific geometry and actual x87 return.
Property92, adjustment402 and armor779 enter existing source. Every reached
x87 memory instruction retains its separately supplied origin; evidence
addresses do not supply unavailable execution PCs, selectors or opcodes.

CMPNEQSS opcode 37 adds a quiet unordered scalar comparison with a complete
low32 Boolean mask, preserved upper96 and only the permitted IE/DE status
changes. Its 4,043-check suite covers three one-instruction test adapters,
special encodings, host-supported controls, lazy upper lanes, malformed
effects, stale preparation and protocol-only unmasked delivery. The adapters
remain outside production libraries.

The helper fixtures also check current returned registers and stack redirects,
physical argument/CALL aliases, partial stores, missing lazy inputs and failed
primitive prefixes. They execute authored source and numerical adapters;
the original core and game were not executed.

## Remaining boundaries

History's entry-test, time, state-constructor and matrix-processing children
still use exact named boundaries in this required update route. The new entry
test and time bodies have independent validation; their adoption is subsequent
work. Time's controller/predicate/tick shared-state graph remains in progress.
Scalar still names its primary/without-target traces, target gate, loss,
factor and pow algorithms, plus actual virtual/CRT/formatter calls.
The unfinished constructor files are excluded from this checkpoint.

Worker/runtime adoption, native OS fault/unwind continuation and gameplay are
unfinished. The excluded exponent table still blocks the full DLL build.
See [validation](../VALIDATION.md) and the
[selection/update source record](NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md).
