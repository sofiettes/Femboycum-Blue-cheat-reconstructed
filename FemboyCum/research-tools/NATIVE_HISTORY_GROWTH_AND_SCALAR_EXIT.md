# Native history growth and scalar exit finding

I recovered the complete selected growth and exit-finding bodies from the
pinned core and connected their actual parent CALLs to shared source. The
required lookup/generator route now includes growth. The required Scalar/Loss
route now includes exit finding, with separate Primary trace components.
Earlier ordinary overloads retain their documented native boundaries.

The affected checkpoint passes 21 suites / 52,228 authored checks: a
20-suite regression run / 51,670 plus the dedicated Loss/Exit join / 558.

| Entry | Selected rows | Instruction bytes | CALL sites | Standalone checks |
| --- | ---: | ---: | ---: | ---: |
| History growth `4134E3E0` | 106 | 293 | 8 | 11,533 |
| Exit finding `413715B0` | 532 | 1,609 | 13 | 3,311 |

Fresh static traversal, source annotations and authored execution address sets
agree for both bodies. Growth has no wrapper patch or guard projection. Exit
has two guarded ordinary successors and 128 successful-wrapper NOP bytes;
unsupported alternatives reject after their completed instruction prefixes.
These are authored source tests, not observations of original game execution.

## Growth and its parent connection

`CandidateHistoryGeneratorSourceNativeComponents` requires the ordinary
generator components and `CandidateHistoryGrowthSharedNativeComponents`.
`CandidateHistoryLookupSourceNativeComponents` requires that stronger
generator bundle. Generator's actual CALL at `413432AC` enters growth source
before any opaque-call completion is created. Growth owns its five PUSHes,
including incoming EAX, both formal slots and RET8; Generator then performs
its original SUB ESP8.

The source preserves signed capacity arithmetic, maximum count checks, small
and aligned allocation, the raw allocation header and current returned
registers. Fill, copy and disposal retain their actual native CALL arguments
and returned phases. The three descriptor stores publish begin, end and
capacity in instruction order. Allocator/CRT internals remain exact named
native effects. The three terminal algorithms reject after their actual
prefixes, including an unexpected normal terminal return; native unwind is
not synthesized. The body has no FP instruction, x87 origin, TLS or cookie.

The lookup/generator/growth fixture passes 2,969 checks. It keeps the whole
Growth callback unavailable, reaches actual allocation/fill/copy/disposal
across 16 caller stack residues, preserves the old record byte for byte and
generates the new record before Lookup scans it. It also checks all four
ordinary primitive failures, physical RET8/SUB ESP8, current frames, record
bytes and the generator's independent FSTP origins. Standalone growth tests
cover small/aligned/zero capacity, limits, all terminal paths, unavailable
incoming/returned state and partial PUSH/header/descriptor publication.

## Exit finding and its parent connection

`PointScalarLossSourceNativeComponents` requires the ordinary loss components
and `PointScalarExitSharedNativeComponents`. Scalar's connected bundle now
requires that source bundle. Loss's actual exit CALL enters recovered source
before opaque handling. Exit owns its four saves, 0x64-byte locals, real
Filter11 and Primary103 calls, cookie4 and RET16. Loss then resumes its actual
post-call instruction phase and retains RET4.

Exit preserves the signed iteration bound, contents loop, both trace paths,
surface and entity decisions, class suffix checks and fallback publication.
It captures virtual/signature targets at the actual instructions. Contents,
entity-list, class and matched client bodies remain exact native effects.
Unwritten trace data stays supplied and can remain unavailable until read;
there is no whole-output initialization or completed Boolean provider. Exit
has no x87 instruction or separate origin argument.

The full Scalar fixture passes 1,283 checks, retaining the prior literal
Gate/Factor/Loss results while traversing real Exit, Filter and Primary source.
The whole Exit callback throws. Standalone Exit covers all selected rows,
both PEB guards, all reached live binding and primitive failures, returned
frames/registers, target/CALL aliasing, lazy inputs, partial cookie/output
stores and 16 caller stack residues. Complete child instruction coverage
comes from the standalone suites; a parent anchor does not establish every
combination of nested branches.

The dedicated Loss/Exit join passes 558 checks. It covers the numeric
`0x429F5555` result, the uninitialized signed surface WORD, source-owned
fallback coordinates/index and both iteration bounds. It also checks 16
caller residues, current Primary ESP, three distinct physical cookies,
target/CALL aliasing, missing live bindings, lazy GP/x87 data and partial
source endpoint publication. All supplied primitive effects belong to their
actual issued calls.

## Remaining work

Movement, relation `41B70A30`, matched client routines, the remaining History
time/state/matrix graph and runtime helpers still have explicit native
boundaries. Live bindings, original fault/unwind continuation, full binary
reconstruction and gameplay remain unfinished. The original core and game
were not executed, loaded or used as component build/test inputs. Research
binaries and analysis receipts remain outside the source checkout.
