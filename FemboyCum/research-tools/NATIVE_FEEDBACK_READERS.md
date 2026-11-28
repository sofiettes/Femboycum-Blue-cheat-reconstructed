# Native feedback readers and shared state

The later [selection/update checkpoint](NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md)
adds required source calls through Feedback, caches and the reader, together
with direct vector append/destruction. The counts below retain the preceding
reader/helper checkpoint's scope; current validation is recorded separately.

The feedback graph now includes the complete selected native collector at
`414C3840` and larger reader at `413FE970`. Separate source bundles enter these
bodies through the actual cache CALLs. The older explicit-boundary APIs remain
available for their own contracts; the required-source overloads do not fall
back to completed collector or reader callbacks.

| Component | Selected instructions | Reader checkpoint checks |
| --- | ---: | ---: |
| Collector `414C3840` | 724 | 6,567 |
| Larger reader `413FE970` | 1,230 | 6,276 |
| Shared-condition classification `42026D1B` | 37 | 92,965 |
| Shared-FP entity query `413130E0` | 76 | 1,055 |
| Shared-condition cookie `41DA7C5C` | 4 | 125 |
| Pointer insertion `412F0F50` | 117 | 833 |
| Pointer append/destruction `41335240` / `412A25C0` | 12 / 27 | 715 |
| Time predicate `413353E0` | 7 | 327 |
| Shared-state suppression `41B8AD90` | 10 | 409 |

The classifier, entity query and cookie modernize earlier native bodies by
retaining shared conditions or FP state. They are not additional unique binary
functions beyond their existing addresses. Suppression10 similarly modernizes
its earlier native entry. Required collector, compact and reader bundles now
enter real insertion source, and the reader enters the real predicate.
Append/destruction have independent validated entries pending reader adoption.

## Collector and larger-reader source

Collector724 retains all 37 actual CALL sites, its cold initialization, checked
physical stack and FS0, packed/scalar work, ring traversal, raw flag equality,
optional input and fallback passes. Property lookup and all 16 float
classification sites enter recovered source directly. Its supported actor and
property-offset guard domains remain explicit. Atan2, fmod and CRT
algorithms retain exact native boundaries until their respective source joins
are adopted.

Reader1230 includes cold property setup beyond the earlier 1,131-row ordinary
policy. It owns 61 CALL sites, its aligned frame, physical arguments and FS0,
history/timing/angular tests, pair options, ranking, reason/cache writes,
normal release, allocation terminal and RET16. Five opaque guard alternatives
stop at their reached branch with previous effects retained.

The reader requires the actual runtime operand at `413FEA3C`; the wrapper's
26-byte NOP span at `413FEA40` is retained. Its PEB hook at `413FE9C5` remains
a pure supplied binding. No captured engine address or synthesized query
output replaces the real current interface, vtable and output memory.

The larger reader now directly enters shared-state entity and classification
source. Its required-source overload also enters the real collector and
compact baseline without adding an opaque completion around those source
calls. All six collector insertion sites and the reader insertion site use
the required real growth source. Exact runtime/engine, selection, update and remaining vector/math
algorithms remain separate dependencies.

## Shared-state helpers

Entity76 owns the two physical saves, native locals, PEB guard, actual handle
cell and argument replacement, virtual target load timing, cookie and plain
RET. The 26-byte wrapper NOP span at `41313169` is represented explicitly;
`41313165` is a required lazy interface operand. The entity's actual virtual
call jointly updates CPU, stack, FS0, FP and condition phases. No generic frame
binding or typed completed entity result substitutes that call.

The four-row cookie overload owns its actual CMP/JNE/RET or failure-JMP flow.
Normal equality leaves all modeled flags defined at `44h`, which later MOV,
LEA, POP and RET instructions preserve. Failure retains the actual unequal CMP
flags. Entity, native Feedback and query source use this overload; older
CPU-only cookie callers retain their separate narrow API.

The classification overload keeps physical saves, 16-bit flag effects, raw
class results and its NaN PUSH/POP path. It uses integer source operations,
with no host numeric classification policy or full-result callback.

Insertion117 keeps geometric capacity and overflow policy, alignment, current
source and insertion cells, prefix/suffix copy order, old allocation header,
release and descriptor publication. It uses exact native allocate/copy/release
and terminal boundaries. Authored callbacks that unexpectedly return from a
terminal are explicitly protocol probes of the following terminal/INT3
frontier; they do not claim that the original terminal normally returns.

Append12 owns the fast-path pointer write and a fresh end-pointer increment
after that write, or enters real insertion117 when full. Destruction27 owns
the null fast path, allocation/header checks, exact release operands and
descriptor clearing after the actual returned call.

Predicate7 owns memory MOVSS, scalar subtraction, the current full-width
ANDPS mask, memory UCOMISS and AL-only SETA. RET4 cleans its unused formal.
Suppression10 owns optional-receiver TEST/XOR, the actual virtual34 target,
joint returned state, TEST/SETNE and plain RET. Neither uses a completed-result
callback. Shared conditions retain their actual defined and undefined bits.

## Validation and evidence

The 21-suite reader/helper checkpoint passed **3,732,211 authored checks** with MSVC x86
19.44.35229 and strict SSE2 options. This is a focused combined record, not a
rerun of all tests in the historical 80-suite checkpoint. Actual source traces
match the selected graphs: collector724, reader1230, classifier37, entity76,
cookie4, insertion117, append12/destruction27, predicate7 and suppression10.
Public-entry behavior assertions remain separate
from supplementary trace coverage.

Collector fixtures include optional/fallback paths, all growth sites, genuine
per-site x87 origins, nonfinite classification, cold properties and partial
numeric writes. The real compact baseline runs through collector and insertion
source with three allocations/copies, successive 4/8/12-byte capacities, exact
old releases and final 12-byte cleanup before consuming its raw override.
Reader fixtures cover cold setup, nonfinite operands, live math-call
mutations, pair/recent loops, allocation terminals and empty-descriptor aliases.
The required cache/Feedback overloads also enter the actual larger reader in
connected query/early-return cases, with the completed-reader callback rejected.
The reader enters the real empty-ring collector and both predicate outcomes,
checking the reason1/entity branch with completed-predicate callbacks rejected.

ADDPS29 and SUBPS30 use the shared full-width captured-state FP protocol.
Their separate suite passes 9,521 checks over exact single-instruction test
adapters, with mixed lanes, NaNs, rounding, DAZ/FTZ, sticky status and malformed
or stale effects. Unmasked delivery cases are protocol probes; the hardware
test adapters reject unmasked controls. No numerical test backend is linked
into production libraries.

Independent Capstone 5.0.9 byte/source reviews match all selected addresses,
instruction operands, call sites and declared wrapper changes in the pinned
core `682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Collector and reader cover 2,926 and 4,989 selected instruction bytes. No
original core or game instructions were executed. Source/input checks retain
the 33 recovered and 225 third-party hashes; test adapters remain outside
production libraries.

## Remaining frontier

Worker adoption, remaining selection/update bodies, vector source adoption, actual
runtime FP/environment acquisition and named engine/CRT/math bindings remain
unfinished. Native fault/SEH/unwind and gameplay acceptance are not established.
The excluded exponent table still blocks the complete reconstructed DLL;
the portable runtime continues to use the original precompiled core.
