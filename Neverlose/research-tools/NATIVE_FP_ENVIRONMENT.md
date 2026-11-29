# Protected32 x87 environment contract

This component handles FNSTENV and FLDENV with a separate owned **28-byte**
image. Numerical opcode IDs 0..72, the 16-byte numerical operand carrier,
the 25 FP fields and the separate Large108 protocol retain their existing
definitions. This is a constructed instruction contract, with no native
environment fixture or original-module execution.

FNSTENV saves the preceding environment and masks exceptions; its subsequent
condition codes are undefined. FLDENV can introduce a pending cause that a
later waiting instruction delivers. See the instruction descriptions in
[Intel SDM volume 2A](https://cdrdv2-public.intel.com/929353/253666-093-sdm-vol-2a.pdf).

| Byte offset | Protected32 / operand32 field |
| ---: | --- |
| 0 | CW, two bytes |
| 4 | SW, two bytes |
| 8 | TW, two bytes |
| 12 | FIP, four bytes |
| 16 | FCS, two bytes |
| 18 | FOP, eleven bits; upper five stored bits zero |
| 20 | FDP, four bytes |
| 24 | FDS, two bytes |
| 2, 6, 10, 26 | Unassigned two-byte gaps |

## Explicit profile

`MaskedCoherentSupplied` requires a warranted legacy selector-transport
binding: protected32 mode with source-processor CPUID.07H.00H:EBX[13] clear.
Profile selection asserts that condition; it does not inspect the host or
prove the original processor's features. CPUs with the selector-deprecation
feature can save zero selectors and need a separate binding. The layout,
selector behavior and tag rules follow
[Intel SDM volume 1, sections 8.1.7–8.1.10](https://cdrdv2-public.intel.com/929351/253665-093-sdm-vol-1.pdf#page=215).

Before either operation, current CW must use all six masks, PC00/10/11, any
RC, IC0 and the declared canonical reserved pattern: twelve CW values.
Current SW must have coherent, clear ES/B; masked sticky causes, SF, CC and
any TOP remain permitted. Arbitrary current pending state, unmasked current
controls, PC01 and other modes or reserved patterns are outside this profile.

Load images admit the same PC/RC/reserved pattern with any of the 64 mask
combinations: 768 CW values. Their ES/B must already agree with pending
causes. A coherent pending load completes; a later real WAIT owns delivery.
The implementation does not guess a CW or ES/B normalization algorithm.

## Data and publication

Save consumes the genuine current environment, including its cached full TW.
It reads no raw80 payload, XMM, MXCSR or old destination bytes. Supplied save
observations provide serialized CW, live post-CW/SW and written gap bytes.
Those input bindings are not evidence that a processor produced their values.
The saved SW and supplied post-SW are separate values; undefined condition
bits require a concrete supplied result.

The owned store plan contains bytes and an explicit byte write/retain map.
All twenty assigned bytes must be written. Each gap byte is either written
from a supplied known value or retained. A retained position's output byte is
a canonical zero placeholder with no architectural meaning. Source publishes
only marked runs through checked current memory, in increasing offset order,
then commits the prepared ticket. A failed publication preserves completed
memory prefixes and leaves FP/condition changes uncommitted. This ordering
is a model contract, not native page-fault or bus-write emulation.

Load uses a newly captured current image. Each loaded-empty physical slot
requires no payload. Each loaded-nonempty slot is classified from its retained
physical raw80 value, even if it was previously empty. This initial profile
requires all ten bytes for that slot; it makes no universal minimum-byte
availability claim. TOP changes the logical view without moving payloads.
Load writes eight environment fields and no raw registers; save writes only
live CW/SW. Integer conditions and unrelated fields retain their values.

## Prepared operations

Preparation first copies the complete request. The same immutable request
and guarded owned FP snapshot serve preflight, backend and validation.
Current CW/SW admission precedes backend invocation. Backends borrow the
before-view only during preparation.

Prepared accessors return owned copies and check both state owners and
generations. Checked memory publication precedes the joint commit; commit
validates again before a preallocated, nonthrowing state swap. An expired,
stale, moved or consumed ticket cannot return a new valid prepared result.

The focused suite passes **6,960 constructed checks**, plus 379 existing
FP-state checks, totaling **7,339 across two suites**. Literal tests cover
pre-save versus supplied post-save SW, twelve current CWs, all 768 admitted
load CWs, physical tags/TOP, sparse inputs, selective gap retention, all
28 full-output failure prefixes, malformed effects, request/buffer ownership,
reentrant reads and stale, foreign or expired tickets. Pending-load delivery
uses a separate constructed WAIT. No native numerical or environment fixture
is linked into this test.

From the `Neverlose` directory with MSVC Win32:

```powershell
cmake -S . -B build/environment -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/environment --config Debug --target fc_native_fp_environment_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/environment -C Debug --output-on-failure -R '^research\.(native_fp_environment|candidate_native_fp_state)$'
```

The separate [CRT control helper source](NATIVE_MATH_CONTROL_HELPERS.md)
implements the selected query, REP stores and surrounding integer leaves
within explicit ABI/profile premises. Remaining reporters, wider profiles,
live bindings and the standalone DLL are unfinished. This protocol establishes
neither historical CPU parity nor complete runtime behavior.
