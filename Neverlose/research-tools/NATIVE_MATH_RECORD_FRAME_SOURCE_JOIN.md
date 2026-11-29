# Required record/frame source connection

The additive `apply_runtime_math_context_record_4203dfb9_ordinary` overload
connects the record caller's actual `4203DFC0` CALL5 to ordinary
`apply_runtime_math_exception_frame_41e02a10_ordinary`. The call-free child
owns its checked RET0; the parent then continues with that child's actual
current CPU, FP, condition, storage and modeled FS0 state.

The connection composes the existing **27-instruction / 78-byte** parent and
**21-instruction / 69-byte** child: a disjoint static union of **48 instructions /
147 bytes**. It introduces no new original instruction selection. The parent
still owns its four CALL5 sites and final LEAVE/RET12; the child owns its RET0.

## Explicit source ownership and compatibility

`RuntimeMathContextRecordFrameSourceNativeComponents` contains one nonnullable
`RuntimeMathContextRecordNativeUnresolvedCallBindings& remaining_calls`.
Passing this component to the new overload explicitly selects first-child
source ownership. The existing overload accepting the unresolved binding
directly retains its four-callback contract and earlier standalone evidence.
Its old signature and source cases are preserved by the additive change.

```cpp
RuntimeMathContextRecordFrameSourceNativeComponents components{remaining_calls};
apply_runtime_math_context_record_4203dfb9_ordinary(
    entered_call, cpu, fp, conditions, components);
```

The real captured-ESP CALL5 first publishes `4203DFC5` and issues the child
boundary. The required route then enters frame source before constructing
any whole-first-child opaque coordinator. No unresolved first-child callback,
supplied post-frame GP/stack/FP packet, guessed saved frame or synthetic call
is used. The remaining calls preserve their existing explicit evidence path:

| Parent CALL | Remaining unresolved callee | Physical return |
| --- | --- | --- |
| `4203DFCA` | `4202A185` | `4203DFCF` |
| `4203DFE2` | `4203DDB6` | `4203DFE7` |
| `4203DFF0` | `4203E007` | `4203DFF5` |

Call identities come from actual issued boundaries. The frame child consumes
the next ordinal relative to the enclosing call; the three remaining calls
follow it. There is no absolute phase1 convention or first-child returned
packet. The standalone [record-slot](NATIVE_MATH_RECORD_SLOT.md) and
[context-link](NATIVE_MATH_CONTEXT_LINK.md) sources are separate results;
this route does not adopt them. The latter retains its 3,525-check standalone
result and three unresolved lower algorithms. The last callee is unresolved
here as well.

## Actual frame and ordered backing effects

For the unredirected fixture, let S be record entry ESP. The parent PUSHes
`8` and `422381E0h`; the actual first CALL therefore enters the child at
H=S-0Ch with reservation N=8. The child's instructions establish EBP=H+8=S-4
and leave post-RET ESP=H-18h-N=S-2Ch, using modulo32 arithmetic. Production
source evaluates current operands at every instruction; these formulas are
independently derived fixture expectations.

The child's copied `4203DFC5` return at S-30h is consumed by its real RET0.
The parent's following memory PUSH legitimately reuses that same cell, then
the next CALL publishes `4203DFCF` at S-34h. Historical source publications
are checked separately from later source reuse and supplied return imports;
a previously correct word need not survive a real later overwrite.

The helper consumes genuine current saved EBP/EBX/ESI/EDI, the old modeled FS0
and current cookie DWORD. It establishes the actual frame and FS0 chain.
The parent reads its following formal from that current frame, with no
post-frame provider acquisition. Later opaque completions supply only their
reached explicit current data. The parent still needs the final returned ESP
for its four POPs, then current EBP/saved cell for LEAVE and the actual RET12.
Final EAX and unused FP fields stay lazy in the baseline.

The call-free child preserves known FP data and its actual logical flags
into the first remaining callback. A constructed known-control-word sentinel
checks that preservation without acquiring any FP provider input. Subsequent
normal opaque calls retain their usual GP/stack/FP invalidation and live
unknown conditions. The existing modeled FS0 getter gains no broader cache,
reentry or owner-lifetime guarantee; same-provider reentry or mutation and
owner destruction during that provider callback remain outside its profile.

## Measured integration evidence and failure state

The focused fixture passes **5,087 software checks**, including **17
uninstrumented positive anchors and two separate observer anchors**. Sixteen
baseline entry residues and one redirected return profile cover the ordinary
route. Four raw coverage files are independently parsed: positive parent27
and child21 are disjoint and reach all **48** composed rows; constructed
parent22 and child21 are overlapping subsets and add no rows. Static coverage
is not substituted for these measured component exports.

Checks retain actual child CALL/RET ownership, copied-return reuse, current
frames and modeled FS0, ordered source/import/lower effects, genuine absent
inputs, full write prefixes and sparse packets for only three remaining
callees. Missing returned EBP after the first remaining opaque call requires
exact ESP-then-EBP queries and only the preceding POP span; rejection occurs
before any AND span or stale source-frame fallback.

A parent CALL-prefix failure retains the current parent and registers no
child. A child input, store-prefix or wrong copied-return failure retains the
actual current child, its committed bytes and live CPU/FP/conditions. It
invents neither a parent continuation nor opaque poison. After a normal
remaining return, parent input failures retain their reached live state.
Dedicated remaining-lower throws preserve backing effects and poison the
coordinated CPU/FP/condition state; poison probes must reject without querying
unavailable providers. Zero-mask condition reads and FP snapshots distinguish
live unknown state from poison.

No original module or native numerical fixture executes in this integration
run. The retained [legacy record847](NATIVE_MATH_CONTEXT_RECORD.md) and
[standalone frame2,297](NATIVE_MATH_EXCEPTION_FRAME.md) suites remain separate
historical results.

The clean LF archive passes **8,610 checks across four suites**:
5,087 integration + 847 legacy record + 2,297 standalone frame +
379 shared FP-state checks.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_record_frame_source_join_tests fc_runtime_math_context_record_native_tests fc_runtime_math_exception_frame_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_record_frame_source_join|runtime_math_context_record_native|runtime_math_exception_frame_native|candidate_native_fp_state)$' --output-on-failure
```

The three remaining lower algorithms, the field writer's ownership of the
record caller, complete reporters, native fault continuation, live bindings
and the standalone DLL remain unfinished. This source connection does not
establish original-runtime parity or a complete usable DLL.
