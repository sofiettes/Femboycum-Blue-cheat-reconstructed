# Neverlose

Launcher, local server, historical CS:GO runtime wrapper, and ongoing native
source reconstruction for Neverlose.

## Download

For a compiled portable bundle, download `Neverlose-1.1.6-Windows.zip` from
[release 1.1.6](https://github.com/sofiettes/Neverlose-Blue-cheat-reconstructed/releases/tag/v1.1.6-neverlose).
Extract the complete `Neverlose` folder and run `NeverloseLauncher.exe`.
The launcher, local server, DLL, and injector are included together; a supported
legacy CS:GO installation is still required.

When updating an existing installation, close its game, launcher, and server
first, back up `nl_cloud`, and replace only the runtime files. Keep existing
profiles and data links. The release ZIP contains no personal profiles.

The 1.1.4 and 1.1.5 downloads also have rebuilt Neverlose launchers and runtime
filenames. Their release pages link the corresponding `-neverlose` source tags;
the original tags remain available as historical snapshots.

| Component | Source | Status |
| --- | --- | --- |
| Desktop launcher | [launcher](launcher) | Svelte / Tauri; NL branding, GitHub link and Support me dialog |
| Local server and parser | [runtime/server/rust-server](runtime/server/rust-server) | Rust; local HTTP and WebSocket service |
| Wrapper and injector | [runtime](runtime) | C++ source; requires the separately supplied original core |
| Native reconstruction | [Neverlose](Neverlose) | Recovered ordinary components and connected tests; full core unfinished |

I reconstructed the [standalone native `fmod` body](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#native-fmod-source):
251 selected instructions, including its input loaders, all sixteen dispatch
slots, repeated remainder instructions and error postprocessing. Tests use
individual instruction semantics with explicit native checker/reporting
boundaries. I connected it to normalization, angular difference, generation,
selection, collection, Compact and Update, with the required math component
passed through Lookup, Entry and History. Thirteen join suites cover these routes.
I connected the Reader's nine remaining calls and propagated the required math
component through both caches and the candidate feedback entry. The seven
modern shared-state owners now have explicit source routes for all 28 identified
remainder calls. Live runtime bindings and the full core remain unfinished.
Updates are published directly to `main`.

I connected the native error-context allocation route through handler lookup,
decoding, indexed helpers, frame/record cleanup and conditional linking. Its
[source and validation record](Neverlose/research-tools/ERROR_CONTEXT_COMPOSED_EVIDENCE.md)
covers 611 selected instructions in 22 entries, with a 479,052-check paired
source pass. The repository compatibility pass completed 17 software-only
programs and 1,527,601 checks, with testing-on and testing-off builds verified. Remaining lower routines and live runtime integration are explicit
dependencies.

I also exposed the existing native classifier and rounding helpers as ordinary
source entries for the remaining math reconstruction, with explicit rounding
instruction metadata and checked physical frames.

The [point-calculation pipeline](Neverlose/research-tools/POINT_CALCULATION.md)
now has tested ordinary source, including its 128-sample logic, geometry, scalar
and final point policy. [Point construction](Neverlose/research-tools/POINT_CONSTRUCTION.md)
and the [feedback collector/readers/candidate stage](Neverlose/research-tools/TARGET_FEEDBACK.md)
also have connected source fixtures. The [per-candidate worker](Neverlose/research-tools/POINT_WORKER.md)
connects these components with its row selection, ranking and centroid logic.
The [final target selector](Neverlose/research-tools/TARGET_SELECTION.md) also
has tested ordinary source, including its marking and literal ranking rules.
The [population/flag helpers](Neverlose/research-tools/CANDIDATE_POPULATION.md)
and [worker probe](Neverlose/research-tools/POINT_WORKER_PROBE.md) also have
reviewed source; the worker uses the recovered probe by default.
The [task dispatcher](Neverlose/research-tools/CANDIDATE_DISPATCH.md) invokes
that real worker, and the selector defaults now use both recovered helpers.
[Candidate storage](Neverlose/research-tools/CANDIDATE_STORAGE.md) covers the
seven reserve, move and destruction bodies with their native ownership order.
[Eligibility and history update](Neverlose/research-tools/CANDIDATE_ELIGIBILITY.md)
also have tested source, including the real relation and type getter.
[Candidate construction](Neverlose/research-tools/CANDIDATE_CONSTRUCTOR.md)
connects record initialization and insertion to the recovered storage and
population bodies. Its default collector now calls the recovered
[collection/filtering](Neverlose/research-tools/CANDIDATE_ENTRY_COLLECTION.md)
and [history selection/preparation](Neverlose/research-tools/CANDIDATE_HISTORY.md)
implementations, including their real window and matrix dependencies.
Explicit baseline routes now connect the
[entry test](Neverlose/research-tools/CANDIDATE_ENTRY_TEST.md) to recovered
[state processing and client correction math](Neverlose/research-tools/CANDIDATE_ENTRY_STATE.md).
The enclosing [candidate builder](Neverlose/research-tools/CANDIDATE_BUILDER.md)
now calls these baseline construction and dispatch components directly.
The baseline worker also defaults to recovered history preparation, state
construction and matrix processing with live argument and stack bindings.
[Primitive-bank construction and storage growth](Neverlose/research-tools/CANDIDATE_PRIMITIVES.md)
now have tested source, including their matrix/shape policy and real allocation,
fill, copy and disposal sequence. Their complete native entries now own real
stack frames, returned registers, POPs and RETs. The [native helper cluster](Neverlose/research-tools/CANDIDATE_NATIVE_LEAVES.md)
adds the complete suppression, fast-gate, geometry and shared classifier entries.
The scale entry also owns its initialized TLS/cache reads and native frame.
[Early candidate preparation and settings](Neverlose/research-tools/CANDIDATE_PREPARATION.md)
now call the recovered history, state and primitive-bank components directly
and retain the native damage, override and sample-count policy. The first
preparation and matrix selector also have complete selected native entries;
their Worker default connections remain unfinished.
The [shared native call data](Neverlose/research-tools/CANDIDATE_NATIVE_ABI.md)
tracks current stack bytes, captured call phases and deferred register values.
Partial register writes retain unknown preserved bits until they are consumed.
The shared primitive-entry context now supplies lazy call metadata to the
generator, bank and helper bindings.
The [context-table and history-index helpers](Neverlose/research-tools/CANDIDATE_CONTEXT_NATIVE.md)
also have complete native stack and register routes with tested return paths.
The [native generator](Neverlose/research-tools/CANDIDATE_CONTEXT_GENERATOR.md)
now owns its real growth, classification, movement, trace and resource helpers,
including the entry-aware angle route. Its six sine/cosine calls now receive
immutable incoming register metadata and read actual stored arguments; the
angle helper also reads its degree factor and sign mask from live checked
storage. The [history lookup](Neverlose/research-tools/CANDIDATE_CONTEXT_LOOKUP.md)
calls that generator directly with shared register and stack data. The complete native [State matrix processor and client correction graph](Neverlose/research-tools/CANDIDATE_ENTRY_STATE.md)
now owns its actual saved registers, aligned stack, live constants and return
paths. The complete 780-row State constructor now also owns its native saves,
aligned frame, actual engine/formatter calls, virtual FS0 and RET12, with a
dedicated 331-check suite. Argument-range regressions also check low-byte
options, wrapped stack addresses and the unchanged object-clock path. The complete [native Time graph](Neverlose/research-tools/CANDIDATE_HISTORY_TIME_NATIVE.md)
now connects the time getter, settings controller, resource predicate and tick
calculation to the real query/resource helpers. It owns its native stack,
current registers, live constants and return paths, with a dedicated 1,294-check
suite. The complete [native EntryTest controller](Neverlose/research-tools/CANDIDATE_ENTRY_TEST.md)
now owns all 652 selected nodes, its actual native frame and return paths, and
all five real State processing calls. Its 10,799-check suite uses the real
Time, context/index/lookup, generator and client correction graph. The complete
[native History entry preparation](Neverlose/research-tools/CANDIDATE_HISTORY.md#complete-native-entry-preparation)
now owns its 592 selected nodes, 19 CALL sites, current register/stack state and
return path. Its 3,970-check suite joins the real EntryTest, Time, constructor
and all five State/client paths. The complete [native first preparation and matrix selector](Neverlose/research-tools/CANDIDATE_PREPARATION.md#complete-native-first-preparation-and-selector)
now own their 307/71 selected rows and eight CALL sites, using the real Scale,
History and primitive-bank graph. Their two suites add 10,513 checks while
retaining the earlier ordinary algorithms. The complete
[native Settings entry](Neverlose/research-tools/CANDIDATE_PREPARATION.md#complete-native-settings)
now owns its 221 selected rows and both real runtime-math calls, including
argument-memory changes that affect later policy reads. Its 1,217-check suite
runs with the [shared FP state and recovered math source](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md).
The Settings checkpoint passed 66 suites and 381,920 checks. Complete native
Worker adoption, runtime FP/reporting bindings and gameplay remain unfinished. The [native final-preparation parent](Neverlose/research-tools/CANDIDATE_FINAL_PREPARATION.md)
now connects the bank, scale, leaf and State entries and owns its stack probe,
current registers, shared frame and return paths. Worker adoption remains in progress.
The [type-object getter](Neverlose/research-tools/CANDIDATE_ELIGIBILITY.md#native-type-object-entry)
also has a native entry for its 31 selected rows, with 544 checks covering its
stack, TLS lookup and return behavior.
The [Worker condition and member getter](Neverlose/research-tools/CANDIDATE_NATIVE_LEAVES.md#worker-condition-and-member-getter)
now also own their complete 26/2-row native entries, actual checked reads,
partial/full register results and plain returns. Their 1,708-check suite passed
with the preceding 67-suite / 383,628-check checkpoint. The shared FP state now
also accepts [register UCOMISS](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#register-ucomiss),
with 1,198 checks for the instruction contract and two selected Feedback compare
suffixes. That preceding checkpoint passed 68 suites and 384,826 checks,
retaining all 67 earlier counts.
The [native feedback query](Neverlose/research-tools/TARGET_FEEDBACK.md#native-feedback-query)
now owns all 74 selected wrapper rows at `41B72A10`, including its physical
output memory, actual virtual-call timing, cookie and RET4. Its 4,445-check
suite passed with the native-query checkpoint of **69 suites / 389,271 checks**,
with all 68 earlier counts unchanged. The two virtual algorithms and runtime
acquisition remain explicit dependencies.

The shared FP state also accepts [five scalar SSE operations](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#five-scalar-sse-operations):
ADDSS, SUBSS, SQRTSS, DIVSS and CMPSS predicate 01. Their **2,368-check** suite
covers the instruction contracts and eleven selected scalar sites in prescreen
and adjustment fixtures. Added to the preceding checkpoint, this totals
**70 suites / 391,639 checks**. The numeric adapter remains test-only and
requires masked supported MXCSR settings.

The [108-byte x87 image component](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#108-byte-x87-images)
serializes and restores the complete protected-mode image using the existing
shared FP state. Its two suites contribute **1,692,962 checks**; together with
the scalar checkpoint, the total is **72 suites / 2,084,601 checks**. The
processor profile is explicit: observed AMD behavior at the proven normal
source join, with genuine virtual origin and reserved-bit inputs. Complete
native Feedback, remaining math, Worker adoption, general unmasked
FP and runtime/gameplay integration remain unfinished.

The [native resource getter](Neverlose/research-tools/TARGET_FEEDBACK.md#native-resource-getter)
and [recursive property lookup](Neverlose/research-tools/TARGET_FEEDBACK.md#native-property-lookup)
now run directly inside the [native armor entry](Neverlose/research-tools/RAY_TRACE_TRANSFORMS.md#native-armor-entry).
The armor source covers 779 selected cold and warm instructions, including its
physical stack, FS0 registration, partial AL results and bitwise vector work.
Engine, CRT and diagnostic formatter bindings remain separate dependencies.

The shared FP state accepts [FLD m32](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#ordinary-fld32)
as opcode 27. The complete [native adjustment entry](Neverlose/research-tools/RAY_TRACE_TRANSFORMS.md#native-adjustment-entry)
now owns all 402 selected cold and warm rows, its physical frame and raw80
return, with direct armor, resource and property source calls.

[Packed MULPS](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#packed-mulps)
adds opcode 28 for a single four-lane operation. [Memory UCOMISS](Neverlose/research-tools/NATIVE_RUNTIME_MATH.md#memory-ucomiss)
extends the existing opcode 21 with captured four-byte operands and all three
selected memory comparison sites. Shared input reads also retain their owners
across callbacks while preserving lazy snapshot phases.

The [native prescreen and secondary factor](Neverlose/research-tools/NATIVE_PRESCREEN_AND_SECONDARY.md)
now own their 185/99 selected instructions, physical frames, FS0 state and
returns. Both call the recovered adjustment and property source directly.
The original core can be recovered for local static research from the pinned
release using the [verified extractor](tools/extract_release_core.py), with
output kept outside the source checkout. Native Feedback and Worker
integration remain unfinished at that checkpoint. The two new suites pass 2,321 checks; together
with four relevant regression suites, the focused pass totals **six suites /
3,589,001 checks**. See the [current validation](Neverlose/VALIDATION.md#native-prescreen-and-secondary-factor-2026-11-28).

The [native Feedback and cache path](Neverlose/research-tools/NATIVE_FEEDBACK_ENTRY.md)
now adds Feedback83, both cache wrappers, compact149 and gate88 source, directly
joined to the query and prescreens. Their four suites pass 19,946 checks over
387 reached instructions. Native collector/larger-reader algorithms, Worker
adoption and runtime/gameplay remain unfinished.

The [native collector and larger reader](Neverlose/research-tools/NATIVE_FEEDBACK_READERS.md)
now own their selected 724/1,230-row graphs, including cold initialization and
physical return paths. Required source bundles connect these entries through
the caches. Shared classification/entity/cookie helpers preserve current
condition and FP state. Pointer insertion is connected through the collector
and reader; the reader also uses the real time predicate. Append/destruction,
suppression and packed add/subtract have focused native validation.
That focused checkpoint passed **21 native suites / 3,732,211 checks**.
Remaining helper algorithms, Worker/runtime adoption and gameplay remain open.

The [native selection/update policy route](Neverlose/research-tools/NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md)
now owns selection852 and update761, connected through Feedback, caches and
the larger reader. Selection enters its recovered angle/direction helpers;
update enters real filter, resource and shared policy helpers. Bounds527 and
rotation106 also have validated source entries. The remaining history/scalar
dependencies and runtime/gameplay integration continue.
The required update route now enters real history634, bounds527 and scalar978
source. [Entry test738 and time83](Neverlose/research-tools/NATIVE_FEEDBACK_CONNECTED_HELPERS.md)
also have independently tested shared-state entries. The preceding combined
checkpoint passes **49 native suites / 3,856,037 checks**. The required entry-test
route also uses real history-index79; primary trace103 and matrix746 have
independently reviewed source entries.
The preceding nested history/entry and scalar/primary connections pass **seven
focused suites / 13,951 checks**.
The preceding connected lookup/matrix/trace checkpoint passes **20 focused suites /
48,136 checks**. Required connected routes enter real index, lookup and all
five matrix children through History; Update also requires Scalar's recovered
trace pair. Lookup278, generator421 and without-target768 have independently
reviewed bodies. Their remaining native boundaries and each fixture's scope
are recorded in [validation](Neverlose/VALIDATION.md).
The preceding outer/generator checkpoint passes **17 affected suites / 39,699
checks**. It closes the required bundle through Feedback, both caches
and the reader. EntryTest's connected route also requires the real generator;
its generated-record case reaches all five matrix calls. The independent
target-gate112 body is tested.
The preceding checkpoint passes **13 affected suites / 21,622 checks**. Its Scalar
connected bundle also enters recovered Gate112, Factor338
and Loss505. Its 1,172-check join includes one path through all three helpers;
Update requires that bundle through the reader, caches and Feedback. Remaining
native pow, relation/exit and runtime dependencies are explicit in that record.
The preceding growth/exit checkpoint passes **21 affected suites / 52,228 checks**. Required
Lookup/Generator now enters recovered Growth106, and Scalar/Loss enters
Exit532 with real Filter/Primary source. The full Scalar join passes 1,283
checks and Lookup/Generator/Growth passes 2,969. See the
[growth and exit source record](Neverlose/research-tools/NATIVE_HISTORY_GROWTH_AND_SCALAR_EXIT.md)
for validation and remaining movement, relation and runtime dependencies.

The standalone [movement trace helper](Neverlose/research-tools/NATIVE_MOVEMENT_TRACE.md)
now passes **4,833 checks** across all 132 selected instructions. Its complete
movement parent and Generator connection remain under reconstruction; this
standalone run is separate from the connected checkpoint above.

The complete [candidate relation941](Neverlose/research-tools/NATIVE_CANDIDATE_RELATION.md)
now passes **5,383 checks** and enters source at both of Loss's original CALL
sites. The required bundle carries it through Scalar, Update, the reader,
caches and Feedback. Its affected checkpoint passes **16 suites / 28,736
checks**, including a 1,062-check Loss/Relation join. Native movement and
remaining runtime helpers remain open.

The preceding combined source checkpoint passed **80 selected test suites /
8,075,041 checks**. See the [validation record](Neverlose/VALIDATION.md#native-adjustment-and-shared-fp-state).

The complete ragebot, resolver, anti-aim and native input
integration remain unfinished. The portable release continues to use the
original compiled core.
The [wrapper baseline audit](Neverlose/research-tools/WRAPPER_BASELINE.md)
records how startup patches and runtime bindings affect the raw-core component
proofs. Those changes are being reconciled before native integration claims.

I paused the next cleanup extension after its source review, strict compile/link and
20 Python reference profiles. The [paused research snapshot](Neverlose/research-tools/source/error-context-cleanup/README.md)
includes the draft source, saved results and 33 unevaluated input profiles.
Full C++ behavior validation remains pending.

## Build

The launcher requires Bun, Rust, the Windows SDK, and MSVC C++ build tools:

```powershell
cd launcher
bun install --frozen-lockfile --ignore-scripts
bun run check
bun run tauri build --no-bundle --target x86_64-pc-windows-msvc
```

See [launcher instructions](launcher/README.md) and
[server / wrapper instructions](runtime/BUILDING.md) for prerequisites and
private runtime inputs. The launcher expects its server, DLL, and injector
beside it. Preserve existing `nl_cloud` profiles when replacing runtime files.

## Native reconstruction

The original native core is still a precompiled binary, not recovered source.
It is excluded from the Git source tree, as are private binary seed inputs,
compiled runtime outputs, user profiles, logs, and certificates. The portable
release combines the compiled launcher and server with the separately supplied
original precompiled runtime. That native core is binary-only and is not
relicensed as project source.

The separate experimental reconstruction currently cannot build its full DLL
because `uniform_random_exp_tables.inc` is withheld. Its independent component
tests do not establish complete game integration. See
[reconstruction build status](Neverlose/BUILDING.md) and
[recorded validation](Neverlose/VALIDATION.md).
The [combat reconstruction map](Neverlose/research-tools/COMBAT_FRONTIER.md)
separates recovered components from the unfinished resolver, ragebot and
anti-aim pipeline.

## Support me

The launcher includes copy buttons for the public addresses on
[my profile](https://e-z.bio/sofiette):

| Currency | Address |
| --- | --- |
| Litecoin | `ltc1qlydpjsmtcw472v59nwluxmc0c5z8aenwrwxnmv` |
| Bitcoin | `bc1q79k2stu4lwhhwnw8x65laqt2ut84gnq0qkxlq6` |
| Ethereum | `0xbAaE14aa90f98f0F380Dc65f94CF0293738558F2` |

## License and provenance

Project source is provided under [GPL-3.0](LICENSE). Distinct third-party
components retain their own licenses and notices; see
[third-party notices](THIRD_PARTY_NOTICES.md). Existing upstream source names
and authorship notices are preserved. The imported runtime snapshot is recorded
in [its manifest](runtime/IMPORT_MANIFEST.json).

Publishing launcher, wrapper, and server source does not make the original
closed-source native core open source or establish rights to redistribute it.
