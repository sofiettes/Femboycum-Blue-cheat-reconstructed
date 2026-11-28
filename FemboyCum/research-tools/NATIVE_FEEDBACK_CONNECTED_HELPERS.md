# Connected native history, bounds and scalar helpers

I connected update's actual history, bounds and scalar CALLs to their recovered
source bodies. The required reader policy bundle now requires that update
source bundle, so the same route is available through both caches and Feedback.
Recovered children receive the current CPU, floating-point and condition state;
each owns its frame and return without an enclosing opaque completion.
The earlier ordinary APIs retain their explicit child boundaries.

The earlier combined focused checkpoint passed **43 suites / 3,843,815 authored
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
| History lookup `4135F0E0` | 278 | 899 | 5 | 1,616 |
| History generator `41343200` | 421 | 1,857 | 9 | 875 |
| Without-target trace `4136F1D0` | 768 | 3,209 | 20 | 4,777 |
| Target gate `413724B0` | 112 | 450 | 1 | 811 |
| Scalar factor `41370710` | 338 | 1,167 | 15 | 3,229 |
| Scalar loss `41371D00` | 505 | 1,765 | 10 | 3,857 |
| History growth `4134E3E0` | 106 | 293 | 8 | 11,533 |
| Exit finding `413715B0` | 532 | 1,609 | 13 | 3,311 |
| Movement trace `4146B100` | 132 | 436 | 2 | 4,833; standalone, parent adoption open |
| Candidate relation `41B70A30` | 941 | 3,929 | 48 | 5,383 |

Counts describe the selected ordinary successful-wrapper graphs, including
their cold initializers. They exclude callee instructions. Executed address
sets match the selected graphs, and independent reviews checked the pinned
core bytes, wrapper changes and source semantics. Unsupported opaque branches
reject after their completed prefixes.

## Required update route

The required Loss source bundle now also enters
[Relation941](NATIVE_CANDIDATE_RELATION.md) at both actual CALL sites, with
child-owned RET4. Its 5,383-check standalone suite covers the complete selected
body; affected ordinary and connected parent regressions are recorded separately.
The affected checkpoint passes 16 suites / 28,736 checks, including the
1,062-check joined Loss/Relation fixture with both real CALLs and no completed
relation/exit callback.

The newest [growth and exit connections](NATIVE_HISTORY_GROWTH_AND_SCALAR_EXIT.md)
extend the required generator and loss bundles and pass 21 affected suites /
52,228 checks. The preceding Scalar
connection checkpoint passed 13 affected suites / 21,622 checks. Full Scalar
source owns the reached Gate/Factor/Loss/Exit calls, and connected Update
requires that bundle through the outer reader and caches.

The preceding connected checkpoint passed 20 focused suites / 48,136 checks.
The preceding outer Feedback/generator checkpoint passed 17 affected suites /
39,699 checks, including ordinary outer API regressions. Its connected route
now requires generator-owned lookup through EntryTest, alongside the bundles
below.
`TargetFeedbackUpdateConnectedNativeComponents` requires bounds, connected
History and the Scalar connected bundle, with distinct origins for both Scalar
calls. The earlier required source bundle below retains its narrower scope.

| Connected bundle | Required recovered children |
| --- | --- |
| Entry-test matrix | Index79 and all five Matrix746 calls |
| Generator source | Growth106 |
| Lookup source | Generator421 with required Growth106 |
| Entry-test connected | Matrix bundle plus source-owned Lookup278/Generator421 |
| History connected | EntryTest's complete connected bundle |
| Scalar trace pair | Primary103 and without-target768 |
| Loss source | Exit532 with Filter11/Primary103, plus Relation941 |
| Scalar connected | Trace pair, Gate112, Factor338 and source-owned Loss505/Exit532/Relation941 |
| Update connected | Bounds527, connected History and Scalar connected |
| Reader connected | Selection852, connected Update and baseline source children |
| Cache connected | Connected reader and compact/collection source |
| Feedback connected overload | Both connected cache entries |

The connected EntryTest fixture passes 5,694 checks, and its matrix-only fixture
passes 6,157. History's connected fixture passes 3,939 checks, reaches the
lookup's real virtual calls and verifies all five corrected matrix banks.
Update's connected fixture passes 103 checks for the actual History sentinel
route, with positive and fallback decisions; it leaves the unreached nested
dependencies unavailable. These separate fixtures establish different paths.

The outer connected update fixture passes 1,803 checks through 16 cache
and 16 complete Feedback stack residues. It checks literal action/result/reason
and stamp publication, physical saves/returns/FS0 and nested native failure
poisoning. The connected selection fixture passes 110 checks through cache and
Feedback. Both receive the required connected bundles above, with no completed
reader or calculation fallback.

The full Scalar fixture passes 1,283 checks, entering Gate, Factor and Loss
source, including one path through all three, real Exit/Filter/Primary and the
trace/adjustment bodies. Whole Exit callbacks throw.
Physical RET32, plain RET plus caller cleanup and RET4 remain child-owned.
Genuine origins for factor's two FSTPs/final FLD and loss's four FSTPs are
independent from the parent's origins. Direct and outer Update cases also
reach Gate's actual native pow and source FSTP; their Factor/Loss primitives
stay unavailable because those particular corridors do not reach them.
The Scalar trace join passes 2,449 checks, including all 84 published trace
bytes before the gate, physical caller cleanup, 16 stack residues, returned
phases, equality/NaN nonpublication, partial stores and actual failure poison.

