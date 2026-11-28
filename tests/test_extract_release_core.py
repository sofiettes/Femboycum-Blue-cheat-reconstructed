import importlib.util
import hashlib
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile

spec = importlib.util.spec_from_file_location(
    "extract_release_core", Path(__file__).resolve().parents[1] / "tools/extract_release_core.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def synthetic_pe(payload=b"authored resource"):
    image = bytearray(0x600)
    image[:2] = b"MZ"
    struct.pack_into("<I", image, 0x3C, 0x80)
    image[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<H", image, 0x86, 1)
    struct.pack_into("<H", image, 0x94, 224)
    struct.pack_into("<H", image, 0x98, 0x10B)
    struct.pack_into("<II", image, 0x98 + 112, 0x1000, 0x400)
    section = 0x98 + 224
    struct.pack_into("<IIII", image, section + 8, 0x400, 0x1000, 0x400, 0x200)
    # Three authored resource directories: BINARY -> 101 -> language 1033.
    for relative, name, target in [(0, 0x80000080, 0x80000020),
                                    (0x20, 101, 0x80000040), (0x40, 1033, 0x60)]:
        struct.pack_into("<HHII", image, 0x200 + relative + 12, 0, 1, name, target)
    encoded = "BINARY".encode("utf-16-le")
    struct.pack_into("<H", image, 0x280, 6)
    image[0x282:0x282 + len(encoded)] = encoded
    struct.pack_into("<IIII", image, 0x260, 0x1100, len(payload), 0, 0)
    image[0x300:0x300 + len(payload)] = payload
    return image


class ExtractReleaseCoreTests(unittest.TestCase):
    def test_exact_historical_member_metadata(self):
        self.assertEqual(module.LEGACY_WRAPPER_MEMBER_UTF8_HEX,
                         "46656d626f7963756d2f66656d626f7963756d2e646c6c")
        self.assertEqual(module.WRAPPER_MEMBER.encode("utf-8").hex(),
                         module.LEGACY_WRAPPER_MEMBER_UTF8_HEX)

    def test_original_member_extracts_and_identical_output_is_preserved(self):
        payload = b"authored Neverlose core fixture"
        image = synthetic_pe(payload)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "fixture.zip"
            with zipfile.ZipFile(archive, "w") as package:
                package.writestr(bytes.fromhex(
                    "46656d626f7963756d2f66656d626f7963756d2e646c6c").decode("utf-8"), image)
            with patch.object(module, "RELEASE_SHA256", hashlib.sha256(archive.read_bytes()).hexdigest()), \
                    patch.object(module, "CORE_SHA256", hashlib.sha256(payload).hexdigest()), \
                    patch.object(module, "WRAPPER_BYTES", len(image)):
                result = module.recover(archive, root / "out")
                target = Path(result["output"])
                self.assertEqual(target.read_bytes(), payload)
                stamp = target.stat().st_mtime_ns
                module.recover(archive, root / "out")
                self.assertEqual(target.stat().st_mtime_ns, stamp)
                self.assertIs(result["executed"], False)

    def test_reads_file_backed_resource(self):
        self.assertEqual(module.binary_resource(synthetic_pe()), b"authored resource")

    def test_rebuilt_wrapper_extracts_with_independent_wrapper_and_core_pins(self):
        payload = b"authored rebuilt Neverlose core fixture"
        image = synthetic_pe(payload)
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "rebuilt.zip"
            with zipfile.ZipFile(archive, "w") as package:
                package.writestr("Neverlose/neverlose.dll", image)
                package.writestr("Neverlose/SOURCE.txt", "Authored source reference")
            with patch.object(module, "NEVERLOSE_WRAPPER_BYTES", len(image)), \
                    patch.object(module, "NEVERLOSE_WRAPPER_SHA256", hashlib.sha256(image).hexdigest()), \
                    patch.object(module, "CORE_SHA256", hashlib.sha256(payload).hexdigest()):
                result = module.recover(archive, root / "out")
            self.assertEqual(Path(result["output"]).read_bytes(), payload)
            self.assertEqual(result["wrapper_member"], "Neverlose/neverlose.dll")
            self.assertIs(result["executed"], False)
            self.assertFalse((root / "out" / "SOURCE.txt").exists())

    def test_unpinned_rebuilt_wrapper_rejected_before_pe_parse(self):
        image = synthetic_pe()
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "changed.zip"
            with zipfile.ZipFile(archive, "w") as package:
                package.writestr("Neverlose/neverlose.dll", image)
            (root / "nl.bin").write_bytes(b"preserve")
            with patch.object(module, "NEVERLOSE_WRAPPER_BYTES", len(image)), \
                    patch.object(module, "binary_resource") as parse:
                with self.assertRaisesRegex(ValueError, "wrapper differs"):
                    module.recover(archive, root)
                parse.assert_not_called()
            self.assertEqual((root / "nl.bin").read_bytes(), b"preserve")

    def test_ambiguous_wrapper_members_rejected(self):
        import warnings
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for second in ("Neverlose/neverlose.dll", module.WRAPPER_MEMBER):
                archive = root / "ambiguous.zip"
                with warnings.catch_warnings():
                    warnings.simplefilter("ignore", UserWarning)
                    with zipfile.ZipFile(archive, "w") as package:
                        package.writestr("Neverlose/neverlose.dll", synthetic_pe())
                        package.writestr(second, synthetic_pe())
                with self.subTest(second=second), self.assertRaisesRegex(ValueError, "unambiguous"):
                    module.recover(archive, root / "out")
                self.assertFalse((root / "out").exists())

    def test_original_member_requires_original_archive_pin(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "changed-original.zip"
            with zipfile.ZipFile(archive, "w") as package:
                package.writestr(module.WRAPPER_MEMBER, synthetic_pe())
            with self.assertRaisesRegex(ValueError, "Original archive differs"):
                module.recover(archive, root / "out")

    def test_rebuilt_core_pin_preserves_different_existing_output(self):
        image = synthetic_pe(b"different authored core")
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "wrong-core.zip"
            with zipfile.ZipFile(archive, "w") as package:
                package.writestr("Neverlose/neverlose.dll", image)
            (root / "nl.bin").write_bytes(b"preserve")
            with patch.object(module, "NEVERLOSE_WRAPPER_BYTES", len(image)), \
                    patch.object(module, "NEVERLOSE_WRAPPER_SHA256", hashlib.sha256(image).hexdigest()):
                with self.assertRaisesRegex(ValueError, "core differs"):
                    module.recover(archive, root)
            self.assertEqual((root / "nl.bin").read_bytes(), b"preserve")

    def test_directory_escape_rejected(self):
        image = synthetic_pe()
        struct.pack_into("<I", image, 0x214, 0x80000400)
        with self.assertRaises(ValueError):
            module.binary_resource(image)

    def test_virtual_tail_without_file_bytes_rejected(self):
        image = synthetic_pe()
        struct.pack_into("<II", image, 0x260, 0x13FC, 16)
        with self.assertRaises(ValueError):
            module.binary_resource(image)

    def test_truncated_or_invalid_headers_rejected(self):
        for image in [b"", b"MZ", b"x" * 1024, synthetic_pe()[:0x300]]:
            with self.subTest(size=len(image)), self.assertRaises(ValueError):
                module.binary_resource(image)

    def test_wrong_archive_preserves_existing_output(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            archive = root / "wrong.zip"
            archive.write_bytes(b"authored wrong archive")
            (root / "nl.bin").write_bytes(b"preserve")
            with self.assertRaises(ValueError):
                module.recover(archive, root)
            self.assertEqual((root / "nl.bin").read_bytes(), b"preserve")

    def test_source_output_rejected_before_archive_read(self):
        with self.assertRaisesRegex(ValueError, "outside"):
            module.recover(Path("missing-archive.zip"), module.SOURCE_ROOT / "scratch")


if __name__ == "__main__":
    unittest.main()
