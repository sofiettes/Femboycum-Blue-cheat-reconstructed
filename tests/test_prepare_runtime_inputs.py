import hashlib
import importlib.util
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

spec = importlib.util.spec_from_file_location(
    "prepare_runtime_inputs", Path(__file__).resolve().parents[1] / "tools/prepare_runtime_inputs.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def fixture(directory, bad_manifest=False):
    source = io.BytesIO()
    with zipfile.ZipFile(source, "w") as archive:
        manifest = {}
        for index, encoded_name in enumerate(module.LEGACY_INPUT_MEMBERS_UTF8_HEX):
            data = f"authored-test-input-{index}".encode()
            path = bytes.fromhex(encoded_name).decode("utf-8")
            archive.writestr(path, data)
            manifest[path] = hashlib.sha256(data).hexdigest()
        if bad_manifest:
            manifest[next(iter(manifest))] = "0" * 64
        archive.writestr("SOURCE_SHA256.json", json.dumps(manifest))
    content = source.getvalue()
    package = directory / "fixture.zip"
    with zipfile.ZipFile(package, "w") as archive:
        archive.writestr(bytes.fromhex(module.LEGACY_SOURCE_MEMBER_UTF8_HEX).decode("utf-8"), content)
    return package, hashlib.sha256(content).hexdigest()


class PrepareInputsTests(unittest.TestCase):
    def test_historical_keys_are_separate_from_canonical_outputs(self):
        self.assertEqual(module.LEGACY_SOURCE_MEMBER_UTF8_HEX,
                         "46656d626f7963756d2f736f757263652f46656d626f7963756d2d736f757263652d323032362d31302d32322e7a6970")
        self.assertEqual(len(module.INPUTS), len(module.LEGACY_INPUT_MEMBERS_UTF8_HEX))
        self.assertEqual(module.INPUTS[1], "neverlose/bins/cpuid_emu.bin")
        for encoded in module.LEGACY_INPUT_MEMBERS_UTF8_HEX:
            self.assertTrue(encoded.startswith("46656d626f794c6f73652f"))

    def test_renamed_display_path_does_not_replace_original_archive_key(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            package = root / "renamed.zip"
            with zipfile.ZipFile(package, "w") as archive:
                archive.writestr("Neverlose/source/Neverlose-source-2026-10-22.zip", b"authored")
            with self.assertRaisesRegex(ValueError, "historical source member"):
                module.prepare(package, root / "runtime")
            self.assertFalse((root / "runtime").exists())

    def test_verified_inputs_and_identical_existing_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            package, digest = fixture(directory)
            output = directory / "runtime"
            with patch.object(module, "SOURCE_SHA256", digest):
                self.assertEqual(len(module.prepare(package, output)), len(module.INPUTS))
                first = output / module.INPUTS[0]
                stamp = first.stat().st_mtime_ns
                module.prepare(package, output)
                self.assertEqual(first.stat().st_mtime_ns, stamp)

    def test_unrecognized_archive_writes_nothing(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            package, _ = fixture(directory)
            output = directory / "runtime"
            with self.assertRaisesRegex(ValueError, "not the supported"):
                module.prepare(package, output)
            self.assertFalse(output.exists())

    def test_existing_different_input_preserved_before_any_writes(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            package, digest = fixture(directory)
            output = directory / "runtime"
            sentinel = output / module.INPUTS[4]
            sentinel.parent.mkdir(parents=True)
            sentinel.write_bytes(b"existing-user-file")
            with patch.object(module, "SOURCE_SHA256", digest):
                with self.assertRaisesRegex(ValueError, "Existing input differs"):
                    module.prepare(package, output)
            self.assertEqual(sentinel.read_bytes(), b"existing-user-file")
            self.assertFalse((output / module.INPUTS[0]).exists())

    def test_bad_manifest_writes_nothing(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            package, digest = fixture(directory, bad_manifest=True)
            output = directory / "runtime"
            with patch.object(module, "SOURCE_SHA256", digest):
                with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                    module.prepare(package, output)
            self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
