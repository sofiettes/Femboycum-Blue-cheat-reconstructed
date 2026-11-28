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
| History index `413341E0` | 79 | 212 | 2 | 657 |
| Primary trace `4136FFA0` | 103 | 312 | 2 | 727 |
| Matrix processing `41B6D170` | 746 | 3,008 | 13 | 3,878, including its separate 3-row terminal |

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

## Index, primary trace and matrix entries

The required `CandidateEntryTestSourceNativeComponents` bundle enters the
79-row index body directly. A 198-check connected fixture uses its actual
cached flag-byte decisions, cookie and physical return, then enters lookup
and all five matrix-bank sequences. The completed-index callback is unused.
The index's independent suite also checks signed comparison extremes, current
returned ESI/EDI/ESP, partial writes and the required live virtual30 operand.

Primary103 constructs the Ray fields from five physical formals and calls the
captured engine virtual14 target. Unwritten padding remains supplied backing.
It owns the aligned frame, cookie, saved words and plain RET; its engine
callee removes four physical arguments. Scalar's adoption of this source is
subsequent work.

Matrix746 owns its aligned frame, FS0, vector policy and RET12, directly using
suppression10, angle105 and property92. Both client targets come from their
separate surviving signature operands. The client adjustment remains an
exact void native dependency: the historical client755 bytes were not
available for fresh verification. The 41346890 error leaf contributes three
separate source rows; its unexpectedly returning terminal case is a protocol
probe that stops at INT3. Matrix adoption in entry test/history remains open.

RSQRTPS38 overwrites the complete destination vector without consuming the old
destination or virtual MXCSR. Its 4,094 checks cover all three source forms,
estimates, special encodings and malformed deltas. CMPLEPS39/CMPLESS40 use
signaling predicate 02 with complete lane masks and IE/DE status handling.
Their 2,668 checks distinguish quiet and signaling NaNs, preserve scalar
upper96, and cover aliases, controls, snapshots and protocol-only delivery.
All nine numerical adapters are test-only and restore the saved host image.
The current combined focused record is 49 suites / 3,856,037 authored checks.

## Remaining boundaries

History's entry-test, time, state-constructor and matrix-processing children
still use exact named boundaries in this required update route. The new entry
test and time bodies have independent validation; their adoption is subsequent
work. Time's controller/predicate/tick shared-state graph remains in progress.
Scalar still names its primary/without-target traces, target gate, loss,
factor and pow algorithms, plus actual virtual/CRT/formatter calls.
The unfinished constructor and time-controller implementations are excluded
from this checkpoint.

Worker/runtime adoption, native OS fault/unwind continuation and gameplay are
unfinished. The excluded exponent table still blocks the full DLL build.
See [validation](../VALIDATION.md) and the
[selection/update source record](NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md).
