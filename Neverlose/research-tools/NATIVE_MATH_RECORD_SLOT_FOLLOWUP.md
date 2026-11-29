# Math record-slot followup caller

`apply_runtime_math_record_slot_4202a19c_ordinary` reconstructs the selected
**9 instructions / 23 bytes** at `4202A19C`. The existing `4202A185` body is
preserved byte for byte within the paired source. Each wrapper has its own
current indirect target cell: `421B8EC4` for the followup and `421B8D4C` for
the earlier entry. These addresses identify source evidence; the current
target and lower algorithm remain explicit unresolved inputs.

The genuine MOV EDI,EDI acquires incoming EDI. Signed IMUL by 24 retains
low32 and defines CF/OF from signed overflow, leaving PF/AF/ZF/SF unknown.
Modulo32 ADD of `42528450h` defines all six arithmetic flags. The physically
pushed result is call data and is not dereferenced by the selected source.

CALL6 at `4202A1AB` captures current ESP and the target word before publishing
return `4202A1B1`. The alias case uses entry ESP `421B8ED0`, so the target
cell is also the physical return slot: captured target `73003000` must survive
the later return-word write. A separate callback case changes live ESP and
backing target storage after acquisition; captured source operands stay owned.

After the actual opaque normal return, current ESP and two current DWORDs
drive POP EBP and RET0. Contradictory stale backing cannot replace missing
returned evidence. No lower cleanup ABI is inferred. Final EAX, unused GP,
FP and old FS0 inputs remain lazy and unavailable in the baseline.

## Focused validation

The new software fixture passes **2,311 checks**, with **27 ordinary
positive anchors and 12 observer anchors** across eleven literal arithmetic
vectors, sixteen baseline stack residues and a redirected epilogue. The
observer separately checks intermediate IMUL flags and the final pre-CALL
argument/ADD packet. Fifteen rejection profiles in both modes plus three
callback profiles give **33 constructed invocations**. Whole seeded DWORDs
verify retained low-byte prefixes, actual earlier publications and failure
ordering. Source failure and coordinated lower poison remain distinct.

Both new raw exports contain the same complete nine selected rows. The two
earlier exports retain their earlier nine rows. The paired positive union is
**18 disjoint rows / 46 bytes** already selected by the two standalone bodies;
constructed profiles add no original rows.

The clean LF archive passes **4,451 checks across three suites**: this
2,311-check fixture, the unchanged 1,761-check earlier slot suite and the
379-check shared FP-state suite. All three earlier fixture files remain
unchanged. Their observer includes the paired source but renames only the
earlier entry, so an isolated OBJECT target renames its unused followup
definition locally. The new observer renames both source exports. Production
retains exactly the two ordinary exports without observer or fixture symbols.

The value caller now offers an additive [required source connection](NATIVE_MATH_RECORD_VALUE_SLOT_SOURCE_JOIN.md)
at `4203E00C`; its legacy unresolved-binding overload remains available. The
record caller's slot and value bindings, lower algorithms, native fault
continuation, live bindings and standalone DLL remain unfinished. No original
module or native numerical fixture runs.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_record_slot_followup_tests fc_runtime_math_record_slot_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_record_slot_followup|runtime_math_record_slot_native|candidate_native_fp_state)$' --output-on-failure
```
