# Per-candidate point worker

`fc_point_worker` reconstructs the supported ordinary calculation at
`0x414A5530`. It connects the recovered point generators, calculator, result
reducer, factor calculation and candidate-feedback components. The inline
gates, row selection, point ranking, centroid and summary calculations remain
in source. External effects correspond to actual native dependencies.

The input is one candidate, the reference XYZ, raw timing, incoming worker
scratch and providers for the native inputs and calls. It is a per-candidate
calculation. Overall target selection and firing remain separate work.

## Native preparation dependencies

Separate complete [native first-preparation and selector entries](CANDIDATE_PREPARATION.md#complete-native-first-preparation-and-selector)
now own their 307/71 selected rows, actual CALL/frame/return effects and real
Scale/History/State/bank graph. They preserve current returned GP, physical ESP,
virtual FS0 and full physical scratch pairs. The final-preparation parent,
History and type getter likewise have separate native source entries. These
components do not supply a complete native `414A5530` Worker. The complete
[native Settings entry](CANDIDATE_PREPARATION.md#complete-native-settings) now
owns its 221 selected rows and both real 217-row math calls, with 1,217 Settings
checks. Argument-memory rewrites, current returned state and its actual cleanup
are source-owned. Its runtime instruction/reporting bindings remain explicit.
The separate [condition and member-getter entries](CANDIDATE_NATIVE_LEAVES.md#worker-condition-and-member-getter)
now own all 26/2 selected rows, with a 1,708-check suite. Their known native
callers consume AL and full EAX respectively; current source high bits and
return words remain observable. The ordinary default routes below keep their
existing effects interfaces. Remaining helpers, complete native Worker adoption
and gameplay are unfinished.


## Calculation and publication

The explicit `calculate_candidate_worker_baseline_ordinary` entry point uses
the working package's successful wrapper setup. Its two trace operands are
acquired at `0x414A6B12` and `0x414A7D78` and stored to native locals `158` and
`80`. The PEB guards retain their actual reads and stores with effective hook
inputs. The nested probe receives the same required operand provider through
its real recovered implementation. The raw-reference entry point shares the
calculation policy. See [wrapper scope](WRAPPER_BASELINE.md).

The worker calculates all eleven factors stored at candidate `+20..+48`,
prepares the entry and candidate, and calls the real recovered feedback stage.
The reference token passed to that stage is the original XYZ pointer binding.
Metadata/profile gates, collision probing, movement adjustment and history
tests determine the rows and point paths that follow.

The baseline entry-preparation default now calls the recovered
[history preparation](CANDIDATE_HISTORY.md), including its entry test, state
constructor and matrix processing. `entry_preparation_inputs_413f3ac0` supplies
the actual child frame, shared storage, history effects and state extras.
Runtime operands use the same provider as the worker. Missing inputs fail where
consumed. The raw worker keeps its existing named preparation-effect contract.

The reference prepass calls the point calculator with option 1. Generated
points and the alternate centroid use option 0. Capsule, box, endpoint and
reference-driven generation call the actual reconstructed bodies. Eligible
points reach the real result reducer. The worker preserves its early stops,
spatial comparisons, three-point midpoint and larger-set centroid order.
The final summaries use the actual reduction count and accumulator values;
field names remain opaque where their gameplay meaning is unproved.

Point vectors use the recovered insertion/growth policy and the observed
normal-return release order. An unavailable input or failed external effect
retains the earlier writes. Native exception cleanup is not supplied by this
ordinary source projection.

## Shared scratch and pointer bindings

The incoming `0x208` data bytes are required inputs. Source-owned, trivially
copyable storage has actual vector, counter and accumulator objects at their
native offsets. Its unsigned-byte representation supplies the shared views.
There are no overlaid array objects or delayed copybacks.

The trace at frame `+A0..+F3` and centroid point at `+A0..+EF` share those bytes.
The alternate initialization sets point `+21=0/+22=1` and retains `+27`, which
is frame byte `+C7`. Earlier trace writes and mutations remain visible to the
later calculator. Generated centers instead have `+21=1/+22=0`.

The caller supplies actual x86 tokens for the candidate, frame and reference.
Native address-valued stores use those bindings. Known frame/candidate ranges
resolve directly to their live byte storage. Valid redirected tokens need
matching live vector, trace, candidate, counter or accumulator inputs. Missing
bindings raise an unsupported exception at consumption. Host pointer truncation
and invented zero addresses are not used.

Probe context cells and retained callback views remain live. Later pointer
loads, loop cells and row selectors see the preceding writes. The result
reducer increments the bound counter before loading the accumulator binding,
then resolves candidate and entry inputs at their actual policy sites. Calls
whose additional register results are stored supply those raw results
explicitly, including the retained upper EDX bits after `SETNE DL`.

Every nested point-calculator call also requires its own incoming scratch,
identified by call site and invocation ordinal. That storage is separate from
the worker frame. Stack reuse and its retained gaps cannot be inferred from a
zero-filled or unchanged per-call seed.

## History call frames and current stack bytes

At `0x414A5CFD`, the history call receives the entry in ECX and two full DWORDs
copied from frame `+1C8/+1CC`: elapsed-time bits and the raw option. Only byte
`+1CC` is set to 1, so the option retains its incoming high 24 bits. For an
aligned worker stack `S`, the child uses stack base `S-0x130` and frame pointer
`S-0x10`; its argument cells are the actual outgoing `S-8/S-4` bytes. Its own
`F0` DWORD and retained upper bytes at `F4/BC` remain separate required inputs.

The worker holds the candidate before the entry's `+B4` store, which can alias
frame `+C`, then reads that held candidate's entry at `0x414A5CDB`. The following
four preparation/feedback calls, the `E0/DC` reads, `134` store and `1D` test
keep the held candidate. Later reference-path reads use fresh frame `+C` at
their native sites. The context exposes the same live parent and candidate
bytes to the nested source.

`caller_stack.bind_bytes` supplies the copied outgoing pair while preparation
is active. After return or throw, it requires
`current_caller_stack_bytes(token, count)` for any later negative-window read.
Calls and callee prologues can replace those bytes with return addresses,
registers or new arguments. Their current values are actual ABI inputs;
saved preparation arguments are never reused as a fallback. Views are
reacquired across the phase change. Crossing or outside requests fail, and an
in-window zero extent reads no ABI input. Parent/candidate views remain live
for the containing worker invocation.

## Evidence and supported boundary

Installed IDA Pro 9.4 corroborated 2,604 ordinary worker rows and the six-row
caller thunk against the pinned October 22 core. The proof includes 35 worker
ranges, three switches and the actual generator/calculator/reducer call sites.
Independent instruction reviews cover both halves and the shared-frame reads.
The component tests execute source-built code with supplied native inputs;
the original core and game instructions are not executed.

Strict MSVC x86 validation passes 4,159 worker checks and 4,484 dispatcher
checks. Fixtures
connect the actual factor, construction, geometry, calculator, gate, pose,
transform, candidate-feedback and reducer code on the exercised paths. Scalar
returns and unclosed native dependencies remain explicit supplied effects in
this worker fixture. Separate component suites cover their recovered bodies.
Regressions exercise mutable pointer cells, probe-loop termination, raw EDX,
row/history/minimum rereads, shared trace/centroid bytes, ranking spill order,
partial failures and point/candidate separation at actual consumption.

The default-history fixture runs the real preparation, entry test, state
constructor, matrix processor and angle helper with coherent reused frames.
It checks the full option word, separate child seeds, live argument/frame
aliases, an analytic matrix correction and failures at actual consumed inputs
or calls. A real processor effect changes frame `+C` to distinguish the held
candidate from later fresh reads. A separate real feedback/large-reader case
uses entry `S-8`: at native `0x414A5D15`, its required ABI input supplies return
EIP `0x414A5D1A` and the reference token. The reader's heading inputs and result
distinguish those bytes from the earlier time/option pair. Missing or short ABI
bindings stop at the first read with prior writes retained.

The default [collision probe](POINT_WORKER_PROBE.md) now executes its recovered
138-row body. Its context exposes raw cells and lazy bindings, and each call
requires a separate mutable Ray seed through `probe_ray_scratch(ordinal)`.
Connected fixtures exercise the real probe before the worker's separate outer
trace, including the 18 retained Ray bytes and explicit reuse between calls.

Initialized TLS/cache state, supported profiles and indices, valid pointer and
allocation domains, and the corroborated PEB guard remain explicit requirements.
Native property/convar/query/math/filter providers, unclosed helper bodies,
engine ABI acquisition, initialization alternatives, fault/unwind behavior,
complete FP status and NaN-payload parity remain unfinished. Strict SSE2
nearest/even with masked exceptions and gradual underflow is required. Host
reciprocal estimates run directly; cross-CPU estimate equivalence is unproved.

This component does not replace the portable release's original compiled core.
The [target selector](TARGET_SELECTION.md) has its own supported ordinary
source. The [task dispatcher](CANDIDATE_DISPATCH.md) invokes this actual worker.
Native candidate and pool input acquisition, firing, opponent pose production
and live gameplay integration remain open.
