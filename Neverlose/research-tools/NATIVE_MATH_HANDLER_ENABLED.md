# Math handler predicate

The ordinary `42041D25` entry reconstructs a closed integer leaf of eight instructions / 29 bytes. It has no formals, FP instruction or child call. Its output remains physical EAX: SETNE changes only AL and preserves the current upper 24 bits and their metadata. Plain RET closes the issued call.

The source reads the current cookie DWORD at `42262700`, then the current encoded DWORD at `42528B00`. After masking ECX to five bits, it reads the cookie again for XOR. The two cookie acquisitions stay separate. With first cookie C1, second cookie C2 and encoded value E, the stable integer result in EDX is `ror32(E ^ C2, C1 & 31)`; ECX holds the masked count. AL is one when that result is nonzero.

The XOR snapshots EDX before its checked memory read. ROR snapshots both GP operands before acquiring its masked count, preserving those inputs if a deferred callback changes live registers. A zero count writes neither destination nor flags and does not force an unavailable destination value. Count one defines CF and OF; other nonzero counts define CF and leave OF undefined. SF, ZF, AF and PF survive ROR. The subsequent TEST produces the final logical flags, with CF/OF zero and AF undefined. The rotate rules follow [Intel SDM Volume 2B, ROR flags](https://cdrdv2-public.intel.com/929354/253667-093-sdm-vol-2b.pdf#page=545).

The shared ABI storage layer enforces exact four-byte reads. Current global cells, stack return bytes and register metadata remain supplied inputs. No original image or global snapshot is treated as runtime data, and no SDK identity, exact original product revision or whole-reporter parity follows from this leaf.

## Focused validation

The focused suite passes **726 pure integer checks**. Shared FP-state adds **379**, for **1,105 checks across two focused suites** under strict MSVC Win32 Debug settings. The test observer reaches all eight rows; the uninstrumented ordinary export is separately checked against the literal anchors. The constructed row set is an overlapping eight-row subset and adds zero rows.

Checks cover six independent decode/flag anchors, all 16 stack residues, separate live cookie reads, XOR and rotate input snapshots, intermediate rotate flags, partial AL metadata, exact DWORD read failures and physical returns. No FP backend, native numerical fixture or original module executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_handler_enabled_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_handler_enabled_native|candidate_native_fp_state)$' --output-on-failure
```

Complete reporter dispatch, remaining callees, live bindings and the standalone DLL remain unfinished.
