# Math exception frame helper

`apply_runtime_math_exception_frame_41e02a10_ordinary` reconstructs the
**21-instruction / 69-byte** body at `41E02A10`, including seven PUSHes and
its checked RET0. The selected body contains no CALL or floating-point
instruction. It uses the actual issued incoming call, current checked memory
and registers, the modeled FS0 chain head and the reached DWORD at `42262700`.
It does not substitute a host exception-frame routine or a guessed CRT ABI.

## Stack and current operands

The source pushes literal `4200B030h` and the old modeled FS0 value, obtains
its reservation count from the reached stack cell, stores the current old
EBP and establishes the new frame. It reserves the actual count, saves the
current EBX/ESI/EDI, applies the two XOR operations and stores the reached ESP.
The original return word is copied by a real memory PUSH before its old cell
is repurposed. The later FE and payload stores need no old destination read.
The actual copied word is checked by RET0; an expected return PC is never
substituted as stack data.

For the unredirected arithmetic profile only, let H be helper entry ESP and N
be the reached reservation value. EBP becomes H+8, the copied return cell is
H-1Ch-N, and post-RET ESP is H-18h-N, all modulo32. Production source evaluates
each instruction's current operands and does not cache this geometric oracle.
With the record caller's first packet H=S-0Ch and N=8, the helper returns
EBP=S-4 and ESP=S-2Ch. The legacy record caller's supplied first-return
packet remains separate evidence. The additive [required-source route](NATIVE_MATH_RECORD_FRAME_SOURCE_JOIN.md)
now executes this helper and consumes its actual current frame directly.

Every PUSH uses captured instruction operands. For the FS0 PUSH, source
copies the ESP descriptor before acquiring the existing FS0 scalar, then
resolves that captured ESP and performs the checked PUSH. This preserves the
supported callback ordering under the existing ABI profile. The shared FS0
getter has no new cache, reentry or lifetime guarantee: same-FS provider
reentry or mutation during that getter, and owner destruction during its
provider callback, remain outside the supported profile. No new shared API
is introduced.

SUB defines the modeled arithmetic flags; XOR defines the logical flags with
AF unknown. Subsequent stores, PUSHes and RET preserve the resulting state.
FS0 is modeled state only. FP fields and unused entry ECX/EDX are not queried.
Own-body input, write and return failures retain their reached effects;
there is no invented unwind or opaque-call poison in this call-free body.

## Focused validation

The frozen ordinary/observer software suite passes **2,297 checks**,
including **18 uninstrumented positive anchors and two observer anchors**.
The baseline uses all sixteen entry-stack residues; separate zero-reservation
and wrapping profiles check real aliases and modulo32 arithmetic. Both raw
coverage exports contain the same complete, unique **21 selected rows**;
constructed cases overlap and add no rows.

Cases check current operands and representable FS0 callbacks, absent old
write-only bytes, genuine missing inputs, all prior committed write bytes,
complete failed DWORD prefixes and the real copied return word. A zero-mask
condition read and FP snapshot prove live own-body failure state without FP
field acquisition. Intermediate SUB/XOR flags have independent arithmetic
oracles; final logical flags are derived separately for each actual residue.

The clean LF archive passes **2,676 checks across two suites**: this
2,297-check fixture and the unchanged 379-check shared FP-state suite. No
original module or native numerical fixture executes.

The record caller's legacy overload retains its explicit first unresolved
binding at `4203DFC0`. Its additive required-source overload now enters this
actual child, with **5,087 separate integration checks**. Child own-body
failures retain the current child and live CPU/FP/conditions; only later
opaque lower failures use coordinated poison. The existing FS0 getter profile
is unchanged. The four-suite clean integration archive passes **8,610 checks**.
See [source connection and current limits](NATIVE_MATH_RECORD_FRAME_SOURCE_JOIN.md).
The three remaining lower algorithms, field-writer adoption, complete reporters,
native fault continuation, live bindings and the standalone DLL remain unfinished.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_exception_frame_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_exception_frame_native|candidate_native_fp_state)$' --output-on-failure
```
