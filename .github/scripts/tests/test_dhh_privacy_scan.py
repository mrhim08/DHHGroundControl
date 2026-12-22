"""Tests for dhh_privacy_scan.py."""

from __future__ import annotations

import zipfile
from typing import TYPE_CHECKING

import dhh_privacy_scan
import pytest
from dhh_privacy_scan import main

if TYPE_CHECKING:
    from pathlib import Path

HOST = b"i." + b"posthog" + b".com"
TOKEN = b"phc" + b"_" + b"aZ09" * 6  # 24 token characters, at least the 20 that count
SHORT_TOKEN = b"phc" + b"_" + b"a" * 19
FILLER = b"-" * 64


def _utf16(data: bytes) -> bytes:
    return data.decode("ascii").encode("utf-16-le")


def _write(path: Path, data: bytes) -> Path:
    path.write_bytes(data)
    return path


def _apk(path: Path, entries: dict[str, bytes], compression: int = zipfile.ZIP_DEFLATED) -> Path:
    with zipfile.ZipFile(path, "w", compression) as archive:
        for name, data in entries.items():
            archive.writestr(name, data)
    return path


CLEAN_APK = {"classes.dex": FILLER, "lib/arm64-v8a/libapp.so": FILLER}

NEEDLES = {
    "host ASCII": HOST,
    "host UTF-16LE": _utf16(HOST),
    "token ASCII": TOKEN,
    "token UTF-16LE": _utf16(TOKEN),
}


class TestPlainFile:
    def test_clean_file_passes(self, tmp_path, capsys):
        path = _write(tmp_path / "app.exe", FILLER + b"posthog" + _utf16(b"posthog") + FILLER)
        assert main([str(path)]) == 0
        assert "scanned app.exe" in capsys.readouterr().out

    @pytest.mark.parametrize("kind", NEEDLES)
    def test_each_needle_fails_and_is_named(self, tmp_path, capsys, kind):
        path = _write(tmp_path / "app.exe", FILLER + NEEDLES[kind] + FILLER)
        assert main([str(path)]) == 1
        err = capsys.readouterr().err
        assert "app.exe" in err
        assert f"contains {kind}" in err

    @pytest.mark.parametrize("kind", NEEDLES)
    def test_message_never_holds_the_match(self, tmp_path, capsys, kind):
        path = _write(tmp_path / "app.exe", NEEDLES[kind])
        assert main([str(path)]) == 1
        captured = capsys.readouterr()
        text = captured.out + captured.err
        assert "phc_" not in text
        assert "aZ09" not in text
        assert HOST.decode() not in text

    @pytest.mark.parametrize("kind", NEEDLES)
    @pytest.mark.parametrize("shift", [-1, 0, 1])
    def test_needle_across_a_chunk_boundary(self, tmp_path, monkeypatch, capsys, kind, shift):
        chunk = 16
        monkeypatch.setattr(dhh_privacy_scan, "CHUNK_BYTES", chunk)
        needle = NEEDLES[kind]
        # Put the middle of the needle on the boundary
        offset = chunk - len(needle) // 2 + shift
        path = _write(tmp_path / "app.exe", b"-" * offset + needle + b"-" * 3 * chunk)
        assert main([str(path)]) == 1
        assert f"contains {kind}" in capsys.readouterr().err

    def test_near_misses_pass(self, tmp_path):
        data = FILLER.join(
            [
                HOST[:-1],
                SHORT_TOKEN,
                _utf16(SHORT_TOKEN),
                b"phc_" + b"a" * 10 + b"-" * 20 + b"a" * 10,
            ]
        )
        assert main([str(_write(tmp_path / "app.exe", data))]) == 0

    def test_longer_token_fails(self, tmp_path):
        assert main([str(_write(tmp_path / "app.exe", TOKEN + b"x" * 40))]) == 1

    def test_missing_file_fails(self, tmp_path, capsys):
        assert main([str(tmp_path / "absent.exe")]) == 1
        assert "file not found" in capsys.readouterr().err

    def test_directory_fails(self, tmp_path):
        assert main([str(tmp_path)]) == 1

    def test_empty_file_fails(self, tmp_path, capsys):
        assert main([str(_write(tmp_path / "app.exe", b""))]) == 1
        assert "empty" in capsys.readouterr().err

    def test_every_path_is_checked(self, tmp_path):
        clean = _write(tmp_path / "clean.exe", FILLER)
        dirty = _write(tmp_path / "dirty.exe", HOST)
        assert main([str(dirty), str(clean)]) == 1
        assert main([str(clean), str(dirty)]) == 1
        assert main([str(clean), str(tmp_path / "absent.exe")]) == 1

    def test_no_path_is_a_usage_error(self):
        with pytest.raises(SystemExit) as exc:
            main([])
        assert exc.value.code == 2