`TargetFeedbackUpdateSourceNativeComponents` requires the existing update
components plus bounds527, a history source bundle and a scalar source bundle.
It carries independent origins for both scalar children. Source dispatch
happens immediately after the actual CALL store, before any opaque-call guard
can be created.

| Required bundle | Direct recovered child |
| --- | --- |
| History source | EntryTest738 through its required source bundle |
| Entry-test source | History index79 |
| Scalar source | Primary trace103 |

The ordinary shared/boundary overloads remain available with their separate
contracts; these required source bundles do not fall back to whole-child
callbacks.

The direct update fixture passes 318 checks. Real bounds source reads its
model/header data and produces the geometric output. History takes its actual
sentinel return. Scalar reads an initial value of 10, issues its actual trace
and target-gate calls and returns through FLD32; a later scalar invocation
reads the current zero value. This produces action 2. A separate case with
both initial values zero produces action 1. Whole-history, bounds, scalar and
resource callbacks throw if reached. These cases establish the connected
paths; they do not cover every combination of the children's branches.

The cache/reader/update fixture passes 58 checks through these same required
children and the real empty-ring collector. It publishes action/result 2,
reason 5 and the current cache timestamp. The cache/full-Feedback selection
fixture retains 110 checks. Both paths reject completed reader, selection or
update callbacks. Actual query, entity, model, trace and other named primitives
provide only their own issued call's physical effects and returned metadata.

The 646-check history/entry fixture enters real EntryTest738 and index79,
preserves the raw input pair's high bytes across 16 stack alignments and
executes all five copy/process-bank sequences. History returns its own saved
FS0 word. An unavailable upper EAX after the last actual matrix child remains
lazy through EntryTest's MOV AL and History's TEST AL. A failed actual nested
primitive retains its checked prefix and poisons shared state across both
recovered callers.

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
callee removes four physical arguments. The required scalar bundle enters
this body directly: Primary's plain RET leaves its five caller-owned words,
then Scalar executes its own ADD ESP,14h. The connected fixture rejects the
completed-primary callback and obtains trace writes only from the actual
engine call's physical output pointer.

Matrix746 owns its aligned frame, FS0, vector policy and RET12, directly using
suppression10, angle105 and property92. Both client targets come from their
separate surviving signature operands. The client adjustment remains an
exact void native dependency: the historical client755 bytes were not
available for fresh verification. The 41346890 error leaf contributes three
separate source rows; its unexpectedly returning terminal case is a protocol
probe that stops at INT3. The connected EntryTest route now enters all five
matrix calls directly; connected History reaches that EntryTest route.

Lookup278 owns the shared integer SIMD reduction, successful-wrapper guards,
live entity-list operand, signed history scan, actor-cache publication and real
cookie child. Generator421 owns its actual frame, all four classifier calls,
two separately supplied genuine FSTP origins and physical RET4. Its parent
lookup route enters that generator and its required Growth106 source directly.
Its separate join passes 2,969 checks, including full records, both
normalizations, actual growth allocation/fill/copy/disposal and physical
returns. EntryTest's connected fixture also exercises a source-filled record
through lookup and all five matrix calls. Fill, movement, fmod and allocator/CRT
internals remain named native boundaries. Without-target768 owns both cold properties, exact trace
storage and current physical phases, using existing scalar/packed FP opcodes.

RSQRTPS38 overwrites the complete destination vector without consuming the old
destination or virtual MXCSR. Its 4,094 checks cover all three source forms,
estimates, special encodings and malformed deltas. CMPLEPS39/CMPLESS40 use
signaling predicate 02 with complete lane masks and IE/DE status handling.
Their 2,668 checks distinguish quiet and signaling NaNs, preserve scalar
upper96, and cover aliases, controls, snapshots and protocol-only delivery.
All nine numerical adapters are test-only and restore the saved host image.
The preceding combined record passed 49 suites / 3,856,037 authored checks.
The subsequent nested-source checkpoint passes seven focused suites / 13,951
checks, including the new connections and relevant ordinary parent suites.

## Remaining boundaries

The standalone [movement trace132](NATIVE_MOVEMENT_TRACE.md) entry now has
independent source and strict test validation. Its complete 2,479-row movement
parent and Generator's movement connection remain open.

History's time, state-constructor and matrix-processing children still use
exact named boundaries. Its required entry-test route now enters source.
The outer time body has independent validation; its adoption and the
controller/predicate/tick shared-state graph remain open.
Scalar's connected route enters real Gate112, Factor338 and
Loss505/Exit532/Relation941, alongside the trace pair, property, adjustment and
armor source. Native pow and actual virtual/client/CRT/formatter effects remain named
dependencies. Older Scalar routes retain their stated narrower boundaries.
The connected Feedback/cache/reader overloads
require the newest update bundle; the older policy overload keeps its narrower
source contract.
The unfinished constructor and time-controller implementations are excluded
from this checkpoint.

Worker/runtime adoption, native OS fault/unwind continuation and gameplay are
unfinished. The excluded exponent table still blocks the full DLL build.
See [validation](../VALIDATION.md) and the
[selection/update source record](NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md).
