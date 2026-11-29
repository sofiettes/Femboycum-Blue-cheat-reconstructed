# Required context source for error-slot helpers

This page covers the retained one-reference getter-source bundle. The newer
[end-to-end field-source route](NATIVE_MATH_CONTEXT_SOURCE_ADOPTION.md) has a
distinct bundle and preserves this API and behavior.

`RuntimeMathErrorSlotSourceNativeComponents` holds one required reference to the context getter's lower-call bindings. New overloads of both error-slot ordinary entries accept this bundle. The earlier overloads accepting `RuntimeMathErrorSlotNativeUnresolvedCallBindings` retain their legacy route.

```cpp
RuntimeMathErrorSlotSourceNativeComponents components{lower_calls};
resolve_runtime_math_error_slot_42026fb4_ordinary(
    issued_call, cpu, fp, conditions, components);
```

At the actual CALL `42026FB4`, the required route enters ordinary `4203DC15` using that already-issued call boundary. Dispatch happens before any higher-level opaque joint is created. The child executes its real source body and owns its RET; the error-slot resolver resumes at `42026FB9`. Both setter sites forward the same components object. Source failures propagate with their reached prefix and never fall back to a captured whole-getter result.

The getter's prologue requires genuine current EBX and EDI when reached. Missing words remain unsupported inputs; no default values are supplied. A setter type that does not call the getter retains its lazy input behavior. Returned EAX comes from the getter's current final EBX descriptor, followed by the resolver's source TEST and reached fallback or wrapping ADD. Lower GP/FP/stack captures remain explicit; opaque conditions stay unknown until source instructions define them.

The static caller selection combines 25 upper rows with 67 getter rows: **92 instructions / 245 bytes**. That is a static conditional union, not a claim that every invocation executes every row. The eleven lower call sites and their algorithms remain unresolved. The mapped lower wrappers also have indirect tail-transfer frontiers and potential back-edges; this connection introduces no recursive routing through them.

## Focused validation

The dedicated suite passes **2,289 software checks** with 23 uninstrumented normal invocations and seven observer invocations. Its two separately inspected coverage exports contain exactly **25 upper rows** and **21 getter rows**, each complete and unique for the chosen paths. These 46 reached rows overlap the existing standalone selections and add no reconstructed instructions.

One setter route covers all 16 entry-stack residues. Both setter stores are checked after each possible incomplete DWORD prefix (0..3 bytes). Other checks retain genuine missing inputs, current final EBX, relocated frames and storage aliases, lower-call failures, captured SP across target-read mutation, and a short indirect target rejected before its lower CALL or joint. Source TEST/ADD flags are checked after lower opaque invalidation.

The new integration suite uses one bounded lower path and keeps upper and lower observer sets separate. The standalone getter suite owns the complete 67-row branch matrix. The unchanged legacy error-slot suite remains a regression gate. Its macro observer needs the additive Components-overload CPP forward declaration; the declaration-only correction preserves modeled cases and old test bytes.

The final clean archive runs the new integration suite, unchanged legacy error-slot suite and shared FP-state software tests. No original module or native numerical fixture executes. Complete reporters, lower callee algorithms, native fault continuation, live bindings and standalone DLL remain unfinished.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_error_slot_context_join_tests fc_runtime_math_error_slot_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_error_slot_context_join|runtime_math_error_slot_native|candidate_native_fp_state)$' --output-on-failure
```
