# Context field source adoption

The required-source route now connects the error-code setter and resolver to the ordinary context getter and its `4203DE01` field-writing child. `RuntimeMathContextGetterSourceNativeComponents` holds two required references: the getter's remaining lower-call bindings and the field writer's lower-call bindings. A distinct `RuntimeMathErrorSlotContextFieldsSourceNativeComponents` holds that getter bundle. Earlier overloads, virtual interfaces and the existing one-reference error-to-getter bundle remain available with their original routes and layouts.

At `4203DCA8`, the getter issues its real five-byte CALL using captured ESP, then enters ordinary field source before constructing a higher-level opaque joint. The child owns its actual RET0. The parent resumes at `4203DCAD`, PUSHes zero, calls `4203D838` and performs the original current-ESP `ADD 0Ch`. That later cleanup includes the earlier field arguments; it is not moved to the child's return or inferred from a host signature.

Both error-setter CALL sites forward the same new bundle. The resolver enters the required getter route at its existing issued CALL. A source failure propagates at its reached prefix, with no whole-field/getter callback retry, synthetic CALL, forced close, extra RET or default register value. The field prologue consumes genuine EBP from the preceding reached lower-return phase. Its final EAX and last returned ESP remain lazy where the own source does not consume them.

Opaque joints exist only at the actual remaining lower calls. Their return packets retain exact GP/FP/stack phases and unknown conditions; reached ordinary instructions produce their own flags. Source-only calls leave legitimate gaps in opaque phase ordinals. The selected fixture route that skips `4203DC2C` has one specific ordinal table; a route through that call adds another issued identity. Production code always uses the boundaries actually issued by the shared CPU state.

The conditional static source union is **146 instructions / 398 bytes**, with 16 CALL and six RET sites. Four CALL sites enter reconstructed ordinary children on this route; **12 lower CALL sites remain unresolved**. These bodies were already selected separately: the connection adds no new instruction rows and does not claim that one invocation executes the entire union. Lower algorithms, complete reporters, native fault continuation, live bindings and standalone DLL remain unfinished.

## Focused validation

The new integration suite passes **2,088 software checks**, with 24 uninstrumented positive anchors and eight observer anchors. Three positive coverage exports contain exactly **25 upper**, **43 getter** and **54 field** rows: 122 disjoint reached rows for these profiles. The separate constructed exports contain 11/30/52 rows, each a unique overlapping subset, and add no rows. All six raw exports are inspected independently.

Checks retain literal nested return cells and both field-call records, source-only phase gaps, actual lower phase ownership, genuine EBP acquisition, current-frame cleanup, captured PUSH operands, source failures and a checked field-write prefix. Field data is genuinely absent for bypass and lazy-selector inputs. The final field EAX and last returned ESP are omitted rather than defaulted.

The clean archive runs five focused software suites:

| CTest | Checks |
| --- | ---: |
| `research.runtime_math_getter_fields_source_join` | 2,088 |
| `research.runtime_math_context_getter_native` | 1,579 |
| `research.runtime_math_error_slot_native` | 787 |
| `research.runtime_math_error_slot_context_join` | 2,289 |
| `research.candidate_native_fp_state` | 379 |

All five pass, totaling **7,122 checks**. The older suites use their unchanged test bytes against the updated ordinary implementations.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_getter_fields_source_join_tests fc_runtime_math_context_getter_native_tests fc_runtime_math_error_slot_native_tests fc_runtime_math_error_slot_context_join_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_getter_fields_source_join|runtime_math_context_getter_native|runtime_math_error_slot_native|runtime_math_error_slot_context_join|candidate_native_fp_state)$' --output-on-failure
```

The older getter, legacy error-slot and earlier error-to-getter suites remain compatibility gates for the unchanged routes. No original module or native numerical fixture executes. The source dependency from the getter library to the field library is unconditional, including builds with tests disabled.
