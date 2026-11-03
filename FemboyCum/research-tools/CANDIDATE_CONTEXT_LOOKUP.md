# Native candidate history lookup

The selected lookup at `0x4135F0E0` now calls the complete recovered generator
through the same native call state. It owns its four saves, local reservation,
actual engine calls, cookie comparison, POPs and RET4. ECX and the requested
index come from actual caller state; no typed argument overlay is installed.

The fixed-page and PEB reads remain in order. The working wrapper removes the
raw checksum arithmetic and forces its branch, while the surviving 79A719 MOV,
local spill and CMP load still occur. The runtime entity-list operand is
consumed at its surviving MOV, with no captured raw-token fallback.

The entity table is loaded before its index PUSH. The indirect target follows
that PUSH and precedes the CALL's own return store, so both kinds of aliases
remain visible. Integer returns define EAX after opaque completion; the actor
predicate defines only AL. Later receiver, cache, limit and stack operations
use current returned EDI, ESI, EBP and ESP.

The accepted-actor cache is written before nonpositive-index exits. When more
history is needed, source counts completed segments, PUSHes their total and
issues the generator CALL at `0x4135F495`. The generator owns its entire prefix
and RET4. Lookup then reloads its saved context through current ESP and uses
the generator-restored EBP as its scan limit. Reverse scanning retains the
native DEC/JLE overflow behavior.

The 581-check lookup suite covers actual primitive routes, partial AL without
unused EAX input, changed returned registers and stack, target/argument aliases,
retained reads, cookies and failure prefixes. Its missing-frame case enters the
real generator and checks all four saves and SUB6C before the required pure
frame input fails. There is no replacement generator symbol or policy result.

The separate 196-check joined suite runs real generation, growth, allocation,
copy, disposal, classification, movement and angle source before lookup selects
the resulting record. Saved-generator-BP and saved-context mutations have
distinct selection results. Other cases distinguish generator RET failure from
outer RET failure and verify actual throw prefixes. Movement and command/model
acceleration also match independent literal velocity/position calculations.

Actual engine discovery, general FP status/traps, native unwind, the enclosing
final preparation and complete Worker/gameplay integration remain unfinished.
The portable release continues to use the original compiled core.
