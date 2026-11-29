# Math context-getter caller

This page describes the retained unresolved-call overload. The additive
[required field-source route](NATIVE_MATH_CONTEXT_SOURCE_ADOPTION.md) enters
ordinary `4203DE01` at the same issued CALL and preserves this earlier route.

`resolve_runtime_math_context_4203dc15_ordinary` reconstructs the local **67-instruction / 177-byte** caller. Its eleven lower calls remain explicit supplied bindings. The own body reads no incoming formal, retains its physical saved-register and outgoing stack cells, and owns plain RET at `4203DCC5`.

| Lower call kind | Sites | Bound identity |
| --- | ---: | --- |
| Direct | 9 | Five positive evidence-callee IDs, with Unsupported=0 |
| Indirect | 2 | Current DWORD values at `421B8DE8` and `421B8F50` |

Direct IDs identify source evidence rather than runtime pointer values. Indirect values are captured from current checked storage and passed as data to the supplied bindings before the CALL return-slot write. Each reached call uses one joint coordinator for GP, FP and stack phase captures. Normal-return edges are conditional on those captures; no universal callee cleanup or SDK/TLS identity is inferred.

All **20 PUSH** rows and **11 CALL** rows retain their row-entry SP plus value, base or target descriptors before resolving providers, then use the published captured-stack operations. Actual source POPs and ADD-ESP rows remain observable. The source performs five separate reads of `424AE0D0`; a later read can see changed data. The immediate `4252870C` is pushed as a value in this body.

The `FFFFFFFF` filter retains its literal comparison and local NEG/SBB/AND behavior. SBB-self needs only the preceding local CF, and XOR-self leaves its old destination unread. Each branch consumes ZF from a local CMP or TEST. Opaque completion invalidates all six conditions, so no returned-EFLAGS transport is required or fabricated.

After the final indirect call and POP EDI, EAX receives the **current EBX descriptor** before POP EBX. It can remain deferred until a consumer reads EAX. An earlier pointer or an assumed nonvolatile value does not replace that source operation.

## Focused validation

The suite passes **1,579 software checks**. A separate observer copy reaches all 67 selected rows; the uninstrumented ordinary entry is tested against explicit literal per-call packets. The 60-row constructed set overlaps and adds zero rows. Both exported coverage files are opened, checked and separately parsed.

Six normal-return scenarios cover the filter and reached callee-result branches, fresh globals and final current-EBX behavior. Other cases check current targets and frames, GP/FP phase samples, absent unused caller-formal bytes, lazy missing results, representative checked-width/write-prefix failures, aliases and operand snapshots. Callee effects are authored input scenarios, not observations or implementations of those algorithms.

The clean archive also runs the shared FP-state software suite. No original module or native numerical fixture executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_getter_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_getter_native|candidate_native_fp_state)$' --output-on-failure
```

The ordinary error-slot caller now has a separate [required-source connection](NATIVE_MATH_ERROR_SLOT_CONTEXT_JOIN.md). The `4203DE01` [field-writing body](NATIVE_MATH_CONTEXT_FIELDS.md) is now available through the required-source overload; this page's earlier overload retains its unresolved binding. Complete reporters, lower callee algorithms, native fault continuation, live bindings and standalone DLL remain unfinished.
