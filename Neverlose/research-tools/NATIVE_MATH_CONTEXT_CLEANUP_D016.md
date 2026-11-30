# Thirteen-field context cleanup: 0x4204D016

The selected body spans `0x4204D016` through its plain `RET` at `0x4204D113`:
88 instructions, 254 bytes, and 101 conditional normal-flow edges. It contains
thirteen five-byte calls to `0x4203D838`. This source reconstructs the caller;
the lower binding remains explicit at every reached call.

The study targets legacy CS:GO from 2023. An exact original game build and
Neverlose release have not been established from the available evidence.
The repository package version does not identify either original build.

## Current operands and actual calls

After the genuine `MOV EDI,EDI`, saved EBP/ESI publications, and physical formal
load, the caller tests the initial ESI once. A null formal skips every field.
Each reached stage then loads its field using current ESI and compares current
EAX with a separate current global DWORD:

| Stage | ESI displacement | Comparison cell |
| --- | --- | --- |
| 1 | `0x0C` | `0x424AE04C` |
| 2 | `0x10` | `0x424AE050` |
| 3 | `0x14` | `0x424AE054` |
| 4 | `0x18` | `0x424AE058` |
| 5 | `0x1C` | `0x424AE05C` |
| 6 | `0x20` | `0x424AE060` |
| 7 | `0x24` | `0x424AE064` |
| 8 | `0x38` | `0x424AE078` |
| 9 | `0x3C` | `0x424AE07C` |
| 10 | `0x40` | `0x424AE080` |
| 11 | `0x44` | `0x424AE084` |
| 12 | `0x48` | `0x424AE088` |
| 13 | `0x4C` | `0x424AE08C` |

An unequal comparison executes the actual `PUSH EAX`, `CALL5`, and mandatory
current-stack `POP ECX`. The next stage uses the ESI supplied by that actual
normal return. The source does not cache the entry object or earlier branch
decisions. If the first lower return supplies ESI zero, stage two attempts
the DWORD at `0x10`; there is no second null test.

The initial `TEST` defines CF/OF zero and SF/ZF/PF, with AF unavailable
(`known=0x8C5`). Each `CMP` defines all six arithmetic condition bits
(`known=0x8D5`). Each `JE` consumes ZF only. This body selects no FP, FS,
or atomic instruction.

## Stack ownership and failure prefixes

The source captures instruction operands before callback-backed acquisition.
Each complete PUSH/CALL return-word write precedes publication of the updated
ESP and actual call ticket. Initial saved words, argument words, and call
returns share the same checked backing, so aliasing and partial writes remain
visible in instruction order.

Let `T` be current ESP after the last reached lower normal return. The caller
consumes ECX at `T`, ESI at `T+4`, EBP at `T+8`, and its own checked return word
at `T+12`, then returns with ESP `T+16`. The common fixture choice `T=S-12`
produces final `S+4`; this is supplied test evidence, not an inferred lower
cleanup ABI. Relocated stacks use explicit current-phase words.

The all-call path has 28 own DWORD publications: two saved registers and
thirteen argument/return pairs. The final CALL partial-write case retains 27
complete publications and two bytes of publication 28. Twelve lower calls
have completed; the thirteenth call is not issued. A distinct prior lower
effect supplies the untouched suffix. Actual lower throws retain shared
effects and poison the coordinated CPU/FP/condition state.

## Software validation

The isolated fixture passed **14,856 checks** across 108 scenarios:

- 20 ordinary and 20 lexical-observer positive cases.
- Five capture/alias cases, 24 guard/lower-failure cases, and five partial-write
  cases in each mode.
- Exact positive coverage of 88 rows and 101 normal-flow edges, with separately
  exported positive and constructed row/edge files and no extra selected rows.

Positive cases include null, all equal, each of thirteen individual calls,
all thirteen calls, changed ESI, a relocated last stack, the highest legal flat
DWORD, and modulo-32-bit field-address wrapping without reading the gaps.
The capture cases use real storage/provider callbacks and genuine issued
setup/caller phases. Ordinary calls use the production export; the observer
includes the same frozen source under an isolated lexical trace/rename.

Before any state inspector, each failure case snapshots phase queries,
ordered backing reads, complete source/import/effect journals, backing bytes,
and FP/FS input counters. Upfront literal tables cover all eight registers,
condition knownness/value, and all 29 guard/partial read cutoffs. Inspector-only
queries are checked in a separate exact window. Expected source read prefixes
are not derived by truncating observed journals.

The private strict Win32 Debug build uses C++20, `/W4 /WX /permissive- /EHsc
/Zi /fp:strict /arch:SSE2`. Its generated projects, actual compiler/link read
inputs, object/library members, tools, and executable hashes are frozen before
execution. Regression binaries are kept separate from the private first run.

These results establish supplied software-model behavior for this selected
caller. They do not establish an original lower algorithm, allocator/SDK
identity, live-game behavior, native backend equivalence, or a complete
reconstruction of the binary.
