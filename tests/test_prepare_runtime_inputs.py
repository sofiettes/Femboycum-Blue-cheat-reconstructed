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
        for index, name in enumerate(module.INPUTS):
            data = f"authored-test-input-{index}".encode()
            path = "FemboyLose/" + name
            archive.writestr(path, data)
            manifest[path] = hashlib.sha256(data).hexdigest()
        if bad_manifest:
            manifest[next(iter(manifest))] = "0" * 64
        archive.writestr("SOURCE_SHA256.json", json.dumps(manifest))
    content = source.getvalue()
    package = directory / "fixture.zip"
    with zipfile.ZipFile(package, "w") as archive:
        archive.writestr("Femboycum/source/Femboycum-source-2026-10-22.zip", content)
    return package, hashlib.sha256(content).hexdigest()


class PrepareInputsTests(unittest.TestCase):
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
