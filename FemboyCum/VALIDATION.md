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
No native core was executed, and the optional Lua Event special route remains
unsupported until those bindings are established. See
[voice call evidence and scope](research-tools/VOICE_CALL_RECONSTRUCTION.md).

The source/input check continues to validate all 33 recovered-source hashes and
225 pinned upstream hashes. The full Core/DLL build is still blocked by the
withheld exponent table.
