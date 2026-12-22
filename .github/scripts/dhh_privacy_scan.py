#!/usr/bin/env python3
"""Fail when a built binary or APK contains the PostHog analytics sender, or source opens unreviewed network access.

Binary mode (paths): looks for the PostHog host and a PostHog project token in ASCII and UTF-16LE. The word
"posthog" alone is allowed. A path ending in ``.apk`` is read as a zip and every entry is
decompressed and scanned. A missing file, an empty file, or an APK with no ``.so`` entry fails.
The matched text is never printed, only the file, the entry and the kind of needle.

Source mode (--source): fails when a file under src/ or android/src/ uses a network API and is not in the reviewed
list dhh_network_allowlist.txt, when a list entry no longer matches, or when the TitanAnalytics sender is compiled.
"""

from __future__ import annotations

import argparse
import os
import re
import sys
import zipfile
import zlib
from pathlib import Path

CHUNK_BYTES = 1 << 20
# Longest match is the token prefix plus its characters in UTF-16LE; the tail kept between chunks is at least that
TOKEN_CHARS = 20
OVERLAP_BYTES = 2 * (4 + TOKEN_CHARS)

HOST = "posthog.com"
NEEDLES: dict[str, re.Pattern[bytes]] = {
    "host ASCII": re.compile(re.escape(HOST.encode("ascii"))),
    "host UTF-16LE": re.compile(re.escape(HOST.encode("utf-16-le"))),
    "token ASCII": re.compile(rb"phc_[A-Za-z0-9]{%d}" % TOKEN_CHARS),
    "token UTF-16LE": re.compile(rb"p\x00h\x00c\x00_\x00(?:[A-Za-z0-9]\x00){%d}" % TOKEN_CHARS),
}


REPO_ROOT = Path(__file__).resolve().parents[2]
ALLOWLIST = Path(__file__).with_name("dhh_network_allowlist.txt")
SOURCE_DIRS = ("src", "android/src")
SOURCE_SUFFIXES = {
    ".c",
    ".cc",
    ".cpp",
    ".cxx",
    ".h",
    ".hh",
    ".hpp",
    ".mm",
    ".qml",
    ".js",
    ".mjs",
    ".java",
    ".kt",
}
# APIs that can open a connection from the app, plus the repo's own request helpers. QGCNetworkHelper is left out: it
# holds proxy and URL utilities, and a request still needs one of the entries below
NETWORK_APIS: dict[str, re.Pattern[str]] = {
    "QNetworkAccessManager": re.compile(r"\bQNetworkAccessManager\b"),
    "QNetworkRequest": re.compile(r"\bQNetworkRequest\b"),
    "QRestAccessManager": re.compile(r"\bQRestAccessManager\b"),
    "XMLHttpRequest": re.compile(r"\bXMLHttpRequest\b"),
    "QWebSocket": re.compile(r"\bQWebSocket\b"),
    "QSslSocket": re.compile(r"\bQSslSocket\b"),
    "QTcpSocket": re.compile(r"\bQTcpSocket\b"),
    "QUdpSocket": re.compile(r"\bQUdpSocket\b"),
    "WebView": re.compile(r"\b(?:WebView|WebEngineView|QWebEngine\w*)\b"),
    "HttpURLConnection": re.compile(r"\bHttpURLConnection\b"),
    "okhttp": re.compile(r"\bokhttp"),
    "java.net.URL": re.compile(r"\bjava\.net\.URL\b"),
    "libcurl": re.compile(r"\bcurl_easy_\w+|<curl/curl\.h>"),
    "WinHTTP/WinInet": re.compile(r"(?i)\b(?:winhttp|wininet)\b|\bInternetOpen\w*\b"),
    "QGCNetworkClient": re.compile(r"\bQGCNetworkClient\b"),
    "QGCFileDownload": re.compile(r"\bQGCFileDownload\b"),
    "QGCCachedFileDownload": re.compile(r"\bQGCCachedFileDownload\b"),
}
TITAN_SENDER = "src/TitanAnalytics/TitanAnalytics.cc"
TITAN_CMAKE = "src/TitanAnalytics/CMakeLists.txt"
# TitanAnalytics.cc but not TitanAnalyticsOff.cc
TITAN_SOURCE = re.compile(r"(?<![A-Za-z0-9_])TitanAnalytics\.cc\b")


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
    print(f"scanned {_safe(path.name)}: {total} bytes")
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
    print(f"scanned {_safe(path.name)}: {entries} entries, {libraries} .so, {total} bytes")
    return problems


