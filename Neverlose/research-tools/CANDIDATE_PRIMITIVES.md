# Candidate primitive production

The standalone primitive producer now builds the actual 80-byte records used
by the recovered point-ray geometry. It calls the recovered storage-growth and
matrix-column implementations directly. Allocation, fill, copy and disposal
remain actual external calls with live storage contracts.

| Native body | Source entry point | Installed IDA rows |
| --- | --- | ---: |
| `0x41342820` | `grow_candidate_primitive_storage_return_bits_ordinary` | 97 ordinary + 2 terminal error calls |
| `0x41343D00` | `build_candidate_primitive_bank_ordinary` | 481 |
| `0x41575440` | `write_candidate_primitive_column_return_bits_ordinary` | 10 |

The separate growth proof includes 26 actual caller instructions, for 125
matched rows. The bank/column proof includes 21 actual caller instructions,
for 512 matched rows. Installed IDA Pro 9.4 corroborated both against the
October 22 inputs. The bodies and accessed bank constants have no direct
overlap with the package's startup writes.

## Complete native entries

`candidate_primitive_bank_native.cpp` adds explicit complete-entry routes
alongside the existing body projections:

| Entry | Native body | Return cleanup |
| --- | --- | --- |
| `build_candidate_primitive_bank_with_abi_ordinary` | `0x41343D00`, 481 rows | four POPs, RET 16 |
| `grow_candidate_primitive_storage_with_abi_ordinary` | `0x41342820`, 99 rows | four POPs, RET 8 |
| `write_candidate_primitive_column_with_abi_ordinary` | `0x41575440`, 10 rows | plain RET |

Each route validates its issued call and physical entry ESP before the first
callee effect. The bank owns its four saved registers and 0x94-byte frame;
growth owns its four saves and fresh reads of the actual request cell. No typed
argument overlay or caller-provided replacement frame is installed.

Only the four actual CRT calls remain external. They receive the common lazy
primitive-entry context after source argument stores and CALL. Current returned
GP/ESP data drives publication, later scratch access, POPs and RET. An allocator's
actual integer return is installed only after normal opaque completion. Other
unused returned words remain unqueried. Terminal error CALLs retain their real
return-word write before raising an unsupported boundary.

Directional writes need no old destination bytes. Stack/object aliases share
the same storage, including prologue-created descriptors, a CALL word replacing
a source end, output changing saved registers, and publication corrupting the
helper's own RET. The column helper alternates each actual load/store. Its
returned XMM0 is dead in the bank: `0x413442EC` fully overwrites it before the
first following read. No incoming or opaque returned SIMD/condition value is
needed by the proved data-flow paths.

The native suite passes **5,876 checks**. The unchanged body/growth suites retain
6,612 and 3,311 checks with shared numerical oracles. Actual runtime acquisition,
full FP control/status/traps, terminal runtime bodies and native unwinding remain
outside acceptance. The final-preparation parent has not yet adopted these
native entries.

## Growth, copying and publication

Growth uses an 80-byte stride and the native modulo-32 count calculation:
arithmetic shift right by four, then multiplication by `0xCCCCCCCD`. It keeps
the 1.5-times capacity policy, both length guards and the maximum count
`0x03333333`. It does not add a sufficient-capacity shortcut or normalize
descending/misaligned descriptors into valid vectors.

New allocations use alignment 16 through 51 records and 32 from 52 records.
The requested count is reread after allocation. A nonzero extension calls
the actual zero fill using the captured old size, followed by the actual copy
with freshly loaded begin/end. Copy is called even for zero bytes. Disposal
uses the captured copy source and fresh capacity, with its separate alignment
threshold at `0x1000` bytes.

Publication is begin, then a fresh requested-count read, then end and capacity.
The return is the raw capacity-end DWORD. Aliasing the requested cell with a
descriptor field therefore retains the native read/write order. The native
first stack argument is a count DWORD, so the source API receives its live
cell address. The adjacent tag-pointer argument is never read or dereferenced.
It requires no fabricated value or readable tag byte.

