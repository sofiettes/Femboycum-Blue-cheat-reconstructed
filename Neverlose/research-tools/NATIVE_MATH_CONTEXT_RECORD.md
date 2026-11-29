# Math context record caller

`apply_runtime_math_context_record_4203dfb9_ordinary` reconstructs the bounded
**27-instruction / 78-byte** source body at `4203DFB9`. It retains five PUSHes,
four five-byte direct CALLs, seven explicit POPs, LEAVE and RET12. Its retained
legacy overload uses four distinct unresolved evidence bindings:

| CALL instruction | Unresolved callee | Physical return word |
| --- | --- | --- |
| `4203DFC0` | `41E02A10` | `4203DFC5` |
| `4203DFCA` | `4202A185` | `4203DFCF` |
| `4203DFE2` | `4203DDB6` | `4203DFE7` |
| `4203DFF0` | `4203E007` | `4203DFF5` |

The additive overload accepting
`RuntimeMathContextRecordFrameSourceNativeComponents` instead requires the
ordinary frame source at the first CALL and keeps only the three later
unresolved calls. The [required source connection](NATIVE_MATH_RECORD_FRAME_SOURCE_JOIN.md)
has separate integration evidence; the legacy interface and route remain
available.

The entry PUSHes literal `8` then `422381E0h` before the first CALL. It
establishes no own EBP frame before that call. Later accesses consume the
actual returned EBP, ESP and stack data, without substituting entry EBP or
inferring a conventional prologue, saved-cell layout or lower cleanup ABI.
On the legacy overload, the first helper's normal-return packet remains
explicit supplied evidence. Those standalone tests do not prove frame-helper
equivalence. The required-source overload instead executes the actual child
and continues from its real current EBP, ESP, memory and modeled FS0.

## Current operands and return state

The two reached formal-value loads use current `[EBP+8]` and `[EBP+0Ch]`.
Their pointee chains supply one word to the second CALL and two words to the
third CALL. The source reloads current ECX after the first memory PUSH of the
two-word record. Every memory PUSH captures its ESP and address-base
descriptors before acquiring either value, preserving real aliases and
callback changes. Physical packets and actual CALL return words remain
checked independently of any proposed C++ signature.

`AND DWORD [EBP-4],0` requires the full old DWORD, latches its effective
address across input callbacks, completes the checked write and only then
updates logical flags. The later `FFFFFFFEh` store is write-only and acquires
no old destination bytes. Opaque normal returns invalidate all six modeled
conditions; the later MOV, POP, LEAVE and RET instructions preserve that
unknownness.

At the exit, source reads current `[EBP-10h]` into ECX and defines the modeled
FS0 chain head without querying its old value or writing host FS. The four
following POPs read the last returned current stack into ECX, EDI, ESI and
EBX. That returned ESP is required, unlike the unused last returned ESP in
the [field writer](NATIVE_MATH_CONTEXT_FIELDS.md). LEAVE then uses current
EBP and its actual saved cell, followed by the actual checked current return
word and encoded RET12 cleanup. The third incoming formal value need not be
available merely because RET12 skips its bytes. Final EAX and unused FP
fields remain lazy and are genuinely unavailable in the baseline.

## Focused validation

The retained standalone legacy suite passes **847 software checks**, including
**17 uninstrumented positive anchors and two observer anchors**. The baseline
runs at all 16 entry-stack residues; an independent redirected-frame anchor
uses four different returned frame/stack packets. Both raw coverage exports
are inspected separately: positive and constructed sets each contain the
same complete, unique **27 selected rows**. The constructed set is an
overlapping subset and adds no rows.

Bounded cases check current frame and local aliases, fresh ECX across a
memory PUSH, captured operands, the latched AND address, the write-only FE
store, genuine missing inputs, complete retained write prefixes, known FS0
restoration, missing final ESP, LEAVE failure and a wrong actual return word.
Lower callback exceptions retain backing prefixes and poison coordinated
CPU/FP/condition states. Failed reads from those poisoned states acquire no
GP or FP provider inputs. A zero-mask condition read distinguishes live
unknown flags from poison before individual flag-bit checks.

The clean LF archive passes **1,226 checks across two suites**: this
847-check suite and the unchanged 379-check shared FP-state software suite.
No original module or native numerical fixture executes. In this legacy
suite, all four lower normal-return effects remain explicit software packets.

The field writer still reaches its existing unresolved binding at
`4203DE93`; adoption of this source caller is separate work. Adoption of the
three remaining lower sources, their algorithms, complete reporters, native
fault continuation, live bindings and standalone DLL remain unfinished.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_record_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_record_native|candidate_native_fp_state)$' --output-on-failure
```

## Required frame-helper source route

The first callee's [21-instruction / 69-byte source](NATIVE_MATH_EXCEPTION_FRAME.md)
retains its standalone 2,297-check result and separate **2,676-check** frame/FP
clean-archive result. The new required overload enters that ordinary source
after the real `4203DFC0` CALL5. Its checked RET0 returns to the caller before
any whole-first-child opaque joint or supplied post-frame packet.

With caller entry S, the unredirected first packet has H=S-0Ch and N=8;
the actual child leaves EBP=S-4 and ESP=S-2Ch. Its copied return at S-30h is
consumed before the parent's next PUSH legitimately reuses that cell; the
next CALL writes its own return at S-34h. These are derived fixture results,
not formulas used to replace current source operands.

The [separate integration fixture](NATIVE_MATH_RECORD_FRAME_SOURCE_JOIN.md)
passes **5,087 software checks** with parent27/child21 positive rows and
constructed parent22/child21 subsets, adding no selected rows. The four-suite clean LF archive passes **8,610 checks**. The old four-packet overload remains
unchanged, and the three later lower calls remain unresolved on the required
route. No first-frame returned packet or absolute phase ordinal is invented.

## Standalone record-slot source

The second callee now has a separate [9-instruction / 23-byte source
reconstruction](NATIVE_MATH_RECORD_SLOT.md), with 1,761 software checks.
The record caller still uses its explicit unresolved binding at `4203DFCA`;
this standalone source has not been substituted into that route. Its actual
indirect target, CALL6 packet and returned stack remain explicit inputs,
with no inferred lower algorithm or cleanup ABI. The slot and shared FP-state
clean-archive suites pass **2,140 checks**. These results are separate from
the caller's earlier four-call supplied-return evidence.

## Standalone context-link source

The third callee now has a separate [30-instruction / 75-byte reconstruction](NATIVE_MATH_CONTEXT_LINK.md)
and a 3,525-check software fixture. Its eight finite profiles cover 30 own rows
and 34 own edges; the three lower algorithms remain unresolved. The record
caller still uses its existing explicit unresolved binding at `4203DFE2`.
Source adoption must consume actual current returned ESI/EBP/ESP and ordered
field/stack effects. The context-link and shared FP-state clean-archive suites
pass **3,904 checks**; these results are separate from the record caller's
earlier supplied-return evidence.

## Standalone record-value source

The fourth callee now has a separate [5-instruction / 12-byte source
reconstruction](NATIVE_MATH_RECORD_VALUE.md), with 1,048 software checks.
Both record routes retain their existing explicit unresolved last binding at
`4203DFF0`; the required frame route owns only its first callee. This new
source consumes current caller EBP and the actual third-formal pointee, then
the lower call's sparse actual returned stack for POP ECX/RET0. Its lower
algorithm remains unresolved. The value and shared FP-state clean-archive
suites pass **1,427 checks**, separate from the frame-connection checkpoint.
