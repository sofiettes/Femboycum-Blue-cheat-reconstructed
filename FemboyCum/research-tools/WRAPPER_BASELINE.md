# Raw core and working-wrapper behavior

The working package initializes the original core through the runtime wrapper.
The published component checkpoints reconstruct selected ordinary paths from
the unmodified core image. Their static proofs and authored tests establish
those paths; reproducing the working package also requires the wrapper's
instruction changes, runtime bindings and initialization behavior.

The [startup code](../../runtime/neverlose/main.cpp) calls `fix_dump()` before
the core entry point. Inside [that initialization](../../runtime/neverlose/fix_dump.cpp),
environment replacements precede interface, convar and signature bindings.
The NOP table is applied next, followed by memory dispatch changes and the
listed unconditional branch writes. Later startup hooks also need to be
included in the complete integration contract.

## Confirmed differences

| Site | Raw core | Wrapper source |
| --- | --- | --- |
| Builder `0x41493FCF` | Conditional page-checksum branch | Writes `EB`, making the branch unconditional |
| Preparation `0x413F3D2F` | Conditional branch following the checksum comparison | Writes `EB`, so checksum failure also reaches the ordinary continuation |
| Entry test `0x414000DB` | Conditional page-checksum branch | Writes `EB`, making the branch unconditional |

The [NOP table](../../runtime/neverlose/nops.h) also removes checksum-folding
arithmetic. The surviving builder and preparation immediate is `0x79A719`,
which differs from the folded raw-core values. Original page reads and surviving
local stores still matter for read order, aliases and failure prefixes.

The wrapper binds the builder and preparation entity-list operands to the
actual `VClientEntityList003` interface. It also replaces captured convar
operands, including the updater/window `sv_maxunlag` sites. Raw-image operand
values identify the captured disassembly; native integration must acquire the
corresponding runtime objects.

PEB replacement sites use the wrapper's allocated, zero-backed block with
byte `A8` set to `20`. This is a supplied wrapper environment, rather than a
claim about the current process's normal PEB. The CPUID and shared-data
replacement paths have their own initialization contracts.

These findings come from static wrapper source and byte/branch joins. They do
not claim that the original core, patches or a game session were executed as
part of component validation.

## Current integration work

The [worker](POINT_WORKER.md), its [nested probe](POINT_WORKER_PROBE.md) and
[dispatcher](CANDIDATE_DISPATCH.md) provide explicit baseline paths. Required
trace operands remain lazy at the surviving native MOVs. Both main and
scheduled claims call the real baseline worker with the same provider. Tests
include actual queued execution and concurrent helper participation. Other
named worker dependencies still require their operative contracts.

The worker's baseline history-preparation default now calls the real recovered
preparation with the same operand provider and required child-frame, storage,
history and state inputs. The full outgoing time/option pair, retained option
upper bytes and held-candidate behavior remain visible through shared views.
The checked caller-stack accessor serves those arguments during preparation;
later reads require actual current ABI bytes. Return addresses, register saves
and later arguments are supplied memory inputs, with missing bindings failing
at consumption. Worker and dispatcher validation passes 4,159 and 4,484 checks,
including the real history/state chain and a closed-reader stack alias. These
fixtures establish the exercised source paths; native ABI acquisition and live
integration still need their actual runtime providers.

The [entry-test controller](CANDIDATE_ENTRY_TEST.md) and
[state/matrix processor](CANDIDATE_ENTRY_STATE.md) now connect directly through
explicit operative APIs. [History selection/preparation](CANDIDATE_HISTORY.md)
uses the actual updater, entry test, state constructor and five processing
paths with the same required bundle and shared storage. The preparation check
is a six-byte CMP at `0x413F3D29` followed by the single JE at `0x413F3D2F`.

[Eligibility](CANDIDATE_ELIGIBILITY.md) consumes the actual `game_type` operand.
The [collector](CANDIDATE_ENTRY_COLLECTION.md) routes all reached window and
selector calls to their baseline implementations. The
[constructor](CANDIDATE_CONSTRUCTOR.md) connects that real collector and the
baseline population body; its owned inline bodies have no startup byte changes.

The [population/window component](CANDIDATE_POPULATION.md) now provides
explicit baseline entry points using a required, lazy runtime operand binding.
Its raw reference entry points share the calculation policy. The selected
eight-row patch overlap changes the effective PEB input and convar operand;
fixtures retain the surviving scratch stores and verify missing-input behavior.

The [enclosing builder](CANDIDATE_BUILDER.md) now calls the baseline eligibility,
constructor and dispatcher with required runtime inputs. Other remaining
worker/runtime dependencies retain their explicit contracts. Raw proofs and
their source/test receipts remain
separate from proofs of the wrapper's effective behavior.

Baseline integration must preserve the surviving instructions and local bytes,
resolve actual runtime operands and apply the established startup order. A
synthetic shared-data value that satisfies a removed raw guard does not prove
that integration. The complete source-built core and gameplay acceptance remain
unfinished.
