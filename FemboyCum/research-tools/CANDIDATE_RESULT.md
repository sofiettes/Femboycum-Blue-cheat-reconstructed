# Candidate point-result selection

I reconstructed the ordinary result reducer at `0x4149E790` in
`fc_candidate_result`. It updates summaries and chooses an incumbent point for
one candidate. The [point calculator](POINT_CALCULATION.md) and
[point generators](POINT_CONSTRUCTION.md) also have tested source.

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

The original overload supplies the candidate reference and entry flags
explicitly. Its inputs must be stable, nonoverlapping objects; profile callbacks
must return normally without changing them.

The live-context overload resolves the actual counter, accumulator, candidate
token and entry flags at their native consumption points. Counter increment
precedes accumulator acquisition, so a counter alias can change the next pointer
binding. Group 2/3 points aggregate before acquiring the candidate. Other kinds
can need it for an earlier profile gate. Entry flags are read only at the two
observed policy sites. Missing bindings stop at consumption and retain earlier
writes. These acquisition methods supply live inputs, not selection decisions.

Counter and accumulator views can share other context bytes. Later active,
kind and numeric reads see the actual preceding aggregate stores. Point and
candidate storage remain separate from each other. Both overloads execute the
same reduction policy. FP
requirements are binary32 nearest/even, masked exceptions, gradual underflow
and no reassociation/contraction. Complete NaN-payload/status parity is unproved.

Installed IDA Pro 9.4 corroborated the complete **299-instruction** reducer as
part of the 1,379-row candidate checkpoint. CTest `research.candidate_result`
passed **382 authored checks** under MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`,
including unsupported profile timing, flag/profile priority, wrapped integer
boundaries, NaNs, signed zero and copy boundaries. Live-context regressions
also cover redirected pointer cells, overlapping accumulator stores, lazy entry
reads and partial failures. Tests execute authored code only. The
[final target selector](TARGET_SELECTION.md) also has tested ordinary source.
Complete targeting/firing and gameplay integration remain outstanding; see the
[worker scope](POINT_WORKER.md) for the enclosing calculation.
