# Shared native call data

The reconstruction uses one coherent raw storage view and one invocation state
for joined source calls. The state owns known x86 stack writes and acquires
unknown call effects when source first consumes them. The native generator,
history lookup, State, History, first preparation, selector, Settings,
final-preparation and native feedback-query entries share this state. Runtime acquisition and complete native Worker
adoption remain in progress.

## Instruction FP state and Settings calls

The native Settings entry shares explicit FP and condition state with the real
217-row runtime-math source. Source owns instruction order, operand capture,
memory writes, stack changes and current GP consumers. The instruction backend
supplies one reached operation, its architectural result/status delta and any
delivered exception; it does not supply a completed Settings or math-policy
result. Captured x87 raw80 data is separate from native EAX.

The four appended scalar operations are CVTSI2SS, MULSS, CVTSS2SD and CVTTSS2SI.
Only consumed low operands are required. Untouched XMM upper lanes keep their
deferred metadata, and a normal CVTTSS2SI must produce a full GP DWORD. A
delivered exception records its specified status before leaving normal source
flow. Broad unmasked FP/environment and native exception delivery remain open.

Named math reporters coordinate the same CPU, FP and condition state. The
three Settings terminal calls register the joint guard before constructing
their checked primitive entries; there is no successful terminal completion.
Failed or abandoned calls preserve completed memory/CALL effects and poison
the joint invocation instead of fabricating returned state.

The 374 FP-state and 605 scalar checks are separate from Settings' 1,217 and
math's 278. `runtime_math_fixture_fp.cpp` is compiled only into test executables,
not production archives or a complete runtime backend. Existing ABI/data
interfaces and vtables remain unchanged. See [math source and scope](NATIVE_RUNTIME_MATH.md).

## Register UCOMISS

UCOMISS is appended as opcode 21; the earlier opcode values, APIs and vtables
remain unchanged. This boundary supports the register-register form used by the
two selected Feedback compare sites. It acquires only both reached low 32-bit
XMM operands and actual MXCSR, retaining unconsumed upper-lane metadata. A
normal result publishes the six arithmetic compare flags and one four-byte
MXCSR update through the joint commit, with no XMM, GP or x87 destination.
Represented exception delivery preserves prior conditions and validates its
matching instruction origin.

