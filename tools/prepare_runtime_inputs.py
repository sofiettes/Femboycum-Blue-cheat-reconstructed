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
# Exact immutable archive keys, kept separately from the renamed output tree.
# Source archive and original asset digests continue to verify upstream bytes.
LEGACY_SOURCE_MEMBER_UTF8_HEX = "46656d626f7963756d2f736f757263652f46656d626f7963756d2d736f757263652d323032362d31302d32322e7a6970"
LEGACY_INPUT_MEMBERS_UTF8_HEX = (
    "46656d626f794c6f73652f6465746f7572732f7838362f6465746f7572732e6c6962",
    "46656d626f794c6f73652f6e657665726c6f73652f62696e732f63707569645f656d752e62696e",
    "46656d626f794c6f73652f6e657665726c6f73652f62696e732f6469736b7061732e62696e",
    "46656d626f794c6f73652f6e657665726c6f73652f62696e732f6b757365725f7368617265645f646174612e62696e",
    "46656d626f794c6f73652f6e657665726c6f73652f62696e732f6e6c2e62696e",
    "46656d626f794c6f73652f7365727665722f646174612f6176617461722e706e67",
    "46656d626f794c6f73652f7365727665722f646174612f6b65792e62696e",
    "46656d626f794c6f73652f7365727665722f646174612f6d6f64756c652e62696e",
)


def prepare(archive, runtime_root):
    with zipfile.ZipFile(archive) as package:
        try:
            source_bytes = package.read(bytes.fromhex(LEGACY_SOURCE_MEMBER_UTF8_HEX).decode("utf-8"))
        except KeyError:
            raise ValueError("Pinned historical source member is missing") from None
    if hashlib.sha256(source_bytes).hexdigest() != SOURCE_SHA256:
        raise ValueError("Source archive is not the supported October 22 snapshot")
    runtime_root = runtime_root.resolve()
    pending = []
    with zipfile.ZipFile(io.BytesIO(source_bytes)) as source:
        manifest = json.loads(source.read("SOURCE_SHA256.json"))
        if len(LEGACY_INPUT_MEMBERS_UTF8_HEX) != len(INPUTS):
            raise ValueError("Private input metadata count differs")
        for relative, encoded_name in zip(INPUTS, LEGACY_INPUT_MEMBERS_UTF8_HEX):
            name = bytes.fromhex(encoded_name).decode("utf-8")
            try:
                data = source.read(name)
            except KeyError:
                raise ValueError("Pinned historical private input is missing: " + relative) from None
            if hashlib.sha256(data).hexdigest() != manifest.get(name):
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
