# Third-party notices

- `launcher/LICENSE` and `runtime/LICENSE` retain the historical projects'
  GPL-3.0 license texts. The launcher package metadata now matches that text.
- `runtime/phnt` contains System Informer / PHNT headers. Its upstream MIT
  notice is retained in `runtime/phnt/LICENSE`; source annotations and credits
  remain in the headers. Upstream: <https://github.com/winsiderss/phnt>.
- `runtime/detours/include/detours.h` identifies Microsoft Detours 4.0.1.
  The matching upstream MIT notice is retained in `runtime/detours/LICENSE.md`.
  Its precompiled `.lib` is not distributed in this repository.
- `FemboyCum/third_party` retains the separately pinned LuaJIT and Detours
  sources and their notices. See
  [the reconstruction notices](FemboyCum/THIRD_PARTY_NOTICES.md).
- Rust and frontend dependencies are identified by the committed Cargo and
  Bun lockfiles. Their individual upstream licenses remain applicable.
- Source comments and author credits in the historical Lua libraries and
  wrapper remain intact.

The original native core, helper blobs, protocol seed/key binary files,
compiled runtime outputs, profiles, and logs are excluded from the Git source
tree. Portable release assets include the supplied precompiled native runtime;
it is not relicensed as project source. The launcher uses system fonts and newly
authored FEM artwork rather than redistributing the snapshot's undocumented
font/image assets.
