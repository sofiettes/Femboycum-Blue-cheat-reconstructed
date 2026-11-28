# Worker collision probe

`fc_point_worker_probe` implements the complete supported ordinary 138-row
helper at `0x414B3FC0`. The worker's default probe now delegates to this real
body. Inline Ray construction, raw flags, pointer reads and the environment
guard remain in source. The actual engine virtual-14 trace is an effect.

## Ray construction and native inputs

The helper consumes live context tokens for lower/upper bounds, filter and
trace output. Only the option's low byte is tested. Its zero path does not
acquire either bound. The hull path reads upper XY before lower XY, constructs
the actual half extents/offset and uses fixed Z extent 4, start shift +4 and
offset -4. Bound Z is unused. The squared-length grouping and unordered
SETNE/SETB decisions are retained.

Filter/output tokens are read only after the five environment DWORDs sum to
`0x20` (32 decimal). The actual trace receives mask `0x0201400B`. Its captured
receiver is joined through the October 22 wrapper's signature-patch cell and
NOP spans to `EngineTraceClient004`; no live absolute address or discovery
operation is supplied. After trace, context `+C` is reread and returned raw.

The helper owns no trace-output initialization. Its trace effect supplies the
actual output writes, which remain visible on exceptions. Valid byte aliases
preserve the native read/store order.

## Separate mutable scratch

Every invocation requires a supplied `0x48`-byte `ProbeRayBytes` working array.
Source overlays 54 bytes and retains 18 incoming bytes: `+C..+F`, `+1C..+1F`,
`+2C..+2F`, `+3C..+3F` and `+46..+47`. These padding bytes are not inferred to be
zero. Earlier working-Ray stores remain visible when a later input or trace
fails.

The worker context carries the helper invocation ordinal and live bindings.
Its default delegate requests `probe_ray_scratch(ordinal)` only when that
delegate is used. The provider supplies mutable storage and any actual reuse
between invocations. This helper frame is separate from both worker incoming
scratch and nested point-calculator scratch.

## Validation and remaining work

The explicit baseline entry point consumes the actual `EngineTraceClient004`
instruction operand at `0x414B418D` after the retained PEB guard and before
context filter/output reads. The wrapper removes the following arithmetic
fold. Raw-reference and baseline entry points share all Ray construction and
return policy; missing runtime operands fail at consumption with prior writes
intact. Successful wrapper hooks and resolution are source-bound requirements.

Installed IDA Pro 9.4 corroborated 138 ordinary rows, three valid-cookie helper
rows and 21 exact worker caller/context rows. The full selected CFG closes
under explicit environment/cookie requirements. The wrapper/interface join
also corroborates the existing pinned engine slot-14 proof.

The standalone strict MSVC x86 suite passes 2,282 checks. Tests cover both
options, ignored high option bytes, every padding byte, finite coordinate
oracles, operand grouping, nonfinite/raw flag behavior, lazy bindings, supplied
byte aliases, fresh returned context, wrapped guards and failure prefixes.
Independent source and fixture reviews are clear.

The expanded worker suite passes 3,841 checks. Its connected default path
executes the real helper, separate outer trace, prepass, calculator/reducer and
summaries. Regressions distinguish separate Ray seeds, explicit reuse, live
context changes and partial writes on unavailable seeds/bindings or trace
failure. Engine trace returns remain supplied fixture inputs. No original
core/game code was executed.

Live trace acquisition/physics, native cookie corruption, private stack ABI,
fault/SEH/unwind and complete FP-status/NaN-payload parity remain unfinished.
This does not replace the portable release's original core.
