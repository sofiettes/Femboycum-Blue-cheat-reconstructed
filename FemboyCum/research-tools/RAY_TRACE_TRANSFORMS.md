# Ray tests, native trace calls and damage transforms

The source now includes the connected ray geometry, trace controllers and scalar
transforms used by the [ordinary point calculator](POINT_CALCULATION.md). Their
calculations are implemented and connected in authored fixtures. Live
entity/filter/property/convar bindings remain unfinished.

| CTest | Scope | Authored checks |
| --- | --- | ---: |
| `research.point_ray_test` | Ordered ray policy, transformed boxes and full capsule arithmetic | 95 |
| `research.scalar_trace` | Primary ray construction and secondary entity/filter/clipping controller | 325 |
| `research.point_scalar_transform` | Team/kind factors, armor predicate, heavy armor and connected wrapper | 1,415 |
| `research.scalar_trace_x86` | Supplied engine binding, physical ABI and real-controller bridge | 1,312 |

All four pass with MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`, totaling **3,147
authored checks**. Independent source-to-instruction reviews found no remaining
actionable mismatches within these scopes.

The same capsule arithmetic is exposed through a caller-seeded fraction/byte
interface for [point construction](POINT_CONSTRUCTION.md). The direct fixtures
check retained outputs and distinguish zero fraction from the separate marker.

## Geometry and ordered selection

`fc_point_ray_test` implements `0x414F62C0`, primitive helper `0x414F3560` and
capsule helper `0x4149F0B0`. It consumes decoded entries, matrix/vector/radius
descriptors, start/delta bits, scale inputs and the caller's threshold bank.
All box/capsule math executes in source; there is no geometry-success callback.

The policy preserves entry order, category banks and early returns. It can
retain index/metadata/fraction writes even when returning false. Capsule paths
include degenerate spheres, parallel/skew rays, inside cases and cold end caps.
Two native short-delta quirks remain literal: one projection subtracts retained
endpoint components, and its squared residual is compared to raw radius.
The box path retains its matrix, half-then-double scaling and six-plane tests.
Unknown/out-of-range accessed cells are explicit unsupported paths.

## Trace controllers and binding

`fc_scalar_trace` implements the primary `0x4136FFA0` constructor/call and
secondary `0x4136F1D0` entity-clipping loop. It preserves lazy entity/filter/cache
checks, live vector reads, the initial RSQRTPS ratio, geometry gates and ordered
trace replacement. Secondary scratch leaves selected bytes uninitialized and
reuses them across entities. Known-byte tracking and an explicit incoming seed
preserve that state. An unknown consumed byte raises unsupported after any prior
output chunks already written.

The separately buildable `fc_scalar_trace_x86` binds a caller-supplied matching
`EngineTraceClient004` object. Installed-engine factory, registration, RTTI and
method evidence establish ECX receivers, slots `0/+0C/+14`, RET 12 for contents
and RET 16 for clipping/tracing. The adapter packs an aligned `0x50`-byte Ray
and passes caller output storage directly. Its wire object is mutable because
the engine temporarily writes/restores the transform field at `+40`.

The ABI fixture verifies argument order, stack balance, raw contents return and
entity outputs, Ray fields/padding, output retention, nested calls and changed
virtual targets. It also executes the real primary and secondary controllers
through the adapter. The targets are authored functions; no engine or game code
is executed by these tests. The adapter acquires no live interface and asserts
no output-definedness mask or collision-physics correctness.

## Team, kind and armor transforms

`fc_point_scalar_transform` implements factor `0x41370710`, adjustment
`0x41370D00`, armor predicate `0x4136CC20` and wrapper `0x41371CA0`.
The factor retains the native guard and all eight kinds, cached team selection,
CT/T body/head convars and raw nonzero heavy-armor behavior. The named convars
are corroborated by existing wrapper joins.

Armor eligibility keeps local/resource selection, separate index reads, helmet
and positive-armor tests. Adjustment preserves its dynamic rereads, signed armor
conversion, ordinary/heavy constants and ordered threshold mask. The wrapper
calls both real calculations with native `factor*input` order. Its binary32
return contract includes signaling-NaN quieting, checked with authored x87
FLD32/FSTP32 fixtures; complete FPU status/payload parity remains unproved.

## Native armor entry

`fc_point_scalar_armor_native` adds the native `4136CC20` entry alongside the
earlier ordinary transform API. It owns all 779 selected cold and warm rows,
the aligned frame and FS0 record, current saved cells, eight offset guards,
source conditions and plain return. MOV/SETcc writes to AL retain EAX's other
bits; BT retains the source's defined and undefined condition state.

The resource call enters the full 53-row source. All eight property sites enter
the real outer lookup and recursive child, including null-output cases. These
calls retain physical arguments, return cells, aliases and current returned
register state. No complete resource, property or armor-result callback is used.

The 20 MOVAPS and ten XORPS sites work on captured 16-byte values. Reached
memory alignment is checked before reading the packed memory or XMM0. Loads
capture memory before overwriting XMM0, XOR captures memory before reading
XMM0, and stores retain
their exact completed byte prefixes. They acquire no MXCSR or x87 state.

The corrected fixture compares complete NUL-terminated formatter strings in
all four physical arguments. It exercises eight lookup predecessor routes,
six cache-publication sites and 24 shared-table clear sites with distinct
pre-store bytes. Intrinsically idempotent stores use actual access/order
observations; unchanged values alone do not establish a written prefix.

Cold initialization keeps the real three-zero shared-table clear and atexit
registration. Diagnostic formatter returns of zero remain supported. Actual
CRT, formatter and actor-virtual algorithms require their named bindings;
the excluded false offset-guard paths and runtime fault/unwind remain open.
The later [native prescreen185 and secondary99 entries](NATIVE_PRESCREEN_AND_SECONDARY.md)
now call this graph directly. Full Worker integration remains separate work.
See [validation](../VALIDATION.md#native-armor-and-fld32-2026-11-04).

## Native adjustment entry

`fc_point_scalar_adjustment_native` owns the full selected `41370D00` entry:
**402 cold and warm rows**, three declared offset guards and 23 CALL sites.
It keeps the physical argument words, saved cells, current ESP/EBP/ESI, FS0
registration, condition flags and actual return sequence.

Five default calls enter existing source directly: one armor entry, one
resource getter and three property lookups. The other 18 sites retain two
actor virtual calls, one formatter, six CRT headers, six footers and three
atexit registrations. They are reached named bindings with current physical
arguments and returned state. Source derives the result through these calls
and its owned instructions. Cold initialization and zero formatter returns remain covered.

Source byte operations retain the real MOVSS and mask ordering. The final
FLD32 captures four bytes from the reached current address and returns raw80
ST0 with its actual tags and status. The caller owns any later conversion of
that value. Genuine environment mappings remain the binding's responsibility.
The 593,070-check suite covers aliases, current-frame changes, checked failures,
prior completed byte prefixes and both defined and undefined flag state.
Idempotent stores use access/order observations rather than invented sentinels.

The three guard domains remain explicit. Live bindings and native fault/unwind
behavior are still open. The later [native prescreen and secondary-factor entries](NATIVE_PRESCREEN_AND_SECONDARY.md)
now call this source directly. Worker preparation, reference adjustment and
policy factor entries remain unfinished. See
[validation](../VALIDATION.md#native-adjustment-and-shared-fp-state) and
[build commands](../BUILDING.md#native-adjustment-and-fp-targets).

## Evidence and remaining integration

Installed IDA Pro 9.4 corroborated 998 ray/caller rows, 561 trace-controller rows,
490 transform/property rows and 627 installed-engine interface/method/fill rows.
The exact October 22 core and pinned installed-engine hashes remain the inputs.
These counts describe static proof coverage, not exhaustive gameplay testing.

CPU estimate identity across machines, opaque/TLS paths, native faults/unwind,
live data acquisition and backend lifetimes remain open. The ordinary point
calculator, sample-bank controllers and remaining point helpers now have source;
integration into targeting/firing commands remains unfinished. No complete reconstructed
ragebot, opponent resolver or anti-aim system is claimed.
