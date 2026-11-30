# Validation

## Thirteen-field context cleanup at 0x4204D016

The isolated software fixture passed **14,856 checks**: 20 ordinary and 20
observer positive cases, plus 34 constructed cases in each mode (108 total).
Positive observer traces cover all 88 selected rows and 101 normal-flow edges;
constructed traces are checked as subsets of those sets. Four separately named
row/edge exports are checked individually.

This reconstructs the 254-byte caller and its thirteen current-field/current-
global comparisons. Each reached CALL5 to 0x4203D838 still uses an explicit
unresolved lower binding. The source consumes current returned ESI and stack
words, including the mandatory POP ECX, without assuming a cleanup convention.

The fixture checks null/equal/single/all-call paths, changed current ESI,
relocated normal stacks, high and wrapping flat addresses, operand-capture
callbacks, missing/short inputs, wrong RET words, coordinated lower failures,
and two-byte source-publication failures. Retained registers, condition bits,
ordered memory reads, source/import/effect journals, and inspector-only queries
are checked against upfront literal tables.

Build the isolated target with:

```powershell
cmake --build build --config Debug --target fc_runtime_math_context_cleanup_d016_native_tests
ctest --test-dir build -C Debug -R '^research\.runtime_math_context_cleanup_d016_native$' --output-on-failure
```

These are software-model results. The original module, live game behavior,
lower callee algorithms, and native hardware equivalence remain unverified.
See [the reconstruction notes](research-tools/NATIVE_MATH_CONTEXT_CLEANUP_D016.md).

## Conditional context cleanup caller, 2026-11-30

The ordinary `4204D331` source passes **8,365 private software checks**
across **40 instructions / 105 bytes**. Twelve profiles run as twelve
uninstrumented ordinary and twelve observer anchors; 32 constructed
invocations in each mode check current operands, guards and retained effects.
Four raw files independently select all **40 positive rows / 45 own edges**;
constructed sets are subsets and add no original selections.

The source keeps its genuine EDI entry read, saved-register PUSHes and
current formal. Each of five conditional stages reads its current ESI field
and separate current comparison cell. Its actual CALL5 returns through the
reached POP ECX; later stages reacquire ESI and globals. TEST/CMP flags,
ZF-only branches, current epilogue words and checked RET0 are explicit.

Guard tests check retained GP values/availability and condition packets,
exact source storage-read cutoffs and current-phase query prefixes before
separate inspectors. Five partial writes verify complete committed prefixes,
two-byte failures and untouched suffixes. Real lower failures alone poison
CPU, FP and conditions. Genuine setup-descriptor reentry, return-slot aliasing,
returned ESI=0 and a redirected final packet have separate constructions.

A clean archive regression will select this suite, the published 5,280-check
range suite and the 379-check shared FP suite. No combined clean count is
claimed here. All five lower sites still bind explicit unresolved `4203D838`
evidence. Lower algorithms, native fault continuation, live bindings and the
standalone DLL remain unfinished. See [context cleanup](research-tools/NATIVE_MATH_CONTEXT_CLEANUP.md).

## Required record-value/slot source connection, 2026-11-30

The additive required-source overload connects the value caller's actual
`4203E00C` CALL5 to ordinary `4202A19C`. The child owns its checked RET0
back to `4203E011`; only its nested indirect CALL6 remains unresolved.
The legacy value-caller overload retains its explicit whole-child binding.
This connection composes the already selected **5-instruction / 12-byte**
parent and **9-instruction / 23-byte** child, adding no original selections.

The private focused fixture passes **2,822 software checks** with **17
uninstrumented positive anchors and two observer anchors**, plus 29 ordinary
and 26 observer constructed invocations. Four raw exports are parsed
separately: positive parent5/child9 form a disjoint **14-row** union;
constructed sets are component subsets and add no original rows.

Actual call identities, the child frame, five ordered source publications,
captured operands, the target/return-slot alias, all four current return
words and complete retained write prefixes have separate checks. Child and
parent rejection retain their reached call and state; only the actual
indirect lower failure triggers coordinated poison. Known FP/flag sentinels
check that direct source entry inserts no whole-child opaque invalidation.

The clean archive regression is scoped to this fixture and the unchanged
1,048-check value, 2,311-check followup slot, 1,761-check earlier slot and
379-check shared FP-state suites. The earlier standalone results below retain
their original scope and counts. No original module or native numerical
fixture executes. Higher record adoption, the
indirect lower algorithm, native fault continuation, live bindings and the
standalone DLL remain unfinished.
See [required value/slot source connection](research-tools/NATIVE_MATH_RECORD_VALUE_SLOT_SOURCE_JOIN.md).

## Math context-range caller, 2026-11-30

The ordinary `4204D775` source passes **5,280 software checks** across
**19 instructions / 37 bytes**. Twelve fixed profiles run as twelve
uninstrumented ordinary anchors and twelve observer anchors. Zero, one and
two lower calls produce exact 15-, 21- and 27-visit traces; the positive
exports select all **19 unique rows and 19 internal edges**. Constructed
profiles overlap and add no original selections.

The source preserves genuine entry reads, three saved-register PUSHes,
wrapping LEA, the actual CALL5 and current POP/RET packet. Current returned
ESI and EDI control ADD/CMP/JNE; no cached count, saved iterator or cleanup
ABI substitutes for reached evidence. The five current final stack words,
full retained write prefixes, captured operands, aliases and coordinated
lower failure are checked separately from historical source publications.

The clean LF archive passes **6,707 checks across three suites**: this
5,280-check fixture, the unchanged 1,048-check value caller suite and
379-check shared FP-state suite. No original module or native numerical
fixture executes. The lower algorithm, source adoption, native fault
continuation, live bindings and standalone DLL remain unfinished.
See [range caller scope](research-tools/NATIVE_MATH_CONTEXT_RANGE.md).

## Math record-slot followup caller, 2026-11-29

The ordinary `4202A19C` source passes **2,311 software checks** across
**9 instructions / 23 bytes**. Its eleven literal arithmetic vectors use
27 uninstrumented positive anchors and 12 observer anchors; 33 constructed
invocations remain separate. Both new raw exports contain the same nine
unique selected rows, with no additional selections.

The paired source preserves the earlier `4202A185` body and acquires the
followup target from current cell `421B8EC4`. It captures that value before
the actual CALL6 publishes return `4202A1B1`, including when the target cell
is the physical return slot. Signed IMUL low32/CF/OF, the four undefined
flags, all-six ADD flags, captured operands, sparse current POP/RET inputs,
full retained write prefixes and coordinated lower-failure poison are checked.

The clean LF archive passes **4,451 checks across three suites**: this
2,311-check followup fixture, the unchanged 1,761-check earlier slot
fixture and the 379-check shared FP-state suite. The old observer's otherwise
unused followup definition is renamed only in its isolated OBJECT target;
production retains both ordinary exports without observer symbols.

No original module or native numerical fixture executes. The lower indirect
algorithms and direct source adoption into the value/record callers remain
unfinished. See [followup scope](research-tools/NATIVE_MATH_RECORD_SLOT_FOLLOWUP.md).

## Math record-value caller, 2026-11-29

The ordinary `4203E007` source passes **1,048 software checks** across
**5 instructions / 12 bytes**. Seventeen uninstrumented positive anchors and
two observer anchors use the actual caller frame, pointee PUSH, CALL5 packet,
current POP ECX and checked RET0. Both raw exports contain the same complete,
unique five rows; constructed cases overlap and add no selections.

The fixture keeps the caller EBP distinct from the entry stack and supplies
only the actual returned ESP/two DWORDs. Its historical PUSH events remain
separate from legitimate normal-return imports that overwrite the argument
cell. Bounded callbacks, genuine absent/short inputs, full prefix DWORDs,
wrong RET and no-provider poison guards have independent oracles.

The clean LF archive passes **1,427 checks across two suites**: this
1,048-check fixture and the unchanged 379-check shared FP-state suite.
No original module or native numerical fixture executes. Source adoption
of the record caller's last binding and its lower algorithm remain open.
See [record-value scope](research-tools/NATIVE_MATH_RECORD_VALUE.md).

## Required record/frame source connection, 2026-11-29

The additive required-source overload now enters ordinary `41E02A10` at the
record caller's real `4203DFC0` CALL5. The child owns its checked RET0 before
the parent continues; no whole-frame opaque call or supplied first-child
return packet intervenes. The legacy four-binding overload remains available.
Only the three later calls retain explicit unresolved normal-return evidence.

The integration fixture passes **5,087 software checks**, with **17
uninstrumented positive anchors and two observer anchors**. Four raw exports
are inspected independently: positive parent27/child21 form a disjoint
**48-row** union; constructed parent22/child21 overlap and add no rows. The
already selected static union is **48 instructions / 147 bytes**; this
connection selects no new original instructions.

Checks derive the real child frame and copied-return reuse, actual issued
call identities, sparse remaining return packets, live child-source failures,
full retained prefixes and coordinated remaining-lower poison. A known FP
sentinel survives the call-free child without provider input; baseline final
EAX/FP stay lazy. Missing returned EBP rejects before an AND span is acquired.
The existing modeled FS0 getter's cache, reentry and lifetime limits remain.

The clean LF archive passes **8,610 checks across four suites**: this
5,087-check integration, the unchanged 847-check legacy record suite,
2,297-check standalone frame suite and 379-check shared FP-state suite.
No original module or native numerical fixture executes.
See [source connection, current-state geometry and limits](research-tools/NATIVE_MATH_RECORD_FRAME_SOURCE_JOIN.md).
Remaining lower algorithms, field-writer adoption of the record caller,
complete reporters, native fault continuation, live bindings and the
standalone DLL remain unfinished.

## Math context-link caller, 2026-11-29

The ordinary `4203DDB6` source passes **3,525 software checks** across
**30 instructions / 75 bytes**. Eight finite positive profiles run through
23 uninstrumented ordinary anchors and eight separate observer anchors.
The positive exports contain all 30 unique rows and all 34 own control-flow
edges. Constructed exports overlap with 30 rows and 31 edges; they add no
selections. Each of the four raw files is inspected independently.

Checks cover all five branch decisions and actual call order, sparse returned
ESI/EBP/ESP, separate field CMP/PUSH/reload reads, current global/count/formal
inputs, write-only field publication and POP ESI before TEST EAX. The alias
case follows actual source/lower/input effects until the field holds the final
CALL's real return word. Missing-input, full retained-prefix and all-three-lower
poison guards distinguish failed acquisition from live unknown state.

The clean LF archive passes **3,904 checks across two suites**: this
3,525-check fixture and the unchanged 379-check shared FP-state suite.
No original module or native numerical fixture executes. The record caller's
third source binding, three lower algorithms, native fault continuation, live
bindings and the standalone DLL remain unfinished.
See [context-link scope](research-tools/NATIVE_MATH_CONTEXT_LINK.md).

## Math record-slot caller, 2026-11-29

The ordinary `4202A185` source passes **1,761 software checks** across
**9 instructions / 23 bytes**, including two PUSHes, the actual indirect
CALL6, one POP and RET0. Eleven literal arithmetic vectors run through
27 uninstrumented positive anchors and 12 separate observer anchors. Both
raw coverage exports contain the same nine unique rows and add no rows to
each other. Intermediate IMUL flag checks belong to the observer; ordinary
callback packets check the later ADD flags and pushed result.

The source genuinely acquires initial EDI, preserves signed IMUL low32 and
CF/OF with the other four flags unknown, performs modulo32 ADD, captures the
current target from `421B8D4C`, and consumes the actual returned ESP/two stack
words for POP/RET0. Cases include the target/return-slot alias, stable source
buffers, missing inputs, full retained byte prefixes and coordinated lower
failure poison without provider queries. Final EAX/FP/old FS0 remain unused.

The clean LF archive passes **2,140 checks across two suites**: this
1,761-check fixture and the unchanged 379-check shared FP-state suite.
No original module or native numerical fixture executes. The record caller
still uses its explicit unresolved second-callee binding; lower algorithms,
source adoption, native fault continuation, live bindings and the standalone
DLL remain unfinished. See [record-slot scope](research-tools/NATIVE_MATH_RECORD_SLOT.md).

## Math exception frame helper, 2026-11-29

The ordinary `41E02A10` source passes **2,297 software checks** across
**21 instructions / 69 bytes**, including seven PUSHes and its actual RET0.
Eighteen uninstrumented positive anchors cover all sixteen entry-stack
residues, a zero-reservation alias and a wrapping stack profile; two separate
observer anchors check intermediate states. Both raw coverage exports contain
the same 21 unique rows and add no rows to each other.

The call-free helper uses current registers, reservation count, the reached
cookie DWORD and modeled FS0. Checks independently derive frame geometry,
logical/arithmetic flags and the copied real return word, including current
operand callbacks, absent write-only cells, full retained write prefixes and
a corrupted copied return. Own-body failures leave reached CPU/FP/condition
states live; FP field providers are never queried. The existing FS0 getter's
cache, reentry and lifetime profile remains explicitly bounded.

The clean LF archive passes **2,676 checks across two suites**: this
2,297-check fixture and the unchanged 379-check shared FP-state suite.
No original module or native numerical fixture executes. These standalone
results are retained separately from the required record/frame source
connection above. The legacy record overload still supplies its first
return packet; the additive overload uses the actual source child's frame.
See [frame scope and current limits](research-tools/NATIVE_MATH_EXCEPTION_FRAME.md).
Remaining lower algorithms, field-writer adoption, native fault continuation,
live bindings and the standalone DLL remain unfinished.

## Math context record caller, 2026-11-29

The standalone ordinary `4203DFB9` body passes **847 software checks**,
reconstructing **27 selected instructions / 78 bytes**. Seventeen uninstrumented
positive anchors and two observer anchors check literal four-call packets and
current returned frames. The separately inspected positive and constructed
exports each contain the same unique 27-row set; they overlap completely and
add no rows to each other.

The body retains five PUSHes, four five-byte direct CALLs, seven explicit POPs,
LEAVE and RET12. It establishes no own EBP frame before the first lower call.
Checks use the actual returned EBP/ESP and stack cells, current pointer chains,
captured memory-PUSH operands, checked AND read/write order, the write-only
`FFFFFFFEh` store and current FS0 restoration. The last returned ESP is required
for the four final POPs before current-frame LEAVE and the actual checked
RET12. Final EAX and unused FP fields remain unavailable in the baseline.

The clean LF archive passes **1,226 checks across two suites**: this
847-check suite and the unchanged 379-check shared FP-state software suite.
No original module or native numerical fixture executes.
See [record-caller scope and build commands](research-tools/NATIVE_MATH_CONTEXT_RECORD.md).
The legacy overload retains four unresolved evidence bindings and its supplied
first-return packet. The additive required-source overload separately
validates the actual frame child, as described above; it does not reinterpret
these earlier supplied-return results. The three remaining lower algorithms,
the field writer's source adoption of this caller, complete reporters, native
fault continuation, live bindings and standalone DLL remain unfinished.

## Required getter/field/error source chain, 2026-11-29

The new required-source route now connects both error-setter CALL sites,
the resolver, ordinary getter and field writer. The getter dispatches source
at its actual `4203DCA8` CALL before any whole-field joint. The child owns RET0;
the parent retains its late current-ESP cleanup. Earlier routes, bundles,
interfaces and ordinary exports remain available.

The integration suite passes **2,088 software checks**, with 24 uninstrumented
positive anchors and eight observer anchors. Inspected positive row sets are
upper25/getter43/fields54 (122 disjoint reached rows); constructed11/30/52 are
overlapping subsets and add no rows. These are distinct from the conditional
**146-instruction / 398-byte** static union. No new selected rows are claimed.

Genuine EBP, sparse unused data, nested physical records, source-only ordinal
gaps, current frames/cleanup, captured operands, callback/input failures and
a field-write prefix are checked. The unchanged legacy suites retain parent
store-prefix coverage; shared FP-state regressions also pass: **7,122 checks across five suites**.
No original module or native numerical fixture executes. See [source adoption,
limits and build commands](research-tools/NATIVE_MATH_CONTEXT_SOURCE_ADOPTION.md).
Twelve lower CALL sites, their algorithms, complete reporters, native fault
continuation, live bindings and standalone DLL remain unfinished.

## Math context field writer, 2026-11-29

The ordinary `4203DE01` body passes **1,663 software checks**, reconstructing
**54 selected instructions / 153 bytes**. Its separate positive and constructed
exports each contain the same complete, unique 54-row set; the constructed set
adds no rows. Seventeen uninstrumented positive anchors and two observer anchors
are checked against literal field bytes and physical call records.

The body retains seven fresh pointer loads, seven field writes (including two
WORD stores), the checked memory-AND read/write, ten captured-SP PUSHes, both
actual CALLs and current-frame LEAVE/RET0. Checks cover all 16 entry residues,
aliases, narrow CX input, relocated frames, store prefixes and failures. Final
EAX and the last returned ESP stay genuinely unavailable in the baseline; the
source query set verifies neither is read. Live unknown conditions are checked
separately from poison.

The clean archive also passes shared FP-state software regressions (379):
**2,042 checks across two suites**. No original module or native numerical
fixture executes. Both lower calls and the getter's adoption of this ordinary
body remain unresolved. See [field-writer scope and build commands](research-tools/NATIVE_MATH_CONTEXT_FIELDS.md).
Complete reporters, lower algorithms, native fault continuation, live bindings
and standalone DLL remain unfinished.

## Error-slot to context-getter source connection, 2026-11-29

The required-source overloads now enter ordinary `4203DC15` at the actual
resolver CALL, with no whole-getter joint or callback on this route. Each
source child owns its RET; the retained legacy overloads remain available.
The static caller union is **92 instructions / 245 bytes**, with eleven lower
calls still unresolved. This connection adds no new instruction selection.

The new suite passes **2,289 software checks**: 23 uninstrumented normal
invocations and seven observer invocations. The inspected exports separately
cover all 25 upper rows and 21 getter rows for the chosen paths; they do not
claim 92 dynamically executed rows. Checks include one route at all 16 stack
residues, both setter store prefixes 0..3, current aliases/frames and final EBX,
missing inputs, failed lower calls, captured-SP mutation and target-read failure
before the lower joint.

The clean archive also passes the unchanged legacy error-slot suite (787)
and shared FP-state suite (379): **3,455 checks across three suites**. No
original module or native numerical fixture executes. The standalone getter
suite retains its separate full 67-row branch matrix. See [source-connection
scope and build commands](research-tools/NATIVE_MATH_ERROR_SLOT_CONTEXT_JOIN.md).
Complete reporters, lower callee algorithms, native fault continuation, live
bindings and standalone DLL remain unfinished.

## Math context-getter caller, 2026-11-29

The ordinary `4203DC15` local caller passes **1,579 software checks**. Its
separate observer covers all **67 selected instructions / 177 bytes**; the
60-row constructed set overlaps and adds no rows. Uninstrumented ordinary
results are checked separately against explicit literal per-call packets.
Both exported coverage files are verified for complete, unique row sets.

All 20 PUSH and 11 CALL rows use captured SP and operand descriptors. Checks
retain five fresh global reads, two current indirect targets, physical packets
and cleanup, local NEG/SBB/branch flags, current final EBX and lazy EAX output.
Unused incoming-formal bytes are absent. Lower GP/FP/stack effects are supplied
phase scenarios; all eleven lower calls remain unresolved. Opaque conditions
are unknown, with reached branch flags produced locally.

The clean archive also runs shared FP-state software regressions. No original
module or native numerical fixture executes. See [context-getter scope and
build commands](research-tools/NATIVE_MATH_CONTEXT_GETTER.md). The error-slot
source connection is validated above. Complete reporters, lower callee algorithms,
live bindings and standalone DLL remain unfinished.

## Math error-code slot helpers, 2026-11-29

Two ordinary entries pass **787 software checks**, reconstructing **25 selected
instructions / 68 bytes**. The separate positive observer covers all 25 rows;
the 23-row constructed set overlaps and adds no rows. Both exported coverage
files are inspected for their complete, unique row sets. The uninstrumented
ordinary exports are checked separately against literal anchors.

The setter retains sequential subtraction flags, both physical calls to its
ordinary child, conditional DWORD `21h`/`22h` stores and its actual returns.
The resolver preserves the zero-pointer fallback and nonzero wrapping `+10h`.
The legacy route retains an explicit joint call to `4203DC15`. Opaque conditions are
unknown until source TEST/ADD instructions define them. Checked store prefixes,
current stack/formal aliases and the captured ESP/EBP PUSH are covered.

The clean archive also runs shared FP-state software regressions. No original
module or native numerical fixture executes. See [slot-helper scope and build
commands](research-tools/NATIVE_MATH_ERROR_SLOTS.md). Complete reporters,
remaining callees, live bindings and the standalone DLL remain unfinished.

## Math handler dispatch and captured stack inputs, 2026-11-29

The ordinary `42041D42` caller passes **833 software checks**. Its separate
test observer reaches all **21 selected instructions / 54 bytes**; the
uninstrumented ordinary entry is checked against independent literal anchors.
The constructed 21-row set overlaps and adds no rows. Both external callee
algorithms remain explicit supplied bindings.

Three PUSH rows and two indirect CALL rows retain their row-entry stack input
alongside the value, base or target descriptors. New additive ABI operations
reserve CALL capacity before checked writes and recheck lifecycle/registry
state before publishing ESP or a ticket. Tests cover aliases, current GP/FP/stack captures, unknown
opaque-return conditions, write prefixes, allocation failure and reentrant mutation rejection.
Existing ABI methods and protected provenance recover unchanged after
stripping the marked additions.

The clean archive runs the new suite plus the existing ABI and shared FP-state
software regressions. No original module or native numerical fixture executes.
See [dispatch scope, failure semantics and build commands](research-tools/NATIVE_MATH_HANDLER_DISPATCH.md).
Complete reporters, remaining callees, live bindings and the standalone DLL
remain unfinished.

## CRT math handler predicate, 2026-11-29

The ordinary `42041D25` leaf passes **726 pure integer checks**; shared
FP-state adds 379, for **1,105 checks across two focused suites**. Its test
observer reaches all **8 selected instructions / 29 bytes**. The uninstrumented
ordinary export is checked separately against literal anchors; the constructed
eight-row set overlaps and adds no rows.

Checks retain three separate current DWORD acquisitions, both cookie reads,
XOR and rotate input snapshots, zero/one/multiple rotate flags, final TEST
conditions, partial AL and unknown high-bit metadata, exact read failures,
all 16 stack residues and actual returns. No FP backend, native numerical
fixture or original module executes.

See [handler predicate scope and build commands](research-tools/NATIVE_MATH_HANDLER_ENABLED.md).
Complete reporters, remaining callees, live bindings and the standalone DLL
remain unfinished.

## Ordinary x87 control-word helper, 2026-11-29

The new ordinary export of the existing `42044935` body passes **1,633
constructed checks**. Shared FP-state adds 379, for **2,012 checks across
two focused suites**. The existing diagnostic entry records all **18 selected
instructions / 42 bytes**; its trace is separate from the ordinary entry's
physical-result checks. This exposes previously selected rows and adds no
new instruction rows.

The suite covers literal mask/flag results, all 16 stack residues, physical
RET and caller-owned formals, two register-input snapshots, current mask and
frame aliases, exact operand widths, two-byte write prefixes, stale tickets
and pending WAIT delivery. The two AND rows capture their GP inputs before
checked memory callbacks. Existing checked storage rejects incomplete or
oversized reads. No native fixture, original binary or new arithmetic
profile is used.

