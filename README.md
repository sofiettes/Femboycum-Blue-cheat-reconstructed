# FemboyCum

Launcher, local server, historical CS:GO runtime wrapper, and ongoing native
source reconstruction for Femboycum.

| Component | Source | Status |
| --- | --- | --- |
| Desktop launcher | [launcher](launcher) | Svelte / Tauri; FEM branding and one GitHub link |
| Local server and parser | [runtime/server/rust-server](runtime/server/rust-server) | Rust; local HTTP and WebSocket service |
| Wrapper and injector | [runtime](runtime) | C++ source; requires the separately supplied original core |
| Native reconstruction | [FemboyCum](FemboyCum) | Experimental independent component models and tests |

## Build

The launcher requires Bun, Rust, the Windows SDK, and MSVC C++ build tools:

```powershell
cd launcher
bun install --frozen-lockfile --ignore-scripts
bun run check
bun run tauri build --no-bundle --target x86_64-pc-windows-msvc
```

See [launcher instructions](launcher/README.md) and
[server / wrapper instructions](runtime/BUILDING.md) for prerequisites and
private runtime inputs. The launcher expects its server, DLL, and injector
beside it. Preserve existing `nl_cloud` profiles when replacing runtime files.

## Native reconstruction

The original native core is still a precompiled binary, not recovered source.
It is excluded from this repository, as are private binary seed inputs,
compiled runtime outputs, user profiles, logs, and certificates.

The separate experimental reconstruction currently cannot build its full DLL
because `uniform_random_exp_tables.inc` is withheld. Its independent component
tests do not establish complete game integration. See
[reconstruction build status](FemboyCum/BUILDING.md) and
[recorded validation](FemboyCum/VALIDATION.md).

## License and provenance

Project source is provided under [GPL-3.0](LICENSE). Distinct third-party
components retain their own licenses and notices; see
[third-party notices](THIRD_PARTY_NOTICES.md). Existing upstream source names
and authorship notices are preserved. The imported runtime snapshot is recorded
in [its manifest](runtime/IMPORT_MANIFEST.json).

Publishing launcher, wrapper, and server source does not make the original
closed-source native core open source or establish rights to redistribute it.
