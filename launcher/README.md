# Neverlose Launcher

The Windows launcher for the bundled local Neverlose build. The corner badge is NL; GitHub is the only external destination exposed by the launcher. The UI uses system fonts and an authored NL mark; [ASSET_NOTICES.md](ASSET_NOTICES.md) records artwork generation.

The internal **Support me** dialog displays my public Litecoin, Bitcoin, and Ethereum addresses copied from the corresponding labeled buttons on my profile. Addresses are bundled as fixed text with full-address selection, copy buttons, and copied/error feedback. The launcher does not fetch addresses at runtime or initiate transactions. See [CHANGELOG.md](CHANGELOG.md).

## Build

Use Bun 1.4.3, Rust 1.88 or newer, the Microsoft C++ build tools, and a Windows SDK. From this directory:

```powershell
bun install --frozen-lockfile --ignore-scripts
bun run check
bun run build
bun run tauri build --features custom-protocol --no-bundle --target x86_64-pc-windows-msvc
```

The first three commands validate and build the web frontend. Tauri compiles the Windows executable and requires the native toolchain. For a module-link verification after the frontend build, run `node tools/check-bundle.mjs <report.json>`.

Release builds require the `custom-protocol` feature to embed the frontend.
After building the frontend, run `cargo test --locked --features custom-protocol embedded_frontend`
from `src-tauri` to verify the embedded entry page, application scripts and NL artwork.
Direct Cargo release builds must also pass `--features custom-protocol`; the build
script rejects a release without it. Development builds keep the Vite dev server.

Rename the compiled launcher to `NeverloseLauncher.exe` and place it next to `neverlose-server.exe`, `neverlose.dll`, and `injector.exe`. The launcher supports the installed legacy CS:GO branch or a standalone legacy installation. It does not download a native core. The runtime companions are separate components; source for the original precompiled native core is not recovered here.

Existing `nl_cloud` content is persistent user data. Back it up and preserve it when updating a local installation. The launcher manages only the server it starts for a game session.

## License

This launcher snapshot retains its supplied GNU GPL version 3 license in [LICENSE](LICENSE). Package metadata has been aligned with that license. Third-party dependency licenses remain applicable; their notices and source credits are preserved. The application and package identifiers use the Neverlose name.
