# October 22 combat reconstruction frontier

The playable release still uses the original precompiled native core. There is
no complete reconstructed opponent resolver, ragebot, or integrated anti-aim
system. Existing anti-aim math/state models and record-cleanup slices are
separate from reconstructing those full gameplay features.

This map records selected native relationships in the exact core with SHA-256
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`,
mapped at `0x412A0000`. These are core virtual addresses, not portable exports.
Installed IDA Pro 9.4 corroborated 516 selected core rows at 509 unique addresses
and 186 client-profile rows for the command/hook map. A separate shot collector/consumer checkpoint
corroborated 1,606 rows. No original core or game code was executed.
A separate aim/fire and pending-shot producer pass corroborated 1,230 rows
across 25 bounded slices.

```mermaid
flowchart TD
    A[ClientMode slot 24] --> B[415AB8E0 command shim]
    B --> C[41595380 command update]
    C --> D[414AE770 conditional combat wrapper]
    D --> E[4147A2A0 aim/fire owner]
    E --> M[414BA1E0 pending-shot producer]
    C --> F[41367250 anti-aim owner]
    F --> G[41360E20 inverter decision leaf]
    H[4157105E event listener call] --> I[414B6A00 feedback collector]
    I --> J[24-byte tagged event queue]
    J --> K[414C0590 pending-shot consumer]
    M --> K
    K --> L[414C0A50 result classifier frontier]
```

The arrows identify selected call/data relationships. They do not prove all
predicates, complete function extents, target-ranking semantics, or successful
gameplay. Large opaque functions have not been forced into guessed pseudocode.

## Command and anti-aim path

The installed x86 `client.dll` has SHA-256
`183d42fac8a4ecc24dc02edf5f09122f37fe9e7533ca093a867718b25cfdeb03`.
Its wrapper-selected pattern identifies the `ClientModeCSNormal` object and
vtable. Vtable byte offset `0x60` (slot 24) targets client RVA `0x276D20` with
float/pointer arguments, Boolean AL return and RET 8. The core installer
publishes shim `0x415AB8E0`, which forwards three arguments to `0x41595380`.

The command update stores its command-shaped argument, emits the `createmove`
event, conditionally invokes the combat wrapper, calls the anti-aim owner, and
later emits `createmove_run`. The anti-aim owner has two direct calls to the
already modelled inverter leaf. This connects the isolated model to a real
owner; it does not reconstruct that owner's full angle, movement or packet logic.
The complete command layout and combat enable/configuration predicates remain
under investigation.

The aim/fire owner invokes a candidate builder at `0x41493C80`, then a selector
at `0x41477AF0` over observed `0x170`-byte records. Selected paths share pending
shot producer `0x414BA1E0`. Candidate construction at `0x4149B660` and worker
dispatch at `0x41494D80` are the next targeting frontiers; their fields are not
yet labelled as damage, hitchance, or completed target-ranking logic.

## Shot feedback path

The collector returns immediately when the pending-shot range is empty. It
appends zeroed 24-byte events with four tags: weapon fire, bullet impact, player
hurt and player death. Fire/impact/hurt filter the actor against the local
player; death has no corresponding local-actor filter. Hurt and death append
their record before a final environment guard. Failed opaque environment paths
must remain explicit unsupported paths, with prior effects retained.

The consumer joins weapon hashes and victim/target indices to pending shot
records, gathers impact triples, and forwards selected hurt/impact data to
`0x414C0A50`. Pending records have observed stride `0xF1A0` and processed/expected
counters at `+0x44`/`+0x40`. The called classifier's outcome and subsequent state
consumers still need reconstruction. Event collection alone establishes no
opponent-resolver update. Local anti-bruteforce hurt tails are a separate path.
The producer independently writes the matching target index at `+0x18` and
weapon hashes at `+0x9C`/`+0xA0`, establishing this producer/consumer join.

The independently buildable [collector](SHOT_FEEDBACK_RECONSTRUCTION.md) now
preserves those gates and field writes through explicit adapters. The next
implementation work follows pending-shot production and consumption, result classification,
target generation/selection, and the full anti-aim owner. Existing callback and
transport tests do not establish completion of any combat feature.
