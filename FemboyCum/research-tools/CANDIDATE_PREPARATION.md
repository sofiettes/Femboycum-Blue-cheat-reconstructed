# Candidate preparation

The two early preparation bodies and their matrix selector are available as
standalone source components. They connect the recovered scale, History,
entry-test, state, matrix-processing and primitive-production implementations.
The Worker defaults for `0x4148BCF0` and `0x4149DFE0` are not wired to these
components yet. The playable release continues to use the unchanged original
core.

| Native body | Source entry point | Selected IDA rows |
| --- | --- | ---: |
| `0x4148BCF0` | `prepare_candidate_primitive_banks_baseline_ordinary` | 307 |
| `0x4149DFE0` | `prepare_candidate_settings_ordinary` | 221 |
| `0x413F89C0` | `select_candidate_preparation_matrix_bank_baseline_ordinary` | 71 |

Four actual Worker caller rows bring this early checkpoint to **603 matched rows**.
The settings selection includes its three explicit terminal index-error calls.
Installed IDA Pro 9.4 corroborated both selector tables and the four binary32
settings constants as well. Cold initialization and the first preparation's
opaque invalid-index successor remain outside the supported ordinary domain.

## Complete native Settings

`fc_candidate_settings_native` provides
`prepare_candidate_settings_with_abi_baseline_ordinary` for all **221 selected
rows** at `4149DFE0`. It receives the issued CALL, shared ABI, FP and condition
state, instruction backend, named math reporters, existing State TLS data and
a failure-only terminal binding. The earlier ordinary settings API is
unchanged, and the Worker has not adopted this native entry yet.

Source owns all four reached register saves, its physical frame and FS0 stores,
both initialized epoch checks and each actual FS2C acquisition. Reads follow
their source occurrence; there is no entry-wide GP/frame snapshot. The real
`42030090` math body is called twice after its own eight-byte argument write.
Returned GP, physical ESP, FS0, FP data and conditions remain current. Each
x87 result passes through the actual raw80 FSTP32 and scalar-to-integer step,
independently of residual EAX.

The math source retains its above-return argument reads and writes. All three
fast rewrite routes are exercised through Settings, including saved-frame
aliases where a changed argument word affects a later policy read and final
CB byte. A host ceiling callback or equal numeric result cannot replace these
source-owned writes. The second argument also reloads its source cell after
the first real math call and candidate publication.

The three explicit index-error CALLs use the shared CPU/FP/condition guard
before their checked primitive entry. A throw, abandoned call or unexpected
normal return poisons the joint state and retains the completed source prefix;
none completes as a successful terminal call. Normal cleanup restores FS0 from
the current saved cell, retains its actual EAX value, then performs current-ESP
ADD3C, four physical POPs and plain RET. No frame repair or Boolean return is
inserted.

The native Settings suite passes **1,217 checks**, with 105 actual linked public
entries and 105 separate supplementary trace runs covering all 221 rows.
The matching checkpoint passes **66 suites / 381,920 checks** with all 62 earlier
counts unchanged. The shared math/FP/scalar suites contribute 278/374/605.
The fixture instruction backend is test-only and absent from production
archives. General FP/reporting/OS bindings, full native Worker integration and
gameplay remain open. See [runtime math and FP scope](NATIVE_RUNTIME_MATH.md).

## Complete native first preparation and selector

`fc_candidate_primitive_preparation_native` provides the complete selected
native entries alongside the unchanged ordinary routes:

| Entry | Native source API | Selected rows |
| --- | --- | ---: |
| `4148BCF0` | `prepare_candidate_primitive_banks_with_abi_baseline_ordinary` | 307 |
| `413F89C0` | `select_candidate_preparation_matrix_bank_with_abi_baseline_ordinary` | 71 |

