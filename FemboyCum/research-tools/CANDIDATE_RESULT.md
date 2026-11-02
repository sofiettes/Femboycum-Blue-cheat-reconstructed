# Candidate point-result selection

I reconstructed the ordinary result reducer at `0x4149E790` in
`fc_candidate_result`. It updates summaries and chooses an incumbent point for
one candidate. The calculation that produces those point results is still being
reconstructed.

The reducer consumes an opaque `0x50`-byte point, `0x170`-byte candidate and
`0x1C`-byte accumulator. Its counter increments modulo 32 bits first. Profile
reads occur only on the observed branches; index 16 or higher is an explicit
unsupported terminal boundary after the counter write. That outcome must not
be handled as an ordinary rejected point and resumed as if native code returned.

Summary writes preserve the weighted binary32 order
`(point[+3C] * 0.01f) * point[+34] + accumulator[+18]`, raw flag comparisons,
unordered branches and MAXSS operand selection. First selection copies the
point to candidate `+70..+BF` before setting `+C0` to 1. Replacement preserves the
existing active byte and other candidate fields.

The selection chain uses point kinds 2/3, profile bits 4/8, raw point flag bytes,
entry bit 4, signed wrapped differences, unsigned gap magnitudes, a strict float
difference threshold of 5 and later tie breakers. These field meanings remain
opaque; their position in the reducer alone does not establish damage or
hitchance semantics. The caller's point `+20` eligibility gate is separate.

The accumulator's native candidate pointer is an explicit reference here, and
entry flags are supplied separately. Inputs must be stable, nonoverlapping
objects; profile callbacks must return normally without changing them. FP
requirements are binary32 nearest/even, masked exceptions, gradual underflow
and no reassociation/contraction. Complete NaN-payload/status parity is unproved.

Installed IDA Pro 9.4 corroborated the complete **299-instruction** reducer as
part of the 1,379-row candidate checkpoint. CTest `research.candidate_result`
passed **359 authored checks** under MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`,
including unsupported profile timing, flag/profile priority, wrapped integer
boundaries, NaNs, signed zero and copy boundaries. Tests execute authored code
only. Worker calculations, final target selection and gameplay integration
remain outstanding.
