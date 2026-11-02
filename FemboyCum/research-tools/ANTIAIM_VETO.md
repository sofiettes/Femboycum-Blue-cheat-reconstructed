# Anti-aim pending-drop veto

I reconstructed the supported flow of `0x41365CF0` in `fc_antiaim_veto`.
It models the pending stamp and stale marker used by the anti-aim entry path.
The surrounding angle and movement logic is still being reconstructed.

| Pending stamp | Result | Effects |
| --- | --- | --- |
| `0xFFFFFFFF` | false | Returns without reading external state |
| Matches current stamp | true | Conditionally writes 1 through the published byte pointer |
| Stale | false | Sets stale marker, checks environment, submits `drop`, then clears stamp |

The matching path reads both first blockers before testing their OR. Only if
both are zero does it read the third blocker, then the enable byte, then resolve
the published pointer. Those byte names describe the write conditions; their
wider gameplay meanings remain unresolved. The saved-byte alias is known, but
its full send-packet interpretation is unproved.

The stale path clears its stamp only after the command returns. An unsupported
environment raises an explicit boundary after the marker write. A failed
callback retains earlier writes; the implementation adds no cleanup that the
native caller did not establish. Engine and data access are supplied effects.
The native result is Boolean AL, without a promise about the upper EAX bits.

The pinned October 22 core SHA-256 is
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Installed IDA 9.4 corroborated 227 selected core rows. Another 11 engine rows
confirm the selected `VEngineClient014` slot `+0x1B0` takes one command string
and ends RET 4. No original code was executed.

CTest `research.antiaim_veto` passed **283 checks** under MSVC x86 `/W4 /WX`.
The cases cover lazy dependencies, noncanonical flag bytes, stamp boundaries,
write/command order, unsupported paths and callback failures. The target builds
without Core and does not bind a running game.
