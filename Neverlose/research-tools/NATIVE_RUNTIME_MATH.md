# Native runtime math and FP state

The reconstructed `42030090` math source is used directly by native Settings.
It owns **217 selected rows** across five bodies: dispatch 68, fallback 79,
control setter 18, classifier 41 and rounding 11. Source retains the actual
CALLs, argument memory, prologues, current registers, FP administration and
returns. It does not execute the original binary.

## Argument memory and return data

Settings stores each eight-byte argument before its actual CALL. Math reads
that argument above its current return word and retains all three fast rewrite
routes. These are observable writes to the shared stack, not just a numeric
ceiling result. The coupled Settings fixtures redirect the saved parent frame
through a real reporter and show a second math rewrite changing a later owned
Settings word read and final policy byte.

The mathematical result is captured x87 raw80 data. Settings' actual FSTP32
narrows it, then its scalar integer conversion runs. Native EAX remains the
actual source GP value and is never overwritten with those auxiliary result
bits. Reporters can change argument/frame data; the later reads use the actual
returned GP/ESP/FS0 and live checked storage rather than old frame seeds.

## Instruction and reporter boundaries

`candidate_native_fp.hpp` declares the shared FP and condition state, one-step
instruction backend and named reporter boundaries. Source captures each
reached operand, validates its architectural result/status shape and commits
the defined effects in order. It tracks x87 values/tags/control/status and
MXCSR/XMM metadata without replacing unknown inputs with zeroes.

Four appended scalar operations support Settings: CVTSI2SS, MULSS, CVTSS2SD and
CVTTSS2SI. They preserve unconsumed upper-lane metadata. A normal CVTTSS2SI
requires a produced full four-byte GP result. Delivered exceptions record
their specified status and leave the normal result flow.

The named precision/error reporter algorithms and native OS continuation are
still external boundaries. Their calls coordinate shared CPU, FP and condition
state, preserving actual CALL/argument mutations and failed prefixes. The
Settings index-error calls use the same failure-only joint guard and cannot
complete normally. Existing ABI/data interfaces and vtables remain unchanged.

## Register UCOMISS

The shared opcode list appends UCOMISS as value 21 without changing the earlier
operations, public interfaces or vtables. The supported register-register form
captures the two reached low 32-bit XMM operands and actual MXCSR. Its normal
completion accepts only the four exact six-flag compare patterns plus one
four-byte MXCSR update; it has no XMM, GP or x87 result. Delivered outcomes retain
prior conditions and require delivery at the matching instruction origin.
Same-register inputs are acquired once, and untouched upper lanes retain their
existing deferred metadata.

`ucomiss_fixture_fp.cpp` is a test-only single-instruction hardware adapter. It
requires masked supported MXCSR settings, executes one compare and restores
host MXCSR. Its 1,198-check suite covers literal numeric cases, malformed
effects, sparse and phase-bound inputs, and the two actual Feedback compare
suffixes at `414AB63F` and `414AB66C`. Those fixtures retain the reached JB,
CVTTSS2SI and signed CMP/JLE path with current shared EAX and ESI-based reads.
They do not reconstruct the full Feedback or prescreen entry. The adapter and
existing runtime-math fixture backend remain outside production archives.

