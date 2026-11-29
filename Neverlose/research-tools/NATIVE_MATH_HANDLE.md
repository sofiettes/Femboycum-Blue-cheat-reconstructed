# CRT math result handler

The ordinary `42027286` source contains **232 instructions / 640 bytes**,
seven direct child calls and one plain return. Its physical formals are a
flags DWORD, result-pointer DWORD and old-CW DWORD **by value**. Current
execution controls remain authoritative for individual FP operations.

The handler calls the actual [math error helpers](NATIVE_REPORT_MATH_HELPERS.md)
for status generation and decomposition, and the actual
[control helpers](NATIVE_MATH_CONTROL_HELPERS.md) for rounding selection.
All children share the current CPU, FP and condition state and own their
physical RETs. Source POPs and ADD ESP remove their outgoing formals. No
whole-handler result, host `frexp`, `fegetround` or generic error policy
replaces these calls.

## Source behavior

Primary handling keeps the literal internal-mask priority `08`, `04`, `01`,
`02`, with the separate later `10` path. The old-CW formal gates that policy;
it is not a pointer or a replacement for current CW. The final residual test
sets physical EAX to one or zero and supplies the returned integer flags.

For finite, nonzero overflow inputs, the old-CW rounding field chooses:

| Old-CW RC | Positive result | Negative result |
| --- | --- | --- |
| Nearest | Infinity | Negative infinity |
| Down | Maximum finite | Negative infinity |
| Up | Infinity | Negative maximum finite |
| Toward zero | Maximum finite | Negative maximum finite |

Zero, unordered and special inputs follow the actual compare/status branches.
The source reads the two live DS constant ranges at `42166050` and `42166058`;
it does not substitute a host sign test or baked result publication.

Underflow retains the decomposition exponent adjustment of hexadecimal
`600`, signed thresholds, explicit zero-multiply corridor, guard/sticky loop,
ties-even and directed-rounding choices, backup value and low-DWORD/high-ADC
carry sequence. Its very-small shortcut follows the source rather than a
generic ideal scaling oracle. Rounding selection consumes the actual query
result, including its disagreement value.

All operands use current source registers at their instruction. In particular,
the overflow store uses current ECX; the underflow path explicitly reloads
the result pointer at its original MOV. Locals overlap. The four-byte read
at `420273F1` includes two previously uninitialized local bytes even though
a later mask discards them; those bytes require genuine captured input.
No zero-filled replacement structure is introduced.

Register-memory operations snapshot needed register metadata before checked
reads. Memory RMW operations retain one address for both access directions;
ADC also captures its carry input. Checked publication completes before the
instruction's result flags are applied. These rules preserve callbacks and
failed-write prefixes within the declared model.

## FP and binding scope

There are **33 own computational x87 sites** and six FNSTSW AX sites.
Only reached computations query the parent origin provider. Status snapshots
write low AX without acquiring the preserved high half. Evidence addresses
never become runtime FIP, FOP or selector bindings.

The parent uses existing individual load, compare, sign, store, FUCOMP,
FMULP and stack-pop forms. All its memory FP operands are eight bytes.
Checked stores precede prepared FP/condition commit. A delivered exception
ends ordinary source flow after its validated effect, without synthesized
cleanup, return or WAIT. Status-child WAITs remain their actual instructions.

Only a reached rounding-query child requires the explicit DF/ES ABI,
legacy-selector ENV profile, supplied save observation and retained-payload
availability described by the control/ENV components. Other paths do not
preflight that bundle or acquire MXCSR. A masked old-CW formal does not prove
masked current execution controls.

Native numerical fixtures require supported fully masked current controls
and PC00/10/11. Pending, unmasked and reserved-control cases need supported
constructed effects or rejection before native work. No original core code
is executed. Wider CPU profiles, complete reporter algorithms, native fault
continuation, live bindings and the standalone DLL remain unfinished.

## Validation and build

The focused handler suite passes **10,034 checks**. Successful authored paths
reach all 232 selected rows; the 212-row constructed/current/failure union
overlaps them and adds none. Coverage includes the seven actual child calls,
all 33 computational origins, six no-origin status sites, seven supplied
child-WAIT mappings, all seven own eight-byte publication sites and their
failure prefixes, overlapping/current operands and the three corrected
register/memory input snapshots.

The run requests **2,780 native instructions**: fmod 2,377, power 229 and
additional x87 174. The power fixture's 40 constructor admissions are separate;
the additional x87 fixture has zero. The recorded host reports AuthenticAMD
family 26/model 68/stepping 0 under Microsoft Hv. These are qualified authored
observations, without original-runtime parity. A stale live-state mutation
can still permit one masked operation on the owned before-snapshot; result
publication and commit must then reject. Admission/pending cases separately
check that no unsafe numerical arm executes.

From the `Neverlose` directory with MSVC Win32:

```powershell
cmake -S . -B build/math-handle -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/math-handle --config Debug --target fc_runtime_math_handle_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/math-handle -C Debug --output-on-failure -R '^research\.(runtime_math_handle_native|candidate_native_fp_state)$'
```

The numerical test uses only the previously approved saved/restored
single-instruction fixtures. Their compiled intervals are checked before
execution. Failed oracle/router assertions are retained as test-development
evidence; final results bind the corrected test and unchanged handler source.
