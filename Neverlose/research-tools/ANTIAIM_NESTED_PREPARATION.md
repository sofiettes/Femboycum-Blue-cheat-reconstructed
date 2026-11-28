# Nested anti-aim duck preparation

`fc_antiaim_nested_prepare` reconstructs the selected ordinary bodies of
`0x41362A50` and eligibility helper `0x413609A0`. It drives duck-command timing,
phase counters, a latch and a cubic window search. Native property/convar
resolution, initialized caches and engine/global access remain explicit effects.

The component directly shares [the parent preparation state](ANTIAIM_PREPARATION.md):

| Native fields | Shared source storage |
| --- | --- |
| Bytes `+28/+29` | Low/high bytes of `AntiAimPrepareState::clear_word28` |
| DWORDs `+30/+34/+38/+3C` | `clear_words30[0..3]` |
| Float bits `+2B8` | Separate caller-owned `window_bits` reference |

The parent invokes nested preparation before checking the active byte and
conditionally clearing those same fields. Keeping one representation preserves
that ordering and all raw bits.

## Ordinary state machine

Entry publishes `counter+1` modulo 32 bits, clears the active byte and checks
the disabled flag. The selected setting can add command bit `0x400000`. Lazy
eligibility separately rereads the setting, entity flags, freeze state, disabled
byte and original input masks. Subsequent command changes use bit `0x4`.

The manual-input branch uses a neighboring entity DWORD, raw byte `+29`, current
count and duck amount. That neighboring DWORD comes from the resolved duck-speed
offset plus `0x4C`; it is not the duck-speed float. The timer branch combines last
duck time with the narrowed `sv_timebetweenducks` value and compares it to interval
times signed tick base. Later paths read actual duck speed and duck amount.

The signed minimum of the raw indexed setting and global limit selects N.
For N greater than 9, the body computes a native MINSS/MAXSS threshold, updates
the latch, compares wrapped remaining count with a CVTTSS2SI estimate and changes
command/publication state. Other N values drive raw phase states 1, 2 and 3,
with initialization for every other DWORD state.

Initialization splits wrapped `N+1` into two signed counters. It evaluates the
cubic `((x*36)-54)*(x*x)` in native binary32 order at an initial window and up to
nine later candidates. The search stops on the first ordered non-improvement;
it is not a global maximum search. Later unordered comparisons retain their
native behavior. Phase handlers decrement the selected counters, update the
output counter and conditionally change the published byte. A shared tail may
clear the duck bit when duck amount plus its step is ordered above `0.99f`.

## Dependencies and validation scope

Raw selector bytes, signed comparisons, modulo arithmetic, byte aliasing,
SSE operand selection and lazy/repeated reads are preserved. Publication
initialization reads both guards before branching, and can reread them after
writes. A later phase rereads current count only after an actual publication.
Those effects must not be collapsed into a single settings/global snapshot.

Entity tokens must identify valid aligned native-domain objects. Low pointers,
unresolved property offsets, TLS initialization and opaque error paths remain
explicit unsupported boundaries. Dependency failures propagate with prior writes
retained; full native callee unwind and target restoration are not established.
The published-byte alias alone does not prove complete packet-send behavior.

Installed IDA Pro 9.4 corroborated **1,212 unique rows** from the pinned October 22
core: 1,010 body rows, 91 eligibility rows and 111 property/convar slices. The
supported FP environment is SSE binary32 nearest/even, masked exceptions and
gradual underflow, with precise compilation. No original core or game
instructions are executed by the reconstruction fixtures.

CTest `research.antiaim_nested_prepare` passed **1,278 authored checks** with
MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`. Tests cover every cubic stop index
0..9 using independently rounded fixtures, signed/wrapped counters, negative
phase counters, NaN/infinite/zero interval paths, lazy effects and failures after
partial publication. The integration fixture executes the real parent and
nested controllers on shared state and checks the parent's subsequent clear.
Three overflow regressions distinguish native SUB/JLE signed-operand decisions
from the sign of the wrapped difference; that difference is still retained for
later comparisons and counter writes.
