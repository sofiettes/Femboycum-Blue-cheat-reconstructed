# Final target selection

`fc_target_selection` implements the supported ordinary selector at
`0x41477AF0`. It consumes the live begin/end descriptor for `0x170`-byte
candidate records and returns the chosen x86 record token. All inline marking,
recency and ranking policy is in source. Its default qualification and entry
gate now execute their complete recovered helpers using pure memory inputs.

## Traversals and retained writes

The selector preserves the native modulo-32 count calculation. Exactly one
record returns its begin token before reading any global or record contents.
Empty/count terminal paths raise an unsupported exception instead of supplying
a default winner.

The first traversal snapshots begin/end across actual helper calls. Only
active records reach `0x414B4D50` with the saved receiver, index and scalar word.
A nonzero AL sets candidate `+C8=1`. The separate recent-record path calls
`0x413F6D50` and preserves the inline entry/record gates, fresh index read,
signed timestamp maximum, wrapped elapsed subtraction and signed half-window.
Its selected record receives `+C9=1`. Other incoming C8/C9 values remain intact.
Failures preserve the earlier marks.

The second traversal rereads the descriptor and compares active challengers
with the initial begin token. The initial record is retained as the incumbent
even when its active byte is zero. Source does not substitute a first-active
rule. Descriptor aliases and helper mutations remain visible at their actual
reload points.

## Literal ranking order

The comparison retains the native raw byte values and branch directions:

| Stage | Behavior when values differ |
| --- | --- |
| Entry `+A6`, candidate `+17` | Choose next when the old raw byte is nonzero |
| Entry `+A8` against current value | Prefer the non-current entry |
| Candidate `+14`, `+15`, `+C9` | Choose next when its raw byte is nonzero |
| Candidate `+C8` | Choose next when the old raw byte is nonzero |
| Candidate `+EC` | Smaller signed DWORD |
| Candidate `+E8` | Larger signed DWORD |
| Cached actor property byte | On inequality, reread the next property and test nonzero |
| Entry `+B0` bit 4 | Prefer the set bit |
| Candidate `+98`, `+F0`, `+F4` | Larger signed DWORD, in that order |
| Candidate `+19` | Choose next when its raw byte is nonzero |
| Float `+D4` | Prefer smaller only when the binary32 absolute difference is above 15 |
| Float `+D0` | Final ordered smaller-value comparison |

Both-nonzero unequal flag bytes are not collapsed to Boolean equality. The
first two property reads share one captured TLS epoch; a mismatch takes a
third fresh property/TLS path. An equal or unordered D4 gap reaches the D0
fallback. Exact ties retain the incumbent. Field names remain opaque where
their broader gameplay meaning has not been proved.

## Qualification and entry-gate helpers

The default `0x414B4D50` helper scans the cached range at receiver
`+1154/+1158` in `0xF1A0` strides. Each record reads all five observed fields,
even after an earlier test fails. The native rule combines wrapped recency
below 32, index equality, a nonzero byte, signed threshold at least 91 and a
signed scalar comparison. It preserves the cached range/current value and
the exact stop/early-hit behavior.

The default `0x413F6D50` helper preserves signed halving toward zero, wrapped
adds, signed min/max and the final signed comparison. Neither helper calls
another function or writes memory. Missing consumed memory remains an explicit
input failure.

Both public helper functions return the full native EAX bits. Qualification
retains high bits from the supplied scalar word on nonempty paths; the entry
gate retains the calculated maximum's high bits. AL alone is Boolean. The
selector's defaults consume only AL, including false results with nonzero
high bits.

## Validation and remaining work

Installed IDA Pro 9.4 corroborated the complete 303-row selected CFG and the
separate index-failure terminal call. The CFG has no overlapping decodes,
unknown exits or indirect branches under the explicit initialized-cache/index
requirements. The normal return is `0x41478315`.

The strict MSVC x86 selector suite passes 149 checks. Tests cover raw flag directions,
signed extremes, inactive initial incumbents, live descriptor/record aliases,
actual helper mutations, lazy inputs, partial failures, cached/fresh property
reads, the strict 15 boundary, binary32 subtraction rounding, NaNs, infinities,
subnormals and signed zero. Independent source review checked all selected
instructions and final fixtures. Tests execute authored source only.

Installed IDA separately corroborated all 44 qualification and 21 entry-gate
rows plus 16 selector caller rows. The standalone helper suite passes 9,089
checks, including independent wide-integer gate oracles, full raw return bits,
all five reads, signed/wrapped boundaries, early hits and missing-input stages.
Independent helper and parent-adapter reviews are clear. Connected fixtures
execute both real defaults and a real reducer-to-selector pipeline.

TLS initialization, live engine/property acquisition,
native ABI/fault/unwind and complete FP-status/NaN-payload parity remain
unfinished. The candidate builder/task dispatch and aim/fire owner still need
integration. This component does not establish a complete ragebot or replace
the portable release's original compiled core.
