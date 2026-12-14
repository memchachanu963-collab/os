import contextlib
import io
import struct
import tempfile
import unittest
from pathlib import Path

from scripts.check_multiboot2 import validate


def make_elf() -> bytearray:
    data = bytearray(0x1500)
    names = b"\0.multiboot\0.text\0.shstrtab\0.strtab\0.symtab\0"
    multiboot_name = names.index(b".multiboot")
    text_name = names.index(b".text")
    shstrtab_name = names.index(b".shstrtab")
    strtab_name = names.index(b".strtab")
    symtab_name = names.index(b".symtab")
    symbol_names = b"\0_start\0"
    entry = 0x100100
    header_length = 24
    header_magic = 0xE85250D6
    header_checksum = (-(header_magic + header_length)) & 0xFFFFFFFF

    data[0x1000:0x1018] = struct.pack(
        "<IIIIHHI", header_magic, 0, header_length, header_checksum, 0, 0, 8
    )
    data[0x1020:0x1030] = b"\x90" * 16
    data[0x1100:0x1100 + len(names)] = names
    data[0x1180:0x1180 + len(symbol_names)] = symbol_names
    data[0x1200:0x1230] = bytes(24) + struct.pack(
        "<IBBHQQ", 1, 0x12, 0, 2, entry, 16
    )

    ident = b"\x7fELF" + bytes((2, 1, 1, 0)) + bytes(8)
    struct.pack_into(
        "<16sHHIQQQIHHHHHH",
        data,
        0,
        ident,
        2,
        62,
        1,
        entry,
        64,
        0x1300,
        0,
        64,
        56,
        1,
        64,
        6,
        3,
    )
    struct.pack_into(
        "<IIQQQQQQ", data, 64, 1, 5, 0x1000, 0x100000, 0x100000,
        0x1000, 0x2000, 0x1000
    )

    sections = [
        (0, 0, 0, 0, 0, 0, 0, 0, 0, 0),
        (multiboot_name, 1, 2, 0x100000, 0x1000, 24, 0, 0, 8, 0),
        (text_name, 1, 6, entry, 0x1020, 16, 0, 0, 16, 0),
        (shstrtab_name, 3, 0, 0, 0x1100, len(names), 0, 0, 1, 0),
        (strtab_name, 3, 0, 0, 0x1180, len(symbol_names), 0, 0, 1, 0),
        (symtab_name, 2, 0, 0, 0x1200, 48, 4, 1, 8, 24),
    ]
    for index, section in enumerate(sections):
        struct.pack_into("<IIQQQQIIQQ", data, 0x1300 + index * 64, *section)
    return data


class Multiboot2CheckerTests(unittest.TestCase):
    def validate_bytes(self, data: bytearray) -> None:
        with tempfile.TemporaryDirectory() as directory:
            image = Path(directory) / "kernel.elf"
            image.write_bytes(data)
            with contextlib.redirect_stdout(io.StringIO()):
                validate(image)

    def test_accepts_valid_elf64_multiboot2_header(self) -> None:
        self.validate_bytes(make_elf())

    def test_rejects_bad_multiboot2_checksum(self) -> None:
        image = make_elf()
        image[0x100c] ^= 0x01
        with self.assertRaisesRegex(ValueError, "checksum"):
            self.validate_bytes(image)

    def test_rejects_header_outside_first_32_kib(self) -> None:
        image = make_elf()
        image.extend(bytes(0x10000 - len(image)))
        image[0x8000:0x8018] = image[0x1000:0x1018]
        multiboot_section_offset = 0x1300 + 64 + 24
        struct.pack_into("<Q", image, multiboot_section_offset, 0x8000)
        with self.assertRaisesRegex(ValueError, "first 32 KiB"):
            self.validate_bytes(image)


if __name__ == "__main__":
    unittest.main()
