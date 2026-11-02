# Point calculation before candidate reduction

The worker calls `0x4149C740` for each `0x50`-byte point result before checking
byte `+20` and invoking the implemented [result reducer](CANDIDATE_RESULT.md).
The calculator is mapped but has no complete reconstructed implementation yet.
Its connected scalar, ray/trace and transform components have tested ordinary
implementations. The [sample-bank and pose-count components](POINT_SAMPLES_AND_POSES.md)
also have source; live acquisition and calculator integration remain work.

Installed IDA Pro 9.4 corroborated **1,036 rows across 12 slices** from the pinned
October 22 core. The selected ordinary calculator flow has 880 unique,
nonoverlapping instructions, includes both jump tables and reaches RET 12 at
`0x4149DA04`. This coverage assumes initialized TLS/caches, valid pointer paths,
candidate index below 65 and profile index below 16. Opaque alternatives,
initialization, terminal bounds handling and native unwind remain outside it.
No original core or game instructions were executed.

## Proven producer-to-reducer fields

| Point field | Producer in the calculator |
| --- | --- |
| DWORD `+2C` | Result of recovered pose-count helper `0x414B27A0` |
| Byte `+25` | Signed comparison of that result against candidate mode `+D8` |
| Float `+38` | Selected source entry's float `+30`, after trace/geometry selection |
| Float `+3C` | Primary scalar `0x4136DF20`, with conditional `0x41371CA0` adjustment |
| DWORD `+30` | Integer calculation from float `+3C` and candidate DWORD `+50` |
| Byte `+23` | Integer `+30 < 2`, or equality to 2 with secondary gate accepted |
| Float `+34` | Accepted sample count multiplied by exactly `0.78125f` |
| Bytes `+40..+4F` | 128-index accepted-sample bit mask |
| Byte `+20` | Final eligibility publication consumed by the worker |

These are dataflow definitions. Damage, safe-point and hitchance meanings need
their external calculations and inputs proved before becoming source field names.

The initial angular gate can return without clearing existing eligibility.
Fresh-result initialization therefore belongs to the constructor/caller; a
reconstruction must preserve that ownership rather than insert an early reset.
The ray direction also uses its own native order:
`1 / (sqrt((dz*dz + dx*dx) + dy*dy) + 2^-23)`. Reusing the candidate-center
normalization would change this calculation.

Trace/geometry helper `0x414F62C0` can replace point fields `+18/+1C` and supplies
the endpoint. The scalar stage rejects unordered or below-threshold results,
accepts equality, and narrows ST0 to binary32. Its later CVTTSS2SI, wrapped
numerator and signed division feed integer `+30`; nonpositive converted values
select INT_MAX. Those details are mapped, and the connected ordinary scalar
calculation has a tested implementation.

## Sampling and remaining dependencies

Both observed worker callers request the sampling path. It can publish 100
and an all-ones mask when a selected global float compares zero, including the
native unordered equality branch. Otherwise, descriptors select ranges of
precomputed float pairs. Primary and additional-pose trace calls accept sample
indices, and a remaining-range optimization can mark later indices without
individual calls. The resulting percentage is compared against the candidate's
integer threshold before eligibility is published.

The general basis path uses RSQRTPS/RCPPS with refinements. Replacing these with
ordinary sqrt/division has not been validated. Sample-bank initialization and
pair generation now have source with explicit RNG/math inputs. Native trace
inputs, pose data, early-exit arithmetic and terminal bounds behavior still
need calculator integration.

The [ray/trace and transform components](RAY_TRACE_TRANSFORMS.md) now implement
the supported ordinary bodies of `0x414F62C0`, `0x41370710` and `0x41370D00`.
Pose-count helper `0x414B27A0` and optional final adjustment `0x41490890` are
also implemented using real geometry. Actual live inputs/backends,
complete sampling integration and the calculator itself remain unfinished.

## Scalar attenuation and loss checkpoint

A further IDA pass corroborated **1,296 rows**: 701 ordinary rows of scalar
`0x4136DF20`, 431 of connected loss helper `0x41371D00`, and 164 caller/context
join rows. Supplementary IDA-only dispatcher/name evidence identifies `pow`.
The supported ordinary scalar/loss bodies and their connected gate/exit bodies
now have [tested source implementations](POINT_SCALAR_RECONSTRUCTION.md).
Native backends and the complete point calculator remain unfinished.

The scalar loop retains its previous remaining range R and accumulated distance
T. Its selected recurrence subtracts T from R again, traces, then accumulates
`fraction*R` into T. Attenuation uses that accumulated T each pass. The exponent
`T*0.0020000000949949026f` is rounded to binary32 before conversion to double for
`pow`. The returned factor narrows to binary32 before multiplying the scalar D.
A reconstruction must preserve this recurrence and its operation boundaries.

The connected helper handles selected material/exit conditions and thickness
loss. Its squared-distance grouping is `(dy*dy + dz*dz) + dx*dx`; coefficients
include the native binary32 `1/24`, `3.75` and `3`. Selected MAXSS operations
choose their second operand zero on equality or unordered inputs. The updated
scalar is stored before a branch rejects values ordered below 1 or unordered.
Conventional mathematical max or reordered failure handling would change it.

The point caller sets context bytes `+1A=0` and `+1B=1`, selecting the ordinary
route around a larger alternate actor-center branch. External trace/exit and
surface/convar operations, scalar-transform helpers, native `pow` compatibility,
opaque paths and full unwind remain dependencies. No original core or game
instructions were executed, and this static checkpoint adds no gameplay test.