See [ordinary control-word scope and build commands](research-tools/NATIVE_MATH_CONTROL_WORD.md).
Complete reporters, live bindings and the standalone DLL remain unfinished.

## CRT math result handler source, 2026-11-29

The ordinary `42027286` handler passes **10,034 checks**, reaching all
**232 selected instructions / 640 bytes** on successful authored paths.
The constructed/current/failure union is an overlapping 212-row subset and
adds no rows. Seven physical child calls compose the published status,
decomposition and control helpers; one plain RET leaves the three physical
caller formals untouched.

The suite verifies literal priority/residual and overflow behavior,
underflow threshold/guard/sticky/tie/carry paths, NaN rewriting, all 33 own
computational origins, six status sites, seven supplied child-WAIT records,
current frame/formal/global aliases, genuine scratch holes and each own
eight-byte publication prefix. Masked snapshot work after a live-state
mutation is distinguished from its rejected publication/commit.

Native requests total **2,780**: fmod 2,377, power 229 and additional x87
174, plus **40 separate power constructor admissions**. The compiled reused
intervals and relocations match the approved fixtures. All actual numerical
work uses supported fully masked current controls and PC00/10/11; unmasked
and pending cases use supported constructed effects or pre-kernel rejection.
Defined host state is restored after native work. The recorded host reports
AuthenticAMD family 26/model 68/stepping 0 under Microsoft Hv.

These are authored source observations with explicit profile/input limits,
not original-runtime parity. Complete reporters, wider CPU profiles, native
fault continuation, live bindings and the standalone DLL remain unfinished.
See [handler scope and build commands](research-tools/NATIVE_MATH_HANDLE.md).

## CRT control helper source, 2026-11-29

Five ordinary entries pass **7,906 constructed checks**; shared FP-state
adds 379, for **8,285 checks across two focused suites** with strict MSVC
19.44 Win32 Debug settings. Fresh static review matches **204 instructions /
524 bytes**, four direct source calls and five plain returns. Successful
authored paths reach all 204 rows. The constructed/current/failure union is
an overlapping 181-row subset and adds zero rows. No native fixture or
original instructions execute.

Checks cover integer mask/rounding/precision encodings, partial GP and flags,
physical nested calls, REP element/byte prefixes, reached ABI/ENV admission,
written/retained environment bytes, fresh loads and aliases, signed live
global selection, MXCSR transport, checked stores and stale tickets. A
focused regression verifies that a memory callback cannot replace the
register operand of the same OR instruction; its owned snapshot retains
masked-input laziness.

Together with the earlier disjoint 135 rows, these entries implement the
selected **339-row / 868-byte CRT prerequisite source closure**. This is
not a completed reporter or original-runtime validation. Explicit DF/ES and
legacy ENV profile restrictions, remaining reporter algorithms, wider CPU
profiles, live bindings and the standalone DLL remain material limits.
See [source scope and build commands](research-tools/NATIVE_MATH_CONTROL_HELPERS.md).

## Protected32 x87 environment protocol, 2026-11-29

The ENV28 suite passes **6,960 constructed checks**; shared FP-state adds
379, giving **7,339 checks across two focused suites** with strict MSVC
19.44 Win32 Debug settings. No native fixture, original module, data image
or hardware environment instruction is used.

The tests cover literal pre-save versus post-save state, all twelve admitted
current CWs and 768 load CWs, TOP/physical tags, written and retained gaps,
every full-output store prefix, malformed effects, immutable request/input
snapshots, reentrant and foreign owners, stale/expired tickets and a pending
load followed by a separate constructed WAIT. Removing only the marked
additions recovers the previous shared header/state exactly; numerical IDs
0..72, their layouts, the 25 fields and Large108 remain unchanged.

This explicitly supplied legacy selector-transport profile requires a
warranted source CPUID.07H.00H:EBX[13]=0 binding and complete retained raw80
values for loaded-nonempty slots. It does not infer historical or host CPU
support. The CRT environment-query source, complete reporters, native
profile evidence, live bindings and standalone DLL remain unfinished.
See [contract, limitations and build commands](research-tools/NATIVE_FP_ENVIRONMENT.md).

## CRT math error helper source, 2026-11-29

The three ordinary helpers pass **44,433 checks** with strict MSVC 19.44
Win32 Debug settings. Fresh static review matches **135 instructions / 344
bytes**, two physical calls and three plain returns. Successful authored
paths reach all 135 selected rows. The constructed/failure/current-state
union covers 133 of those same rows and adds zero; the counts are not additive.

The run makes **12,760 native instruction requests**: fmod fixture 10,048,
power fixture 1,111 and additional x87 fixture 1,601. The power fixture's
40 constructor admissions are separate. Two individual effects are supplied
constructively. All native computation uses supported fully masked controls
and PC00/10/11; pending and unmasked boundaries execute no unmasked arithmetic.

Checks cover all status-mask combinations, current PC/RC, physical calls and
cleanup, signed-zero/nonfinite rewrites, actual exponent overflow and flags,
live output pointers, origins, sparse inputs, partial stores, stale tickets
and pending delivery. Defined host FP fields are restored after native work.
No original instructions or data image are needed. Complete reporters,
ENV28, live bindings and the standalone DLL remain unfinished; these tests
do not establish original-runtime parity or native fault continuation.
See [helper scope and build commands](research-tools/NATIVE_REPORT_MATH_HELPERS.md).

## Additional x87 numerical fixture, 2026-11-29

The five-form numerical fixture passes **33,487 checks**, executing **2,623
requested instructions** with zero constructor numerical admissions. The
per-form counts are FUCOMP 195, FMULP 157, FISTP32 1,976, FDIVRP 158 and
FLDPI 137. Each successful request checks restoration of the defined host
FXSAVE fields; reserved bytes are excluded. The independently audited fixed
intervals contain one requested opcode and no intervening calls or unrelated
numerical instructions.

Tests exercise supported fully masked PC00/10/11 controls, all RC/TOP values,
direct raw80 integer half/boundary values, PI constants, finite/special/empty
operands, masked range causes, sparse fields, genuine/unbound origins and
checked publication/ticket failures. Required output-tag preservation bytes,
consumed tag/raw coherence and malformed FOP checks precede execution.
Unmasked and prior-pending effects remain constructed; no unmasked numerical
instruction or reserved-PC01 computation is executed.

