# Math handler dispatch caller

`dispatch_runtime_math_handler_42041d42_ordinary` reconstructs the local **21-instruction / 54-byte** caller. Both external callee algorithms remain explicit supplied bindings. Its physical entry has one DWORD formal at ESP+4 and a real frame, saved ESI, current stack reads, caller POP and plain RET.

The integer prefix retains two separate cookie reads and the encoded global read. A zero decoded target returns full EAX zero without reading the formal or querying either call binding or FP inputs. A nonzero target pushes the current formal and copies current ESI to ECX before the first call.

| Call site | Length | Acquired target |
| --- | ---: | --- |
| `42041D6C` | 6 bytes | Current DWORD at `42529000`, before the return-stack write |
| `42041D72` | 2 bytes | Current ESI after the first supplied call returns |

Each external call uses one joint coordinator for supplied GP, FP and stack phase captures. Opaque completion invalidates all six modeled condition bits; the contract has no captured-EFLAGS transport. The second call acquires fresh ESI and ESP descriptors after the first return. Source POPs consume current stack bytes; no guessed callee cleanup or cached handler target replaces these operations. Returned EAX remains the current supplied GP value. On the nonzero path, subsequent POPs and RET preserve unknown conditions; the zero path defines its own logical flags. This is a conditional caller reconstruction, not evidence of either callee's algorithm or SDK identity.

## Captured stack inputs

Two additive ABI primitives accept a captured ESP: `push_word_with_captured_esp` and `begin_call_with_captured_esp`. All three PUSH rows and both indirect CALL rows snapshot SP plus their value, base or target descriptors before resolving callbacks. A checked read can change live ESP without substituting a different implicit stack input for that instruction. The XOR and rotate also retain their explicit operand snapshots.

The primitives validate their bounds and lifecycle, then perform the checked DWORD write. CALL reserves record capacity before that write. After it, both primitives recheck liveness and call-registry identity/ordinal before publishing their ESP result; CALL publishes its ticket without further allocation. Reentrant structural changes reject the outer commit. Failed writes preserve completed bytes and explicit callback changes; no temporary ESP restoration or backing-byte rollback is used. Checked storage bookkeeping may itself fail after a completed memory prefix.

Marked-block recovery verifies that the earlier ABI methods, object fields and phase types retain their published bytes. The two edited paths are authored reconstruction source; protected provenance manifests retain their original identities.

## Focused validation

The new suite passes **833 software checks**. A separate observer copy reaches all 21 selected caller rows; the uninstrumented ordinary export is checked against independent literal anchors. Constructed rows overlap those same 21 and add zero rows. Tests cover supplied return phases, target and source aliases, current stack relocation, partial writes, both operand-capture directions, rejected reentrant ticket changes and pre-write allocation failure. The allocator fault is confined to the test executable.

The clean archive also runs the existing ABI and shared FP-state software regressions. No original module or native numerical fixture executes. Rotate semantics follow the [Intel ROR flag rules](https://cdrdv2-public.intel.com/929354/253667-093-sdm-vol-2b.pdf#page=545).

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_handler_dispatch_native_tests fc_candidate_native_abi_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_handler_dispatch_native|candidate_native_abi|candidate_native_fp_state)$' --output-on-failure
```

The complete reporters, unresolved callees, native fault continuation, live bindings and standalone DLL remain unfinished.
