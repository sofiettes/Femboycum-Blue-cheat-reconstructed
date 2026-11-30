# Conditional context cleanup caller

`apply_runtime_math_context_cleanup_4204d331_ordinary` reconstructs the
selected **40-instruction / 105-byte** body at `4204D331`. Its genuine
`MOV EDI,EDI` entry read precedes the EBP/ESI saves and the current formal at
`[EBP+8]`. A zero current ESI takes the source's initial null branch.

For a nonzero formal, each stage loads its field from current ESI and reads
its comparison cell independently. Equality skips that call; inequality
PUSHes current EAX and issues the actual CALL5.

| Field offset | Comparison cell | CALL5 | Actual continuation |
| --- | --- | --- | --- |
| `00h` | `424AE040` | `4204D349` | `4204D34E` |
| `04h` | `424AE044` | `4204D35B` | `4204D360` |
| `08h` | `424AE048` | `4204D36D` | `4204D372` |
| `30h` | `424AE070` | `4204D37F` | `4204D384` |
| `34h` | `424AE074` | `4204D391` | `4204D396` |

All five sites use `RuntimeMathContextCleanupNativeUnresolvedCallBindings`
with evidence `Direct4203d838` and the genuine coordinated call context.
The addresses identify original direct-call evidence; the lower algorithm
and comparison-cell meaning remain unresolved.

After a normal lower return, POP ECX consumes current ESP. Each subsequent
field uses current returned ESI, so a lower call can redirect later reads or
change a later comparison cell. There is no second null test: returned ESI=0
at the first site still makes the next selected MOV attempt address4.
TEST defines its logical flag packet with AF unavailable, each CMP defines
all six arithmetic flags, and each JE consumes ZF alone. Source has no FP or
FS operation; normal opaque completion can make unused state unavailable,
and later source operations define only their reached results.

After the last reached normal lower call, let its current returned ESP be T.
Its sparse current packet supplies `[T]` for POP ECX, `[T+4]` for POP ESI,
`[T+8]` for POP EBP and `[T+12]` for the checked own RET0. Final ESP is T+16.
The fixture's baseline T=S-12 and its relocated packet are explicit evidence
choices. Old saved backing bytes cannot replace missing current data, and
no lower cleanup or register-preservation convention is inferred.

## Software evidence

The private focused suite passes **8,365 checks**. Twelve ordinary and twelve
isolated-observer positive anchors cover null/all-equal, each single call,
all five calls, returned ESI redirection, relocated current return data,
the final legal flat DWORD and wrapping displacements. Their raw exports
select **40 unique source rows / 45 own edges**. Constructed exports are
subsets; their visits add no original instructions or edges.

Five capture/alias constructions, 22 guard/lower-failure profiles and five
partial writes run once per mode, giving **64 constructed invocations**.
The guards verify complete eight-register value/availability packets and
condition state, exact ordered backing-read cutoffs and actual-phase query
prefixes. Source counters and effects are captured before separate inspector
queries. Tests retain the real current parent and committed source prefix
when an operand, current return word or checked RET fails.

A genuine completed setup call provides the deferred ESP descriptor used by
the PUSH reentry case; its one resolution captures the original ESP/EAX
before the provider mutates live registers. Another case aliases the first
field with the future physical CALL return. Partial-write oracles copy two
bytes, throw, and verify the untouched suffix; the last CALL case uses a
separate prior lower mutation so old return bytes cannot mask an error.
The first- and fifth-site failure cases verify coordinated poison from
actual lower failures.

The production library retains one ordinary export. The trace observer lives
in a separate translation unit. The private TEST helper and its exception
records implement the original TEST instruction; they are not fixture exports.
The strict build uses VS2022 Win32 Debug C++20 with `/W4 /WX /permissive-`,
`/EHsc /Zi /fp:strict /arch:SSE2`.

The later clean archive scope is this suite plus the unchanged range (5,280)
and shared FP-state (379) suites. Native backend behavior, lower algorithms,
native fault continuation, live bindings and a standalone DLL remain unfinished.
The private result executes constructed software models, with no original
module or native numerical/atomic instruction kernel.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_cleanup_native_tests fc_runtime_math_context_range_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_cleanup_native|runtime_math_context_range_native|candidate_native_fp_state)$' --output-on-failure
```
