# Paused error-context cleanup research

I saved the current extension here when I paused reconstruction. This is an alternate source snapshot for study; the active library and its tests remain at the previously validated implementation.

I reconstructed the complete selected normal bodies at `4204CA19` and `4204CBB3`: 135 instruction rows and 17 direct child calls. The connected draft selects 24 entries and 746 instruction rows. The remaining 17 actual opaque call sites include atomic, tail and runtime dependencies; those algorithms are not replaced with guessed behavior.

## Recorded validation

- Source/interface review passed, preserving the existing 54 entry interfaces and adding two entries.
- The strict MSVC Win32 C++20 compile and whole-archive link passed across 27 translation units. The link-only image did not execute a reconstructed entry.
- Twenty Python reference profiles passed 286 literal checks: ten normal returns and ten source guards. They reach 68 of the 135 newly selected rows.
- Thirty-three additional profiles and their expected checks are frozen but **not evaluated**. Full paired C++ behavior testing, integration and repository compatibility validation of this extension remain pending.

The input correction is retained in the saved cases: unavailable EDI is harmless to the block helper's self-MOV, but its range child genuinely saves EDI. That route must guard at `4204D781`. A separate count-one case isolates the unused-EDI path.

These are scoped software results. Full native core reconstruction, native bindings and game integration remain unfinished; no reliable whole-binary percentage or ETA is established.

## Contents

`include/` and `src/` contain the complete draft source group, with the reviewed bytes preserved. It is not registered in the active CMake targets. Use a separate build when studying this alternate group, with its include/src directories ahead of the active group; the common entry definitions must not be linked twice.

`reference-foundation.json` contains the exact saved configurations, initial states and first reference results. `unevaluated-inputs.json` and `unevaluated-checks.json` contain planned inputs and expected checks, not test outcomes. `original-scope.json` records selected original instruction facts and the original core fingerprint; the original binary is excluded.

`reference-model-source/` contains archival copies of the five model modules. They require the original binary and additional local evidence inputs that are excluded from this snapshot. They are source for inspection, not a standalone reproduction command.

`coverage-audit.py` is standalone and reads saved JSON only. From this directory:

```powershell
python coverage-audit.py
python coverage-audit.py --baseline ../../../tests/runtime_math_context_composed/inputs.json
```

The optional baseline must match the historical `5dcd363` input hash. The audit excludes its superseded `C611_0274` case and combines the other 293 saved cases with these 20 results. It does not construct or run the reference model, execute C++, or run the original binary.

`MANIFEST.json` records the snapshot file hashes. Local paths, build outputs, original binary inputs and unrelated held changes are excluded.
