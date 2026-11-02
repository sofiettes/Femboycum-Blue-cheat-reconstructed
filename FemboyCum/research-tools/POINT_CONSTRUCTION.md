# Point construction and shared worker storage

`fc_point_construction` now implements the four ordinary point generators used
by the mapped candidate worker, plus their insertion/growth and scale policies.
The generators call the real recovered capsule arithmetic where the native
code does. They build independently of Core and the excluded exponent table.

| Native body | Implemented scope | Ordinary rows |
| --- | --- | ---: |
| `0x41478390` | Default point insertion and vector growth | 136 |
| `0x4149ED20` | Point-construction scale policy | 196 |
| `0x414AC630` | Capsule-point generation | 645 |
| `0x41495330` | Transformed-box point generation | 251 |
| `0x4149C450` | Endpoint point generation | 154 |
| `0x41490FA0` | Reference-driven point generation | 404 |

Installed IDA Pro 9.4 corroborated the bodies and their actual worker callers
against the pinned October 22 image. The two private checkpoints contain 1,849
and 650 selected rows, including the existing 493-row capsule dependency and
caller joins. No original core or game instructions were executed.

## Initialization, flags and publication

Every inserted point initializes all `0x50` bytes. The default clears vector
and flag storage, stores `-1` at DWORD `+2C`, INT_MAX at `+30`, binary32 `-1`
at `+34/+38/+3C`, and clears the 128-bit mask. Each generator's first center
sets byte `+21=1`; later points retain `+21=0`. All four generators retain
`+22=0`. Scalar/vector operands, profile selectors and source fields are read
at their actual stages.

The fast insertion path initializes and publishes its slot before later
generator fields. Growth constructs the new point, copies the required ranges,
disposes the old allocation, then publishes begin/end/capacity in native order.
Length, alignment-header and profile failure paths are explicit unsupported
boundaries. A later failed input/call preserves earlier point, vector and
external writes; native exception cleanup is not invented.

The distinct scale helper preserves its profile reads, signed settings,
distance/angle arithmetic, clamps, fallback calls and binary32 return narrowing.
Packed transforms and approximate reciprocal/square-root refinements remain
in their native operation order. Defined-lane analysis checks that consumed
kernel inputs do not depend on invented initial XMM values.

## Geometry dependencies

The public `calculate_point_capsule_fraction_ordinary` entry exposes the same
493-row arithmetic already used by the ray component. Its output fraction and
separate byte are caller-seeded. An early miss can retain both; a zero sphere
fraction can retain the byte, while the selected short-delta path sets it to 1.
Point construction supplies the native fraction-one/byte-zero seeds before
each of its four or six calls.

The reference-driven generator's captured `0x289A6D60` value is a placeholder.
The supplied wrapper patches three immediate cells and their arithmetic spans
from one client-DLL signature. That signature has one executable match in the
pinned installed client: RVA `0x876D60`. Installed IDA corroborates its 459-row
body and three pure math helpers, 762 rows total. All four returns are plain
RET; the earlier caller-only inference of a 12-byte callee pop was incorrect.

`fc_client_capsule_geometry` now implements that matched body and all helpers,
and point construction delegates to it by default. The caller-seeded `0x21`
output bytes contain fraction, endpoint, normal and a separate byte at `+20`.
The padding at `+1C..+1F` remains untouched. Tiny-radius and miss paths preserve
their distinct partial writes, including FLT_MAX or fraction-one behavior.
The generator consumes XYZ at `+4/+8/+C`. No runtime address or native calling-
convention adapter is supplied by this pure source component.

## Live point views

The worker's alternate centroid initialization sets `+21=0/+22=1` and leaves
point byte `+27` untouched. Its backing bytes overlap earlier trace scratch.
Calculator, angular gate, pose count, final policy and result reducer therefore
accept fixed-size point byte views as well as array objects. Both paths use the
same recovered calculations. The view callbacks operate on the actual backing
bytes throughout dependencies and exceptions; they have no array-copy fallback.

Connected fixtures verify intermediate publication, partial writes after a
thrown scalar dependency, retained byte `+27`, the surrounding trace bytes and
the reducer's exact incumbent copy. The complete enclosing worker is separate
work and is not established by these fixtures.

## Validation and remaining work

`research.point_construction` passes 1,487 strict MSVC x86 checks, including
the real two/three-call client geometry path. The client geometry suite passes
4,638 checks using independent analytic cross-sections, partial outputs and
native boundary cases. The expanded ray suite passes 95 checks and calculator
suite 2,462. Tests cover all generators,
default bytes, selector routes, packed cancellation, geometry seams, allocator
branches, live inputs and per-stage failures. Independent review found no
remaining actionable mismatch in these supported bodies.

Native allocation/property/math providers, the enclosing worker, target
selection/firing and live integration remain unfinished. Complete
FP-status/NaN-payload, cross-CPU estimate, native fault/ABI and unwind parity
remain outside the supported contracts. The playable release uses the original
compiled core.