Each receives an already-issued CALL and the shared ABI/storage/dependency
state. Source owns all 378 rows and eight CALL sites, entry validation, actual
saves and argument bytes, current returned registers, stack operations and
returns. Every reached PUSH consumes a full DWORD; there is no entry-wide GP
prefetch or unknown physical save. The entries use the real recovered children
and introduce no whole-preparation, selector, History, State or bank result
binding. Existing primitive interfaces and vtables remain unchanged.

### First-entry frame and real children

The first entry owns its aligned `0xE0`-byte frame, installed virtual FS0 and
dynamic BP/SI/physical-ESP roles. Its actual Scale call returns auxiliary
FSTP32 data independently of native EAX. The caller stores those raw bits using
the current returned SI. Both initialized epoch checks use actual per-load TLS
words and checked globals. The warm/cold metadata branches retain every
literal diagnostic-buffer operation and four actual formatter arguments.
Six aligned diagnostic reads follow their actual copied/spilled/reloaded
pointer tokens; they do not reconstruct a pristine frame address.

The C0/C4 input pair is a full physical eight-byte read after only C4's low byte
is cleared. The real History call owns its full EntryTest/Time/constructor/
State/client graph. Later source uses actual returned DI/BX/SI/BP and ESP
through the selector and bank loops. The real bank/growth/column graph supplies
the records and ownership effects. Changes to its actual saved register cells
can alter the parent's next loop index or destination. Cleanup loads EAX from
the current frame's saved FS0 cell, restores virtual FS0, selects the current
BP POP frame and performs four POPs and plain RET. That EAX is residual saved
data rather than a Boolean result.

### Selector pairs, tables and return

The selector owns three saves and its `0x14`-byte frame, with no BP
frame. It clears only one byte of its independent 8/C scratch pair before the
full eight-byte copy to the real History call. The following SUB8 uses actual
returned ESP. The next real suppression call captures its table/target before
the CALL-word store; its AL is independent of the later SETE/AND AH policy.
Option selection compares the full DWORD with one.

Both jump tables at `42074878` and `42074888` are fresh checked DWORD reads
indexed by current DI. Dispatch uses the loaded target, permitting all eight
covered case starts and rejecting an outside target after the actual read.
No constant table or literal selector switch substitutes for these effects.
The cookie CALL uses a narrow same-TU export of the existing generator helper,
with the same issued boundary and current entry ESP. Its fresh global read
follows the CALL return-word write. Existing generator helper/caller bytes
remain unchanged. Selector completion sets EAX from current SI before three
actual POPs and RET8; BP and FS0 remain the actual current child state.

### Native fixtures and scope

The new suites pass **6,452 first-entry checks** and **4,061 selector checks**.
Across 18 fixture families they run 52 and 215 actual linked public entries.
Separate renamed-source runs repeat those cases and trace all 378 rows;
their entries, hooks and objects are excluded from production archives.
Coverage supplements the public behavioral oracles.

Fixtures use representative flag combinations, every policy branch and all
eight table case starts, complete option words, independent physical pairs,
missing saved GP at the reached PUSH, dynamic formatter/primitive returns,
saved-cell and return aliases, live table/cookie changes and exact directional
or partial failure prefixes. Real joined paths cover History's true and false
routes and all five real EntryTest/State client adjustments. Independent
20-DWORD output checks cover actual matrix/reference/scale inputs, two bank
records, growth/copy/disposal, and legal saved-register aliases that change the
next selector pair or loop destination.

Build `fc_candidate_primitive_preparation_native_tests` and
`fc_candidate_preparation_selector_native_tests`; run
`research.candidate_primitive_preparation_native` and
`research.candidate_preparation_selector_native`. The complete matching strict
x86 checkpoint passes **62 suites / 379,446 checks**, with all preceding 60
counts unchanged. This closes native administration and real-child composition
for two already recovered algorithms. Complete native Worker adoption,
remaining runtime math bindings, runtime inputs, unselected cold successors, full FP
control/status/traps, fault/unwind delivery and gameplay remain unfinished.