The two native nonreturning error-call boundaries raise explicit unsupported
paths. Earlier actual effects and descriptor writes remain visible on failure;
no rollback or native unwind cleanup is supplied.

## Record construction

The producer reads 64-byte source entries containing a matrix, a shape token
at `+30` and an output index at `+34`. The shape supplies a matrix-pool index,
two local XYZ endpoints and a raw radius. Output follows the existing
`PointRayPrimitive` layout:

| Offset | Stored value |
| --- | --- |
| `00..2F` | Three-by-four matrix |
| `30..38` | First XYZ endpoint |
| `3C..44` | Second XYZ endpoint |
| `48` | Raw radius bits |
| `4C` | Output-index DWORD |

Resizing keeps the native unsigned comparisons and signed-shift count
calculations. Shrinking publishes the shorter end without clearing inactive
records. Growth within capacity fills the new range before publishing end;
growth beyond capacity calls the real growth body. Scale is reloaded after
an actual fill or growth, while equal/shrink paths retain the initial value.

The inclusive binary32 interval `0x3F7FFFFE..0x3F800001` selects the unscaled
route. Other values, including unordered scale, take the reciprocal route.
Both routes copy the selected input matrix before composing it with the
source-entry matrix. Row-specific SSE multiplication/addition grouping is
retained, including the different third-row and endpoint groupings.

The reciprocal route computes `1/scale`, adjusts translation around the live
reference XYZ, calls the real column writer, then scales the nine remaining
matrix coefficients. Radius bits are copied unchanged. Ordered positive and
unordered radius transform the endpoints; ordered nonpositive radius copies
the local endpoints directly. Fresh shape/radius/index reads retain aliases
with earlier output writes.

Loop behavior also stays distinct: the unscaled route retains its captured
destination descriptor and source end. The reciprocal route keeps end in live
scratch and reloads the destination argument on its backedge. The column
writer captures column, matrix and vector arguments, then alternates each XYZ
read with its corresponding store. It does not snapshot the whole vector.

## Storage, frame and validation limits

All descriptors, arguments, matrix/shape/reference data and working bytes use
the same exact raw-token storage bindings. Overlapping ranges resolve to the
same live bytes. The bank requires its actual post-prologue stack base: local
bytes `0..93`, argument DWORDs `A8/AC/B0/B4`, and outgoing cells `-C..-1` stay
live through nested calls. Only native stores initialize scratch; there is no
globally zeroed frame or delayed copyback. The growth call passes the actual
request cell and the unused token pointing at local byte `+3`.

Native `MOVAPS` token alignment is checked when consumed, independently of
host backing-span alignment. Missing/short storage and later call failures
retain the writes already performed. A lane-definedness pass covers the full
bank body; no incoming XMM seed is needed for its consumed or stored lanes.
This does not define unrelated incoming frame bytes or native saved registers.

Strict MSVC x86 validation passes **3,311 growth checks** and **6,612 bank
checks**. Cases cover independent vector/record oracles, exact thresholds,
rounding cancellation, both scale paths, exceptional operands, real nested
growth, descriptor/frame/output aliases, sequential column writes, wrapping
counts, lazy reads and partial actual-call failures. Compiled project inputs
are pinned before and after the isolated builds. Tests execute authored source.

The ordinary body projections require their supplied post-prologue frames;
CPU prologue and control-stack bytes remain outside those projections. The
complete native entries above own those effects.

The FP domain is SSE2 nearest/even with masked exceptions, gradual underflow
and no reassociation or contraction. Complete FP status/NaN-payload identity,
allocator/CRT bodies, faults, SEH/unwind and live native input acquisition
remain outside both routes.

The worker's later candidate-preparation call at `0x41478530` still has an
explicit external callee contract. Its defaults are not yet connected to this
producer. Full firing/resolver/anti-aim behavior and in-game acceptance remain
unfinished. The playable release still uses the unchanged original core.
