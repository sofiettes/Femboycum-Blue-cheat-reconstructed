# Target feedback and future pose selection

The [native selection/update policy route](NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md)
now enters selection852 and update761 through actual Feedback/cache/reader
CALLs. Selection uses all five recovered math/policy helpers; update enters
shared filter, resource, suppression, classifier, direction and cookie source.
Its required source bundle now also enters real History634, Bounds527 and
Scalar978. The [connected helper record](NATIVE_FEEDBACK_CONNECTED_HELPERS.md)
separates those tested joins from remaining named child and runtime work.

The [native reader/shared-state checkpoint](NATIVE_FEEDBACK_READERS.md) now
adds collector724 and larger-reader1230 source, direct shared classification
and entity helpers, and a condition-preserving cookie entry. Required source
overloads connect these bodies, real insertion and the time predicate.
Append/destruction and shared suppression have validated native entries.
Ordinary and legacy-boundary APIs retain the
historical scope described below. Remaining helper algorithms and Worker/runtime
integration remain open.

The later [native Feedback and cache checkpoint](NATIVE_FEEDBACK_ENTRY.md)
adds complete selected source for the 83-row candidate stage, both native
cache wrappers, the 149 reachable compact-reader instructions and the 88-row
gate/tail graph. It directly joins query and prescreen source. Native collector
and larger-reader algorithms, Worker adoption and runtime/gameplay remain open.
The earlier ordinary-source and historical checkpoints below retain their own
support boundaries and counts.

Static IDA evidence connects shot classification to later candidate pose
selection. The collector, both ordinary readers and the cache wrapper now have
tested source and connected fixtures. Pose/descriptor construction and the live
native trace/backend integration remain unfinished.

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
| Reader `0x413FE970` | Implemented ordinary policy uses state `+14`, override `+28`, value `+2C`, pair options and timing/history inputs |
| Cached wrapper `0x413F3A40` | Implemented wrapper stores selection/reason and a fresh stamp, or returns its cached selection |
| Candidate stage `0x414AB5D0` | Implemented stage stores returned selection at candidate `+DC` and reason at `+E4` |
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
unfinished. The decision/collection components have source; native pose
generation and complete live integration remain open.

## Compact reader source and validation

`target_feedback_compact.cpp` implements all 151 ordinary instructions of
`0x413FE770`, including its normal pointer-vector release. The initial search
finds the first enabled entry with nonzero state. An override can return its
raw value; the exact eight-byte pair special case can return 1. Three following
scans preserve the first-enabled-entry test, stopped prefix count, and third
qualifying-entry decision. Raw bytes, signed count tests and unsigned `+C-1`
selection retain their native roles.

The controller passes the computed 68-byte target slot to the actual named
collector interface and retains original sequence-entry tokens. That collector
now has a source implementation. The compact reader writes no context cache cells;
the `+50/+54` stores belong to the separate proven callers.

Normal release uses capacity minus begin, preserves the large-allocation header
and wrapped size arithmetic, and exposes the invalid-header terminal as
unsupported. A thrown dependency retains prior effects; no native exception
cleanup is invented. The strict x86 suite passes 4,656 authored checks covering
all decisions, lazy reads, raw return values, release boundaries and failures.
Stride tests independently use the native shifts, literal addresses and wrap,
so they do not repeat the previously incorrect multiplication constant.

## Collection, larger reader and cache

`target_feedback_collection.cpp` implements all 682 supported ordinary
instructions of `0x414C3840`: angular inputs, ring traversal, raw flag equality,
optional-input branches and the native fallback passes. Descriptor-cell/start/
count snapshots remain distinct from per-iteration descriptor/array/capacity
reads. The 35-degree filters preserve equality and unordered decisions. It
appends original pointers in order, using the actual growth dependency only
when capacity is exhausted. Its suite passes 221 checks, including descriptor
and slot changes during actual calls.

`target_feedback_reader.cpp` implements the 1,131-row larger policy and 33-row
cache wrapper. It preserves reason/cache writes, current-selection retention,
the eight-cell history, wrapped signed time arithmetic, angular tests, pair
options, recent-entry exclusions and ranking. The two globals used by the
recent scan reload after an accepted append when traversal continues; skipped
entries retain their current snapshots. That review correction has a mutation
regression. The reader suite passes 1,202 checks.

The 47-check connected fixture calls the real collector, compact reader, larger
reader and cache wrapper over one byte-addressed input store. It verifies raw
`+30` versus `+2C` results from the same original sequence, optional current-field
pointers, release ownership, cache hits, fresh-stamp updates and compact-driven
rejection. Native query/entity/math/allocation providers are authored inputs.

