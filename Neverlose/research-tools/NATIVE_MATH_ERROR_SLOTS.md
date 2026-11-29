# Math error-code slot helpers

This page describes the retained legacy binding route. The additive
[`RuntimeMathErrorSlotSourceNativeComponents` route](NATIVE_MATH_ERROR_SLOT_CONTEXT_JOIN.md)
enters the ordinary context-getter source and supplies only its lower unresolved
calls. Those overload families remain available. A distinct
[context-field source bundle](NATIVE_MATH_CONTEXT_SOURCE_ADOPTION.md) additionally
connects the getter to its ordinary field-writing child.

Two ordinary entries reconstruct **25 selected instructions / 68 bytes** while retaining physical registers, stack cells and returns.

| Entry | Local rows / bytes | Physical formals |
| --- | ---: | --- |
| `42027255` | 18 / 49 | One type DWORD at entry ESP+4 |
| `42026FB4` | 7 / 19 | None |

The setter preserves the actual three successive SUB instructions and their flags. Type 1 calls the resolver and writes DWORD `21h` through current returned EAX; types 2 and 3 write `22h`. Other type values return the source subtraction result without querying the unresolved call or FP inputs. Conditions follow the reached instructions rather than a collapsed arithmetic expression or typed success result.

The resolver issues the actual five-byte call to `4203DC15` through one explicit unresolved joint binding. It tests current returned EAX. Zero selects the literal pointer `424ADF20`; nonzero adds `10h` modulo 32 bits. That addition can itself return zero and is not followed by another fallback test. The resolver performs no pointed-to data read or store; the setter owns its later checked DWORD store.

Both setter call sites enter the ordinary seven-row resolver body directly. The child owns its actual RET, and the parent retains its own stack/POP/RET sequence. Current return words, saved cells, formals and destination aliases remain observable. PUSH at `42027257` snapshots ESP and EBP descriptors before either input resolves, then uses the published captured-stack primitive. The three immediate CALL rows retain the established call-boundary contract.

The unresolved call supplies GP, FP and stack phase captures. Opaque completion invalidates all six modeled condition bits; there is no captured-EFLAGS transport. The resolver's TEST and reached ADD produce their own flags, which later source stores/POPs/returns preserve. The lower getter's algorithm and SDK/TLS identity remain unresolved; no host error-slot policy is substituted.

## Focused validation

The suite passes **787 software checks**. Its separate observer reaches all 25 positive caller rows; the uninstrumented ordinary entries are checked against independent literal result and flag anchors. The 23-row constructed set is an overlapping subset and adds no rows. Both exported coverage files are inspected separately for complete, unique row sets.

Checks cover type selection, zero/wrapping resolver values, authored joint-return packets, current stack/formal/destination aliases, all four byte prefixes at both DWORD store sites, unknown opaque conditions, physical returns, and the local PUSH snapshot regression. The clean archive also runs the shared FP-state software suite. No original module or native numerical fixture executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_error_slot_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_error_slot_native|candidate_native_fp_state)$' --output-on-failure
```

These are conditional caller contracts, not evidence of the unresolved getter's algorithm or original-runtime parity. Complete reporters, remaining callees, native fault continuation, live bindings and standalone DLL remain unfinished.
