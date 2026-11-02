# Candidate entry collection and filtering

`fc_candidate_entry_collection` implements the supported collection, filtering,
ring and pointer-vector bodies. It calls the real population fast/window
controllers, entry gate and history selector. The linked history implementation
calls the same window adapter, preserving the native graph.

| Native body | Scope | Matched rows |
| --- | --- | ---: |
| `0x414B4220` | Collection, interval selection, retry, filtering and ownership | 349 |
| `0x4149F8D0` | Fast history selection and displacement path | 157 |
| `0x414A5310` | Windowed ring collection | 135 |
| `0x41494A40` | Successive minimum-distance filter | 131 |
| `0x41496430` | Fallback selection and latest-entry append | 102 |
| `0x414AB700` | Ordinary clone/filter and ordered output choices | 561 |
| `0x413FE710` | History flag gate | 34 |
| `0x414961E0` | Fallback predicate and real window call | 82 |
| `0x414AE530` | Pointer-vector resize | 100 |
| `0x412F0F50` | Pointer insertion and growth | 116 |
| `0x41335240` | Pointer append | 12 |
| `0x413F45C0` | Entry geometry-bank selection | 25 |
| `0x414F21D0` | Interval condition | 20 |
| `0x41B6CF80` | History time condition | 38 |

## Collection and output order

The outer collector clears its output before the first helper. A successful
fast path returns immediately, including the native case where history
selection returns no entry. Other paths choose the interval, reduce signed
history extrema, collect a window, optionally retry with a larger window and
filter or fall back. The original saved window remains the later filter input
after a retry.

The ordinary filter retains the first entry and selected flag/height/latest
entries in their observed order. Its first in-place append refreshes a saved
cell that the growth path retains. The last-entry comparisons use the separate
live cells, including changes caused by earlier appends. Fallback can append a
selected entry and then the latest entry, even when they are equal.

The special filter keeps successive strict distance improvements in a circular
four-slot output. Unordered distances are skipped; unordered ordinary heights
take the update branch. Literal SSE grouping, raw return high bits, signed and
wrapped timing, lazy property guards and saved/fresh ring reads are retained.

## Shared storage and calls

Explicit call frames provide native stack and frame-pointer tokens. Globals,
objects, argument cells, pointees and data locals resolve through one mutable
storage binding. Incoming bytes remain supplied until native stores replace
them. The raw window adapter uses the recovered live-window controller, so its
output capture, lazy A/B/time/window reads and scratch aliases stay connected.

Pointer growth and resize own their allocation, copy/fill, disposal and
begin/end/capacity publication order. Primary length failures occur before the
observed local stores; the aligned secondary guard occurs afterward. Earlier
stores and calls remain on failure. Self-output moves retain the native
release-and-clear behavior, and the final return preserves the output token
captured before temporary disposal.

Actual allocation/copy/fill/free, virtual, property, context/history and format
operations remain explicit runtime effects. Unconsumed bindings are not
replaced with zero values or completed collection decisions.

## Evidence and limits

Installed IDA Pro 9.4 corroborated 3,056 rows across the full 17-body graph and
constructor join. This module owns 14 bodies and 1,862 rows; the other three
are part of [history selection and preparation](CANDIDATE_HISTORY.md).
Independent review checked all owned bodies and final fixtures.

Explicit baseline collection routes pass the required provider/bundle through
all three native population-window sites, four history-selector sites and two
outer window-collection calls. The 14 owned bodies have no direct startup patch
intersections. Inline ownership, retry and selection policy remains shared.

The strict x86 collection suite passes 335 checks with real history,
population, geometry and entry-gate implementations linked. Coverage includes
native output ordering, shared-frame aliases, retry behavior, raw returns,
NaNs, subnormals, exact numerical grouping, allocation/header limits and
partial failures. Tests execute authored source only.

Native acquisition, cold/opaque alternatives, actual runtime helper bodies,
ABI/fault/SEH/unwind, complete FP status and live gameplay remain unfinished.
The portable release continues to use the original compiled native core.
