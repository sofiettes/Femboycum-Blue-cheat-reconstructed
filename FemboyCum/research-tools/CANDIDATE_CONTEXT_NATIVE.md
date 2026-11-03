# Native context and history index

Two helpers now have complete source entries through the shared native call
state: the context-table lookup at `0x41343B20` and history-index adjustment at
`0x413341E0`. They read the caller's actual argument cells and own their reached
register writes, stack operations and return sequence.

The context helper loads its index into ECX, clears EAX, and reads the current
table slot only when the unsigned index is at most 64. It uses plain RET, so the
caller still owns argument cleanup. A missing argument fails before EAX is
cleared; a missing table slot retains that completed register prefix.

The index helper saves EDI and ESI, reserves its local bytes, then reads the
target and delta in native order. Its fast flag path skips the PEB, runtime
interface and engine call. The slow path retains the PEB loads and comparison,
uses the bound runtime MOV operand, and calls the actual integer virtual method
through its captured table and target.

After that call, the comparison and subtraction use actual returned EDI and
ESI. Cookie loads, saved-word restoration and RET use current physical ESP.
No calling-convention assumption restores the old registers or stack pointer.
AL operations preserve unknown upper bits until MOVZX defines the full EAX.

The security-cookie comparator is closed source too. Its CALL word is stored
before the fresh global comparison. Equality returns without changing general
registers; mismatch reaches an explicit nonreturning failure boundary. The
caller then copies its result to EAX, restores the saved words and uses plain
RET. Those saved words and CALL cells can alias the owner's flag bytes.

The 220-check fixture covers redirected return frames, changed returned
registers, saved-word and target aliases, cookie effects across repeated calls,
missing arguments and returned data, readonly stores, actual throws and damaged
return cells. The selected source reconciles six context rows, 63 index rows
and four cookie rows with the existing IDA evidence; the effective index path
also retains the baseline NOP and runtime-binding changes.

The enclosing history lookup, generator and Worker connections remain in
progress. This component does not supply live engine discovery, native failure
runtime or unwind handling, shared condition flags, floating-point parity, or a
complete reconstructed core.
