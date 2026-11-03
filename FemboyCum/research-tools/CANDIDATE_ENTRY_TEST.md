# Candidate entry test

`fc_candidate_entry_test` contains the ordinary controller and the separate
complete native entry at `0x413FFE80`, after successful setup by the supplied
October 22 wrapper. The ordinary API returns the AL byte consumed by its known
preparation caller. The native API returns through shared register state.

Installed IDA Pro 9.4 matches all **614 ordinary raw body instructions**. The
source-derived selected wrapper view contains **652 decoded or symbolic
nodes**. The complete 678-row proof also includes the preparation call and
checksum/PEB failure boundaries. These scopes overlap and are counted separately.

## Complete native entry

`candidate_entry_test_with_abi_baseline_ordinary` receives an issued CALL,
shared ABI state, collection effects, the actual dependency bundle and wrapper
operands. It owns all 652 selected nodes, 19 CALL sites and five calls to the
real native State processor. The connected graph uses the real context,
history index, lookup, generator, Time, suppression and complete State/client
entries. No whole-controller, Time or State result binding replaces a source
body. Existing ordinary APIs, primitive interfaces and vtables remain unchanged.

The entry validates its issued boundary and physical ESP before PUSH. Source
owns saved BP/BX/DI/SI, stack alignment, the 256-byte frame, actual argument
reads, virtual FS0, current-register reloads and the four POPs followed by RET8.
True completion writes only AL=1, preserving actual EAX high bits without
demanding unknown bits. False completion zeroes full EAX. The known caller uses
AL; returned SIMD and conditions are dead before fresh source definitions.

All 248 semantic CPU-stack operands retain their actual pointer expressions.
The two argument reads use the current EDX formed from BP, and six aligned
diagnostic XORPS operands use the actual stored/reloaded EAX or ECX token.
They do not substitute a pristine frame address. Legacy UNPCKLPD at `414003B6`
keeps actual EBX, 16-byte alignment and the declared checked m128 memory
binding. Only the low 64 memory bits contribute to its interleave. This binding
does not claim physical fetch of all 16 bytes on every processor or complete
segment/fault behavior.

## Recovered behavior

The controller retains all 22 checksum DWORD reads and the surviving local
store and CMP, then follows the wrapper's unconditional continuation. The
interface immediate at `0x41400188` requires the actual resolved
`VClientEntityList003` token. PEB inputs represent the successful wrapper hook's
effective load. See [wrapper baseline scope](WRAPPER_BASELINE.md).

The raw option DWORD remains intact; its low byte selects the supplied time
bits or the real recovered Time graph. Cache publication, signed tick/index
decisions, the inline 48-byte state and all five bank copy/process paths remain
source policy. Copy limits do not initialize destination bytes outside the
actual copy. Later State reads consume those existing bytes when reached.

Virtual targets are captured at their source instruction, before later
alias-visible stores or CALL-word writes. Actual calls receive lazy immutable
incoming register metadata and use the current returned GP/ESP/FS0 when later
source consumes it. The diagnostic branch publishes its four formatter
arguments to actual stack cells before reloading the actor and making its call.
Earlier writes remain after a missing input or failed named primitive.

## Validation and remaining integration

The complete native suite passes **10,799 authored checks** across **19 fixture
groups**, with 128 actual public-entry invocations. A separate 128-invocation
renamed-source run traces all 652 selected rows. That supplementary copy uses
the same algorithm; its hook, entry and object are absent from production
archives. Row coverage is separate from behavioral correctness checks.

Fixtures cover all flags and bank paths, real Time query/resource/tick calls,
all five real client correction chains, changed actual GP/ESP/BP and FS0,
captured-target and argument aliases, raw NaN/subnormal/negative-zero bits,
count wrap/clamp/zero and later reloads, limited scratch copies, partial AL,
immutable call metadata, saved/return cells and exact failure prefixes. The
two argument-pointer regressions retain mapped backing bytes outside an
incomplete CPU-stack envelope and verify failure before later time or copy
effects. The packed interleave has an independent low-64-bit oracle and a
reached unaligned failure case.

The existing ordinary suite remains at **4,546 checks**. Its explicit
processing overload calls the recovered matrix processor at all five sites;
baseline ordinary history preparation retains that composed overload. The new
native entry does not change those historical interfaces or their frame scope.

Build the native suite with `fc_candidate_entry_test_native_tests` and run
`research.candidate_entry_test_native`. The complete matching checkpoint has
59 strict MSVC x86 suites and 368,389 checks, with all 58 previous counts
unchanged. The complete [native History entry](CANDIDATE_HISTORY.md#complete-native-entry-preparation)
now calls this controller directly and tests its real true/false source paths.
The separate [native first preparation and selector](CANDIDATE_PREPARATION.md#complete-native-first-preparation-and-selector)
now call the real History/EntryTest graph. Complete native Worker adoption and
remaining Settings/runtime math bindings remain unfinished.
Runtime acquisition, unselected cold successors, full FP control/status/traps,
native faults/unwind and gameplay acceptance remain open. Tests execute
authored source; the portable release still uses its original compiled core.
