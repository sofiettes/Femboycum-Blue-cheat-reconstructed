# Point calculation before candidate reduction

The supported ordinary body of `0x4149C740` now has a source implementation in
`point_calculator.cpp`. It includes both option paths, source metadata selection,
real ray geometry, scalar-context setup, the inline SIMD basis, all eleven sample
groups, the 128-bit acceptance mask and the final policy/counter tail. The
[worker](POINT_WORKER.md)
checks point byte `+20` before invoking the [result reducer](CANDIDATE_RESULT.md).

Installed IDA Pro 9.4 corroborated 1,036 rows across 12 slices, including the
complete selected 880-instruction ordinary calculator flow. Its supported scope
requires initialized TLS/caches, valid defined input objects, candidate index
below 65 and profile index below 16. Native initializer, opaque, fault, terminal
and unwind paths remain explicit unsupported boundaries. No original core or
game instructions were executed.

The x86 suite passes 2,462 authored checks. Its connected fixture calls the real
reconstructed angular/secondary gates, scale getter, pose counter, ray geometry,
scalar, transform and final policy. It supplies authored property, trace, math,
filter and cache inputs. This establishes controller integration under those
inputs; native input acquisition and live gameplay remain unfinished.

Fixed-size [live point views](POINT_CONSTRUCTION.md) now preserve the worker's
shared trace/centroid bytes through the actual gates, calculator, policy and
reducer. Tests verify immediate callback visibility, retained byte `+27`,
surrounding storage and partial writes when a dependency throws.

## Point fields produced

| Point field | Producer |
| --- | --- |
| DWORD `+2C` | Pose-count helper `0x414B27A0` |
| Byte `+25` | Signed comparison of that count against candidate `+D8` |
| Float `+38` | Selected source row's float `+30`, after geometry selection |
| Float `+3C` | Scalar `0x4136DF20`, with conditional `0x41371CA0` adjustment |
| DWORD `+30` | Wrapped integer numerator and signed division using `+3C` and candidate `+50` |
| Byte `+23` | Integer `+30 < 2`, or equality to 2 with secondary gate accepted |
| Float `+34` | Accepted sample count multiplied by `0.78125f`, or the bypass value 100 |
| Bytes `+40..+4F` | 128-index accepted-sample mask |
| Byte `+20` | Eligibility publication consumed by the worker |

These names describe dataflow. Broader gameplay field names still need the
enclosing target/command logic. The initial angular gate returns without
clearing existing eligibility. The calculator also preserves existing mask and
counter bytes until an actual write; fresh-point initialization belongs to its
caller.

## Metadata, ray and scalar stages

Metadata traversal retains the native signed bounds and relative offsets.
Selected failed bounds substitute null tokens; consuming an undefined token
raises unsupported at that read, preserving earlier writes. Geometry can replace
point `+18/+1C`, which triggers the corresponding source-row lookup.

The initial direction uses `1 / (sqrt((dz*dz + dx*dx) + dy*dy) + 2^-23)`.
The second normalization keeps its separate operand order, including the
reciprocal-times-Z multiplication. Ray construction and swept flags retain
ordered comparison semantics. The actual
[box/capsule implementation](RAY_TRACE_TRANSFORMS.md) supplies the selected
fraction and endpoint.

The scalar context has explicit incoming scratch. Native gaps `+1D..+1F`,
`+68..+6F` and `+80..+87` retain their input bytes; only the observed writes are
overlaid. The target option stores one byte equal to 1, retaining its upper
three bytes. The public API requires those seeds and has no inferred zero
default.

The accepted scalar must compare ordered and at least the saved minimum. Its
CVTTSS2SI result selects a wrapped numerator and signed division when positive;
other results store INT_MAX. The two transform calls use their distinct saved
kind/parameter inputs. See the
[connected scalar/loss/gate/exit implementation](POINT_SCALAR_RECONSTRUCTION.md).

## Sampling and final publication

A nonzero option publishes eligibility after scalar acceptance and leaves
sampling fields and the final counter tail untouched. The sampled path marks
candidate `+1B`. A zero or unordered adjustment float publishes 100 and an
all-ones mask, bypassing the candidate percentage comparison.

The remaining path uses literal RSQRTPS/RCPPS refinement operations, their
packed lanes and constants. It consumes eleven supplied group descriptors and
live sample pairs. Primary and required additional poses use real geometry;
the same scratch fraction is retained/reset at the native stages. Successful
indices set bits, failed attempts affect the raw signed budget, and an accepted
single-kind group can mark the remaining range without individual ray calls.
The optimization retains its separate live end reads and terminal boundaries.
The percentage is stored before its signed threshold comparison.

The optional [final policy](POINT_SAMPLES_AND_POSES.md) receives the actual live
point, candidate-pointer slot, result/ray scratch and scalar/vector references.
Eligibility is then stored before context lookup. Selected kinds 1, 3, 6 and 7
write the current counter to context `+54/+58/+60/+5C`, respectively. Other kinds
preserve those counter fields. Failures and exceptions retain preceding writes.

## Angular, secondary and scale helpers

`point_calculation_gates.cpp` implements the 66-instruction initial gate and
25-instruction secondary gate. Signed settings above 179 bypass vector/view
reads. The angular gate keeps its own normalization and rejects only an ordered
metric above the converted setting. Finite supported helper inputs use the
recovered direction-angle and metric functions. Exceptional helper/CRT inputs
require explicit outputs from the named native helper providers or raise
unsupported; the finite-domain dispatch is an implementation boundary, not a
newly attributed native branch. Zero direction with zero view retains metric 89.

The secondary gate preserves raw selector-byte CMP/SBB selection, both signed
count reads and the later lazy flag/shared-value comparison. Its suite passes
1,789 checks, including the selector-bank memory overlap.

`point_scale.cpp` implements the 64-row initialized ordinary `0x413F77E0` path.
Zero actor state selects the scale property directly. Otherwise nullable
metadata pointers and metadata kind `+9C==1` select that property; other defined
paths return 1. Its observed FLD DWORD/FSTP DWORD return quiets signaling NaNs.
The 75-check body fixture includes authored x87 return probes.

`point_scale_fstp32_with_abi_ordinary` adds the complete selected native entry.
It derives its aligned stack frame from the physical issued call, saves/restores
all four source registers and virtual FS0, and acquires each reached FS:[2C]
TLS-array word independently. The raw MOVSS spill precedes signaling-NaN
quieting at FLD. Native EAX retains the restored chain-head DWORD; the C++ return
is auxiliary observed caller-FSTP32 data. The 511-check native suite covers all
16 stack alignments, signed epochs, nullable metadata, frame/CALL aliases and
directional failure prefixes. Its FP projection requires an available x87 slot
and masked nearest/even gradual arithmetic; full status/traps, cold initializers,
unwind and other ST0 consumers remain outside acceptance.

## Remaining work

Native property/cache providers, matching RNG/math behavior, filter lifetimes,
live interface acquisition and complete FP-status/fault/unwind parity remain
open. Main candidate building, task-pool backends, targeting
integration and firing commands also remain unfinished, as do the complete
resolver and anti-aim owner. The playable release continues to use the original
compiled core.
