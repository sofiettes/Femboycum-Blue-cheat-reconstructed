# October 22 voice call sequence

`fc_voice_call` reconstructs the selected call sequence behind the special
`events.voice_message:call(...)` route. It uses the existing 20-byte bit writer
and VoiceData field projection. Engine queries, Lua invocation, logging,
message construction and transport remain explicit adapter effects.

This is an independently authored component, not a complete game adapter or
replacement for the native core. The optional Lua Event binding still rejects
the special route; this component is not yet connected to that binding.

## Evidence identity

- Raw core SHA-256:
  `682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
- Size: 55,578,624 bytes. This is a mapped x86 image with stripped headers.
- Wrapper address base: `0x412A0000`; file offset is address minus that base.
- Event hash: signed-byte DJB2, seed 5381, explicit input length.
  `voice_message` hashes to `0xDB78E17F`.
- Dispatcher special branch: `0x41A3C51F`, call at `0x41A3C551`, selected
  handler `0x4199EEA0`.

An exhaustive static guard proof partitions all 2^32 hash inputs into 44
classes. The existing source guard matches all classes: 17 skipped hashes,
one special hash and the remaining generic hashes. Installed IDA Pro 9.4 and
Capstone agree on all 56 guard instruction boundaries and bytes. This proves
the guard, not the full native call or game compatibility. Private input bytes,
disassembly and IDA databases are kept outside the source repository.

## Reconstructed normal sequence

1. Check the resolved engine reference, the engine boolean query at vtable
   byte offset `0x68`, and the channel query at byte offset `0x138`, in that
   order. A failed check returns before constructing the callback writer.
   These offsets do not establish names or a complete engine interface ABI.
2. Initialize 20 zero bytes, a zero bit cursor, and a clear overflow flag.
   Invoke the supplied callback through a protected Lua boundary.
3. Compare the returned status as an unsigned value. At `0x4199F169`, statuses
   below 2 bypass logging. Statuses 2 and above take the error-logging path
   and then continue to the same overflow check.
4. At `0x4199F298`, a nonzero overflow byte skips message construction and
   sending. Cursor exhaustion alone is not this predicate: an existing block
   write can clamp at capacity without setting overflow.
5. Otherwise project the five little-endian payload words using
   `project_voice_message20`: words 3/4 form XUID, word 1 is signed sequence
   bytes, word 0 is section number and word 2 is sample offset. Format is
   zero, and the selected presence mask is `0x3E`.
6. Construct the engine message, call the channel operation at vtable byte
   offset `0xA0` with flags `false, false`, then destroy the message.
   The native caller ignores the send return value, so the source reports
   `SendAttempted` rather than claiming delivery.
7. Release the callback result after the message is destroyed, or immediately
   after the overflow path. A logged callback error can therefore still lead
   to a zero or partially written payload being submitted.

## Ownership and exception boundary

The native x86 EH handler at `0x41A6F6E0` references FuncInfo `0x4220B0F4`.
Its three unwind entries at `0x4220B118` are:

| State | Next state | Cleanup action | Selected resource |
| --- | --- | --- | --- |
| 0 | -1 | `0x4199F3D0` | Lua callback reference pair |
| 1 | -1 | `0x4199F410` | Callback result |
| 2 | 1 | `0x4199F3F0` | Logging/string temporary |

The message constructor, channel call, and explicit message destructor run
with state 1. This caller's table has no engine-message destructor action.
It does not prove engine-message cleanup on a thrown call, nor does it prove
a leak: callee behavior remains unresolved. EHFlags 1 is not a `noexcept` flag.

The source component supports normal-return engine construction/send/destruction
through `noexcept` effects. It does not invent a stronger engine unwind policy.
Each active invocation needs its own adapter session state. Callback adapters
must contain Lua nonlocal exits inside a protected boundary. They release
setup references before returning, and each normal return transfers exactly
one callback-result cleanup obligation. A setup exception before that transfer
is the adapter's responsibility. A logging exception releases the result.

The writer is borrowed only during the callback. Retained Lua userdata lifetime,
the native userdata ABI, actual engine objects and transport bindings remain
unimplemented. A future candidate lease policy must be identified as authored
policy until original retained-userdata behavior has been established.

## Validation

Build target `fc_voice_call_tests` and run CTest `research.voice_call` in a
Win32/x86 MSVC configuration. The tests distinguish early gates, unsigned error
statuses, logging continuation, zero/partial/asymmetric payloads, overflow from
capacity clamp, false/false send flags, result ownership, and normal cleanup
ordering. They execute authored effects only. They are not a native-runtime
parity or in-game acceptance test.
