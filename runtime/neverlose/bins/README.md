# Original native inputs

The historical wrapper embeds the precompiled `nl.bin`, `cpuid_emu.bin`, and
`kuser_shared_data.bin`; it also references `diskpas.bin`. These files are not
native source code and are intentionally excluded from Git. The original core
has not been reconstructed in full.

Use `python tools/prepare_runtime_inputs.py --archive <your-local-package.zip>`
from the repository root to verify and prepare privately supplied dependencies.
This does not establish redistribution rights or repair the original core.

For static reconstruction work, the portable Neverlose bundles contain this
exact core as resource `BINARY/101` of `Neverlose/neverlose.dll`. The extractor
checks the rebuilt wrapper's exact size and SHA-256 before parsing it. It also
accepts privately preserved copies of the original pinned 1.1.5 archive. From
the repository root, recover a local research copy with:

```powershell
python tools/extract_release_core.py --archive <Neverlose-1.1.6-Windows.zip> --output-dir <absolute-directory-outside-this-checkout>
```

The extractor checks the applicable wrapper/archive and core SHA-256 pins, reads the PE
resource as file bytes, and preserves an existing different `nl.bin`. It never
loads or executes the DLL. The output remains a private analysis input, outside
the Git source tree and independent of component builds and tests.
