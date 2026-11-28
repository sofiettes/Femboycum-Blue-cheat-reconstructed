# Point sample bank and pose counting

Three more dependencies of the [point calculator](POINT_CALCULATION.md) have
source implementations. They build independently of Core and the excluded
exponent table. This is ordinary controller recovery with explicit native
dependencies, not a completed ragebot or a live gameplay result.

| Component | Recovered scope |
| --- | --- |
| `fc_point_pose_count` | Complete ordinary `0x414B27A0`, connected to the real box/capsule ray implementation |
| `fc_point_sample_bank` | Ordinary bank initializer `0x412A6C90`, pair calculation `0x41304340`, and both 128-pair writer loops |
| `fc_point_policy_adjust` | Complete ordinary final adjustment `0x41490890`, using real ray geometry |

## Pose counting

The helper can return raw candidate `+D8` from its entry flags. The other path
calls `0x413F77E0`, then reads the current count, referenced-entry token and
candidate index. An unsigned index outside 0..64 is unsupported. A signed
nonpositive count returns 1. Positive counts start at 1, skip the pose selected
by candidate `+DC`, and add each actual ray-test Boolean modulo 32 bits.

Every tested pose gets fresh result scratch with fraction 1. Thresholds and
point mode are read at their native stages. Geometry uses
`test_point_ray_ordinary`, including its real box/capsule arithmetic. The
acquisition interface supplies entry and primitive views, never a successful
intersection result. Scale-dependent origin reads remain lazy.

The caller owns point DWORD `+2C` and byte `+25`; this helper writes neither.
Installed IDA Pro 9.4 corroborated 93 ordinary instructions and 13 caller rows.
The x86 fixture passes 138 authored checks.

## Sample generation

The initializer queries a native mode, compares its normalized value with the
raw cached byte, and queries again when they differ. A matching mode and any
nonzero initialized byte return without regenerating rows. Regeneration sets
the initialized byte before making calls, then seeds each of 256 rows with
values 1 through 256. A later failed call retains that flag and partial rows.

Each 24-byte row contains two radial values and four angle-derived values. The
first angle return is stored directly as binary64. The second angle is stored
as binary32 and widened before its two math calls. Mode changes the order of
the second radial and angle calls. Substituting one common precision or RNG
order would change the initialized bank.

`0x41304340` saves both radial cells before any actor/property/power calls. Tag
`0x1C` with an ordered property below 3 replaces each radius with
`1 - pow(radius, (3 - property)^2)`. The subtraction and square round as
binary32 before the exponent is widened; each power return narrows separately.
Equality, greater values and unordered properties bypass that transformation.
The four angle-derived cells and current parameter `+E4` are read afterward.
The two output components retain the native multiplication and addition order.

The two writer loops acquire a supplied seed index, current actor and saved
parameter for each of 128 samples, invoke that real pair calculation, then
publish its two words. Seed ordering stays an explicit input. Sequential seed
indices and a guessed static bank are not defaults.

Installed IDA corroborated 112 initializer rows, 87 pair-calculation rows and
both writer slices. The source fixture covers cache bytes, call order, mixed
angle precision, partial writes, special-property branches, fresh and saved
inputs, nonsequential seed selection and a connected initializer-to-writer run.
It does not execute the original core, RNG or game.
The strict x86 suite passes 6,446 fixture assertions, including its repeated
per-call bounds and ordering checks across regenerated banks.

## Final point adjustment

The final helper uses four distinct descriptors at candidate
`+13C/+148/+154/+160`. These are separate from the pose descriptors starting
at `+F8`. Depending on the actual timing/control/kind gates, it either tests
the four banks directly or qualifies them with at most 32 samples at indices
0, 4, 8, through 124. Empty descriptors count as accepted. The sample path
preserves the approximate reciprocal/square-root basis and raw signed
qualification budget; it does not clamp the requested count.

Each accepted bank increments point DWORD `+28` modulo 32 bits. This helper
does not set point flags `+21/+22` or write candidate fields. Ray scratch and
fraction writes remain visible after an unsupported input or thrown acquisition.
The caller's saved index and live reference aliases retain their native roles.
Its x86 fixture passes 1,766 checks against authored inputs and real geometry.

## Remaining dependencies

Native RNG, mode query, two math callees, property acquisition and historical
power behavior remain named effects. Their return contracts preserve each
observed ST0 narrowing without claiming a replacement backend is identical.
The live cache/table providers, enclosing aim/fire owner, opaque/TLS setup,
native exception handling and full FP-status parity remain unfinished.

The [ordinary point calculator](POINT_CALCULATION.md) now has a connected source
fixture. Native input acquisition, resolver pose construction, target selection
and firing integration remain unfinished. The playable release still uses the
original compiled core.