Supported larger-reader paths require the selected PEB sum `0x20` (32 decimal),
hot TLS and valid input objects. Actual virtual query output is required only
when consumed; no zero output scratch is invented. Invalid allocator headers,
cold/opaque paths, native faults/SEH/unwind, full CRT/FP status and live bindings
remain outside these source contracts. The candidate stage that copies the
selection/reason into `+DC/+E4` now has source; complete pose generation remains
unfinished.

## Candidate feedback stage

`candidate_feedback.cpp` adds the complete ordinary 83-row `0x414AB5D0` stage
and 34-row `0x413F8870` compact cache wrapper. The actual query byte is captured before
initial `+E0/+DC/+E4` clears. The kind-3/kind-2 prescreens keep their fresh flag,
threshold and signed conversion reads. Qualification updates candidate `+19`
and the referenced entry's `+B0` bit `0x400` before any query-byte bypass.

The remaining path calls the real compact and larger cache/readers, then stores
raw `+E0`, selection `+DC` and freshly read reason `+E4` in native order. The
reference pointer token is an explicit input binding; no host pointer is
truncated to supply it. Its 4,396-check suite includes the real collector/reader
chain: qualification changes bit `0x400` and changes selected value/reason from
`17/6` to preserved `9/5`. The ordinary stage's query-byte, prescreen and other
native inputs remain explicit. The separate native query administration below
now has source; its two virtual algorithms, runtime acquisition and complete
native prescreen remain external dependencies.

## Native feedback query

`candidate_feedback_query_native.cpp` owns the 74 selected wrapper rows at
`41B72A10`. Source retains actual ECX and the entry stack argument, full EDI/ESI
saves, local/global/cookie words, the reached PEB read boundary, ordered sum
guard, runtime operand at `41B72A98`, physical POPs and RET4. Guard-mismatch
successors reject after their completed prefix. This query is separate from
the ordinary candidate-stage policy above.

`CandidateFeedbackQueryNativeEffects` exposes only two void captured-target
virtual algorithms. The first `table+0x28` target is captured after the receiver
ADD and before its CALL-word write. The second `table+0x20` target is read after
both actual argument PUSHes and before its CALL word. Both receive immutable
actual CPU-entry and FP views through joint call coordination. Output is real
checked shared memory, while returned GP/ESP/FS0 and aliased argument, target,
save and return cells stay live. There is no typed output record, initialized
output buffer, query-byte return or inferred callee cleanup. The same issued
CALL enters the existing cookie source before the physical epilogue; the
reached final ADD defines all six arithmetic conditions.

