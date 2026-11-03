# Candidate eligibility and history update

`fc_candidate_eligibility` implements four complete supported ordinary bodies.
Eligibility calls the real relation and type getter. The updater owns every
interleaved record write; actual virtual, format and copy operations remain
typed native effects.

| Native body | Implemented scope | Ordinary rows |
| --- | --- | ---: |
| `0x414AB0B0` | Eligibility gates and raw return | 91 |
| `0x41B70A30` | Mode/property/resource relation | 497 |
| `0x41B70940` | Type-object token getter | 31 |
| `0x413F8AB0` | History-record update and trailing copy | 252 |

## Native type-object entry

The separate `fc_candidate_type_native` library provides
`candidate_type_object_with_abi_baseline_ordinary` for the getter's complete
31-row selected initialized entry. It owns the four saves, physical frame,
saved FS0, actual TLS-array/block/epoch reads, GP clobbers and plain RET.
The existing per-instruction TLS-word interface is reused; no typed epoch
getter or whole-helper result binding replaces those source operations.

The 544-check native suite includes signed epoch boundaries, wrapping pointers,
offset zero, exact failed PUSH/POP/RET prefixes, partial writes and stack/global
aliases. Saved FS0 is restored before EAX receives the type token. The cold
initializer remains outside the selected path, and native Worker adoption,
fault/unwind delivery and gameplay remain unfinished. Build
`fc_candidate_type_native_tests` and run `research.candidate_type_native`.

## Gates and return values

Eligibility preserves the virtual-call order, live index/limit reads, signed
property test, local-pointer domains, real relation call, later byte/flag gates
and final type-byte comparison. Opaque index/vtable/low-pointer branches and
cold TLS initialization raise unsupported; they are not ordinary false results.

The relation preserves the null/identity shortcuts, environment guard, mode-6
sentinel/equality path and the regular or resource-array comparison. The two
resource offsets are acquired separately; array bases and the first compared
value retain their native snapshot timing across index calls. The final convar
query is lazy. The October 22 wrapper binds the mode query to `game_type`; its
captured token is not presented as a current native address.

The public relation returns exactly the AL consumed by eligibility. Some
native raw EAX paths retain incoming EBX high bits, which that caller does not
consume. No irrelevant incoming-register seed or invented zero high bits is
supplied. Outer eligibility returns its fully defined EAX: early failures clear
it, while the final Boolean retains the actual type-pointer high bits.

The type getter preserves `(entity | 1) + cached_offset`, including wrap and
offset zero. It does not invent a null result or property fallback.

## Record writes and buffer lifetimes

The updater captures the collision offset before its virtual getters. It
interleaves each DWORD load and store in native order, so valid aliases can
affect later reads. It writes the observed `0x50`-byte record before calling the
actual copier with destination `record+50`, a freshly read source pointer and
wrapped `48 * count`. Zero count still consumes the source-pointer field and
invokes the copier. Raw representations, including signaling NaNs, are copied
without FP arithmetic.

The final three cache guards share one captured TLS epoch. Their cache words
remain fresh, including changes caused by an earlier record write. Failures
retain the exact preceding writes.

Both relation format fallbacks reuse the same live buffers, which remain valid
through later queries. Updater buffers likewise remain live through its later
getters and copy. Symbolic defined-byte and frame-address-taint proofs pin every
16/32-byte argument, including the observed zero tails. These buffers need no
invented incoming stack bytes.

## Validation and remaining work

Installed IDA Pro 9.4 corroborated 871 body rows and 14 exact builder caller
rows, 885 total. Separate original-ZIP patch/NOP evidence pins the mode query.
Independent review checked every body, caller contract, exact buffer bytes and
final fixture expectations.

Explicit baseline relation/eligibility entry points require the actual
`game_type` operand at `0x41B70B14` after the retained effective PEB guard.
They share the raw calculation policy and retain its early exits. The separate
record updater has no direct wrapper byte changes.

The strict MSVC x86 suite passes 1,502 checks. Coverage includes ordinary-false
versus unsupported gates, raw returns, both format fallbacks and retained
views, saved/fresh resource reads, all cache families, interleaved aliases,
write-to-cache aliases, zero/wrapped trailing-copy counts and partial failures.
Tests execute authored source only.

Native entries for eligibility, relation and updater, live virtual/property/cache
acquisition, cold initialization, fault/SEH/unwind and the enclosing firing pipeline
remain unfinished. The portable release continues to use the original compiled
core.
