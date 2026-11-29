# Math record-value caller

`apply_runtime_math_record_value_4203e007_ordinary` reconstructs the selected
**5-instruction / 12-byte** body at `4203E007`. It has no own frame setup:
current caller EBP supplies the reached DWORD at offset10h. The pointed-to
DWORD is physically pushed, followed by the actual CALL5, current POP ECX
and checked RET0. The legacy overload uses an explicit unresolved `4202A19C`
binding. The additive [required source connection](NATIVE_MATH_RECORD_VALUE_SLOT_SOURCE_JOIN.md)
enters the reconstructed child directly and retains only its indirect call.

Both ESP and pointee-address descriptors are copied before either PUSH
operand is acquired. Source therefore retains captured operands across the
supported callbacks and reads the pointee before any overlapping stack write.
Its CALL publishes actual return `4203E011`; no host target is invoked or
cleanup ABI inferred. No selected own instruction changes modeled flags.

The normal lower return supplies actual current ESP and the two stack words
consumed by POP ECX/RET0. Those words need not equal historical backing data:
the baseline intentionally imports `C01DF00D` over earlier pushed `DEADC0DE`.
The oracle checks the original write event separately from the later current
backing overlay. Final ECX is known from the source POP; unused returned EAX,
EBP, FP and old FS0 stay unavailable and unqueried.

## Focused validation

The frozen software fixture passes **1,048 checks**, using **17 ordinary
positive anchors and two observer anchors**. Sixteen finite constructed cases
cover current caller-frame/pointee/stack callbacks, actual pointee/return-slot
aliasing, genuine missing or short inputs, complete retained prefix DWORDs,
wrong actual RET and coordinated lower-failure poison without provider reads.
The baseline caller EBP is deliberately distinct from a conventional entry
stack frame, and no default prologue or saved-EBP restoration is invented.
Both raw exports contain the same complete, unique **five selected rows**;
constructed cases overlap and add no rows.

The clean LF archive passes **1,427 checks across two suites**: this
1,048-check fixture and the unchanged 379-check shared FP-state suite.

The record caller still uses its explicit unresolved fourth-callee binding
at `4203DFF0`; source adoption and the lower algorithm remain unfinished.
Native fault continuation, live bindings and the standalone DLL are also open.
No original module or native numerical fixture executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_record_value_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_record_value_native|candidate_native_fp_state)$' --output-on-failure
```
