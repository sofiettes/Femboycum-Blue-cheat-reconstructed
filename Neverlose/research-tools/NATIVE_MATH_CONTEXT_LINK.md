# Math context-link caller

`apply_runtime_math_context_link_4203ddb6_ordinary` reconstructs the selected
**30-instruction / 75-byte** body at `4203DDB6`. It retains three direct CALL5
sites, five conditional branches and its checked RET0. Its bounded normal
own graph has **34 transitions**. The three lower algorithms remain distinct
unresolved evidence bindings, separately identified by `4204C998`,
`4204CA19` and `4204C91B`; no host API, SDK symbol or cleanup ABI is substituted.

## Current source state

The initial MOV EDI,EDI genuinely consumes current EDI. The source physically
saves current EBP/ESI, obtains its first formal from the current frame and
checks the record field at offset4Ch. A zero field bypasses the first two
lower calls. Otherwise the field is separately acquired for the first PUSH,
then freshly reloaded through the actual returned ESI after the first call.
Current EAX is compared with the reached global DWORD at `4252870C` and the
literal `424AE0D8`. A separate reached count at EAX+0Ch determines whether
the second lower call occurs. Earlier reads and lower effects are not cached
as substitutes for these later current operands.

Current returned EBP supplies the next formal, and current returned ESI
supplies the destination for its checked write-only store at offset4Ch.
Source POPs ESI before TEST EAX, so a representable POP-read callback changing
EAX affects the subsequent TEST/PUSH. The third static callee can be the first
actual dynamic child on the old-zero/new-nonzero path. Return inputs are keyed
by actual captured phases, with no phases invented for skipped calls.

Every source PUSH and field store captures its row-entry operands before
input acquisition. Directional read callbacks preserve the captured return
span while changing backing bytes. Real lower and deferred-input effects
remain separate from source publication: an argument/field alias may later
hold the final CALL's actual return word after legitimate reuse. The oracle
must follow that ordered state instead of preserving a nominal field value.

CMP defines all six modeled arithmetic flags. TEST defines logical flags
with AF unknown. Opaque normal returns make all six flags unknown until a
later source comparison or TEST. Final flags depend on the actual selected
path; no lower preservation is assumed. Actual returned ESP and checked
stack words govern POPs/RET0. Unused returned EAX/FP/old FS0 are not queried.

## Focused validation

The frozen software suite passes **3,525 checks**, with **23 uninstrumented
ordinary anchors and eight observer anchors** over eight finite profiles.
Only the full-path baseline spans all sixteen entry-stack residues; other
profiles select bypasses, high-bit count and redirected current frames.
The full path consumes six returned GP values and no unused EAX/FP/FS input.

All four raw exports are parsed independently: positive sets contain all
**30 unique rows and 34 own edges**; constructed sets contain 30 rows/31 edges,
overlap their positive sets and add no selections. Row reachability does not
claim completion of a failed instruction. Literal CMP/TEST flags, packet
geometry, current aliases, missing addresses/queries and complete failed
DWORD suffixes have independent oracles.

The clean LF archive passes **3,904 checks across two suites**: this
3,525-check fixture and the unchanged 379-check shared FP-state suite.

Ordinary physical packets check their reached source flags; intermediate
comparison evidence belongs to the separate observer. Row and own-edge
coverage are exported and parsed independently. An own CALL-to-continuation
edge requires an actual normal lower return; no lower-target, cross-invocation
or post-RET edge is added. Constructed rows and edges overlap their positive
sets and add no selections.

The record caller still uses its explicit unresolved third-callee binding at
`4203DFE2`. Source adoption, lower algorithms, native fault continuation, live
bindings and the standalone DLL remain unfinished. These software checks do
not execute the original module or a native numerical fixture.

```powershell
cmake --build <build> --config Debug --target fc_runtime_math_context_link_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir <build> -C Debug -R '^research\.(runtime_math_context_link_native|candidate_native_fp_state)$' --output-on-failure
```
