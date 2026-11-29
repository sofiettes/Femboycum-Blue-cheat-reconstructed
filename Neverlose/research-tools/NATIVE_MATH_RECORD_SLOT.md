# Math record-slot caller

`apply_runtime_math_record_slot_4202a185_ordinary` reconstructs the selected
**9-instruction / 23-byte** body at `4202A185`. It retains the real initial
MOV EDI,EDI read, two PUSHes, one indirect CALL6, one POP and RET0. The lower
algorithm remains an explicit unresolved binding. The binding's positive enum
identifies acquisition cell `421B8D4C`, separately from its captured current
target value; neither is substituted with a host API or SDK symbol.

The current frame supplies the index DWORD. Signed IMUL multiplies it by 24,
stores its low32 bits and defines only CF/OF according to signed overflow;
PF/AF/ZF/SF become unknown. The following modulo32 ADD of `42528450h` defines
all six modeled arithmetic flags and produces the physically pushed value.
The computed word is data for the unresolved call, even when it is zero or
has its high bit set. The selected source does not dereference that result.

At CALL6, source captures the current ESP and reads the genuine current IAT
word before publishing return `4202A19A`. A target-cell/return-slot alias must
therefore retain the original captured target. The actual source argument
and physical return packet are checked independently of any inferred C++
signature or lower cleanup ABI.

After the real opaque normal return, the supplied current ESP determines
both the EBP POP and the actual RET0 word. No LEAVE or saved-frame cleanup is
invented. Baseline returned state supplies only ESP and those two DWORDs;
final EAX, unused GP, FP and old FS0 inputs remain unavailable. The lower
algorithm's normal effects remain explicit authored software evidence.

## Focused validation

The frozen software suite passes **1,761 checks**, including
**27 uninstrumented positive anchors and 12 observer anchors**. Eleven
literal vectors cover signed fit/overflow boundaries, zero, signed extrema
and ADD carry/overflow/parity/zero. Only the baseline index4 spans all sixteen
entry-stack residues; the remaining vectors and redirected normal return
form a bounded set. Both raw exports contain the same complete, unique
**nine selected rows**; constructed cases overlap and add no rows.

The clean LF archive passes **2,140 checks across two suites**: this
1,761-check fixture and the unchanged 379-check shared FP-state suite.

Intermediate IMUL flags are observed only by the separate source observer;
ordinary callback packets validate the later pushed result and ADD flags.
The zero/INT32_MIN and minus_one/INT32_MAX pairs have identical low products
and call arguments but different overwritten IMUL overflow flags. The test
scope does not treat ordinary final packets as evidence of those intermediate
flags. Live unknown conditions are distinguished from coordinated opaque
failure poison before per-bit catches, with provider counters around rejected
CPU and FP reads.

The record caller still uses its existing unresolved binding at `4203DFCA`.
Source adoption, other lower algorithms, native fault continuation, live
bindings and the standalone DLL remain unfinished. No original module or
native numerical fixture executes.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_record_slot_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_record_slot_native|candidate_native_fp_state)$' --output-on-failure
```

## Paired followup caller

The additive `4202A19C` source uses current target cell `421B8EC4` and has its
own nine-row / 23-byte fixture. Its **2,311 checks** join this unchanged
1,761-check suite and the 379-check shared FP-state suite for **4,451
checks across three clean LF suites**. The earlier source body and all three
earlier fixture files retain their bytes. The test build isolates the old
observer's unused followup definition in an OBJECT target with a local rename.
See [followup source and validation](NATIVE_MATH_RECORD_SLOT_FOLLOWUP.md).
