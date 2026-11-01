# Native borrowed writer userdata

The selected October 22 creator and common member-access paths hold a raw
`bf_write*`. They do not establish a safe retained-object API. The experimental
candidate's explicit call-scoped retirement remains authored policy.

This static checkpoint uses the pinned core SHA-256
`682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`
at base `0x412A0000`. Installed IDA Pro 9.4 corroborated 2,774 selected Capstone
instruction rows without original-code execution or input-byte changes.

## Observed representation and registration

- Creator `0x41968320` requests seven userdata bytes and rounds the returned
  address up to four-byte alignment. `0x41960EFC` stores one raw writer pointer
  in that aligned cell. The examined creator copies no 20-byte payload and
  writes no second ownership/expiry field. Null input pushes nil.
- Factory `0x4198CA30` installs `__eq`, `__pairs`, and a `__type` table containing
  the name and an `is` callback. `0x419AC900` is that type predicate, not `__gc`.
- The wider registrar at `0x41A39380` distinguishes six metatable variants.
  Selector 1 uses descriptor `0x41A241F0`, matching the voice writer's pointer
  class, and skips the generic `__gc` installation region. Owning variants take
  other branches that install finalizers.
- The descriptor's type-name construction identifies `bf_write*`; it does not
  identify a complete historical sol/Lua runtime version.
- Equality/type extraction and three examined member-dispatch wrappers validate
  class/type metadata, align the userdata cell, load its raw pointer and forward
  it to the member callback. No lease-generation or callback-active check was
  found in these selected paths.

## Remaining limits

The member-registration visitor at `0x41927920`, concrete member callbacks and
all possible later metatable changes have not been fully reconstructed. The
callback-result cleanup at `0x41394770` still needs a complete invalidation
audit. The selected observations do not prove that every retained-object use
is unchecked, safe, or successful after its native stack writer has expired.

The candidate uses its own metatable and fresh/active/retired lease states.
It keeps a strong wrapper root through callback/error handling and message
effects, then retires the borrow before its stack writer dies. Its manual
`__gc` behavior also belongs to that candidate API. These choices must not be
presented as the recovered native userdata ABI or native finalizer behavior.