Synthetic exception delivery validates the protocol only. General unmasked
numeric behavior, native OS fault/SEH/unwind delivery and production runtime
bindings remain open. The 217-row math body and its earlier scalar semantics
are unchanged. See [build commands](../BUILDING.md#native-ucomiss-target) and
[validation](../VALIDATION.md#register-ucomiss-and-compare-suffix-fixtures-2026-11-04).

## Memory UCOMISS

The same opcode 21 also accepts an owned captured four-byte memory operand.
The register-form branch and its existing tests stay unchanged. The memory
validator reads only the current four-byte MXCSR and the left XMM low 32 bits,
then requires the exact sticky/control update and all six comparison flags. It writes no XMM
result and acquires no unused source register, upper lane, x87 or GP field.

One retained lazy snapshot spans backend and validator acquisition. Both live
generations are checked after each stage before staging. The 2,780,723-check
suite includes six actual-adapter or validator-only callbacks that replace
the exact consumed field or mutate only conditions; genuine callback writes
survive while the stale comparison publishes no result.

The test-only adapter executes one genuine UCOMISS m32, captures flags
immediately and restores host FX state. All supported masked RC/DAZ/FTZ
settings and all 64 sticky sets cover signed zeros, finite values, infinities,
subnormals and QNaN/SNaN combinations in both operand orders. A pure zero-mask FFBF fallback
test leaves the recorded host capability mask intact.

The source components retain `4148ECC8`/JBE, `4148ED08`/JB and
`4148ED7A`/JB. Their right operands are captured from reached checked memory;
the last uses wrapping current ECX+DC after the real MOV ECX/MOVSS prefix.
Scalar four-byte reads need no 16-byte alignment. Short 0..3-byte captures and
borrowed-memory changes before/after capture preserve the actual prefix.
The complete worker preparation entry remains unfinished. Unmasked
delivery remains synthetic. See [build commands](../BUILDING.md#native-adjustment-and-fp-targets).

## Packed MULPS

`Mulps` appends opcode 28, retaining values 0 through 27, the 16-byte payload,
twelve-write delta and existing backend vtable. One packed operation consumes
four lanes and aggregates exception causes. Normal completion commits the
full 128-bit destination with MXCSR. It supplies no integer-condition, x87 or environment
delta. Captured 16-byte memory, distinct-register and same-register forms each
use one actual packed instruction.

The 201,655-check suite covers all supported masked RC/DAZ/FTZ settings, all 64
old sticky sets, literal raw128 results, lane isolation, mixed exceptions and
complete destination writes. Callbacks replace the consumed XMM field, either
all 16 bytes or one byte, across all three adapter branches. The retained
snapshot finishes the operation before the live ticket rejects.

Covered NaN operand-order oracles follow Intel SDM revision 093 legacy-SSE
rules. The adapter checks genuine CPU features and the supported MXCSR mask.
Payload-selection agreement is qualified to that profile and the recorded
x86 host. Synthetic unmasked effects check delivery shape only. The adapter
remains outside production archives. The complete worker preparation and
reference adjustment entries remain unfinished.

## Input lifetime

Three internal `read_fields` refinements retain a local `Pending` owner and byte
offset across input callbacks, check poison for either view and reject live
FP-state mutation before following changed cells. Snapshot calls retain their
original byte ownership and phase, including after earlier completed writes.
A snapshot-backed prepared operation still rejects changed FP or condition
generations after backend and validator reads before staging.

The 11,232-check suite covers all 25 field keys and 1,737 cases across entry and
genuine returned phases, full/every-byte/other-field replacement, cached and
sparse reads, provider exceptions, short returns, recursion and issued-call
poison. It executes no numeric hardware instruction. The public API, vtables,
217-row math body and 108-byte image API retain their contracts.

## Five scalar SSE operations

ADDSS, SUBSS, SQRTSS, DIVSS and CMPSS predicate 01 append ordinary opcode
values 22 through 26. Earlier values, interfaces, vtables and the 217-row math
body remain unchanged. Source validates captured four-byte memory or low-word
XMM operands and the operation's exact effect shape. Normal completion changes
only the destination low 32 bits and MXCSR; preserved upper-lane metadata,
integer conditions, GP and x87 state remain live. The comparison produces only
zero or `FFFFFFFF` in the low word. SQRTSS does not consume the prior
destination low word.

`scalar_five_fixture_fp.cpp` is a test-only single-instruction adapter. It
requires masked supported MXCSR settings and restores host MXCSR. The
**2,368-check** suite includes literal numeric/status cases, malformed effects,
same-register and sparse operands, actual opaque phases and upper-lane
preservation. Represented immediate SIMD delivery validates the protocol only;
it does not provide general unmasked numeric or OS fault/unwind parity.

Selected fixtures retain the actual prescreen distance sequence from
`4147946E` through `4147949A` and its later captured ADDSS at `414794C3`, plus
the adjustment SUBSS/DIVSS/SUBSS/CMPSS sequence at `4137113F`, `41371159`,
`41371162` and `41371166`. These cover all eleven new scalar sites with
reached operands and unchanged MULSS behavior. The complete native adjustment
now composes these instructions in its [owned entry](RAY_TRACE_TRANSFORMS.md#native-adjustment-entry);
the complete prescreen185 entry remains unfinished. The adapter remains outside
production archives, and no whole-helper numerical callback is supplied.

Added to the 69-suite / 389,271-check native-query checkpoint, the suite totals
**70 suites / 391,639 checks**. The source boundary grows from 702 to **705
files**. See [build commands](../BUILDING.md#five-scalar-sse-operations) and
[validation](../VALIDATION.md#five-scalar-sse-operations-2026-11-04).

## Ordinary FLD32

`Fld32` appends ordinary opcode **27** while retaining values 0 through 26,
the 16-byte payload, twelve-write delta and existing backend vtable. A normal
load consumes four captured memory bytes and writes the ten-byte raw80 push
destination with actual TOP, full tags and status. Current CW/SW/TW supply
the needed numeric state; old target payloads and unrelated fields stay lazy.
Both FP and condition generations are checked after validator callbacks and
before staging.

The test-only adapter executes one FLD m32 and restores host context. Its
masked matrix covers every TOP, empty and all three occupied tag classes,
PC `00/10/11`, all rounding modes, stack-overflow priority and sticky IE/DE/SF.
It acquires no old raw80, XMM, MXCSR or environment fields. Normal C1 clearing,
indefinite results and unchanged other tag bits have literal oracles. Cause
detection remains distinct from a newly set sticky bit.

The **1,051,554-check** suite includes sparse/current-phase inputs, malformed
effects, generation reentrancy and the MOVSS-store/fresh-FLD-read corridors at
`4137118C`, `41479522` and `4148C799`. These remain component fixtures. The
complete native adjustment now owns its reached FLD32 return; native
prescreen185 and secondary99 entries remain unfinished.

Unmasked invalid suppression, unmasked denormal push and prior delivery are
synthetic protocol tests. The adapter establishes no general unmasked,
preexisting-pending, reserved-PC or OS delivery behavior. Original-runtime
environment policy is unavailable, so its five environment outcomes remain
unbound. Genuine mappings must follow the actual binding policy; evidence
addresses and host FIP/FDP/FOP or selectors are not runtime mappings. See
[build commands](../BUILDING.md#ordinary-fld32-target) and
[validation](../VALIDATION.md#native-armor-and-fld32-2026-11-04).

## 108-byte x87 images

`candidate_native_fp_large_image.hpp` adds a separate prepared-operation API
for complete protected-mode 32-bit FNSAVE and FRSTOR images. The concrete
backend serializes or restores all **108 bytes**: a 28-byte environment and
eight raw80 registers. It uses the existing FP `Fields`, FP/condition `Guard`
objects and their two generations. Preparation binds both state identities,
validates after the backend and again after genuine-field validation, then
stages the complete change. Commit performs its checks before a fixed field
swap and advances both generations without allocation or callbacks; integer
condition knowledge and values remain unchanged.

FNSAVE acquires the genuine CW/SW/tag words, all physical raw80 contents and
virtual instruction/data pointers, selectors and opcode. It maps logical
image slots through TOP and classifies nonempty full tags from the register
bits. Reserved environment bits require a genuine binding: bytes 2, 3, 6, 7,
10, 11, 26 and 27 use mask `FF`, while byte 19 uses only `F8`. The remaining
three bits of byte 19 are active FOP. Missing fields or reserved-bit knowledge
fail at use; host state, evidence literals and zeroes do not supply them.

The save has no pending-state filter. It prepares an owned complete image;
the caller must finish its actual checked 108-byte store before committing
the eight reset fields. Reset preserves physical raw register contents.
FRSTOR instead consumes an owned actual 108-byte read, restoring sixteen full
fields without acquiring any overwritten entry x87 field, XMM lane or MXCSR.
Empty-register raw data and actual origin fields are retained.

The backend requires explicit `ObservedAmdProtected32SourceJoin` selection.
For restore, its source-image domain admits CW `007F`, `017F`, `027F` or `037F`
and **all 65,536 raw SW values**. Architectural CW/SW normalization recomputes
ES/B; incoming ES/B bits are not grounds for rejection. The source join is the
proven normal post-save/closed-child path. This is bounded observed-AMD image
behavior, with genuine virtual environment bindings still required; it is not
universal Intel, original-target, arbitrary preexisting-pending or native OS
fault/unwind parity. The observed condition-bit retention does not turn
architecturally undefined observer effects into a general guarantee.

The two suites contribute **12,452** state checks and **1,680,510** backend
checks. A literal full image and five authored hex corpora cover raw80/TOP/tag
mapping and architectural-word observations. Prefix/read, alias, missing-data,
shape, allocation, opaque and reentrant cases exercise the shared-state and
memory boundaries. The backend test replays those corpus inputs; it performs
no new native hardware probe. Fixture sources remain outside production
archives.

Added to the historical 70-suite / 391,639-check scalar checkpoint, the total
is **72 suites / 2,084,601 checks**, with a **715-file** native source boundary.
Ordinary opcode values 0 through 26, their numeric backend/fixtures and the
217-row math body remain unchanged. This component supplies the two image
operations, not the complete prescreen or remaining math graph. See
[build commands](../BUILDING.md#108-byte-x87-image-targets) and
[validation](../VALIDATION.md#108-byte-x87-images-2026-11-04).

## Additional x87 instruction contracts

Opcode values 41 through 51 add FNSTSW m16, FLD ST(i), FLDZ, FABS, FCHS,
FSCALE, FXAM, FPREM, FCOMP m64, FMUL m64 and FADDP ST(i). Earlier values
remain stable. Each request describes one instruction with captured operands;
it does not delegate a complete math routine to a host function.

The shared state validates canonical request widths, current stack/TOP/tag
transitions, sticky causes, destination suppression, integer-flag preservation
and genuine instruction/data origin mappings. Missing origin fields become
explicitly unbound. Register operations preserve the previous data pointer.
Preparation uses a lazy snapshot and checks state/condition generations again
after backend and input callbacks before making any result available.

FNSTSW m16 reads only the current status word and does not wait. FABS/FCHS can
update only the sign byte, and empty FXAM consumes that sign without demanding
unavailable magnitude bytes. FLD ST(i) uses the pre-push source; source-empty
underflow takes priority over a simultaneous occupied push slot. Unmasked
pre-computation invalid/denormal causes suppress destinations, while register
overflow/underflow/precision causes can retain their adjusted or rounded result.
These rules follow the [Intel instruction reference](https://cdrdv2-public.intel.com/843847/253666-sdm-vol-2a-dec-24.pdf)
and [x87 exception model](https://cdrdv2-public.intel.com/843827/253665-sdm-vol-1-dec-24.pdf).

The dedicated protocol suite uses constructed instruction effects and sparse
inputs, including rejected malformed effects. Its unmasked cases validate
state contracts; they do not execute unmasked hardware instructions. Numerical
arithmetic remains the exact single-instruction backend's responsibility.
The standalone `fmod` body and its numerical fixture are described below.
Live runtime binding remains unfinished.

## Native fmod source

`evaluate_native_fmod_42031040_with_abi_ordinary` contains all 251 selected
instructions / 815 instruction bytes, including both actual input loaders,
classification, the repeated FPREM loop, seven table handlers and common error
postprocessing. It shares no instruction addresses with the existing 217-row
math body. The two physical binary64 formals remain at entry ESP+4 and ESP+C;
the source returns actual ST0 with plain RET and leaves argument cleanup to
its caller.

The four internal CALLs own real return words and source call boundaries.
The checker and reporter remain separately named native effects. Dispatch
reads the current checker target from `42529000` and captures the checked
candidate before issuing CALL. After its returned phase, source POPs from
current ESP and reloads the handler from current EBX. A tail handler retains
the original dispatcher return boundary. Unknown reloaded targets stop after
the completed prefix.

Error reporting at `42051423` receives three real formals: the sign-extended
descriptor category, packed error-record pointer and saved-control-word
pointer. The source owns the individual forward DWORD copies, result store,
reporter CALL and subsequent current-frame result/control reloads. Failed
memory writes retain their actual prefix and do not commit a prepared FP
instruction. Conditions expose the shared six arithmetic bits; the source
honors CLD for its forward copies without claiming a full-EFLAGS DF output.

`NativeFmodSharedNativeComponents` requires exact named effects, a backend for
individual instructions and a pure per-site origin provider. The 64 FP/control
sites include 46 computational origin sites. Parent result-store origins are
separate. Supplied execution metadata is preserved; missing mappings become
explicitly unbound rather than evidence addresses or host pointers.

The test-only `NativeFmodX87Fixture` supplies the eleven new forms and required
older transfers, stack operations and control/status forms. Its numerical
profile is the observed fully masked Win32 host with PC00/10/11 and all four
rounding modes. Each numeric dispatch arm performs one requested instruction;
compiled dispatch inspection checks that no helper CALL or SSE instruction
runs between FRSTOR and FNSAVE. Unmasked cases use constructed protocol effects,
and control/status projections copy the supplied shared-state fields.

The ordinary library does not link that fixture or a host `fmod` implementation.
Standalone tests use literal ordinary-input results and separately authored
CHECK returned-state mutations to exercise shared generic error paths. Coverage
of those paths does not claim they arise from ordinary binary64 `fmod` inputs
with the unmodified pinned checker.
Live checker/reporter/numeric/origin bindings, remaining caller adoption and
full runtime integration remain separate work. See [build targets](../BUILDING.md#standalone-native-fmod)
and the focused [validation record](../VALIDATION.md).

## Required fmod source connections

The first required-reference overloads for normalization98, difference127, Generator421 and
Selection852 require `NativeFmodSharedNativeComponents&`. They enter the
recovered remainder source after issuing the actual parent CALL. Selection
forwards that same required bundle into its normalization and difference
children. Generator retains its required recovered Growth106 dependency.
The existing overloads retain their named native boundaries.

These routes share actual CPU, FP and condition state; an opaque whole-remainder
callback is rejected by the join fixtures. Parent narrowing instructions retain
separate execution origins and current destinations. Selection owns ADD ESP,10
at both direct remainder continuations before its FSTP32; the angle and
Generator callers retain their fixed outgoing areas after the child's plain RET.

| New join suite | Authored checks |
| --- | ---: |
| Normalization / fmod | 854 |
| Angular difference / fmod | 1,807 |
| Generator / fmod | 2,662 |
| Selection / fmod | 7,177 |

The four suites total **12,500 checks**. The four existing standalone parent
suites add 9,668, giving **eight focused suites / 22,168 checks**. Cases include
literal results, all 16 caller stack residues, current returned frames, genuine
independent instruction mappings, early/late unavailable inputs and actual
checker failures. Partial parent stores retain written byte prefixes and do
not commit prepared FP state. The Generator live route still uses its named,
authored Movement returned phase; this connection supplies no Movement body.

Further overloads connect Collector724's eight remainder calls and
Compact149's actual collection call while retaining the required recovered
Growth117 child. Lookup278 forwards the math requirement to Generator421;
EntryTest738 and History634 forward it through their connected bundles,
retaining the recovered index and all five matrix children. Update761's
connected overload forwards the same requirement into History and directly
enters remainder source at its two own calls. Its ADD ESP,10 precedes both
parent FSTP32 instructions; Collector retains its fixed outgoing area.

| Additional join suite | Authored checks |
| --- | ---: |
| Collector / fmod | 3,609 |
| Compact / Collector / fmod | 2,210 |
| Lookup / Generator / fmod | 660 |
| EntryTest / Lookup / Generator / fmod | 4,414 |
| History / EntryTest / Lookup / Generator / fmod | 4,174 |
| Update / fmod | 3,217 |

These six suites add **18,284 checks**. Lookup, EntryTest and History execute
real generation/remainder and publish the generated record. EntryTest and
History also reach five matrix bodies. The Update suite separately exercises
its two direct remainder calls,
real Bounds/Scalar helpers and History's sentinel return; it does not claim one
dynamic run traverses the entire deepest Update chain. Collector cases cover
all eight of its direct remainder callsites, and Compact reaches that collector
through its actual source CALL. Their existing standalone bodies retain their
own full selected-row coverage.

Reader1230 now has a required connected overload for its nine direct remainder
calls and its actual Collection/Compact/Selection/Update children. Both cache
entries and Feedback83 propagate that same required math component. They retain
current native arguments, fixed outgoing areas and independent parent origins.
Reader's ten FSTP32 origins use genuine FOP19E; one belongs to atan2 and nine
follow recovered remainder returns.

| Further join suite | Authored checks |
| --- | ---: |
| Reader / required math | 2,924 |
| Both cache entries / required math | 2,983 |
| Feedback / caches / required math | 2,922 |

These add **8,829 checks**. Active cache miss cases reach actual Collector or
Reader remainder source, and cache hits leave it unused. Reader cases reach all
nine direct callsites with all ten parent stores, current ESI/ESP separation,
control-word mutation and exact failed-write FP noncommit. Outer suites check
current publications and late primitive failure prefixes; named unrecovered
algorithms remain explicit authored native phases.

All **28 direct remainder calls across seven modern shared-state owners** now
have required-source routes: Generator2, Normalization2, Difference3,
Collector8, Selection2, Update2 and Reader9. Intervening Lookup/Entry/History,
Compact, Cache and Feedback wrappers forward the same reference. Older typed
or explicitly selected legacy boundaries retain their contracts; this does not
claim all consumers or live runtime bindings have been migrated.

The thirteen new joins total **39,613 authored checks** across their separate
checkpoint runs. Full runtime integration and the remaining binary are still
unfinished. These tests use reconstructed source and individual instruction
fixtures; they do not execute the original core. See [the targets](../BUILDING.md#required-fmod-source-join-targets).

## Additional double SSE instruction contracts

Seven additive opcode IDs52..58 preserve all existing values0..51. They describe
individual legacy SSE2 instructions needed by the remaining power source.
They add no whole-function or polynomial callback.

| Form | Source | Produced destination | SIMD causes |
| --- | --- | --- | --- |
| MULSD / SUBSD | Low64 register or captured memory8 | Low64 XMM; high64 stays lazy | I/D/O/U/P |
| DIVSD | Low64 register or captured memory8 | Low64 XMM; high64 stays lazy | I/D/Z/O/U/P |
| ADDPD / MULPD | Register128 or captured memory16 | Full128 XMM | I/D/O/U/P |
| CVTDQ2PD | Low64 containing two signed32 integers | Full128 XMM; no MXCSR input/output | None |
| CVTSD2SI32 | Low64 register or captured memory8 | Separate FullGp32 result4 and MXCSR | I/P |

The conversion to signed32 follows current MXCSR rounding, unlike the existing
truncating single-precision conversion. These widths, exceptions and legacy
preservation rules follow the [Intel SDM Volume2A](https://cdrdv2-public.intel.com/929353/253666-093-sdm-vol-2a.pdf)
and [Volume2B](https://cdrdv2-public.intel.com/929354/253667-093-sdm-vol-2b.pdf).
The current-control numerical behavior is still the matching one-instruction
backend's responsibility.

Validation requires exact atomic destination/MXCSR deltas, unchanged control
bits, retained old sticky flags and only the instruction's possible new causes.
An already set unmasked sticky flag does not by itself constitute a newly
detected SIMD fault. Immediate delivery must identify vector19, the current
instruction origin and matching unmasked causes/status; it suppresses all normal
destinations. None of these forms changes integer conditions or x87 state.

Each new request uses a retained lazy snapshot through backend and validator
callbacks. Same-field provider replacement or a condition/FP generation change
invalidates the prepared transaction. Exact signed-pair conversion needs no
MXCSR acquisition; scalar destinations preserve unavailable high64 metadata.

The 25,845-check suite supplies constructed effects and adversarial input/output
contracts. It does not provide numerical instruction implementations or execute
unmasked hardware. The separate numerical fixture is described below. Existing
ADDSD14 and every older opcode retain their production state routes. The
native power graph below now connects these forms. See
[validation](../VALIDATION.md#additional-double-sse-contracts-2026-11-29)
and [target](../BUILDING.md#additional-double-sse-instruction-protocol).

## Double SSE numerical fixture

The test-only `NativeDoubleSseFixture` implements one requested instruction for
ADDSD14 and the seven new forms52..58. Six binary forms have separate self,
distinct-register and captured-memory arms; CVTDQ2PD has three arms and
CVTSD2SI32 has register/memory arms. Independent compiled inspection verifies
all **23 arms**, including their actual memory widths and integer-result pointer
mappings. Between input FXRSTOR and final saved-host restoration capture, only
the requested numerical instruction, integer MOV and FX image operations occur.
Each arm captures the complete restored 512-byte host image before C++ resumes;
the backend then compares it with the saved image.

Scalar binary operations acquire low8 source/destination bytes and publish only
low8 plus MXCSR, retaining lazy high64. Packed operations acquire/publish full16.
Signed-pair conversion acquires low8 source only, publishes full16 and needs no
virtual MXCSR or old destination; its private scratch control is fixed masked
1F80. Rounded signed conversion follows supplied MXCSR RC and produces exactly
four FullGp32 bytes plus MXCSR without writing an XMM destination.

The backend records CPUID/vendor/family/model/stepping and actual hardware
MXCSR mask. Arithmetic/rounded conversion accepts only fully masked supported
controls inside the separate low16 admitted profile. Unsupported wider bits
reject before operands and FXRSTOR, rather than being cleared. Validation on
AuthenticAMD family26/model68/stepping0 observed hardware mask0x2FFFF and admitted
mask0xFFFF; these are deliberately distinct fields in the generated profile.
The production diagnostic names this supported profile instead of describing
all wider hardware controls as universally reserved.

The numerical suite passes **8,278 checks**, including literals, all RC modes,
supported DAZ/FTZ combinations, alias/memory variants, sparse input widths,
packed exceptions and signed conversion boundaries. Dual-NaN payload results
are observed profile data, not universal payload-selection claims. Unmasked
fault tests remain constructed protocol evidence; the fixture never executes
unmasked numerical instructions or any original-core code.

The new fixture leaves existing numerical adapters unchanged. Together with
protocol25,845 and shared FP state379, three focused suites pass34,502. The
native power graph below now connects the required numerical forms; reporter
algorithms, production instruction bindings and complete runtime integration
remain unfinished. See [targets](../BUILDING.md#double-sse-numerical-fixture)
and [validation](../VALIDATION.md#double-sse-numerical-fixture-2026-11-29).

## Ordinary classifier and round entries

`runtime_math_helpers.hpp` exposes `classify_runtime_math_420447ef_ordinary`
and `round_runtime_math_42051533_ordinary`. Both select their actual entry in
the existing `MathSource` body; they do not invoke the diagnostic API. The
existing main entry and trace API retain their signatures and behavior.

The classifier owns 41 selected instructions / 99 bytes. Its by-value binary64
formal is at entry ESP+4. It returns code 0 for finite values/zero/subnormals,
1 for positive infinity, 2 for negative infinity, 3 for quiet NaN and 4 for
signaling NaN. Its physical frame and plain RET leave argument cleanup to its
caller. The integer body does not acquire numerical/FP bindings and preserves
unavailable incoming ECX high bits when only CX is written.

The round helper owns 11 selected instructions / 20 bytes. Its two PUSH ECX
locals are overwritten by the actual FSTP64 result before FLD64 reload and
LEAVE/plain RET. FRNDINT follows the current x87 control word; the source
returns actual ST0 and retains the physical binary64 formal. It requires
`RuntimeMathRoundNativeOrigins` with four independently supplied records:

| Instruction | Form | Genuine FOP |
| --- | --- | --- |
| `4205153A` | FLD64 formal | `0x545` |
| `4205153D` | FRNDINT | `0x1FC` |
| `4205153F` | FSTP64 local | `0x55D` |
| `42051542` | FLD64 local | `0x545` |

Source replaces only evidence VA and actual current memory token. FRNDINT
receives no memory token, and its register operation preserves the preceding
memory data pointer/selector. Missing updated execution fields stay unbound;
evidence addresses and host pointers are never substituted. A failed local
store retains its written byte prefix before the prepared FP pop/environment
can commit.

The new helper suite passes 2,332 checks. With unchanged runtime math 278 and
Settings 1,217, the focused total is 3,827. Numerical cases use individual native
instruction fixtures with fully masked PC00/10/11 and all four rounding modes;
this is a bounded test profile, not general unmasked or live runtime acceptance.
The native power graph below now calls both ordinary helpers. Reporter
algorithms and live bindings remain unfinished. See [targets](../BUILDING.md#ordinary-classifier-and-round-helpers)
and [validation](../VALIDATION.md#ordinary-classifier-and-round-entries-2026-11-29).

## Register x87 forms for the remaining power source

The shared instruction protocol adds IDs 59 through 67 without renumbering
0 through 58. Static inspection of the pinned core identifies 26 selected
sites / 52 bytes for these nine forms. Indexed requests accept exactly ST1;
the other forms require canonical logical index zero and no captured operand.
Let T be old TOP, O=(T+1)&7 and P=(T+7)&7.

| ID | Selected form | Physical result | Completed stack change |
| ---: | --- | --- | --- |
| 59 | FLD1 | P, exact positive extended one | Push to P |
| 60 | FCOM ST1 | None | None |
| 61 | FCOMP ST1 | None | Pop T |
| 62 | FCOMPP | None | Pop T and O |
| 63 | FUCOMPP | None | Pop T and O |
| 64 | FUCOMIP ST1 | Integer conditions | Pop T |
| 65 | FSUBR ST1,ST0 (`DC E1`) | O = old ST0 - old ST1 | None |
| 66 | F2XM1 | T | None |
| 67 | FYL2X | O = old ST1 * log2(old ST0) | Pop T |

The validator checks full raw80 numeric destinations, classification tags,
sticky causes/SF, TOP, pop count, pending status and preserved fields. Pops
empty only the corresponding tags; they retain the physical raw80 bytes.
New unmasked I/D/Z suppress results and pops. Register O/U/P retain their
adjusted/rounded result and associated pop while recording the pending cause.
Undefined C0/C2/C3 bits are not forced to their old values. The comparison
forms enforce their defined condition outputs and masked-invalid unordered
result. These contracts follow the specific instruction entries in
[Intel SDM093 Volume 2A](https://cdrdv2-public.intel.com/929353/253666-093-sdm-vol-2a.pdf)
and the register-exception rules in
[Volume 1](https://cdrdv2-public.intel.com/929351/253665-093-sdm-vol-1.pdf).

FUCOMIP has an explicit `x87_compare_status_profile` request field. The default
`IntelSdm093` clears C1 and preserves the x87 comparison bits. The separately
admitted `ObservedAmdFamily26Model68Stepping0MicrosoftHv` profile describes
reported CPUID `00B40F40` under `Microsoft Hv`, with all six exception masks
set. In 7,408 masked comparison/load probes, nonempty FUCOMIP preserved C1,
including newly masked invalid cases; stack underflow cleared it. This is an
observation of that environment, not a guarantee about bare AMD silicon.
The measured profile also admits DE for true and pseudo-denormal FUCOMIP
operands; the default Intel contract retains its documented IE-only cause
set. Separate controls capture zero causes immediately after FRSTOR and
without a numerical instruction. Of 256 isolated comparisons, 64 normal
denormal cases produce DE and complete the compare/pop; 192 paired
SNaN/unsupported/empty cases retain IE priority. Neither C1 nor DE is silently
normalized to a different processor contract.
Advanced observed-profile requests require the actual CW; any missing mask
is rejected before tag acquisition. Other opcodes require the default profile.
The selected FUCOMIP follows FLD1, whose masked push overflow can set C1, so
that predecessor alone does not prove incoming C1 zero.

Completed FUCOMIP defines CF/PF/ZF and clears OF/SF/AF (`known_mask=0x8D5`).
New unmasked invalid under the Intel contract clears only OF/SF/AF
(`known_mask=0x890`), retaining CF/PF/ZF availability and suppressing its pop.
A preexisting pending exception performs no new instruction or condition
update in either profile and demands no normal tags or raw operands.
Optional prior-detector metadata must match the retained FP environment.

Executed register forms require genuine FIP/CS/FOP mappings or explicitly
unbind those fields. They preserve FDP/DS without acquiring them for normal
execution. Static evidence addresses never become runtime pointers. A retained
lazy snapshot spans backend preparation and effect validation; both FP and
condition generations are checked before a prepared result can commit.

`native_pow_x87_protocol_tests.cpp` passes 4,619 constructed-effect checks,
including deferred unmasked cases and the observed DE extension. It does not
execute unmasked hardware. The separate numerical fixture below covers a
bounded masked profile. The full native power body, its helper graph and live
runtime adoption remain unfinished.

## Power x87 numerical fixture

`NativePowX87Fixture` implements eleven individual forms: the nine new ones
above plus existing FRNDINT and FUCOM ST1. The dedicated suite passes
20,086 checks, with 2,329 requested native instructions and 40 separately
counted constructor admission probes. All eleven machine arms are exercised.
There is no complete pow/log/exp callback or host whole-function substitute.

Each arm saves a 512-byte host FP image, initializes/restores a masked
108-byte scratch image, executes one requested numerical opcode, captures
its integer conditions immediately, saves the result image, restores the
host image and captures it again. C++ compares the architecturally relevant
FXSAVE fields after the arm returns: control/status/environment, all eight
raw80 payloads, MXCSR and all eight XMM registers. Reserved padding is not an
architectural-state comparison. Independent COFF review checks the protected
instruction interval; Debug RTC calls occur after restore/capture.

Arithmetic accepts masked PC00/10/11 and all four RC settings. Constant and
provably nonfaulting comparison paths avoid unrelated CW/raw acquisition;
the explicit observed comparison profile still requires actual masked CW.
Prior pending delivery returns before numeric operands or hardware execution.
Physical result and pop tags are overlaid on the virtual state without
normalizing untouched virtual payloads or tag classes through scratch FRSTOR.
Code origins use supplied virtual mappings; register FDP/DS remain preserved.

Constructor probes qualify C1 and denormal behavior in addition to the
reported CPU/VMM fingerprint. On the measured host, default Intel nonempty
C1-one and denormal requests reject before numerical execution; compatible
C1-zero and underflow cases remain available. The observed Microsoft Hv
profile preserves the actual C1 and DE observations. No captured status flag
is cleared merely to pass a different contract.

Transcendental and NaN bit patterns are qualified to the recorded environment
and RC. F2XM1's finite numerical domain is restricted to [-1,+1]; directed
rounding of +1 can produce its predecessor with PE on this host. A mathematical
endpoint identity is not a universal exact result/status oracle. Unsupported
controls, missing operands, stale tickets and out-of-domain requests retain
their tested failure prefixes. General unmasked numerical execution, full
reporter algorithms and live runtime bindings remain unfinished. See
[targets](../BUILDING.md#power-x87-numerical-fixture) and
[validation](../VALIDATION.md#power-x87-numerical-fixture-and-observed-de-2026-11-29).

## Native power source graph

`native_power_shared_native.hpp` exposes the ordinary `42032780` entry with two
physical binary64 formals, the shared CPU/FP/condition state and actual ST0/plain
RET. The complete selected static graph contains 1,221 rows / 4,446 instruction
bytes: 673 new main rows, 207 delegated vector rows and 341 rows in the existing
input/control, special-case, reporter, classifier and round source bodies.
The graph has 19 CALL and 45 RET sites; the main component owns 13 and 26 of
those respectively. These static counts remain separate from observed fixture
coverage.

Source owns each branch, current memory operand, integer/bit operation, actual
CALL and return. The two local callees are leaves, so the main component's
local frame stack has capacity two including its outer entry. Other recovered
children receive the actually issued call and close their own physical RET.
The SSE reporter tail stays inside this parent body and uses its existing
outer call, with no synthetic native callee boundary.

Required components include a single-instruction numeric backend, reached-site
computational origins, the explicit four-record Round metadata bundle, the
108-byte source-join backend, optional genuine reserved save bits, a selected
FUCOMIP comparison profile and the two named reporter contracts. The main
source issues 76 computational x87 sites and 119 numerical SSE sites. Its
SAHF/partial-register/shift conditions and the two memory ADDPD alignment
checks remain source-owned. No whole power, logarithm or polynomial-result
callback supplies this graph.

At the save/restore corridor, source writes the checked 108-byte FNSAVE output
before committing reset. The closed child runs with reset CW037F; its result
buffer precedes and does not overlap the saved image. FRSTOR captures actual
current memory at ECX+8 after the returned child and current POP. The explicit
processor/source-join profile still requires genuine payload, pointer and
reserved inputs; it grants no arbitrary pending-before-FRSTOR or reserved-PC01
arithmetic behavior.

The default public fixture uses authored literal and structural data. The
optional `--data-image` corpus verifies the complete 55,578,624-byte image with
SHA-256 `682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`
before exposing only seven table ranges and twelve scalar/control ranges:
14,724 bytes total. All other module-data gaps remain unbound. Gate/report-mode
overrides are explicitly authored. This tests matching data bindings with
authored source execution; it does not execute the original module or prove
historical runtime/processor bit parity or correctly rounded general power
results. Captured operand bytes remain required
model inputs; missing/short captures do not represent native page faults.

The two reporter algorithms are still unresolved dependencies. In particular,
the x87 overflow/underflow paths can pass rescaled intermediates to their
reporter. A fixture that leaves that record unchanged validates the proposal
and call protocol, without establishing the final mathematical error result.
Full reporter source, native fault continuation, live bindings and consumer
adoption require separate work. The portable release continues to use the
original compiled core, and the excluded exponent table still blocks the full
standalone reconstructed DLL. See
[build commands](../BUILDING.md#native-power-source-graph).

## Power reporter source wrappers

`runtime_power_report_helpers.hpp` exposes the two actual ordinary entries at
`42050910` and `42050927`: 28/23 selected rows respectively, with 32 distinct
rows / 83 bytes in their shared graph. Each builds the packed 32-byte record,
performs the real five-byte CALL to the named `42051423` reporter, and owns
its physical frame and plain RET.

The record retains incoming EAX/ECX, the first binary64 argument and the FSTP
result. Entry `50910` also copies the second argument; entry `50927` leaves
record bytes 10h..17h untouched. Its three reporter formals are current EDX,
the actual record pointer and the caller-owned saved-CW pointer. These are
physical data, not a typed complete-wrapper result.

The source's FSTP64 writes the checked eight-byte memory output before
committing its FP result/pop. On a reporter normal return, cleanup uses
current returned ESP, then FLD64 reloads current EBP-8 before comparing the
current saved CW at EBP+8 against 027F. A different saved word causes a new
physical two-byte read for FLDCW. LEAVE/RET consume current saved frame and
return cells. The caller still owns its saved-CW dword and formal cleanup;
there is no original-frame or fixed-control fallback.

The actual reporter phase uses the shared joint CPU/FP/condition protocol.
A throw retains memory prefixes and poisons uncertain state. Only the two
reached computational FP sites request origin metadata; FLDCW remains
control-only. Missing runtime mappings become unbound environment fields.
The private trace macro is enabled only in a renamed test copy.

The 21,446-check fixture supplies an authored named-reporter effect. It does
not implement that reporter algorithm or prove ordinary reachability of
`50927` from the complete power entry. The SSE reporter tail at `4204ADFE`
is now recovered inside the native power parent source; no synthetic ordinary
callee was introduced for it. See [build commands](../BUILDING.md#power-reporter-wrappers)
and [validation](../VALIDATION.md#power-reporter-source-wrappers-2026-11-29).

## Power special-case source helpers

`runtime_power_special_helpers.hpp` exposes ordinary entries at `42049F50`,
`42050E46` and `42050EAE`, covering 67/52/111 selected rows respectively:
230 new rows / 567 instruction bytes. Their closed static graph includes the
existing 41-row classifier and 11-row rounding helper, giving 282 rows / 686
bytes. The new source performs all five actual nested CALLs; it does not
replace classification, parity or the complete special-result helper with a
host algorithm.

The first two entries return their actual classification or parity in EAX.
The third consumes two physical binary64 formals and a pointer at entry
ESP+14h. Its reached output store uses the current DS-addressed pointer;
source writes the produced eight bytes before committing the corresponding
FP result/pop. Each entry owns its physical frame and plain RET, with formal
cleanup retained by the caller.

Partial AX/AH/CX operations preserve unrelated register metadata. Literal TEST
masks consume only the relevant GP bits, INC preserves CF, SBB of a register
with itself consumes CF only, and LEA preserves conditions. Computational
origin metadata is requested only at 60 reached direct sites; the eleven
FNSTSW AX sites do not query it. Round11 receives its separately supplied four
origin records only at a reached nested CALL. Missing execution mappings
remain unbound instead of using evidence VAs as runtime instruction pointers.

Ordinary masked SNaN input to `42049F50` is quieted by FLD64/FSTP64 before the
real classifier reads its argument. It returns classification 02 with IE in
the tested profile. Four fallback rows are exercised separately by a labeled
post-real-classifier EAX mutation; this is constructed coverage, not evidence
that the ordinary masked SNaN path reaches them. The fixture's observed
230-row union belongs to the new bodies; the static 282-row closure is a
separate statement about the reused source.

No general reporter is reachable in these closed helpers. A private rejecting
adapter satisfies the reused math interface without exposing another reporter
callback. The native power graph now calls these source children. General
unmasked numerical execution, OS continuation and live adoption remain
unfinished. See
[build commands](../BUILDING.md#power-special-case-helpers).

## Power vector source instructions

The internal vector dispatcher implements the selected power graph's 207 raw
XMM rows / 1,099 instruction bytes across 19 mnemonics. It owns actual current
GP addresses, directional checked memory, raw register bytes and exact next
instruction addresses. No numerical backend, complete-power callback or
synthetic CALL is involved. These rows preserve integer conditions, MXCSR and
x87 state. The separate 119 numerical XMM rows remain outside this component.

The earlier 194-row inventory omitted seven PCMPEQD, one PMAXSW and five
PMOVMSKB instructions. All thirteen belong to this source group. Equality
produces per-dword masks; PMAXSW compares signed 16-bit lanes; PMOVMSKB gathers
each byte's sign bit and zero-extends the resulting mask into its GP output.

MOVLPD and register MOVSD preserve upper-half metadata. Aligned MOVAPD loads
check their actual 16-byte address before reading memory. MOVD writes the
actual low dword and zeroes the XMM upper 96 bits. PEXTRW reads the selected
two bytes only; PINSRW consumes only GP low16 and replaces its selected word.
The reached EE/44 PSHUFD and self UNPCKLPD use alias-safe metadata copies, so
unused source halves need not be acquired. Self XOR and self equality require
no old numerical input. Logical identity and annihilator bytes retain their
actual sparse dependencies, without inventing unavailable mask bits.

Packed subtraction is unsigned modular arithmetic within each lane, with no
carry between lanes. Register-count PSLLQ uses one unsigned source low64 count
for both destination lanes; its source high64 is unused. Counts at least 64
zero both lanes, while count zero preserves their metadata. No C++ shift by
64 or larger is performed. Required operand reads precede destination writes;
checked memory stores retain their actual completed prefixes on failure.
Metadata-copy publication uses the existing state API and its generation
guards; it does not add a general batch transaction API.

The first MOVLPD loads leave incoming upper halves intact. Full-width ANDPD
at `4204A63F` consumes those genuine high bytes; entry ABI and scalar use do
not prove they are zero. Missing consumed bytes reject instead of being
silently filled. The native power graph now connects this bounded source
component. Reporters, general numerical acceptance and live adoption remain
unfinished. See
[build commands](../BUILDING.md#power-vector-source-instructions).

## Power control and input source helpers

`runtime_power_fp_helpers.hpp` exposes two ordinary entries with the actual
issued CALL boundary, shared integer/FP state and plain RET. They introduce no
synthetic frame or complete-helper callback. The complete selected bodies are
6 rows / 23 bytes at `42050985` and 21 rows / 67 bytes at `420509B5`.

The control entry reads the full dword at entry ESP+4, sets EDX to
`(input & 0x300) | 0x7F`, writes only WORD at entry ESP+6 and FLDCW-loads that
same current memory. Its caller's saved CW low word remains intact. Returned
CF/PF/ZF/SF/OF are zero and AF is undefined. The four possible CW images are
`007F/017F/027F/037F`; this proves reserved PC01 transport, not PC01 arithmetic.

The loader reads binary64 through current EDX, independently of stack memory's
SS mapping. Finite/zero/denormal input takes FLD64 and returns its masked
exponent in EAX, with integer conditions `0x85`. Exponent-all-ones input takes
the source's three ordered, overlapping dword scratch stores, with intervening
current input reloads, then FLD80 from the actual ten-byte scratch image.
It restores ESP, executes TEST EAX,0 and reloads current input high32 into EAX;
ECX returns captured low32 shifted left11. Returned known conditions are
`0x8C5`, value `0x44`, with AF undefined. Input aliases must retain this order;
a formula derived from a single stable input read cannot replace the stores.

Only reached FLD sites request origin metadata. Supplied runtime CS/FIP and
DS-or-SS mappings remain distinct; evidence VAs do not invent runtime origins.
Missing mappings use the shared unbound-origin contract. Numeric work delegates
one existing FLD instruction at a time. Delivered pending exceptions retain
the preceding integer/memory prefix and stop before a fabricated return;
general OS continuation is unfinished.

Five parent CALLs in the selected power graph are statically proven: loader
sites `42046168/42046197/42046208/42046244` and control site `4204617C`.
The native power graph now issues those calls. The older general math control
and fmod input helpers have different physical ABIs and remain separate.
The 10,257-check suite covers all 27 rows, including alias and partial-failure
effects. The private diagnostic trace is compiled only into a renamed test
copy; the production library has no trace API. See
[build commands](../BUILDING.md#power-control-and-input-helpers) and
[validation](../VALIDATION.md#power-control-and-input-source-helpers-2026-11-29).

## Diagnostic address trace

`runtime_math_trace.hpp` deliberately exposes `RuntimeMathSourceTrace` and
`evaluate_runtime_math_source_traced`. This diagnostic API records reached
source addresses without adding GP/FP input acquisition or a policy result.
It is distinct from the renamed Settings test-access copy. The ordinary math
entry uses the same source body with a null trace; the diagnostic API remains
available in the math library.

## Tests and limits

This table preserves historical component checkpoints. Newer instruction,
FP-state and power-entry counts appear in the dated validation records above.

| Suite | Checks | Dynamic coverage |
| --- | ---: | --- |
| Runtime math | 278 | 208 of 217 selected source rows |
| FP state | 374 | State/result/condition contracts |
| Scalar SSE extension | 605 | Four scalar operations and sparse lanes |
| Native Settings | 1,217 | All 221 selected rows, both real math calls |
| Register UCOMISS | 1,198 | Register compare contract and two Feedback suffixes |
| Five scalar SSE operations | 2,368 | Instruction contracts and selected prescreen/adjustment corridors |
| Ordinary FLD32 | 1,051,554 | Captured memory4, raw80/status/tags, masked priority and component corridors |
| Native adjustment | 593,070 | Complete selected 402 frame, calls and raw80 return |
| Packed MULPS | 201,655 | Four-lane effects, mixed exceptions and qualified NaN order |
| Memory UCOMISS | 2,780,723 | Exact flags/status, three memory sites and callback rejection |
| FP input lifetime | 11,232 | All 25 keys, 1,737 cases and retained/live ownership |
| 108-byte image state | 12,452 | Shared ticket, memory-prefix and generation contracts |
| 108-byte image backend | 1,680,510 | Complete image serialization/restoration and authored corpora |
| Additional x87 protocol | 55 | Eight directly exercised forms, sparse inputs and constructed exception-state effects |
| Fmod instruction fixture | 2,266 | Eleven new forms and required older forms; bounded masked hardware and protocol evidence |
| Standalone native fmod | 5,020 | Exact 251/64/46 site sets and 16 slots; ordinary plus synthetic returned-phase union |

The nine unvisited code8 error-dispatch rows are `42048A52`, `42048A55`,
`42048A5B`, `42048A5C`, `42048A5F`, `42048A61`, `42048A65`, `42048A68` and
`42048A6A`. Their presence in source is not a dynamic acceptance claim.

`runtime_math_fixture_fp.cpp` and its fixture header are test-only. The backend
is compiled into the Settings, math and scalar test executables and is excluded
from production archives. Its authored instruction probes cover masked,
gradual-underflow numeric fixtures. They do not supply a full production/runtime
FP binding, complete control/status/trap/environment mapping, general unmasked
behavior, reporter algorithms or native OS/fault/SEH/unwind delivery.

The Settings checkpoint passed **66 suites / 381,920 checks** with all 62
preceding counts unchanged. The UCOMISS checkpoint passed **68 suites / 384,826
checks**, preserving the Worker helper suite and all 67 preceding counts. The
preceding [native query checkpoint](TARGET_FEEDBACK.md#native-feedback-query) passed
**69 suites / 389,271 checks**, retaining all 68 earlier counts without adding a
numerical FP instruction. The five scalar operations brought the scalar
checkpoint to **70 suites / 391,639 checks**. The two 108-byte image suites add
1,692,962 checks, giving **72 suites / 2,084,601 checks**. [Build commands](../BUILDING.md#native-settings-and-shared-math-targets)
and [validation scope](../VALIDATION.md#native-settings-runtime-math-and-fp-state-2026-11-03)
cover the independent targets. The current combined checkpoint is recorded
in [validation](../VALIDATION.md#native-adjustment-and-shared-fp-state).
The full native Worker, live runtime inputs, resolver,
ragebot, anti-aim and gameplay acceptance remain unfinished. The portable
release still uses the original compiled core; the excluded exponent table
continues to block a standalone full reconstructed DLL.
