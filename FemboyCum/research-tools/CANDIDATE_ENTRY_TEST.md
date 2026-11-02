# Candidate entry test

`fc_candidate_entry_test` implements the supported entry-test controller at
`0x413FFE80` after successful setup by the supplied October 22 wrapper. The
known preparation caller consumes AL, so the public function returns that byte.

The static proof matches all **614 ordinary raw body instructions** in IDA Pro
9.4. Its separate source-derived wrapper view contains **652 decoded or symbolic
nodes**. The complete 678-instruction raw proof also includes the preparation
call and checksum/PEB failure boundaries. These scopes overlap and are counted
separately.

## Recovered behavior

The controller retains the native checksum reads and surviving local value,
then follows the wrapper's unconditional continuation. The interface immediate
at `0x41400188` requires the actual resolved `VClientEntityList003` token. PEB
inputs represent the successful wrapper hook's effective fake-page load.
See [wrapper baseline scope](WRAPPER_BASELINE.md).

The raw option DWORD remains intact; its low byte selects the supplied time
value or the real recovered time getter. Entry cache writes, signed tick/index
decisions, complete 48-byte state initialization and all five matrix-bank
copy/process paths remain source policy. Named engine, state, matrix-processing,
query and CRT calls are explicit dependencies. Their results do not replace the
enclosing controller's decisions.

Captured virtual targets are acquired before later alias-visible stores and
passed explicitly to their actual backends. Shared frame/object storage retains
native cached versus fresh reads. The diagnostic branch publishes its four
formatter arguments to the actual stack cells before reloading the actor and
making the call. Earlier stores survive a missing dependency or thrown call.

## Validation and remaining integration

The strict MSVC x86 suite passes **4,546 authored checks**. Fixtures cover
mode/option/flag/count paths, initialized state bytes, runtime operand identity,
captured dispatch targets, live argument/context/count redirection, exceptional
floating-point inputs and partial effects at failing named calls. Independent
source and fixture review is clear.

Its explicit processing overload calls the real recovered matrix processor at
all five native sites while retaining the test's own inline 48-byte state.
The suite follows both real client correction paths and verifies endpoints and
segment lengths, shared native frames, late actor/flag changes and per-bank
failure prefixes. Baseline history preparation uses this composed overload.
Existing raw-reference entry points retain their own documented scope.
Engine bindings, native
ABI/SEH, cold initialization, complete floating-point status/payload parity and
end-to-end gameplay acceptance remain unfinished. The tests execute authored
source and do not run the original core or game.
