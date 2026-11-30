# Connected error-context source

I connected nine ordinary source helpers from the legacy CS:GO reconstruction. The selection covers 391 distinct original instructions, 412 normal edges and 42 typed source CALL sites. The existing setter has another 18 instructions outside that count.

| Entry | Source body | Instructions |
|---|---|---:|
| `4204D016` | Context cleanup | 88 |
| `4204D331` | Context cleanup | 40 |
| `4204D415` | Range cleanup | 65 |
| `4204D775` | Range walk | 19 |
| `4203D838` | Storage release | 22 |
| `42026FFD` | Error-code mapper | 29 |
| `42026FB4` | Primary error slot | 7 |
| `4203DC15` | Context getter | 67 |
| `4203DE01` | Context fields | 54 |

The new bundle routes storage, slot, getter and field calls through the same CPU, FP and condition state. Source recursion keeps its real call tickets and checked returns. Existing overloads remain available for callers that supply unresolved bindings. Twelve actual lower call sites remain opaque.

I corrected the shared deferred-register reader so a provider callback can replace a live register without destroying the reader still in use or mixing its captured mask with a later definition. The separate sanitizer regression passed eight groups and 61 checks. The context validation includes a five-frame storage/getter cycle, unavailable inputs, partial publications, wrong returns and explicit lower failures.

The current validation run passed 592,196 checks across nine programs. Its connected suite runs 197 constructed cases through ordinary and observed variants: 394 invocations, 554,995 checks and 1,250 separate post-source register queries. Eight existing caller suites cover the retained interfaces. These are finite input checks, not a whole-binary completion percentage or proof of a native game backend.

Two cleanup fixtures now accept unavailable unused EDI at the metadata-only self-MOV. The range fixture rejects unavailable EDI at its later actual PUSH, after the completed frame and formal loads. A retained-state comparison also exposed an eager LEAVE step in the reference model; three failure-state expectations were corrected while preserving the original failed run.

Build the connected test with Visual Studio 2022 x86 tools:

```powershell
cmake -S Neverlose -B build-context -G "Visual Studio 17 2022" -A Win32
cmake --build build-context --config Debug --target fc_runtime_math_error_context_cycle_native_tests
ctest --test-dir build-context -C Debug -R "^research.runtime_math_error_context_cycle_native$" --output-on-failure
```

The fixture uses explicit constructed GP and sparse stack inputs. Its mapper table is synthetic; it is not a production fallback. The source continues to read the checked live table. Remaining opaque callees, atomic routines, native memory/IAT bindings and game integration still need reconstruction. The excluded exponent table still prevents a complete Core/DLL build.
