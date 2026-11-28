# Native Feedback entry and cache path

The experimental native entry at `414AB5D0` now executes its selected 83-row
graph through checked CPU, physical stack, condition and floating-point state.
Its query calls the recovered `41B72A10` wrapper. Both kind-3/kind-2 prescreens
call the real `414793D0` source, and both cache calls enter their recovered
native wrapper bodies. This is separate from adopting the entry in Worker.

| Component | Reachable selected rows | Scope |
| --- | ---: | --- |
| Candidate Feedback `414AB5D0` | 83 | Native frame, actual query/prescreens, qualification, publication, cookie, RET4 |
| Compact cache `413F8870` | 34 | Current enable/cache policy, gate and compact source, RET8 |
| Larger cache `413F3A40` | 33 | Current enable/cache policy, physical reader call and publication, RET12 |
| Compact reader `413FE770` | 149 | Native policy, physical collection/release calls, FS0 and RET8 |
| Gate `41B71C70` and property tail `41B6CF80` | 88 | Eight-row fast gate plus 80-row tail, real recursive property source |

The historical compact linear span has 151 rows. Two alignment NOPs at
`413FE7E9` and `413FE8B1` are unreachable from the public entry. The new source
and authored trace cover the actual 149-row graph, including its terminal call;
no artificial entry is used to claim coverage of padding.

## Owned behavior

Feedback owns the real four GP saves, eight-byte stack alignment and 360-byte
allocation. Its query receives the actual output scratch pointer and writes
physical memory. The byte at scratch `+13C` is read before the initial
candidate `E0/DC/E4` clears. There is no invented output initialization or
typed query-byte return in this native entry.

Kind 3 precedes kind 2. Actual FSTP32, signed CVTSI2SS, UCOMISS, CVTTSS2SI and
signed CMP/JLE decide qualification through shared instruction state. An
unordered comparison follows JB and skips conversion; an infinite conversion
can produce the native indefinite DWORD with sticky invalid status. Current
candidate fields are reread at the reached instructions. Genuine origins for
each prescreen and each caller FSTP32 remain separate inputs.

Candidate byte `+19` and current referenced entry `+B0` bit `400` are updated
before query-byte bypass. On the remaining path, raw compact and larger
selections are stored to `E0` and `DC`, followed by a fresh referenced-entry
`+58` read into `E4`. Child mutations of initially cleared fields survive;
no extra reset is inserted. The final cookie enters the recovered source
comparator, followed by physical POPs and RET4.

Both caches preserve the profile CMP/SBB byte selection, current stamps and
publish order. The compact miss enters the real compact policy and performs
the caller's actual SUB ESP,8 after child RET8. The larger miss pushes four
physical reader arguments. Its complete native reader algorithm remains an
explicit named boundary in this checkpoint; an authored fixture result does
not establish that algorithm's reconstruction.

The gate's conditional jump enters its property tail with the same issued
boundary and return cell. The fast path writes only AL. The tail owns current
TLS/cache setup, FS0, real property lookup and the exact CRT/atexit calls.
The non-JA property-offset alternative remains unsupported after its actual
completed prefix.

## Validation and remaining dependencies

The four new suites pass 1,329 Feedback, 5,691 cache, 12,309 compact-reader and
617 gate checks. Their actual trace address sets match the verified selected
graphs: **83/67/149/88 rows**, totaling 387. Tests execute authored code and
supplied effects, not original core or game instructions.

Connected Feedback fixtures use the real query/prescreen/cache/gate/compact
source. They cover both qualification kinds, skipped conversions, raw cache
hits and a nonempty compact miss, initially cleared-field mutation, physical
arguments, actual stored output, cookie failures, missing bytes and partial
stores. The collector and larger-reader algorithms in that miss are authored
exact native boundary inputs. Their own source closure is still in progress.

The compact component covers raw override decisions, flag rereads, allocation
size/header arithmetic, invalid-allocation termination, current returned state,
saved FS0 mutation and partial failures. The cache fixtures cover all 256
profile-selector bytes, current ESI/ESP redirects, fresh stamps and skipped
arguments. Gate fixtures cover its same-boundary tail, partial AL result, cold
property initialization and guard endpoints.

Static evidence is the same pinned original core SHA-256
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`, base
`412A0000`, decoded with Capstone 5.0.9. Independent source-to-instruction
reviews found no remaining mismatch in these selected bodies. Numeric and
trace adapters stay test-only; runtime FP/environment acquisition, named
algorithms, faults/SEH/unwind and gameplay remain open. Worker adoption and the
excluded exponent-table/full-DLL limitation are unchanged.
