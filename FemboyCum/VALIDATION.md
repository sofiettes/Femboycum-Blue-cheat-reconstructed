# Prepared-copy validation

The prepared copy was validated on 2026-10-23 with MSVC 19.51.36260, a Win32 Visual Studio 2026 generator and Windows SDK 10.0.26100.0. Clean build directories and raw logs were kept outside this repository.

| Check | Result |
| --- | --- |
| Default configure | Passed. The missing proprietary table is explicitly diagnosed. |
| Default complete build | **Failed** with C1083 for `uniform_random_exp_tables.inc`, as documented. No complete public DLL build is claimed. |
| Existing independent target build | Passed for bit writer, hook transactions/publication, voice helpers and all 16 model suites. |
| Independent CTests | **20/20 passed**: four research library suites and 16 semantic model suites. |
| Optional configure with LuaJIT and Detours enabled | Passed, including vendor source-pin verification. |
| Independent Detours targets and CTests | Build passed; **3/3 tests passed** against authored local functions. |
| Vendored LuaJIT runtime | Built from source. A smoke check passed for version 20100, FFI loading and four-byte pointers. This does not validate the blocked Core/Lua host integration. |
| Source boundary checks | Passed: 33 model source hashes and 225 pinned upstream source/notice hashes. Build read logs were checked for original research inputs. |
| Selected authored development probes | The admitted writer/voice probe sources built with MSVC Win32 `/W4 /WX`. The writer replayed 6,632 generated authored cases; the voice probe matched the existing fixed64 zero-payload golden fixture. These add no native parity comparisons. |
| Tool output portability | Generated research outputs require explicit external scratch directories. Missing and in-source output paths were rejected in authored controls; selected generator/probe/comparer controls passed with private scratch. |

The 23 selected CTests are independently runnable existing targets. Their success does not constitute a full build, public redistribution permission, historical hook/message compatibility or game integration. The Core, DLL, complete default suite and Lua host integration remain blocked in this copy by the excluded table. The active private development tree's full-suite results are a separate record.

No original native module, protected payload or historical observer is executed by these checks. No hosted CI run or game acceptance result is claimed.

## Local x86 reconstruction validation, 2026-11-01

The published source baseline at `c3a3cad078699622157c869014e8488e0c556477`
was built with Microsoft MSVC 19.51.36260, the Windows SDK 10.0.26100.0,
Ninja Release, and four-byte pointers. The 20 independent component/model
suites and three authored-target Detours suites passed: **23/23 CTests**.
All 411 baseline source files remained unchanged during that run.

The new `fc_voice_call` component was then built separately using the same x86
toolchain. `research.voice_call` passed **152 authored checks**, covering early
engine/channel gates, unsigned callback status handling, partial/zero payloads,
overflow versus capacity clamp, normal send flags, and cleanup ownership.
This adds a 24th independently buildable test suite; the earlier 23-suite result
is a separate baseline run, not a claim that both ran in one invocation.

The component's normal-return sequence is supported by static inspection of the
pinned October 22 raw core, installed IDA Pro 9.4 instruction checks, and the
native unwind metadata. Its engine/Lua/transport adapters remain unimplemented.
No native core was executed. The subsequent candidate Lua connection is recorded
below; the concrete native engine transport is still absent. See
[voice call evidence and scope](research-tools/VOICE_CALL_RECONSTRUCTION.md).

The source/input check continues to validate all 33 recovered-source hashes and
225 pinned upstream hashes. The full Core/DLL build is still blocked by the
withheld exponent table.

## Independent Lua voice binding, 2026-11-01

The optional Lua runtime was freshly compiled from its 209 checksum-pinned source
files using MSVC x86 and Ninja. `fc_lua_components` and
`fc_lua_voice_call_tests` built without compiling or linking Core. The standalone
test passed **622 authored checks**, including an 80-budget Lua allocation-failure
sweep, nested transport sessions, protected callback errors, MULTRET/GC retention,
manual finalization, and cleanup on backend exceptions.

The current `research.voice_call` target also passed after the transport interface
split. The generic Event/owned-writer scratch smoke passed, and the complete-host
source object compiled separately; no claim is made that the Core-dependent host
linked or its full test suites ran.

The binding now connects `events.voice_message:call(callback)` to the recovered
call sequence when a `LuaVoiceCallBackend` is explicitly supplied. It still has no
concrete game transport. Slot selection, the candidate metatable/lease, exception
translation, and absent optional native error-handler configuration are documented
as candidate conventions rather than exact historical ABI behavior. No original
core or game code was executed by these checks.