`research.candidate_feedback_query_native` passes **4,445 checks** across 13
fixture families: 177 public-entry cases and 177 supplementary trace entries.
The supplementary run reaches all 74 rows; public behavior assertions remain
separate from that coverage claim. Cases cover target/argument/CALL-word aliases,
partial physical output and source writes, live returned frames/registers,
precise failure prefixes, issued identities, alignment and wrapping addresses.
The renamed trace copy is excluded from production archives. All preceding
68 suite counts and nine selected coverage/event files remain unchanged; the
native-query strict x86 checkpoint passed **69 suites / 389,271 checks**.
The later [five scalar operations](NATIVE_RUNTIME_MATH.md#five-scalar-sse-operations)
add 2,368 checks, giving **70 suites / 391,639 checks**. Their selected
prescreen/adjustment fixtures leave this query wrapper and its boundaries unchanged.

The separate [108-byte x87 image component](NATIVE_RUNTIME_MATH.md#108-byte-x87-images)
adds 1,692,962 checks, giving **72 suites / 2,084,601 checks** under its explicit
observed-AMD/proven-normal-source profile. It leaves this query unchanged.

The two virtual algorithms and runtime acquisition remain explicit boundaries.
This query source does not complete the native Feedback83 or prescreen entry,
the remaining math graph, Worker integration or runtime/gameplay acceptance. See [build commands](../BUILDING.md#native-feedback-query-target)
and [validation](../VALIDATION.md#native-feedback-query-2026-11-04).

## Native resource getter

`candidate_resource_native.cpp` owns all **53 selected effective rows** at
`41B6C670`, including cold initialization and both warm returns. This is a
separate native entry from the earlier initialized 16-row projection. The
successful wrapper setup supplies a runtime operand at `41B6C6B6`: the matched
client-pattern address plus four, which identifies the embedded DWORD operand
bytes rather than their value.

Source acquires that word only when the initializer reaches `41B6C6B5`.
The first real dereference at `41B6C6DE` obtains a pointer and stores it in the
cache. After the footer, source reloads the cache and dereferences its current
value at `41B6C697`. Footer mutations and live aliases therefore affect the
result; no typed resource or initialization-result callback supplies it.

The entry retains the signed TLS epoch comparison, actual PUSH/CALL stores,
current returned ESP cleanup, live scratch words, POP ECX and plain RET.
On the cold path, the runtime operand overwrites the slot originally created
by PUSH EAX, so POP ECX consumes that slot's actual current word. Final flags
remain those of TEST on the cached pointer, even when the loaded EAX is zero
or negative. Surviving effective-zero rotates preserve optional register and
condition metadata without acquiring it.

`CandidateResourceCrtNativeEffects` exposes only the two actual void CRT
boundaries at `41DA7C6A` and `41DA7CE4`. Joint coordination supplies immutable
CPU-entry and FP views and retains current returned GP/ESP/stack/FS0 and FP
phases. Header entry ECX is the TLS block; footer entry ECX remains the actual
header-returned metadata. The source itself has no FP instruction or FS0 read.
Pure per-load TLS and runtime-operand bindings are separate from these opaque
algorithms, and missing consumed data has no raw-literal or zero fallback.

The corrected **3,071-check** suite exercises 13 fixture families through 157
public entries and 160 supplementary trace entries. The latter cover all 53
rows and remain outside production archives. Distinct partial-store sentinels,
short reads, physical aliases, redirected cleanup flags, immutable phases,
forged/stale calls and joint failure poisoning retain precise source prefixes.
Its public70-based focused record is not a current combined-baseline result.

The matching strict x86 source checkpoint passes **73 suites / 2,087,672
checks**. All 72 preceding suite counts, nine baseline coverage/event outputs
and query coverage remain unchanged. Actual CRT
implementations, live bindings, full armor/adjustment, Feedback/prescreen and
native fault/unwind/runtime/gameplay acceptance remain unfinished. See
[build commands](../BUILDING.md#native-resource-getter-target) and
[validation status](../VALIDATION.md#native-resource-getter-2026-11-04).

## Native property lookup

[`candidate_property_lookup_native.cpp`](../src/candidate_property_lookup_native.cpp)
owns both complete selected entries through
[`candidate_property_lookup_native.hpp`](../include/fc/candidate_property_lookup_native.hpp):

| Native entry | Address | Selected rows | Return |
| --- | --- | ---: | --- |
| `lookup_property_41b89800_with_abi_ordinary` | `41B89800` | 31 | EAX and actual RET12 |
| `lookup_property_child_41b89240_with_abi_ordinary` | `41B89240` | 61 | EAX and actual plain RET |

The outer entry walks 44-byte records and calls the child on matching record
keys. The child searches 8-byte leaf entries first, then 44-byte nested
records. A direct nested-key match precedes recursion into that record.
Both vector loops use the source's equality-only end comparisons.
The outer CALL at `41B89831` and recursive
CALL at `41B89288` enter the same owned child source with actual pushed
arguments and issued return words.

Optional output and offset calculation retain their original read order.
A nonnull leaf output performs its pointer load and store before the later
pointer reload used for the leaf offset. An exact pointer-cell output alias
is idempotent; a partial unaligned overlap can change the later load. Direct
nested and recursive returns reload the parent record from the current
physical argument slot, so output aliases can change the subsequent offset.
The source retains 32-bit wrapping arithmetic and the first nonzero-result
priority. A zero or wrapped-to-zero child result continues the caller's
search while completed output stores remain visible.

Each entry owns its four physical GP saves, current ESP, argument reads,
POPs and checked return word. Callers perform the real ADD12; the outer owns
RET12 and the recursive child owns plain RET. Conditions come from the
reached CMP, TEST, XOR and ADD instructions, including undefined AF where
required. Saved-register, parent-argument, output and return-cell aliases
therefore retain their actual storage effects.

The two `void` native APIs consume only the issued call boundary, shared CPU
and condition state. EAX and optional output bytes come from checked storage;
there is no opaque lookup algorithm, FP backend, typed lookup result or host
property map. The source leaves FP and FS0 untouched. Empty outer lookup
skips unused formal arguments, and leaf priority skips unreached nested data;
the four incoming saved GP values are still consumed by their actual PUSHes.

The corrected suite contributes **213,174 checks** and supplementary coverage
of all 92 rows. It includes a direct nested hit with null output and
`[nested+4]` genuinely unavailable: both public and renamed trace entries
return `0x120`, retain literal final flags zero, and skip the optional pointer
read/store. The trace takes `41B892B3 -> 41B892B5 -> 41B892BC`. The renamed
source and behavior fixtures remain outside production archives. Both the
initial focused record and fixture-only correction retain their public70
basis; their production and API source is identical.

Added to the published **73 suites / 2,087,672 checks**, this component gives
**74 suites / 2,300,846 checks**. Actual collection population and live engine
bindings remain open, along with complete armor/adjustment, Feedback/prescreen,
native core and runtime/gameplay acceptance. See
[build commands](../BUILDING.md#native-property-lookup-target) and
[validation](../VALIDATION.md#native-property-lookup-2026-11-04).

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
