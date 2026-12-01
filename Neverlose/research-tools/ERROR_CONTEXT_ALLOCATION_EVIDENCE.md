# Native context allocation source

I extended the connected error-context reconstruction with the ordinary allocator at `42040C56` and its mode query at `4204C914`. The getter now enters that allocator through a required source bundle. The allocator enters the mode query and primary error slot on the same ABI, FP and condition state, including recursive returns through the existing getter and storage helpers.

| Selected original code | Rows | Bytes |
| --- | ---: | ---: |
| Previously connected context core | 391 | 1,098 |
| Allocation caller | 39 | 93 |
| Live allocation-mode query | 3 | 7 |
| Existing error setter additionally exercised | 18 | 49 |
| Total validation selection | 451 | 1,247 |

The production core therefore grows from 391 to 433 rows. The 18 setter rows already existed; they are included here to exercise the new forwarding overload. The selected graph contains 477 local normal edges and 47 typed source CALL5 sites. These counts describe this subsystem, not a whole-binary completion percentage.

## Behavior retained

I kept unsigned `EDX:EAX / ESI` division, signed low-32-bit multiplication and their condition-state rules explicit. The allocator reads the count separately for the threshold comparison and multiplication. The zero-product adjustment preserves carry metadata, the mode query reads the live DWORD at `42528B50` at its original MOV, and checked physical pushes, stores and reached RET words remain observable.

The same borrowed bundle follows allocation, slot, getter and storage recursion. All 21 previously published overloads remain available; the extended route adds ten exports. The production loop has no retry or recursion cap. The finite inputs include seven chosen allocation failures before success and source nesting to depth six; those are demonstrations, not runtime limits.

## Validation

I compared 319 new-route cases against an evaluator of the original bytes in both ordinary and observed variants: 638 invocations, 444,180 checks and all 451 selected rows. A fresh compatibility harness retained the previous 197 cases: 394 invocations and 554,995 checks.

The repository-relative package then passed 11 validation executables with 1,036,503 checks: the new source suite, the previous context-cycle suite, canonical ABI regression checks and eight existing helper/observer suites. Three additive forward declarations keep two older test consumers compatible with the new overloads; their assertions are unchanged.

The actual Win32 Debug CMake builds compile with C++20, `/W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2`. Testing enabled covers 57 translation units; testing disabled covers 15 source units and produces 13 static libraries. Both retain the same 31 ordinary exports and unchanged 44 named ABI definitions. The normal source builds without an observer dependency.

The new test target is `fc_runtime_math_context_allocation_source_tests`; its CTest name is `research.runtime_math_context_allocation_source`. The existing `fc_runtime_math_error_context_cycle_native_tests` target continues to check the previous source route.

## Remaining boundaries

Thirteen actual call sites remain opaque in this selection: eight direct calls to five targets and five indirect calls through four captured IAT cells. The allocator's remaining direct handler is `42025F67`; its indirect allocation call captures the target from `421B8E78`. The mode query and primary-slot calls enter reconstructed source.

Return packets are explicit finite software inputs. They do not establish native allocation policy, zero filling, register preservation or a cleanup convention. Division failure vectors check software guards after explicit input callbacks, not hardware exception delivery. The reference model covers whole-DWORD phase imports and whole GP values, with the selected low-16-bit uses; it does not claim arbitrary partial-byte or concurrent behavior. No original binary, game, native IAT procedure or unsafe baseline was executed for these results.
