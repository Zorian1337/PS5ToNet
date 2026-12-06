#!/usr/bin/env python3
"""Fast, offline first-pass triage for common and unknown binary formats.

ELF files are delegated to fast_elf_triage.py for section/symbol/relocation
parsing. Other formats get a bounded header classification and streaming
ASCII/UTF-16LE string inventory. This is a triage layer, not disassembly.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import mmap
import re
import subprocess
import sys
from pathlib import Path

ASCII = re.compile(rb"[\x20-\x7e]{4,}")
UTF16LE = re.compile(rb"(?:[\x20-\x7e]\x00){4,}")
KEYWORDS = re.compile(rb"(?i)(party|message|chat|voice|discord|session|presence|friend|invite|notification|login|server|token|http|https|socket|connect|error)")


def classify(head: bytes) -> str:
    if head.startswith(b"MZ"):
        return "PE/DOS (MZ)"
    if head.startswith(b"\x7fELF"):
        return "ELF"
    if head[:4] in (b"\xfe\xed\xfa\xce", b"\xce\xfa\xed\xfe", b"\xfe\xed\xfa\xcf", b"\xcf\xfa\xed\xfe", b"\xca\xfe\xba\xbe", b"\xbe\xba\xfe\xca"):
        return "Mach-O/FAT"
    if head.startswith(b"\x00asm"):
        return "WebAssembly"
    if head.startswith(b"PK\x03\x04"):
        return "ZIP container"
    if head.startswith(b"\x00\x00\x01\x00"):
        return "COFF/PE object candidate"
    return "unknown/raw binary"


def generic_scan(source: Path, out: Path) -> dict:
    out.mkdir(parents=True, exist_ok=True)
    size = source.stat().st_size
    digest = hashlib.sha256()
    with source.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    string_count = 0
    keyword_count = 0
    strings_path = out / "strings.tsv"
    with source.open("rb") as stream, strings_path.open("w", encoding="utf-8", newline="") as target:
        target.write("offset\tencoding\tvalue\n")
        if size:
            with mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
                for encoding, pattern in (("ascii", ASCII), ("utf16le", UTF16LE)):
                    for match in pattern.finditer(data):
                        raw = match.group(0)
                        value = raw.decode("ascii" if encoding == "ascii" else "utf-16le", errors="replace")
                        value = value.replace("\\", "\\\\").replace("\t", "\\t").replace("\r", "\\r").replace("\n", "\\n")
                        target.write(f"0x{match.start():x}\t{encoding}\t{value}\n")
                        string_count += 1
                        if KEYWORDS.search(raw):
                            keyword_count += 1
    with source.open("rb") as stream:
        head = stream.read(16)
    summary = {
        "input": str(source.resolve()), "sha256": digest.hexdigest(), "bytes": size,
        "format_guess": classify(head), "strings": string_count,
        "keyword_strings": keyword_count, "output": str(out.resolve()),
        "limitations": ["Format guess only for non-ELF files", "Raw printable runs may include false positives", "No symbols, control-flow, call graph, or decompilation"]
    }
    (out / "summary.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    return summary


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    if not args.binary.is_file():
        parser.error(f"input file does not exist: {args.binary}")
    with args.binary.open("rb") as stream:
        is_elf = stream.read(4) == b"\x7fELF"
    if is_elf:
        script = Path(__file__).with_name("fast_elf_triage.py")
        proc = subprocess.run([sys.executable, str(script), str(args.binary), "--out", str(args.out)], check=False)
        return proc.returncode
    summary = generic_scan(args.binary, args.out)
    print(json.dumps(summary, separators=(",", ":")))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

