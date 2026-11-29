# Math context field writer

`apply_runtime_math_context_fields_4203de01_ordinary` reconstructs the bounded **54-instruction / 153-byte** source body at `4203DE01`. It retains ten PUSH instructions, three explicit POPs, two five-byte direct CALLs, LEAVE and plain RET0. Both lower algorithms remain unresolved and require distinct evidence bindings for `4203DF67` and `4203DFB9`.

The first incoming formal is read as a physical DWORD pointer seven times. Each reached load uses the current EBP-relative cell, so earlier writes and aliases can change the pointer used by later stores. The second formal is passed by its cell address without an own-body value read. The source also passes `EBP-1` without a dedicated initialization or read of that byte. The source imposes no typed object or lower signature and uses no host pointer invocation or assumed SDK fallback.

## Current storage and call records

The seven field writes preserve their literal order and widths:

| Current pointer offset | Width | Value on the ordinary initial sequence |
| --- | ---: | --- |
| `18h` | DWORD | current ECX, initially `1` |
| `0` | DWORD | `421655B8h` |
| `350h` | DWORD | current ECX |
| `48h` | DWORD | `424AE380h` |
| `6Ch` | WORD | current CX, normally `43h` |
| `172h` | WORD | current CX |
| `34Ch` | DWORD | memory AND with zero |

Register stores snapshot both source and address descriptors before acquiring either value. WORD stores consume only the low sixteen bits. AND still requires its full checked DWORD read, retains one effective address across read callbacks, and updates logical flags only after its checked write completes. It is not replaced with an unchecked constant assignment. INC preserves CF; the source SUB and logical instructions retain their reached flags.

The first CALL receives three physical pointer words naming locals containing `5`, the address of formal zero, and `5`. After its supplied normal return, the source recomputes locals from current EBP: two `4` values and the addresses of both incoming formal cells. The second CALL receives the source's distinct three-pointer record. Neither call's cleanup is guessed from a C++ signature or the next stack address.

All PUSH and CALL instructions use captured ESP descriptors. Each lower call has one explicit joint for its actual GP/FP/stack effects; opaque completion leaves all six modeled conditions unknown. After the last call, LEAVE copies current EBP into ESP and pops the actual saved EBP, followed by the source RET0 through the checked current return cell. Final EAX and unused FP fields remain lazy. Returned ESP is not substituted for the current LEAVE frame.

## Installed CRT comparison

A compile-only comparison with Windows SDK 10.0.26100.0's UCRT sources supports a structural correspondence with `construct_ptd` in `internal/per_thread_data.cpp`: eight Win32 field offsets, the seven initialization stores and lock IDs 5 then 4 agree. The check compiles exact relevant declarations from `inc/corecrt_internal.h` with public platform headers; the full internal-header attempt is recorded as unavailable because that SDK omits `corecrt_internal_ffs.h`. This does not identify the target's exact CRT/game build, resolve the two pointer immediates as vendor symbols, or replace any unresolved callee or captured-state contract.

## Focused validation

The dedicated suite passes **1,663 software checks**, including 17 uninstrumented positive anchors and two observer anchors. Its separate positive export covers all **54 selected instructions**. The constructed export is the same unique 54-row set, overlaps completely and adds no rows; both raw exports are inspected independently.

Checks cover one baseline at all 16 entry-stack residues, seven current-pointer publications and their alias, both physical lower records, independent returned EBP/ESP frames, low-CX-only availability, the latched memory-AND address, captured PUSH operands, checked write prefixes and missing-input/return failures. The baseline deliberately omits final EAX and the last returned ESP; source query sets verify neither is consumed. A zero-mask condition read distinguishes live unknown flags from a poisoned state in every flag-mask check. Lower callback exceptions retain backing prefixes and poison the coordinated states.

The clean archive also runs the shared FP-state software suite. No original module or native numerical fixture executes. These are conditional own-body contracts, with explicit lower normal-return packets. The getter now offers a [required-source route](NATIVE_MATH_CONTEXT_SOURCE_ADOPTION.md) that enters this body at its actual CALL; its earlier overload retains the explicit unresolved binding. Both lower algorithms, complete reporters, native fault continuation, live bindings and standalone DLL remain unfinished.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_fields_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_fields_native|candidate_native_fp_state)$' --output-on-failure
```

## Standalone second-callee source

The second call's selected `4203DFB9` caller now has a separate
[27-instruction / 78-byte source reconstruction](NATIVE_MATH_CONTEXT_RECORD.md)
and an 847-check private software fixture. Its four lower algorithms remain
unresolved. The field writer still uses its existing explicit unresolved
binding at `4203DE93`; entering the new body from this call is a separate
source-adoption step. The earlier field-writer results above remain their
original run record. The new caller's last returned ESP is required for four
final POPs; the field writer's own unused last returned ESP remains lazy.
The clean LF-archive record-caller and shared FP-state suites pass
**1,226 checks**.
