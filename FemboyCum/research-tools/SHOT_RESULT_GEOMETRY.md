# Shot-result geometry predicate

I reconstructed the complete predicate at `0x414C02F0` in
`fc_shot_result_geometry`. The result classifier calls it with a shot point and
two impact triples. Its Boolean result alone does not establish a miss reason.

With point P and impacts A/B, the direction is A-B. The body scales that direction
by `4096 / (length(A-B) + 2^-23)`, obtains its length and normalizes it with the
native zero-length fallback. It projects P-A onto the resulting direction.
Unordered or negative projection selects negative distance from A; projection
beyond the scaled length selects negative distance from the scaled endpoint.
Other projections select positive perpendicular distance. The final condition
is strictly `1 < distance < FLT_MAX`.

Direction therefore extends from A away from B. The implementation preserves
that orientation, both distinct squared-length groupings, dot-product order,
binary32 rounding, unordered branches and signed outside distances. SSE
arithmetic and SQRTSS supply the calculation directly, without CRT bindings.

The supported FP controls are nearest/even, masked exceptions and gradual
underflow. The component leaves control bits alone; arithmetic may set status
flags. Boolean NaN/zero-length behavior is covered, while complete floating
status and NaN-payload parity remain unproved.

Installed IDA Pro 9.4 corroborated all **117 instructions**, within the separate
3,316-row classifier checkpoint from the pinned October 22 core. CTest
`research.shot_result_geometry` passed **273 authored checks** with MSVC x86
`/W4 /WX /fp:strict /arch:SSE2`. It covers strict boundaries, endpoints, direction reversal, degenerate geometry,
overflow/underflow, nonfinite inputs and a finite rounding counterexample across
the distance-one boundary. It executes authored code only. Classifier replay,
trace dependencies and downstream target-feedback consumers remain unfinished.
