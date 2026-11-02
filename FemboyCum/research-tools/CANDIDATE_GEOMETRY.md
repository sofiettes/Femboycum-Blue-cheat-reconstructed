# Candidate geometry

I reconstructed the geometry prefix of `0x4149C000` and its two angle helpers
in `fc_candidate_geometry`. It writes an entry token, center, distance, angular
metric and mode into an opaque `0x170`-byte candidate record. The complete
[population body and history/flag helpers](CANDIDATE_POPULATION.md) now have
their own source implementation. Enclosing candidate building/evaluation and
firing integration remain unfinished.

The center is origin plus half the sum of the lower/upper vectors. Distance uses
the native grouping `sqrt((dy*dy + dz*dz) + dx*dx)`. Direction is normalized only
when distance exceeds 1. The angle helper narrows each atan2 result to binary32
before multiplying by the native degrees constant. The metric wraps pitch/yaw
differences, clamps pitch to [-89,89], then combines their squares.

The zero-vector case is intentional: native pitch becomes 90 and yaw becomes 0.
Against a zero view, the clamped metric is **89**, rather than zero. The code
also preserves signed zero, the observed nonfinite-difference reset, operand
selection, and the separate binary32 rounding boundaries.

Only offsets `+4`, `+8/+C/+10`, `+D0/+D4/+D8` are written. Other bytes, including
the history flags, are preserved by this geometry-only entry. The entry address is a 32-bit token
and is never dereferenced. Supply explicit atan2, fmod and binary32 sqrt effects
that return normally. Original CRT equivalence remains unverified; there is no
implicit production math binding.

The supported environment uses round-to-nearest/even, masked exceptions and
gradual underflow, with precise compilation. Ordinary geometry inputs,
intermediates and supplied transcendental results must be finite. The selected
nonfinite comparison rules are retained, without claiming the entire exceptional
CRT domain or floating-status parity.

Installed IDA 9.4 corroborated **1,379 rows across 30 slices** from the pinned
October 22 core, including candidate construction, helpers, dispatch and reduction.
CTest `research.candidate_geometry` passed **390 checks** with MSVC x86
`/W4 /WX /fp:strict /arch:SSE2`. Tests use scripted math and ordinary stdlib
fixtures, check the FP control state, and execute no original code. This is a
geometry component, not a complete candidate scorer or ragebot.
