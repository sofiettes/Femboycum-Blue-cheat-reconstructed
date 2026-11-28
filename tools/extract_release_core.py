"""Recover the pinned research core from an existing release ZIP, without execution.

The original 1.1.5 archive and Neverlose bundles containing the pinned rebuilt
wrapper are supported. Output must stay outside this source checkout.
No download, DLL loading, patching or injection is performed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

RELEASE_SHA256 = "95a20cc7bcbd116f909caca9aa32b164010bb488de134672faf953fd041ec0dd"
CORE_SHA256 = "682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e"
# Immutable key in the original ZIP, retained for privately preserved copies.
LEGACY_WRAPPER_MEMBER_UTF8_HEX = "46656d626f7963756d2f66656d626f7963756d2e646c6c"
WRAPPER_MEMBER = bytes.fromhex(LEGACY_WRAPPER_MEMBER_UTF8_HEX).decode("utf-8")
WRAPPER_BYTES = 55730176
NEVERLOSE_WRAPPER_MEMBER = "Neverlose/neverlose.dll"
NEVERLOSE_WRAPPER_BYTES = 55730688
NEVERLOSE_WRAPPER_SHA256 = "0a6f288cf4033300d3dbc9e278ad5d614929b4809bd416b230b34c5edcad795e"
SOURCE_ROOT = Path(__file__).resolve().parents[1]


def binary_resource(image):
    """Read BINARY/101's single language from PE file bytes, never a loaded DLL."""
    def read(offset, size):
        if offset < 0 or size < 0 or offset + size > len(image):
            raise ValueError("PE field outside supplied bytes")
        return image[offset:offset + size]

    def word(offset):
        return struct.unpack("<H", read(offset, 2))[0]

    def dword(offset):
        return struct.unpack("<I", read(offset, 4))[0]

    if read(0, 2) != b"MZ":
        raise ValueError("Missing DOS header")
    pe = dword(0x3C)
    if read(pe, 4) != b"PE\0\0":
        raise ValueError("Missing PE header")
    optional = pe + 24
    size_optional = word(pe + 20)
    magic = word(optional)
    if magic not in (0x10B, 0x20B):
        raise ValueError("Unsupported optional header")
    directories = optional + (96 if magic == 0x10B else 112)
    if directories + 24 > optional + size_optional:
        raise ValueError("Missing resource data directory")
    resource_rva, resource_size = struct.unpack("<II", read(directories + 16, 8))
    sections = optional + size_optional

    def file_offset(rva, size):
        for i in range(word(pe + 6)):
            section = sections + i * 40
            virtual_address = dword(section + 12)
            raw_size = dword(section + 16)
            delta = rva - virtual_address
            if 0 <= delta <= raw_size and size <= raw_size - delta:
                offset = dword(section + 20) + delta
                read(offset, size)
                return offset
        raise ValueError("Resource RVA has no complete file-backed section")

    resource = file_offset(resource_rva, resource_size)

    def resource_read(relative, size):
        if relative < 0 or relative + size > resource_size:
            raise ValueError("Resource directory escapes its declared range")
        return read(resource + relative, size)

    def entries(relative):
        header = resource_read(relative, 16)
        count = sum(struct.unpack_from("<HH", header, 12))
        result = []
        for i in range(count):
            name, target = struct.unpack("<II", resource_read(relative + 16 + 8 * i, 8))
            if name & 0x80000000:
                string_offset = name & 0x7FFFFFFF
                size = struct.unpack("<H", resource_read(string_offset, 2))[0]
                name = resource_read(string_offset + 2, size * 2).decode("utf-16-le")
            result.append((name, target))
        return result

    def directory(parent, key):
        matches = [target for name, target in entries(parent) if name == key]
        if len(matches) != 1 or not matches[0] & 0x80000000:
            raise ValueError("Missing or ambiguous core resource directory")
        return matches[0] & 0x7FFFFFFF

    languages = entries(directory(directory(0, "BINARY"), 101))
    if len(languages) != 1 or languages[0][1] & 0x80000000:
        raise ValueError("Expected one core resource language and data entry")
    rva, size, _, _ = struct.unpack("<IIII", resource_read(languages[0][1], 16))
    return read(file_offset(rva, size), size)


def recover(archive, output_directory):
    output = Path(output_directory).resolve()
    if output.is_relative_to(SOURCE_ROOT):
        raise ValueError("Research output must be outside the source checkout")
    with Path(archive).open("rb") as stream:
        archive_hash = hashlib.file_digest(stream, "sha256").hexdigest()
    try:
        with zipfile.ZipFile(archive) as package:
            members = [member for member in package.infolist()
                       if member.filename in (WRAPPER_MEMBER, NEVERLOSE_WRAPPER_MEMBER)]
            if len(members) != 1:
                raise ValueError("Expected one unambiguous supported wrapper member")
            member = members[0]
            if member.filename == WRAPPER_MEMBER:
                if archive_hash != RELEASE_SHA256:
                    raise ValueError("Original archive differs from the pinned release")
                expected_bytes = WRAPPER_BYTES
            else:
                expected_bytes = NEVERLOSE_WRAPPER_BYTES
            if member.file_size != expected_bytes:
                raise ValueError("Unexpected wrapper size")
            wrapper = package.read(member)
            if member.filename == NEVERLOSE_WRAPPER_MEMBER and \
                    hashlib.sha256(wrapper).hexdigest() != NEVERLOSE_WRAPPER_SHA256:
                raise ValueError("Neverlose wrapper differs from the pinned rebuilt binary")
            core = binary_resource(wrapper)
    except zipfile.BadZipFile:
        raise ValueError("Invalid release ZIP") from None
    if hashlib.sha256(core).hexdigest() != CORE_SHA256:
        raise ValueError("Embedded core differs from the reconstruction target")
    output.mkdir(parents=True, exist_ok=True)
    target = output / "nl.bin"
    if target.exists():
        if target.read_bytes() != core:
            raise ValueError("Existing nl.bin differs; preserved without changes")
    else:
        with target.open("xb") as stream:
            stream.write(core)
    return {"archive_sha256": archive_hash, "wrapper_member": member.filename,
            "resource": "BINARY/101",
            "core_sha256": CORE_SHA256, "core_bytes": len(core),
            "output": str(target), "executed": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path)
    parser.add_argument("--output-dir", required=True, type=Path)
    args = parser.parse_args()
    print(json.dumps(recover(args.archive, args.output_dir), indent=2))


if __name__ == "__main__":
    main()
