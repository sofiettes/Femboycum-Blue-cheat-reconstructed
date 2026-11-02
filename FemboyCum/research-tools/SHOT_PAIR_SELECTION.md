# Replayed shot-pair selection

The classifier's pair-selection policy at `0x414BAD30` is implemented in
`fc_shot_pair_selection`. Snapshot application, environment checks and ray traces
are explicit effects. Their native backend and complete classifier integration
remain unfinished.

Bit `0x20` in shot flags enables ordered choices `(0,0)`, `(1,0)`, `(2,0)`,
optionally `(3,0)` under bit `0x80`, then `(0,1)` under bit `0x40`. The policy
constructs an extension from the initial impact/origin, applies each choice,
rereads impact/origin fields, builds a ray and checks the environment before
tracing. The supplied effects can mutate those fields; the initial extension
stays fixed while later reads observe the mutations.

Only traces whose entity matches the expected entity enter distance selection.
Ordered distance greater than or equal to the current best is skipped. An
improving distance ordered above `0.1f` additionally requires a matching auxiliary
word. Unordered comparisons follow the native branches; a generic finite-input
filter would change them. The best starts at float bits `0x40800002`.

Every accepted choice writes the auxiliary caller output immediately. Successful
completion writes distance, then result `{0, selected_index}`. No selection
writes `{INT_MAX, INT_MAX}` while preserving distance. Failure or an unsupported
environment preserves earlier writes and leaves final result/distance untouched.
This projection adds no target restoration or unproved native unwind behavior.

The ray's swept byte uses ordered nonzero length. MSVC's `_mm_ucomineq_ss`
includes unordered results, so the implementation explicitly combines ordered
and nonzero masks. Squared-length grouping, separate binary32 rounding and raw
input bits are preserved. Supported controls are nearest/even, masked exceptions
and gradual underflow. Full FP status/NaN-payload parity remains unverified.

Installed IDA Pro 9.4 corroborated **267 rows**: the 220-row ordinary policy and
47 caller/feedback-store rows from the pinned October 22 core. The caller copies
the selected result into shot `+F190/+F194/+F199`, then into the target sequence
entry's `+28/+2C/+30`. The selected pair index is an opaque native choice, not an
independently established angle or resolver category. Tests execute authored
effects and arithmetic; no original core or game instructions are executed.

CTest `research.shot_pair_selection` passed **2,857 authored checks** with MSVC
x86 `/W4 /WX /fp:strict /arch:SSE2`. Cases cover all low flag bytes, choice order,
fifth-choice selection, distance/match boundaries, NaNs, replay/trace mutations,
control preservation and failures after accepted choices. Two finite regression
cases distinguish native squared-length grouping from reassociation.
