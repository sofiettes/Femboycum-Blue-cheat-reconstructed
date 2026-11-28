# Candidate storage and ownership

`fc_candidate_storage` implements seven complete supported ownership bodies
used by the candidate builder. They call each other directly. Raw byte bindings
provide live storage; only the actual allocation, copy and deallocation calls
remain external effects.

| Native body | Implemented scope | IDA rows |
| --- | --- | ---: |
| `0x4148EB00` | Nested four-vector destruction | 76 |
| `0x4149DE20` | Nested four-vector move assignment | 118 |
| `0x4149E5F0` | Candidate destruction | 96 |
| `0x414950C0` | Candidate move assignment | 119 |
| `0x4148E5A0` | Candidate move construction | 80 |
| `0x414AE650` | Candidate-array reserve | 99 |
| `0x4149EC50` | Pointer-array reserve | 76 |

The 664 matched rows include the reserve bodies' explicit terminal suffixes.
Length and allocator-header failure paths raise unsupported and do not resume
as ordinary returns. Native ABI/fault/unwind behavior is not supplied.

## Ownership, copies and padding

Each candidate owns five main vector descriptors at `+F8/+104/+110/+11C/+128`
and four in its nested object at `+13C`. Destruction releases them in the native
reverse order. A nonnull begin captures capacity-minus-begin, calls the actual
deallocator with alignment 16 or 32 at the 4-KiB boundary, then clears all three
descriptor DWORDs. A null begin retains its incoming end and capacity.

Assignment releases old destination ownership before fresh source loads and
clears source descriptors after transfer. Its exact chunk order preserves
overlapping raw ranges. An inactive source clears the destination active byte
and retains its old result bytes. Active first/replacement paths retain their
different preload/store order. This is not a whole-record copy.

Move construction calls the actual copy for the first `0xF8` bytes, then moves
nine descriptors. Each transfer captures and clears capacity before capturing
begin/end, then clears source end before source begin and publishes the saved
values. Destination padding `+139..+13B/+16C..+16F` stays untouched. Exact self
identity and overlapping moves follow the original control flow; source does
not substitute a general memmove operation.

## Reserve and publication

Candidate reserve uses the observed stride `0x170`, length bound and alignment
threshold of 12 records. Pointer reserve uses stride 4 and threshold 1,024.
Their large allocation path adds `0x23`, aligns to 32 bytes and writes the
original allocation token immediately before the aligned begin.

Both routines preserve the initial begin/end for the final size while freshly
reading descriptors at the actual transfer/copy/free joins. The requested
count is reread at its native stage before disposal. Allocation/copy/free
effects can change valid aliases; those changes remain visible. Publication
order is begin, end, capacity. The raw return is the final capacity token.
No extra already-sufficient-capacity check is introduced.

Bindings resolve exact raw token ranges to the same live bytes, including
overlaps. Controllers keep loaded values/tokens across external calls rather
than retaining spans past disposal. Storage is accessed exclusively during
these ownership operations. Earlier writes remain after a later failure;
native exception cleanup is not invented.

## Validation and remaining work

Installed IDA Pro 9.4 corroborated all seven bodies as part of the 1,315-row
builder/ownership checkpoint. A separate source checkpoint rechecks all 664
instruction-byte rows. Independent source and fixture review is clear.

The strict MSVC x86 suite passes 838 checks. Tests cover nine-vector order,
null-begin retention, all selected raw active-byte combinations, self/overlapping
moves, golden chunk-preload cases, requested-count aliases, saved/fresh
descriptor reads, alignment/length/header boundaries and partial exceptions
through descriptor publication. The fixture's copy effect also refuses disposed
source storage.

Allocator/copy/free implementation, live native storage acquisition, enclosing
candidate construction/building/evaluation and the aim/fire path remain
unfinished. Tests execute authored source only; this component does not replace
the portable release's original compiled core.