def source_apis(root: Path) -> tuple[dict[str, list[str]], int]:
    """Return {relative path: network APIs used} for code and QML/JS files under the source dirs, and the count walked."""
    used: dict[str, list[str]] = {}
    walked = 0
    for directory in SOURCE_DIRS:
        top = root / directory
        if not top.is_dir():
            raise ScanError(f"{_safe(directory)}: source directory not found")
        for folder, _, names in os.walk(top):
            for name in names:
                file = Path(folder, name)
                if file.suffix.lower() not in SOURCE_SUFFIXES:
                    continue
                walked += 1
                try:
                    text = file.read_text(encoding="utf-8", errors="replace")
                except OSError as exc:
                    raise ScanError(
                        f"{_safe(str(file))}: cannot read ({exc.strerror or type(exc).__name__})"
                    ) from exc
                apis = [api for api, pattern in NETWORK_APIS.items() if pattern.search(text)]
                if apis:
                    used[file.relative_to(root).as_posix()] = apis
    return used, walked


def read_allowlist(path: Path) -> set[str]:
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        raise ScanError(
            f"{_safe(str(path))}: cannot read ({exc.strerror or type(exc).__name__})"
        ) from exc
    entries = {s for line in lines if (s := line.strip()) and not s.startswith("#")}
    if not entries:
        raise ScanError(f"{_safe(str(path))}: the allowlist is empty")
    return entries


def check_sources(root: Path = REPO_ROOT, allowlist: Path = ALLOWLIST) -> list[str]:
    """Return one error line per unreviewed file, stale list entry, or compiled Titan sender."""
    used, walked = source_apis(root)
    if walked == 0:
        raise ScanError("no source file was found under src/ or android/src/, nothing was checked")
    allowed = read_allowlist(allowlist)
    problems = [
        f"{_safe(name)}: uses {', '.join(apis)} but is not in {allowlist.name}. "
        f"Review what the file sends, update PRIVACY.md, then add it to {allowlist.name}"
        for name, apis in sorted(used.items())
        if name not in allowed
    ]
    problems.extend(
        f"{_safe(name)}: listed in {allowlist.name} but the file is gone or uses no network API. "
        "Remove the entry"
        for name in sorted(allowed - used.keys())
    )
    try:
        cmake = (root / TITAN_CMAKE).read_text(encoding="utf-8", errors="replace")
    except OSError as exc:
        raise ScanError(
            f"{_safe(TITAN_CMAKE)}: cannot read ({exc.strerror or type(exc).__name__})"
        ) from exc
    if TITAN_SOURCE.search(re.sub(r"#.*", "", cmake)):
        problems.append(
            f"{_safe(TITAN_CMAKE)}: lists {_safe(TITAN_SENDER)} as a source, so the analytics sender is built"
        )
    print(f"checked {walked} source files, {len(used)} use a network API, {len(allowed)} reviewed")
    return problems


def scan(path: Path) -> list[str]:
    if not path.is_file():
        raise ScanError(f"{_safe(str(path))}: file not found")
    if path.suffix.lower() == ".apk":
        return scan_apk(path)
    return scan_file(path)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=(__doc__ or "").split("\n", 1)[0])
    parser.add_argument(
        "paths", nargs="*", type=Path, help="executables, libraries or .apk files to scan"
    )
    parser.add_argument(
        "--source",
        action="store_true",
        help="check the source tree against the reviewed network list",
    )
    args = parser.parse_args(argv)
    if not args.paths and not args.source:
        parser.error("give a path to scan, or --source")

    failed = False
    if args.source:
        try:
            problems = check_sources()
        except ScanError as exc:
            print(f"::error::{exc}", file=sys.stderr)
            failed = True
        else:
            for problem in problems:
                print(f"::error::{problem}", file=sys.stderr)
                failed = True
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
