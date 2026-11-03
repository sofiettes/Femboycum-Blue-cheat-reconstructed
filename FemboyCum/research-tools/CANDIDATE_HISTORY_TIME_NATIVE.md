# Native Time getter and tick calculation

The complete native Time entry connects the recovered settings and resource
policy to the actual tick calculation. It shares the existing entity-handle,
actor-resource and cookie source with the native generator.

| Entry | Scope | Selected rows |
| --- | --- | ---: |
| `414F2D80` | Time getter and query/controller calls | 41 |
| `414F2A50` | Settings, resource and limit policy | 123 |
| `414F2760` | Resource predicate and partial AL result | 53 |
| `414E20F0` | Cache, engine float and tick arithmetic | 100 |
| `413130E0` | Existing entity-handle query | 76 |
| `41B68FE0` | Existing actor-resource query | 89 |
| `41DA7C5C` | Existing cookie comparator | 4 |
| **Total** | **Connected selected source graph** | **486** |

Installed IDA Pro 9.4 corroborates the four Time bodies and their closed call
joins against the unchanged loaded image. The complete
[native EntryTest controller](CANDIDATE_ENTRY_TEST.md) now calls this Time graph.
The ordinary history APIs remain available separately; the complete selected
[native History entry](CANDIDATE_HISTORY.md#complete-native-entry-preparation)
now also calls this graph. Native Worker integration remains open.

## Entry and runtime bindings

`candidate_history_time_with_abi_baseline_ordinary` receives an issued native
CALL, shared ABI state, collection effects, Time components and wrapper
operands. Its result is the actual EAX state. The components provide the
existing generator bundle, per-occurrence TLS-array reads and a separate
actual virtual30 binding. Existing primitive interfaces and vtables do not
change.

The source owns argument reads, saved registers, aligned and ordinary frames,
virtual FS0, CALL words, current-register reloads, POPs and plain RET. The
getter's reserved DWORD is never initialized or read. The controller and
predicate consume actual stack arguments. Query/resource forwarding exports
retain their existing late frame checks; their parent-origin token identifies
the caller's actual pre-CALL ESP and supplies no argument or frame overlay.

The virtual30 binding receives immutable incoming GP metadata and the captured
table and target after the real two-byte CALL-EAX. It returns the auxiliary
binary32 result of the caller's FSTP, separately from native EAX. Source writes
that value through current SI and then performs a fresh MOVSS from storage.
Returned GP, stack and exception-chain data remain lazy until source uses them.
Missing required data fails at its reached instruction.

## Tick arithmetic and live operands

The tick helper retains the signed 64-bit multiply and magic-division sequence,
which computes the signed counter remainder modulo 150. Cache addressing and
subsequent integer arithmetic wrap at 32 bits. Both cache paths execute the
actual engine call. The cache-hit path still reads its incoming argument
before consulting the cached result and uses the recovered signed CMOV rules.

Each path reads three actual binary32 operands from checked storage:

| Address | Original raw bits | Use |
| --- | --- | --- |
| `4205AA00` | `3A83126F` | Engine factor, approximately 0.001 |
| `4205A554` | `3F800000` | Upper clamp 1.0 |
| `4205A518` | `3F000000` | Half offset 0.5 |

These are six separate fixed-address load sites. They are not a production
constant table. The timing interval is another actual scalar read. MAXSS and
MINSS preserve their second-operand rules for NaN and equal values; CVTTSS2SI
retains its indefinite integer result. Numeric acceptance is bounded to
strict SSE2 with masked exceptions and gradual underflow.

## Tests and limits

The dedicated suite passes 1,294 checks. It invokes the actual linked public
Time entry 57 times, including 39 complete returns and 18 required failures.
Those cases execute the real query/resource/tick graph, original-factor
rounding cases, target/spill aliases, missing constants and failed engine
calls. Separate tests enter the exact anonymous helpers and use a renamed
source copy to trace all 317 selected Time rows. The trace hook and access
object are excluded from production archives; row coverage supplements the
public-entry behavioral checks.

Tests compare signed remainders with an independent modulo oracle and cover
negative counters, wrap and CMOV boundaries, NaN and signed-zero inputs,
CVTT indefinite results, actual returned registers and FS0, dynamic POP/RET,
immutable call metadata, unread reserved bytes, cookie-global changes and
missing or short 1/2/4-byte directional storage. Each fixed scalar-load site
has a reached failure-prefix case. The baseline uses original factor
`3A83126F`; unit factor 1.0 appears only as an explicit authored mutation.

The selected initialized path accepts a zero local pointer or one greater
than `3FFFF`, with warm TLS epochs. Reached cold or unsupported successors
fail with the completed source prefix retained. Runtime acquisition, full FP
control/status/traps and native unwind remain unfinished. The fixtures run
reconstructed source rather than the original image. This does not establish
the complete resolver, ragebot, anti-aim or a source-built core. The portable
release continues to use its original compiled core.
