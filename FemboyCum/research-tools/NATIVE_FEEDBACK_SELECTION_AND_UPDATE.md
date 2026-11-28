# Native selection, update and helper joins

The required native policy route enters selection `41348A60` and update
`413FD8F0` from the larger reader's actual CALLs. Feedback and both cache
wrappers expose this route through required source bundles. Each recovered
child owns its physical frame and return; no opaque completion is added around
source calls. The older explicit-boundary APIs retain their separate scope.

| Source entry | Selected instructions | Instruction bytes | Physical CALL sites |
| --- | ---: | ---: | ---: |
| Selection `41348A60` | 852 | 3,754 | 43 |
| Update `413FD8F0` | 761 | 3,431 | 29 |
| Angle vectors `41574070` | 105 | 459 | 6 |
| Normalization `41573730` | 98 | 439 | 7 |
| Angle difference `41573C40` | 127 | 571 | 10 |
| Direction angles `41575170` | 67 | 284 | 2 |
| Actor resource `41B68FE0` | 133 | 453 | 7 |
| Filter constructor `41B7FCA0` | 11 | 34 | 0 |
| Bounds `412F6F30` | 527 | 2,199 | 18 |
| Vector rotation `41574FB0` | 106 | 441 | 6 |
| History preparation `413F3AC0` | 634 | 2,571 | 25 |
| Context lookup `41343B20` | 6 | 19 | 0 |
| Entry test `413FFE80` | 738 | 3,068 | 31 |
| Time outer entry `414F2D80` | 83 | 349 | 8 |
| Scalar `4136DF20` | 978 | 4,525 | 24 |

These are selected successful-wrapper graphs. Cold source branches are
included where reached by this projection. Excluded opaque alternatives stop
at their actual branches with prior effects retained. Counts do not include
callee instructions or imply general fault/unwind support.

## Selection

Selection owns the aligned frame, four cold property routes, both diagnostic
formatters, current geometry, ranking, full integer conditions, saved GP/FS0
and plain RET. Property92, classifier37, suppression10, angle vectors105,
normalization98, difference127 and direction67 enter recovered source.

The engine operand at `41349187` remains a required current binding. The
wrapper's 23 replaced bytes at `4134918B` are explicit NOPs. Seven opaque
guard alternatives retain their actual reached prefixes. Engine virtual28/48,
CRT initialization, atan2/fmod and sine/cosine remain exact named algorithms;
they provide physical outputs and actual returned native metadata.

## Update

Update owns the aligned 280h-byte frame, current history/bank decisions,
action publication, geometry and scalar comparison policy, four distinct
FSTP32 sites, cookie and RET12. Its four supported guard branches select the
actual actor-pointer and PEB-check domains. The two engine interface operands
at `413FE387` and `413FE465` are required separately; the wrapper's four NOP
spans preserve their exact physical instruction effects.

Filter11, actor resource133, suppression10, classifier37, direction67 and cookie4 enter source
directly. The filter loads its three formals before publishing any object
field, retains the literal vtable, and preserves integer conditions and FP.
Resource133 includes the 44 cold instructions beyond its earlier warm89
projection, native property lookup, signed WORD index and actual virtual08
phase. The required update source bundle also enters real Bounds527,
History634 and Scalar978 before any opaque-call guard. Bounds includes cold
setup and two real rotation106 calls. History directly uses property92,
suppression10 and context6; Scalar directly uses property92 and adjustment402.
The required reader policy now consumes this update bundle. History's required
bundle also enters entry test738/index79, and scalar's required bundle enters
primary trace103. The older
ordinary update overload retains its explicitly bounded helper dependencies.
The additional connected Update bundle requires a connected History entry
route (index, lookup and all five matrix children) and Scalar's primary plus
without-target trace pair. Its fixture checks History's sentinel path; a
separate History fixture executes the complete nested matrix path. Existing
Feedback/cache/reader now also have connected overloads that require this
newest bundle. Their earlier policy APIs retain the preceding source contract.
Scalar's connected bundle now also requires Gate112, Factor338 and Loss505,
with their separately supplied child origins. The full Scalar fixture enters
all three; outer Update cases reach Gate's native pow/source FSTP while keeping
unreached factor/loss native primitives unavailable.
The required Loss bundle now enters Exit532 source, which directly owns its
Filter11 and Primary103 calls. The required Lookup/Generator bundle also
enters Growth106 source. See the [growth and exit source record](NATIVE_HISTORY_GROWTH_AND_SCALAR_EXIT.md).
The required Loss bundle now also enters Relation941 at both original CALLs,
retaining its physical RET4 and the caller's original successors. See the
[relation source record](NATIVE_CANDIDATE_RELATION.md).
Native pow, movement and actual engine/client/CRT algorithms remain
named dependencies.
See [connected helper behavior and remaining children](NATIVE_FEEDBACK_CONNECTED_HELPERS.md).

