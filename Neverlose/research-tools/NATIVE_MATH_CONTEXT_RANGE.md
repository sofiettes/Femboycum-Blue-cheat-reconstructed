# Math context-range caller

`apply_runtime_math_context_range_4204d775_ordinary` reconstructs the selected
**19 instructions / 37 bytes** at `4204D775`. The sole direct CALL5 at
`4204D789` identifies evidence target `4203D838` and real return `4204D78E`.
That lower algorithm remains an explicit unresolved binding; no host API,
SDK identity or cleanup convention is inferred.

The genuine MOV EDI,EDI read precedes saved EBP, ESI and EDI PUSHes. Current
frame words supply begin and count. LEA computes the wrapping endpoint
`ESI + EAX*4` without changing flags. Each reached iteration captures current
ESP and pointee address before acquisition, physically PUSHes that pointee,
issues its actual CALL5, and consumes the current returned POP ECX word.

ADD consumes actual returned ESI and defines all six arithmetic flags. CMP
then acquires current ESI and EDI independently, and JNE consumes only ZF.
The source does not replace this loop with an initial-count loop or assume
the lower call preserves its iterator or endpoint. A nonzero count
`40000000h` can produce zero iterations because the LEA endpoint wraps to
the initial begin value.

On the final normal lower return, supplied ESP=T leads to current words at
T (POP ECX), T+4 (POP EDI), T+8 (POP ESI), T+12 (POP EBP) and T+16 (RET0).
The last word must reach the actual incoming call's return; final ESP is
T+20. A packet at entry S-16 gives S+4 as a consequence of that chosen
packet. Relocated packets remain explicit supported evidence. Missing
current words cannot fall back to stale saved bytes.

## Focused validation

The software fixture passes **5,280 checks** with **12 ordinary and
12 observer positive anchors**, plus **30 ordinary and 31 observer
constructed invocations**. The finite positive catalog includes zero, one
and two calls, wrapping LEA, redirected iterator/endpoint/stack, signed and
unsigned arithmetic boundaries, nibble carry and the final flat DWORD.
These profiles prove their own stopping behavior; no general termination
or native runtime path claim follows.

Separate observer checkpoints validate LEA flag preservation, intermediate
ADD flags and all-six CMP flags. Ordinary callbacks and final states remain
separate evidence. A real earlier setup phase supplies deferred operand
holders for the LEA capture case; no synthetic phase or driver row enters
the selected coverage.

Twenty-seven rejection profiles in both modes cover genuine missing and
short inputs, all current returned registers and consumed stack words,
wrong RET, five complete-DWORD partial-store oracles and lower-failure
poison. Three callback/alias profiles run in both modes; a fourth operand
capture case is observer-only. Historical source writes, explicit lower
effects and current-phase imports have separate event roles.

Four raw exports are parsed independently. The positive sets contain all
**19 unique rows and 19 internal edges**; each constructed set is a subset
with zero additions. Edges reset between invocations. A throwing CALL has
no normal-return edge, and the external driver return is not selected.

The clean LF archive passes **6,707 checks across three suites**: this
5,280-check range fixture, the unchanged 1,048-check value caller suite
and the 379-check shared FP-state suite. Production contains one ordinary
range export and no observer or fixture symbols. Existing fixture bytes
remain unchanged.

The lower algorithm, higher source adoption, native fault continuation,
live bindings and standalone DLL remain unfinished. No original module,
native numerical fixture, atomic primitive or tail implementation runs.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_range_native_tests fc_runtime_math_record_value_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_range_native|runtime_math_record_value_native|candidate_native_fp_state)$' --output-on-failure
```