class TestApk:
    def test_clean_apk_passes(self, tmp_path, capsys):
        assert main([str(_apk(tmp_path / "a.apk", CLEAN_APK))]) == 0
        assert "1 .so" in capsys.readouterr().out

    @pytest.mark.parametrize("compression", [zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED])
    @pytest.mark.parametrize("kind", NEEDLES)
    def test_needle_inside_an_entry_fails_and_names_it(self, tmp_path, capsys, kind, compression):
        entries = {**CLEAN_APK, "lib/arm64-v8a/libsender.so": FILLER + NEEDLES[kind] + FILLER}
        assert main([str(_apk(tmp_path / "a.apk", entries, compression))]) == 1
        err = capsys.readouterr().err
        assert "a.apk" in err
        assert "lib/arm64-v8a/libsender.so" in err
        assert f"contains {kind}" in err
        assert "libapp.so" not in err

    def test_deflated_entry_does_not_show_the_needle_in_the_raw_zip(self, tmp_path):
        data = (b"abcdefgh" * 4000) + HOST + (b"ijklmnop" * 4000)
        path = _apk(tmp_path / "a.apk", {**CLEAN_APK, "assets/blob.bin": data})
        assert HOST not in path.read_bytes()
        assert main([str(path)]) == 1

    def test_needle_in_a_non_library_entry_fails(self, tmp_path, capsys):
        entries = {**CLEAN_APK, "classes.dex": FILLER + TOKEN}
        assert main([str(_apk(tmp_path / "a.apk", entries))]) == 1
        assert "classes.dex" in capsys.readouterr().err

    def test_needle_across_a_chunk_boundary_in_an_entry(self, tmp_path, monkeypatch):
        monkeypatch.setattr(dhh_privacy_scan, "CHUNK_BYTES", 16)
        data = b"-" * (16 - len(TOKEN) // 2) + TOKEN + b"-" * 64
        assert main([str(_apk(tmp_path / "a.apk", {**CLEAN_APK, "assets/x": data}))]) == 1

    def test_apk_without_a_library_fails(self, tmp_path, capsys):
        assert main([str(_apk(tmp_path / "a.apk", {"classes.dex": FILLER}))]) == 1
        assert "no .so" in capsys.readouterr().err

    def test_apk_with_only_directories_fails(self, tmp_path):
        with zipfile.ZipFile(tmp_path / "a.apk", "w") as archive:
            archive.writestr("lib/", b"")
        assert main([str(tmp_path / "a.apk")]) == 1

    def test_empty_zip_fails(self, tmp_path):
        with zipfile.ZipFile(tmp_path / "a.apk", "w"):
            pass
        assert main([str(tmp_path / "a.apk")]) == 1

    def test_empty_apk_file_fails(self, tmp_path):
        assert main([str(_write(tmp_path / "a.apk", b""))]) == 1

    def test_missing_apk_fails(self, tmp_path):
        assert main([str(tmp_path / "absent.apk")]) == 1

    def test_not_a_zip_fails(self, tmp_path, capsys):
        assert main([str(_write(tmp_path / "a.apk", HOST))]) == 1
        assert "cannot read as a zip" in capsys.readouterr().err

    def test_extension_is_case_insensitive(self, tmp_path):
        assert main([str(_apk(tmp_path / "a.APK", {"classes.dex": FILLER}))]) == 1

    def test_corrupt_entry_fails(self, tmp_path, capsys):
        path = _apk(tmp_path / "a.apk", {**CLEAN_APK, "assets/blob.bin": bytes(range(256)) * 64})
        raw = bytearray(path.read_bytes())
        at = raw.index(b"assets/blob.bin") + len(b"assets/blob.bin") + 20
        raw[at] ^= 0xFF
        path.write_bytes(bytes(raw))
        assert main([str(path)]) == 1
        assert "assets/blob.bin" in capsys.readouterr().err

    def test_entry_name_cannot_inject_a_workflow_command(self, tmp_path, capsys):
        entries = {**CLEAN_APK, "lib/x\n::notice::hi.so": HOST}
        assert main([str(_apk(tmp_path / "a.apk", entries))]) == 1
        assert "\n::notice::" not in capsys.readouterr().err