The 1,198-check UCOMISS suite covers the condition/status contract, sparse and
same-register demand, captured return phases, retained upper lanes and the
actual two compare/JB/conversion/signed-CMP suffixes. Its hardware adapter is
test-only and uses masked supported MXCSR configurations. Protocol delivery
fixtures do not establish general unmasked numeric or native OS fault/unwind
parity. The complete Feedback entry and runtime backend remain unfinished. See
[FP instruction scope](NATIVE_RUNTIME_MATH.md#register-ucomiss).

## Native feedback query

The [74-row native query](TARGET_FEEDBACK.md#native-feedback-query) retains two
void captured-target sidecars for its actual virtual algorithms. The first
`table+0x28` target is captured after receiver adjustment and before its CALL
word; the second `table+0x20` target is captured after both argument PUSHes and
before its CALL word. Joint coordination supplies immutable actual CPU-entry
and FP views and keeps returned GP/ESP/FS0 available from that exact call phase.

Output bytes are actual checked shared-storage writes, including partial and
aliased effects. No typed output record, initialized scratch, query-byte result
or inferred callee cleanup substitutes for those effects. The same issued CALL
enters the existing cookie source, followed by actual late POPs and RET4. Its
4,445-check suite separates public behavior from supplementary row coverage.
The two virtual algorithms, runtime acquisition and complete native Feedback/
prescreen integration remain explicit boundaries. This query adds no numerical
FP instruction or dependency on UCOMISS.

## Native property lookup

The [31-row outer property lookup and 61-row recursive child](TARGET_FEEDBACK.md#native-property-lookup)
share current CPU and condition state. Both real CALL sites enter the owned
child body with physical argument pushes and issued return words. Each entry
owns four GP saves, current ESP, POP order and return checks; caller ADD12,
outer RET12 and child plain RET retain their distinct source effects.

Repeated pointer loads and current physical parent-argument reloads preserve
output aliases. Integer conditions and wrapping offsets remain live through
zero-result continuation. The two `void` APIs derive EAX and output storage
directly without an opaque result algorithm or FP backend. FP and FS0 remain
untouched, while optional output and unreached vector data stay lazy.

The corrected property suite contributes **213,174 checks**. Together with
the published **73 suites / 2,087,672 checks**, the component total is
**74 suites / 2,300,846 checks**. Collection population and live engine
bindings remain outside these two entries.

## Native resource getter

The separate [53-row resource getter](TARGET_FEEDBACK.md#native-resource-getter)
owns both cold initialization and warm returns. Its two void CRT boundaries
use the same joint CPU/FP/condition guard and immutable entry views as the
query. Actual returned ESP controls cleanup and later stack accesses; footer
entry ECX retains the header-returned metadata. The source's scratch store can
overwrite its saved-EAX slot, and POP ECX reads the actual current bytes.

The matched-pattern-plus-four runtime operand is consumed only at its reached
MOV. Two real dereferences remain separated by the cache store and actual
footer. TLS acquisition is pure per-load data, not an epoch-result callback.
The resource has no FP instruction or direct FS0 access; optional GP, FP and
FS0 state remains lazy. Named CRT bindings and later source consumers use the
exact phase when they genuinely need it. Existing interfaces and vtables,
including the earlier initialized resource route, remain unchanged.

The resource suite contributes 3,071 checks; the matching strict x86
checkpoint passes **73 suites / 2,087,672 checks**. Both actual CRT algorithms, live runtime bindings and
native fault/unwind behavior remain outside this source component.

## Closed source and actual native boundaries

`begin_call` writes the corroborated return address at physical ESP minus four.
The caller captures an indirect target after preceding argument pushes and
before that return write. Closed helpers then own their actual prologue stores,
register assignments, stack operations, POP order and return checks. A dynamic
EBP or ESP remains live; an epilogue cannot reuse its original frame address.

A reached register PUSH consumes the full DWORD through `push_word(uint32_t)`.
Missing saved-register bits fail at that PUSH, after earlier completed effects.
This is distinct from eagerly acquiring all incoming registers at entry.
Each POP reads the actual four bytes at current physical ESP; unavailable
physical saves are not deferred or invented.


An unclosed native primitive receives its issued call context and the checked
storage. Its normal return establishes the reached continuation. The state then
requires actual returned data rather than assuming the original return cell or
calling-convention register preservation. A failed primitive retains earlier
memory effects and makes that uncertain invocation unusable until a new boundary
is acquired.

Actual backends use the context's storage for aliased reads and writes. The
checked storage rejects legacy allocation, copy and disposal routes that could
bypass that context. Each named backend remains an explicit actual dependency;
this layer supplies no replacement movement, tracing or math-policy result.

## Shared primitive entry

`CandidateNativePrimitiveEntry` validates the issued call before capturing
immutable lazy metadata for all eight GP registers. Its storage and stack
accessors retain the current checked alias view, including nested calls.
Constructing or copying entry metadata acquires no unknown GP values. Poisoned
and expired invocation guards apply before access. The generator entry type and
the bank call context use this same class.

## Captured phases and live registers

Each call has an invocation identity and a monotonically issued ordinal. Data
queries name that exact normal-return snapshot, including when a nested call
with a larger ordinal finishes before its outer call. They never refer to a
later host register or current stack image.

All eight general registers are supported. Returned words remain deferred until
an instruction consumes them. A source assignment cancels its own pending input;
a MOV or retained value copy preserves the original phase without querying it.
Copied values share the exact captured acquisition. They cannot dereference a
destroyed invocation: subsequent operations fail through an expiry guard.

Partial register writes preserve bit-level knowledge. An AL, AH or AX write
defines only those bits and does not acquire the rest of its pending DWORD.
`read_masked` consumes selected bits in their original positions; a later full
read combines source-written bits with the original captured register phase.
Copies retain their own overrides while sharing that phase acquisition.
Unbound preserved bits stay unavailable. After an actual AL-returning call,
normal opaque completion comes first, followed by the known AL assignment.
A subsequent TEST AL therefore needs no otherwise unused high EAX input.

The [Worker condition and member getter](CANDIDATE_NATIVE_LEAVES.md#worker-condition-and-member-getter)
provide two further complete source examples. The condition's early MOV AL,1
preserves actual incoming high bits; its late SETE retains fresh actor-pointer
high bits, while XOR defines full zero. The getter overwrites full EAX from
checked current memory. Their immediate known callers consume AL and full EAX
respectively and replace arithmetic flags before branching. No general
returned-EFLAGS contract or calling-convention register fallback is added.


ESP is actual phase data too. Source pushes, argument cleanup and dynamic
epilogues use that physical value. Virtual FS:[0] is acquired lazily, updated by
known source installations/restorations and reacquired after an unclosed call.
Host FS is untouched.

## Byte knowledge and directional access

The supplied envelope covers every reached CPU-stack address, including dynamic
redirects. It can cover the entire 32-bit address space. A smaller envelope needs
an actual coverage contract; a guessed frame extent is insufficient. Explicit
stack accesses check that coverage when consumed.

An unclosed call invalidates the entire envelope, including bytes above its
original return cell. For example, runtime math can rewrite its argument there.
Object and descriptor pointers that alias this region consume the same current
bytes. Ordinary storage outside the proved envelope retains its live backing.

Loads request only the maximal unknown runs needed by that instruction. Each
actual input must have the exact extent and is captured before materialization.
Completed source writes override older snapshots. Missing or short input fails
at that load and preserves earlier completed effects.

`read_bytes` and `write_bytes` separate loads from completed stores of captured
bytes. A write-only destination needs no old contents. Both checked reads and
writes honor the backing's directional overrides. The State memory wrapper uses
this interface for its scalar, pair and vector operations; angle fixtures can
therefore reject all reads of output storage while still producing the basis.

Legacy mutable `bind_bytes` on checked storage means read-and-bind. Joined source
writers must use the directional setter and reacquire views across actual calls.
Keeping a raw span or unchecked backing reference across those boundaries would
lose the required phase and alias behavior.

Rebuild affected source components together. The added virtual storage methods
change internal vtable layouts; earlier prebuilt component libraries cannot be
mixed with the new headers.

## Angle-vector source entry

`candidate_entry_angle_vectors_with_abi_ordinary` implements the complete
105-row helper at `0x41574070`. Its 94 arithmetic rows share one implementation
with the existing body projection. The ABI route owns four register saves,
the reservation of `0x78` stack bytes, all six actual CRT boundaries and the real
POP/RET sequence. Frame acquisition happens after the known prologue writes;
the four arguments are read from their actual cells without an overlay.

Each math argument comes from the XMM value already stored by source. There is
no added caller-side stack read before CALL. The actual backend can read its
argument through the issued context after the return word is present. Returned
DWORDs represent historical x87-to-FSTP32 bits and never substitute for native
EAX. Subsequent stores use the actual returned ESP; EBP remains the live angle
pointer, and output registers can redirect stores into saved cells.

The closed helper's plain RET is checked after the actual four POPs. Its known
movement callers remove their 16 argument bytes separately. The native generator and history lookup use this source route. The enclosing
Worker connection remains unfinished.

## Complete State graph

The native matrix processor and its transitive client correction graph now
share this invocation state, including the entry-aware angle route. Closed
source owns register saves, alignment, virtual FS0, dynamic stack operations and
returns. Every fixed-address constant operand uses checked live storage at its
actual width. Explicit primitive-entry sine/cosine bindings replace no policy
or matrix result, and a missing binding fails at its reached call.

The dedicated native State suite has 972 checks. The ordinary State suite (353 checks) and
established angle ABI suite (343 checks) remain separate compatibility fixtures. Full
FP/status/traps, cold initializers, unwind and runtime acquisition remain open.

## Validation scope

The call-state suite passes 127 checks, the native angle entry 343 and State 353.
Authored x86 tests cover current bytes above the return cell, write-only unknown
ranges, overlapping input materialization, copied register snapshots, nested
return order, actual ESP, virtual FS0, expired invocations and failure prefixes.
The State suite also runs the real angle arithmetic through directional storage
and retains completed scratch writes when the third actual CRT call fails.
Native fixtures cover changed stack/pointer registers and stores into saved
registers or RET. A nonzero finite rotation matches an independent matrix and
the existing route's output bits.

This component models call data. Full FP/status behavior, native backends,
SEH/unwind and complete in-game acceptance remain separate unfinished work.
The playable release continues to use the original compiled core.
