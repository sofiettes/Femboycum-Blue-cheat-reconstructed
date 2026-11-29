# CRT floating-point control helpers

Five ordinary entries retain their physical x86 frames, registers, condition
bits and direct source calls. Their disjoint selection contains **204
instructions / 524 bytes**, four internal CALLs and five plain RETs.

| Entry | Selected role | Instructions / bytes | Physical formals |
| --- | --- | ---: | --- |
| `42043495` | Query and compare rounding fields | 5 / 13 | None |
| `420443C2` | Query combined x87/SSE control data | 50 / 128 | None |
| `420444D7` | Compare the two encoded rounding fields | 15 / 34 | One DWORD |
| `420444F9` | Translate x87 control bits | 69 / 173 | One DWORD |
| `420445A6` | Translate SSE control bits | 65 / 176 | One DWORD |

The three integer leaves use no FP state or backend. Their inputs are current
stack cells and their outputs remain current EAX and source-defined flags.
PC01 can appear as integer data here; this grants no reserved-precision
arithmetic support. Actual WORD comparisons, partial registers, saved cells,
locals, caller-owned argument POPs and child-owned returns remain observable.
The earlier [three math error helpers](NATIVE_REPORT_MATH_HELPERS.md) cover
another disjoint 135 rows, completing the selected eight-entry 339-row static
prerequisite closure. That count is not a whole-reporter runtime claim.

## Environment query

The query keeps the following source order:

1. Establish its frame, then perform seven checked DWORD stores through
   ES:EDI. Each successful element advances EDI and decrements ECX; a failed
   element retains completed bytes and its preceding register state.
2. Execute the separate [ENV28](NATIVE_FP_ENVIRONMENT.md) save at `420443D6`,
   publish only marked output runs, then commit its live FP effects.
3. Capture the actual current 28 bytes for the load at `420443D9`. The load
   uses retained physical register payloads for nonempty tags.
4. Read the saved CW DWORD, mask it and call the actual x87 translator.
5. Compare the live DS DWORD at `42523914` with signed integer one. Only
   values at least one reach STMXCSR at `420443FA`; other values supply zero
   without acquiring MXCSR. The enabled route stores all four bytes before
   commit, then separately reloads and masks the source local.
6. Call the actual SSE translator and combine both results through the
   source shifts and ORs. The wrapper then calls the actual rounding matcher.

The source re-evaluates EBP/ESP-based addresses at each instruction. It does
not cache a frame base, restore a hidden pre-save object or replace the live
global with a host feature check. An unsupported binding or failed access
retains the completed source prefix without invented cleanup or unwind.
The memory-backed OR snapshots its register operand before the checked read,
preserving needed-bit availability when a callback changes the register.

`FlatWin32DfClear` explicitly warrants DF0 and flat ES-to-stack token
aliasing at REP. The model's six arithmetic flags do not contain DF or
segment bases, and the source adds no CLD. The clear-DF CRT entry convention
is documented by [Microsoft](https://learn.microsoft.com/en-us/cpp/c-runtime-library/direction-flag?view=msvc-170).
This checked-storage ordering does not emulate native page faults, REP
restart micro-effects or arbitrary segmentation.

ENV admission is separate and reached only at its actual instruction. The
caller must select the explicit legacy selector-transport ENV profile and
supply the owned `fnstenv_420443d6` observation. Its current-CW, coherent-SW
and complete retained-payload restrictions still apply. Neither the pinned
main-path mask proof nor a saved old-CW formal proves general entry support.
There is no computational-x87 origin provider or synthesized WAIT in this set.

For an unaliased query, let X and S be the two translated control values.
The source's result has this equivalent bit-plane form, modulo 32 bits:

```text
X | S | ((X & 3F) << 16) | ((X & 300) << 14)
      | ((S & 3F) << 24) | ((S & 300) << 22)
```

Constants above are hexadecimal. The matcher compares the separate encoded
rounding fields, returning their common value or `FFFFFFFF`. A disabled SSE
path and nonzero x87 rounding can therefore disagree. The implementation
retains the actual instruction sequence and its final flags.

## Build and scope

The helper suite passes **7,906 constructed checks**; with 379 existing
FP-state checks, the focused total is **8,285**. Successful authored paths
reach all 204 selected rows. The 181-row constructed/current/failure union
overlaps those rows and adds none; the counts are not additive. Coverage
includes independent integer encodings/composites and transient flags,
physical calls, REP byte prefixes, reached bindings, current frame/global
aliases, ENV publication/load state, MXCSR transport and ticket failures.

From the `Neverlose` directory with MSVC Win32:

```powershell
cmake -S . -B build/math-control -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/math-control --config Debug --target fc_runtime_math_control_helpers_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/math-control -C Debug --output-on-failure -R '^research\.(runtime_math_control_helpers|candidate_native_fp_state)$'
```

Tests use constructed ENV effects and individual STMXCSR bit transport.
They execute no native fixture or original instructions. The separate
[result handler](NATIVE_MATH_HANDLE.md) composes these helpers. Complete reporter
algorithms, wider CPU profiles, live bindings and standalone DLL remain
unfinished; this component does not establish original-runtime parity or
native fault continuation.
