# Required record-value/slot source connection

The additive `apply_runtime_math_record_value_4203e007_ordinary` overload
connects the actual `4203E00C` CALL5 directly to ordinary
`apply_runtime_math_record_slot_4202a19c_ordinary`. The child owns its checked
RET0 to `4203E011` before the value caller performs its own POP ECX and RET0.
The connection composes the existing **5-instruction / 12-byte** parent and
**9-instruction / 23-byte** child: **14 disjoint instructions / 35 bytes**,
with no new original instruction selection.

## Required source ownership and compatibility

`RuntimeMathRecordValueSlotSourceNativeComponents` contains one nonnullable
`RuntimeMathRecordSlotNativeUnresolvedCallBindings& slot_calls`. Passing it
selects the source connection; the legacy overload accepting
`RuntimeMathRecordValueNativeUnresolvedCallBindings&` retains its original
whole-child callback contract. Its body and signature remain unchanged.

```cpp
RuntimeMathRecordValueSlotSourceNativeComponents components{slot_calls};
apply_runtime_math_record_value_4203e007_ordinary(
    entered_call, cpu, fp, conditions, components);
```

The parent physically publishes `4203E011` and issues the real child call.
The child then executes its own EDI read, saved-EBP PUSH, frame setup,
current index read, signed IMUL, ADD, argument PUSH and indirect CALL6.
No whole-child opaque coordinator, dummy binding, synthetic call or
supplied post-child packet intervenes. The only remaining opaque boundary
is the child's actual `4202A1AB` CALL6, using the captured guest target from
current cell `421B8EC4` and publishing `4202A1B1`. No guest target is invoked
as a host pointer or assigned an inferred API or cleanup convention.

Call identities and ordinals come from their actual issued boundaries.
The child follows the parent and the indirect call follows the child within
the same invocation. The observer copies the actual lexical child identity.
Ordinary checks independently cover live state, rejection of the actual
parent while its child is current, ordered effects and exact provider queries;
they do not fabricate a child boundary or claim a directly observed identity.

## Current frame, return packet and ordered effects

Let S be parent entry ESP and B its current caller EBP in the baseline.
The parent reads `[B+10h]`, PUSHes that pointee's DWORD at S-4 and publishes
its CALL5 return at S-8. The child saves B at S-12 and sets EBP=S-12, so its
current index at `[EBP+8]` is the parent payload at S-4. It publishes the
computed argument at S-16 and the indirect return at S-20. These are
fixture-derived baseline addresses; source always evaluates reached operands.

After the actual indirect call returns normally, only its current ESP=T
and four sparse current DWORDs are supplied:

| Address | Reached consumer |
| --- | --- |
| T | Child POP EBP |
| T+4 | Child RET0 to actual `4203E011` |
| T+8 | Parent POP ECX |
| T+12 | Parent RET0 to its actual caller |

All four reads belong to the actual indirect call's returned phase. No
separate whole-child return packet is imported. Final ESP is T+16; baseline
T=S-12 gives S+4, while a relocated packet has its own explicit T. The
returned ECX word deliberately differs from the historical parent payload.
Source publications, callback/lower mutations and current-phase imports are
checked in their actual order. Missing current evidence cannot fall back to
stale saved bytes, even when those bytes contain the expected return.

Both source bodies preserve known FP data until the actual indirect call.
The normal opaque completion then makes unused GP, FP and flags live unknown;
the epilogues acquire only their reached ESP and four DWORDs. Baseline final
EAX, unused GP/FP and modeled FS0 remain unavailable and unqueried.

The nested target/return-slot alias uses parent S=`421B8ED8`, making S-20
the genuine target cell `421B8EC4`. The acquired target must survive the
subsequent physical return-word write at that same address. The isolated
child's earlier entry ESP is a different baseline and is not reused here.

## Measured integration evidence and limits

The private focused fixture passes **2,822 software checks** with **17
uninstrumented positive anchors and two separate observer anchors**. Sixteen
entry residues and one relocated packet cover the ordinary positive route.
Five current-operand constructions plus 25 rejection profiles in both modes
give **29 ordinary and 26 observer constructed invocations**. Four raw files
are parsed independently: parent positive5 and child positive9 are disjoint
and reach all **14** composed rows; both constructed component sets are
subsets and add no original rows.

Checks include genuine missing/short input, current child-index replacement,
captured parent operands and target/ESP, the nested return-slot alias, all
four independently missing current return words, wrong child and parent RET,
five complete-DWORD partial-write oracles and lower-failure poison. Rejection
before the indirect call retains the actual live parent or child and its
committed prefix. A wrong child RET cannot reach the parent's epilogue; a
wrong parent RET retains the already completed child and committed POP ECX.
Only an actual indirect lower failure poisons CPU, FP and conditions, with
provider counters proving that rejected guards perform no later acquisition.

Separate observers check intermediate IMUL CF/OF and unknown PF/AF/ZF/SF,
then the all-six ADD packet. Ordinary anchors exercise uninstrumented
production. The parent observer references the child observer directly;
production retains both value overloads and both paired slot exports with
no observer or fixture symbols. Earlier fixture bytes stay unchanged; the
older slot observer's unused followup definition is renamed only in its
isolated OBJECT target.

The clean archive regression is scoped to this fixture and the unchanged
isolated value (1,048), followup slot (2,311), earlier slot (1,761) and shared
FP-state (379) suites. These standalone results retain their historical
scopes and counts.

The record caller's value and slot bindings remain unresolved in its existing
routes. This connection does not adopt them or implement the indirect lower
algorithm. Native fault continuation, live bindings, complete reporters and
the standalone DLL remain unfinished. No original module, native numerical
fixture, atomic primitive or tail implementation executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_record_value_slot_source_join_tests fc_runtime_math_record_value_native_tests fc_runtime_math_record_slot_followup_tests fc_runtime_math_record_slot_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_record_value_slot_source_join|runtime_math_record_value_native|runtime_math_record_slot_followup|runtime_math_record_slot_native|candidate_native_fp_state)$' --output-on-failure
```
