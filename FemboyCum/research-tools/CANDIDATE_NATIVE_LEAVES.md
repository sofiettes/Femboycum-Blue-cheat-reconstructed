# Native candidate helpers

## Complete native property lookup

The [property lookup](TARGET_FEEDBACK.md#native-property-lookup) owns its
31-row outer entry at `41B89800` and the complete 61-row recursive child at
`41B89240`. It retains leaf and nested priorities, 8/44-byte equality loops,
optional output, real reloads, physical GP/stack state, both CALL sites,
outer RET12, child plain RET, integer flags and wrapped-to-zero continuation.
The recursive algorithm is source-owned and leaves FP and FS0 untouched.

Its corrected suite contributes **213,174 checks**, with separate public
behavior and supplementary coverage of all 92 rows. The null-output nested
hit is checked with the optional pointer genuinely unavailable. Adding the
component to the published 73-suite checkpoint gives **74 suites / 2,300,846
checks**. Actual collection population, live engine bindings and complete
armor/adjustment remain unfinished.

## Complete native resource getter

The separate [resource entry at `41B6C670`](TARGET_FEEDBACK.md#native-resource-getter)
now has complete cold and warm 53-row source. It preserves signed TLS epoch
tests, the reached runtime operand, two actual dereferences, both void CRT
calls, current stack/register effects and plain RET. The existing initialized
16-row route and its interfaces remain unchanged.

Its corrected suite passes **3,071 checks** across 13 fixture families, with
157 public entries and 160 supplementary trace entries covering all 53 rows.
The trace copy is test-only. The focused record retains its historical
public70 basis. The matching full checkpoint passes **73 suites / 2,087,672
checks**, with all 72 earlier counts unchanged. The two
CRT algorithms, live bindings and complete armor/adjustment remain unfinished.

## Worker condition and member getter

`fc_candidate_worker_leaves_native` adds two separate complete native entries:

| Entry | Address | Rows / bytes | Source result |
| --- | --- | ---: | --- |
| `candidate_worker_condition_with_abi_ordinary` | `414F2240` | 26 / 111 | Actual EAX/ECX/EDX, including partial AL |
| `candidate_actor_member_with_abi_ordinary` | `41B70930` | 2 / 7 | Full DWORD from actual ECX+`0x9960` in EAX |

Both void APIs receive only an already-issued CALL and shared ABI state. They
validate that call and physical ESP, own every reached 1/4-byte checked read
and plain RET, and introduce no typed arguments/results, frame overlay,
whole-helper binding or new primitive/vtable. No child call, stack frame,
register save, FS0 access or SIMD/x87 operation occurs in either body.
Unwritten registers and FP state are left alone. Every reached RET consumes
the actual four-byte return word and cleans zero argument bytes.

The condition loads its profile from live `424F639C`. Each CMP-byte/SBB pair
chooses one of two source offsets using unsigned carry: selector zero chooses
C7C or B8C, while every nonzero byte chooses C7D or B8D. These are source
instructions and actual address reads, not logical selector inputs. The second
actor/index/array group is freshly read when reached; its byte index is fully
zero-extended and its DWORD comparison requires exactly two.

Early true completion changes AL alone, retaining incoming high 24 EAX bits
without acquiring them. Later SETE changes AL on the freshly loaded actor
pointer. A false low byte can therefore leave nonzero full EAX. The other false
paths execute full XOR zero. ECX and EDX retain their actual source-defined
profile/offset/index values. The getter performs its full unaligned-capable
DWORD load at wrapping `ECX+0x9960` and never inserts a null or property fallback.
Object pointers can alias the actual CALL word and share its current bytes.

The selected Worker calls return to TEST AL at `414A72F3` and TEST EAX at
`414A8066`. Those immediate consumers replace arithmetic conditions before the
next branch, so this bounded join needs no returned-condition API. Broader
EFLAGS, native fault/unwind and arbitrary-caller parity remain outside the
contract. The ordinary Worker's existing effects interfaces are unchanged;
these helpers do not complete its native adoption.

The new suite passes **1,708 checks** across **13 fixture families**. It invokes
the linked public exports 153 times, including precise failure cases. A
separate 153-invocation renamed-source run covers all 28 rows, with trace names
and objects excluded from production archives. Fixtures distinguish early
partial EAX, late pointer high bits and full XOR; cover every direct-read
failure prefix, both selector sites and maximum unsigned index, actual
read occurrences, wrapping/unaligned addresses, CALL-word aliases, current
return bytes and all four RET sites. The exact incoming-phase cases use an
authored named primitive return, never a completed leaf/controller result.

Build `fc_candidate_worker_leaves_native_tests`; run
`research.candidate_worker_leaves_native`. The Worker checkpoint passed
**67 suites / 383,628 checks**, retaining all 66 earlier counts. The preceding
[UCOMISS checkpoint](NATIVE_RUNTIME_MATH.md#register-ucomiss) passed **68 suites /
384,826 checks**. The preceding [native query checkpoint](TARGET_FEEDBACK.md#native-feedback-query)
passed **69 suites / 389,271 checks**, retaining this helper suite's count. The
[five scalar operations](NATIVE_RUNTIME_MATH.md#five-scalar-sse-operations) add
2,368 checks for the scalar checkpoint of **70 suites / 391,639 checks**.
The separate [108-byte x87 image component](NATIVE_RUNTIME_MATH.md#108-byte-x87-images)
adds 1,692,962 checks, giving **72 suites / 2,084,601 checks** within its explicit
observed-AMD/source-join profile. This helper suite remains unchanged. Full Worker,
remaining helpers/runtime bindings, full FP/flags/traps, native faults/unwind
and gameplay remain unfinished. The following 84-row cluster keeps its
separate existing source and 233-check suite.

## Existing suppression, gate, geometry and classifier cluster


`candidate_native_leaf.cpp` owns four complete selected x86 source entries:

| Entry | Address | Installed IDA rows |
| --- | --- | ---: |
| `candidate_history_suppressed_with_abi_ordinary` | `0x41B8AD90` | 10 |
| `candidate_population_fast_gate_with_abi_ordinary` | `0x413F6DB0` | 12 |
| `candidate_entry_geometry_with_abi_ordinary` | `0x413F45C0` | 25 |
| `candidate_context_float_classification_with_abi_ordinary` | `0x42026D1B` | 37 |

The entries validate the issued call and physical entry ESP before source
effects. Their actual register operations, saved cells, arguments and RETs use
the shared native ABI state. Partial-register results retain unknown preserved
bits. Suppression and the fast gate capture the real virtual target before
their actual external invocation; returned registers and stack data belong to
that precise call phase.

Geometry owns its two real stack arguments and RET 8. The classifier owns its
saved BP/SI, high/low WORD reads, NaN PUSH/POP sequence and plain RET. The native
generator calls this same implementation. No classifier implementation is
copied into the generator or replaced by a whole-policy callback.

The 233-check suite covers complete entry/return behavior, argument and saved
cell aliases, changed actual returned state, missing upper-register bits,
poisoned calls and failure prefixes. Installed IDA Pro 9.4
corroborates the complete 84-row cluster. FP control/status/trap behavior and
actual runtime acquisition remain separate requirements. The native
final-preparation parent now calls these entries; complete Worker, resolver and
gameplay integration remain unfinished.
