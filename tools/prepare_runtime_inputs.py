"""Verify local binary dependencies; never execute them or publish them."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import zipfile

SOURCE_SHA256 = "df37c996e2e143788f673780e08856b74a33f2ba803329e0c852c2ae5bf62132"
INPUTS = ("detours/x86/detours.lib", "neverlose/bins/cpuid_emu.bin",
          "neverlose/bins/diskpas.bin", "neverlose/bins/kuser_shared_data.bin",
          "neverlose/bins/nl.bin", "server/data/avatar.png",
          "server/data/key.bin", "server/data/module.bin")


def prepare(archive, runtime_root):
    with zipfile.ZipFile(archive) as package:
        source_bytes = package.read("Femboycum/source/Femboycum-source-2026-10-22.zip")
    if hashlib.sha256(source_bytes).hexdigest() != SOURCE_SHA256:
        raise ValueError("Source archive is not the supported October 22 snapshot")
    runtime_root = runtime_root.resolve()
    pending = []
    with zipfile.ZipFile(io.BytesIO(source_bytes)) as source:
        manifest = json.loads(source.read("SOURCE_SHA256.json"))
        for relative in INPUTS:
            name = "FemboyLose/" + relative
            data = source.read(name)
            if hashlib.sha256(data).hexdigest() != manifest[name]:
                raise ValueError("Private input checksum mismatch: " + relative)
            target = runtime_root / relative
            if not target.resolve().is_relative_to(runtime_root):
                raise ValueError("Target escapes runtime directory")
            if target.exists() and target.read_bytes() != data:
                raise ValueError("Existing input differs; preserved: " + relative)
            pending.append((target, data))
    for target, data in pending:
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.exists():
            with target.open("xb") as stream:
                stream.write(data)
    return [str(path.relative_to(runtime_root)).replace("\\", "/") for path, _ in pending]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1] / "runtime"
    print(json.dumps({"prepared_private_inputs": prepare(args.archive, root),
                      "executed": False}, indent=2))


if __name__ == "__main__":
    main()
