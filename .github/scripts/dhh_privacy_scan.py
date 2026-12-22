#!/usr/bin/env python3
"""Fail when a built binary or APK contains the PostHog analytics sender.

Looks for the PostHog ingest host and a PostHog project token in ASCII and UTF-16LE. The word
"posthog" alone is allowed. A path ending in ``.apk`` is read as a zip and every entry is
decompressed and scanned. A missing file, an empty file, or an APK with no ``.so`` entry fails.
The matched text is never printed, only the file, the entry and the kind of needle.
"""

from __future__ import annotations

import argparse
import re
import sys
import zipfile
import zlib
from pathlib import Path

CHUNK_BYTES = 1 << 20
# Longest match is the token prefix plus its characters in UTF-16LE; the tail kept between chunks is at least that
TOKEN_CHARS = 20
OVERLAP_BYTES = 2 * (4 + TOKEN_CHARS)

HOST = "i.posthog.com"
NEEDLES: dict[str, re.Pattern[bytes]] = {
    "host ASCII": re.compile(re.escape(HOST.encode("ascii"))),
    "host UTF-16LE": re.compile(re.escape(HOST.encode("utf-16-le"))),
    "token ASCII": re.compile(rb"phc_[A-Za-z0-9]{%d}" % TOKEN_CHARS),
    "token UTF-16LE": re.compile(rb"p\x00h\x00c\x00_\x00(?:[A-Za-z0-9]\x00){%d}" % TOKEN_CHARS),
}


class ScanError(Exception):
    """The input cannot be scanned, which counts as a failure."""


def _safe(name: str) -> str:
    """Quote a path or entry name so it cannot inject workflow commands."""
    return ascii(name)


def scan_stream(stream) -> tuple[set[str], int]:
    """Return the needle kinds found in a binary stream and the bytes read.

    Each chunk is scanned together with the tail of the one before, so a needle across a boundary is found.
    """
    found: set[str] = set()
    total = 0
    tail = b""
    while chunk := stream.read(CHUNK_BYTES):
        total += len(chunk)
        buffer = tail + chunk
        for kind, pattern in NEEDLES.items():
            if kind not in found and pattern.search(buffer):
                found.add(kind)
        tail = buffer[-OVERLAP_BYTES:]
    return found, total


def scan_file(path: Path) -> list[str]:
    """Scan a plain file; return one error line per needle kind found."""
    try:
        with path.open("rb") as stream:
            found, total = scan_stream(stream)
    except OSError as exc:
        raise ScanError(
            f"{_safe(str(path))}: cannot read ({exc.strerror or type(exc).__name__})"
        ) from exc
    if total == 0:
        raise ScanError(f"{_safe(str(path))}: file is empty, nothing was scanned")
    print(f"scanned {path.name}: {total} bytes")
    return [f"{_safe(str(path))}: contains {kind}" for kind in NEEDLES if kind in found]


def scan_apk(path: Path) -> list[str]:
    """Scan every entry of an APK; return one error line per entry and needle kind found."""
    problems: list[str] = []
    entries = 0
    libraries = 0
    total = 0
    try:
        with zipfile.ZipFile(path) as archive:
            for info in archive.infolist():
                if info.is_dir():
                    continue
                try:
                    with archive.open(info) as stream:
                        found, size = scan_stream(stream)
                except (
                    zipfile.BadZipFile,
                    NotImplementedError,
                    RuntimeError,
                    OSError,
                    EOFError,
                    zlib.error,
                ) as exc:
                    raise ScanError(
                        f"{_safe(str(path))}: entry {_safe(info.filename)} cannot be read ({type(exc).__name__})"
                    ) from exc
                entries += 1
                total += size
                if info.filename.endswith(".so"):
                    libraries += 1
                problems.extend(
                    f"{_safe(str(path))}: entry {_safe(info.filename)} contains {kind}"
                    for kind in NEEDLES
                    if kind in found
                )
    except (zipfile.BadZipFile, OSError) as exc:
        raise ScanError(f"{_safe(str(path))}: cannot read as a zip ({type(exc).__name__})") from exc
    if entries == 0:
        raise ScanError(f"{_safe(str(path))}: the APK has no entry, nothing was scanned")
    if libraries == 0:
        raise ScanError(
            f"{_safe(str(path))}: the APK has no .so entry, so the native code was not scanned"
        )
    print(f"scanned {path.name}: {entries} entries, {libraries} .so, {total} bytes")
    return problems


def scan(path: Path) -> list[str]:
    if not path.is_file():
        raise ScanError(f"{_safe(str(path))}: file not found")
    if path.suffix.lower() == ".apk":
        return scan_apk(path)
    return scan_file(path)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument(
        "paths", nargs="+", type=Path, help="executables, libraries or .apk files to scan"
    )
    args = parser.parse_args(argv)

    failed = False
    for path in args.paths:
        try:
            problems = scan(path)
        except ScanError as exc:
            print(f"::error::{exc}", file=sys.stderr)
            failed = True
            continue
        for problem in problems:
            print(f"::error::{problem}", file=sys.stderr)
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
