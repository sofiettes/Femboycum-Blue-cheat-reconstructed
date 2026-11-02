# Candidate builder

`fc_candidate_builder` implements the enclosing builder at `0x41493C80` for
the supplied October 22 package after successful wrapper setup. It connects
the recovered storage, eligibility, collection, constructor, population and
dispatcher implementations through their actual baseline routes.

The static raw proof covers 651 ordinary instructions. A separate effective
view contains 684 resident or symbolic nodes, with 19 raw instructions affected
by startup writes. The source retains checksum reads and the surviving
`79A719` local store, then follows the wrapper's forced continuation. The
CPUID guard remains and consumes the actual fixed emulator outputs. Entity-list
operand `0x414940A3` requires the resolved runtime token. See
[wrapper baseline scope](WRAPPER_BASELINE.md).

## Construction, dispatch and compaction

The seven live DWORD arguments supply two scalars, reference XYZ, candidate
and pointer descriptors, the output byte pointer and raw mode. Enumeration,
metadata checks, optional actor queries and record-update decisions stay in
source. The actual constructor argument cells and working frame remain live
across nested calls and aliases.

The working frame contains a real typed dispatch descriptor. Cursor accesses
use its actual aligned unsigned object through `atomic_ref`. Both main and
scheduled claims reach the real baseline worker, with required operand inputs
and real joins before compaction.

Compaction retains native admission order, output-byte accumulation, fresh
entry/object/status reads, real moves/destruction and end publication. The
return preserves the final end-token high 24 bits and the observed AL result.
Earlier stores, claimed work and allocations remain visible if a dependency
fails; no exception cleanup policy is added.

## Validation and remaining work

The strict MSVC x86 suite passes **23,680 authored checks**. Independent review
covers the source, header, fixtures and exact compiled inputs. Cases include
raw mode/pointer/frame aliases, formatting, compaction tables, storage failures,
and missing runtime bindings.

The composed fixture runs enumeration, record updates, the real default
collector and baseline constructor, then reaches the actual population window,
dispatcher, default worker probe and separate outer trace. A job running during
submission performs real worker work; queued cases also verify retained claim
bindings and handle cleanup. Actual named calls drive the tested mutations.
The fixture supplies an explicit history-preparation callee contract and checks
its live candidate, parent frame and outgoing argument bytes. The worker suite
separately exercises that call's real default history implementation.

Other named worker/engine dependencies retain their explicit contracts. These
tests cover selected ordinary paths with supplied inputs. Native acquisition,
ABI/SEH/unwind, cold initialization, complete FP status/payload parity and full
resolver, firing and anti-aim integration remain unfinished. Tests execute
authored source and do not run the original core or game.
