# Building Neverlose

## Prerequisites

- Windows with MSVC x86 C++ desktop tools and a Windows SDK.
- CMake 3.24 or newer, with support for the installed Visual Studio generator. Visual Studio 2026 requires a newer CMake release than the minimum.
- Python 3 for `tools/check_source_boundary.py` and optional development utilities.
- No original core, game module, launcher payload or prebuilt project library is a supported build input.

The development environment used Visual Studio 2026, MSVC 19.51.36260 and Windows SDK 10.0.26100.0. This is a tested environment record, not a requirement for a particular personal installation path. Older toolchains need independent validation.

## Full build: currently blocked by an excluded dependency

Run from the `Neverlose` source directory (containing this file and
`CMakeLists.txt`) in PowerShell with CMake on `PATH`:

```powershell
cmake -S . -B build/full -G "Visual Studio 18 2026" -A Win32 -DBUILD_TESTING=ON
cmake --build build/full --config Release --parallel 3
ctest --test-dir build/full -C Release --output-on-failure
```

For Visual Studio 2022, use `-G "Visual Studio 17 2022"` with an appropriate CMake installation. The existing convenience script accepts `-Generator` and `-BuildDirectory`:

```powershell
.\build.ps1 -Generator 'Visual Studio 18 2026' -BuildDirectory .\build\full
```

Configuration can succeed while compilation fails: `src/uniform_random_exp.cpp` includes the intentionally excluded `src/uniform_random_exp_tables.inc`. That file contains exact proprietary-module data whose redistribution rights remain unresolved. Consequently `fc_core`, `neverlose_experimental.dll`, the mock application and dependent full-suite tests are not standalone buildable in this candidate. Supplying a private file to make them compile would not validate the public source closure. No approximation or replacement implementation has been inserted.

## Native power source graph

From the `Neverlose` directory, the ordinary power entry and its recovered
source children build independently of Core. The default fixture uses
authored data and supported masked single-instruction backends:

```powershell
cmake -S . -B build/native-power -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/native-power --config Debug --target fc_native_power_shared_native_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/native-power -C Debug --output-on-failure -R '^research\.(native_power_shared_native|candidate_native_fp_state)$'
```

For the separate optional constant-binding corpus, explicitly reconfigure
the same build directory and run:

```powershell
cmake -S . -B build/native-power -DNATIVE_POWER_TEST_DATA_IMAGE="C:/path/to/matching-core-image.bin"
cmake --build build/native-power --config Debug --target fc_native_power_shared_native_tests
ctest --test-dir build/native-power -C Debug --output-on-failure -R '^research\.native_power_shared_native_bound_data$'
```

