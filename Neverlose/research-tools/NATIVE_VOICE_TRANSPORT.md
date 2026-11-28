# Selected native voice transport

`fc_voice_transport_x86` implements the engine effects used by `fc_voice_call`
for Microsoft Win32/x86. `NativeVoiceTransport` accepts explicitly supplied,
already resolved engine, message constructor/destructor, and status logger
bindings. It does not load modules, find interfaces, inject code, or establish
that arbitrary supplied pointers match this ABI. Each active call needs a
separate session and valid objects/modules for its entire lifetime.

## Static evidence

The October 22 raw core remains pinned to SHA-256
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Its selected caller is `0x4199EEA0`. Installed IDA Pro 9.4 and Capstone agree on
144 additional caller instructions covering the transport and field writes.

The installed legacy engine inspected for the concrete ABI has SHA-256
`bcca98731eab8b72d1ef34fa5fe420f26ac98e8dd1d91698171d0ecd9935faa6`.
The following are **RVAs** within that exact engine, whose preferred image base
is `0x10000000`. IDA and Capstone agree on 214 selected engine instructions.

| Operation | RVA | Observed ABI |
| --- | --- | --- |
| Voice message constructor | `0x19F550` | Receiver in ECX, plain RET; return ignored |
| Direct message destructor | `0x19F3A0` | Receiver in ECX, plain RET; return ignored |
| Engine ready query | `0x0B6D40` | Engine in ECX, boolean in AL, plain RET |
| Engine channel query | `0x0B7910` | Engine in ECX, pointer in EAX, plain RET |
| Channel send | `0x256910` | Channel in ECX; message and two boolean stack arguments; all three exits RET 12 |

The `VEngineClient014` getter at RVA `0x0B6080` returns an object whose vtable
has the ready/channel entries at byte offsets `0x68`/`0x138`. The primary
`CNetChan` vtable at RVA `0x4C3438` places the selected send at byte offset
`0xA0`. Its return value is ignored by the original caller and the adapter.

The historical wrapper's constructor pattern has two matches in this engine;
its existing scanner selects the first, RVA `0x19F550`. The destructor match
is unique. A pattern match alone does not authenticate another engine build.

## Message storage and field projection

The core caller aligns its message storage to 16 bytes and clears 128 bytes
before calling the constructor. That is caller capacity, not a recovered
`sizeof`. The engine's scalar-deleting wrapper separately encodes an 88-byte
deallocation size for the selected class. The adapter preserves the caller's
128-byte provision and uses the direct destructor.

After construction it ORs `0x3E` into the byte at `+0x34`, preserving the other
bits and bytes. It writes XUID at `+0x18`, format zero at `+0x20`, sequence at
`+0x24`, section at `+0x28`, and sample offset at `+0x2C`. Overwriting format is
necessary: the inspected constructor initializes it to one. Other constructor
fields remain untouched. The channel is captured before the Lua callback.

Construction, send and destruction support the documented normal-return domain.
The transport destructor does not add an engine-message unwind action absent
from the native caller. Invalid operation ordering terminates; supplied bindings
must obey the controller's protocol. The logger is an authored callback carrying
the status, not a reconstruction of the original error text formatter.

## Validation boundary

The x86 fixture uses authored ABI thunks and fake engine/channel objects. It
checks receiver/stack layout, AL versus the remaining EAX bits, buffer alignment
and clearing, preserved constructor fields, payload writes, session isolation,
ignored send returns, and explicit destruction. No original engine or protected
core code is executed. This adapter does not by itself install a Lua backend,
bind a running game, or establish in-game delivery. The remaining Lua conventions
are recorded in [the call reconstruction](VOICE_CALL_RECONSTRUCTION.md).

The optional `fc_lua_native_voice_x86` interface target now supplies
`LuaNativeVoiceBackend`, a stable-address factory with an immutable binding
snapshot and a fresh transport per invocation. Its independent real-LuaJIT to
authored-x86 fixture covers normal/error/default-handler/nested calls without
Core or original-module execution. Applications still explicitly bind the
factory and establish all pointed-to object/module lifetimes.
