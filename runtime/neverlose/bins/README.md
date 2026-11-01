# Original native inputs

The historical wrapper embeds the precompiled `nl.bin`, `cpuid_emu.bin`, and
`kuser_shared_data.bin`; it also references `diskpas.bin`. These files are not
native source code and are intentionally excluded from Git. The original core
has not been reconstructed in full.

Use `python tools/prepare_runtime_inputs.py --archive <your-local-package.zip>`
from the repository root to verify and prepare privately supplied dependencies.
This does not establish redistribution rights or repair the original core.
