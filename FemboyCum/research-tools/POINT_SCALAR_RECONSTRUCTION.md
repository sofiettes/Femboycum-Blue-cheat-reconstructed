# Point scalar, loss and exit reconstruction

Four independently buildable components now implement the supported ordinary
calculations feeding point-result float `+3C`. They share an opaque `0xD8`-byte
calculation context and use explicit effects for engine, surface and math calls.
The [ordinary point calculator](POINT_CALCULATION.md) now calls these components
in a connected fixture; live gameplay integration remains unfinished.

| Library | Native body | Authored CTest checks |
| --- | --- | ---: |
| `fc_point_scalar` | `0x4136DF20`, including alternate actor-center tracing and optional adjustment | 261 |
| `fc_point_scalar_loss` | `0x41371D00`, material/exit policy and scalar loss | 2,274 |
| `fc_point_scalar_target_gate` | `0x413724B0`, complete target/point gate | 5,909 |
| `fc_point_scalar_exit` | `0x413715B0`, ordinary exit-finder loop | 580 |

CTest `research.point_scalar_pipeline` adds **51 checks** executing all four
controllers together. The five suites total **9,075 authored checks** under
MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`.

## Scalar loop and target gate

The outer body initializes the scalar, pass count, endpoint ring and filter.
It preserves the native retained-range recurrence, accumulated-distance
attenuation, separate main/direct operand order and cached counter across the
math callback. Ring indexing uses signed modulo 5. The alternate actor-center
path keeps its original segment-distance groupings, RSQRTSS refinement,
cached/live vector reads, property queries and full trace-output copy.

The target gate preserves its lazy vector accesses, exact initial SQRTSS
distance, four-lane RSQRTPS/refinement/mask and raw option bits. Its common
fraction fallback writes -1 for fraction 1 or unordered; ordered unequal
fractions return false. Attenuation reads the current scalar after the callback
and multiplies in the native `C*P` order. The ordinary gate itself writes only
context `+20`, while callbacks may mutate other live inputs.

Math effects receive separately widened binary32 arguments and return the
historical ST0 result after narrowing to binary32. This keeps that rounding
boundary explicit. No default implementation claims exact historical CRT
behavior. SSE approximations run on the executing CPU; cross-CPU estimate
identity, complete FP status and NaN-payload parity remain unproved.

## Loss and retained exit state

The loss component keeps all selected material cases, lazy actor/convar reads,
bound construction, failed-exit contents fallback and exit-surface lookup.
Its final loss uses native squared-thickness grouping and MAXSS operand rules.
It stores the new scalar before rejecting values below 1 or unordered, then
updates origin/pass count only on success. Earlier callback and scalar writes
remain visible after failure or exceptions.

The native caller zeroes the exit endpoint but leaves its surface-index WORD
uninitialized. A failed exit search can still reach a later index read. The
source accepts an explicit incoming index seed; a backend can also establish
the index. Consuming a still-unknown index raises an explicit unsupported path.
No native zero value or ordinary miss is inferred from absent scratch evidence.

The exit finder retains incoming trace bytes, inclusive step counting and the
first nonzero contents value. Its secondary trace uses the captured ignored
entity and live start vector. Plane/class branches preserve unordered decisions,
lazy DWORD class-name checks and later entity rereads. A selected fallback
writes the live unscaled start-plus-direction endpoint and current surface WORD.
False returns and exceptions preserve earlier output writes.

## Connected execution and remaining work

The pipeline fixture delegates outer gate/loss calls and the loss exit call to
the actual reconstructed controllers. Its main case verifies primary endpoints
40 and 44, origins 0 and 14, exact post-loss scalar bits `0x42BB0E39`, pass count
3, and endpoint ring entries 10 and 20. Separate cases cover the real early
gate rejection and an exception after completed loss. Engine/surface/math
inputs are authored fixtures; no controller result is stubbed.

Installed IDA Pro 9.4 corroborated the source relationships in the pinned
October 22 core: 1,296 scalar/loss/caller rows, 129 gate/caller rows, and 565
exit/caller rows. These counts overlap. The ordinary bodies account for 701,
431, 112 and 436 instructions respectively. Two exit environment mismatches,
other opaque/TLS initialization paths, native faults/unwind and live bindings
remain outside the supported projections.

The [trace/ray controllers, transforms and supplied x86 trace binding](RAY_TRACE_TRANSFORMS.md)
now have source. Live surfaces, convars, properties, entity/filter bindings and
interface acquisition still need integration. The ordinary point calculator and
sample setup have source with explicit native dependencies. These fixtures execute
authored code only and do not replace the playable release's original core or
establish a complete ragebot, resolver or anti-aim system.
