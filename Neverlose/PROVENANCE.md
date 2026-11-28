# Provenance and release boundaries

> This document preserves the original prepared-copy provenance record.
> The repository now includes a GPL-3.0 license for project source and separate
> launcher/runtime source trees. Original native binaries and private seed
> inputs remain excluded; third-party components retain their own notices.

This candidate preserves the active experimental C++ foundation's implementation, interfaces, fixtures and build graph. It does not reproduce the complete historical product, claim original product source recovery or provide a working launcher/payload bundle.

`include/fc`, `src`, `tests`, project build integration and development utilities are recorded as newly authored reconstruction work. They implement bounded contracts and independent engineering policies. The repository owner has directed publication of this independently authored project source under the root GPL-3.0 license.

`recovered/PROVENANCE.json` records 33 analyst-authored semantic projections and console fixtures. Their original hashes and byte counts are retained separately from the current hashes after the Neverlose namespace rename; the manifest marks these branding-derived copies as changed. Private absolute provenance pointers were removed from this candidate; the original records remain in the development workspace. The initial preparation recorded no separate subtree grant. The current project-owner publication instruction applies the root GPL-3.0 license to these authored models; the initial record is preserved in the manifest as historical metadata.

The exponent helper implementation includes a generated numeric table dependency. The original `src/uniform_random_exp_tables.inc` was derived from an exact 1,472-byte interval in a proprietary game module. Its redistribution rights have not been established, so it is withheld. Its absence blocks a complete Core/DLL build. The authored implementation is preserved; no substitute data or behavior is supplied.

The optional LuaJIT and Detours subtrees have pinned upstream revisions, source-file manifests and retained upstream notices. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). These licenses apply to their respective third-party sources. The project and authored model subtree use the separate root GPL-3.0 license.

The historical wrapper, launcher and Rust service sources are now included separately under ../runtime and ../launcher with their retained GPL-3.0 licenses. Launcher package metadata now matches its license, and undocumented font/image assets have been replaced by system fonts and authored NL artwork. Original core/helper payloads and private protocol seed/key inputs remain excluded and must be supplied locally; this does not recover or relicense the native core.

Original core/game/OS images, compiled dependencies, decompiler/disassembly output, protected loaders, raw VM captures, machine identifiers, private filesystem records and unrelated research are excluded. Selected authored contracts and portable utilities may refer to evidence hashes or address identifiers; those references are not bundled binaries, executable permissions or compatibility guarantees.

The complete private omission and transformation report is stored outside this candidate. Original development inputs are preserved. The initial preparation did not publish a remote release. The current owner-directed source publication is a later change recorded by Git; no original binaries or private inputs are included.
