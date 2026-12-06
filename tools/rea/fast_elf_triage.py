#!/usr/bin/env python3
"""Fast, dependency-free ELF triage to produce a compact checkpoint before Ghidra.

This reads file bytes only. It does not execute, modify, or connect to the target.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

SHDR = "IIQQQQIIQQ"
PHDR = "IIQQQQQQ"
SYM = "IBBHQQ"
KEYWORDS = re.compile(r"(?i)(party|message|chat|voice|discord|session|presence|friend|invite|notification|login|server|https?://|wss?://|token|endpoint|np[a-z0-9_]*|sceNp)")


def cstr(blob: bytes, off: int) -> str:
    if off < 0 or off >= len(blob):
        return ""
    end = blob.find(b"\0", off)
    return blob[off:end if end >= 0 else len(blob)].decode("utf-8", "replace")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("binary", type=Path)
    ap.add_argument("--out", type=Path)
    args = ap.parse_args()
    path = args.binary.resolve(strict=True)
    out = args.out or (Path("rea-work") / (path.name + "-fast-triage"))
    out.mkdir(parents=True, exist_ok=True)
    data = path.read_bytes()
    digest = hashlib.sha256(data).hexdigest()
    if data[:4] != b"\x7fELF" or len(data) < 64:
        raise SystemExit("Input is not a complete ELF header")
    cls, enc = data[4], data[5]
    if cls != 2 or enc not in (1, 2):
        raise SystemExit(f"Only ELF64 is supported (class={cls}, encoding={enc})")
    endian = "<" if enc == 1 else ">"
    hdr = struct.unpack_from(endian + "HHIQQQIHHHHHH", data, 16)
    etype, machine, version, entry, phoff, shoff, flags, ehsize, phentsize, phnum, shentsize, shnum, shstrndx = hdr
    sections = []
    section_names = []
    if shoff and shnum:
        if shentsize < struct.calcsize(SHDR) or shoff + shentsize * shnum > len(data):
            raise SystemExit("Section table is malformed or outside the input")
        sections = [struct.unpack_from(endian + SHDR, data, shoff + i * shentsize) for i in range(shnum)]
        if shstrndx >= len(sections):
            raise SystemExit("Section-name string table index is invalid")
        shstr = sections[shstrndx]
        shstr_data = data[shstr[4]:shstr[4] + shstr[5]]
        section_names = [cstr(shstr_data, s[0]) for s in sections]
    segments = []
    if phnum and phentsize >= struct.calcsize(PHDR) and phoff + phentsize * phnum <= len(data):
        segments = [struct.unpack_from(endian + PHDR, data, phoff + i * phentsize) for i in range(phnum)]

    def file_to_va(off: int) -> int | None:
        for p in segments:
            ptype, pflags, poff, vaddr, paddr, filesz, memsz, align = p
            if ptype == 1 and poff <= off < poff + filesz:
                return vaddr + (off - poff)
        return None

    def va_to_file(va: int, length: int = 1) -> int | None:
        for p in segments:
            if p[0] == 1 and p[3] <= va and va + length <= p[3] + p[5]:
                return p[2] + (va - p[3])
        return None

    rows = []
    symbols: dict[int, list[tuple[str, int, int, int, int]]] = {}
    for idx, s in enumerate(sections):
        name, stype, sflags, addr, offset, size, link, info, align, entsize = s
        if offset + size > len(data):
            continue
        rows.append((idx, section_names[idx], stype, hex(addr), hex(offset), hex(size), hex(sflags)))
        if stype not in (2, 11) or not entsize or entsize < struct.calcsize(SYM) or link >= len(sections):
            continue
        strsec = sections[link]
        names = data[strsec[4]:strsec[4] + strsec[5]]
        table = []
        count = size // entsize
        for n in range(count):
            noff, info_byte, other, shndx, value, sym_size = struct.unpack_from(endian + SYM, data, offset + n * entsize)
            sym_name = cstr(names, noff)
            bind, stype_sym = info_byte >> 4, info_byte & 0xF
            table.append((sym_name, value, sym_size, bind, stype_sym, shndx))
        symbols[idx] = table

    dynamic = {}
    for p in segments:
        if p[0] != 2:
            continue
        pos, end = p[2], min(p[2] + p[5], len(data))
        while pos + 16 <= end:
            tag, value = struct.unpack_from(endian + "qQ", data, pos)
            pos += 16
            if tag == 0:
                break
            dynamic[tag] = value
    dynstr_off = va_to_file(dynamic.get(5, 0), dynamic.get(10, 0)) if dynamic.get(5) else None
    dynstr = data[dynstr_off:dynstr_off + dynamic.get(10, 0)] if dynstr_off is not None else b""
    dynsym_off = va_to_file(dynamic.get(6, 0)) if dynamic.get(6) else None
    dynsym_ent = dynamic.get(11, 24)
    max_dyn_index = 0
    for tag, size_tag in ((7, 8), (17, 18), (23, 2)):
        rel_va = dynamic.get(tag, 0)
        rel_size = dynamic.get(size_tag, 0)
        if rel_va and rel_size:
            rel_off = va_to_file(rel_va, rel_size)
            is_rela = tag == 7 or (tag == 23 and dynamic.get(20) == 7)
            stride = dynamic.get(9 if is_rela else 19, 24 if is_rela else 16)
            if rel_off is not None:
                for pos in range(rel_off, min(rel_off + rel_size, len(data)), stride):
                    if pos + 16 > len(data):
                        break
                    info_value = struct.unpack_from(endian + "Q", data, pos + 8)[0]
                    max_dyn_index = max(max_dyn_index, info_value >> 32)
    dynsym_count = max_dyn_index + 1
    hash_off = va_to_file(dynamic.get(4, 0), 8) if dynamic.get(4) else None
    if hash_off is not None:
        _, nchain = struct.unpack_from(endian + "II", data, hash_off)
        dynsym_count = max(dynsym_count, nchain)
    if dynsym_off is not None and dynstr and dynsym_ent >= 24:
        table = []
        for n in range(dynsym_count):
            pos = dynsym_off + n * dynsym_ent
            if pos + 24 > len(data):
                break
            noff, info_byte, other, shndx, value, sym_size = struct.unpack_from(endian + SYM, data, pos)
            bind, sym_type = info_byte >> 4, info_byte & 0xF
            table.append((cstr(dynstr, noff), value, sym_size, bind, sym_type, shndx))
        symbols[-1] = table

    with (out / "sections.tsv").open("w", encoding="utf-8", newline="") as f:
        f.write("index\tname\ttype\taddress\tfile_offset\tsize\tflags\n")
        for row in rows:
            f.write("\t".join(map(str, row)) + "\n")

    sym_rows = []
    for idx, table in symbols.items():
        s = sections[idx] if idx >= 0 else (0, 11, 0, 0, 0, 0, 0, 0, 0, dynsym_ent)
        for n, (name, value, size, bind, stype_sym, shndx) in enumerate(table):
            if not name:
                continue
            status = "undefined" if shndx == 0 and n != 0 else ("local" if bind == 0 else "global")
            table_name = section_names[idx] if idx >= 0 else ".dynsym"
            sym_rows.append((table_name, hex(value), size, bind, stype_sym, status, name))
    with (out / "symbols.tsv").open("w", encoding="utf-8", newline="") as f:
        f.write("table\tvalue\tsize\tbinding\ttype\tstatus\tname\n")
        for row in sym_rows:
            f.write("\t".join(map(str, row)) + "\n")

    rel_rows = []
    for i, s in enumerate(sections):
        name, stype, _, _, offset, size, link, info, _, entsize = s
        if stype not in (4, 9) or link not in symbols or not entsize:
            continue
        stride = max(entsize, 24 if stype == 4 else 16)
        for pos in range(offset, min(offset + size, len(data)), stride):
            if pos + (24 if stype == 4 else 16) > len(data):
                break
            if stype == 4:
                roff, rinfo, addend = struct.unpack_from(endian + "QQq", data, pos)
            else:
                roff, rinfo = struct.unpack_from(endian + "QQ", data, pos)
                addend = 0
            si, rtype = rinfo >> 32, rinfo & 0xffffffff
            table = symbols[link]
            symname = table[si][0] if si < len(table) else ""
            rel_rows.append((name, hex(roff), rtype, addend, symname))
    if not sections and -1 in symbols:
        dyn_table = symbols[-1]
        for tag, size_tag in ((7, 8), (17, 18), (23, 2)):
            rel_va, rel_size = dynamic.get(tag, 0), dynamic.get(size_tag, 0)
            if not rel_va or not rel_size:
                continue
            rel_off = va_to_file(rel_va, rel_size)
            is_rela = tag == 7 or (tag == 23 and dynamic.get(20) == 7)
            stride = dynamic.get(9 if is_rela else 19, 24 if is_rela else 16)
            if rel_off is None:
                continue
            for pos in range(rel_off, min(rel_off + rel_size, len(data)), stride):
                if pos + (24 if is_rela else 16) > len(data):
                    break
                if is_rela:
                    roff, rinfo, addend = struct.unpack_from(endian + "QQq", data, pos)
                else:
                    roff, rinfo = struct.unpack_from(endian + "QQ", data, pos)
                    addend = 0
                si, rtype = rinfo >> 32, rinfo & 0xffffffff
                symname = dyn_table[si][0] if si < len(dyn_table) else ""
                rel_rows.append(("dynamic", hex(roff), rtype, addend, symname))
    with (out / "relocations.tsv").open("w", encoding="utf-8", newline="") as f:
        f.write("section\toffset\ttype\taddend\tsymbol\n")
        for row in rel_rows:
            f.write("\t".join(map(str, row)) + "\n")

    ascii_re = re.compile(rb"[\x20-\x7e]{4,}")
    utf16_re = re.compile(rb"(?:[\x20-\x7e]\x00){4,}")
    string_rows = []
    for enc_name, regex in (("ascii", ascii_re), ("utf16le", utf16_re)):
        for m in regex.finditer(data):
            raw = m.group()
            value = raw.decode("utf-16le" if enc_name == "utf16le" else "ascii", "replace")
            string_rows.append((m.start(), file_to_va(m.start()), enc_name, value))
    string_rows.sort(key=lambda x: (x[0], x[2]))
    with (out / "strings.tsv").open("w", encoding="utf-8", newline="") as f:
        f.write("file_offset\tvirtual_address\tencoding\tvalue\n")
        for off, va, enc_name, value in string_rows:
            escaped = value.replace("\\", "\\\\").replace("\t", "\\t").replace("\r", "\\r").replace("\n", "\\n")
            f.write(f"0x{off:x}\t{'' if va is None else hex(va)}\t{enc_name}\t{escaped}\n")

    candidates = [r for r in string_rows if KEYWORDS.search(r[3])]
    summary = {
        "input": str(path), "sha256": digest, "bytes": len(data), "elf_class": 64,
        "byte_order": "little" if enc == 1 else "big", "type": etype, "machine": machine,
        "entry": hex(entry), "sections": len(sections), "section_table_present": bool(sections), "load_segments": sum(1 for p in segments if p[0] == 1),
        "symbols": len(sym_rows), "relocations": len(rel_rows), "strings": len(string_rows),
        "keyword_strings": len(candidates), "output": str(out),
        "limitations": ["File-only triage; no execution or console access", "String inventory includes raw ASCII/UTF-16LE runs and can contain false positives", "No control-flow analysis, call graph, or decompilation; use the persistent Ghidra project for those"]
    }
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(summary, indent=2))
    print("Keyword sample:")
    for off, va, enc_name, value in candidates[:40]:
        print(f"  0x{off:x} {hex(va) if va is not None else 'unmapped'} [{enc_name}] {value[:180]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

