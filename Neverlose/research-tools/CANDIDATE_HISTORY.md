# Candidate history selection and preparation

`fc_candidate_history` implements the supported history updater and selector,
their preparation body, angular normalization and direct matrix dependencies.
Collection and history call each other through their real implementations and
share the recovered population window controller.

| Native body | Scope | Matched rows |
| --- | --- | ---: |
| `0x413F9580` | Reverse/ring search and interleaved state publication | 498 |
| `0x413F9E00` | History selection, correction, rotation and final preparation | 555 |
| `0x41573C40` | Normalized angular delta | 127 |
| `0x413F3AC0` | Entry preparation and matrix/state bank flow | 557 |
| `0x413F4620` | Special translation/rotation wrapper | 23 |
| `0x413F4A00` | Matrix adjustment | 201 |
| `0x41573520` | Angles to matrix | 98 |
| `0x41574990` | Matrix to angles | 82 |
| `0x415730C0` | Translated matrix | 107 |
| `0x42026D1B` | Raw float classification | 37 |
| `0x414F2D80` | Initialized time getter | 41 |
| `0x41B8AD90` | Suppression getter | 10 |

## Complete native entry preparation

`fc_candidate_history_native` provides
`prepare_candidate_history_entry_with_abi_baseline_ordinary` for the complete
selected native entry at `413F3AC0`. It receives the issued CALL and shared ABI
state, with the real EntryTest, Time, constructor, State/client, context/index,
lookup and generator dependencies. There is no successful whole-controller
result binding.

The **592-node native view** expands the successful wrapper's replaced bytes
into effective NOP nodes and restores the source branch at `413F3D2F`. The
historic **557-row ordinary projection** in the table above retains its own
scope; these are overlapping views, not additive recovery totals. Source keeps
the `C0=79A719` store at 3D23 and live CMP at 3D29 before the wrapper's forced JMP
at 3D2F, plus all shared-page reads and the actual runtime operand at 413F3DDE.

Source validates entry identity and physical ESP before effects, then owns the
saves, alignment, physical frame, virtual FS0 and every one of its19 CALL sites.
Calls retain immutable incoming GP metadata and coherent checked storage.
Later source consumes actual current SI, BP, DI and physical ESP independently;
it does not restore an initial frame or infer preserved registers from a host
calling convention.

The F0/F4 MOVQ copies eight physical bytes after only F4's low byte is cleared.
F0 is required actual data independent of the parent's value argument, and the
other F4 bytes remain inputs. The B8/BC pair is likewise read in full after the
source stores its time DWORD and sets only BC's low byte to one. Missing or
short bytes fail at the actual read after the completed source prefix. No
typed arguments, zero-filled seed layers or frame-provider writes replace
those physical inputs.

The nested EntryTest result is consumed as AL alone. A nonzero result jumps
directly to cleanup, whose first instruction loads full EAX from
`[currentSI+100]`, restores FS0, chooses the current-BP POP frame and performs
four POPs and RET8. History therefore returns residual saved-FS0 EAX rather
than a Boolean. The real false result instead continues into the History
preparation body and reaches the same source cleanup.

The native suite passes **3,970 checks** in **19 fixture families**, with **63
actual public entries** and **63 separate supplementary trace entries** covering
all 592 nodes. Real EntryTest-true cases reach all five State/client correction
chains before History's early return. The real null-entity EntryTest-false path
continues through full History. The true-client case leaves unused last-CRT
EAX unavailable and still completes with source-defined saved-FS0 EAX.

Other fixtures cover full input pairs, wrapper/PEB/runtime reads, count and bank
domains, actual target/PUSH/CALL ordering, current returned GP/ESP/FS0 and saved
cells, format/TLS paths, directional and partial writes, wrong or short RET,
primitive failures and exact retained prefixes. Diagnostic backing injections
are explicit live-token stress; they are not ordinary coherent-source defect
claims. The renamed trace entry is absent from production archives and does
not replace the separately linked public-entry checks.

