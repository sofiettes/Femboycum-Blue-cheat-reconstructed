# Cleanup and storage instruction evidence

I mapped two cleanup callers and their shared storage helper against the
original mapped binary. This study targets legacy CS:GO from 2023; the exact
game and original Neverlose build IDs remain unverified.

| Entry | Instructions | Bytes | Calls | Local normal edges |
| --- | ---: | ---: | ---: | ---: |
| `0x4204D016` | 88 | 254 | 13 direct CALL5 | 101 |
| `0x4204D331` | 40 | 105 | 5 direct CALL5 | 45 |
| `0x4203D838` | 22 | 58 | 2 direct CALL5, 2 indirect CALL6 | 23 |

The [instruction map](cleanup-storage-original-instructions.json) records all
150 selected instructions, 417 bytes and 169 local normal edges. It includes
the mapped input's SHA-256, each opcode and successor, all 22 call operands,
and the three plain `RET` encodings. These are scoped evidence counts, not a
percentage of the complete binary.

Both callers test their current context pointer, compare separately loaded
fields with global cells, and push a current EAX value before each reached
call to `0x4203D838`. The 13 and five sites are existing native calls.

The storage helper checks its formal at `[EBP+8]` and rereads it for the later
`PUSH`. Its first indirect call reads the target cell at `0x421B8E7C`, after
pushing the formal, zero and the current DWORD at `0x425288C8`. A nonzero
returned EAX takes the short return path. The error path reaches the indirect
cell at `0x421B8DE8`, then direct calls to `0x42026FFD` and `0x42026FB4`.

Between those direct calls, `0x4203D866` copies EAX to ESI. After the second
call, `0x4203D86D` stores the current ESI through the current EAX. The map alone
does not establish register preservation across that call. The helper's three
register-to-register MOVs are recorded individually, including its entry
`MOV EDI,EDI` and frame `MOV EBP,ESP`.

I am still reconstructing and validating the combined source paths. This
publication contains static instruction evidence; it does not establish a
working replacement core, native exception behavior or complete runtime
integration. Local CALL successors describe normal returns only.
