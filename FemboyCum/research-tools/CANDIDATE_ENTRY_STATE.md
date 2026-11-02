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

## Recovered behavior

State construction initializes the accessed 48-byte prefix while preserving
bytes 1 through 3. Time selection, cached properties, actual engine calls and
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

The strict MSVC x86 suite passes **342 authored checks**. Independent review
covers the complete source, fixtures and native joins. Numeric cases include
analytic chain grids, segment lengths, endpoints, binary64 thresholds,
unordered values, signed zero and both real processor-to-client paths. Other
cases cover masks, retained bytes, captured dispatch targets, index boundaries,
missing bindings and actual callee failures.

The [entry test](CANDIDATE_ENTRY_TEST.md) can call the real processor at all five
bank sites. [Baseline history preparation](CANDIDATE_HISTORY.md) calls the real
state constructor and processor through that same storage and required inputs.
These connections retain the enclosing source decisions.

Live engine/CRT bindings, native ABI/SEH/unwind, cold initialization, complete
floating-point status/payload parity and full core/gameplay acceptance remain
unfinished. Tests execute authored source; the portable release still uses its
original compiled core.
