# Native shot feedback collector

`fc_shot_feedback` reconstructs the supported ordinary flow of `0x414B6A00`
from the October 22 core. It collects inputs for later shot-result processing;
it is not an opponent resolver or complete ragebot.

The core SHA-256 is
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Installed IDA Pro 9.4 corroborated 1,606 selected instruction rows: 1,258 in
the collector, 127 in its append/growth helper and 221 in the selected consumer.
The source models the collector through explicit event, engine, environment
and append effects. It contains no game pointers or native allocator.

## Record projection

Each record has one 32-bit tag and five initially zero payload words, 24 bytes
in total. Payload offsets below are relative to the record:

| Event | Tag | Payload |
| --- | --- | --- |
| `weapon_fire` | 1 | `+4`: weapon string hash |
| `bullet_impact` | 2 | `+4/+8/+C`: x/y/z binary32 bits |
| `player_hurt` | 3 | `+4`: converted victim; `+8`: hitgroup; `+C`: damage; `+10`: health; `+14`: weapon hash |
| `player_death` | 4 | `+4`: converted victim |

An empty pending-shot range returns before reading the event. Event names and
weapon names use signed-byte DJB2, seed 5381, stopping at the first NUL as the
native strlen path does. An empty event name returns; an empty weapon hashes
to 5381. Hash collisions receive the same selected branch, without an extra
string-equality filter.

Fire, impact and hurt compare a converted event actor with the local player.
Their getter/query order differs and is preserved. Death has no local actor
filter. The appended record is published zeroed before later getters. All three
impact coordinates are read before any coordinate payload writes. Hurt writes
victim, damage, hitgroup, weapon hash and health in that observed order.

## Explicit boundaries

Eight native environment checks have a supported ordinary branch and opaque
indirect mismatch paths. `environment_matches(stage)` exposes each separately;
false throws `UnsupportedShotFeedbackPath` at that exact stage. It is not
converted into a successful no-op. Hurt and death append before their final
check, so an unsupported path retains the already inserted zeroed record.
Later getter failures likewise retain earlier writes.

The appender copies the supplied initial record into caller-owned storage and
returns a stable reference for this invocation. Reentry and concurrent storage
mutation are unsupported. Allocation failure propagates under that storage's
own guarantee. Native vector growth, allocator failures and exception classes
are not claimed to match. Typed adapters require valid readable string views;
they do not reproduce native null/invalid-pointer behavior.

The floating interface accepts binary32 values. Native getter results travel
through x87 ST0 and temporary extended storage; arbitrary extended values,
nondefault x87 control words and full floating-status parity remain outside
this adapter's domain. Callback failures propagate without rollback, an explicit
C++ model policy rather than a recovered native exception guarantee.

## Validation and integration

The independent MSVC x86 target `fc_shot_feedback_tests` passed **340 authored
checks** under `/W4 /WX /fp:strict`. Cases cover all four events, early/nonlocal
gates, all eight unsupported checks, zeroed append and exact effect/write order,
post-append partial records, signed-byte/NUL hashing, coordinate bits, and
getter/append failures. No original code or game traffic was executed.

The selected consumer joins these events to pending shots and calls
`0x414C0A50` for result classification. That classifier, pending-shot integration,
native event/engine adapters and live gameplay validation remain outstanding.
See [the combat map](COMBAT_FRONTIER.md).
