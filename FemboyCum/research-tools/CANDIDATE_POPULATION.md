# Candidate population and flag helpers

`fc_candidate_population` implements the complete 252-row population body at
`0x4149C000`, the 12-row fast gate at `0x413F6DB0`, and the 120-row supported
ordinary window helper at `0x41400BF0`. Geometry and the entire inline
history/window/flag policy remain in source. Actual property, convar, condition,
fallback and context-lookup inputs are explicit dependencies.

## Geometry and retained fields

Population stores the entry pointer first, then the raw entry-bit-dependent
value at candidate `+D8`. It publishes the center at `+8/+C/+10` before reading
the live reference, distance at `+D0` before the direction helper, and the
angular metric at `+D4` afterward. The strict SSE operation order matches the
native body. The existing direction/metric implementations run for their
supported finite inputs; named exceptional helper outputs remain explicit.
View XY is acquired after the direction helper. Unused roll is not read.

The actual fast gate queries its nullable convar and global in native order.
A true fast branch sets bytes `+14/+15=1` and `+16=0`. The other branch chooses
an interval through the actual condition/count/history gates and invokes the
real window helper. Signed comparisons, wrapped subtraction, CVTT conversion
and packed signed extrema retain their native behavior.

Eight history DWORDs are acquired as two four-DWORD loads, followed by the
scalar remainder. Threshold cell `0x42504F1C` is also history DWORD 16 at base
`0x42504EDC`; it is one shared cell. The implementation preserves the exact
constants 0.078125, 0.5 and 0.2 and the original/doubled interval choices.

## Window and later flags

The window helper reads the supplied A DWORD before its actual virtual-30 call
and the B DWORD afterward, only when a byte output is requested. It makes no
direct DWORD store through either pointer. Population passes its local B and A copies in that
order. The byte output reaches candidate `+15` before the helper returns its
Boolean for `+14`.

The helper reevaluates its own fast gate. Its ordinary continuation preserves
the saved first interval, fresh later interval, clamp/select operand order,
signed CVTT/CVTDQ behavior and unordered byte/Boolean branches. Null A uses the
actual fallback call; null B's global selection is lazy. The corroborated
environment sum is `0x20` (32 decimal). A failed guard raises unsupported with
earlier writes retained.

The shared live-window overload projects the native argument cells and four
scratch DWORDs through supplied storage bindings. It captures the output
pointer once, acquires A/B lazily, reads time after the virtual call and reads
the window at the final comparison. Interval, converted A, virtual result and
guard/receiver stores retain their observed offsets and order. The final
calculation rereads saved interval and A after the byte output, so valid output
aliases affect those values and the final window. Time retains its earlier
register value. The host-pointer wrapper delegates this same algorithm with
its stable by-value inputs and private scratch.

The explicit baseline entry points use the same window/population algorithm
with a required wrapper operand binding. Successful October 22 setup replaces
immediate cell `0x41400CDE` with the actual `sv_maxunlag` object and removes
the following fold. The baseline window acquires that operand after converted
A is saved, then publishes its runtime value to scratch `C` before the virtual
call. Its PEB provider supplies the effective result of the wrapper's fake-page
hook. The remaining sum guard is retained. Missing bindings fail at consumption
with the preceding stores intact; fast paths acquire no unused operand.
The earlier raw-image entry points remain available as explicit references.

Afterward, byte `+16` rereads bit 4 from the captured original entry. The final
context lookup uses a fresh candidate index, and its nonnull result gates a
fresh candidate entry-pointer read. Only the observed true path sets `+17=1`;
every false path retains the incoming raw byte.

## Validation and remaining work

Installed IDA Pro 9.4 corroborated all 384 body/helper rows plus 12 caller rows,
396 unique rows total. The selected CFGs have no unknown exits or overlapping
decodes. Independent review checked all bodies, contracts and final fixtures.

The strict MSVC x86 suite passes 5,591 checks, including all 256 retained `+17`
values, geometry/read-order aliases, fast/window matrices, saved-A/fresh-B
mutation, null/lazy inputs, history quad/tail extrema, signed/wrapped timing,
NaNs, clamp/CVTT behavior and partial failures. Tests execute authored source.
The live-storage expansion adds raw argument/scratch aliases, captured output
identity, shared A/B pointees, lazy input timing and exact failure prefixes.
It reuses the unchanged installed-IDA proof rather than claiming new native
instruction coverage.
Baseline fixtures also check runtime operand identity, surviving scratch
publication, actual-call mutations, missing-input prefixes and lazy fast/guard
paths. The source-bound patch audit accounts for all eight affected raw rows;
no selected inline wrapper change affects the population or fast-gate bodies.

Native convar/property/condition/lookup acquisition, exceptional math bindings,
initialization/opaque alternatives, native ABI/fault/unwind, complete FP status
and cross-CRT transcendental identity remain unfinished. The enclosing
candidate builder/evaluator, native pool and aim/fire path still need integration.
The portable release continues to use the original compiled core.
