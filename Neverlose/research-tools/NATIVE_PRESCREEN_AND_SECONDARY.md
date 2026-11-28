# Native prescreen and secondary factor

The selected entries at `414793D0` and `4148C720` now have independent native
source components. They join the recovered adjustment entry `41370D00` and
property lookup `41B89800` directly through the same checked CPU, stack,
condition and floating-point state.

| Entry | Selected instructions | Actual CALL sites |
| --- | ---: | ---: |
| Prescreen `414793D0` | 185 | 14 |
| Secondary factor `4148C720` | 99 | 7 |

These are complete selected ordinary graphs, including their cold initialization
branches. Opaque guard alternatives remain explicit unsupported paths. This
does not establish complete binary coverage or working gameplay.

## Static evidence

The portable `v1.1.5` release ZIP has SHA-256
`95a20cc7bcbd116f909caca9aa32b164010bb488de134672faf953fd041ec0dd`.
Its wrapper's `BINARY/101` resource is the 55,578,624-byte original core with
SHA-256 `682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e`.
Static virtual addresses map to file offsets by subtracting `412A0000`.

Capstone 5.0.9 decoded both selected graphs from those verified bytes. A separate
instruction review checked all selected addresses, branch successors and
CALL sites. Prescreen covers 868 instruction bytes; secondary covers 438.
These are static byte observations and source reviews. Neither the original
core nor game instructions were executed for this checkpoint.

The two graphs have no selected instruction overlap with literal-address
patches or NOP spans found in the current wrapper source. This is a bounded
source comparison, not proof of all effects of wrapper initialization or live
runtime bindings. Reads of mutable globals, constants and TLS remain supplied
at their actual reached instructions.

## Prescreen behavior

The entry receives the candidate in ECX and one physical stack argument.
It owns its four register saves, 36-byte local allocation, FS0 registration,
current stack accesses and RET4. The first two branches admit only EDX zero
or unsigned EDX greater than `3FFFF`; the intervening opaque path fails after
the completed source prefix.

The numerical path subtracts three current candidate coordinates, squares
each component, evaluates `Y² + X²` followed by `Z² + (Y² + X²)`, and takes
a square root.
It then multiplies and adds the two live constants. The exact two outgoing
binary64 arguments enter the named CRT `42032780` call. Its returned shared
x87 state is stored with FSTP32 before the retained scalar is multiplied by
the stored result. No host `pow` calculation replaces that named dependency.

A selected word equal to 31 returns this scalar via the actual final FLD32.
Otherwise, the current formal argument selects a candidate scalar; the body
pushes the four physical words and directly enters recovered adjustment source.
That child's raw80 result remains in shared state. No outer float conversion
or second result load is added.

Both cold property lookups run the real recursive source. Their unsigned
offset guards admit `0..12000` and `FFFFFF00..FFFFFFFF`. Other values fail at
the reached guard. CRT header/footer and atexit calls remain exact named
primitive bindings. Their normal returns can change later stack, register,
TLS, property and FP inputs; the source retains those actual phases.

## Secondary-factor behavior

The smaller entry uses the signed DWORD at the current descriptor's `+F0`
directly as its initial scalar. It shares the same selected-word test,
candidate scalar multiplication and direct adjustment call. It has no distance
or power calculation. Its word-equals-31 route returns through FLD32 at
`4148C799`, while its other route retains the adjustment child's raw80 result.

The source owns its four saved registers, 32-byte local allocation, FS0 state,
seven CALL sites and RET4. The single cold property guard has the same unsigned
offset domain as prescreen. Missing inputs fail at consumption, preserving
completed stores instead of inventing native unwinding.

## Reproducing the input

The original core remains excluded from Git. Download the published release
to a local research directory, then run from the repository root:

```powershell
gh release download v1.1.5 --repo sofiettes/Neverlose-Blue-cheat-reconstructed --pattern Neverlose-1.1.5-Windows.zip --dir <research-directory>
python tools/extract_release_core.py --archive <research-directory>/Neverlose-1.1.5-Windows.zip --output-dir <research-directory>/analysis
```

The standard-library extractor verifies both pinned hashes and reads the PE
resource without loading the DLL. Output inside the checkout is rejected.
Existing different input bytes are preserved. Component builds and authored
tests do not read this recovered binary.

## Authored validation

The two native suites pass 1,331 prescreen and 990 secondary checks. Public
entries exercise actual behavior; supplementary traces reach the exact 185/99
selected address sets. Tests include both return routes, direct child calls,
cold setup, physical power arguments, signed conversion, guard endpoints,
separate genuine origins, current backing reads and partial failures. The
focused six-suite regression pass totals 3,589,001 checks on MSVC x86 19.44.
See [validation](../VALIDATION.md#native-prescreen-and-secondary-factor-2026-11-28).

## Remaining scope

Native Feedback `414AB5D0`, Worker adoption, preparation/reference/policy-factor
entries and complete targeting, resolver and anti-aim owners remain unfinished.
The CRT power algorithm, runtime FP/environment acquisition, live engine and
formatter bindings, native fault/SEH/unwind and gameplay acceptance remain
separate dependencies. Masked authored numeric fixtures do not establish
general unmasked processor behavior. The excluded exponent table still blocks
the full reconstructed DLL; the portable release uses its original core.
