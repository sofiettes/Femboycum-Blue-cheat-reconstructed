# Historical runtime sources

This directory contains the October 22 package's C++ wrapper and injector,
Rust local server and parser, Lua libraries, and supporting headers. The desktop
launcher is in [`../launcher`](../launcher). Current filenames use Neverlose;
original source credits remain intact. `IMPORT_MANIFEST.json` preserves the
original snapshot hashes, and subsequent changes are tracked by Git.

The retained GPL-3.0 license covers this source tree subject to distinct
third-party notices. The native core remains a separately supplied precompiled
binary. Publishing wrapper source does not reconstruct or relicense that core.
The older `README.md` is the upstream snapshot; use these build instructions
for this repository layout and runtime naming.

## Server

Requires Rust 1.88 or newer and a Windows MSVC C++ build environment. From the
repository root, prepare locally supplied assets without committing them:

```powershell
python tools/prepare_runtime_inputs.py --archive C:\path\to\Neverlose-2026-10-22.zip
cd runtime/server/rust-server
cargo test --locked
cargo build --release --locked --target x86_64-pc-windows-msvc
```

The launcher uses `neverlose-server.exe`. The server binds `127.0.0.1` on
ports 30031 (HTTP) and 30030 (WebSocket/TLS).
Profiles live beside the server in `nl_cloud` unless `NL_CLOUD_PATH` is set.
Preserve existing profiles when updating; do not replace or reset them.

## Wrapper and injector

The Visual Studio projects target Release / x86 (solution) or Win32 (projects),
MSVC v145, and the Windows SDK. Build `neverlose.sln`, and build the injector
project explicitly if needed. The wrapper needs the private inputs described
in [`neverlose/bins`](neverlose/bins). Its project expects an x86 Detours library
in `detours/x86`; the original prebuilt copy is a private dependency. Separately
pinned Detours source is available in
`../Neverlose/third_party/detours-candidate` with its own notice.

Keep `NeverloseLauncher.exe`, `neverlose-server.exe`, `neverlose.dll`, and
`injector.exe` together in the runtime directory.

## Validation boundary

The launcher frontend and server can be checked independently of the native
core. The historical package recorded an unresolved native spawn crash; the
current user reports that their installation works. Frontend and server checks
do not establish complete in-game compatibility.