The observed profile is reported CPUID `00B40F40`, AuthenticAMD family
26/model 68/stepping 0 under Microsoft Hv, hardware MXCSR mask `2FFFF`.
Captured causes and payloads are not cleared or normalized to satisfy tests.
These are individual-instruction observations, not original-runtime parity.
Together with protocol 5,287 and FP-state 379, the focused total is **39,153**.
The reporter algorithms, ENV28, live bindings and standalone DLL remain
unfinished. See [scope and build commands](research-tools/NATIVE_REPORT_X87.md#native-numerical-fixture).

## Additional x87 math contracts, 2026-11-29

The five added instruction forms pass **5,287 constructed checks**. Existing
FP-state 379, power-protocol 4,619 and fmod-protocol 55 checks also pass,
giving **10,340 checks across four focused suites** with strict MSVC 19.44
Win32 Debug settings. Existing opcode values 0..67 and their dispatch paths
remain unchanged; the new forms use IDs 68..72.

The tests cover selected register/constant/integer-output shapes, physical
ST1 destinations and pops, status/cause priorities, stack faults, PI rounding
constants, genuine/unbound origins, lazy input acquisition and retained
snapshots. FISTP32 distinguishes suppressed invalid from a committed rounded
integer/pop with pending precision. Checked-output examples retain partial
bytes without committing prepared FP state; actual helper memory stores
remain the future source caller's responsibility. Stale and reentrant state
changes invalidate prepared results.

This is instruction-effect protocol validation. Ordinary arithmetic and
integer-conversion numerical truth remains the individual backend's
responsibility; constructed result literals are not native numerical
execution evidence. No original module, numerical probe or reporter executes
in these suites. A native numerical fixture, complete reporter algorithms,
their source joins and the separate 28-byte environment instructions remain
unfinished.

FUCOMP's selected C1-zero interpretation is explicitly an inference from the
FCOM cross-reference, with separately qualified masked observations; it is
not presented as an explicit normal-case rule in the FUCOMP flags table.
See [contracts and build commands](research-tools/NATIVE_REPORT_X87.md).

## Native power source graph, 2026-11-29

The ordinary `42032780` power entry passes **62,923 assertions** with authored
data and **95,046 assertions** in the separate optional matching-data run.
The optional run repeats and extends the default corpus; these counts are
not additive. Both use strict MSVC 19.44 Win32 Debug settings and supported
masked single-instruction fixtures. The shared FP-state suite remains 379
checks.

The optional runtime union covers exactly **880 main/vector rows**: 868 on
ordinary successful paths and twelve additional rows through explicitly
constructed states. Its main CALL/RET unions are 13/26, compared with 12/24
on ordinary successful paths. The complete selected graph has 1,221 rows /
4,446 instruction bytes, including 341 rows in previously tested children.
Those static and component counts are not an observed 1,221-row runtime
coverage claim.

Tests cover actual formals, frames, ST0 and plain RET; supported CW/MXCSR
controls; finite and nonfinite paths; current reporter frames and result
reloads; partial registers, flags, origins and unbound inputs; and raw XMM
upper-half requirements. The save/restore corridor checks the real 108-byte
image, reset CW037F, every partial save prefix, all short restore captures
and current DS-addressed pointers. Memory alignment, read/store prefixes,
all 25 FP fields, stale prepared results and coordinated poisoning have
separate assertions. Constructed coverage includes post-child EAX, sign and
saved-control mutations; it does not establish ordinary reachability.

The optional fixture verifies one complete immutable image snapshot by exact
size and SHA-256 before exposing only 19 data ranges / 14,724 bytes. Gate and
report-policy overrides, stack, origins and processor state remain authored.
The default fixture needs no original image. Neither run executes the
original core or establishes historical processor/runtime bit parity.

The two reporter algorithms remain named dependencies. In particular, x87
error paths can propose rescaled intermediates; a no-op reporter fixture
does not establish the final overflow/underflow result. Captured input and
pending-exception tests do not prove native page-fault priority or OS
continuation. Full reporter source, live bindings, consumer adoption and the
standalone DLL remain unfinished. The sections below record separate component
checkpoints and their then-current limits. See [build commands](BUILDING.md#native-power-source-graph)
and [source contracts](research-tools/NATIVE_RUNTIME_MATH.md#native-power-source-graph).

## Power reporter source wrappers, 2026-11-29

The ordinary entries at `42050910` and `42050927` pass **21,446 checks**,
covering all 32 distinct selected rows / 83 instruction bytes. The two entry
graphs contain 28 and 23 rows with a shared tail. Strict MSVC Win32 Debug
fixtures run both production entries and a renamed trace copy across all 16
stack residues and eight TOP values. The shared FP-state suite remains 379
checks.

Tests verify literal record/formal/result bytes, source write order, the
untouched second argument in `50927`, every distinct prologue/record/outgoing
store prefix and all 25 FP fields remaining unchanged on a failed FSTP store.
They distinguish ADD ESP,-20h addition flags from subtraction flags. Reporter
returns independently redirect ESP and EBP; result, saved-CW, saved-EBP and
return-cell loads use those actual current frames. Both CW branches, the
separate CW reread, missing returned inputs, reached origins/unbinding,
short reads, actual RET checks and coordinated poisoning on reporter throw
are covered.

Pending cases stop at the reached FSTP, returned FLD or conditional FLDCW
prefix before unmasked host execution. Reserved PC01 is constructed control
transport only. The named reporter is an authored fixture effect; its
algorithm, full power control flow, native fault continuation and live
adoption remain unfinished. Production exports the two source entries and
contains no fixture or renamed trace-copy symbols. No original core/game is
executed. See [build commands](BUILDING.md#power-reporter-wrappers) and
[source contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-reporter-source-wrappers).

## Power special-case source helpers, 2026-11-29

The three ordinary entries at `42049F50`, `42050E46` and `42050EAE` pass
**87,817 checks** with strict MSVC 19.44 Win32 Debug settings. The observed
union covers all 230 new selected rows: 226 through ordinary successful input
paths and four through an explicitly constructed post-real-classifier EAX
mutation. The existing classifier and round bodies execute at their five real
nested CALL sites. The 282-row / 686-byte closed graph is static evidence;
it is not an observed ordinary 282-row coverage claim.

The numerical router executes **27,728 requested single instructions**, with
40 separately counted host-admission probes. Tests cover all three physical
entries, partial-register masks, CF-preserving INC, CF-only self SBB, actual
CALL/RET and cleanup, current frames, DS output pointers and aliases. All 60
direct computational-origin failure points, all 30 explicit memory-read short
captures, each byte prefix of seven direct stores and the real Round store,
prologue/LEAVE/RET failures, pending-exception prefixes and unbound metadata
are exercised. The shared FP-state suite remains 379 checks.

Ordinary masked raw SNaN is quieted before the classifier and returns 02 with
IE in the tested profile. The separately labeled fallback mutation does not
establish an ordinary masked SNaN route. Numeric fixtures retain their masked
supported control profiles; reserved PC01 is not admitted for arithmetic.
Production uses the recovered helpers and individual-instruction interface,
with no complete classification/parity/special-result host callback.
Full power control flow, general unmasked numerical execution, OS continuation
and live adoption remain unfinished. No original core/game is executed. See
[build commands](BUILDING.md#power-special-case-helpers) and
[source contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-special-case-source-helpers).

## Power vector source instructions, 2026-11-29

The source-only vector suite passes **20,831 checks**, reaching exactly all
207 selected raw XMM sites / 1,099 instruction bytes across 19 mnemonics.
Independent literal outputs cover each site under two authored input patterns;
these are individual source-fragment entries, not complete ordinary power
paths. The suite checks actual fallthrough addresses, memory widths and
directions, all eight GP registers and preservation of unrelated FP fields.

Focused cases cover deferred EE/44 shuffles and self unpacking, selected-word
availability, GP low16 insertion, logical identity/annihilator/mixed masks,
both packed shift lanes, five variable-count shift sites and counts 0/63/64
and large unsigned64. Signed maximum, equality masks and byte-sign extraction
have explicit raw-bit cases. Initial full-width ANDPD rejects missing incoming
upper halves before publishing a guessed partial result. Memory checks include
short captures, aligned-load faults, SS bounds and every completed prefix of
the reached eight-byte stores.

Strict MSVC 19.44 Win32 Debug builds use `/W4 /WX /fp:strict /arch:SSE2`.
The shared FP-state suite remains 379 checks. No numerical instruction backend,
original core or game is executed by these source tests. Full power control
flow, numerical paths, reporting/context joins, fault continuation and live
adoption remain unfinished. See [build commands](BUILDING.md#power-vector-source-instructions)
and [source contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-vector-source-instructions).

## Power control and input source helpers, 2026-11-29

The ordinary entries at `42050985` and `420509B5` pass **10,257 checks** across
all 27 selected source rows. Fresh static traversal verifies 90 instruction
bytes, both loader returns and the control helper's return. Strict MSVC Win32
Debug tests cover all 16 stack residues, saved-CW low-word retention, temporary
high-word writes, exact raw80 special-value construction, current EDX input,
all three overlapping scratch stores and every partial-write prefix.

The tests also cover input/scratch aliases, repeated current input reads,
returned EAX/ECX and integer conditions, independent DS/SS origins, unavailable
inputs, short reads, actual return words and pending-exception prefixes.
Authored trace mutations test late-read dependencies; they are not additional
original reachable-path claims. An independent build repeats the 10,257 checks.
The shared FP-state suite remains 379 checks.

PC00/01/10/11 control images are transported; reserved PC01 has constructed
control effects only. Numeric FLD transfers use the existing masked test
fixture. The production library contains neither fixture nor trace-copy
symbols. No original core/game or unmasked numeric instruction is executed.
Full power source, its reporting/context joins, fault continuation and live
adoption remain unfinished. See [build commands](BUILDING.md#power-control-and-input-helpers)
and [source contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-control-and-input-source-helpers).

## Power x87 numerical fixture and observed DE, 2026-11-29

The numerical suite passes **20,086 checks**, executing 2,329 requested
instructions plus 40 separately counted masked host-admission probes. It
exercises all eleven native arms: the nine power forms and existing
FRNDINT/FUCOM ST1. Coverage includes all TOPs, supported PC00/10/11 and all RC,
finite/special/empty operands, double pops, raw80/tag classes, operand and
metadata laziness, supplied/unbound origins, sticky-status measurement,
retained untouched fields, malformed inputs and stale-ticket rejection.

Actual host qualification reports signature `00B40F40`, hypervisor bit set,
VMM `Microsoft Hv` and maximum hypervisor leaf `4000000C`. The measured
FUCOMIP profile preserves C1 for nonempty operands and reports DE for true
and pseudo-denormal operands. Default `IntelSdm093` remains IE-only/C1-zero;
the fixture rejects incompatible Intel inputs before numerical execution.
The observed profile remains fully masked and is not a bare-silicon claim.

Independent isolated controls distinguish instruction behavior from FRSTOR
or save effects: 256 comparisons plus 256 restore-only controls pass 2,368
record assertions. Immediately restored/no-op status has no causes; 64 normal
denormal comparisons add DE, while 192 SNaN/unsupported/empty pairings report
IE only. The production validator changes only the observed FUCOMIP cause
mask. The protocol suite now passes **4,619 constructed checks**, retaining
all 4,381 earlier assertions and adding 238 DE/profile/priority assertions.
The default Intel, pending-prefix and other-opcode contracts are unchanged.

All machine arms capture host state after restoring it, before returning to
C++. The subsequent C++ check compares architecturally relevant FXSAVE fields,
not all reserved bytes. Independent COFF inspection verifies each requested
opcode and excludes calls, branches or unintended computation from the
protected interval. Transcendental/NaN observations are environment-qualified;
F2XM1 domain and directed-rounding endpoint limits are explicit.

The earlier nine-suite / 55,911-check regression belongs to the preceding
protocol checkpoint's frozen sources. This numerical/profile correction has
its own focused validation. No original core/game or unmasked numerical
instruction is executed. A complete native power body/helper graph,
unmasked numerical binding, fault continuation and live adoption remain
unfinished. See [build commands](BUILDING.md#power-x87-numerical-fixture) and
[fixture scope](research-tools/NATIVE_RUNTIME_MATH.md#power-x87-numerical-fixture).

## Power x87 register instruction contracts, 2026-11-29

At the initial protocol checkpoint, the constructed-effects suite passed **4,381 checks** for IDs 59 through
67: FLD1, FCOM/FCOMP ST1, FCOMPP, FUCOMPP, FUCOMIP ST1, FSUBR ST1,ST0,
F2XM1 and FYL2X. The physical protocol covers all TOPs, double-pop wrap and
retained payloads, operand/tag laziness, status/cause masks, genuine or unbound
origins, prior-detector provenance, condition availability and generation
invalidation. Independent static inspection verifies 26 selected sites / 52
bytes in the unchanged pinned core; this is not full power-body coverage.

Literal cases include FLD1 collision status `0x3A41` followed by FUCOMIP status
`0x0241` under the measured profile or `0x0041` under the Intel contract.
They also distinguish FYL2X newly unmasked zero-divide suppression from
register overflow/underflow/precision result-and-pop commitment. Newly unmasked
Intel FUCOMIP defines only cleared OF/SF/AF (`0x890`), while a prior pending
delivery preserves every condition and does not demand normal operands.

The default `IntelSdm093` C1 rule remains separate from the explicitly selected
fully masked `ObservedAmdFamily26Model68Stepping0MicrosoftHv` profile. Its
reported CPU signature is `00B40F40`, with hypervisor bit set and VMM vendor
`Microsoft Hv`. A separate private masked comparison probe records 7,408
one-instruction executions and 23,768 record assertions. These observations
do not establish bare AMD or unmasked numeric behavior.

The existing FP-state suite passes 379 checks. A separate nine-suite regression
run passes **55,911 checks** with the same three production source files:
runtime math 278, scalar SSE 605, input lifetime 11,232, earlier x87 protocol
55, fmod instruction fixture 2,266, fmod source 5,020, ordinary math helpers
2,332, double SSE protocol 25,845 and double SSE numeric fixture 8,278.
These are separate runs. Production and tests use strict MSVC 19.44 Win32 Debug
settings, including `/W4 /WX /fp:strict /arch:SSE2`.

That checkpoint did not include a numerical fixture for the nine new forms.
Full power source/helper graph, native fault continuation and live runtime
adoption remain unfinished. Constructed unmasked
effects execute no unmasked host instruction. No original core/game was run
or linked into these component tests. See
[contracts](research-tools/NATIVE_RUNTIME_MATH.md#register-x87-forms-for-the-remaining-power-source)
and [build commands](BUILDING.md#power-x87-instruction-protocol).

## Neverlose name restoration, 2026-11-28

The current source directory, visible product names, launcher artwork, runtime
filenames and repository links use Neverlose. The launcher identifies as 1.1.6
and uses the NL mark. Existing CSS, bundled styles and cloud-data paths are
preserved.

Validation passes 21 native/model suites, including all 16 recovered namespace
suites, plus 14 archive/preparer tests, four historical-key controls and seven
server tests. The launcher frontend check reports zero errors or warnings;
the frontend and all four Windows release components build successfully.
The rebuilt application, injector, DLL and original core were not launched.

Source/input checks cover 947 source files, 33 current recovered hashes with
their separately retained original hashes, 34 static-tool pins, 248 runtime
import hashes and 225 unchanged third-party hashes. Branding-derived source
copies are marked as changed. Historical archive member keys remain exact
compatibility metadata, so the pinned extraction/preparation workflows continue
to accept their original archives.

## Double SSE numerical fixture, 2026-11-29

Three strict MSVC 19.44 Win32 Debug suites pass **34,502 authored checks**:
new numerical double SSE 8,278, separate constructed protocol 25,845 and shared
FP state 379. The test-only backend covers the seven additive forms and existing
ADDSD, including captured memory8 and preserved lazy high64. Existing numerical
fixtures are unchanged; the sole production change narrows an unsupported-control
diagnostic to the admitted low16 profile.

All 23 isolated machine arms execute in the numerical cases: six binary forms
with self/distinct/memory variants, three exact signed-pair conversion variants
and two rounded GP-conversion variants. Independent COFF disassembly verifies
one requested numeric instruction and only integer MOV/FXSAVE/FXRSTOR within
request restoration through final restored-host capture. No CALL or unintended
SSE/x87 occurs in that interval; Debug runtime checks are outside it. Each probe
compares the complete saved/restored 512-byte host FX image.

Tests check independent finite/sign/halfway/overflow/subnormal/NaN literals,
all four rounding modes, supported DAZ/FTZ combinations, sparse and alias inputs,
packed status aggregation and exact GP output. CVTDQ2PD reads only its two signed32
source values, uses private masked scratch1F80 and acquires no virtual MXCSR or
old destination. Every partially unmasked arithmetic/rounded-conversion profile rejects
before operand acquisition or hardware execution; unmasked deliveries use
constructed effects separately.

The observed host was AuthenticAMD family26/model68/stepping0. Its hardware
MXCSR mask was0x2FFFF, while the admitted control mask is0xFFFF. Wider hardware
controls such as bit17 reject without normalization. Hardware capability and
admitted inputs are reported separately in the emitted profile JSON. NaN
payload/default-indefinite observations are qualified to that host rather than
claimed universally. Original-core/game instructions were not executed.
The remaining x87 forms, full power-function source and runtime binding remain
unfinished. See [scope](research-tools/NATIVE_RUNTIME_MATH.md#double-sse-numerical-fixture)
and [targets](BUILDING.md#double-sse-numerical-fixture).

## Reader, cache and feedback fmod connections, 2026-11-29

Six strict MSVC 19.44 Win32 Debug suites pass **22,205 authored checks**.
The three new joins contribute 8,829: Reader 2,924, Cache 2,983 and Feedback
2,922. The three existing parent suites retain 13,376 checks: Reader 6,330,
Cache 5,691 and Feedback 1,355, with all selected 1,230/67/83 rows.

Reader cases reach all nine direct remainder CALLs and all ten parent FSTP32
sites, including its separate atan2 store. Exact parent FOP19E/current ESI
origins remain independent from child mappings; the fixed outgoing argument
area follows current ESP without added cleanup. Tests cover 16 caller residues,
literal wrap/nonfinite/raw-word cases, current ESI/control mutation, all nine
checker failures, late missing inputs/origins and partial narrowing writes
without committing any of the 25 FP fields.

Both cache entries and the outer Feedback overload forward the same required
math component. Their active compact miss reaches recovered Collector/remainder
source; their larger miss reaches recovered Reader/remainder source. Tests
check literal result/reason and current cache publication, physical Query/RET/GP/
FS0, lazy hits, late Collector/Reader checker failures and explicitly authored
checker stamp mutations. Real Update/History/Bounds/Resource source is composed
in the selected Reader history corridor; its named engine phases remain authored.

All 28 identified direct remainder calls in seven modern shared-state owners
now have required-source routes. This is an available explicit API path, rather
than a claim that every old typed/compatibility consumer has adopted it. Existing
APIs remain available; the Reader fixture's old main macro gained include hygiene
without changing its assertions or runtime cases. Live bindings, complete
consumer adoption and the full reconstructed core remain unfinished. The original
core/game was not executed. See [scope](research-tools/NATIVE_RUNTIME_MATH.md#required-fmod-source-connections)
and [targets](BUILDING.md#required-fmod-source-join-targets).

## Additional double SSE contracts, 2026-11-29

Nine strict MSVC 19.44 Win32 Debug suites pass **247,401 authored checks**.
The new protocol suite contributes 25,845 constructed checks; the eight existing
suites retain 221,556 checks: shared FP state379, input lifetime11,232, scalar
SSE605, packed MULPS201,655, fmod source5,020, fmod x87 protocol55, ordinary
helpers2,332 and runtime math278. These are a focused run with overlapping
historical coverage, not a new total for every project suite.

Existing opcode values 0..51 remain stable. New forms52..58 are MULSD, SUBSD,
DIVSD, ADDPD, MULPD, CVTDQ2PD and rounded CVTSD2SI32. Constructed effects test
all request variants, output/canonical-index rejection, exhaustive sticky-status
transitions, current RC/DAZ/FTZ preservation, documented per-form cause sets and
immediate vector19 delivery. Scalar results preserve lazy high64; packed faults
suppress the complete destination. CVTDQ2PD publishes full128 without acquiring
MXCSR, while CVTSD2SI32 publishes a separate exact4 GP result.

Malformed outputs, impossible causes, altered controls, stale origins and
normal results accompanying a delivered fault reject before publication.
Generation changes and provider replacement retain their actual mutations and
invalidate stale tickets. The new forms use retained lazy snapshots; no old
instruction route or x87 protocol is changed.

These checks establish state contracts using constructed backend effects.
The following numerical-fixture checkpoint covers double instructions and
ADDSD memory8/lazy-upper handling separately. Full power-function source remains
unfinished. This protocol suite runs no unmasked instruction or original-core code. See
[contracts](research-tools/NATIVE_RUNTIME_MATH.md#additional-double-sse-instruction-contracts)
and [target](BUILDING.md#additional-double-sse-instruction-protocol).

## Ordinary classifier and round entries, 2026-11-29

Three strict MSVC 19.44 Win32 Debug suites pass **3,827 authored checks**:
new ordinary helpers 2,332, unchanged runtime math 278 and Settings 1,217.
The 217-row math switch remains byte-identical as source text. Additive wrappers
select the actual 41-row classifier and 11-row rounding entries without using
the diagnostic API as a runtime dependency.

Classifier cases match literal finite/infinity/quiet-NaN/signaling-NaN codes,
reach all 41 rows through the shared diagnostic entry, and agree with the
ordinary entry on GP and defined/unavailable condition state. They exercise all
16 caller residues, lazy preserved ECX high bits and truncated DWORD/WORD
bindings. Classifier performs no FP or opaque-phase input acquisition.

Round cases check literal results for all four current rounding modes and
PC00/10/11 in the bounded fully masked numerical profile, all eight TOP values
and 16 caller residues, physical local storage/reload and plain RET. Four
independent origin records retain genuine FOPs and current memory tokens;
missing updated metadata stays unbound. All eight partial local FSTP64 write
prefixes retain pre-commit payload, control, tags and instruction/data metadata.
The FRNDINT test arm executes one instruction and preserves the previous
memory data pointer/selector when projecting its separate code origin.

The existing diagnostic APIs and main ordinary math entry remain available.
These helpers are prerequisites for the remaining power-function source, which
is still unfinished. No new opcode protocol or original-core execution is
introduced. See [scope](research-tools/NATIVE_RUNTIME_MATH.md#ordinary-classifier-and-round-entries)
and [targets](BUILDING.md#ordinary-classifier-and-round-helpers).

## Collection, history and Update fmod connections, 2026-11-28

Six additional join suites pass **18,284 authored checks** with strict MSVC
19.44 Win32 Debug: Collector 3,609, Compact 2,210, Lookup 660, EntryTest 4,414,
History 4,174 and Update 3,217. The six corresponding standalone parent suites
retain 33,305 checks and all selected 724/149/278/738/634/761 source rows.

Collector cases reach all eight actual remainder CALLs. Compact forwards the
required math component into the real collector and retains recovered growth.
Lookup, EntryTest and History execute actual Generator/remainder source and
publish the generated history record. EntryTest and History also reach all five
matrix processors. Update's
own two math calls consume physical binary64 arguments and return through its
16-byte cleanup before the separate parent narrowing instructions. The Update
fixture uses History's sentinel return; deeper active generation is proved by
the separate History/EntryTest/Lookup suites, rather than a single complete
Update-to-Generator dynamic run.

Tests cover literal results, all 16 stack residues, independent origins,
returned current frames, early/late missing data and checker exceptions.
Partial parent writes retain their exact byte prefix and pre-commit FP state.
Collector stores use genuine FOP `0x15D`; Update stores use FOP `0x15C`. Legacy fixture
forwarding sentinels remain unchanged. Existing APIs and selected instruction
rows are preserved. Named Time/Movement and other unrecovered algorithms remain
explicit boundaries.

These are reconstructed-source and individual-instruction tests. The original
core/game was not executed. Reader adoption, outer cache/feedback propagation,
live bindings and a complete reconstructed DLL remain unfinished. See
[source scope](research-tools/NATIVE_RUNTIME_MATH.md#required-fmod-source-connections)
and [targets](BUILDING.md#required-fmod-source-join-targets).

## Required fmod source connections, 2026-11-28

Eight focused Win32 Debug suites pass **22,168 authored checks** under MSVC
19.44 with `/W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2`.
The four new joins contribute 12,500: normalization 854, difference 1,807,
Generator 2,662 and Selection 7,177. The four existing parent suites retain
9,668 checks and all selected 98/127/421/852 native rows.

Required overloads enter the actual recovered remainder source and Selection
propagates the required bundle into both angle helpers. Tests reject a
completed host remainder callback, check separate child/parent origins,
all 16 stack residues, actual plain RET boundaries and Selection's own
16-byte argument cleanup. Returned current-frame mutations, missing early/late
mappings and actual checker exceptions retain the reached prefix. Failed
parent narrowing writes retain their exact byte prefix without committing
TOP, tags or instruction/data metadata. Both Generator parent callsites have
separate copied/live cases; its Movement boundary remains an authored opaque
phase. No Movement implementation is adopted by this connection.

Existing APIs remain available. Original-core/game instructions were not run;
live bindings, remaining caller propagation and a complete reconstructed DLL
remain unfinished. See [source connections](research-tools/NATIVE_RUNTIME_MATH.md#required-fmod-source-connections)
and [build targets](BUILDING.md#required-fmod-source-join-targets).

## Standalone native fmod, 2026-11-28

The exact staged source passes **five focused suites / 7,998 authored checks**
under strict MSVC 19.44 Win32 Debug (`/W4 /WX /permissive- /EHsc /Zi /fp:strict
/arch:SSE2`). These counts are a separate focused checkpoint: source / 5,020,
instruction fixture / 2,266, protocol / 55, shared FP state / 379 and existing
runtime math / 278. Earlier broader runs remain separate records.

The source suite's exact executed site sets match all **251 selected rows /
815 instruction bytes / six CALLs**, all 64 FP/control request sites and all
46 computational-origin sites. It reaches all 16 descriptor slots. This is
the union of ordinary-input cases and explicitly synthetic CHECK returned-phase
cases for shared generic postprocessing; it does not claim those generic paths
arise from ordinary binary64 inputs with the unmodified pinned checker.

Tests include literal finite/sign/zero results, both input loaders, nonfinite
payloads, repeated partial FPREM, all 16 caller residues and genuine per-site
origin propagation. They verify late handler reloads from current EBX, POPs
from returned ESP, the signed descriptor category, real three-formal reporting
and redirected current reporter frame/control/result data. Representative ordinary and
instrumented source runs agree on GP/FP/condition states, including unavailable
or undefined condition bits. Incoming ECX high16 can remain unavailable until
the actual masked AND defines the full result.

Partial control-word, FST64 and FSTP80 failures retain exact byte prefixes while
preserving pre-commit FP environment, TOP, tags and raw payload. Named native
failures poison their joint state; missing origins/targets, corrupt RET words,
unknown late continuations and recorded pending delivery stop at their actual
prefixes. There is no completed host `fmod` callback.

The 2,266-check instruction fixture has a separately reviewed fully masked
PC00/10/11 host profile. Independent object inspection checks all 47 numeric
dispatch arms and no CALL/SSE between FRSTOR and FNSAVE. Unmasked scenarios are
constructed protocol evidence. Original core/game instructions were not run.
Bounded source/input checks pass for 947 files, 33 recovered hashes, 225
third-party source hashes and 30 staged build read logs. The two inspected
production archives contain no fixture or instrumented test-entry symbols.
Caller source adoption, live bindings and the full reconstructed DLL remain
unfinished. See [source and binding scope](research-tools/NATIVE_RUNTIME_MATH.md#native-fmod-source).

## Additional x87 instruction contracts, 2026-11-28

The exact staged Win32 Debug source passes **eight focused suites / 2,793,540
authored checks**, built with MSVC 19.44 and `/W4 /WX /permissive- /EHsc /Zi
/fp:strict /arch:SSE2`. This is a separate focused run, not a rerun of every
historical suite.

The new **55-check** protocol suite directly exercises eight additive x87 forms,
including
no-wait status storage, sparse sign/classification inputs, simultaneous FLD
stack-fault priority, pending delivery, origin mapping and stale prepared
results. Independent constructed invalid/overflow/precision effects verify
comparison preservation, adjusted register results and FADDP's actual pop.
These are protocol checks; no unmasked hardware instruction is executed.

The seven existing suites contribute 2,793,485 checks: FP state, input lifetime,
raw80, ordinary runtime math, both 108-byte image suites and FLD32. Runtime math
still reaches 208 of its 217 selected rows. A constant alignment guard now uses
`if constexpr` so the existing math target also builds under strict MSVC warning
settings without changing its behavior.

The clean staged export excludes unfinished implementation files and builds
without original core/game inputs. Source/input checks pass for 941 files,
33 recovered hashes, 225 third-party source hashes and 36 build read logs.
Both affected production archives contain no fixture or test-entry symbols.
Numerical instruction fixtures, the complete
native `fmod` body and live runtime integration remain separate unfinished
work. See the [instruction contracts](research-tools/NATIVE_RUNTIME_MATH.md#additional-x87-instruction-contracts)
and [focused build command](BUILDING.md#additional-x87-instruction-protocol).

## Candidate relation and Loss connection, 2026-11-28

This checkpoint passes **16 affected suites / 28,736 authored checks**: the
14-suite parent regression run / 22,291, standalone Relation / 5,383 and the
dedicated Loss/Relation join / 1,062. These are three separate batches; earlier
21-suite and standalone movement-trace records remain separate runs.

Relation `41B70A30` passes **5,383 authored checks** under strict MSVC x86/SSE2.
Fresh pinned-core traversal, source annotations and authored executed address
sets agree for all 941 selected rows / 3,929 bytes / 48 CALLs, including eight
guards and 72 wrapper NOP bytes. Independent review and a separate strict
rebuild found no actionable source/fixture mismatch.

Tests cover all six direct Property92 calls, 14 header/footer pairs, six atexit
sites, 13 distinct FS2C reads, both complete decoded formatter argument sets,
the live signature token's extra dereference and final convar policy. They
include all offset endpoints on both occurrences, both PEB failure prefixes,
42 named primitive CALL failures, raw BL/high EAX, unavailable high24 with
known AL, current frames/FS0, late target aliases, partial stores and 16 caller
residues. The source has no numeric backend or x87-origin argument.

Loss's required source bundle now enters Relation941 at both `41371DFD` and
`41372272`, immediately after the real CALL store and before opaque handling.
Relation owns RET4. Earlier ordinary boundaries remain available, and both
optional pointers initialize explicitly. Fourteen affected ordinary and
connected Scalar/Loss/Update/Feedback suites pass **22,291 checks**. Their
unreached relation primitives remain unavailable; standalone and joined
fixtures establish different paths. Earlier checkpoint totals remain separate.

The 1,062-check join enters real Relation at both Loss call sites through
identity/null, mode6 and network/direct-team/final-convar paths. Whole Relation
and Exit callbacks throw. It preserves raw high EAX with false AL and known AL
with unavailable high24, both actual return words, RET4/current FS0 and the
Loss caller's AL-only consumers. Real Exit/Filter/Primary/cookie source,
independent four Loss FSTP origins, all 16 residues, missing first/second
operands and early/late primitive failures are included. Independent source
and joined fixture reviews found no actionable mismatch.

Seven affected production archives contain no fixture/trace symbols. The exact
staged source configures, builds and passes both new standalone/join tests.
Bounded source/input checks pass for 939 files, all 33 recovered and 225
third-party source hashes, and 57 staged compiler/link read logs. Movement,
remaining runtime helpers, live bindings, native fault/unwind continuation and
gameplay remain unfinished. Original core/game instructions were not executed.
See the [relation and source connection record](research-tools/NATIVE_CANDIDATE_RELATION.md).

## Movement trace helper, 2026-11-28

The standalone `4146B100` shared-state body passes **4,833 authored checks**
under strict MSVC x86/SSE2. Fresh pinned-core traversal, source annotations and
executed address sets agree for all 132 selected rows / 436 instruction bytes /
two CALLs, including 28 wrapper NOP bytes and one explicit guarded successor.
Independent review and a separate strict rebuild found no actionable mismatch.

Tests cover analytic Ray bytes and untouched padding, 16 caller residues,
current ESP/EBP/GP/FP/FS0, late virtual target capture, direct cookie4/RET16,
equal/nonfinite comparisons, exact memory widths, controls, lazy inputs,
aliases, partial stores and real primitive failure prefixes. UCOMISD consumes
exactly eight bytes through a fixture-local one-instruction adapter; production
contains no fixture symbols or host numerical implementation.

This is a separate standalone checkpoint. Its 2,479-row movement parent and
Generator adoption remain open. It does not rerun or enlarge the preceding
21-suite record below. Original core/game instructions were not executed.
The exact staged source configures, builds and passes its standalone CTest.
Bounded source/input checks pass for 934 files, all 33 recovered and 225
third-party source hashes, and 18 staged compiler/link read logs.
See the [movement trace source record](research-tools/NATIVE_MOVEMENT_TRACE.md).

## History growth and scalar exit source, 2026-11-28

This checkpoint passes **21 affected suites / 52,228 authored checks** under
strict MSVC 19.44 Win32 Debug/SSE2. It reruns the affected ordinary and
connected Scalar/update/Feedback paths, both new standalone bodies and the
Lookup/Generator/Growth, EntryTest and History connections. Earlier checkpoint
counts below remain separate runs. This checkpoint ran as 20 regression
suites / 51,670 checks plus the added Loss/Exit suite / 558 checks.

Growth matches all 106 selected rows / 293 instruction bytes / eight CALLs,
with 11,533 standalone checks. Exit matches all 532 rows / 1,609 bytes /
13 CALLs, with 3,311 standalone checks. Fresh static traversal, source
annotations and authored executed address sets agree. Independent source
reviews found no actionable mismatch. Neither suite executes original core
or game code.

Required Lookup now enters Generator's source-owned Growth106 call. Its
2,969-check fixture reaches actual allocation, fill, copy and disposal across
16 caller residues, preserves the old record and generates the new record
before the source Lookup scan. Whole Growth callbacks throw. Actual RET8 and
the Generator parent's SUB ESP8 remain intact. Ordinary Generator875 and
Lookup1,616 regressions pass with their earlier boundaries.

Required Scalar now enters Loss's source-owned Exit532 call, including real
Filter11, Primary103, cookie4 and RET16. The full Scalar fixture passes 1,283
checks with earlier literal results preserved; whole Exit callbacks throw.
Loss resumes its actual post-call instruction and retains RET4. New standalone
fixtures cover unavailable/current state, partial stores and actual native
primitive failures in addition to full selected instruction coverage.
The dedicated Loss/Exit join passes 558 checks for the numeric result,
signed surface WORD, fallback publication, both iteration bounds, current
Primary frame, three independent cookies, lazy state and failing prefixes.

Twelve affected production archives have no fixture/trace symbols. The exact
staged source configures and builds the dedicated Loss/Exit fixture. Bounded
source/input checks pass for 930 files, all 33 recovered and 225 third-party
source hashes, 648 central build read logs and 51 staged-build read logs.
Allocator/CRT internals, movement, relation, engine/client
bodies and other remaining runtime helpers retain explicit native boundaries.
Full binary reconstruction, fault/unwind continuation and gameplay remain
unfinished; the excluded exponent table still blocks the complete DLL.
See [growth and exit source scope](research-tools/NATIVE_HISTORY_GROWTH_AND_SCALAR_EXIT.md).

## Scalar gate, factor and loss source, 2026-11-28

This checkpoint passes **13 affected suites / 21,622 authored checks** under
strict MSVC 19.44 x86/SSE2. It covers all three child bodies, the new full
Scalar join, ordinary/earlier Scalar and update routes, and current outer
connections. The preceding 17-suite / 39,699-check and 20-suite records are
separate runs.

The newest Scalar bundle requires the trace pair plus recovered Gate112,
Factor338 and Loss505. Each reached child enters source immediately after its
actual CALL store, before opaque handling. Gate owns RET32; factor owns plain
RET followed by Scalar's ADD ESP0C; loss owns RET4. Earlier ordinary,
primary-only and trace-pair APIs keep their separate boundaries.

Factor's 3,229 checks cover all 338 selected rows, 1,167 bytes, 15 CALLs, eight
switch slots, six guards and 85 wrapper NOP bytes. Body/head convar calls
supply actual ST0; separate genuine origins cover both FSTPs and the final
FLD. Property92 and CRT initialization remain source-owned.

Loss's 3,857 checks cover all 505 selected rows, 1,765 bytes, ten CALLs, 20
switch slots, four guards and 96 wrapper NOP bytes. They include the actual
uninitialized signed surface-index WORD, current frames/targets/cookie, four
genuine FSTP transactions and partial/failing prefixes. Unproved x87
environment fields remain unbound. Relation and exit finding remain exact
named native dependencies.

The full Scalar join passes 1,172 checks. One path reaches all three helpers,
both trace bodies and actual adjustment; separate cases check literal Gate
50/current-state40/rounding results, factor4 into Scalar400, and numeric Loss
result `0x429F5555`. Sixteen caller residues, missing operands and actual child
primitive failures are included. Full child instruction coverage comes from
the standalone suites, not the parent anchors alone.

Connected Update now requires this Scalar bundle through reader, caches and
Feedback. Direct Update passes 103 checks and the outer update fixture passes
1,803, including real Gate pow/FSTP and current resource storage. The outer
selection fixture passes 110. These cases keep Factor/Loss primitives
unavailable; the full Scalar fixture exercises their distinct corridors.

Independent reviews found no actionable mismatch. No original core/game code
was executed. Native pow, relation/exit, remaining History/runtime helpers,
fault continuation and the full DLL remain unfinished. Constructor and
time-controller implementations remain excluded.

## Outer Feedback and generated history, 2026-11-28

That preceding checkpoint passed **17 affected suites / 39,699 authored checks** under
strict MSVC 19.44 x86/SSE2. It reruns the ordinary Feedback/cache/reader APIs,
the earlier outer policy joins, relevant EntryTest routes and generator bodies,
plus the new connections and target gate. The preceding 20-suite / 48,136-check
and 49-suite combined records remain separate runs.

The connected source bundle now propagates through Feedback83, both cache
wrappers and Reader1230. The new reader bundle requires connected Update,
which retains the required History and Scalar trace-pair components. Selection
and all baseline source children remain required. The earlier ordinary,
baseline and policy APIs retain their separate scope.

The outer update fixture passes 1,883 checks: 16 cache-to-update caller stack
residues, 16 complete Feedback-to-update residues, and failure propagation from
the actual Primary engine primitive. It checks physical saves and returns,
literal compact/result/reason/stamp publication, current FS0 and shared
CPU/FP/condition poisoning. The connected selection fixture passes 110 checks
through cache and full Feedback. History takes its actual sentinel path in
these outer update cases; the separate nested History fixture exercises the
full index/lookup/matrix graph.

EntryTest's connected bundle now requires source-owned lookup and generator.
The lookup/generator fixture passes 1,405 checks, including both genuine FSTP
origins, live movement, growth, complete generated records, returned frame/FP
aliases, partial writes and failures. The strengthened EntryTest fixture
passes 5,694 checks and includes a real generated record that feeds all five
matrix calls. Its cached cases keep unused generator native effects unavailable.

The independent target gate at 413724B0 matches all 112 source/executed rows,
450 bytes and one actual pow CALL. Its 811 checks include physical RET32,
partial AL, lazy formals/state, current ESP/ESI, supplied x87 metadata,
exception/store prefixes and actual pow failures. This standalone body retains
pow as an exact native boundary; Scalar's gate adoption remains open.

Independent reviews found no actionable mismatch. No original core/game code
was executed. Full runtime/gameplay, native fault continuation and the complete
DLL remain unfinished. Constructor, time-controller and ongoing factor/loss
implementations are excluded from this checkpoint.

## Connected lookup, matrices and trace helpers, 2026-11-28

That checkpoint passed **20 focused suites / 48,136 authored checks**
under strict MSVC 19.44 x86/SSE2. It includes the previous seven nested-source
suites, the relevant entry/index/primary/matrix regressions and the new lookup,
generator, without-target trace and connected parent fixtures. The preceding
49-suite combined record remains a separate run. The newest checks ran as a
19-suite regression batch (45,687) and the added Scalar trace join (2,449).

Fresh static decoding and executed address sets agree for lookup278 (899
bytes, five CALLs), generator421 (1,857 bytes, nine CALLs) and without-target768
(3,209 bytes, 20 CALLs). Independent source reviews found no actionable
mismatch. No original core or game instructions were executed.

The required connected EntryTest bundle enters recovered index, lookup and all
five matrix children before opaque-call handling. Its fixture passes 5,445
checks; the separate matrix join passes 6,157. The new History connection
passes 3,939 checks across 16 stack residues, including literal matrix results,
raw input high bytes, physical returns, FS0 and nested failure poisoning.

The connected Update fixture passes 102 checks for History's actual sentinel
return, real bounds/primary source and positive/fallback decisions. Its proof
does not execute the full nested EntryTest path; the dedicated History fixture
does. The new connected Update API also requires Scalar's recovered trace pair.
Older source and ordinary overloads preserve their stated scope.

The Scalar trace join forbids completed trace callbacks and genuinely enters
both recovered trace bodies. Its 2,449 checks include all 84 published bytes,
16 caller residues, current returned stack/register/FS0 phases, child plain
returns and the caller's ADD ESP14, equality/NaN nonpublication, partial stores
and nested failure poisoning. Child768's complete instruction coverage remains
the separate standalone proof.

At that checkpoint, lookup's generator call remained an explicit native
boundary. Generator421 has
an independently tested body with real classifier source and named growth,
fill, movement and fmod boundaries. Without-target trace retains its named
virtual/body/filter/clip effects and publishes through physical output storage.
The complete runtime, native fault continuation and DLL remain unfinished;
constructor and time-controller implementations remain excluded.

## Nested history and primary source connections, 2026-11-28

The newest connection checkpoint passes **7 focused suites / 13,951 checks**
under strict MSVC x86/SSE2: ordinary update (4,231), history (5,217), scalar
(3,371), direct update source joins (318), cache/update join (58), full
Feedback/cache selection joins (110) and the new history/entry join (646).
This focused rerun is separate from the preceding 49-suite combined record.

Required update components now contain a history source bundle that enters
EntryTest738 and index79, and a scalar source bundle that enters Primary103.
Each dispatch follows the actual CALL store and precedes opaque-call handling;
every recovered child owns its native frame, cleanup and return. The older
ordinary boundary overloads retain their original scope.

The history/entry fixture checks 16 caller stack residues, preserved raw pair
high bytes, actual generation publication and all five matrix banks. An
unavailable upper EAX word survives native MOV AL/TEST AL without acquisition.
An actual nested matrix primitive failure preserves its checked store and
poisons the shared CPU/FP/conditions through both source callers.

The scalar/primary fixture rejects whole-primary callbacks and enters the
actual engine virtual14 at 413700E6. It checks engine RET16, Primary's plain
RET, Scalar's ADD ESP14 and final RET20, physical Ray/output fields, current
frame redirects, target-slot aliases, partial failure prefixes and distinct
x87 origins. The cache/update case now reaches the separate primary interface
operand and still publishes action/result2, reason5 and the current stamp.

Source hashes remain unchanged, and connected production archives contain no
fixture/trace symbols. No original core/game instructions were executed.
Remaining matrix/lookup, time, state-constructor and later scalar children
remain bounded dependencies; full runtime/gameplay is unfinished. Constructor
and time-controller implementations remain excluded. See
[required source bundles](research-tools/NATIVE_FEEDBACK_CONNECTED_HELPERS.md).

## Native index, primary trace and matrix helpers, 2026-11-28

The current focused checkpoint passes **49 native suites / 3,856,037 checks**
under strict MSVC 19.44 x86/SSE2. It reruns the preceding 43 focused suites
and adds history index79 (657), the entry/index source join (198), primary
trace103 (727), matrix746 plus its separate three-row terminal (3,878),
RSQRTPS38 (4,094) and signaling CMPLEPS39/CMPLESS40 (2,668).

The required entry-test source bundle enters the recovered index body before
opaque-call handling. Six connected cached-index cases then reach the actual
lookup and all five matrix-bank sequences, preserving source AL, generation
publication, physical returns and FS0. The ordinary boundary overload remains
available for its earlier fixtures. Independent byte/source/execution reviews
match all new graphs exactly and found no actionable mismatch.

Index tests include signed extremes, current returned ESP/ESI/EDI, lazy unused
metadata, physical cookie/save/return aliases and partial/failing prefixes.
Primary checks its Ray fields, untouched padding, captured engine target,
physical arguments and cookie. Matrix checks vector policy, current frame/FS0,
aliases, partial writes, failure prefixes and genuine angle-child origins.
Its matched client target remains an exact native dependency; historical
client755 bytes were not freshly reverified.

RSQRTPS replaces the full destination without acquiring old destination or
virtual MXCSR. The legacy predicate02 comparisons validate complete masks,
preserve scalar upper lanes and model IE/DE with suppressed destination writes
on mapped delivery. Nine test-only instruction adapters restore the saved
host image. Unmasked delivery and returning terminal paths remain protocol
probes. Five reviewed production archives contain no fixture/trace symbols.

All 33 recovered and 225 third-party source hashes remain unchanged. No
original core/game instructions were executed; the historical 80-suite record
was not rerun. Primary/matrix parent adoption, nested history and runtime
remain unfinished. Constructor and time-controller implementation work is
excluded. See [helper scope](research-tools/NATIVE_FEEDBACK_CONNECTED_HELPERS.md).

## Connected native update helpers, 2026-11-28

The preceding focused checkpoint passed **43 native suites / 3,843,815 checks**
under strict MSVC 19.44 x86/SSE2. This reruns the preceding 37 focused suites
and adds history634/context6 (5,217), entry test738 (3,365), time83 (897),
scalar978 (3,371), CMPNEQSS37 (4,043) and direct update source joins (101).
Executed address sets match all declared new source graphs. Independent
byte/source reviews found no mismatch within these supported bodies.

The required reader policy now consumes an update source bundle that enters
real history, bounds and scalar bodies before opaque-call handling. The
cache/reader/update suite passes 47 checks through those children, resource133
and the empty-ring collector, publishing action/result2, reason5 and the
current stamp. Its whole-helper callbacks throw. The existing cache/full
Feedback selection route retains 110 checks. The direct update fixture also
checks action1 with both scalar values zero and distinct genuine x87 origins
for the two scalar children.

History and time include cold initialization, physical frame/FS0 restoration,
lazy returned values, partial stores and failed primitive prefixes. The
entry-test shuffle uses selected lanes, with unavailable unused lanes tested
outside graph coverage. Scalar tests cover current-frame redirection, signed
counter extremes, raw80 rounding, physical CALL aliases and partial FSTP.
CMPNEQSS numerical adapters remain test-only; unmasked delivery is a protocol
probe. Seven reviewed production archives contain no fixture/trace symbols.

The source/input boundary passes with all 33 recovered and 225 third-party
hashes unchanged. Original core/game instructions were not executed. The
historical 80-suite record was not rerun. History's nested entry/time/state
and matrix adoption, Scalar's named trace/gate/loss/factor children and native
runtime/gameplay remain open. The incomplete constructor and time-controller
work are excluded from this checkpoint. See
[exact joins and remaining boundaries](research-tools/NATIVE_FEEDBACK_CONNECTED_HELPERS.md).

## Native selection, update and source joins, 2026-11-28

The preceding focused checkpoint passed **37 native suites / 3,826,824 checks**
under strict MSVC x86/SSE2. Selection852 passes 4,761 checks and update761
passes 4,231, with every selected instruction reached. Independent byte/source
reviews match all 852/761 rows, 3,754/3,431 bytes and 43/29 physical CALL sites.

Selection directly enters its five recovered policy/math helpers. Update
enters real actor-resource133, filter11, suppression10, classifier37,
direction67 and cookie4. Required source bundles connect Feedback, caches
and the reader. Connected suites pass 110 checks through cache/full Feedback
to selection and 50 through cache, reader, update, resource and empty collector.
They check raw publication, physical returns and the actual incoming FS0.
The reader's vector suite now passes 6,330 checks, including real append,
insertion, copy/release operands and final descriptor cleanup.

Additional helper suites cover angles105 (3,166), normalization98 (1,122),
difference127 (2,910), direction67 (487), resource133 (829), filter11 (445),
bounds527 (1,841) and rotation106 (687). FP protocol suites include raw80
(37,080), MIN/MAX (7,269), quiet packed equality (4,057) and RSQRTSS (25,514).
Review found and fixed the RSQRTSS fixture's optional DAZ-control test to
respect the actual host MXCSR mask.

This is a focused combined pass; the historical 80-suite record was not rerun.
Original core/game instructions were not executed. Source/input checks pass
with 33 recovered hashes and 225 third-party hashes; numerical adapters stay
outside production archives. History/scalar reconstruction, bounds adoption,
native runtime and gameplay remain unfinished. See
[source graphs and primitive boundaries](research-tools/NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md).

## Native collector, larger reader and shared helpers, 2026-11-28

The preceding focused checkpoint passed **21 native suites / 3,732,211 checks**
under MSVC x86 19.44.35229, with strict SSE2 options. Added suites cover
collector724 (6,567), reader1230 (6,276), shared classifier37 (92,965), entity76
(1,055), cookie4 (125) and insertion117 (833). Existing Feedback now passes
1,355 checks, including the required-source cache/reader route. Query retains
its 4,445 checks with literal cookie-failure flag assertions. Additional suites
cover append12/destruction27 (715), predicate7 (327), suppression10 (409), and
the shared ADDPS/SUBPS numeric protocol (9,521).

All declared new or modernized graph address sets are fully reached by authored
fixtures and independently match the selected byte graphs. Modern cookie
callers retain native success flags `44h` and actual mismatch flags. Required
compact/cache/Feedback overloads enter recovered collector and larger-reader
source, while legacy explicit-boundary APIs keep their own contracts. Modern
collector/compact/reader routes enter real insertion117, and the reader uses
real predicate7. Connected fixtures verify three real growth allocations and
cleanup, an empty-ring reader/collector join and both predicate outcomes.

The original core/game was not executed. The historical 80-suite record is
not included as a newly rerun result. Source/input checks pass, and no original
binary is a component build/test input. Remaining selection/update bodies,
vector source adoption, Worker/runtime adoption and gameplay remain open. See
[component scope and evidence](research-tools/NATIVE_FEEDBACK_READERS.md).

## Native Feedback, caches, compact reader and gate, 2026-11-28

| Added suite | Checks | Reached selected instructions |
| --- | ---: | ---: |
| `research.candidate_feedback_native` | 1,329 | 83 |
| `research.candidate_feedback_cache_native` | 5,691 | 67 |
| `research.target_feedback_compact_native` | 12,309 | 149 |
| `research.candidate_feedback_gate_native` | 617 | 88 |

The four native suites pass **19,946 checks**. Together with the six preceding
focused suites, this checkpoint passes **ten suites / 3,608,947 checks**.
Source and executed trace sets
match the exact byte-selected graphs. The compact reader's earlier 151-row
linear count includes two unreachable alignment NOPs; the new entry owns the
149 reachable instructions, including its terminal call.

Feedback directly calls recovered query74, both prescreen185 entries, both
cache wrappers, gate88 and compact149. Its connected fixtures include cache
hits, a nonempty compact miss, raw publications, current query/flag fields,
kind-3/kind-2 qualification, NaN and infinity conversions, physical stack
arguments, cookie failures, missing input and partial stores. Complete native
collection and larger-reader algorithms remain exact named dependencies at
this checkpoint. Authored results at those boundaries do not close them.

Independent instruction and fixture review found no actionable mismatch in
the selected source. The source/input boundary check passes; build logs contain
no original research binary input. All checks use MSVC x86 19.44.35229 with
strict SSE2 options. The original core and game instructions were not executed.
Worker adoption, remaining runtime algorithms/bindings, native fault/unwind and
gameplay remain unfinished. See [detailed scope](research-tools/NATIVE_FEEDBACK_ENTRY.md).

## Native prescreen and secondary factor, 2026-11-28

The two new native entries own their selected cold and warm graphs: prescreen
`414793D0` has **185 instructions and 14 CALL sites**; secondary factor
`4148C720` has **99 instructions and seven CALL sites**. Both enter the existing
adjustment and recursive property source directly. Checked physical stack,
registers, conditions, FS0 and raw80 returns remain shared across those calls.

| Focused suite | Checks |
| --- | ---: |
| `research.point_prescreen_native` | 1,331 |
| `research.point_secondary_factor_native` | 990 |
| `research.point_scalar_adjustment_native` | 593,070 |
| `research.native_mulps` | 201,655 |
| `research.native_ucomiss_memory` | 2,780,723 |
| `research.native_fp_input_lifetime` | 11,232 |

All six passed, totaling **3,589,001 checks**, under MSVC x86 19.44.35229,
Windows SDK 10.0.26100.0, `/W4 /WX /permissive- /EHsc /fp:strict /arch:SSE2`.
The earlier 80-suite record below is historical; this pass did not rerun all
80 suites or claim a new combined total.

Public-entry assertions and supplementary source traces cover both final
return routes, all 185/99 selected addresses, cold and skip-header setup,
actual power-call binary64 arguments, signed scalar conversion, both unsigned
property-offset guard domains, missing unreached formals, current stored
operands, physical save/return cells, partial stores and failure poisoning.
Distinct genuine origins reach the power FSTP32, direct FLD32 and adjustment
child's FLD32. Supplemental trace copies and numeric adapters stay outside
production archives.

Static Capstone 5.0.9 inspection of the verified original core independently
establishes the two selected graphs and their instruction operands. No
original core or game instructions were executed. The standalone release-core
extractor also passes six authored parser/preservation tests; all ten
top-level Python utility tests pass. The actual pinned release extracts the
matching core without execution, outside the checkout.

Native Feedback, Worker integration, the power algorithm, runtime FP/environment
and engine/CRT bindings, native fault/unwind behavior and gameplay remain open.
The missing exponent table still blocks a complete reconstructed DLL. See
[entry and input scope](research-tools/NATIVE_PRESCREEN_AND_SECONDARY.md) and
[build commands](BUILDING.md#native-prescreen-and-secondary-factor-targets).

## Native adjustment and shared FP state

The native `41370D00` adjustment owns all **402 selected cold and warm rows**,
three offset guards and 23 CALL sites. Five calls enter the real armor,
resource and recursive property source; the remaining 18 retain their named
actor, CRT and formatter bindings. Fixtures exercise physical saves and
returns, current ESP/EBP/ESI, FS0, byte masks, cold tables, zero formatter
returns and the reached FLD32 raw80 result.

| Added suite | Checks |
| --- | ---: |
| `research.point_scalar_adjustment_native` | 593,070 |
| `research.native_mulps` | 201,655 |
| `research.native_ucomiss_memory` | 2,780,723 |
| `research.native_fp_input_lifetime` | 11,232 |

MULPS opcode 28 validates one complete four-lane operation, aggregated
exceptions and atomic writeback. Its masked fixtures cover all supported
RC/DAZ/FTZ settings and all 64 sticky-status sets. Covered NaN operand-order
oracles follow Intel SDM revision 093. The adapter checks genuine CPU features
and the supported MXCSR mask; observed agreement is limited to that profile
and the recorded x86 host.

Memory-form UCOMISS retains opcode 21 and the old register contract. One actual
memory instruction supplies exact MXCSR and six-condition effects. All three
source components cover reached owned four-byte captures, short reads, wrapping ECX+DC,
unaligned scalar access and the actual JBE/JB consumers. Six same-field or
condition-only callbacks check rejection after backend or validator reads.

The input-lifetime suite covers all 25 field keys, widths 2/4/10/16 and
**1,737 cases**. Live reads reject callback mutation before following replaced
cells. Immutable snapshots finish reading their retained phase; prepared
instructions still check both live generations before staging. Provider
exceptions, short returns, recursive reads and issued-call poison preserve
their actual effects. Interfaces, vtables, the 217-row math source and 108-byte
image API retain their contracts.

The four focused records remain based on the published 76-suite source
checkpoint. The combined strict MSVC x86 checkpoint passed **80 selected CTests / 8,075,041 checks**;
each selected executable also passed independent linking and execution.
All 76 preceding suite counts remain unchanged. The source tree contains
**1,058 files**, including **753 files inside the native source boundary**. It verifies
33 recovered-data hashes and 225 third-party hashes. Other configured tests
are outside this selected record.

Native prescreen, secondary factor, worker preparation, reference adjustment
and policy factor entries remain unfinished. Runtime FP/environment and engine/CRT/
formatter bindings, native faults/SEH/unwind and gameplay remain open.
Unmasked delivery cases are synthetic protocol tests. The excluded
`uniform_random_exp_tables.inc` still blocks a complete reconstructed DLL;
Portable 1.1.5 uses the original precompiled core. See
[adjustment source](research-tools/RAY_TRACE_TRANSFORMS.md#native-adjustment-entry),
[FP scope](research-tools/NATIVE_RUNTIME_MATH.md#packed-mulps) and
[build commands](BUILDING.md#native-adjustment-and-fp-targets).

## Native armor and FLD32, 2026-11-04

This is the preceding 76-suite checkpoint.

The armor source at `4136CC20` owns **779 cold and warm rows**, eight offset
guards and 52 CALL sites: nine default resource/property source joins and
43 named CRT, actor and formatter bindings. Its corrected focused record
passes **five suites / 1,352,707 checks**, including **1,135,961 armor checks**.

Fixtures retain partial AL, current physical frames and FS0, signed epochs,
literal MOVAPS/XORPS bytes and cold/zero routes. Complete NUL-terminated
formatter strings are checked in physical argument order. Eight lookup
predecessor routes, six cache publications and 24 shared-table clear sites
have meaningful sentinels. Same-value stores use access/order observations;
changed-value prefix assertions use distinct pre-store bytes.

Ordinary FLD32 appends opcode 27 through the existing instruction protocol.
Its focused record passes **four suites / 1,052,333 checks**, including
**1,051,554 FLD32 checks**. The masked matrix covers empty and occupied
targets, every TOP and tag class, documented PC settings, all rounding modes,
exception priority and sticky cause detection. Three MOVSS/FLD corridors
exercise component memory ordering and prefixes.

Both focused records use the published74 source basis. The preceding full
checkpoint passed **74 suites / 2,300,846 checks**.

The fresh combined strict MSVC x86 run passed all **76 selected CTests /
4,488,361 checks** and all 76 independently linked test executables. Every
preceding suite retained its individual count. The two focused records
remain separate public74-based runs.

The combined run used 163 fresh I386 translation units, 61 project
archives, 92 project headers and 522 preserved consumed inputs.
The public source tree contains 1,041 files, with 736 files inside the native
source boundary. Test adapters and renamed trace copies remain outside
production archives.

The nine earlier baseline coverage/event products, query/resource/property
coverage and property null-output proof remain unchanged. Corrected armor
coverage, formatter binding and sentinel outputs match the focused record;
the FLD32 component report also matches its focused record. All five existing
Large-image hex corpora remained actual CLI inputs with unchanged decoded
bytes. No old hardware probe was repeated.

The initial driver stopped on a Python path-type error after compilation
and all 76 CTests had passed. A pinned continuation reused those exact fresh
artifacts for independent linking, executable runs and remaining audits;
compilation and CTest were not repeated.

The eight armor guards keep their declared offset domains. FLD32's unmasked
invalid suppression, denormal push and delivered-pending envelopes are
synthetic protocol cases; no general unmasked, preexisting-pending,
reserved-PC or OS behavior is established. Runtime environment mappings,
engine/CRT/formatter bindings, full native adjustment402, prescreen185,
secondary99, Worker, ragebot, resolver and anti-aim remain unfinished.
Portable 1.1.5 still uses the original compiled core. See
[armor source](research-tools/RAY_TRACE_TRANSFORMS.md#native-armor-entry) and
[FLD32 scope](research-tools/NATIVE_RUNTIME_MATH.md#ordinary-fld32).

## Native property lookup, 2026-11-04

The native property lookup owns **31 outer rows** at `41B89800` and the entire
**61-row recursive child** at `41B89240`. The corrected suite passes
**213,174 authored checks**; supplementary trace coverage reaches exactly all
92 selected rows and remains separate from public-entry assertions.

The fixtures retain 8-byte leaf and 44-byte record strides, equality-only
end tests, leaf/direct-nested/recursive priority, optional output stores,
repeated pointer loads and current physical parent-argument reloads. They
also check actual GP saves, both issued CALL sites, caller ADD12, outer RET12,
child plain RET, condition flags, aliases and wrapped-to-zero continuation.
Short DWORD reads, 0..3-byte store prefixes, poisoned or forged calls and
deep checked-stack failures preserve their actual completed prefixes.

The initial focused record passed **213,153 property checks**. A fixture-only
correction added the nested direct-hit case with null output and all four
bytes of the optional pointer genuinely unavailable. Both the public child
and renamed trace return `0x120`, leave final flags zero, and skip the pointer
read and output store. Trace follows `41B892B3 -> 41B892B5 -> 41B892BC`,
excluding the optional `41B892B7` and `41B892BA` operations. Production, header,
CMake, trace source and test access bytes stayed unchanged by the correction.

The corrected focused record passed **three suites / 213,675 checks**,
including the unchanged ABI 127 and FP-state 374 checks, plus three directly
linked PE32 executables. It used seven fresh strict I386 translation units,
three fresh project archives, five project headers and 171 preserved consumed
inputs. Both focused records retain their historical public70 source basis.

The preceding resource checkpoint passed **73 suites / 2,087,672 checks**.
The fresh strict MSVC x86 run passed all **74 selected CTests / 2,300,846
checks** and all 74 directly linked test executables. Every earlier suite
count, the nine baseline coverage/event outputs, query coverage and resource
coverage remain unchanged. Property coverage and the null-output edge proof
match the corrected focused record.

The run used 158 fresh translation units, 60 project archives, 86 project
headers and 501 preserved consumed inputs. All five Large-image hex corpora
remained actual CLI test inputs with unchanged decoded bytes; no hardware
probe was repeated. Five native files bring the boundary to **725** and the
repository source tree to **1,030**.

Both native APIs derive EAX and output bytes from checked storage and shared
CPU/condition state. They use no opaque lookup algorithm, FP backend, typed
result callback or host property map. Actual collection population, live
engine bindings, complete armor/adjustment and the full native core remain
unfinished. The portable 1.1.5 release still uses the original compiled core.
See [source scope](research-tools/TARGET_FEEDBACK.md#native-property-lookup)
and [build commands](BUILDING.md#native-property-lookup-target).

## Native resource getter, 2026-11-04

The complete resource source at `41B6C670` owns **53 selected effective rows**,
including both cold initialization and warm returns. Its corrected focused
suite passes **3,071 authored checks** across **13 fixture families**:
**157 public-entry cases** and **160 supplementary trace entries**. The trace
union covers all 53 rows; it is separate from public behavior assertions.

The wrapper's runtime operand at `41B6C6B6` is the matched client-pattern
address plus four. Source performs the first real DWORD dereference at
`41B6C6DE`, stores the cached pointer, calls the actual footer and reloads that
cache before the second dereference at `41B6C697`. Neither dereference is
replaced by a resource-result callback.

Fixtures cover signed TLS epoch comparisons, both warm returns, header skip,
changed cache/pointee data, the overwritten saved-EAX slot returned by POP ECX,
current returned ESP, exact call identities and shared opaque phases. Every
reached short DWORD/stack word and each 0..3-byte source-store prefix is checked.
Distinct pre-store bytes make all seven partial-store sites discriminating;
the footer cases use valid redirected physical frames. Literal final-condition
oracles distinguish TEST of the cached pointer from TEST of the loaded result.

The two void CRT boundaries retain immutable CPU-entry/FP views and joint
CPU/FP/condition coordination. The resource itself reads no FP field or FS0;
unused returned registers and metadata remain deferred until actual demand.
Renamed trace entries and fixtures are excluded from production archives.

The corrected focused record passed **four suites / 5,940 checks**, including
the unchanged 127/374/2,368-check compatibility suites. It uses a historical
public70-based source copy and is not a combined 73-suite acceptance record.
The preceding image checkpoint passed **72 suites / 2,084,601 checks**.
The fresh strict MSVC x86 run passed all **73 selected CTests / 2,087,672
checks** and all 73 directly linked test executables. Every earlier suite
count, the nine baseline coverage/event outputs and query coverage remain
unchanged; resource coverage matches the corrected focused record.

The run used 155 fresh translation units, 59 project archives, 84 project
headers and 494 preserved consumed inputs. All five existing Large-image hex
corpora remained actual test inputs, with unchanged decoded bytes and no new
hardware probes. The five source/test additions bring the native boundary to
**720 files** and the repository source tree to **1,025**.

The earlier initialized 16-row projection keeps its separate scope. This
component does not implement either CRT body, full armor/adjustment or native
Feedback/prescreen integration. Live bindings, native faults/SEH/unwind and
runtime/gameplay acceptance remain open. The portable 1.1.5 release continues
to use the original compiled core. See [source scope](research-tools/TARGET_FEEDBACK.md#native-resource-getter)
and [build commands](BUILDING.md#native-resource-getter-target).

## 108-byte x87 images, 2026-11-04

The image-state suite contributes **12,452 authored checks** and the concrete
image-backend suite **1,680,510**. Together with the preceding 70-suite /
391,639-check scalar checkpoint, this totals **72 suites / 2,084,601 checks**.
Ten added component, test and corpus files extend the native source boundary
from 705 to **715 files**, and the repository source tree from 1,010 to 1,020.

The fresh strict MSVC x86 run passed all **72 CTests / 2,084,601 checks**,
and all 72 directly linked test executables also passed. Every preceding
70-suite count, all nine baseline coverage/event outputs and the query
trace stayed unchanged. The run used 152 fresh translation units, 58
project archives and 82 project headers. All five hex corpora were
captured as actual test inputs; corpus replay added no hardware probes.

The component implements complete 108-byte protected-mode 32-bit FNSAVE and
FRSTOR images: 28 environment bytes and all 80 raw register bytes. It shares
the existing FP `Fields` and FP/condition `Guard` objects. Prepared operations
bind both state identities and generations, recheck after backend and field
validation, and reject stale, moved, foreign or expired tickets. Commit
validates first, then swaps fixed fields and advances both generations without
allocation or callbacks. Integer condition knowledge and values remain
unchanged.

FNSAVE serializes genuine control/status/tag words, all eight physical raw80
registers and virtual origin fields with TOP/logical mapping. Required reserved
bits must be supplied, including mask `F8` at environment byte 19; its low
three bits belong to FOP. There is no pending-state filter or missing-data zero
fallback. The caller completes the checked 108-byte store before committing
the eight reset fields. Reset leaves physical raw register contents intact.

FRSTOR consumes an owned actual 108-byte read, restoring sixteen complete
fields without querying overwritten old state. The explicit
`ObservedAmdProtected32SourceJoin` profile admits the four source control words
`007F`, `017F`, `027F` and `037F` and every 16-bit raw status word. It normalizes
architecturally observed words and recomputes ES/B instead of rejecting their
incoming bits. Nonempty full tags are classified from raw80 contents; empty
slots retain their actual register bytes.

Fixtures include a literal complete image, all TOP/tag/raw80 corpus cases and
direct architectural-word observations. The five preserved authored hex
corpora are replayed as test inputs. Other cases cover every partial 108-byte
store prefix and short restore read, missing genuine fields/reserved bits,
aliases, sparse lanes, invalid effect shapes, allocation/reentrant failures,
opaque phases and shared-generation invalidation. The focused seven-suite
record retains its public69 basis; it is not the current combined acceptance
record. Existing scalar/UCOMISS fixtures, ordinary opcodes 0 through 26 and the
217-row math body remain unchanged.

This is an explicit observed-AMD image profile at a proven normal source join,
not original-target or universal Intel parity. Genuine runtime origin/reserved
bindings, arbitrary preexisting-pending FRSTOR, unmasked numeric and native OS
fault/SEH/unwind behavior remain outside it. The component does not implement
the complete prescreen, Feedback, remaining math graph or Worker/runtime
integration. The portable 1.1.5 release continues to use the original compiled
core. See [image contract](research-tools/NATIVE_RUNTIME_MATH.md#108-byte-x87-images)
and [build commands](BUILDING.md#108-byte-x87-image-targets).

## Five scalar SSE operations, 2026-11-04

`research.native_scalar_five` contributes **2,368 authored checks** for ADDSS,
SUBSS, SQRTSS, DIVSS and CMPSS predicate 01. The preceding native-query
checkpoint has 69 suites and 389,271 checks; the combined count is **70 suites /
391,639 checks**. The three added test files extend the source boundary from
702 to **705 files**.

The preceding scalar strict MSVC x86 run passed all **70 CTests / 391,639 checks**,
and all 70 directly linked test executables also passed. Every preceding
69-suite count and all nine baseline coverage/event outputs stayed unchanged.
The run used 149 fresh translation units, 58 project archives and 80 project
headers; the scalar hardware adapter remained outside production archives.

The ordinary opcode list appends values 22 through 26, preserving values 0
through 21, existing interfaces and vtables. Normal completion requires exactly
one four-byte MXCSR update and one low-32-bit destination update. Upper XMM
lanes, integer conditions, GP and x87 state remain unchanged. CMPSS predicate
01 produces only zero or `FFFFFFFF`. SQRTSS consumes its reached source without
demanding the previous destination low word.

The test-only hardware adapter requires masked supported MXCSR settings,
executes one scalar instruction and restores host MXCSR. Literal fixtures cover
signed zero, infinities, quiet/signaling NaNs, denormals, rounding modes and
supported DAZ/FTZ settings. Contract fixtures cover malformed requests/effects,
same-register and sparse inputs, actual opaque-call phases and retained upper
lanes. Synthetic immediate SIMD-delivery cases validate vector, status, causes
and instruction origin; they do not establish unmasked numeric or OS delivery
parity.

Two selected scalar corridors use all eleven new instruction sites from the
exact October 22 image: the prescreen distance suffix and later captured ADDSS,
and the adjustment SUBSS/DIVSS/SUBSS/CMPSS sequence. They retain the existing
MULSS operations and reached literal operands. These fixtures do not own the
complete prescreen185 or adjustment112 entries. The query wrapper, its two
virtual algorithms and runtime dependencies retain their preceding scope.

The focused scalar run passed five suites and **4,823 checks**: the new 2,368
plus the unchanged 278/374/605/1,198 suites. Its receipt remains a focused
public69-based record. The 217-row math body, existing numeric backend and
earlier fixture files remain unchanged. Large FP environment transfers,
production numeric/runtime bindings, general unmasked fault/unwind behavior,
complete Feedback and Worker integration remain unfinished. The portable
1.1.5 release continues to use the original compiled core. See
[source scope](research-tools/NATIVE_RUNTIME_MATH.md#five-scalar-sse-operations)
and [build commands](BUILDING.md#five-scalar-sse-operations).

## Native feedback query, 2026-11-04

The preceding native-query strict MSVC x86 source checkpoint passed **69/69 CTests** and
**389,271 authored checks**. `research.candidate_feedback_query_native`
contributes **4,445**; all 68 preceding suite counts and nine selected
coverage/event files remain unchanged from the 384,826-check baseline.

`candidate_feedback_query_native.cpp` owns the 74 selected query-wrapper rows at
`41B72A10`. Source retains actual ECX and the entry stack argument, full EDI/ESI
saves, live local/global/cookie words, the reached PEB read boundary, ordered
sum guard and runtime operand at `41B72A98`. Guard-mismatch successors reject
after their completed prefix. Effective-zero rotates acquire no GP or condition
inputs; reached nonzero rotates retain their defined and undefined flag scope.

Only the two actual virtual algorithms remain behind void captured-target
sidecars. The first target at `table+0x28` is captured after receiver adjustment
and before the CALL word. The second at `table+0x20` is captured after both
argument PUSHes and before its CALL word. Joint coordination supplies immutable
actual CPU-entry and FP views, then keeps returned GP/ESP/FS0 and actual checked
output memory live. No initialized output buffer, typed output record, query-byte
result or inferred callee cleanup supplies the wrapper. The same issued cookie
CALL enters the existing cookie source before physical POPs and RET4.

The 13 fixture families execute **177 public-entry cases** and **177 supplementary
trace entries**. Supplementary coverage reaches all **74 rows** separately from
public behavior checks. Cases include first/second target aliases at their real
capture phases, partial output/source writes, changed physical frames and save
cells, missing/short reads, wrong return/cookie words, failed call coordination,
alignment, 32-bit wrap and forged invocation identities. The query coverage file
is additional to the nine preserved baseline files and matches the reviewed
focused query coverage byte-for-byte.

The fresh gate completed configuration, strict x86 compilation/linking and one
actual full69 CTest invocation. Independent direct links then produced **69
passing PE32/I386 executables** with the same per-suite counts. The tested copy
contains **146 fresh I386 compilation instances** from
**142 distinct C++ paths**, **79 project
headers**, **58 fresh project archives** and
**62 archive payloads** reconciled to fresh objects.
All **472 consumed pre/post inputs** are preserved, including
**222 project inputs**. The direct links use the six actually
selected runtime/system libraries. Renamed test entries and both numeric fixture
backends are absent from production archives; the existing RuntimeMath diagnostic
trace API remains available.

The five reviewed query files are byte-exact additions to the preceding
published source, and CMake retains the complete68 prefix followed only by the
query library/test block. The earlier focused query run retains its original
66-suite baseline identity; it is not relabelled as this full69 gate. These new
results come from the isolated tested copy. The publication copy preserves its
compiled inputs; later documentation edits do not imply another compile or run.

The query adds no numerical FP instruction or UCOMISS dependency. Its two virtual
algorithms and runtime acquisition remain explicit boundaries. Complete native
Feedback83, prescreen185, remaining math and large FP environment transfers,
general unmasked numeric/fault/unwind behavior, Worker integration and runtime/
core/gameplay acceptance remain unfinished. The original core and game were not
executed. See [query source scope](research-tools/TARGET_FEEDBACK.md#native-feedback-query).

## Register UCOMISS and compare suffix fixtures, 2026-11-04

The preceding strict MSVC x86 UCOMISS source checkpoint passed **68 suites /
384,826 authored checks**. `research.native_ucomiss` contributes **1,198**; all 67
preceding suite counts and the nine selected coverage/event files remain
unchanged from the 383,628-check baseline.

The shared FP opcode list appends register-form UCOMISS as value 21, retaining
values 0 through 20 and the existing APIs and vtables. Source consumes only the
two reached low 32-bit XMM operands and actual MXCSR. A normal completion
validates one of the four exact six-flag compare patterns and one four-byte
MXCSR update, without an XMM, GP or x87 result. Represented exception delivery
retains prior condition knowledge and validates its matching instruction site.

The test-only hardware adapter executes one masked compare and restores host
MXCSR. The corpus covers signed zero, infinities, quiet/signaling NaNs,
denormals, supported DAZ/control/sticky-state cases, malformed effects, sparse
and same-register inputs, opaque return phases and retained upper lanes.
Two suffix fixtures use the actual `414AB63F` and `414AB66C` compares, their
JB branches, reached CVTTSS2SI and signed CMP/JLE consumers, with current shared
EAX and ESI-based reads. These suffixes do not implement the full Feedback
entry or its prescreen dependency.

The original compile/link phase finished before the interruption. The preserved
CTest log contains **47 complete passing suites**; a resumed CTest invocation
ran only the **remaining 21**, all passing. Their 68-suite aggregate is derived
from those two records and is not an uninterrupted CTest run. A separate direct
link/run phase produced **68 passing PE32/I386 executables**, each using the
fresh matching objects and project libraries.

The tested copy has **143 fresh I386 compilation instances** from **139 distinct
C++ paths**, **77 project headers**, **57 fresh project archives** and **61
archive payloads** reconciled to fresh objects. All **460 consumed pre/post
inputs** are preserved, including **217 project inputs**; the direct links use
the six actually selected runtime/system libraries. Both numeric fixture
backends and renamed test entries remain outside production archives. The
existing RuntimeMath diagnostic trace API remains available.

These results come from the isolated tested copy. The publication copy preserves
the compiled inputs. Source comparisons account for Git line-ending conversion.
Later documentation edits do not imply another compilation or test run. The original source and all completed compile/test
artifacts were preserved through continuation.

The existing 217-row math body and earlier scalar semantics are unchanged.
Synthetic delivery checks validate the protocol, not native unmasked OS fault,
SEH or unwind parity. General unmasked numeric behavior, complete Feedback and
Worker adoption, remaining runtime bindings and gameplay acceptance remain
unfinished. The original core and game were not executed. See
[shared FP scope](research-tools/NATIVE_RUNTIME_MATH.md#register-ucomiss).

## Native Worker condition and member getter, 2026-11-03

The preceding strict MSVC x86 Worker source checkpoint passed **67/67 CTests**
and **383,628 authored checks**. Its helper suite contributes **1,708**; all
66 preceding suite counts remain unchanged. The baseline already includes the
shared ABI's 127 checks, which are not counted a second time.

The separate native library owns all **26 rows / 111 bytes** at `414F2240` and
**two rows / seven bytes** at `41B70930`. Source retains all **13 explicit
checked reads** and **four plain-RET sites**, with no child CALL, saved-register
frame, FS0 operation, SIMD/x87 instruction or new primitive/vtable. Each entry
validates its issued call and physical ESP before its own effects, reads actual
current memory and returns through the real CPU-stack word without argument
cleanup. The two selected Worker CALLs remain five bytes each.

The condition keeps both unsigned byte-CMP/SBB selections and fresh actor/index/
table reads. Early true completion writes AL=1 while preserving incoming EAX
high bits lazily. The late SETE keeps high bits from the freshly loaded actor
token; false AL may coexist with nonzero full EAX. Its XOR exits instead define
full EAX zero. The member getter reads full DWORD `[actualECX+0x9960]`, using
wrapping address arithmetic without a null/property fallback. The actual Worker
continuations TEST AL and TEST full EAX respectively, replacing arithmetic
conditions before their next branch. General EFLAGS-return parity is not claimed.

Across **13 fixture families**, the corpus runs **153 linked-public entry
invocations** covering success and failure. Another **153 supplementary
renamed-source invocations** reach all 28 rows. The public behavior checks are
separate from row coverage. Production tracing is a no-op, and both renamed
helper entries are defined only in the test-access object. Cases cover every
direct read's missing/short prefix, full/partial deferred GP demand, exact fresh
read order, raw and wrapping getter addresses, actual CALL-word aliases, object
reads outside the stack envelope, all four RET failure prefixes and the known
caller masks. No successful whole-helper result binding supplies either body.

That Worker checkpoint used **140 fresh I386 compilation instances** from
**137 distinct C++ inputs**, **76 project headers**, **57 project archives**
and **422 actual pre/post inputs**. All **214 consumed project inputs**,
including CMake, are preserved byte-for-byte in the publication copy. All
**61 production archive payloads** match fresh objects; there are no old project
libraries. All **67 directly relinked PE32 executables** retain their expected
counts with the six actually selected runtime/system libraries. Renamed test
entries and the numeric fixture backend are absent from production archives;
the intentional RuntimeMath diagnostic trace API remains available.

The recorded build and runs occurred in the isolated matching copy. Exact
source-input equality binds that result set to publication; this does not claim
a second compilation or rerun from another folder. Documentation changes do
not alter a compiled input.

Complete native Worker adoption, remaining helper algorithms and runtime input
acquisition, general FP/condition state and traps, native fault/unwind delivery
and resolver/ragebot/anti-aim/gameplay acceptance remain unfinished. These tests
execute authored source only. The portable release still uses its original
compiled core, and the excluded exponent table still blocks the standalone
full reconstructed DLL. See [helper source and scope](research-tools/CANDIDATE_NATIVE_LEAVES.md#worker-condition-and-member-getter).


## Native Settings, runtime math and FP state, 2026-11-03

The preceding Settings checkpoint passed **66/66 CTests** and **381,920
authored checks**. All 62 preceding suite counts remain unchanged.

| Suite | Checks | Scope |
| --- | ---: | --- |
| `research.candidate_settings_native` | 1,217 | All 221 selected Settings rows |
| `research.runtime_math_native` | 278 | Real 217-row math source; 208 rows reached dynamically |
| `research.candidate_native_fp_state` | 374 | Shared FP/condition state and instruction contracts |
| `research.native_scalar_sse` | 605 | Four added scalar SSE instruction contracts |

Settings now owns its actual register saves, physical frame, virtual FS0,
per-occurrence TLS reads, two outgoing eight-byte arguments, both issued math
CALLs and current returned state. The real math source can rewrite those
argument cells. Its x87 result is narrowed by the actual raw80-to-FSTP32 step;
it never substitutes for native EAX. Settings completes through current-ESP
ADD3C, four physical POPs and plain RET. All three terminal index-error calls
retain their actual CALL/store prefix and coordinate CPU, FP and conditions
without a successful return path.

The 1,217 Settings checks run **105 linked public entries** and **105 separate
supplementary trace entries**, reaching all 221 selected rows. They cover both
math calls, current returned GP/ESP/FS0, alias order, partial failures and all
three fast argument-rewrite routes. In the coupled cases a real first reporter
changes the parent's saved frame, a real second math rewrite changes a later
Settings word read, and the final policy byte changes with it. Equal numeric
results without those memory writes do not satisfy these cases.

The FP extension adds `CVTSI2SS`, `MULSS`, `CVTSS2SD` and `CVTTSS2SI` without
changing the preceding opcode values or existing interfaces. Untouched XMM
upper lanes remain deferred; the new scalar tests accept unbound unused lanes.
A normal CVTTSS2SI result must supply a produced full DWORD. Delivered SSE
exceptions commit their specified status and leave the normal result flow.

The fresh prepared-copy gate uses **137 I386 compilation instances**, covering
**134 distinct C++ inputs**, **74 project headers**, **56 project archives**
and **413 actual pre/post inputs**, including **209 distinct project inputs**.
All **60 production archive payloads** match fresh objects, and all **66 direct
PE32 relinks/runs** retain their expected counts. Compiler, linker and all six
selected runtime/system libraries are included in the input records. Repeated
compilation covers the preparation trace access source in two targets and the
FP fixture backend in three test targets. Renamed Settings/first/selector access
copies are excluded from production archives. The explicit RuntimeMath address
trace API remains available; the ordinary math entry uses its null-trace route.

`runtime_math_fixture_fp.cpp` is test-only. It supplies authored masked,
gradual-underflow instruction probes; it is not linked into production
archives and does not provide a full runtime backend. The math suite reaches
208 of 217 source rows. Nine code8 error-dispatch rows remain unvisited.
General unmasked FP behavior, complete environment/status/trap mapping,
reporter algorithms, native OS/fault/unwind delivery and live input acquisition
remain unfinished. Complete native Worker adoption and the resolver, ragebot,
anti-aim and gameplay paths remain unfinished too. Tests execute authored
source only; the portable release still uses the original compiled core, and
the excluded exponent table still blocks a standalone full reconstructed DLL.
See [Settings](research-tools/CANDIDATE_PREPARATION.md#complete-native-settings)
and [runtime math](research-tools/NATIVE_RUNTIME_MATH.md).

## Complete native first preparation and selector, 2026-11-03

The preceding first/selector checkpoint passed **62/62 CTests** and **379,446
authored checks**. The native first-preparation suite contributes **6,452**
and the native selector **4,061**, adding **10,513** checks. All 60 preceding
suite counts remain unchanged, including the ordinary preparation/settings,
native History, EntryTest, State, Time, bank and type-entry suites.

The new source owns all **307 first-entry rows** at `4148BCF0` and **71 selector
rows** at `413F89C0`, including their **eight CALL sites**. It adds native
entry/frame/return ownership around previously recovered algorithms and calls
the real Scale, History, EntryTest, Time, constructor, State/client, suppression
and bank/growth/column source. These are overlapping reused dependencies, not
additional unique algorithm recovery.

Both entries validate the issued CALL and physical ESP before their own
effects. Each reached register PUSH acquires its full DWORD; unused incoming
registers are not prefetched. Actual current GP, physical ESP and virtual FS0
remain live through child calls. The **219 semantic CPU-stack operands** include
six derived diagnostic reads; all **18 aligned memory sites** retain their
actual source addresses. Full physical eight-byte argument/scratch pairs are
read after only the specified low-byte store. No typed argument, child-result
callback or post-prologue frame seed supplies the remaining bytes.

The first entry keeps Scale's auxiliary FSTP32 bits separate from native EAX,
then uses actual returned frame/loop registers through the real selector and
bank calls. Its cleanup loads residual saved-FS0 EAX, restores FS0, performs
four actual POPs and plain RET. The selector keeps suppression AL independent
of the later AH condition, compares the full option DWORD with one, and reads
both live jump tables. Each loaded target must be one of the eight covered
case starts. Its narrow cookie export consumes the same issued CALL and exact
existing generator helper, with no extra CALL or copied policy. Selector
completion defines EAX from current SI before three POPs and RET8.

Across **18 fixture families**, first preparation runs **52 linked public
entries** and selector **215**. Separate supplementary runs of **52** and
**215** renamed entries cover all 378 source rows. Production trace hooks are
no-ops, and renamed entries/trace objects are absent from production archives.
Behavioral fixtures cover representative flag combinations and every policy
branch/case target, full option words, independent input pairs, changed current
GP/ESP/FS0, captured targets, live table mutations, late cookie reads, immutable
primitive metadata, directional/partial writes and reached failure prefixes.
Real joined cases exercise both History results and all five EntryTest/State
client paths. Independent scalar output checks cover real bank records,
growth/copy/disposal and saved-register aliases that change later loop inputs.

The fresh matching closure uses **126 I386 translation units**, **53 project
archives**, **70 project headers** and **392 actual pre/post inputs**. All
**57 production archive payloads** match fresh objects, with no old project
libraries. All **62 directly relinked PE32 executables** retain their expected
counts. Compiler, linker and the six actually selected runtime/system libraries
are pinned with the consumed inputs. The publication bundle keeps every
compiled project input byte-identical; subsequent changes are UTF-8 docs only.

Complete native Worker adoption, remaining runtime math bindings, runtime acquisition,
unselected cold successors, full FP control/status/traps, native fault/unwind
delivery and core/gameplay acceptance remain unfinished. The tests execute
authored source, and the portable release still uses its original compiled
core. The excluded exponent table continues to block the standalone full
core/DLL build. See [first preparation and selector](research-tools/CANDIDATE_PREPARATION.md).


## Native type-object entry, 2026-11-03

The preceding type-entry checkpoint passed **60/60 CTests** and **368,933
authored checks**. The new native type suite contributes **544**, with all 59
earlier suite counts unchanged. The focused native/ABI/eligibility run also
passes **2,173 checks**: 544 native, 127 ABI and 1,502 eligibility checks.

`candidate_type_object_with_abi_baseline_ordinary` owns all **31 selected rows /
104 bytes** at `41B70940`. It preserves the four register saves, physical local
writes, actual saved FS0, per-occurrence FS2C word, checked TLS lookup and signed
epoch comparison. The returned EAX is the wrapping `(incoming ECX | 1) + offset`
after source FS0 restoration and before four POPs and plain RET. Offset zero
and a wrapped zero result remain valid; no property fallback is inserted.

Six fixture groups run **52 public entries** and **52 separate supplementary
trace entries**, reaching all 31 selected nodes. They cover signed and wrapping
values, missing saved registers at their actual PUSH, missing/short inputs,
partial stores, saved-word/RET failures, write-only destinations and coherent
aliases between source stack writes and later globals. The production library
contains the public source entry and excludes the renamed trace entry. The
existing TLS-word interface is reused without a new vtable or typed epoch
callback. Existing ordinary eligibility/relation/updater source is unchanged.

The rejected cold successor remains explicit at its reached JG. Returned
integer conditions are not exposed by this GP ABI; the selected Worker caller
immediately defines them with `CMP byte[EAX],2`. This helper has no SIMD/x87
instructions. Full native Worker, runtime acquisition, cold initialization,
native faults/unwind and core/gameplay acceptance remain unfinished. The
portable release continues to use the original compiled core. See
[type getter source and scope](research-tools/CANDIDATE_ELIGIBILITY.md#native-type-object-entry).

## Complete native History entry preparation, 2026-11-03

The preceding History checkpoint passed **59/59 CTests** and **368,389
authored checks**. Native History contributes **3,970**; all 58 preceding suite
counts remain unchanged, including ordinary History **12,365**, native
EntryTest **10,799**, native Time **1,294**, native State **972**, and the
constructor argument regressions **136**.

`prepare_candidate_history_entry_with_abi_baseline_ordinary` owns the full
**592-node selected native entry** at `413F3AC0`, all **19 CALL sites**, actual
prefix/stack saves, virtual FS0, current returned GP/ESP, four POPs and RET8.
The earlier **557-row ordinary body projection** remains a separate scope.
The native view expands successful wrapper replacements into effective NOP
nodes and restores the branch at `413F3D2F`: the `79A719` store and live CMP
remain before the wrapper's forced jump. These counts are not added together.

The nested EntryTest call copies the full physical F0/F4 pair after only F4's
low byte is cleared. F0 and the remaining F4 bytes are actual required data,
independent of the parent's argument pair. The constructor call similarly
copies all eight B8/BC bytes after the source time store and only BC's low-byte
one store. Missing or short input fails at its actual read, retaining the
completed prefix. No typed argument or logical seed overlay supplies the rest.

History calls the real accepted EntryTest, Time/query/resource, constructor,
State/client, context and generator source. The public-entry suite runs **63
invocations** across **19 fixture families**; another **63 supplementary trace
invocations** cover all 592 selected nodes. Real EntryTest-true cases complete
all five State/client chains and exit through History cleanup. The separate
null-entity EntryTest-false case continues through full History. Source tests
AL alone and then defines full EAX from the actual saved FS0 cell. The return
value is residual saved-FS0 data, not a Boolean. A deliberately missing unused
last-CRT EAX input does not become an added child-return requirement.

The fresh closure uses **118 I386 translation units**, **51 project archives**,
**66 project headers** and **385 actual pre/post inputs**. All 55 production
archive payloads match fresh objects, and both History and EntryTest trace
copies are absent from production archives. All 59 directly linked PE32
executables pass with the six actually observed CRT/system libraries. The
publication copy keeps every compiled project input byte-identical; its
additional changes are UTF-8 documentation.

These checks cover selected source/data behavior with authored actual primitive
bindings. Complete native Worker adoption, remaining runtime math bindings, runtime acquisition, cold
successors, full FP control/status/traps, native faults/unwind and gameplay
acceptance remain unfinished. The portable release still uses its original
compiled core, and the excluded exponent table blocks a standalone full
core/DLL build. See [History source and scope](research-tools/CANDIDATE_HISTORY.md).


## Complete native EntryTest controller, 2026-11-03

The selected strict MSVC x86 regression passes **58/58 CTests** and **364,419
authored checks**. The new native EntryTest suite contributes **10,799**; all
preceding 57 suite counts remain unchanged, including ordinary EntryTest
**4,546**, native State **972**, native Time **1,294** and the constructor
argument regressions **136**.

The native source owns the complete **652-node selected wrapper view** of
`413FFE80`, including all **19 CALL sites** and **five real State processor
calls**. The underlying IDA body has 614 raw rows; the larger 678-row proof
includes overlapping caller and failure-boundary evidence. These counts are
separate scopes. The source owns native saves, alignment, actual argument and
frame bytes, checksum/PEB/runtime-operand joins, virtual FS0, current returned
GP/ESP, four POPs and RET8. True completion writes AL alone and retains the
actual EAX high 24 bits; false completion executes the full EAX-zeroing path.

All **248 semantic CPU-stack operands** use actual current register tokens.
They include the two LEA-derived argument reads and six aligned diagnostic
XORPS reads. The legacy UNPCKLPD memory form keeps actual EBX, 16-byte alignment
and the declared checked m128 binding. Its interleave uses only the low 64
memory bits; this does not assert that every processor physically fetches all
16 encoded bytes or establish native segment/fault parity.

The suite invokes the actual linked public entry **128 times** across **19
fixture groups**. Another **128 supplementary renamed-source invocations**
trace all 652 rows. Production tracing is a no-op; the renamed entry and trace
objects are absent from all production archives. Coverage supplements the
public behavioral checks. Fixtures cover wrapper reads, raw argument/float
bits, actual target capture, changed returned registers and stack, live count
reloads, limited copies with existing destination bytes, full Time and client
correction paths, all bank flags, partial AL, FS0/save/RET aliases and reached
directional read/write or primitive-call failures.

The complete matching source passes from **115 fresh I386 translation units**
and **50 fresh project archives**, with no old project library. All **378
actually consumed inputs** match their pre/post hashes, including compiler,
linker and the six selected runtime/system libraries observed by direct links.
All 58 independently relinked PE32 executables retain their expected counts.
The publication bundle preserves those exact compiled inputs; its further
changes are documentation only.

This58-suite checkpoint preceded the native History entry described above.
Worker adoption, runtime acquisition, unselected cold paths, complete FP
control/status/traps and native unwind remain unfinished. These fixtures execute authored source only. The portable release
still uses its original compiled core, and the excluded exponent table blocks
a standalone full core/DLL build. See
[EntryTest source and scope](research-tools/CANDIDATE_ENTRY_TEST.md).


## Constructor argument ranges, 2026-11-03

The selected strict MSVC x86 regression passes **57/57 CTests** and **353,620
authored checks**. The new constructor argument suite contributes **136**; all
preceding 56 suite counts remain unchanged.

The constructor now checks its actual option-byte address as CPU-stack data.
When the source CMOV selects the incoming time argument, its scalar read also
uses the stack binding. A zero low option byte keeps the actual clock-object
read and never acquires the unused time argument or high option bytes.

Separate old/corrected public-entry fixtures reproduced an unchecked option
read and an independent wrapped scalar case. In the latter, BP `FFFFFFF4`
places the actor at `FFFFFFFC`, time at `0` and option at `4`; the authored
stack interval `[4,100000000)` contains actor and option but excludes time.
These addresses are integer tokens into small backing vectors, not operating
system mappings. Corrected reads fail before acquiring outside bytes, while
preserving the completed CALL, saves, frame, FS0 and output prefix.

The regression also covers raw float payloads and a complete constructor run
through all four real formatter calls and the engine call, checking fields,
RET12 and FS0. Existing interfaces, algorithms and diagnostic source paths
remain unchanged. Runtime acquisition, native fault/unwind delivery, complete
FP state and the source-built core remain unfinished.


## Complete native Time graph, 2026-11-03

The selected strict MSVC x86 regression passes **56/56 CTests** and
**353,484 authored checks**. The new Time suite contributes **1,294**; all
preceding 55 suite counts remain unchanged.

The native source owns all **317 selected rows** across the `414F2D80` getter,
`414F2A50` settings controller, `414F2760` resource predicate and `414E20F0`
tick helper. Two forwarding exports reuse the existing complete query and
resource bodies, including their cookie comparator, for **486 selected rows**
in the connected source graph. Existing State headers, primitive vtables and
generator helper algorithms are unchanged.

Tests invoke the actual linked public Time entry **57 times**, with **39
successful completions** and **18 required failures**. Separate source-access
fixtures execute the exact anonymous helpers and a renamed Time entry for
supplementary row coverage. Their trace reaches all **317 rows**; its hook,
renamed entry and test objects are absent from every production archive.
Those coverage rows are not 317 independent correctness checks.

The actual engine virtual30 call exposes captured table/target and immutable
incoming register metadata. Its FSTP32 result is separate from EAX. Tests cover
both engine paths, current GP/stack/FS0, spill/target aliases, dynamic POP/RET,
phase failures, the unread reserved DWORD, real query/resource/cookie effects
and missing or short 1/2/4-byte reads. Numeric oracles cover signed counter
remainders, wrapping arithmetic, signed CMOV boundaries, NaN and signed-zero
inputs, CVTT indefinite results and original-factor rounding boundaries.
All six fixed scalar-load sites read live checked bytes. The baseline factor
is raw `3A83126F`; a unit factor is an explicit fixture mutation.

All selected components and dependencies are built fresh together. Native
History and EntryTest integration were still pending at this 56-suite checkpoint.
Runtime acquisition, cold successors,
full FP status/traps and unwind remain unfinished. The portable release still
uses its original compiled core; the excluded exponent table continues to
block a standalone full core/DLL build. See
[native Time](research-tools/CANDIDATE_HISTORY_TIME_NATIVE.md).


## Complete native State constructor, 2026-11-03

The selected strict MSVC x86 regression passes **55/55 CTests** and
**352,190 authored checks**. The new constructor suite contributes **331**;
all preceding 54 suite counts remain unchanged, including native State **972**,
ordinary State **353**, angle ABI **343** and native generator **299**.

The separate native source owns all **780 selected rows** of `41B65AC0`,
including entry saves/alignment, checked argument and object bytes, seven
per-occurrence TLS-array reads, four actual formatter calls, the captured
engine virtual174 target, virtual FS0, current-register exits and RET12.
The engine return defines only AL; unknown EAX high bits are preserved until
source overwrites or consumes them. The constructor's own field stores leave
output bytes 1..3 untouched; overlapping frame, saved-register or output aliases
can still change them.
Runtime operand `41B664BC` and the PEB token require actual supplied bindings.

Tests cover all diagnostic routes, changed actual GP/ESP/FS0, raw floating
bits, output/argument/save/return aliases, missing and short directional
storage, source failure prefixes and partial returns. The actual History
caller consumes no returned SIMD or condition state before fresh definitions.
The complete matching source and all selected dependencies are built fresh;
the established State source, header and vtables remain unchanged.

Native History and EntryTest integration, runtime acquisition, Worker adoption,
cold initialization, full FP status/traps and native unwind remain unfinished.
The portable release still uses its original compiled core. See
[State construction and processing](research-tools/CANDIDATE_ENTRY_STATE.md).

## Native final preparation and stack probe, 2026-11-03

The preceding selected strict MSVC x86 regression passes **54/54 CTests** and
**351,859 authored checks**. The complete stack-probe suite contributes
**1,589**, and the joined final-preparation suite contributes **696**.
The native generator suite now has **299 checks**, up from 207. The other 51
previously published suite counts remain unchanged.

The native `41478530` parent owns all **494 selected rows** and its 19 CALL
sites, connected to the complete context/index/lookup/generator, Scale,
geometry, State, primitive-bank and classifier entries. Its `41DA7E70`
stack probe owns all **19 rows**, including actual page reads, ECX save/restore,
return-word relocation and the plain RET. The parent no longer needs a
whole-probe result binding. Both generator angle calls now enter the shared
native 105-row helper. All six CRT calls receive immutable incoming GP metadata
and acquire their actual stored arguments at the reached call. Four degree/
mask memory operands use actual checked reads. Source owns current registers, shared stack bytes,
virtual FS0, dynamic loop reloads and native POP/RET order.

Tests retain complete matrix/result, generator, copy-domain, failure and alias
cases. New cases check page coverage below the returned frame, partial stores,
actual entry FS0 and later primitive reuse of the consumed probe return cell.
Every component is compiled fresh together. Full native faults/unwind, runtime
acquisition, FP status/control/traps and Worker adoption remain unfinished.
The portable release still uses the original compiled core. See
[native final preparation](research-tools/CANDIDATE_FINAL_PREPARATION.md).

## Complete native matrix State graph, 2026-11-03

The selected strict MSVC x86 run passes **52/52 CTests**, totaling
**349,482 authored checks**. The new native State suite contributes **972**;
all preceding 51 suite counts are unchanged, including State **353** and
angle ABI **343**.

The dedicated native source owns the 667-row matrix processor, its 105-row
angle entry and the complete client adjustment/solver/basis/small-helper graph:
**1,530 owned selected rows**, plus the shared ten-row suppression helper.
Installed IDA Pro 9.4 corroborates these bodies and their selected call joins.
The source owns actual entry saves, aligned frames, GP/ESP and virtual FS0,
28 CALL sites, return cells, POP order and RET cleanup. No argument overlay,
whole-matrix callback or calling-convention register fallback is used.

All **48 fixed-address memory operands** consume actual checked live bytes.
Their seeds occur only in authored fixtures. Source loads preserve each
instruction's width and alignment, including aliases, missing input and write
ordering. The old State body and established angle ABI route remain separate.
The new angle route uses explicit entry-aware CRT bindings whose missing
implementations fail at the reached call.

Tests exercise the real complete processor and angle exports. A separate test
access translation unit includes the unchanged source with only its two public
exports renamed, allowing exact anonymous client helpers to be tested without
adding production API hooks. It does not replace the linked public processor.
The complete source and every component library are compiled fresh together.

Worker adoption, runtime acquisition, cold initializers,
full FP control/status/traps and native unwinding remain unfinished. The
excluded exponent table still blocks a standalone full core/DLL build. These
fixtures execute authored source; the portable release retains its original
compiled core. See [State and client correction](research-tools/CANDIDATE_ENTRY_STATE.md).

## Native preparation dependencies, 2026-11-03

The selected strict MSVC x86 run passes **51/51 CTests**, totaling
**348,510 authored checks**. The new complete-entry suites contribute:

| Suite | Checks |
| --- | ---: |
| `research.candidate_primitive_bank_native` | 5,876 |
| `research.candidate_native_leaf` | 233 |
| `research.point_scale_native` | 511 |

The shared call-state suite increases from 103 to **127 checks**. All other
preceding suite counts remain unchanged. These are authored checks, not a
percentage of reconstructed gameplay.

The bank owns all 481 selected rows, its 99-row growth body and ten-row column
helper. Its actual allocate/fill/copy/free calls use the shared checked storage,
current returned registers and physical stack, including real POPs and RETs.
The new 84-row helper module contains suppression, the fast gate, geometry and
the float classifier. The generator calls that same classifier implementation.
The shared primitive-entry context captures lazy register metadata without
requiring a generator dependency.

The complete 64-row initialized scale entry now owns the aligned frame,
virtual FS0, three TLS-array load sites, raw scalar spill and plain RET.
Its auxiliary FLD/caller-FSTP32 data remains distinct from native EAX. Installed
IDA Pro 9.4 corroborates these selected bodies and their caller/constant inputs.
Fixtures cover changed returned registers and ESP, saved-register/return-cell
aliases, write-only outputs, missing inputs and exact failure prefixes.

Worker adoption,
actual runtime acquisition, full FP control/status/traps and native unwinding
remain unfinished. The excluded exponent table still prevents a standalone
full core/DLL build. The portable release continues to use its original
compiled core; these checks execute authored component source only.

See [bank and growth](research-tools/CANDIDATE_PRIMITIVES.md),
[native helpers](research-tools/CANDIDATE_NATIVE_LEAVES.md),
[shared call data](research-tools/CANDIDATE_NATIVE_ABI.md) and
[scale](research-tools/POINT_CALCULATION.md).

## Native generator and history lookup, 2026-11-03

The clean staged-source archive passes **48/48 selected strict MSVC x86
CTests**, totaling **341,866 authored checks**. Four new suites contribute:

| Suite | Checks |
| --- | ---: |
| `research.candidate_context_generator` | 197,829 |
| `research.candidate_context_generator_native` | 207 |
| `research.candidate_context_lookup_native` | 581 |
| `research.candidate_context_lookup_generator_native` | 196 |

All preceding 44 suite counts remain unchanged. The large body count includes
an exhaustive raw classifier fixture and is not a percentage of core recovery.

The native generator owns all seven selected helper bodies and calls the real
native angle entry. The lookup calls that generator directly, with shared
actual argument, save, return and object storage. Source acquires returned GP,
ESP and virtual FS0 data at consumption. Entry validation precedes all callee
effects, partial-register writes retain unknown bits, and count32 rotates make
no eager register query.

The private publication copy passes all four complete suites plus State353,
Angle343 and ABI103 from 18 fresh translation units and ten fresh libraries.
Its 189 consumed inputs match pre/post hashes, including 35 project inputs;
six system libraries are observed in direct linker output. Shared fixture
headers retain the original test bodies and drivers. Lookup's missing dependency
case now reaches the real generator prefix before a missing pure frame input;
no rejecting generator symbol or successful whole-policy substitute is linked.

Independent source/fixture reviews and exact-artifact reruns cover both native
branch-alias counterexamples, returned ESP/GP changes, dynamic EBP epilogues,
distinct RET failures, real growth/disposal, classifier/fmod and analytic motion.
The immutable Git archive separately rebuilds all 48 selected suites.

The enclosing final-preparation and Worker connections, full FP control/status/
trap behavior, native unwind and actual runtime acquisition remain unfinished.
No original core/game code executes, and the playable release still uses its
original compiled core. See [generator](research-tools/CANDIDATE_CONTEXT_GENERATOR.md)
and [lookup](research-tools/CANDIDATE_CONTEXT_LOOKUP.md).

## Native context and index entries, 2026-11-03

The clean staged-source archive passes **44/44 selected strict MSVC x86
CTests**, totaling **143,053 authored checks**. The new
`research.candidate_context_history_native` suite contributes **220**; all
preceding suite counts remain unchanged.

The context-table and history-index helpers now own their full selected native
entry and return paths through the shared ABI state. Arguments come from actual
stack cells. Slow-path comparison and arithmetic use returned EDI and ESI;
cookie loads, POPs and RET follow actual physical ESP. The four-row cookie
comparator is closed source, with its fresh global read after the CALL store.

The focused build uses three fresh source files, five matching project headers,
no project libraries and six system libraries. All 151 consumed inputs match
their before/after snapshots. Source review and an exact-artifact rerun
pass all 220 checks, and all 73 selected original context/index/cookie rows
match the existing IDA receipts and unchanged core bytes. The immutable Git
archive independently rebuilds and tests the public source.

The larger lookup, generator and Worker connections remain unfinished. These
checks execute authored source and do not establish live gameplay acceptance.
See [native context and index](research-tools/CANDIDATE_CONTEXT_NATIVE.md).

## Partial native registers, 2026-11-03

The clean staged-source archive passes **43/43 selected strict MSVC x86
CTests**, totaling **142,833 authored checks**. The call-state suite now has
**103 checks**; the preceding component counts are unchanged.

Masked source writes retain unknown preserved bits without acquiring them.
Fixtures cover AL, AH, AX and noncontiguous masks, actual AL installation after
opaque completion, independent copied overrides, late acquisition from an
earlier call phase, missing high bits, full definition through partial writes,
and lifetime, poison and invocation ownership failures. The focused build uses
two fresh source files, two matching project headers and no project libraries.
All 143 consumed source, header, script, compiler and system-library inputs
match their before/after snapshots. Independent review and an exact-artifact
rerun pass all 103 checks.

This adds required call-state behavior for the generator and history paths.
Their complete native connections, floating-point backend and full core remain
unfinished. No original core or game code was executed.

## Shared call state and native angle entry, 2026-11-03

The clean staged-source archive passes **43/43 selected strict MSVC x86
CTests**, totaling **142,803 authored checks**. The new call-state suite
contributes **73**, the native angle-entry suite **343**, and State now has
**353**. All other preceding component counts are unchanged.

The shared state preserves source-owned CALL/PUSH/POP/RET effects and acquires
actual returned stack, general-register and virtual FS0 data at consumption.
Opaque calls invalidate the complete supplied CPU-stack envelope, including
the original return cell and arguments above it. Directional storage separates
loads from completed captured-byte writes, so output stores need no old data.
All affected project libraries are rebuilt from source after the virtual
storage interface change.

The real 105-row angle helper now has a complete ABI entry. Its 94 arithmetic
rows are shared with the existing body projection; the new route owns the
five prologue and six epilogue rows. Actual argument cells remain shared, frame
acquisition follows the known saves, and all six CRT calls receive their issued
contexts. Each later spill and the final POPs use current physical ESP. The
helper uses plain RET; its callers remove the 16 argument bytes separately.

Independent review rechecks all 105 original instruction bytes. Connected
fixtures cover shifted ESP, changed angle/output pointers, output aliases to
saved registers and RET, missing frame/argument/data inputs, and actual failure
prefixes. A nonzero rotation also matches an independent double matrix within
2e-6 and produces bit-identical output through both source routes. The call-state
fixtures separately check nested completion order, retained phase snapshots,
expired invocations and blocked unchecked storage effects.

The isolated angle build compiles ten source files and produces eight fresh
libraries. Its 38 consumed source, header, configuration and tool inputs match
their before/after snapshots, including twelve project headers. These authored
results do not establish full FP/status behavior, native backend acquisition,
generator/history/Worker adoption or game acceptance. The playable release still
uses the original compiled core. See [shared call data](research-tools/CANDIDATE_NATIVE_ABI.md).

## Scale stack effects in candidate preparation, 2026-11-03

The clean staged-source archive passes **41/41 selected strict MSVC x86
CTests**, totaling **142,376 authored checks**. Preparation now contributes
**6,786** and the Scale suite **107**. All other component counts are unchanged.

The joined Scale call now writes its real saved registers and exception-frame
data before reading actor properties. A reached property alias to saved ESI
therefore sees the native frame token. Its local MOVSS spill retains raw
signaling-NaN bits; the later FLD/caller FSTP32 produces the quieted return.
Source reads the saved head, spill, POP cells and RET cell in native order,
and preserves restored register values in subsequent preparation work.

The initialized Scale body has 64 byte-rechecked ordinary instructions and no
native CALL. Eight previously corroborated caller instructions establish the
return narrowing. New connected fixtures check the concrete saved-word alias,
raw and returned IEEE values, and missing/short bindings at the actual stores,
head read, spill, POPs and return. The fresh preparation build compiles Scale
directly and excludes the earlier Scale library; the standalone Scale build
also compiles directly from source.

The earlier 6,435-check preparation result is retained as a historical data-policy
checkpoint with this joined Scale gap identified. Neither these component tests
nor the selected archive establish complete native ABI, Worker default or game
acceptance. See [candidate-preparation scope](research-tools/CANDIDATE_PREPARATION.md).

## Early candidate preparation and settings, 2026-11-03

The clean staged-source archive passes **41/41 selected strict MSVC x86
CTests**, totaling **141,993 authored checks**. The new preparation suite
contributes **6,435** and settings contributes **3,567**. All preceding 39
component counts are unchanged.

Early preparation now calls the recovered scale, History, entry-test, state,
matrix-processing and primitive-bank implementations directly. Both metadata
cache states, literal formatter buffers, five destination descriptors and
the complete matrix selector are covered. Settings retains the native damage,
override, sample-count and flag policy, signed and wrapping arithmetic, three
index-error boundaries and initialized-epoch requirements.

The shared storage preserves known CALL return writes, child register saves,
actual POP order and later reuse of those bytes. Tests exercise restored frame
and destination registers, first-selector current ABI input, cookie and target
aliases, both CRT return writes and partial failures before result publication.
Missing current inputs fail when consumed; no stale stack seed is substituted.

IDA Pro 9.4 matches 603 selected preparation/settings/selector/caller rows.
The separate runtime proof covers 323 Capstone rows and 322 IDA units over the
same 1,074 addressed bytes, with one explicit WAIT/FNSTCW decoding normalization.
Independent review rechecks the original bytes, constants and startup-patch
intersections. Isolated component builds pin their actual consumed source,
header and library inputs before and after compilation; the staged archive
is compiled separately from its canonical Git source.

These are source components with authored connected fixtures. Their Worker
default connections and the final candidate-preparation parent remain open,
along with native engine/CRT/ABI acquisition and full gameplay acceptance.
The playable release still uses the original compiled core. See
[candidate-preparation scope](research-tools/CANDIDATE_PREPARATION.md).

## Candidate primitive banks and growth, 2026-11-02

The clean staged-source archive passes **39/39 selected strict MSVC x86
CTests**, totaling **131,991 authored checks**. New suites contribute
**6,612** for the primitive-bank builder and **3,311** for its storage growth.
The preceding 37 component counts are unchanged.

The builder implements the complete 481-row ordinary policy and real ten-row
column writer. It calls recovered growth directly. Shared raw storage retains
frame/argument aliases, sequential column writes, exact packed matrix math,
scale/radius branches, native alignment requirements and partial effects.
Growth retains the live requested argument cell, literal unsigned/SAR count
arithmetic, zero-fill/copy/disposal order and begin/end/capacity publication.

IDA Pro 9.4 matches 512 selected builder/helper/caller instructions and a
separate 125 growth/caller instructions. Caller rows overlap these checkpoints.
The growth scope includes 97 ordinary body rows and two explicit external
nonreturning error-call boundaries. The selected bodies have no direct startup
patch overlaps. Independent source, fixture and fresh compiled-input reviews
are clear; authored tests check concrete bytes and ordered failures.

These producers are available as source components. The worker's later
candidate-preparation calls still need their real parent implementations and
default wiring. Native acquisition, CRT/allocator backends, ABI/SEH/unwind,
complete FP-status/payload parity and full gameplay acceptance remain open.
The playable release still uses the original core. See
[primitive-bank scope](research-tools/CANDIDATE_PRIMITIVES.md).

## Worker history preparation, 2026-11-02

The clean staged-source archive passes **37/37 selected strict MSVC x86
CTests**, totaling **122,068 authored checks**. The worker contributes
**4,159**, dispatcher **4,484** and adapted builder fixture **23,680**.

The baseline worker now defaults to the recovered history preparation, state
construction and matrix processor using the same required operand provider.
Its actual two outgoing DWORDs share the child frame's argument cells. The
candidate remains captured across the entry write and subsequent preparation
calls, including cases where those writes change the worker's current token.

The checked caller-stack binding exposes the written arguments during the
preparation call. Later reads require current ABI bytes because subsequent
calls can overwrite that stack window. A connected feedback-reader fixture
consumes the actual later return-address/reference pair. Missing or short
bindings fail when consumed and preserve earlier writes and call prefixes.

Independent source, fixture and artifact review is clear. The fresh strict
worker/dispatcher receipt checks every project header, direct source dependency
and linked library before and after compilation. The builder fixture uses an
explicit preparation-callee contract; the worker suite exercises the real
default history route.

These checks execute authored source. Other candidate preparation helpers,
native ABI acquisition, engine/query/CRT bindings and complete gameplay
acceptance remain unfinished. The playable release still uses the original
compiled core. See [worker scope](research-tools/POINT_WORKER.md).

## Composed candidate builder, 2026-11-02

The clean staged-source archive passes **37/37 selected strict MSVC x86
CTests**, totaling **120,227 authored checks**. The new builder suite
contributes **22,157**; preceding component counts are unchanged.

The source follows the effective wrapper counterpart of the complete 651-row
raw builder. Its separate 684-node effective view accounts for startup changes.
Required runtime inputs propagate through baseline eligibility, constructor and
dispatch paths. The constructor adapter retains the supplied shared storage and
bundle; scheduled work retains its typed claim through the actual joins.

The composed fixture reaches the real default collection, population window,
worker probe and separate outer trace. A helper running during submission
performs actual authored worker work. Missing bindings and actual trace failures
retain native publication, atomic claim and allocation prefixes. Source/header/
fixture review and the fresh compiled-input hash checks are independently clear.

Named remaining worker/engine dependencies, native ABI/SEH/unwind, cold
initialization and complete gameplay acceptance remain unfinished. The tests
execute authored source; the playable release still uses the original core.
See [builder scope](research-tools/CANDIDATE_BUILDER.md).

## Composed baseline history and state processing, 2026-11-02

The clean staged-source archive passes **36/36 selected strict MSVC x86
CTests**, totaling **98,070 authored checks**. Updated suites are eligibility
**1,502**, collection **335**, history **12,365**, entry test **4,546** and
constructor **10,779**. The new state/client-math suite contributes **342**.

IDA Pro 9.4 matches the state graph's **2,372 instructions**, including 52
caller joins; 2,320 belong to the core/client bodies. The closed client wrapper,
solver, basis and small math helpers are implemented directly. Separate lane
analysis checks consumed/stored SIMD values. Independent source/header/fixture
review is clear for all changed components.

Required baseline inputs now propagate through eligibility, full collection,
history selection/updater/preparation, entry testing, state construction,
matrix processing and candidate construction. All five entry-test processing
sites call the actual processor with shared storage and exact frame joins.
Fixtures follow both client correction paths, check analytic translations,
endpoints and segment lengths, and retain native cached/fresh reads and partial
effects at actual failures. Raw-reference APIs retain their separate routes.

The wrapper's preparation comparison is CMP at `0x413F3D29`, followed by its
single JE at `0x413F3D2F`; successful wrapper setup replaces that JE with JMP.
The surviving reads and local stores remain in the baseline source.

These checks execute authored code. Live engine/query/CRT bindings, full native
ABI/SEH/unwind and FP-status/payload parity, the enclosing builder and complete
resolver/firing/anti-aim integration remain unfinished. The portable release
continues to use the original compiled core.

## Baseline worker and scheduled dispatch, 2026-11-02

The clean staged-source archive passes **35/35 selected strict MSVC x86
CTests**, totaling **92,405 authored checks**. Updated suites are worker
**3,841**, probe **2,282**, dispatcher **4,484** and history **8,584**.

A dedicated IDA Pro 9.4 proof matches the exact **2,751 unique instructions**
from the existing worker/probe proofs. The 2,610 worker rows and 162 probe/caller
rows share 21 instructions. Original startup tables affect 15 worker and eight
probe rows. Actual trace operands and effective PEB hook inputs are required;
no original image is patched or executed. Independent source/fixture review is
clear.

The baseline worker calls the real baseline nested probe, consumes the three
trace operands lazily and preserves the surviving local stores and guards.
Fixtures cover all three calls in one worker invocation, missing inputs,
padding, live stores and actual trace failures. Explicit baseline dispatcher,
claim and thunk routes carry the provider through both main and scheduled work.
Queued execution and actual helper-thread participation are verified. Native
task/descriptor layouts and scheduling policy retain their separate scope.

History selection/preparation also publish the four actual diagnostic formatter
arguments before restoring their saved entry/actor. Reached success and throw
fixtures verify the exact stores and failure prefix. Their broader raw-reference
scope remains unchanged. Full builder, resolver, firing, anti-aim and native
gameplay integration remain unfinished.

## Operative candidate entry test, 2026-11-02

The clean staged-source archive passes **35/35 selected strict MSVC x86
CTests**, totaling **89,381 authored checks**. The new entry-test suite
contributes **3,713**; the preceding selected component counts are unchanged.

IDA Pro 9.4 matches all 614 ordinary raw body instructions and 64 additional
caller/failure-boundary instructions. The separate 652-node wrapper view retains
the native reads and surviving stores while applying the original package's
source-bound continuation, interface operand and PEB hook contracts. No original
core/game execution or effective image patch is used by this validation.

Independent source/fixture review is clear after correcting four diagnostic
formatter argument stores. Success and throw fixtures verify that exact prefix.
Other fixtures cover all five matrix banks, complete state bytes, raw options,
captured dispatch targets, live aliases, exceptional time inputs and preserved
partial effects. The minimal shared history API additions export its real time
getter and require captured-target backends when consumed.

Existing raw history/preparation policies retain their separate scope. Full
state, resolver, firing and gameplay integration remain unfinished. See
[entry-test scope](research-tools/CANDIDATE_ENTRY_TEST.md).

## Source-bound baseline window and population, 2026-11-02

The clean staged-source archive passes **34/34 selected strict MSVC x86
CTests**, totaling **85,668 authored checks**. Population expands to **5,591**;
other selected counts are unchanged. Its raw reference and baseline entry
points share one calculation policy.

The source-bound startup audit identifies all eight affected raw instructions:
the effective PEB load, actual `sv_maxunlag` immediate and following folded
arithmetic removed by NOPs. Baseline code requires the actual immediate-cell
binding at `0x41400CDE`, publishes that value to scratch `C`, and retains the
PEB guard with its effective wrapper input. Independent source and fixture
review is clear.

Fixtures distinguish runtime operand identity from the captured raw literal,
verify publication before the actual call, retain call-induced scratch writes
and consume the operand once. Missing bindings preserve the native preceding
stores. Fast and failed-guard paths acquire no later operand. The baseline
population fixture invokes the real shared window/flag algorithm.

These are source-derived successful-wrapper contracts. No original core/game
execution or observed runtime setup is claimed. Other affected components and
the enclosing builder are still being reconciled; complete gameplay acceptance
remains unfinished. See [population scope](research-tools/CANDIDATE_POPULATION.md)
and [the wrapper audit](research-tools/WRAPPER_BASELINE.md).

## Wrapper baseline scope, 2026-11-02

The checkpoints below validate selected ordinary raw-core paths. The working
wrapper applies instruction and runtime-operand changes before core entry.
Static review has confirmed unconditional checksum branches, removed folding
instructions, replacement environment inputs and runtime interface/convar
bindings. The enclosing builder and affected existing components are being
reconciled with those effective instructions. See
[the source-bound differences and validation limits](research-tools/WRAPPER_BASELINE.md).

## Collection, history and the constructor default, 2026-11-02

The shared strict MSVC x86 run passes **34/34 selected CTests**, totaling
**85,649 authored checks**. Collection passes **188**, history **8,352**, and
the expanded constructor **10,719 checks**; its previous 10,694 remain intact.
Other selected counts are unchanged.

Installed IDA Pro 9.4 corroborated the complete 17-body collection graph and
constructor join, 3,056 rows. The collection module owns 14 bodies and 1,862
rows. The history checkpoint covers 12 bodies, 2,336 body rows plus 22 caller
rows. The checkpoints share three history bodies; their totals are not additive
binary-coverage figures. Independent source and final-fixture reviews are clear.

Review corrected the third updater index call to retain its original receiver
while using the fresh actor argument's table. It also moved the selector's
table capture before its aliased saved-network store. Coherent byte fixtures
exercise both joins. Other fixtures cover literal SSE grouping, raw returns,
reverse/ring searches, output order, all five matrix banks, separate incoming
seed layers, mutable CRT/actor inputs, length/header guards and partial writes.
Injected failure cases verify their actual call boundaries were reached.

The constructor default directly invokes the real collector. Connected tests
continue through its fast controller, history selector, pointer insertion,
record reserve/initialization and population. The same parent frame descriptor
is preserved; raw pointer allocations and typed candidate objects have separate
valid backing. Missing default inputs fail lazily before collector stores;
actual collector failures retain its preceding descriptor clears.

Tests execute authored source only. Actual runtime acquisition and remaining
test/state/process/query/CRT bodies, cold/opaque successors, native ABI/fault/
SEH/unwind, the enclosing builder/firing pipeline and complete resolver or
anti-aim remain unfinished. See [collection](research-tools/CANDIDATE_ENTRY_COLLECTION.md),
[history](research-tools/CANDIDATE_HISTORY.md) and
[the constructor default](research-tools/CANDIDATE_CONSTRUCTOR.md).

## Live window arguments and scratch, 2026-11-02

The shared strict MSVC x86 run passes **32/32 selected CTests**, totaling
**77,084 authored checks**. Population expands from 5,365 to **5,572 checks**;
other selected suite counts are unchanged.

The host-pointer and raw-storage entry points share the same recovered window
algorithm. Independent review checked all 120 ordinary instructions, the
binding contract and the final fixtures. This expansion reuses the existing
installed IDA Pro 9.4 proof; it adds no native instruction-coverage claim.

Fixtures cover captured output identity, lazy A/B and time/window reads,
shared pointees, converted-A scratch aliases, output writes into saved A,
saved interval and final window, retained time-register values, guard stores
and partial-failure prefixes. Existing population, constructor and connected
component tests continue to pass. No original core/game code was executed.

The raw interface supplies storage rather than a helper result. Collector and
history integration, live input acquisition and complete gameplay remain
unfinished. See [the window contract](research-tools/CANDIDATE_POPULATION.md).

## Candidate construction and record insertion, 2026-11-02

The shared strict MSVC x86 run passes **32/32 selected CTests**, totaling
**76,877 authored checks**. The new `research.candidate_constructor` suite
passes **10,694 checks**; previous selected counts are unchanged.

Installed IDA Pro 9.4 corroborated 885 ordinary body rows and 36 caller/output
joins. Independent review checked all three bodies, exact decoder buffers,
defined-byte masks, retained fields and final fixtures. Review corrected two
descriptor reads: reserve reloads the argument after local stores, while the
entry loop retains its earlier descriptor until the post-population refresh.
A coherent overlapping argument/frame fixture exercises both joins.

Coverage includes every raw mode and option byte, literal selection and flag
behavior, complete initial record bytes, real storage/population calls,
insertion order, signed metadata gates, actor and output redirection, retained
formatter/request aliases, allocation/header bounds and partial-failure state.
Tests execute authored source only; no original core/game code was executed.

The larger entry collector and context/history calls remain explicit native
dependencies. Live acquisition, cold/opaque branches, native ABI/fault/unwind,
the enclosing builder and full firing/resolver/anti-aim integration remain
unfinished. See [the constructor contract](research-tools/CANDIDATE_CONSTRUCTOR.md).

## Eligibility, relation, type getter and history update, 2026-11-02

The shared strict MSVC x86 run passes **31/31 selected CTests**, totaling
**66,183 authored checks**. The new `research.candidate_eligibility` suite
passes **1,000 checks**; other selected counts are unchanged.

Installed IDA Pro 9.4 corroborated all 871 body instructions and 14 builder
caller rows. Exact original-ZIP patch/NOP evidence identifies the mode query;
symbolic defined-byte and frame-address-taint checks prove all observed format
buffers. Independent review checked all bodies, caller joins, buffer bytes and
final fixtures without remaining findings.

Tests exercise real eligibility-to-relation/type calls, ordinary-false versus
unsupported gates, raw EAX/AL behavior, mode/resource branches, both format
fallbacks with retained buffers, snapshot/fresh reads, all cache families,
interleaved DWORD writes, write-to-cache aliases, raw signaling-NaN copies,
zero/wrapped copy counts and partial failures. Relation consumes no unproved
incoming EBX high bits; history update introduces no FP arithmetic.

Native virtual/property/cache acquisition, cold/opaque alternatives, stack
ABI/fault/SEH/unwind, enclosing candidate building/construction/collection and
live gameplay remain unfinished. No original core/game code was executed. See
[the eligibility and update contract](research-tools/CANDIDATE_ELIGIBILITY.md).

## Candidate storage and ownership, 2026-11-02

The shared strict MSVC x86 run passes **30/30 selected CTests**, totaling
**65,183 authored checks**. The new `research.candidate_storage` suite passes
**838 checks**; previous selected counts are unchanged.

Installed IDA Pro 9.4 corroborated all seven complete storage bodies, 664 rows
including terminal suffixes, within the 1,315-row builder/ownership checkpoint.
The separate source proof rechecks every matched instruction byte. Independent
review checked all seven algorithms, contracts and final fixtures.

Coverage includes nine-vector release/transfer order, null-begin stale metadata,
raw active-byte result-copy modes, self/forward/reverse overlapping moves,
golden paired chunk preloads, request aliases, saved/fresh descriptor values,
allocation/header/length bounds and failures through begin/end/capacity
publication. The authored copy backend requires live source storage, so it
cannot mask copy-after-disposal behavior.

Actual allocator/copy/deallocator bodies, native ABI/fault/unwind, enclosing
candidate construction/building/evaluation and live gameplay remain unfinished.
No original core/game code was executed. See
[the storage contracts](research-tools/CANDIDATE_STORAGE.md).

## Selector defaults and candidate dispatch, 2026-11-02

The shared strict MSVC x86 run passes **29/29 selected CTests**, totaling
**64,345 authored checks**. New selector-helper and dispatcher suites pass
**9,089** and **2,346** checks. The selector suite expands to **149** with
real-default and reducer-to-selector fixtures; other counts are unchanged.

Installed IDA Pro 9.4 corroborated all 65 helper instructions plus 16 selector
caller rows. Pure helper inputs replace the default whole-callee boundaries.
Review verified raw EAX high bits, Boolean AL consumption, unconditional record
reads, signed/wrapped arithmetic, lazy inputs and exact failure prefixes. The
connected selector tests distinguish false AL from nonzero full EAX and retain
prior real qualification marks after later input failure.

The dispatch proof covers 141 ordinary controller rows, 33 claim-helper rows,
six real-worker thunk rows and 21 builder joins. Independent source and final
fixture reviews are clear. Tests exercise the actual worker, task/handle order,
live context and cleanup reads, signed/wrapped counts, partial failures and
seven actual threads claiming 24 records without duplication. The shared
fixture exception reporting was corrected to use one mutex consistently.

No original core/game code was executed. Native pool/stack/engine acquisition,
enclosing candidate building/evaluation/firing, complete resolver/anti-aim and
native fault/unwind/FP-status parity remain unfinished. See
[selector helper scope](research-tools/TARGET_SELECTION.md) and
[dispatch contracts](research-tools/CANDIDATE_DISPATCH.md).

## Candidate population and recovered worker probe, 2026-11-02

The shared strict MSVC x86 run passes **27/27 selected CTests**, totaling
**52,898 authored checks**. New population and probe suites pass **5,365** and
**1,932** checks. The worker suite expands to **3,537**; other selected counts
are unchanged from the preceding selector checkpoint.

Installed IDA Pro 9.4 corroborated population's complete 252 rows, real fast
gate's 12, ordinary window helper's 120 and 12 caller rows. Independent review
checked all bodies and final fixtures, including a targeted saved-A/fresh-B
mutation across the actual virtual-30 call. Coverage includes geometry/read
order, all retained flag-17 bytes, history SIMD/tail extrema, shared native
cells, signed/wrapped timing, NaNs, clamp/CVTT and partial outputs.

The probe checkpoint adds 138 ordinary rows, three valid-cookie helper rows
and 21 caller/context rows. Original wrapper patch/NOP cells corroborate the
engine interface join. Independent review checked the complete source and
1,932 fixtures. All 18 retained Ray bytes, option-byte behavior, exact hull
math, unordered flags, lazy bindings, byte aliases and failure prefixes are
covered.

The worker now delegates to the recovered probe by default. Its adapter uses
live raw context cells and requires separate mutable per-call Ray scratch.
Connected fixtures execute real probe/worker/prepass calculations through the
separate outer trace and summaries, and check explicit scratch reuse, missing
seeds/bindings and trace exceptions. A separate independent adapter/fixture
review found no remaining findings.

Native trace outputs and unclosed convar/property/query/math/helper inputs
remain supplied effects. No original core/game instructions were executed.
Enclosing candidate building/task dispatch/firing, live acquisition and the
complete resolver/anti-aim remain unfinished. See
[population](research-tools/CANDIDATE_POPULATION.md) and
[the default worker probe](research-tools/POINT_WORKER_PROBE.md).

## Final target selector, 2026-11-02

`research.target_selection` passes **137 authored checks** under the same
strict MSVC x86 settings. The shared invocation passes **25/25 selected
CTests**, totaling **45,414 checks**. Earlier 24-suite counts are unchanged.

Installed IDA Pro 9.4 corroborated all 303 selected CFG rows plus the separate
index terminal call. Independent source review checked the entire selected
body and final fixtures. Tests cover both traversals, raw-byte preferences,
signed ranking/timestamp boundaries, descriptor aliases, helper mutations,
retained marks, lazy TLS/property reads, terminal/exception prefixes and the
strict float-15 tail, including a subtraction-rounding regression and unordered
fallbacks.

The native qualification and entry-gate helpers remain explicit effects.
Candidate construction/task dispatch, firing, live native acquisition and
complete resolver/anti-aim remain unfinished. No original core/game code was
executed. See [the selector contract](research-tools/TARGET_SELECTION.md).

## Per-candidate worker and live reduction, 2026-11-02

The shared MSVC 19.51.36260 x86/Ninja Release build passes **24/24 selected
CTests**, totaling **45,277 fixture assertions** in one invocation with
`/W4 /WX /fp:strict /arch:SSE2` and Windows SDK 10.0.26100.0. The new
`research.point_worker` suite passes **3,350 checks**. The expanded
`research.candidate_result` suite passes **382 checks**; the other 22 suite
counts match the preceding construction/feedback checkpoint.

Installed IDA Pro 9.4 corroborated all 2,604 supported ordinary worker rows
and its six-row caller thunk. Two independent reviews checked both halves,
the mutable frame/pointer delta and final fixtures. Review corrected native
probe-index and spill publication, raw EDX retention after SETNE DL, cached
history-candidate identity, and required post-call minimum/history/row reads.
All committed 128-bit scratch stores have defined upper lanes in this scope.

The connected worker fixtures call the real recovered factor, generators,
geometry, calculator, gates, pose, transforms, candidate-feedback stage and
reducer on the exercised paths. Worker-level scalar returns and unclosed
native helper dependencies are supplied effects. Separate scalar/pipeline
suites execute those recovered controllers. No original core/game code was
executed.

The live reducer preserves counter increment before accumulator acquisition,
lazy candidate/entry reads and preceding writes on unavailable bindings.
Alias regressions cover changed context pointers and accumulator stores into
later-consumed point/candidate bytes. Worker tests also cover safe point views,
shared trace/centroid storage and the explicit point/candidate separation
boundary at candidate consumption.

Full candidate construction/history, target selection and firing, unclosed
helper bodies, live engine acquisition, complete resolver/anti-aim, native
fault/unwind and complete FP-status parity remain unfinished. The portable
release still uses the original compiled core. See
[the worker contract](research-tools/POINT_WORKER.md) and
[the shared reducer](research-tools/CANDIDATE_RESULT.md).

## Point construction and connected feedback recovery, 2026-11-02

The strict MSVC 19.51.36260 x86/Ninja Release run passes **23/23 selected
CTests**, totaling **41,904 fixture assertions** in one invocation. The same
Windows SDK 10.0.26100.0 and `/W4 /WX /fp:strict /arch:SSE2` settings apply.
Six new suites account for 11,991 of those assertions:

| Suite | Checks |
| --- | ---: |
| `research.point_construction` | 1,487 |
| `research.client_capsule_geometry` | 4,638 |
| `research.target_feedback_collection` | 221 |
| `research.target_feedback_reader` | 1,202 |
| `research.candidate_feedback` | 4,396 |
| `research.target_feedback_pipeline` | 47 |

Construction uses the real recovered core and client geometry. The client
target is joined through all three original ZIP signature-patch cells and
their NOP spans to the unique installed-client RVA `0x876D60`. Installed IDA
corroborated the complete 762-row client body/helpers. Actual exits use plain
RET; the earlier caller-only callee-pop inference is superseded. Independent
analytic geometry grids and caller-seed/partial-output fixtures pass.

The collector, both decision readers, cache wrappers and candidate feedback
stage execute their actual recovered policies over shared token-addressed
fixtures. The candidate's qualification bit `0x400` demonstrably changes the
real chain's selection/reason. Review corrected a recent-scan NOW/SCALE reload
after accepted appends, with a mutation regression. Further mutation fixtures
distinguish cached active-pass fields from fresh descriptor/fallback reads.

Existing point components also accept live fixed-size scratch views. The
expanded calculator suite passes 2,462 checks and ray suite 95, covering
immediate shared writes, retained byte `+27`, exception prefixes and the raw
capsule output byte. Independent source and fixture reviews found no remaining
actionable mismatch in these scopes.

All execution here is authored/source-built test code. The original core/game
instructions were not run. Native acquisition/backends, the full candidate
worker/target selector/firing path, complete resolver/anti-aim, native faults/
unwind and full FP-status parity remain unfinished. This checkpoint does not
replace the playable release's original core or unblock the excluded full-Core
table. See [construction](research-tools/POINT_CONSTRUCTION.md) and
[feedback scope](research-tools/TARGET_FEEDBACK.md).

## Compact target-feedback reader, 2026-11-02

`fc_target_feedback_compact_tests` builds independently of Core under the same
strict MSVC x86 toolchain. Its selected CTest passes **4,656 authored checks**.
The complete 151-row ordinary decision and normal-release body is supported by
the existing installed IDA checkpoint. Tests cover raw override results, exact
pair size, stopped-prefix and final selection scans, field laziness, wrapped
addresses, normal/large allocation release and per-stage failures.

Independent review caught and corrected the target-slot stride before source
publication. SHL 6 followed by index-times-4 computes **68 decimal (`0x44`)**;
the earlier documentation's `0x68` literal was incorrect. Classifier and both
reader call sites confirm the same corrected stride. Literal-address and shift
fixtures verify it independently of the controller's multiplication constant.

The actual collector, cache callers, larger decision reader, pose construction,
native allocator/fault/unwind behavior and live resolver remain unfinished.
These fixtures execute authored code and do not load the original core/game.
See [the feedback reconstruction scope](research-tools/TARGET_FEEDBACK.md).

## Ordinary point calculator and helper integration, 2026-11-02

Three more independent MSVC 19.51.36260 x86 targets build with Ninja Release,
Windows SDK 10.0.26100.0 and `/W4 /WX /fp:strict /arch:SSE2`:

| Suite | Authored checks |
| --- | ---: |
| `research.point_calculator` | 2,437 |
| `research.point_calculation_gates` | 1,789 |
| `research.point_scale` | 75 |
| Total | 4,301 |

The complete selected point/ray/trace regression run also passes **15/15
CTests**, with 24,868 authored assertions in that invocation. This includes
the existing scalar/loss/gate/exit pipeline and sample-bank suites.

The calculator covers both ordinary option paths, signed metadata bounds, exact
incoming scratch overlays, real geometry, scalar/transform snapshots, 128-sample
masks, remaining-range optimization, extra poses and the final policy/counter
tail. Tests include zero/NaN and signed-overflow paths, exceptions at each
acquisition stage, retained output prefixes, pre-existing mask bits and
nonvertical SIMD basis fixtures. The connected run delegates to the real gates,
scale getter, pose counter, scalar, transform, geometry and final policy.

Independent review corrected one second-normalization SSE operand order before
the final run. The gate fixture also preserves the overlapping selector-byte
cell in the profile bank. Remaining reviews found no actionable mismatch.
Installed IDA evidence covers the selected 880-row calculator, complete 66/25
gate bodies and 64-row initialized scale body with narrowed caller returns.

These are authored executions with explicit native input/math/trace providers.
Original core/game instructions were not executed. Native acquisition, the
enclosing worker/target selector/firing commands, complete resolver/anti-aim,
native faults/unwind and full FP status remain open. The public full Core/DLL
still lacks the excluded exponent table. See
[the point calculation contracts](research-tools/POINT_CALCULATION.md).

## Point samples, pose counting and final adjustment, 2026-11-02

Three additional independent targets build with MSVC 19.51.36260 x86, Ninja
Release, `/W4 /WX /fp:strict /arch:SSE2`, and Windows SDK 10.0.26100.0. All
three selected CTests pass in one invocation:

| Suite | Authored fixture assertions |
| --- | ---: |
| `research.point_pose_count` | 138 |
| `research.point_sample_bank` | 6,446 |
| `research.point_policy_adjust` | 1,766 |
| Total | 8,350 |

The sample count includes repeated call-bound assertions across complete
256-row initializations. Its connected fixture runs the real initializer,
pair controller and 128-pair writer with authored RNG/math inputs. Pose count
and final adjustment call the actual reconstructed box/capsule geometry.
Independent reviews checked native reads, branches, arithmetic and partial
writes. Installed IDA Pro 9.4 corroborated these ordinary paths against the
pinned October 22 core; original core and game instructions were not executed.

Native RNG/math/property/cache providers remain explicit dependencies. These
checks do not close the main point calculator, resolver, targeting/firing owner,
full anti-aim, native fault/unwind behavior or live integration. The playable
release continues to use the original compiled core. See
[scope and contracts](research-tools/POINT_SAMPLES_AND_POSES.md).

The prepared copy was validated on 2026-10-23 with MSVC 19.51.36260, a Win32 Visual Studio 2026 generator and Windows SDK 10.0.26100.0. Clean build directories and raw logs were kept outside this repository.

| Check | Result |
| --- | --- |
| Default configure | Passed. The missing proprietary table is explicitly diagnosed. |
| Default complete build | **Failed** with C1083 for `uniform_random_exp_tables.inc`, as documented. No complete public DLL build is claimed. |
| Existing independent target build | Passed for bit writer, hook transactions/publication, voice helpers and all 16 model suites. |
| Independent CTests | **20/20 passed**: four research library suites and 16 semantic model suites. |
| Optional configure with LuaJIT and Detours enabled | Passed, including vendor source-pin verification. |
| Independent Detours targets and CTests | Build passed; **3/3 tests passed** against authored local functions. |
| Vendored LuaJIT runtime | Built from source. A smoke check passed for version 20100, FFI loading and four-byte pointers. This does not validate the blocked Core/Lua host integration. |
| Source boundary checks | Passed: 33 model source hashes and 225 pinned upstream source/notice hashes. Build read logs were checked for original research inputs. |
| Selected authored development probes | The admitted writer/voice probe sources built with MSVC Win32 `/W4 /WX`. The writer replayed 6,632 generated authored cases; the voice probe matched the existing fixed64 zero-payload golden fixture. These add no native parity comparisons. |
| Tool output portability | Generated research outputs require explicit external scratch directories. Missing and in-source output paths were rejected in authored controls; selected generator/probe/comparer controls passed with private scratch. |

The 23 selected CTests are independently runnable existing targets. Their success does not constitute a full build, public redistribution permission, historical hook/message compatibility or game integration. The Core, DLL, complete default suite and Lua host integration remain blocked in this copy by the excluded table. The active private development tree's full-suite results are a separate record.

No original native module, protected payload or historical observer is executed by these checks. No hosted CI run or game acceptance result is claimed.

## Local x86 reconstruction validation, 2026-11-01

The published source baseline at `c3a3cad078699622157c869014e8488e0c556477`
was built with Microsoft MSVC 19.51.36260, the Windows SDK 10.0.26100.0,
Ninja Release, and four-byte pointers. The 20 independent component/model
suites and three authored-target Detours suites passed: **23/23 CTests**.
All 411 baseline source files remained unchanged during that run.

The new `fc_voice_call` component was then built separately using the same x86
toolchain. `research.voice_call` passed **152 authored checks**, covering early
engine/channel gates, unsigned callback status handling, partial/zero payloads,
overflow versus capacity clamp, normal send flags, and cleanup ownership.
This adds a 24th independently buildable test suite; the earlier 23-suite result
is a separate baseline run, not a claim that both ran in one invocation.

The component's normal-return sequence is supported by static inspection of the
pinned October 22 raw core, installed IDA Pro 9.4 instruction checks, and the
native unwind metadata. Its engine/Lua/transport adapters remain unimplemented.
No native core was executed. The subsequent candidate Lua connection is recorded
below; the concrete native engine transport is still absent. See
[voice call evidence and scope](research-tools/VOICE_CALL_RECONSTRUCTION.md).

The source/input check continues to validate all 33 recovered-source hashes and
225 pinned upstream hashes. The full Core/DLL build is still blocked by the
withheld exponent table.

## Independent Lua voice binding, 2026-11-01

The optional Lua runtime was freshly compiled from its 209 checksum-pinned source
files using MSVC x86 and Ninja. `fc_lua_components` and
`fc_lua_voice_call_tests` built without compiling or linking Core. The standalone
test passed **622 authored checks**, including an 80-budget Lua allocation-failure
sweep, nested transport sessions, protected callback errors, MULTRET/GC retention,
manual finalization, and cleanup on backend exceptions.

The current `research.voice_call` target also passed after the transport interface
split. The generic Event/owned-writer scratch smoke passed, and the complete-host
source object compiled separately; no claim is made that the Core-dependent host
linked or its full test suites ran.

The binding now connects `events.voice_message:call(callback)` to the recovered
call sequence when a `LuaVoiceCallBackend` is explicitly supplied. It still has no
concrete game transport. Slot selection, the candidate metatable/lease, exception
translation, and absent optional native error-handler configuration are documented
as candidate conventions rather than exact historical ABI behavior. No original
core or game code was executed by these checks.

## Private-input host validation, 2026-11-01

A separate x86 Release build now links Core, the candidate Lua host and the
experimental DLL using a private exponent-table include kept outside this
repository. Its numeric words were read statically from the installed
`vstdlib.dll` whose SHA-256 is
`25af287294687ca41eb276732bb01dade88d15daccb2e8658b00775ce989538f`,
the exact module fingerprint already pinned by the RNG research. The PE section
mapping and documented 1,472-byte interval were checked before generating the
private include. The archived include's original textual hash is not claimed.

All **9 selected CTests passed**: six foundation suites and the Lua host, Event,
and owned-writer suites. After adding host-level voice configuration/lifetime
coverage, `experimental.lua_host` passed **174 authored checks**, including its
existing allocation/cleanup sweep. The new checks exercise backend installation,
active-state rebinding rejection, protected callback errors with continued send,
early-gate session cleanup, writer expiry, and host restart.

These tests execute authored components and the freshly source-built LuaJIT
candidate. They do not load the original core or game modules. This is explicitly
private-input integration validation: the public full Core/DLL build still lacks
the excluded table, and no standalone public build or game acceptance is implied.

## Native x86 transport, 2026-11-01

`fc_voice_transport_x86` and its fixture built independently of Core with MSVC
x86 `/W4 /WX`. CTest `research.voice_transport_x86` passed **107 authored ABI
checks**. The fixture verifies ECX receivers, AL-only readiness, callee RET 12
stack balance, boolean low-byte argument order, aligned/zeroed 128-byte caller
capacity, field projection with preserved constructor bytes, nested sessions,
ignored send returns, and result cleanup if the authored logger throws.

Static analysis with installed IDA Pro 9.4 separately matched 144 selected core
instructions and 214 engine instructions against Capstone. The exact engine
fingerprint, RVAs and calling-convention evidence are recorded in
[the transport scope](research-tools/NATIVE_VOICE_TRANSPORT.md). No game engine
code was executed by the fixture. Matching live bindings, a game integration
test, and the full native reconstruction remain outstanding.

## Native Lua arguments, handler and transport bridge, 2026-11-01

Installed IDA pass 12 corroborated **1,041 selected instruction rows** for the
method binding, incoming `{L,2,top}` descriptor, default `sol.🔩` handler lookup,
protected-call arguments and status 5 error path. This establishes the selected
callback slot and ignored extra arguments without emulating the complete native
usertype registration maps. A separate userdata checkpoint corroborated **2,774
rows**, narrowing the raw pointer/metatable representation while leaving original
retained-userdata validity unresolved.

The bridge now reads the per-call default handler after engine/channel gates and
before callback capture. Nonnil nonfunctions and failing handlers preserve status
5; protected callback errors still log and can send partial bytes. Handler lookup
and setup failures preserve their original Lua error object and unwind the session
before raising it. Tests cover global metatable lookup effects, gate timing,
handler snapshots, nested calls, transformed-error retention and writer validity.

The updated standalone fixture passed **1,105 authored checks**, including its
80-budget callback and new 64-budget handler-lookup allocation-failure sweeps.
The independent concrete factory fixture passed **30 C++ checks plus Lua
assertions**, connecting source-built LuaJIT/Event/writer behavior to authored
x86 engine/channel/message routines. The pure controller and ABI fixtures also
passed again: four selected independent CTests in total. No Core input was
required for these four targets.

A separate private-input build passed all four selected Lua suites (voice call,
host, Event and owned writer); host coverage remains 174 checks. These are
authored/candidate execution tests, not execution of the original protected core
or game engine. They do not establish native malformed-callback outcomes,
historical runtime-version identity, live game transport, or complete ragebot/
anti-aim behavior. The public full Core/DLL dependency gap remains unchanged.

## Shot feedback collection, 2026-11-01

`fc_shot_feedback` built independently of Core with MSVC x86 `/W4 /WX
/fp:strict`. CTest `research.shot_feedback` passed **340 authored checks** for
the selected collector's event gates, four 24-byte record layouts, eight explicit
unsupported environment paths, exact read/write order, partial-record retention,
signed-byte/NUL string hashing and callback/append failures.

The collector and selected pending-shot consumer were separately corroborated
with installed IDA Pro 9.4 against 1,606 instruction rows from the pinned core.
These fixtures use authored event/engine/storage effects; they do not execute
original modules or establish resolver, shot-result classifier, native allocator,
full x87 or gameplay compatibility. See [the collector scope](research-tools/SHOT_FEEDBACK_RECONSTRUCTION.md).

## Anti-aim veto and candidate geometry, 2026-11-01

The two new independent targets passed their MSVC x86 CTests: **283 checks** for
`research.antiaim_veto` and **390 checks** for `research.candidate_geometry`.
The veto preserves its sentinel/matching/stale paths and ordered side effects.
The geometry prefix preserves its field writes, binary32 operation boundaries,
angle behavior and zero-direction metric 89. Its fixture also checks rounding,
SSE exception masks and DAZ/FTZ control bits for the supported FP environment.

Installed IDA evidence separately covers 227 selected veto rows, 11 engine
command rows, and 1,379 candidate-stage rows. The tests use supplied effects and
execute no original modules. Native math bindings, remaining history/flag stages,
the full anti-aim owner and complete targeting/resolver integration are still
unfinished. See [veto behavior](research-tools/ANTIAIM_VETO.md) and
[geometry behavior](research-tools/CANDIDATE_GEOMETRY.md).

## Anti-aim preparation and result selection, 2026-11-02

Three additional independent libraries and fixtures built with MSVC x86
`/W4 /WX /fp:strict /arch:SSE2`:

| CTest | Authored checks | Reconstructed scope |
| --- | ---: | --- |
| `research.antiaim_prepare` | 4,079 | Ordinary preparation body, explicit nested/prediction effects |
| `research.candidate_result` | 359 | Complete normal-return point-result reducer |
| `research.shot_result_geometry` | 273 | Complete selected geometry predicate |

Preparation tests cover lazy/repeated property reads, all 256 phase bytes,
prediction angle timing, grouped velocity arithmetic and retained writes after
effect failures. Reducer tests cover profile timing/terminal boundaries,
raw flags, integer wrap, unordered comparisons, signed zero and copy ranges.
Both fixtures assert the required rounding and SSE controls. Geometry tests
also preserve control bits and include a finite case whose result crosses the
strict distance-one boundary if floating operations are reassociated.

Independent source-to-IDA review found no actionable semantic mismatches within
these scopes. Installed IDA Pro 9.4 separately corroborated 674 selected
preparation rows at 646 unique addresses, all 299 reducer instructions within
the candidate checkpoint, and all 117 geometry instructions within the
3,316-row classifier checkpoint. These are static proofs plus authored-code
execution, not differential execution against the original native core.

The source boundary check passed for 448 files, including all 33 recovered
source hashes and 225 pinned third-party source hashes. No original core/game
code was executed. Nested anti-aim preparation, prediction, point calculation,
snapshot/replay/trace dependencies, complete resolver behavior and gameplay
integration remain outstanding. The playable release continues to use the
original core; these components do not change its runtime behavior.

See [preparation](research-tools/ANTIAIM_PREPARATION.md),
[point-result selection](research-tools/CANDIDATE_RESULT.md) and
[shot geometry](research-tools/SHOT_RESULT_GEOMETRY.md).

## Replayed shot-pair selection, 2026-11-02

`fc_shot_pair_selection` built independently of Core. CTest
`research.shot_pair_selection` passed **2,857 authored checks** with MSVC x86
`/W4 /WX /fp:strict /arch:SSE2`. Checks cover all low flag bytes, all five
choices, ordered/unordered distance gates, native swept-byte behavior,
replay/trace mutations, partial output writes and failures at each effect.
Finite regression cases guard both distinct squared-length groupings.

Installed IDA Pro 9.4 separately corroborated 220 ordinary policy instructions
and 47 caller/target-feedback-store rows. Independent source review found no
actionable semantic mismatch within that scope. Tests execute authored effects
and arithmetic; snapshot application, trace ABI, native unwind and live game
behavior remain unverified. See [pair selection](research-tools/SHOT_PAIR_SELECTION.md).

The separate [point-calculation map](research-tools/POINT_CALCULATION.md) adds
1,036 static rows linking reducer inputs to their producers. That map is not a
completed point-calculator implementation or gameplay validation.

## Nested anti-aim state and feedback consumers, 2026-11-02

`fc_antiaim_nested_prepare` and its fixture built with MSVC x86
`/W4 /WX /fp:strict /arch:SSE2`. CTest `research.antiaim_nested_prepare` passed
**1,278 authored checks**. It links the existing preparation component and
executes both controllers on the same state. Coverage includes lazy eligibility,
manual/timer paths, latch/state phases, all ten cubic search stop indices,
signed/modulo boundaries, SUB/JLE overflow cases, nonfinite arithmetic and partial
publication failures.
Independent review found no actionable source mismatch within the supported scope.

Installed IDA Pro 9.4 separately corroborated 1,212 unique nested-body/helper
rows. Property/convar backends, TLS/opaque alternatives, full native unwind,
prediction internals and the complete anti-aim angle/packet owner remain
unfinished. These checks execute authored code only. See
[nested preparation](research-tools/ANTIAIM_NESTED_PREPARATION.md).

Three further static checkpoints establish the
[target-feedback consumer path](research-tools/TARGET_FEEDBACK.md): 238 rows for
the compact reader/joins, 1,302 for the larger reader/candidate joins, and 790
for same-ring collection identity. Counts overlap across checkpoints. This
proves feedback can affect future pose/context inputs; it does not provide
complete reader source, native pose construction, trace fidelity or gameplay
acceptance. No original core or game instructions were executed.

## Point scalar and loss calculation map, 2026-11-02

Installed IDA Pro 9.4 corroborated **1,296 rows** for scalar `0x4136DF20`, its
connected loss helper `0x41371D00`, and the point-caller context/result join.
Another 51 supplementary IDA-only rows cover dispatcher/name evidence.
Independent review checked accumulated-range/attenuation recurrence, the
binary32 `pow` boundary, thickness grouping, MAXSS operand behavior and writes
before rejection. This is static analysis; complete scalar/loss source, native
trace/exit/math contracts and live gameplay remain unverified. See
[the scalar checkpoint](research-tools/POINT_CALCULATION.md#scalar-attenuation-and-loss-checkpoint).

## Connected scalar, loss, target gate and exit source, 2026-11-02

Four new ordinary controllers and their shared-context pipeline built
independently of Core with MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`:

| CTest | Authored checks |
| --- | ---: |
| `research.point_scalar` | 261 |
| `research.point_scalar_loss` | 2,274 |
| `research.point_scalar_target_gate` | 5,909 |
| `research.point_scalar_exit` | 580 |
| `research.point_scalar_pipeline` | 51 |

All five passed, totaling **9,075 checks**. Independent source-to-instruction
review found no actionable mismatches in the supported bodies. Tests exercise
retained-range and rounding boundaries, all material classes, signed ring
arithmetic, cached/live input mutation, four-lane SSE refinement, failed-exit
scratch retention and partial exceptions. The pipeline calls the real four
controllers and verifies exact scalar/origin/pass/ring results.

Additional installed IDA Pro 9.4 passes corroborated 129 gate/caller rows and
565 exit/caller rows, including the complete 112- and 436-instruction ordinary
bodies. The earlier scalar/loss checkpoint covers their 701/431 ordinary rows.
These are static proofs and authored-code tests. Original core/game execution,
native trace/surface/property/convar/math bindings, opaque initialization,
complete unwind and live gameplay acceptance remain unverified. See
[the component and integration scope](research-tools/POINT_SCALAR_RECONSTRUCTION.md).

## Ray geometry, trace controllers/binding and transforms, 2026-11-02

Four additional MSVC x86 CTests passed with `/W4 /WX /fp:strict /arch:SSE2`:

| CTest | Authored checks |
| --- | ---: |
| `research.point_ray_test` | 90 |
| `research.scalar_trace` | 325 |
| `research.point_scalar_transform` | 1,415 |
| `research.scalar_trace_x86` | 1,312 |

The **3,142 checks** cover actual box/capsule math, ordered result retention,
entity/filter/geometry and scratch-definedness paths, dynamic armor/convar
calculations, x87 return conversion and physical x86 calls. Independent review
found and corrected the adapter's initially const packed Ray: the engine
temporarily writes field `+40`, so the wire local is mutable. An authored target
now mutates/restores that field. Other reviews found no remaining actionable
mismatches within the supported bodies.

The x86 fixture links both real trace controllers to the binding adapter and
authored RET 12/RET 16 engine targets. It checks receivers, argument order,
alignment, raw values, vtable rereads, nested calls, direct outputs and stack
balance. This is ABI/controller validation, not original-engine execution.

Installed IDA Pro 9.4 corroborated 998 ray/caller, 561 trace-controller,
490 transform/property and 627 installed-engine rows. Whole-core/game acceptance,
live interface/entity/filter/property/convar acquisition, opaque/TLS paths,
native unwind and complete FP status/NaN-payload parity remain unverified. See
[the detailed scope](research-tools/RAY_TRACE_TRANSFORMS.md).
