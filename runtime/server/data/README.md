# Private protocol inputs

The historical server expects `avatar.png`, `module.bin` (385,360 bytes), and
`key.bin` (80 bytes) in this directory. They are binary assets from the supplied
package, not recovered source, and are excluded from Git.

From the repository root, run:

```powershell
python tools/prepare_runtime_inputs.py --archive C:\path\to\Femboycum-2026-10-22.zip
```

The helper verifies the source archive and input hashes before copying only the
documented private dependencies. It does not execute any packaged program.
