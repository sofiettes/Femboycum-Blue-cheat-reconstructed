# CRT math error helpers

Three ordinary source entries now share the physical x86 ABI and the existing
individual-instruction FP protocol. They have no whole-helper numerical callback.

| Entry | Selected role | Instructions / bytes |
| --- | --- | ---: |
| `4204496F` | Raise selected FP status through arithmetic and stores | 38 / 89 |
| `42044852` | Decompose a binary64 value and write its exponent | 80 / 210 |
| `420447C2` | Rewrite a binary64 exponent field | 17 / 45 |

The disjoint selection contains **135 instructions / 344 bytes**, two calls
from the decomposition entry to the rewrite leaf, and three plain returns.
Each child owns its return; the parent removes its twelve outgoing argument
bytes. The source retains current registers, physical frames, partial register
writes, defined condition bits and the current exponent-output pointer.

The status entry tests CL bits `01`, `08`, `10`, `04`, `20`, in that order.
It performs the actual selected operations, including FISTP32, narrowing stores,
`1 / 0`, and a PI store. It does not synthesize the result by ORing status bits.
The seven separate WAITs and two FNSTSW AX snapshots stay at their source
positions. In particular, the final AX snapshot can precede later exceptions.
Current CW remains authoritative throughout all three helpers.

The decomposition entry preserves the selected implementation's quirks:
negative zero becomes positive zero, and nonfinite inputs follow the literal
exponent-field rewrite. These are not replaced by a host `frexp` policy.
The leaf uses wrapping DWORD arithmetic and a final WORD store; arbitrary
exponents can affect the sign and integer flags. Direct signaling-NaN input
can differ from input already quieted by the parent.

There are 24 computational sites, four FNSTSW AX sites and seven WAIT sites.
Only reached computational sites query the origin provider. WAIT accepts an
optional bundle of supplied metadata; evidence addresses never become runtime
instruction pointers. Stack operands retain SS addressing, while the constant
loads and final exponent-output store retain DS addressing. Checked numerical
stores publish their bytes before committing the prepared FP result or pop.

## Build and scope

The focused helper suite passes **44,433 checks**. Successful authored paths
reach all 135 selected rows; the constructed/failure/current-state union is
an overlapping 133-row subset, adding no rows. Tests cover all 32 active
status masks, unused flag bits, current PC/RC, literal finite/nonfinite values,
wrapping exponents and returned flags, real child frames, live output aliases,
origins, sparse reads, failed publication, stale tickets and pending delivery.

There are **12,760 requested native instructions**: 10,048 through the fmod
fixture, 1,111 through the power fixture and 1,601 through the additional x87
fixture. The power fixture's 40 constructor admissions are counted separately;
two individual instruction effects are supplied constructively. These are
authored helper observations on the fixtures' recorded processor profile,
not execution of the original helpers.

From the `Neverlose` directory with MSVC Win32:

```powershell
cmake -S . -B build/report-math -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/report-math --config Debug --target fc_runtime_math_error_helpers_tests
ctest --test-dir build/report-math -C Debug --output-on-failure -R '^research\.runtime_math_error_helpers$'
```

Tests use authored data and the previously validated single-instruction
fixtures. Native numerical requests require fully masked supported controls
and PC00/10/11. Pending delivery and unmasked effects remain constructed.
No original core instructions execute. This component does not complete the
reporter algorithms, ENV28 operations, live bindings or standalone DLL, and
does not establish original-runtime parity or native fault continuation.
