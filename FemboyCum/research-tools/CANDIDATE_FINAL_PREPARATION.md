# Native final candidate preparation

The final-preparation parent now has a complete native source route for its
494 selected ordinary instructions. It connects the recovered context/index,
history lookup and generator, Scale, geometry, matrix State, primitive banks
and classifier entries. The stack probe is complete source as well. The current
Worker default connection remains unfinished, and the portable release uses
the original compiled core.

| Body | Source entry | Validation |
| --- | --- | ---: |
| `41DA7E70`, 19 rows | `candidate_stack_probe_with_abi_ordinary` | 1,589 checks |
| `41478530`, 494 selected rows | `prepare_candidate_worker_final_with_abi_ordinary` | 696 checks |

The libraries are `fc_candidate_stack_probe_native` and
`fc_candidate_worker_final_native`. Their complete matching dependency graph
builds independently of the excluded exponent table. The strict x86 regression
now contains 55 suites and 352,190 authored checks, including the separate
331-check native State constructor suite. The preceding 54 suite counts remain
unchanged, including the native generator at 299. See [build commands](../BUILDING.md).

## Registers, stack and the real probe

The caller supplies its issued CALL and actual incoming register/stack data.
Each entry checks that identity and physical ESP before source effects. The
parent owns its saves, alignment, source frame writes, virtual FS0, nested calls,
live loop counters, POPs and RET4. Its children share the same checked memory
and actual returned registers. Source can redirect a later frame read or exit
through current ESI/EBP; an initial frame snapshot is never a replacement.

The stack probe saves ECX and computes the unsigned saturating allocation target.
It reads each crossed page at its real four-byte TEST operand. Source then
restores ECX, exchanges ESP/EAX, loads the original return word, writes it to the
new stack location and performs the real RET. A page read can be below the
returned frame, so an envelope covering only final locals is insufficient.
The same original issued CALL is consumed at the relocated return address.
No whole-probe callback, fabricated SUB/return word or new opaque phase exists.

Actual entry FS0 remains required at its source load. Later real primitive
calls supply their own captured GP, stack and FS0 data when consumed. Closed
probe composition retains subsequent CALL ordinals and removes only nonexistent
post-probe acquisitions. Virtual FS0 tracking does not install a host exception
handler.

## Generator angle calls

The generator's two angle call sites use
`candidate_entry_angle_vectors_with_native_entry_ordinary`. The shared 105-row
body retains its exact CALL stores and returns. Each of the six sine/cosine
bindings receives lazy immutable incoming GP metadata and acquires its actual
stored double after the CALL word exists. The three degree-factor loads and
one aligned sign-mask load read live checked storage at their source widths.

The native generator suite passes 299 checks. New cases cover both entry-aware
call routes, missing actual argument/constant inputs, immutable GP snapshots,
and returned-register aliases that turn an earlier CRT return word or an output
store into a later source input. The ordinary body suite (197,829 checks) and
established context-only angle ABI suite (343 checks) remain available separately.

## Connected behavior and failure prefixes

The parent retains index -1/fallback behavior, live argument aliases, signed and
wrapped matrix-copy lengths, current bank-returned registers, shared scratch
and three-angle loop data. It marks candidate `+138` only after the reached
native loops finish. The connected fixture executes complete recovered helpers
and checks matrix/primitive outputs, zero and short copies, retained unwritten
scratch, generator entry, Scale2 outputs and real primitive mutation of a later
counter or saved register.

Probe tests cover allocation0/1/3/4, page crossings, unsigned saturation and all
256 parent stack alignments within a page. Other cases check required page0
reads, missing/short data, insufficient coverage, read-only and partial writes,
and overlapping relocated return words. Joined tests cover actual entry FS0,
later BP-directed POPs, real primitive reuse of the consumed original probeRET
cell, and a redirected ESI read from that exact actual phase. A missing phase
input fails before later FS0 restoration or POPs. Completed stores survive a
failure; no cleanup or successful result is invented.

## Remaining work

Worker adoption, cold selected successors and actual runtime acquisition remain
open. Remaining named formatter/copy/fmod, virtual and CRT bindings require
actual context-aware inputs. Numeric fixtures use the stated strict SSE2 and
historical ST0-to-FSTP32 projections; full FP environment/status/traps, native
page/stack-overflow exception delivery and unwind are not established here.
These source fixtures do not establish a standalone source-built core, complete
resolver/ragebot/anti-aim system or in-game acceptance.