## Native final preparation

The complete `prepare_candidate_worker_final_with_abi_ordinary` entry covers
the selected 494-row parent at `41478530`. It calls the complete native
context/index/history lookup and generator, initialized Scale, geometry, matrix
State, primitive-bank and classifier entries. Its 19 CALL sites preserve actual
argument stores and shared register/stack state. Both generator angle calls
use the shared entry-aware native helper, with six immutable GP contexts and
four live degree/mask reads. Source owns entry saves,
alignment, virtual FS0, current-register-dependent loops, POPs and RET4.

`candidate_stack_probe_with_abi_ordinary` closes the 19-row `41DA7E70` helper.
It saves ECX, computes the native unsigned allocation target, reads every reached
page base, restores ECX, relocates the original return word and performs the
real RET. Required page bytes can lie below the eventual frame. There is no
whole-probe result callback or supplied post-prologue frame.

The native probe and joined parent suites pass 1,589 and 696 checks. The earlier
ordinary preparation/settings components and their counts below remain separate
routes. Worker default adoption, runtime input acquisition, selected cold paths,
full FP control/status/traps and native faults/unwind remain unfinished. See
[native final preparation](CANDIDATE_FINAL_PREPARATION.md) for the complete scope.

## Native History entry preparation

The complete selected native History entry now owns 592 nodes and 19 CALL sites
at `413F3AC0`, with real EntryTest, Time, constructor and State/client children.
It consumes the full physical F0/F4 and B8/BC pairs, keeps the source low-byte
stores and current GP/ESP/FS0, and returns residual saved-FS0 EAX after four
POPs and RET8. Its 3,970 checks include both the real EntryTest-true early return
and real false/full-History path. The historical 557-row ordinary projection
and the earlier preparation/settings APIs below remain separate. See
[History source and scope](CANDIDATE_HISTORY.md#complete-native-entry-preparation).

The native first entry and selector above now call this History entry.
Complete native Worker adoption and remaining runtime math bindings remain unfinished.
This entry is not a replacement for the remaining runtime math, input,
floating-point environment or full core/gameplay work.

## Existing ordinary settings and primitive production

Settings keeps the signed and wrapping arithmetic, optional override policy,
three index guards and distinct epoch/spill orders. Candidate fields
`54/60/58/5C/64/68/CC/CB` are published in native order. Live frame reads retain
changes made by actual calls and aliases. In particular, the second math
argument reloads `BP-20` after both the first CRT call and candidate `+64` store.

Each math product rounds in binary32 before widening to binary64. The two
`math_42030090_binary32` invocations supply their own historical ST0-to-FSTP32
bits, followed by native CVTTSS2SI conversion. Finite arguments follow ceiling
in the stated gradual-underflow domain. The native dispatch gate also admits
DAZ, so its full control state cannot be replaced by a universal host-ceil rule.
Actual CRT bindings must also retain operative argument-cell writes; equal
numeric returns alone can leave a later aliased settings read wrong. Recovering
the full runtime memory/FP behavior and reporting paths remains ongoing work.

Both settings CRT calls publish their native return word at the shared outgoing
stack cell before invoking the backend. An altered return leaves the supported
continuation before FSTP32 publication. Those words also remain visible to later
configuration reads when their raw storage aliases the call cell.

The first preparation retains its initial index through scale and formatting,
captures reference XYZ, then freshly reads the current candidate before History
preparation. Both metadata-cache states are implemented, including every literal
buffer operation and the actual formatter arguments. Its normal five destination
descriptors start at candidate `+F8` and advance by 12 bytes: slot 0 always runs,
slots 1/2 use flag `20`, slot 3 independently uses `80`, and slot 4 uses `40`.

Each reached slot calls the real matrix selector and then the complete primitive
producer. The selector calls real baseline History and suppression before reading
fresh flags. It preserves both native tables, selector fallback and exact full
DWORD option equality with 1. Primitive production calls real growth and column
writing, as described in [candidate primitives](CANDIDATE_PRIMITIVES.md).

The Scale getter also shares its actual stack saves and meaningful exception
frame data. A property can alias the saved ESI word, so its load must follow
those writes. Its raw MOVSS spill remains observable before FLD and the caller's
FSTP32 quiet a signaling NaN. The initialized 64-row getter has no native CALL;
its offset/property interfaces acquire data, while source owns the saved-word
reads, POP order and ordinary return check. Incoming FS-head data is the first
preparation's installed logical head. Native host FS installation is excluded.

## Existing ordinary shared-stack contract

All object, global, argument and frame ranges use coherent raw token bindings.
Nested calls share their physical stack and actual argument cells. Known CALL
return words, child prologue stores and saved-register POP order are retained.
Restored registers can change later frame reads, destinations and branches;
physical ESP stays separate from a changed ESI frame base.

One important join is the primitive producer's saved ESI/EDI pair: those same
bytes become the next selector's input pair. The first selector instead requires
the actual current eight-byte ABI input at its MOVSD consumption. Cookie
initialization and the low option-byte zero store happen first. Seven unknown
bytes come from that required input; source retains its own low zero byte.
Missing or short input raises unsupported there, with no stale entry-time seed
or zero fallback. Standalone selector calls use their supplied incoming storage.

The selector's incoming EBP is also explicit, despite the selector having no own
EBP frame, because its History call saves and restores it. Wrong argument-frame
identity and changed child return tokens leave the supported continuation
explicitly. Earlier effects remain visible.

Cookie checking retains the live local/XOR, the CALL return-cell write and the
fresh cookie-global comparison. The suppression call captures its actual virtual
target before pushing a return address into a potentially aliased cell. Its
backend receives that captured target. An altered return or cookie failure
leaves the supported ordinary continuation explicitly.

Meaningful exception-frame stores and the actual exception-chain head read are
preserved. Native FS installation/restoration, remaining administrative ABI
bytes, allocator/CRT internals, faults, SEH and unwind remain outside this
projection. Runtime operand providers and warm property/TLS inputs remain
required; see [wrapper baseline](WRAPPER_BASELINE.md).

## Earlier ordinary validation and remaining work

The strict MSVC x86 suites pass **3,567 settings checks**, **6,786 preparation
checks** and **107 Scale checks**. Compiler dependency reports identify the complete consumed project
header sets, and exact source/header/library inputs are checked before and after
the isolated builds. These component results do not claim a full archive or
gameplay acceptance result.

The preparation fixture runs real baseline History, six operative entry tests,
the 780-row state constructor, all five 667-row matrix processors and closed
client math, then five real primitive producers. Independent goldens verify the
matrix Z correction from 10 to -4 and the resulting 80-byte primitive records.
The fixture calls those algorithms directly and supplies their remaining native
dependencies through the named interfaces.

Other cases cover both formatter states, all relevant flag/selector/option
combinations, actual unknown input bytes, signed and wrapping boundaries,
restored-register aliases, captured targets, Scale saved-register/property
aliases, raw signaling-NaN spill bytes, cookie/return-cell aliases and
partial failures. A separate newly authored x86 probe confirms indirect CALL
target-read ordering and the effect of a preceding PUSH.

The runtime-helper proof covers **323 Capstone rows / 322 IDA units** with the
same 1,074 addressed bytes. One waiting x87 store is decoded as WAIT plus FNSTCW
by one decoder and combined FSTCW by the other. That normalization is explicit;
both decoded address sets cover the same bytes without executing original code.

Tests execute authored source with supplied native inputs and actual dependency
contracts. Complete Worker default integration, native input acquisition,
remaining ABI/FP-status/payload behavior and in-game firing, resolver and anti-aim
acceptance remain unfinished.
