# Reference helper instruction evidence

I mapped the normal-return paths of `0x4203DF67` and its cleanup callee
`0x4203DFAD` against the original mapped binary. The study targets legacy
CS:GO from 2023; exact game and original Neverlose build IDs remain unverified.

| Entry | Instructions | Bytes | Direct CALL5 sites | Return |
| --- | ---: | ---: | ---: | --- |
| `0x4203DF67` | 23 | 70 | 3 | `RET 0xC` |
| `0x4203DFAD` | 5 | 12 | 1 | `RET` |

The [instruction map](reference-helper-df67-dfad.json) contains every selected
address, opcode, normal successor, direct target and return encoding. Its
SHA-256 identifies the 55,578,624-byte mapped `nl.bin` used for this evidence.

The main helper calls the frame helper at `0x41E02A10`, pushes the DWORD
pointed to by the current `[EBP+8]` value to `0x4202A185`, and follows the
pointer chain from current `[EBP+0xC]`. After two dereferences, the DWORD at
`+0x48` supplies the pointer used by `LOCK INC DWORD [EAX]` at `0x4203DF8C`.
The counter is reached through that pointer field. The locked operation must
retain atomic memory behavior and preserve CF while updating the other five
arithmetic flags.

The cleanup call at `0x4203DF96` reaches `0x4203DFAD`. That callee reads the
pointer at current `[EBP+0x10]`, pushes its pointed DWORD, calls `0x4202A19C`,
then executes `POP ECX` and `RET`. Each frame-relative access uses the current
EBP; the callees' returned register and stack state still needs validation.

I am still reconstructing the routine and checking native atomic behavior,
exceptional control flow and exact build provenance. This evidence records
28 instructions and four direct calls; full reconstruction and runtime
validation remain incomplete.
