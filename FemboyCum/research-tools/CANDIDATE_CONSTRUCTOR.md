# Candidate construction and record insertion

`fc_candidate_constructor` implements the supported ordinary constructor,
record initializer and growth/insertion bodies. It directly calls the recovered
storage and population implementations. Its default collection call now invokes
the recovered entry collector and history graph directly.

| Native body | Implemented scope | Ordinary rows |
| --- | --- | ---: |
| `0x4149B660` | Metadata gates, collection, reserve, selection and population | 411 |
| `0x4148B3B0` | Record initialization, metadata gates and index/property stores | 305 |
| `0x414A4EC0` | Growth, insertion, record moves, destruction and publication | 169 |

## Live inputs and record writes

The constructor consumes seven live DWORD arguments. Actor, descriptor, mode,
option and population arguments are read at their native stages rather than
copied into an independent request. The actor passed to collection retains the
earlier snapshot across the index call; each record initializer consumes the
later actor argument. Descriptor snapshots and reloads likewise retain the
native order across local stores and callees.

Mode and option remain raw bytes. A nonzero mode selects entries only when the
raw option is zero. Mode zero bypasses the option test for a single or first
entry; later entries use the literal XOR, OR and compare-to-one sequence.
Noncanonical option bytes are not normalized to Boolean. Position flags are
canonical bytes; the other two flags retain their raw argument bytes.

The initializer writes the observed fields instead of clearing the whole
`0x170`-byte record. Incoming byte `1F` and ranges `6C..BF`, `C1..C7`,
`139..13B` and `16C..16F` survive. Rejected metadata clears the actor field;
accepted metadata stores the raw virtual index and signed property result.
Insertion initializes the new record before moving old records, then invokes
the real move/destruction bodies and publishes begin, end and capacity in order.

## Working frames and effects

Every invocation requires its own supplied mutable `0xB8`-byte data-local frame,
with an explicit x86 token and incoming bytes. The constructor and each nested
initializer have separate active frames. Frame and argument aliases resolve to
the same live backing storage; returned record references must name actual
record objects consistent with that storage. Failures preserve preceding
writes directly, without copying a completed result back afterward.

Both zero-offset diagnostic paths preserve the exact decoded buffers and
retained local bytes. The requested-count local at `90` overlaps the earlier
property-name buffer. Formatter views remain live through subsequent calls.
Initialized TLS guards retain their native cache/epoch read order.

Actual allocation, copy, disposal, virtual index, formatter and context/history
calls remain typed effects. The default `0x414B4220` call requires explicit
frame and runtime dependency bindings, then directly invokes the complete
recovered collector. It receives the actual output descriptor, cached actor,
raw mode, B/A values and the same shared storage resolver. Missing bindings
fail at consumption before collector stores; a reached collector owns its
three descriptor clears. Existing explicit native-call overrides remain usable.

## Evidence and remaining work

Installed IDA Pro 9.4 corroborated all 885 ordinary body rows and 36 caller or
output joins, 921 total. A separate decoder derivation tracks every initialized
byte and frame-relative pointer. Independent review checks the complete bodies
and the final fixtures against that evidence. Its strict MSVC x86 suite passes
10,779 checks, including every raw mode and option byte, full initial record
bytes, real storage/population calls, shared-buffer redirection, length/header
bounds and partial failures. The default-path fixtures call the actual fast
collector, history selector, pointer insertion, record initialization and
population, with separate raw pointer and typed record allocations. The shared
run passes all 36 selected suites, 98,070 checks. Tests execute authored code only.

The explicit baseline constructor shares the same inline policy and calls the
real baseline collector and population body with its required bundle. Fixtures
use the actual default collector, then change the fast global at the real
record-index call to reach the baseline population window. Missing inputs and
an actual float-call mutation/throw preserve the published record and live
collector buffer. No earlier stores or cleanup are invented.

Live acquisition, cold TLS and opaque alternatives, native ABI/fault/SEH/unwind,
the enclosing builder, firing commands and full resolver or
anti-aim integration remain unfinished. The portable release still uses the
original compiled native core.
