# Native feedback readers and shared state

The feedback graph now includes the complete selected native collector at
`414C3840` and larger reader at `413FE970`. Separate source bundles enter these
bodies through the actual cache CALLs. The older explicit-boundary APIs remain
available for their own contracts; the required-source overloads do not fall
back to completed collector or reader callbacks.

| Component | Selected instructions | Current suite checks |
| --- | ---: | ---: |
| Collector `414C3840` | 724 | 6,321 |
| Larger reader `413FE970` | 1,230 | 6,213 |
| Shared-condition classification `42026D1B` | 37 | 92,965 |
| Shared-FP entity query `413130E0` | 76 | 1,055 |
| Shared-condition cookie `41DA7C5C` | 4 | 125 |
| Pointer insertion `412F0F50` | 117 | 833 |

The classifier, entity query and cookie modernize earlier native bodies by
retaining shared conditions or FP state. They are not additional unique binary
functions beyond their existing addresses. Pointer insertion is validated as
an independent native entry; its adoption in collector/reader is subsequent
work at this checkpoint.

## Collector and larger-reader source

Collector724 retains all 37 actual CALL sites, its cold initialization, checked
physical stack and FS0, packed/scalar work, ring traversal, raw flag equality,
optional input and fallback passes. Property lookup and all 16 float
classification sites enter recovered source directly. Its supported actor and
property-offset guard domains remain explicit. Atan2, fmod, growth and CRT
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
calls. Exact runtime/engine, selection, update and remaining vector/math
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

## Validation and evidence

All 17 focused native suites pass **3,720,930 authored checks** with MSVC x86
19.44.35229 and strict SSE2 options. This is a focused combined record, not a
rerun of all tests in the historical 80-suite checkpoint. Actual source traces
match the selected graphs: collector724, reader1230, classifier37, entity76,
cookie4 and insertion117. Public-entry behavior assertions remain separate
from supplementary trace coverage.

Collector fixtures include optional/fallback paths, all growth sites, genuine
per-site x87 origins, nonfinite classification, cold properties and partial
numeric writes. The real compact baseline runs through collector source and
an authored growth boundary before consuming a raw override and releasing
storage. Reader fixtures cover cold setup, nonfinite operands, live math-call
mutations, pair/recent loops, allocation terminals and empty-descriptor aliases.
The required cache/Feedback overloads also enter the actual larger reader in
connected query/early-return cases, with the completed-reader callback rejected.

Independent Capstone 5.0.9 byte/source reviews match all selected addresses,
instruction operands, call sites and declared wrapper changes in the pinned
core `682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Collector and reader cover 2,926 and 4,989 selected instruction bytes. No
original core or game instructions were executed. Source/input checks retain
the 33 recovered and 225 third-party hashes; test adapters remain outside
production libraries.

## Remaining frontier

Worker adoption, the remaining selection/update/vector helpers, actual
runtime FP/environment acquisition and named engine/CRT/math bindings remain
unfinished. Native fault/SEH/unwind and gameplay acceptance are not established.
The excluded exponent table still blocks the complete reconstructed DLL;
the portable runtime continues to use the original precompiled core.
