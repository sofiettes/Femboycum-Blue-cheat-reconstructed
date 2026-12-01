# Connected native error-context helpers

I connected the allocator's handler lookup, pointer decoder, normal cleanup and indexed enter/leave helpers through the existing context frame, record and link source. The required route shares one borrowed actual-call binding and the same ABI, FP and condition state through every ordinary child. Existing overloads remain available.

| Selected original code | Instruction rows |
| --- | ---: |
| Previously connected allocator/context selection, including the existing setter | 451 |
| Previously published frame, record and link bodies now connected | 78 |
| Newly reconstructed handler, lookup, decoder, indexed and cleanup bodies | 82 |
| Complete validation selection | 611 |

The production selection is 593 rows plus the existing 18-row setter. Its 22 entries contain 633 local normal edges, 60 typed source CALL5 sites and 18 actual opaque call sites. These counts describe this selected graph; they are not a whole-binary completion percentage.

## Retained behavior

I kept the actual moved-stack frame return, saved FS0 words, the record's RET12, signed low-32-bit indexed multiplication and rotate count/flag rules. The decoder reads its live cookie twice. The handler's register CALL consumes current ESI after the guard call. Each physical CALL is issued once, with its original size and already captured operands.

The legacy link's MOV EDI,EDI now copies deferred metadata without demanding an unused value. I corrected the old test that treated that no-op as an EDI availability requirement, while preserving the genuine BP/SI save guards. New ordinary/observed cases cover unavailable entry EDI and unavailable EDI from an explicit preceding normal-call phase, with retained-descriptor checks kept after source observation.

I also corrected the shared FS0 reader so a captured provider reply does not overwrite a newer source definition made during that callback. The supported profile is a live unpoisoned owner with explicit definitions and the separately tested narrow sequential phase transition. It does not establish owner-destruction, concurrency, arbitrary reentry or ABA behavior.

## Validation and build

The public paired C++ fixture completed 294 cases, 588 invocations and 479,052 checks. It reaches all 611 selected rows, all 633 local normal edges, every typed and actual call site, and every selected RET site. Source nesting reaches depth eight in the finite inputs. The retained GP and FS0 inspectors are separately counted after source observation. The required source has no production retry or recursion cap.

The corrected legacy suite separately passed 3,649 checks over its 30 rows and 34 local edges, including four added unavailable-EDI invocations. The shared FS0 change has a separate 166-check fixture and the unchanged 127-check canonical ABI regression record. These are scoped software tests, not evidence that the full runtime works in-game.

The public repository compatibility pass completed **17 software-only programs / 1,527,601 checks**, with every program exiting successfully. Coverage exports remain separate from assertion totals.

The ordinary/observed Win32 Debug build uses C++20 with /W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2. The public CMake build compiles 108 translation units with testing enabled and 35 with testing disabled. Both modes produce 17 static libraries; only the testing-enabled build produces the 17 fixture programs. The 54 ordinary entry interfaces include all 35 existing interfaces and 19 new exports. The ordinary source is independent of the test collector. CMake targets are `fc_runtime_math_context_composed_source`, `fc_runtime_math_context_composed_source_tests` and `fc_native_abi_fs0_capture_tests`.

## Remaining work

Eighteen actual call sites still use explicit lower outcomes: nine direct sites and nine indirect sites. Allocation, atomic/reference-count, destruction, guard, TLS and imported routines remain separate dependencies where their algorithms or runtime acquisition are unreconstructed. The atomic callees remain whole outcomes; no LOCK/XADD/XCHG operation is split into plain accesses.

The normal lookup cleanup begins at 42025FF0. The separate pre-entry row at 42025FED is outside this connected selection; no exceptional-entry or unwind protocol is inferred. The separate handler-store entry is also outside this graph.

Inputs are finite literal GP/stack/FS0 packets with whole-DWORD import and whole-GP modeling limits. No original core, game, native IAT procedure or unsafe baseline was executed. Full core reconstruction, native bindings and runtime/gameplay integration remain unfinished.
