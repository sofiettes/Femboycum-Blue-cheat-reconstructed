# Entry state and matrix processing

`fc_candidate_entry_state` implements state construction, matrix processing and
the complete client correction math reached by the supplied October 22 package.

| Body | Address | Matched instructions |
| --- | --- | ---: |
| State constructor | `0x41B65AC0` | 780 |
| Matrix processor | `0x41B6D170` | 667 |
| Angle vectors | `0x41574070` | 105 |
| Index failure boundary | `0x41346890` | 3 |
| Suppression getter | `0x41B8AD90` | 10 |
| Bound client adjustment | client RVA `0x7E7560` | 147 |
| Client solver | client RVA `0x7E7780` | 487 |
| Client basis helper | client RVA `0x7E73A0` | 107 |
| Client sqrt and absolute-value helpers | client RVAs `0x1A72B0`, `0x1A4210` | 14 |

IDA Pro 9.4 matches **2,372 instructions**, including 52 core caller joins.
The body total is 2,320. A separate lane audit checks every consumed or stored
SIMD lane, including values retained across the small math helpers and poisoned
by external calls.

## Complete native processor and client graph

`candidate_entry_state_native.cpp` implements the explicit native route
`process_candidate_entry_matrices_with_abi_ordinary`. Its selected closure is
1,530 source-owned rows: processor 667, angle 105, client adjustment 147,
solver 487, basis 107, two small helpers 14 and the three-row index boundary.
The source calls the shared ten-row suppression entry, giving 1,540 rows in the
connected selected graph. The separate native constructor below owns its
780-row entry; the ordinary constructor route remains available.

Each closed entry validates the issued call and physical ESP before its first
effect. The source owns its real prologues, alignment and saved words, nested
CALLs, virtual FS0, current GP/ESP, POPs and native RET cleanup. Arguments and
redirected stack/object aliases use one checked storage view. Actual external
calls consume lazy primitive-entry data and require exact returned values when
later source uses them; no calling-convention preservation is supplied.

`candidate_entry_angle_vectors_with_native_entry_ordinary` owns the complete
105-row entry using the explicit entry-aware sine/cosine methods. Missing
bindings fail at the actual call with completed source writes retained. The
previous context-only ABI route remains available separately.

All 48 fixed-address constant operands now read actual live checked storage at
the instruction's width and alignment. Production has no constant fallback
table. Core and preferred-address client inputs stay distinct; the latter name
the corroborated historical client source, not an assumed current host module.
Only the fixture seeds those known test bytes.

The dedicated native suite passes **972 checks**, alongside unchanged State
**353** and angle ABI **343**. It exercises the actual public processor and
angle entries, plus exact internal client bodies through a test-only translation
unit. That translation unit renames the two public exports before including the
same source; no production test-access methods or replacement policy are added.
Fixtures cover native register/stack effects, source aliases, exact live
constants, missing bindings and retained failure prefixes.

The supported numeric domain remains strict SSE2 nearest/even, masked exceptions
and gradual underflow. Complete FP control/status/traps, native SEH/unwind,
cold runtime bodies, actual runtime acquisition and Worker adoption remain
unfinished. The complete native final-preparation parent now calls this graph
directly; see [native final preparation](CANDIDATE_FINAL_PREPARATION.md). This does not establish a source-built
core, complete resolver or gameplay acceptance.

## Complete native constructor

`candidate_entry_state_constructor_native.cpp` adds
`construct_candidate_entry_state_with_abi_baseline_ordinary` to the existing
State library. It owns all 780 selected rows, the real aligned frame and saved
registers, virtual FS0, four formatter CALLs, the captured engine virtual174
CALL, current-register POPs and RET12. ECX supplies the output token and the
actual native stack supplies actor, time bits and the raw option DWORD.
No typed argument overlay or post-frame input is added.

Every global, diagnostic vector, object and CPU-stack access uses checked live
storage. Seven FS2C loads acquire actual per-occurrence array words. The PEB
hook and surviving engine MOV consume the established explicit runtime inputs.
The three ROR32 identities preserve register metadata without querying it.
The separate constructor effects class supplies only the actual engine AL
result through immutable lazy entry metadata; the existing State vtable is
unchanged. Normal engine completion overlays AL alone, never a guessed EAX.

The dedicated native constructor suite passes **331 checks**, covering all
four diagnostic routes, both engine outcomes, raw NaN/subnormal/negative-zero
bits, directional write-only and short storage, output/argument/frame aliases,
changed actual GP/ESP/FS0, saved cells, return cells and failure prefixes.
The actual History caller's returned SIMD/conditions are dead before fresh
source definitions. The complete [native EntryTest controller](CANDIDATE_ENTRY_TEST.md)
now calls the real processor at all five bank sites. Enclosing native History
adoption remains unfinished.

## Recovered behavior

The constructor's own field stores initialize the accessed 48-byte prefix and
leave bytes 1 through 3 untouched; frame, save or output aliases can still
change them. Time selection, cached properties, actual engine calls and
later actor reads retain their native order. The surviving engine operand at
`0x41B664BC` requires the actual resolved `VEngineClient014` token; effective
PEB inputs represent successful wrapper setup.

Matrix processing retains masks, metadata bounds, correction arithmetic,
interpolation and both client correction calls. Signed metadata counts below
257 include supported counts above 128. The index-128 terminal applies at the
actual selected flagged-bank access, after any earlier matrix writes.

The two signature operands bind the same matched client adjustment function.
Its wrapper, solver, basis construction and small math helpers are implemented
directly. Matrix updates retain literal SSE/double precision, comparison order,
cached targets, aliases and partial writes. Actual caller frames and the client
functions' original argument base remain separate required inputs.

## Validation and integration

The strict MSVC x86 suite passes **353 authored checks**. Independent review
covers the complete source, fixtures and native joins. Numeric cases include
analytic chain grids, segment lengths, endpoints, binary64 thresholds,
unordered values, signed zero and both real processor-to-client paths. Other
cases cover masks, retained bytes, captured dispatch targets, index boundaries,
missing bindings and actual callee failures.

The [entry test](CANDIDATE_ENTRY_TEST.md) can call the real processor at all five
bank sites. [Baseline history preparation](CANDIDATE_HISTORY.md) calls the real
state constructor and processor through that same storage and required inputs.
These connections retain the enclosing source decisions.

Live engine/CRT bindings, complete native SEH/unwind, cold initialization, complete
floating-point status/payload parity and full core/gameplay acceptance remain
unfinished. Tests execute authored source; the portable release still uses its
original compiled core.

## Constructor argument addresses

The constructor's option byte uses the actual pointer formed from current BP.
The following scalar load uses CPU-stack storage only when the source CMOV
selects the argument pointer; option zero retains the object clock path. The
source preserves raw bits and acquires neither high option bytes nor an unused
time argument. The separate 136-check public-entry regression covers both
incomplete argument envelopes and 32-bit address wrap, plus all four formatter
blocks and the actual engine call. The original 331-check suite is unchanged.