Build `fc_candidate_history_native_tests` and run
`research.candidate_history_native`. The complete strict x86 checkpoint passes
**59 suites / 368,389 checks**, with all 58 earlier counts unchanged. The native
Worker is still unfinished. The separate [native first preparation and selector](CANDIDATE_PREPARATION.md#complete-native-first-preparation-and-selector)
now call this History graph with actual shared stack and registers. Remaining Settings/runtime math bindings, runtime inputs,
cold paths, full FP status/control/traps, native fault/unwind delivery and
gameplay acceptance remain outside these tests. The ordinary updater/selector
and the historical projections below keep their separate frame contracts.

## Complete native Time entry

The table above records the existing ordinary body projections. The separate
[native Time graph](CANDIDATE_HISTORY_TIME_NATIVE.md) now implements the complete
selected getter, settings controller, resource predicate and tick helper:
317 rows, or 486 with the real query/resource entries and cookie comparator.
It owns the actual GP/ESP/FS0 state, source argument and frame bytes, CALL
words, POPs and plain RET paths. The three tick constants are live checked
loads, including the original binary32 factor `3A83126F`.

The linked public Time entry has its own 1,294-check suite. The complete
[native EntryTest controller](CANDIDATE_ENTRY_TEST.md) now calls this graph and
all five native State processing sites. The native History entry described
above now calls those same real entries. The established ordinary APIs and
historical 557-row preparation projection remain unchanged.

## Search, publication and correction

The updater retains the reverse-history and ring searches, exact distance and
time comparisons, real window calls and the branch that publishes an explicit
selected-ring output. Its other result publishes the observed fields one
DWORD at a time, preserving aliases, later overrides and raw-byte flag logic.
The third index call keeps the original actor receiver while acquiring its
dispatch table through the refreshed actor argument.

The selector preserves marked-entry shortcuts, metadata gates and the real
updater result. It copies the selected matrix banks, computes the real angular
delta and performs translation/rotation only on the observed change paths.
Matrix count, metadata pointers, entry flags and frame spills retain their
native snapshot or reload timing across callees. Final preparation receives
the earlier pointer; return reloads the saved pointer afterward while the
completion marker uses the retained slot.

Preparation owns all bank selection, copy and state/process call ordering.
The explicit baseline route calls the real recovered entry test, state
constructor and matrix processor with the same storage and required bundle.
Middle processing calls retain the cached actor;
the final flag-40 call consumes its later restored actor.

## Frames, math and runtime effects

The baseline updater consumes actual `sv_maxunlag` at `0x413F96CF` and routes
both nested windows through the same provider. Baseline preparation retains the
checksum reads and surviving `79A719` store, then follows the wrapper's forced
branch. Its interface cell `0x413F3DDE` requires the actual resolved entity-list
object. Raw-reference entry points retain their own contracts. All baseline
child routes call the recovered implementations directly, including
[entry testing](CANDIDATE_ENTRY_TEST.md) and
[state/client processing](CANDIDATE_ENTRY_STATE.md).

All argument and data-local addresses use supplied mutable storage and explicit
x86 frame tokens. Selector `D8..DB` and `DD..DF` remain incoming bytes; only
`DC` becomes zero before preparation. Preparation's separate `F0..F3` and
`F5..F7` feed its nested test, with only `F4` cleared. Its state option retains
`BD..BF` while `BC` becomes one. These are separate frames and seed layers.

Packed stores preserve the observed upper lanes. Scalar and packed SSE order,
NaNs, infinities, denormals, signed zero, unordered branches and wrapped integer
comparisons follow the recovered bodies. Actual CRT calls return the requested
historical binary32 or binary64 narrowing at each site. They supply math-call
results; the angle and matrix policies are source implementations.

Actual virtual dispatch exposes receiver and captured table separately where
the native code does. Other explicit effects include runtime property/query,
copy, format, test/state/process and CRT calls. Missing inputs fail when
consumed, preserving preceding writes and call effects.

## Evidence and limits

Installed IDA Pro 9.4 corroborated 2,336 body rows and 22 caller rows, 2,358
total. Separate defined-byte and frame proofs record the incoming seed ranges
and packed-lane definitions. Independent reviews cover all bodies, call
contracts and final fixtures.

The strict x86 history suite passes 12,365 checks. Tests exercise the actual
collection/window and matrix dependencies, including
reverse/ring selection, both correction paths, all five matrix banks, seed
layers, live argument and actor mutations, exceptional math and failure
prefixes. They execute authored source only.

Runtime acquisition, native Worker adoption, cold/opaque
alternatives, native faults/unwind, complete FP status and cross-CRT identity
remain unfinished. The new Time entry closes its selected GP/stack/FS0 paths;
the ordinary history projections above retain their separate frame contracts. These components do not establish the complete
resolver, ragebot or anti-aim. The portable release still uses the original
compiled native core.
