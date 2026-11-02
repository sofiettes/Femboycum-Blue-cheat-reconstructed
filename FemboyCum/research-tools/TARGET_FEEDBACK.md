# Target feedback and future pose selection

Static IDA evidence connects shot classification to later candidate pose
selection. The compact reader now has a tested ordinary source implementation;
the larger reader, collection/descriptor construction and live native trace
backend remain unfinished.

The classifier finds a sequence entry by target slot and sequence number. Its
selected paths write state DWORD `+14`, an override byte `+28`, values `+2C/+30`
and pairs in vector `+3C/+40/+44`. These belong to target-specific history,
separate from the local anti-bruteforce context.

## Same-ring identity

The target slot is `[0x424B1C98] + target*68`, a 68-byte (`0x44`) stride.
The classifier and both readers compute it with `(target << 6) + target*4`;
the earlier `0x68` notation was a decimal/hex error. Collection helper `0x414C3840`
traverses its ring through slot `+20`, the descriptor's pointer array `+4` and
capacity `+8`, with slot start `+2C` and count `+30`. It indexes
`(start+i) & (capacity-1)` and appends the original ring entry pointers.

The classifier searches that same ring for entry sequence `+8` matching shot
`+1C`, retains the pointer, then writes its feedback fields. Both decision
readers obtain entries through this collection helper. This establishes entry
identity; it does not imply every feedback entry survives each call's filters,
recency tests and ordering.

## Actual downstream consumers

| Stage | Proven use |
| --- | --- |
| Compact decision `0x413FE770` | Implemented ordinary source reads state `+14`, override `+28`, raw result `+30` and pair data; returns a DWORD |
| Reader `0x413FE970` | Uses state `+14`, override `+28`, value `+2C`, pair options and timing/history inputs to select an index |
| Cached wrapper `0x413F3A40` | Stores selection/reason and a global stamp in the current entry |
| Candidate stage `0x414AB5D0` | Stores returned selection at candidate `+DC` and reason at `+E4` |
| Worker | Chooses candidate `+134 = (+E0 == 1 ? 4 : +DC)` |
| Point calculator | Supplies descriptor `candidate+F8 + 12*candidate[+134]` to the primary trace; skips matching `+DC` in additional-pose tests |

The compact decision can return an entry's raw `+30`, so its return is not
normalized to Boolean. Its history count is prefix-limited: it stops at
the first enabled entry with DWORD `+10 != 1`. The larger reader has cached,
conditional and fallback paths; feedback does not unconditionally override
every future candidate.

This is a concrete feedback effect on pose/context inputs. The 12-byte
descriptors are not established yaw angles or matrices. Full opponent angle
generation, physical trace fidelity and complete live resolver behavior remain
unfinished. The compact reader has source; the larger reader remains mapped.

## Compact reader source and validation

`target_feedback_compact.cpp` implements all 151 ordinary instructions of
`0x413FE770`, including its normal pointer-vector release. The initial search
finds the first enabled entry with nonzero state. An override can return its
raw value; the exact eight-byte pair special case can return 1. Three following
scans preserve the first-enabled-entry test, stopped prefix count, and third
qualifying-entry decision. Raw bytes, signed count tests and unsigned `+C-1`
selection retain their native roles.

The controller passes the computed 68-byte target slot to the actual named
collector interface and retains original sequence-entry tokens. Collection
itself remains an external dependency. It writes no caller-context cache cells;
the `+50/+54` stores belong to the separate proven callers.

Normal release uses capacity minus begin, preserves the large-allocation header
and wrapped size arithmetic, and exposes the invalid-header terminal as
unsupported. A thrown dependency retains prior effects; no native exception
cleanup is invented. The strict x86 suite passes 4,656 authored checks covering
all decisions, lazy reads, raw return values, release boundaries and failures.
Stride tests independently use the native shifts, literal addresses and wrap,
so they do not repeat the previously incorrect multiplication constant.

## Evidence scope

Installed IDA Pro 9.4 corroborated three separate checkpoints from the pinned
October 22 core: **238 rows** for the compact consumer and selected joins,
**1,302 rows** for the larger reader/cached wrapper/candidate joins, and
**790 rows** for collection identity and classifier/consumer joins. The latter
includes 682 ordinary helper instructions. The larger reader has 1,131 ordinary
instructions under explicit initialized-TLS, environment and valid-pointer
assumptions. Row counts overlap between checkpoints.

No original core or game instructions were executed. Opaque pointer paths,
initialization, allocator/failure handling, complete CRT behavior and native
unwind remain outside these static proofs. The playable release still runs
the original precompiled core.
