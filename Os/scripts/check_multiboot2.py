#!/usr/bin/env python3
"""Validate the ELF64 image and its Multiboot2 header placement and checksum."""

import struct
import sys
from pathlib import Path


ELF_HEADER = struct.Struct("<16sHHIQQQIHHHHHH")
PROGRAM_HEADER = struct.Struct("<IIQQQQQQ")
SECTION_HEADER = struct.Struct("<IIQQQQIIQQ")
SYMBOL = struct.Struct("<IBBHQQ")
MULTIBOOT2_MAGIC = 0xE85250D6
BOOT_HEADER_SEARCH_SIZE = 32768


def fail(message: str) -> None:
    raise ValueError(message)


def validate(path: Path) -> None:
    data = path.read_bytes()
    if len(data) < ELF_HEADER.size:
        fail("file is too small to contain an ELF64 header")

    (ident, elf_type, machine, version, entry, phoff, shoff, _flags, ehsize,
     phentsize, phnum, shentsize, shnum, shstrndx) = ELF_HEADER.unpack_from(data)

    if ident[:4] != b"\x7fELF" or ident[4] != 2 or ident[5] != 1 or ident[6] != 1:
        fail("kernel must be a little-endian ELF64 image")
    if elf_type != 2 or machine != 62 or version != 1:
        fail("kernel must be an x86_64 ELF executable")
    if ehsize != ELF_HEADER.size or shentsize != SECTION_HEADER.size:
        fail("unexpected ELF header or section-header size")
    if phentsize != PROGRAM_HEADER.size or phnum == 0:
        fail("ELF program-header table is missing or malformed")
    if phoff + phnum * phentsize > len(data):
        fail("ELF program-header table extends past end of file")
    if shnum == 0 or shstrndx >= shnum:
        fail("ELF section-name string table is missing")
    if shoff + shnum * shentsize > len(data):
        fail("ELF section-header table extends past end of file")

    section_headers = [
        SECTION_HEADER.unpack_from(data, shoff + i * shentsize)
        for i in range(shnum)
    ]

    entry_is_executable = False
    for i in range(phnum):
        program = PROGRAM_HEADER.unpack_from(data, phoff + i * phentsize)
        p_type, p_flags, _offset, p_vaddr, _paddr, _filesz, memsz, _align = program
        if p_type == 1 and p_flags & 1 and p_vaddr <= entry < p_vaddr + memsz:
            entry_is_executable = True
            break
    if not entry_is_executable:
        fail("ELF entry point is not inside an executable load segment")

    string_header = section_headers[shstrndx]
    string_offset, string_size = string_header[4], string_header[5]
    if string_offset + string_size > len(data):
        fail("ELF section-name string table extends past end of file")
    names = data[string_offset:string_offset + string_size]

    start_symbol_found = False
    for section in section_headers:
        if section[1] != 2:
            continue
        symbol_offset, symbol_size = section[4], section[5]
        symbol_string_index, symbol_entry_size = section[6], section[9]
        if symbol_string_index >= shnum or symbol_entry_size != SYMBOL.size:
            continue
        if symbol_offset + symbol_size > len(data) or symbol_size % SYMBOL.size:
            fail("ELF symbol table is malformed")
        symbol_strings_header = section_headers[symbol_string_index]
        symbol_strings_offset = symbol_strings_header[4]
        symbol_strings_size = symbol_strings_header[5]
        if symbol_strings_offset + symbol_strings_size > len(data):
            fail("ELF symbol-name string table extends past end of file")
        symbol_strings = data[
            symbol_strings_offset:symbol_strings_offset + symbol_strings_size
        ]
        for offset in range(symbol_offset, symbol_offset + symbol_size, SYMBOL.size):
            name, _info, _other, section_index, value, _size = SYMBOL.unpack_from(
                data, offset
            )
            if name >= len(symbol_strings):
                continue
            end = symbol_strings.find(b"\0", name)
            if end >= 0 and symbol_strings[name:end] == b"_start":
                if section_index != 0 and value == entry:
                    start_symbol_found = True
                break
        if start_symbol_found:
            break
    if not start_symbol_found:
        fail("ELF entry point does not match a defined _start symbol")

    multiboot_section = None
    for section in section_headers:
        name_offset = section[0]
        if name_offset >= len(names):
            continue
        end = names.find(b"\0", name_offset)
        if end < 0:
            continue
        if names[name_offset:end] == b".multiboot":
            multiboot_section = section
            break
    if multiboot_section is None:
        fail("ELF has no .multiboot section")

    header_offset, header_size = multiboot_section[4], multiboot_section[5]
    if (
        header_offset % 8 != 0
        or multiboot_section[3] % 8 != 0
        or multiboot_section[8] < 8
    ):
        fail("Multiboot2 header is not 8-byte aligned")
    if header_offset + header_size > len(data):
        fail("Multiboot2 section extends past end of file")
    if header_size < 24:
        fail("Multiboot2 section is too small to contain the required end tag")

    magic, architecture, length, checksum = struct.unpack_from(
        "<IIII", data, header_offset
    )
    if magic != MULTIBOOT2_MAGIC:
        fail("Multiboot2 header magic is incorrect")
    if architecture != 0:
        fail("Multiboot2 header architecture must be i386 (0)")
    if length < 24 or length % 8 != 0 or length > header_size:
        fail("Multiboot2 header length is invalid")
    if header_offset + length > BOOT_HEADER_SEARCH_SIZE:
        fail("Multiboot2 header is outside GRUB's first 32 KiB search area")
    if (magic + architecture + length + checksum) & 0xFFFFFFFF:
        fail("Multiboot2 header checksum is invalid")

    cursor = header_offset + 16
    end_of_header = header_offset + length
    found_end_tag = False
    while cursor + 8 <= end_of_header:
        tag_type, tag_flags, tag_size = struct.unpack_from("<HHI", data, cursor)
        if tag_size < 8 or cursor + tag_size > end_of_header:
            fail("Multiboot2 header contains an invalid tag size")
        if tag_type == 0:
            if tag_flags != 0 or tag_size != 8 or cursor + tag_size != end_of_header:
                fail("Multiboot2 end tag must be 8 bytes and end the header")
            found_end_tag = True
            break
        cursor += (tag_size + 7) & ~7
    if not found_end_tag:
        fail("Multiboot2 header has no valid end tag")

    print(
        "PASS: ELF64 x86_64 image; Multiboot2 header at file offset "
        f"0x{header_offset:x}, within the first 32 KiB."
    )
    print(f"Entry point: 0x{entry:x}")


def main() -> int:
    if len(sys.argv) != 2:
        print(f"Usage: {Path(sys.argv[0]).name} <kernel.elf>", file=sys.stderr)
        return 2
    try:
        validate(Path(sys.argv[1]))
    except (OSError, ValueError, struct.error) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