That fixture verifies the supplied image's exact size and SHA-256, then exposes
only 19 approved data ranges totaling 14,724 bytes from the verified snapshot.
It never executes or maps the original core as code. The default fixture needs
no private image; optional results have separate data provenance and coverage.
The reporter algorithms remain required external contracts. See
[source and numerical scope](research-tools/NATIVE_RUNTIME_MATH.md#native-power-source-graph).

## Power reporter wrappers

The two ordinary wrappers build independently of Core. Their fixture supplies
the actual named reporter phase and individual masked FP instructions:

```powershell
cmake -S . -B build/power-report -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/power-report --config Debug --target fc_runtime_power_report_helpers_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/power-report -C Debug --output-on-failure -R '^research\.(runtime_power_report_helpers|candidate_native_fp_state)$'
```

The reporter algorithm remains an explicit dependency. The source owns both
record layouts, actual CALL/RET, FP stores and post-call current-frame reloads.
See [wrapper contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-reporter-source-wrappers).

## Power special-case helpers

The three ordinary classification, parity and special-result helpers build
independently of Core, using the existing classifier and rounding source at
their actual nested CALLs:

```powershell
cmake -S . -B build/power-special -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/power-special --config Debug --target fc_runtime_power_special_helpers_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/power-special -C Debug --output-on-failure -R '^research\.(runtime_power_special_helpers|candidate_native_fp_state)$'
```

The fixture distinguishes ordinary masked input paths from four fallback rows
reached through an explicitly constructed post-classifier mutation. Numerical
work uses individual masked instruction fixtures. See
[the source contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-special-case-source-helpers).

## Power vector source instructions

The internal source dispatcher covers 207 raw XMM instructions in the selected
power graph, independently of its numerical instruction backend and Core:

```powershell
cmake -S . -B build/power-vector -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/power-vector --config Debug --target fc_runtime_power_vector_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/power-vector -C Debug --output-on-failure -R '^research\.(runtime_power_vector|candidate_native_fp_state)$'
```

This is a source-owned move/integer/bit-operation component. It does not
implement the enclosing power controller; the native power target above now
connects it. Genuine incoming XMM upper halves remain required when full-width
operations consume them. See
[the vector contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-vector-source-instructions).

## Power control and input helpers

The two ordinary source entries build independently of Core. Their tests cover
all 27 selected instructions and use the existing masked FLD fixture only for
individual numeric transfers:

```powershell
cmake -S . -B build/power-fp-helpers -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/power-fp-helpers --config Debug --target fc_runtime_power_fp_helpers_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/power-fp-helpers -C Debug --output-on-failure -R '^research\.(runtime_power_fp_helpers|candidate_native_fp_state)$'
```

`fc_runtime_power_fp_helpers` contains the source-owned control and input
entries, with actual CALL/RET, ordered memory effects and returned conditions.
Reserved PC01 is covered as control-word transport with constructed effects;
no PC01 numeric operation is executed. See
[the helper contracts](research-tools/NATIVE_RUNTIME_MATH.md#power-control-and-input-source-helpers).

## Power x87 numerical fixture

The test-only x86 MSVC backend observes eleven individual x87 forms, including
the nine additions and existing FRNDINT/FUCOM ST1. Its controls are masked;
unmasked effects belong to the separate constructed protocol suite.

```powershell
cmake -S . -B build/pow-x87-numeric -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/pow-x87-numeric --config Debug --target fc_native_pow_x87_tests fc_native_pow_x87_protocol_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/pow-x87-numeric -C Debug --output-on-failure -R '^research\.(native_pow_x87|native_pow_x87_protocol|candidate_native_fp_state)$'
```

The numerical suite writes `native-pow-x87-observed-profile.json` in its build
directory, recording actual CPU/VMM, admissions and instruction counts. Its
fully masked Microsoft Hv profile preserves observed FUCOMIP C1/DE behavior;
incompatible Intel-profile inputs reject before hardware. Transcendental bits
are environment-qualified. This adds no whole-power callback or live binding.

## Power x87 instruction protocol

The additional register/constant forms use a dedicated constructed-effects
suite, independently of the excluded Core table and any original binary:

```powershell
cmake -S . -B build/pow-x87 -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/pow-x87 --config Debug --target fc_native_pow_x87_protocol_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/pow-x87 -C Debug --output-on-failure -R '^research\.(native_pow_x87_protocol|candidate_native_fp_state)$'
```

The numerical fixture above is separate from the native power source target.
The Microsoft Hv comparison profile requires all six exception masks; default
Intel-contract tests also construct deferred unmasked effects without executing
an unmasked host instruction. See the
[instruction contracts](research-tools/NATIVE_RUNTIME_MATH.md#register-x87-forms-for-the-remaining-power-source).

## Double SSE numerical fixture

From the `Neverlose` directory, use a configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --parallel 3 --target fc_native_double_sse_tests fc_native_double_sse_protocol_tests fc_candidate_native_fp_state_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(native_double_sse|native_double_sse_protocol|candidate_native_fp_state)$'
```

The numerical suite passes 8,278 checks. With the separate protocol and shared
FP-state suites, the focused total is 34,502. The fixture is test-only, uses
masked supported low16 MXCSR controls and emits its observed hardware/admitted
mask profile in the build directory. It includes exact memory8 ADDSD and lazy
scalar high64 handling without changing the older fixture. See
[numerical scope](research-tools/NATIVE_RUNTIME_MATH.md#double-sse-numerical-fixture).

## Additional double SSE instruction protocol

From the `Neverlose` directory in a configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --target fc_native_double_sse_protocol_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.native_double_sse_protocol$'
```

This suite passes 25,845 constructed protocol checks for seven additive forms.
It validates request/result widths, lazy fields, control/status transitions and
atomic exception publication. It supplies no new numerical instruction backend
and does not execute unmasked hardware instructions. See [protocol scope](research-tools/NATIVE_RUNTIME_MATH.md#additional-double-sse-instruction-contracts).

## Ordinary classifier and round helpers

From the `Neverlose` directory, use a configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --parallel 3 --target fc_runtime_math_helpers_tests fc_runtime_math_native_tests fc_candidate_settings_native_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(runtime_math_helpers|runtime_math_native|candidate_settings_native)$'
```

These three suites pass 3,827 checks. The two ordinary helper entries reuse the
existing recovered math body; their test-only numerical adapters remain outside
the production archive. See [helper ABI and metadata](research-tools/NATIVE_RUNTIME_MATH.md#ordinary-classifier-and-round-entries).

## Additional x87 instruction protocol

From the `Neverlose` directory, use the configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --target fc_native_fmod_x87_protocol_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.native_fmod_x87_protocol$'
```

This target checks the additive instruction-state protocol without the
original core, game module or excluded exponent table. Its constructed effects
do not establish numerical backend or complete `fmod` acceptance. See the
[instruction scope](research-tools/NATIVE_RUNTIME_MATH.md#additional-x87-instruction-contracts).

## Standalone native fmod

From the `Neverlose` directory in a configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --target fc_native_fmod_x87_tests fc_native_fmod_shared_native_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(native_fmod_x87|native_fmod_shared_native)$'
```

The ordinary library is `fc_native_fmod_shared_native`. Its source requires
shared CPU/FP/conditions, exact checker/reporter effects, individual instruction
semantics and genuine origin metadata. The two test executables compile the
numerical fixture separately. Neither original core/game instructions nor a
complete host remainder callback is a build or test dependency. See the
[source and binding scope](research-tools/NATIVE_RUNTIME_MATH.md#native-fmod-source).

## Required fmod source join targets

From the `Neverlose` directory, use a configured Win32 independent tree:

```powershell
cmake --build build/independent --config Debug --parallel 3 --target fc_angle_normalization_fmod_source_join_tests fc_angle_difference_fmod_source_join_tests fc_generator_fmod_source_join_tests fc_selection_fmod_source_join_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(angle_normalization_fmod_source_join|angle_difference_fmod_source_join|generator_fmod_source_join|selection_fmod_source_join)$'
```

The four suites pass 12,500 checks. Their required overloads call recovered
remainder source and retain each parent's actual cleanup and narrowing.
Standalone parent suites remain available through the existing targets and
APIs. Numerical instruction fixtures are linked only into tests; live bindings
and remaining caller adoption are unfinished. See [the connection scope](research-tools/NATIVE_RUNTIME_MATH.md#required-fmod-source-connections).

The additional collection, history and Update routes have six targets:

```powershell
cmake --build build/independent --config Debug --parallel 3 --target fc_collector_fmod_source_join_tests fc_compact_fmod_source_join_tests fc_lookup_fmod_source_join_tests fc_entry_fmod_source_join_tests fc_history_fmod_source_join_tests fc_update_fmod_source_join_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(collector_fmod_source_join|compact_fmod_source_join|lookup_fmod_source_join|entry_fmod_source_join|history_fmod_source_join|update_fmod_source_join)$'
```

These suites contribute 18,284 authored checks. The connected History bundle
propagates required remainder source through EntryTest/Lookup/Generator, and
Update's connected route forwards that same requirement. Compact enters the
required-growth collector route. Existing overloads remain available. The required Reader/cache/feedback routes are available through the following
additional targets:

```powershell
cmake --build build/independent --config Debug --parallel 3 --target fc_reader_fmod_source_join_tests fc_cache_fmod_source_join_tests fc_feedback_fmod_source_join_tests
ctest --test-dir build/independent -C Debug --output-on-failure -R '^research\.(reader_fmod_source_join|cache_fmod_source_join|feedback_fmod_source_join)$'
```

These three suites pass 8,829 authored checks. Their required overloads forward
the same math component through the actual child calls; cache hits retain lazy
dependencies. The existing typed/legacy boundaries remain separately available.
Live runtime binding and further consumer adoption are still unfinished.

## Native selection, update and helper source

The independent Win32 targets below exercise selection852, update761 and
their required native source joins. Run from the `Neverlose` directory:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_target_feedback_selection_native_tests fc_target_feedback_update_native_tests fc_feedback_policy_source_join_tests fc_feedback_update_source_join_tests fc_candidate_actor_resource_native_tests fc_candidate_feedback_bounds_native_tests fc_candidate_vector_rotation_native_tests fc_native_rsqrtss_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(target_feedback_selection_native|target_feedback_update_native|feedback_policy_source_join|feedback_update_source_join|candidate_actor_resource_native|candidate_feedback_bounds_native|candidate_vector_rotation_native|native_rsqrtss)$'
```

Each source/helper target builds without the original core or excluded table.
The preceding combined focused record is 37 suites / 3,826,824 checks in
[validation](VALIDATION.md), with
the [source boundaries and remaining dependencies](research-tools/NATIVE_FEEDBACK_SELECTION_AND_UPDATE.md).

The connected update helpers and independent history/entry/time bodies also
build from the same configured Win32 tree:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_shared_native_tests fc_candidate_history_time_shared_native_tests fc_candidate_entry_test_shared_native_tests fc_point_scalar_native_tests fc_native_cmpneqss_tests fc_target_feedback_update_source_native_tests fc_feedback_update_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_history_shared_native|candidate_history_time_shared_native|candidate_entry_test_shared_native|point_scalar_native|native_cmpneqss|target_feedback_update_source_native|feedback_update_source_join)$'
```

The preceding combined validation used MSVC 19.44 x86/SSE2 in Debug with
`/W4 /WX /permissive- /EHsc /Zi /fp:strict /arch:SSE2` and passes **49 suites /
3,856,037 checks**. Source libraries do not
link the one-instruction numerical adapters. See the
[required bundles and still-external children](research-tools/NATIVE_FEEDBACK_CONNECTED_HELPERS.md).

The index connection, primary trace, matrix body and their SIMD prerequisites
also have separate targets in that configured Win32 tree:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_index_shared_native_tests fc_entry_history_index_source_join_tests fc_scalar_primary_trace_native_tests fc_candidate_matrix_processor_shared_native_tests fc_native_rsqrtps_tests fc_native_cmple_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_history_index_shared_native|entry_history_index_source_join|scalar_primary_trace_native|candidate_matrix_processor_shared_native|native_rsqrtps|native_cmple)$'
```

The matched client adjustment remains an explicit native dependency. No
original client module is a build or test input.

The preceding nested-source connection checkpoint passes seven focused suites /
13,951 checks. Its new history/entry fixture and required scalar/primary route
build with these targets:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_history_entry_source_join_tests fc_target_feedback_update_source_native_tests fc_feedback_update_source_join_tests fc_feedback_policy_source_join_tests fc_candidate_history_shared_native_tests fc_point_scalar_native_tests fc_target_feedback_update_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(history_entry_source_join|target_feedback_update_source_native|feedback_update_source_join|feedback_policy_source_join|candidate_history_shared_native|point_scalar_native|target_feedback_update_native)$'
```

The newer connected lookup/matrix/trace checkpoint passes 20 focused suites /
48,136 checks. Its new bodies and connected fixtures build independently:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_lookup_shared_native_tests fc_candidate_history_generator_shared_native_tests fc_scalar_without_target_trace_native_tests fc_point_scalar_trace_source_join_tests fc_entry_matrix_source_join_tests fc_entry_connected_source_join_tests fc_history_connected_source_join_tests fc_update_connected_history_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_history_lookup_shared_native|candidate_history_generator_shared_native|scalar_without_target_trace_native|point_scalar_trace_source_join|entry_matrix_source_join|entry_connected_source_join|history_connected_source_join|update_connected_history_source_join)$'
```

The checkpoint also reruns the seven preceding nested-source suites and
entry/index/primary/matrix regressions. See the exact scope in
[validation](VALIDATION.md).

The preceding outer Feedback/generator checkpoint passes 17 affected suites /
39,699 checks. Its added joins and target-gate body build from the same tree:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_lookup_generator_source_join_tests fc_point_scalar_target_gate_shared_native_tests fc_feedback_connected_policy_source_join_tests fc_feedback_connected_update_source_join_tests fc_entry_connected_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(lookup_generator_source_join|point_scalar_target_gate_shared_native|feedback_connected_policy_source_join|feedback_connected_update_source_join|entry_connected_source_join)$'
```

The full checkpoint also reruns ordinary Feedback/cache/reader, both earlier
outer joins, lookup/generator and the affected EntryTest/History/Update joins.
The new connected bundle requires generator-owned lookup through EntryTest.
The subsequent Scalar bundle adopts Gate112, Factor338 and Loss505 directly.
Its checkpoint passes 13 affected suites / 21,622 checks in strict x86 Debug.

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_point_scalar_factor_shared_native_tests fc_point_scalar_loss_shared_native_tests fc_point_scalar_connected_source_join_tests fc_update_connected_history_source_join_tests fc_feedback_connected_update_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_scalar_factor_shared_native|point_scalar_loss_shared_native|point_scalar_connected_source_join|update_connected_history_source_join|feedback_connected_update_source_join)$'
```

The full Scalar join now passes 1,283 authored checks. Its independent bodies and
the affected ordinary/outer APIs have separate regression suites; see
[validation](VALIDATION.md) for the complete checkpoint scope.

The required bundles now include Generator-to-Growth106 and Loss-to-Exit532.
The new standalone bodies and affected parent anchors build independently:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_growth_shared_native_tests fc_point_scalar_exit_shared_native_tests fc_lookup_generator_source_join_tests fc_point_scalar_connected_source_join_tests fc_loss_exit_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_history_growth_shared_native|point_scalar_exit_shared_native|lookup_generator_source_join|point_scalar_connected_source_join|loss_exit_source_join)$'
```

The [growth and exit record](research-tools/NATIVE_HISTORY_GROWTH_AND_SCALAR_EXIT.md)
describes actual CALL/RET ownership and the remaining native algorithms. The
recorded strict Debug checkpoint and the historical counts above have separate
scope; these Release commands are reproduction instructions.

## Native collector, larger reader and shared helpers

The required Loss bundle now includes the complete Relation941 source body:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_relation_shared_native_tests fc_loss_relation_source_join_tests fc_point_scalar_connected_source_join_tests fc_loss_exit_source_join_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_relation_shared_native|loss_relation_source_join|point_scalar_connected_source_join|loss_exit_source_join)$'
```

Relation's recorded strict Debug standalone run passes 5,383 checks. See the
[relation record](research-tools/NATIVE_CANDIDATE_RELATION.md) for the source
CALL/RET contract and separate parent validation scopes.

The standalone movement trace helper also builds without the original core:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_movement_trace_shared_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_movement_trace_shared_native$'
```

Its recorded strict Debug run passes 4,833 checks; the Release commands above
are reproduction instructions. See [movement trace scope](research-tools/NATIVE_MOVEMENT_TRACE.md).

From the `Neverlose` directory after configuring the independent Win32 build:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_target_feedback_collection_native_tests fc_target_feedback_reader_native_tests fc_candidate_float_classification_native_tests fc_candidate_entity_handle_native_tests fc_candidate_native_cookie_shared_tests fc_candidate_pointer_insert_native_tests fc_candidate_feedback_vector_native_tests fc_candidate_feedback_predicate_native_tests fc_candidate_history_suppression_native_tests fc_native_packed_add_sub_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(target_feedback_collection_native|target_feedback_reader_native|candidate_float_classification_native|candidate_entity_handle_native|candidate_native_cookie_shared|candidate_pointer_insert_native|candidate_feedback_vector_native|candidate_feedback_predicate_native|candidate_history_suppression_native|native_packed_add_sub)$'
```

These targets build without the original core and excluded exponent table.
The preceding combined focused record was 21 native suites / 3,732,211 checks.
See [validation](VALIDATION.md#native-collector-larger-reader-and-shared-helpers-2026-11-28)
and [native reader scope](research-tools/NATIVE_FEEDBACK_READERS.md).

## Native Feedback and cache targets

These four independent targets require no original core or excluded exponent
table. Run from the `Neverlose` directory after configuring the Win32 build:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_feedback_native_tests fc_candidate_feedback_cache_native_tests fc_target_feedback_compact_native_tests fc_candidate_feedback_gate_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_feedback_native|candidate_feedback_cache_native|target_feedback_compact_native|candidate_feedback_gate_native)$'
```

The suites pass 19,946 checks over 387 selected source instructions. Collection
and the larger reader remain named native boundaries in this checkpoint.
See [native Feedback scope](research-tools/NATIVE_FEEDBACK_ENTRY.md) and
[validation](VALIDATION.md#native-feedback-caches-compact-reader-and-gate-2026-11-28).

## Native prescreen and secondary-factor targets

From the `Neverlose` directory, configure an independent Win32 build and build
the two new entries:

```powershell
cmake -S . -B build/independent -G "Visual Studio 17 2022" -A Win32 -DBUILD_TESTING=ON
cmake --build build/independent --config Release --parallel 3 --target fc_point_prescreen_native_tests fc_point_secondary_factor_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.point_(prescreen|secondary_factor)_native$'
```

Both production libraries link the real adjustment/property source. The
numeric fixtures and supplementary traces are test-only. The two suites passed
**2,321 checks**, reaching all 185/99 selected source instructions. The focused
six-suite regression record uses MSVC 19.44.35229 and Windows SDK 10.0.26100.0;
see [validation](VALIDATION.md#native-prescreen-and-secondary-factor-2026-11-28).
No original core is a build or test input. Full DLL and gameplay integration
remain unfinished. See the [entry scope](research-tools/NATIVE_PRESCREEN_AND_SECONDARY.md).

## Native adjustment and FP targets

These four suites build independently of the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_point_scalar_adjustment_native_tests fc_native_mulps_tests fc_native_ucomiss_memory_tests fc_native_fp_input_lifetime_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_scalar_adjustment_native|native_mulps|native_ucomiss_memory|native_fp_input_lifetime)$'
```

`fc_point_scalar_adjustment_native` owns the complete selected cold and warm
entry and calls the existing armor, resource and property source directly.
The shared FP library owns packed MULPS28, memory-form UCOMISS21 and the input
ownership correction. Numeric adapters and trace copies stay test-only.

The combined checkpoint covers **80 selected tests / 8,075,041 checks**.
The component builds leave the full `fc_core` DLL blocked by its missing
table. Portable 1.1.5 continues to use the original precompiled core.
See [adjustment scope](research-tools/RAY_TRACE_TRANSFORMS.md#native-adjustment-entry),
[FP contracts](research-tools/NATIVE_RUNTIME_MATH.md#packed-mulps) and
[validation](VALIDATION.md#native-adjustment-and-shared-fp-state).

## Native armor target

The selected cold and warm armor entry builds independently of the excluded
exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_point_scalar_armor_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.point_scalar_armor_native$'
```

Production library `fc_point_scalar_armor_native` calls the real source-owned
resource getter and property lookup. The trace copy and fixture bindings stay
outside production archives. Its MOVAPS/XORPS work uses exact register and
memory bytes; no numerical FP adapter is needed by this entry.

See [source scope](research-tools/RAY_TRACE_TRANSFORMS.md#native-armor-entry)
and [validation](VALIDATION.md#native-armor-and-fld32-2026-11-04).

## Ordinary FLD32 target

The single-instruction FLD m32 suite builds independently of the excluded
exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_native_fld32_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.native_fld32$'
```

The opcode validator belongs to `fc_candidate_native_fp_state`. The hardware
adapter is test-only and stays outside production archives. It supports
masked empty and occupied targets with documented PC settings, restores host
context, and reads only the required x87 words. The three MOVSS/FLD corridors
remain component fixtures. The complete native adjustment entry now composes
the reached FLD32 return; native prescreen and secondary-factor entries remain
unfinished.

See [instruction scope](research-tools/NATIVE_RUNTIME_MATH.md#ordinary-fld32)
and [validation](VALIDATION.md#native-armor-and-fld32-2026-11-04).

## Native property-lookup target

The complete selected outer lookup and recursive child build independently
of the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_property_lookup_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_property_lookup_native$'
```

Production library `fc_candidate_property_lookup_native` contains both native
entries. The behavior fixture and renamed trace copy are test-only and remain
outside production archives. The source adds no FP instruction or numeric
adapter; its recursive calls enter the owned child body directly.

The corrected property suite contributes **213,174 checks**. Adding it to the
published **73 suites / 2,087,672 checks** gives **74 suites / 2,300,846
checks**. Five new native source/test files extend the source boundary from
720 to **725 files**, and the repository tree from 1,025 to **1,030**.

Collection population and live engine bindings remain separate work. See
[property source](research-tools/TARGET_FEEDBACK.md#native-property-lookup)
and [validation](VALIDATION.md#native-property-lookup-2026-11-04).

## Native resource-getter target

The complete resource getter builds independently of the excluded exponent
table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_resource_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_resource_native$'
```

The target resolves to `fc_r53_tests`. Production library
`fc_candidate_resource_native` contains the complete cold and warm source;
the fixture and renamed trace copy remain outside production archives. The
resource body adds no numeric FP instruction or hardware adapter.

The matching strict MSVC x86 checkpoint passes **73 suites / 2,087,672
checks**. The resource suite contributes **3,071**; all 72 preceding counts,
the nine baseline coverage/event outputs and query coverage remain unchanged.
Five added source and test files extend the native boundary from 715 to **720
files**, and the repository source tree from 1,020 to **1,025**.

Both actual CRT algorithms and live TLS/runtime-operand acquisition remain
external bindings. See [resource source](research-tools/TARGET_FEEDBACK.md#native-resource-getter)
and [validation status](VALIDATION.md#native-resource-getter-2026-11-04).

## 108-byte x87 image targets

The complete protected-mode 32-bit FNSAVE/FRSTOR image component builds through
the existing FP-state library without the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_native_large_image_state_tests fc_native_large_image_backend_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.native_large_image_(state|backend)$'
```

The state suite contributes **12,452 checks** and the image-backend suite
**1,680,510**. Added to the preceding **70 suites / 391,639 checks**, the total
is **72 suites / 2,084,601 authored checks**. Ten added component, test and
corpus files bring the native source boundary from 705 to **715 files**.

The serializer/restorer is production source in `fc_candidate_native_fp_state`;
the two fixture sources remain test-only. The backend test reads five authored
hex corpora from `tests/fixtures/native_large_image`; CTest supplies that path.
Corpus replay does not execute the original core or run a new hardware probe.

The backend requires explicit `ObservedAmdProtected32SourceJoin` selection and
genuine virtual origin/reserved-bit data. It does not supply runtime discovery,
general preexisting-pending FRSTOR, unmasked numeric or OS fault/unwind
behavior. Ordinary opcode values 0 through 26 and the 217-row math body remain
unchanged. See [image contract](research-tools/NATIVE_RUNTIME_MATH.md#108-byte-x87-images)
and [validation scope](VALIDATION.md#108-byte-x87-images-2026-11-04).

## Five scalar SSE operations

The scalar instruction suite builds independently of the excluded exponent
table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_native_scalar_five_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.native_scalar_five$'
```

ADDSS, SUBSS, SQRTSS, DIVSS and CMPSS predicate 01 append ordinary opcode
values 22 through 26. The suite contributes **2,368 checks**; together with the
preceding 69-suite / 389,271-check checkpoint, the total is **70 suites /
391,639 authored checks**. Its three new test files bring the source boundary
from 702 to **705 files**.

`scalar_five_fixture_fp.cpp` executes one reached instruction with masked,
host-supported MXCSR and restores host control state. It is compiled only into
the test executable alongside the existing runtime-math fixture backend.
Production numeric bindings remain external. The selected scalar corridors
cover eleven new instruction sites; they do not implement the complete native
prescreen or adjustment entries. See [instruction scope](research-tools/NATIVE_RUNTIME_MATH.md#five-scalar-sse-operations)
and [validation](VALIDATION.md#five-scalar-sse-operations-2026-11-04).

## Native feedback-query target

The selected native query wrapper builds independently of the excluded exponent
table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_feedback_query_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_feedback_query_native$'
```

The preceding native-query strict MSVC x86 checkpoint passed **69 suites /
389,271 authored checks**. The query contributes **4,445**; all preceding 68 counts and nine
selected coverage/event files remain unchanged. Its 13 fixture families run
177 public-entry cases and 177 supplementary trace entries; the latter provide
74-row coverage. `fc_candidate_feedback_query_native` contains only the public
query source. The build target above resolves to `fc_q74_tests`; its renamed
trace copy and fixture sources are excluded from production archives.

The query retains two actual captured-target void virtual algorithms and the
existing same-issued-call cookie entry. Actual output bytes live in checked
shared storage. The virtual algorithms, runtime acquisition, complete native
Feedback/prescreen and fault/unwind delivery remain explicit dependencies. See
[source scope](research-tools/TARGET_FEEDBACK.md#native-feedback-query) and
[validation](VALIDATION.md#native-feedback-query-2026-11-04).

## Native UCOMISS target

The register-compare suite builds independently of the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_native_ucomiss_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.native_ucomiss$'
```

The preceding strict MSVC x86 UCOMISS checkpoint passed **68 suites / 384,826
authored checks**. UCOMISS contributes **1,198**; all preceding 67 counts remain unchanged.
The new test target compiles `ucomiss_fixture_fp.cpp` and the existing runtime-math
fixture backend into the executable; both remain outside production archives.
Coverage includes the register-form condition/status contract and the two
selected Feedback compare/JB/conversion/CMP suffixes. Complete native Feedback,
general unmasked numeric behavior and native OS exception delivery remain open.
See [instruction scope](research-tools/NATIVE_RUNTIME_MATH.md#register-ucomiss)
and [recorded validation](VALIDATION.md#register-ucomiss-and-compare-suffix-fixtures-2026-11-04).

## Native Worker condition and member-getter target

These two complete small entries build through their separate library without
the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_worker_leaves_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_worker_leaves_native$'
```

The preceding strict MSVC x86 Worker checkpoint passed **67 suites / 383,628
authored checks**. Its helper suite contributes **1,708**; all preceding 66 counts remain
unchanged. The shared-ABI suite's 127 checks are already part of that baseline.
`fc_candidate_worker_leaves_native` owns the 26-row condition at `414F2240` and
two-row member getter at `41B70930`, with actual shared GP/stack return data.
Existing ordinary Worker interfaces remain unchanged. Complete native Worker
adoption, runtime bindings and the full core/DLL build remain unfinished. See
[source and return scope](research-tools/CANDIDATE_NATIVE_LEAVES.md#worker-condition-and-member-getter).

## Native Settings and shared math targets

These four suites build independently of the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_settings_native_tests fc_runtime_math_native_tests fc_candidate_native_fp_state_tests fc_native_scalar_sse_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_settings_native|runtime_math_native|candidate_native_fp_state|native_scalar_sse)$'
```

The preceding Settings checkpoint passed **66 suites / 381,920 authored
checks**, keeping all 62 preceding counts unchanged:

| Suite | Checks |
| --- | ---: |
| Native Settings | 1,217 |
| Runtime math source | 278 |
| Shared FP state | 374 |
| Scalar SSE extension | 605 |

The Settings library owns its full 221-row selected body and invokes the real
217-row math source. `runtime_math_fixture_fp.cpp` is a test-only instruction
backend, compiled into test executables and excluded from production archives.
A runtime must still supply matching FP, reporter and native input bindings.
This checkpoint does not build or replace the complete playable core. See
[Settings](research-tools/CANDIDATE_PREPARATION.md#complete-native-settings) and
[runtime math and FP scope](research-tools/NATIVE_RUNTIME_MATH.md).

## Native first-preparation and selector targets

Both entries build through `fc_candidate_primitive_preparation_native` without
the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_primitive_preparation_native_tests fc_candidate_preparation_selector_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_(primitive_preparation|preparation_selector)_native$'
```

The preceding first/selector checkpoint passed 62 suites and 379,446 authored
checks. The native first entry contributes 6,452 and the selector 4,061; all
60 preceding suite counts remain unchanged. Their 307/71 selected rows use the
real Scale, History/EntryTest/State and primitive-bank entries with shared
actual stack and register state. Existing ordinary preparation/settings suites
remain separate. Complete native Worker adoption, remaining runtime math
bindings and the full core/DLL build remain unfinished. See
[native first preparation and selector](research-tools/CANDIDATE_PREPARATION.md#complete-native-first-preparation-and-selector).

## Native type-object entry target

The type getter builds independently of the excluded exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_type_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_type_native$'
```

The preceding type-entry checkpoint passed 60 suites and 368,933 authored
checks. The new suite contributes 544; all 59 earlier counts remain unchanged.
`fc_candidate_type_native` owns the getter's 31 selected rows, actual stack
saves, FS0/TLS operations and plain return. The existing eligibility APIs and
1,502-check suite are unchanged. Cold initialization, the remaining native
Worker and the full reconstructed core remain unfinished. See
[type getter source and scope](research-tools/CANDIDATE_ELIGIBILITY.md#native-type-object-entry).

## Complete native History entry target

The selected History entry and its real children build without the excluded
exponent table:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_history_native$'
```

The preceding History checkpoint passed 59 suites and 368,389 authored checks.
History contributes 3,970, with all 58 prior suite counts unchanged. Its separate
`fc_candidate_history_native` library owns 592 selected nodes and all 19 CALL
sites at `413F3AC0`, using the real accepted EntryTest, Time/query/resource,
constructor, State/client and context/Gen entries. The historical ordinary
History suite remains separate at 12,365 checks. The separate native first
and selector targets now call this graph. Complete native Worker adoption,
remaining Settings/runtime math bindings, live inputs and the full core/DLL build remain unfinished. See
[History source and scope](research-tools/CANDIDATE_HISTORY.md).

## Complete native EntryTest target

The complete selected controller builds in the existing EntryTest library:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_entry_test_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_entry_test_native$'
```

The preceding strict MSVC x86 checkpoint contains 58 suites and 364,419 authored
checks. EntryTest contributes 10,799; all preceding 57 suite counts remain
unchanged. The source calls the real Time graph and all five State processor
sites with the same checked storage and native ABI state. The existing ordinary
EntryTest suite remains separate at 4,546 checks. These targets do not require
the excluded exponent table. The native History target now calls this entry
directly; Worker adoption and the full core/DLL build remain unfinished. See
[native EntryTest](research-tools/CANDIDATE_ENTRY_TEST.md).

## Constructor argument-range regression

The preceding strict MSVC x86 checkpoint contains 57 suites and 353,620
authored checks. The new constructor regression contributes 136; all preceding
56 suite counts remain unchanged, including the constructor's original 331.

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_constructor_stack_provenance_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_constructor_stack_provenance$'
```

It checks the actual public entry with incomplete argument envelopes, 32-bit
address wrap, low-byte option selection and a complete four-formatter/engine
control. These are authored storage and ABI fixtures, not game execution.

## Native Time target

The complete selected Time graph builds through its own independent library:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_history_time_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_history_time_native$'
```

The Time checkpoint contains 56 strict MSVC x86 suites and 353,484 authored
checks. The new Time suite contributes 1,294; all preceding 55 counts remain
unchanged. Its getter, settings controller, resource predicate and tick helper
call the recovered query/resource entries and cookie comparator directly.
The numeric fixtures use the original live factor `3A83126F`, with masked SSE2
exceptions and gradual underflow. Runtime acquisition, cold initializers,
full FP state/traps and unwind remain unfinished. See
[native Time](research-tools/CANDIDATE_HISTORY_TIME_NATIVE.md).

## Native State constructor target

The complete 780-row State constructor builds in the existing State library:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_entry_state_constructor_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_entry_state_constructor_native$'
```

Its dedicated suite contributes 331 checks. The selected strict MSVC x86
constructor checkpoint contains 55 suites and 352,190 authored checks; its
preceding 54 suite counts remain unchanged. The constructor owns actual argument reads,
aligned stack, virtual FS0, four formatter calls, the engine AL result and
RET12. See [State construction](research-tools/CANDIDATE_ENTRY_STATE.md).

## Native final preparation and stack-probe targets

Build and run both dedicated suites through their independent libraries:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_stack_probe_native_tests fc_candidate_worker_final_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_stack_probe_native|candidate_worker_final_native)$'
```

The preceding checkpoint contains 54 suites and 351,859 authored checks.
These targets compile the complete probe and final-preparation source with
their recovered dependencies, including the generator's entry-aware angle
calls. The native generator suite now has 299 checks; its body suite and the
legacy angle ABI suite remain separate. Worker adoption and the full core/DLL exclusion
remain open. See [native final preparation](research-tools/CANDIDATE_FINAL_PREPARATION.md).

## Complete native State target

The matrix processor and client correction graph use the existing State library
and the shared native helper dependency. Build the dedicated suite with:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_entry_state_native_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_entry_state_native$'
```

The preceding native State checkpoint contains 52 suites and 349,482 authored checks.
The full core/DLL exclusion above remains unchanged.

## Native preparation dependency targets

The complete bank/growth/column, native helper and scale entry suites build
through the existing independent component graph:

```powershell
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_primitive_bank_native_tests fc_candidate_native_leaf_tests fc_point_scale_native_tests fc_candidate_native_abi_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_primitive_bank_native|candidate_native_leaf|point_scale_native|candidate_native_abi)$'
```

The preceding native preparation dependency checkpoint contains 51 suites and
348,510 authored checks. This component closure does not require the excluded exponent table;
`fc_core` and the full DLL remain blocked as described above.

## Build the existing independent targets

These targets do not use the withheld table. They are the project's existing libraries and fixtures:

```powershell
cmake -S . -B build/independent -G "Visual Studio 18 2026" -A Win32 -DBUILD_TESTING=ON
cmake --build build/independent --config Release --parallel 3 --target fc_bit_writer_tests fc_hook_transactions_tests fc_hook_publication_tests fc_voice_message_tests fc_voice_call_tests fc_shot_feedback_tests fc_antiaim_veto_tests fc_antiaim_prepare_tests fc_antiaim_nested_prepare_tests fc_candidate_geometry_tests fc_candidate_result_tests fc_shot_result_geometry_tests fc_shot_pair_selection_tests
cmake --build build/independent --config Release --parallel 3 --target recovered_api_overloads_tests recovered_bruteforce_state_tests recovered_desync_math_tests recovered_hidden_overrides_tests recovered_inverter_decision_tests recovered_inverter_request_tests recovered_localization_key_tests recovered_rotation_math_tests recovered_turn16_quantization_tests recovered_button_pulse_tests recovered_choice_state_tests recovered_property_lookup_tests recovered_sequence_cache_builder_tests recovered_sequence_selector_tests recovered_text_setting_tests recovered_vector_values_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_scalar_tests fc_point_scalar_loss_tests fc_point_scalar_target_gate_tests fc_point_scalar_exit_tests fc_point_scalar_pipeline_tests
cmake --build build/independent --config Release --parallel 3 --target fc_scalar_trace_tests fc_point_ray_test_tests fc_point_scalar_transform_tests fc_scalar_trace_x86_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_pose_count_tests fc_point_sample_bank_tests fc_point_policy_adjust_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_calculator_tests fc_point_calculation_gates_tests fc_point_scale_tests
cmake --build build/independent --config Release --parallel 3 --target fc_target_feedback_compact_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_construction_tests fc_client_capsule_geometry_tests fc_target_feedback_collection_tests fc_target_feedback_reader_tests fc_target_feedback_pipeline_tests fc_candidate_feedback_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_worker_tests
cmake --build build/independent --config Release --parallel 3 --target fc_target_selection_tests
cmake --build build/independent --config Release --parallel 3 --target fc_point_worker_probe_tests fc_candidate_population_tests
cmake --build build/independent --config Release --parallel 3 --target fc_target_selection_helpers_tests fc_candidate_dispatch_tests
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_storage_tests
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_eligibility_tests
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_constructor_tests
cmake --build build/independent --config Release --parallel 3 --target fc_candidate_entry_collection_tests fc_candidate_history_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^(research\.(bit_writer|hook_transactions|hook_publication|voice_message|voice_call|shot_feedback|antiaim_veto|antiaim_prepare|antiaim_nested_prepare|candidate_geometry|candidate_result|shot_result_geometry|shot_pair_selection)|recovered_.*)$'
python tools/check_source_boundary.py --build build/independent
```

Run the scalar/component integration suites separately with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.point_scalar'`.
They build without Core; the five targets and their explicit backend contracts
are described in [the scalar reconstruction notes](research-tools/POINT_SCALAR_RECONSTRUCTION.md).
The new ray/trace/transform suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(scalar_trace|scalar_trace_x86|point_ray_test|point_scalar_transform)$'`.
The native adapter target requires MSVC Win32. See
[the trace and transform scope](research-tools/RAY_TRACE_TRANSFORMS.md).
The pose-count, sample-bank and policy-adjustment suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_pose_count|point_sample_bank|point_policy_adjust)$'`.
See [their native dependency contracts](research-tools/POINT_SAMPLES_AND_POSES.md).
The ordinary point-calculator, angular/secondary gates and scale suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_calculator|point_calculation_gates|point_scale)$'`.
The calculator fixture links the real recovered helper controllers. See
[its supported scope and incoming-scratch contract](research-tools/POINT_CALCULATION.md).
The compact target-feedback reader runs with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.target_feedback_compact$'`.
See [its raw-token, collector and cleanup contracts](research-tools/TARGET_FEEDBACK.md).
The construction and feedback suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_construction|client_capsule_geometry|target_feedback_.*|candidate_feedback)$'`.
See [point construction and shared storage](research-tools/POINT_CONSTRUCTION.md)
and [the connected feedback policies](research-tools/TARGET_FEEDBACK.md).
The enclosing worker runs with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(point_worker|candidate_result)$'`.
See [its live scratch and native input contracts](research-tools/POINT_WORKER.md).
The target selector runs with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.target_selection$'`.
See [its literal ranking and native helper contracts](research-tools/TARGET_SELECTION.md).
The population and probe suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_population|point_worker_probe|point_worker)$'`.
See [population and its connected flag helpers](research-tools/CANDIDATE_POPULATION.md)
and [the worker's default probe](research-tools/POINT_WORKER_PROBE.md).
The population suite also exercises the shared live-window overload with raw
argument, pointee, output and scratch aliases.
It includes explicit wrapper-baseline window/population paths with required
runtime operands; the raw-image reference entry points retain their own scope.
The selector-helper and dispatcher suites run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(target_selection_helpers|target_selection|candidate_dispatch)$'`.
See [the selector's real default helpers](research-tools/TARGET_SELECTION.md)
and [task dispatch and worker claims](research-tools/CANDIDATE_DISPATCH.md).
The seven storage bodies run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_storage$'`.
See [ownership, overlaps and reserve publication](research-tools/CANDIDATE_STORAGE.md).
Eligibility and history update run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_eligibility$'`.
See [the four connected bodies and native input contracts](research-tools/CANDIDATE_ELIGIBILITY.md).

Candidate construction, record initialization and insertion run with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_constructor$'`.
The fixture links the real storage and population bodies. See
[constructor arguments, working frames and remaining dependencies](research-tools/CANDIDATE_CONSTRUCTOR.md).
Its default collector uses the actual recovered collection/history graph. Run
that graph with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.(candidate_entry_collection|candidate_history|candidate_constructor)$'`.
See [collection and filtering](research-tools/CANDIDATE_ENTRY_COLLECTION.md)
and [history selection/preparation](research-tools/CANDIDATE_HISTORY.md).
The operative [entry test](research-tools/CANDIDATE_ENTRY_TEST.md) builds with
`cmake --build build/independent --config Release --target fc_candidate_entry_test_tests`
and runs with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_entry_test$'`.
The recovered [state and client correction math](research-tools/CANDIDATE_ENTRY_STATE.md)
builds with `cmake --build build/independent --config Release --target fc_candidate_entry_state_tests`.
Run both connected suites with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_entry_(test|state)$'`.
The enclosing [candidate builder](research-tools/CANDIDATE_BUILDER.md) builds with
`cmake --build build/independent --config Release --target fc_candidate_builder_tests`
and runs with
`ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.candidate_builder$'`.

Model fixtures can be inspected and built locally, but their public redistribution grant is unresolved. Passing these selected tests does not constitute a successful full DLL build or historical compatibility test.

## Optional source-built candidates

On MSVC Win32, `fc_voice_transport_x86` is a separately buildable native ABI
adapter that does not depend on Core or the excluded table:

```powershell
cmake --build build/independent --config Release --target fc_voice_transport_x86_tests
ctest --test-dir build/independent -C Release --output-on-failure -R '^research\.voice_transport_x86$'
```

The fixture executes authored ABI thunks only. Applications must explicitly
supply valid matching engine/message/logger bindings and a per-call session;
the target does not discover or attach to a game. See
[the selected transport evidence](research-tools/NATIVE_VOICE_TRANSPORT.md).

`-DFC_ENABLE_LUAJIT_CANDIDATE=ON` enables the pinned source-built LuaJIT runtime.
The complete host/DLL still depends on Core and remains blocked by the withheld
table. The separate `fc_lua_components` target and its voice-call integration
fixture do not depend on Core. This runtime is a candidate, not an identified
exact historical runtime.

From an initialized MSVC x86 developer environment (`cl`, `link`, `lib`, `mt`,
`INCLUDE` and `LIB` configured), Ninja can build that fixture independently:

```powershell
cmake -S . -B build/lua-components -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DFC_ENABLE_LUAJIT_CANDIDATE=ON
cmake --build build/lua-components --target fc_lua_voice_call_tests fc_lua_native_voice_x86_tests --parallel 3
ctest --test-dir build/lua-components --output-on-failure -R '^experimental\.lua_(voice_call|native_voice_x86)$'
```

The Visual Studio generator route continues to initialize its x86 environment
through `vcvarsall.bat`. Both routes verify pinned upstream hashes and compile a
fresh build-directory copy; they do not accept an original/prebuilt Lua DLL as
the runtime input. See [voice call scope](research-tools/VOICE_CALL_RECONSTRUCTION.md)
for the explicit transport-backend requirement and candidate lifetime policy.

Applications with explicitly resolved matching native bindings can instantiate
`fc::LuaNativeVoiceBackend`, link `fc_lua_native_voice_x86`, and supply that
factory to the installer or `LuaJitCandidateHost::bind_voice_calls()` before
initialization. Keep the factory and pointed-to engine/message/logger objects
alive through Lua state closure. Each call gets its own transport session.
This adds no interface discovery, game attachment, or default DLL bootstrap.

`-DFC_ENABLE_DETOURS_CANDIDATE=ON` enables the pinned Detours source and authored local-function tests. These three tests can be built independently of Core:

```powershell
cmake -S . -B build/detours -G "Visual Studio 18 2026" -A Win32 -DBUILD_TESTING=ON -DFC_ENABLE_DETOURS_CANDIDATE=ON
cmake --build build/detours --config Release --parallel 3 --target fc_detours_candidate_tests fc_detours_hook_backend_tests fc_detours_hook_publication_tests
ctest --test-dir build/detours -C Release --output-on-failure -R '^research\.detours_'
```

All Detours execution in these tests uses authored targets. It is separate from original-module runtime experiments. Source pins are verified at configure/build time; generated binaries stay in the build directory.

## Validation records and CI

See [VALIDATION.md](VALIDATION.md) for the clean prepared-copy results. Raw build logs and personal paths are kept outside the candidate. No hosted CI result or badge is claimed. A full-build GitHub workflow is deferred until the source closure and licensing blockers are resolved; publishing a workflow that predictably fails on the missing table would not establish reliable CI.