## Floating-point helpers

Angle helpers issue individual scalar, packed and x87 instruction requests
against the current shared state. Each actual x87 memory instruction receives
its own execution metadata. An evidence address never substitutes for an
unavailable runtime PC, selector or opcode.

Difference127 returns actual ST0 through its ten-byte cookie spill and reload.
FLD80/FSTP80 preserve complete encodings, including signaling and unsupported
patterns, with full tag/TOP and checked-store semantics. MINSS/MAXSS retain
upper lanes, and quiet packed equality retains its four independent masks.
Numerical adapters execute one authored instruction in a saved host FP image;
they remain test-only. Unmasked delivery cases are protocol probes, not
observations of original process traps or native OS continuation.

RSQRTSS36 supplies only a unary low32 delta and preserves lazy upper96 and
control/environment state. Its test adapter acquires no virtual MXCSR or old
destination value. Positive normal estimates are checked against the Intel
relative-error bound, with special encodings and source forms checked
separately. Host control tests respect the actual FXSAVE MXCSR mask.

CMPNEQSS37 adds a quiet scalar comparison: one complete low32 mask and whole
MXCSR delta, with upper96 left lazy. Its three test-only adapters cover
aliased/distinct registers and captured memory. Protocol tests check mapped
unmasked delivery without executing original exception paths.

## Connected validation

The preceding combined checkpoint passed **37 native suites / 3,826,824
authored checks**. The expanded connected-helper result passes **43 suites /
3,843,815 checks**, as recorded in [VALIDATION](../VALIDATION.md). Both records
use strict MSVC x86/SSE2 and
remain separate from the historical 80-suite record.

The cache/reader/selection fixture and full Feedback route consume actual
query state, reach the real selection body and publish its literal result
and current stamp. Outer Feedback retains the actual query-returned FS0;
the reader restores the value it saved in its physical frame.
Completed-reader and completed-selection callbacks reject that path. The
reader's vector fixture also enters the real collector, append, insertion and
destruction bodies, checking allocation/copy/release operands and ordered
option values through final descriptor cleanup.
The update fixture enters the real reader, update, actor-resource133,
History634, Bounds527, Scalar978 and empty-ring collector, producing
action2/reason5 and publishing result2 with the current cache stamp. All
completed reader/update/history/bounds/scalar/resource/collector callbacks
reject that path. Actual query, entity, model, trace and target-gate primitives
supply only their own physical effects and returned phases.

Dedicated fixtures compare actual executed address sets against the selected
graphs and assert independent raw values, current returned GP/ESP/FS0,
aliased storage, partial writes, lazy unavailable inputs and failed primitive
prefixes. The current aggregate test record is kept in
[VALIDATION](../VALIDATION.md); historical checkpoints retain their own scope.

Independent static byte/source reviews use the pinned core
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
No original core or game instructions were executed. Worker/runtime adoption,
named external algorithms, native fault/unwind delivery and gameplay remain
unfinished. The excluded exponent table still blocks the complete DLL.
