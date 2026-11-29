# Ordinary x87 control-word helper

`update_runtime_math_control_42044935_ordinary` exposes the existing 18-instruction / 42-byte control-word body through its physical x86 call boundary. It calls the same authored source body used by the diagnostic entry and existing internal calls. These are previously selected instructions, not 18 newly discovered rows. No diagnostic interface is used by the ordinary entry.

At entry ESP=S, the caller supplies two DWORD values: requested bits at S+4 and a mask at S+8. The source establishes its real frame, pushes ECX twice, executes a separate WAIT, and stores the current two-byte control word at EBP-4. It reads the formals at their reached instructions and reads the mask again for the second AND. For stable, unaliased inputs, the new low word is `((oldCW & ~mask) | (requested & mask)) & FFFF`; current memory and the literal source operations determine aliased cases.

The AND at `42044948` snapshots its CX operand before the checked WORD read. The AND at `4204494C` similarly snapshots EAX before its fresh DWORD mask read. A callback can change live registers while providing memory without replacing either instruction's already acquired register input. Masked snapshots retain unknown-bit laziness. The first AND writes only CX, preserving the current upper half of ECX.

The source writes exactly two bytes to EBP-8, then FLDCW captures those current bytes. The returned EAX is the sign-extended current WORD at EBP-4. Final integer conditions come from the 16-bit OR; AF is undefined. LEAVE and plain RET close the issued call and leave both formals for the caller. A pending WAIT delivery stops at its actual prefix without invented epilogue or return.

The shared checked storage layer rejects short or oversized reads. FNSTCW publishes its checked memory result before committing FP effects; a failing publication preserves the completed byte prefix without committing that instruction. This is the authored callback model, not a claim about native page-fault ordering.

WAIT, FNSTCW and FLDCW use the existing individual instruction contracts. The entry needs no ENV28 feature profile, computational-origin provider or reporter algorithm. Missing runtime detection metadata remains unbound; source evidence addresses do not supply runtime FIP/FOP. Arbitrary control bits in constructed transport cases do not grant unmasked or reserved-precision native arithmetic support.

## Focused validation

The focused suite passes **1,633 constructed checks**. Shared FP-state adds **379**, for **2,012 checks across two focused suites** under strict MSVC Win32 Debug settings. No native instruction fixture or original binary executes.

The ordinary entry is untraced. The existing diagnostic entry records the same linear 18-row body separately; physical outputs are compared with independent literal anchors.

The new suite uses constructed control-instruction effects and performs no native arithmetic or original binary execution. It checks physical frames and returns, current formals and aliases, partial registers and flags, input snapshots, exact operand widths, checked stores and pending-delivery prefixes. The earlier diagnostic enums, Round metadata, other source bodies and protected provenance manifests retain their existing identities.

From a strict MSVC Win32 build configured with BUILD_TESTING:

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_controlword_ordinary_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_controlword_ordinary|candidate_native_fp_state)$' --output-on-failure
```

The enclosing reporters, wider CPU profiles, native fault continuation, live bindings and standalone DLL remain unfinished.
