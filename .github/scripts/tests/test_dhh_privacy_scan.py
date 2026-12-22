"""Tests for dhh_privacy_scan.py."""

from __future__ import annotations

import sys
import zipfile
from pathlib import Path

import dhh_privacy_scan
import pytest
from dhh_privacy_scan import main

HOST = b"posthog" + b".com"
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
        assert "scanned 'app.exe'" in capsys.readouterr().out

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

    @pytest.mark.parametrize("prefix", [b"i.", b"us.i.", b"eu.", b"app.", b"https://"])
    def test_any_subdomain_of_the_host_fails(self, tmp_path, prefix):
        assert main([str(_write(tmp_path / "app.exe", FILLER + prefix + HOST + FILLER))]) == 1

    def test_titan_sender_source_is_still_flagged(self, tmp_path, capsys):
        """Positive control: the sender's own bytes carry the host and the token."""
        sender = dhh_privacy_scan.REPO_ROOT / dhh_privacy_scan.TITAN_SENDER
        path = _write(tmp_path / "app.exe", sender.read_bytes())
        assert main([str(path)]) == 1
        err = capsys.readouterr().err
        assert "contains host ASCII" in err
        assert "contains token ASCII" in err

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


REAL_CMAKE = (dhh_privacy_scan.REPO_ROOT / dhh_privacy_scan.TITAN_CMAKE).read_text(encoding="utf-8")


UPDATER_CMAKE = "src/TitanUpdater/CMakeLists.txt"
DHH_REPO = "mrhim08/DHHGroundControl"
TITAN_REPO = "Titan-Dynamics/TitanGroundControl"


def _updater(repo: str) -> str:
    return (
        f'set(DHH_UPDATE_REPOSITORY "{repo}" CACHE STRING "GitHub repository updates come from")\n'
    )


def _tree(
    tmp_path: Path,
    files: dict[str, str],
    allowed: list[str],
    cmake: str | None = REAL_CMAKE,
    updater: str | None = _updater(DHH_REPO),
):
    """Build a small source tree and allowlist; return (root, allowlist). None leaves a file out."""
    files = {**files}
    if cmake is not None:
        files[dhh_privacy_scan.TITAN_CMAKE] = cmake
    if updater is not None:
        files[UPDATER_CMAKE] = updater
    for name, text in files.items():
        (tmp_path / name).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / name).write_text(text, encoding="utf-8")
    (tmp_path / "android/src").mkdir(parents=True, exist_ok=True)
    allowlist = tmp_path / "allow.txt"
    allowlist.write_text("# reviewed\n" + "\n".join(allowed) + "\n", encoding="utf-8")
    return tmp_path, allowlist


SENDER = "src/Net/Sender.cc"
API_SAMPLES = {
    "QNetworkAccessManager": "QNetworkAccessManager m;",
    "QNetworkRequest": "QNetworkRequest r;",
    "QRestAccessManager": "QRestAccessManager m;",
    "XMLHttpRequest": "var r = new XMLHttpRequest;",
    "QWebSocket": "QWebSocket s;",
    "QSslSocket": "QSslSocket s;",
    "QTcpSocket": "QTcpSocket s;",
    "QUdpSocket": "QUdpSocket s;",
    "WebView": "WebEngineView { }",
    "HttpURLConnection": "HttpURLConnection c = null;",
    "okhttp": "import okhttp3.OkHttpClient; // okhttp3",
    "java.net": "java.net.Socket s;",
    "libcurl": "curl_easy_init();",
    "WinHTTP/WinInet": "#include <WinHttp.h>",
    "QGCNetworkClient": "QGCNetworkClient c;",
    "QGCFileDownload": "QGCFileDownload d;",
    "QGCCachedFileDownload": "QGCCachedFileDownload d;",
    "WebSocket (QML)": "WebSocket { url: u }",
    "QDnsLookup": "QDnsLookup d;",
    "QHostInfo": "QHostInfo::lookupHost(h, this, s);",
    "QOAuth": "QOAuth2AuthorizationCodeFlow f;",
    "QMqtt": "QMqttClient c;",
    "QGrpc": "QGrpcHttp2Channel c;",
    "QTcpServer": "QTcpServer s;",
    "QHttpServer": "QHttpServer s;",
    "android.net.http": "import android.net.http.HttpResponseCache;",
    "DownloadManager": "DownloadManager m = null;",
    "MediaPlayer": "QMediaPlayer p;",
    "GStreamer network element": 'gst_element_factory_make("udpsrc", "s");',
    "QBluetooth": "QBluetoothSocket s;",
    "UdpForwarder": "UdpForwarder f;",
    "raw socket header": "#include <sys/socket.h>",
    "crash or analytics SDK": "import io.sentry.Sentry;",
}

# Further spellings that must match, and near misses that must not, per pattern
GST_ELEMENTS = [
    *("rtspsrc", "udpsrc", "udpsink", "tcpclientsrc", "tcpclientsink", "souphttpsrc"),
    *("curlhttpsrc", "uridecodebin", "uridecodebin3", "playbin", "playbin3", "webrtcbin"),
    *("rtspclientsink", "srtsrc", "srtsink", "rtmpsrc", "rtmpsink"),
]
RAW_HEADERS = ["winsock2.h", "ws2tcpip.h", "sys/socket.h", "netinet/in.h", "arpa/inet.h"]
RAW_HEADERS += ["netdb.h", "WinSock2.h"]
MATCHES = {
    "WebSocket (QML)": ["WebSocket {", "WebSocket{", "import QtWebSockets 1.1"],
    "QOAuth": ["QOAuth1 a;", "QOAuthHttpServerReplyHandler h;"],
    "MediaPlayer": ["MediaPlayer { source: s }", "QMediaPlayer *p;"],
    "java.net": ["java.net.URL u;", "java.net.HttpURLConnection c;", "import java.net.*;"],
    "GStreamer network element": [
        *(f'"{element}"' for element in GST_ELEMENTS),
        '"udpsrc port=5600 ! application/x-rtp"',
        'QStringLiteral("%1 ! udpsink host=%2")',
    ],
    "raw socket header": [f"#include <{header}>" for header in RAW_HEADERS],
    "crash or analytics SDK": [
        "import com.google.firebase.crashlytics.FirebaseCrashlytics;",
        "#include <client/crashpad_client.h>",
        '"breakpad"',
        "Sentry.init();",
        "import com.mixpanel.android.mpmetrics.MixpanelAPI;",
        "Countly.sharedInstance();",
        "Matomo m;",
        "com.amplitude.Amplitude",
        "AmplitudeClient c;",
    ],
}
NEAR_MISSES = {
    "WebSocket (QML)": ["WebSocketHelper { }", "property string webSocketUrl", "import QtWebView"],
    "QHostInfo": ["QBluetoothHostInfo info;", "QHostInfoCache c;", "MyQHostInfo i;"],
    "QOAuth": ["QAuthenticator a;", "OAuthToken t;"],
    "QMqtt": ["MyQMqtt q;", "an MQTT client"],
    "QGrpc": ["gRPC", "XQGrpc g;"],
    "QTcpServer": ["QTcpServerHelper s;", "QSslServer s;"],
    "QHttpServer": ["QHttpSomething s;", "MyQHttpServer s;"],
    "java.net": ["java.network.x", "myjava.net.x", "javanet"],
    "android.net.http": ["import android.net.Uri;", "android.net.httpx"],
    "DownloadManager": ["QGCDownloadManager d;", "FirmwareDownloadManagerX x;"],
    "MediaPlayer": ["AudioMediaPlayer { }", "mediaPlayer.stop()", "QMediaPlayerHelper h;"],
    "GStreamer network element": [
        "// the udpsrc element",
        '"rtpjitterbuffer"',
        '"udpsrcfoo"',
        "if (!playbin) {",
        '"playbin-like"',
        '"uridecodebin3x"',
        "int udpsink = 0;",
    ],
    "QBluetooth": ["Bluetooth link", "XQBluetoothUuid u;"],
    "UdpForwarder": ["UdpForwarderMock m;", "MyUdpForwarder m;"],
    "raw socket header": [
        "<sys/socketvar.h>",
        "// sys/socket.h",
        "<QtNetwork/QHostAddress>",
        "#include <netinet/tcp.h>",
    ],
    "crash or analytics SDK": [
        "double amplitude = 1;",
        "easing.amplitude: 3.0",
        "sentryless",
        "int countlyx;",
    ],
}


class TestSourceCheck:
    def test_real_tree_passes(self, capsys):
        assert main(["--source"]) == 0
        assert "reviewed" in capsys.readouterr().out

    def test_no_argument_is_a_usage_error(self):
        with pytest.raises(SystemExit) as exc:
            main([])
        assert exc.value.code == 2

    def test_every_api_has_a_sample(self):
        assert set(API_SAMPLES) == set(dhh_privacy_scan.NETWORK_APIS)

    @pytest.mark.parametrize(
        ("api", "text"), [(api, text) for api, texts in MATCHES.items() for text in texts]
    )
    def test_further_spellings_match(self, api, text):
        assert dhh_privacy_scan.NETWORK_APIS[api].search(text)

    @pytest.mark.parametrize(
        ("api", "text"), [(api, text) for api, texts in NEAR_MISSES.items() for text in texts]
    )
    def test_near_misses_do_not_match(self, api, text):
        assert not dhh_privacy_scan.NETWORK_APIS[api].search(text)

    def test_reviewed_file_passes(self, tmp_path):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER])
        assert dhh_privacy_scan.check_sources(root, allow) == []

    @pytest.mark.parametrize("api", API_SAMPLES)
    def test_new_file_using_an_api_fails_and_names_it(self, tmp_path, api):
        files = {SENDER: "QNetworkRequest r;", "src/New/Other.cc": API_SAMPLES[api]}
        root, allow = _tree(tmp_path, files, [SENDER])
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert "src/New/Other.cc" in problems[0]
        assert api in problems[0]
        assert "PRIVACY.md" in problems[0]

    @pytest.mark.parametrize(
        "name", ["src/a/Page.qml", "android/src/org/App.java", "src/a/x.js", "src/a/y.h"]
    )
    def test_qml_js_java_and_headers_are_walked(self, tmp_path, name):
        files = {SENDER: "QNetworkRequest r;", name: "XMLHttpRequest QNetworkRequest"}
        root, allow = _tree(tmp_path, files, [SENDER])
        assert name in dhh_privacy_scan.check_sources(root, allow)[0]

    def test_unrelated_file_types_are_ignored(self, tmp_path):
        files = {SENDER: "QNetworkRequest r;", "src/a/notes.txt": "QNetworkRequest"}
        root, allow = _tree(tmp_path, files, [SENDER])
        assert dhh_privacy_scan.check_sources(root, allow) == []

    def test_entry_for_a_missing_file_fails(self, tmp_path):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER, "src/Gone.cc"])
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert "src/Gone.cc" in problems[0]

    def test_entry_for_a_file_that_no_longer_matches_fails(self, tmp_path):
        files = {SENDER: "QNetworkRequest r;", "src/Quiet.cc": "int x;"}
        root, allow = _tree(tmp_path, files, [SENDER, "src/Quiet.cc"])
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert "src/Quiet.cc" in problems[0]

    def test_empty_allowlist_fails(self, tmp_path, capsys):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [])
        with pytest.raises(dhh_privacy_scan.ScanError, match="empty"):
            dhh_privacy_scan.check_sources(root, allow)

    def test_no_source_file_fails(self, tmp_path):
        root, allow = _tree(tmp_path, {}, [SENDER])
        with pytest.raises(dhh_privacy_scan.ScanError, match="nothing was checked"):
            dhh_privacy_scan.check_sources(root, allow)

    def test_missing_source_dir_fails(self, tmp_path):
        with pytest.raises(dhh_privacy_scan.ScanError, match="not found"):
            dhh_privacy_scan.check_sources(tmp_path, tmp_path / "allow.txt")

    @pytest.mark.skipif(sys.platform == "win32", reason="Windows file names cannot hold a newline")
    def test_file_name_cannot_inject_a_workflow_command(self, tmp_path):
        files = {SENDER: "QNetworkRequest r;", "src/x\n::notice::hi.cc": "QNetworkRequest r;"}
        root, allow = _tree(tmp_path, files, [SENDER])
        assert "\n::notice::" not in dhh_privacy_scan.check_sources(root, allow)[0]

    def test_real_cmake_passes_and_off_file_does_not_match(self, tmp_path):
        assert "TitanAnalyticsOff.cc" in REAL_CMAKE
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER])
        assert dhh_privacy_scan.check_sources(root, allow) == []

    @pytest.mark.parametrize(
        "line",
        [
            "TitanAnalytics.cc",
            "${CMAKE_SOURCE_DIR}/src/TitanAnalytics/TitanAnalytics.cc",
            '"TitanAnalytics.cc"',
        ],
    )
    def test_titan_sender_added_back_to_cmake_fails(self, tmp_path, line):
        cmake = REAL_CMAKE.replace(
            "        TitanAnalytics.h\n", f"        {line}\n        TitanAnalytics.h\n"
        )
        assert cmake != REAL_CMAKE
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], cmake)
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert "TitanAnalytics.cc" in problems[0]

    def test_titan_sender_named_only_in_a_comment_passes(self, tmp_path):
        cmake = REAL_CMAKE + "# TitanAnalytics.cc stays unbuilt\n"
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], cmake)
        assert dhh_privacy_scan.check_sources(root, allow) == []

    def test_allowlist_is_sorted_and_lists_the_titan_sender(self):
        entries = [
            s
            for line in dhh_privacy_scan.ALLOWLIST.read_text(encoding="utf-8").splitlines()
            if (s := line.strip()) and not s.startswith("#")
        ]
        assert entries == sorted(entries)
        assert len(entries) == len(set(entries))
        assert dhh_privacy_scan.TITAN_SENDER in entries


def _cmake_problems(tmp_path: Path, files: dict[str, str]) -> list[str]:
    root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;", **files}, [SENDER])
    return dhh_privacy_scan.check_sources(root, allow)


def _update_problems(root: Path, allow: Path) -> list[str]:
    """The update-repository errors only; a Titan address in the same file is another error."""
    problems = dhh_privacy_scan.check_sources(root, allow)
    return [p for p in problems if "DHH_UPDATE_REPOSITORY" in p]


class TestUpdateDefault:
    def test_dhh_default_passes(self, tmp_path):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER])
        assert dhh_privacy_scan.check_sources(root, allow) == []

    def test_titan_default_fails_and_says_what_to_do(self, tmp_path):
        root, allow = _tree(
            tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=_updater(TITAN_REPO)
        )
        problems = _update_problems(root, allow)
        assert len(problems) == 1
        assert UPDATER_CMAKE in problems[0]
        assert TITAN_REPO in problems[0]
        assert DHH_REPO in problems[0]

    def test_other_default_fails(self, tmp_path):
        root, allow = _tree(
            tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=_updater("a/b")
        )
        assert len(dhh_privacy_scan.check_sources(root, allow)) == 1

    @pytest.mark.parametrize(
        "text",
        [
            "project(x)\n",
            "",
            f'# set(DHH_UPDATE_REPOSITORY "{DHH_REPO}" CACHE STRING "x")\n',
            f'option(DHH_UPDATE_REPOSITORY "{DHH_REPO}")\n',
        ],
    )
    def test_no_set_line_fails(self, tmp_path, text):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=text)
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert "DHH_UPDATE_REPOSITORY" in problems[0]

    def test_titan_default_after_a_comment_with_the_dhh_one_fails(self, tmp_path):
        comment = f'# set(DHH_UPDATE_REPOSITORY "{DHH_REPO}" CACHE STRING "x")\n'
        root, allow = _tree(
            tmp_path,
            {SENDER: "QNetworkRequest r;"},
            [SENDER],
            updater=comment + _updater(TITAN_REPO),
        )
        assert len(_update_problems(root, allow)) == 1

    def test_two_set_lines_one_of_them_titan_fails(self, tmp_path):
        text = _updater(DHH_REPO) + _updater(TITAN_REPO)
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=text)
        assert len(_update_problems(root, allow)) == 1

    def test_trailing_comment_and_other_case_of_set_pass(self, tmp_path):
        text = f'SET( DHH_UPDATE_REPOSITORY "{DHH_REPO}" CACHE STRING "x") # updates\n'
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=text)
        assert dhh_privacy_scan.check_sources(root, allow) == []

    def test_missing_file_is_an_error(self, tmp_path):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=None)
        with pytest.raises(dhh_privacy_scan.ScanError, match="cannot read"):
            dhh_privacy_scan.check_sources(root, allow)

    def test_main_reports_it_and_exits_1(self, tmp_path, monkeypatch, capsys):
        root, allow = _tree(
            tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=_updater(TITAN_REPO)
        )
        check = dhh_privacy_scan.check_sources
        monkeypatch.setattr(dhh_privacy_scan, "check_sources", lambda: check(root, allow))
        assert main(["--source"]) == 1
        assert "::error::" in capsys.readouterr().err

    @pytest.mark.parametrize(
        "line",
        [
            'set(DHH_UPDATE_REPOSITORY "a/b")',
            "set(DHH_UPDATE_REPOSITORY a/b)",
            'SET( DHH_UPDATE_REPOSITORY "a/b" CACHE STRING "x" FORCE)',
            'Set(DHH_UPDATE_REPOSITORY "a/b" PARENT_SCOPE)',
            'set(\n    DHH_UPDATE_REPOSITORY\n    "a/b"\n    CACHE STRING "x")',
            'set(DHH_UPDATE_REPOSITORY "" CACHE STRING "x")',
            'set(DHH_UPDATE_REPOSITORY "${OTHER}")',
        ],
    )
    @pytest.mark.parametrize(
        "name", ["CMakeLists.txt", "src/Deep/Part.cmake", "test/CMakeLists.txt"]
    )
    def test_other_value_set_in_any_cmake_file_fails_and_names_it(self, tmp_path, name, line):
        problems = _cmake_problems(tmp_path, {name: line + "\n"})
        assert len(problems) == 1
        assert name in problems[0]
        assert "DHH_UPDATE_REPOSITORY" in problems[0]

    def test_titan_value_set_without_cache_in_the_root_file_fails(self, tmp_path):
        text = f'set(DHH_UPDATE_REPOSITORY "{TITAN_REPO}")\n'
        problems = _cmake_problems(tmp_path, {"CMakeLists.txt": text})
        assert any("CMakeLists.txt" in p and "DHH_UPDATE_REPOSITORY" in p for p in problems)

    @pytest.mark.parametrize(
        "line",
        [
            f'set(DHH_UPDATE_REPOSITORY "{DHH_REPO}" PARENT_SCOPE)',
            f"SET(DHH_UPDATE_REPOSITORY {DHH_REPO})",
            '# set(DHH_UPDATE_REPOSITORY "a/b")',
            'set(OTHER_DHH_UPDATE_REPOSITORY "a/b")',
            'unset(DHH_UPDATE_REPOSITORY "a/b")',
            'message("${DHH_UPDATE_REPOSITORY}")',
        ],
    )
    def test_same_value_or_other_commands_elsewhere_pass(self, tmp_path, line):
        assert _cmake_problems(tmp_path, {"cmake/Other.cmake": line + "\n"}) == []

    def test_default_without_cache_in_the_updater_file_fails_once(self, tmp_path):
        text = f'set(DHH_UPDATE_REPOSITORY "{DHH_REPO}")\n'
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=text)
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert UPDATER_CMAKE in problems[0]

    def test_other_value_without_cache_in_the_updater_file_fails_once(self, tmp_path):
        text = _updater(DHH_REPO) + 'set(DHH_UPDATE_REPOSITORY "a/b" PARENT_SCOPE)\n'
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], updater=text)
        problems = dhh_privacy_scan.check_sources(root, allow)
        assert len(problems) == 1
        assert UPDATER_CMAKE in problems[0]


class TestCmakeFiles:
    @pytest.mark.parametrize(
        "name",
        [
            "src/CMakeLists.txt",
            "CMakeLists.txt",
            "cmake/Sender.cmake",
            "src/Deep/Er/Part.cmake",
            "test/CMakeLists.txt",
            "android/CMakeLists.txt",
            "custom-example/CMakeLists.txt",
            "tools/helper.cmake",
            "deploy/CMakeLists.txt",
            "Local.cmake",
        ],
    )
    def test_sender_in_any_cmake_file_fails_and_names_it(self, tmp_path, name):
        text = "target_sources(x PRIVATE TitanAnalytics.cc)\n"
        problems = _cmake_problems(tmp_path, {name: text})
        assert len(problems) == 1
        assert name in problems[0]
        assert "TitanAnalytics.cc" in problems[0]

    def test_comment_only_passes(self, tmp_path):
        text = "# TitanAnalytics.cc stays unbuilt\ntarget_sources(x PRIVATE a.cc) # not TitanAnalytics.cc\n"
        assert _cmake_problems(tmp_path, {"src/CMakeLists.txt": text}) == []

    def test_off_file_only_passes(self, tmp_path):
        text = "target_sources(x PRIVATE src/DhhPrivacy/TitanAnalyticsOff.cc)\n"
        assert _cmake_problems(tmp_path, {"src/CMakeLists.txt": text}) == []

    @pytest.mark.parametrize(
        "name",
        [
            "build/CMakeLists.txt",
            "build-dhh/CMakeFiles/x.cmake",
            "build-dhh-rel/CMakeLists.txt",
            ".dhh-work/x/CMakeLists.txt",
            ".claude/CMakeLists.txt",
            "deploy-dhh/CMakeLists.txt",
            "docs/CMakeLists.txt",
            "tools/.venv/Lib/site-packages/x/CMakeLists.txt",
            "src/node_modules/x/a.cmake",
        ],
    )
    def test_local_build_and_virtualenv_directories_are_skipped(self, tmp_path, name):
        text = "target_sources(x PRIVATE TitanAnalytics.cc)\n"
        assert _cmake_problems(tmp_path, {name: text}) == []

    @pytest.mark.parametrize("name", ["src/notes.txt", "src/a/Part.cmake.in", "README.md"])
    def test_other_file_types_are_ignored(self, tmp_path, name):
        assert _cmake_problems(tmp_path, {name: "TitanAnalytics.cc\n"}) == []

    def test_every_file_with_the_sender_is_named(self, tmp_path):
        line = "TitanAnalytics.cc\n"
        problems = _cmake_problems(tmp_path, {"src/CMakeLists.txt": line, "cmake/a.cmake": line})
        assert len(problems) == 2

    def test_missing_titan_cmake_is_an_error(self, tmp_path):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER], cmake=None)
        with pytest.raises(dhh_privacy_scan.ScanError, match="cannot read"):
            dhh_privacy_scan.check_sources(root, allow)

    def test_summary_counts_the_cmake_files(self, tmp_path, capsys):
        root, allow = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER])
        dhh_privacy_scan.check_sources(root, allow)
        assert "2 CMake files" in capsys.readouterr().out


def _deny_folder(monkeypatch, folder_name: str) -> None:
    """Make os.walk report a permission error for the folder with this name, as an unreadable folder does."""
    real_walk = dhh_privacy_scan.os.walk

    def walk(top, *args, **kwargs):
        if Path(top).name == folder_name:
            if kwargs.get("onerror"):
                kwargs["onerror"](PermissionError(13, "Permission denied", str(top)))
            return iter(())
        return real_walk(top, *args, **kwargs)

    monkeypatch.setattr(dhh_privacy_scan.os, "walk", walk)


class TestUnreadableFolders:
    def test_unreadable_source_folder_fails(self, tmp_path, monkeypatch):
        files = {SENDER: "QNetworkRequest r;", "src/Locked/a.cc": "int x;"}
        root, _ = _tree(tmp_path, files, [SENDER])
        _deny_folder(monkeypatch, "src")
        with pytest.raises(dhh_privacy_scan.ScanError, match="Permission denied"):
            dhh_privacy_scan.source_apis(root)

    def test_unreadable_cmake_folder_fails(self, tmp_path, monkeypatch):
        files = {SENDER: "QNetworkRequest r;", "src/Locked/a.cc": "int x;"}
        root, _ = _tree(tmp_path, files, [SENDER])
        _deny_folder(monkeypatch, "src")
        with pytest.raises(dhh_privacy_scan.ScanError, match="Permission denied"):
            dhh_privacy_scan.cmake_files(root)

    def test_missing_cmake_folders_are_skipped(self, tmp_path):
        root, _ = _tree(tmp_path, {SENDER: "QNetworkRequest r;"}, [SENDER])
        assert not (root / "test").exists()
        assert dhh_privacy_scan.cmake_files(root) == [
            "src/TitanAnalytics/CMakeLists.txt",
            "src/TitanUpdater/CMakeLists.txt",
        ]


class TestErrorsAreKept:
    def test_found_problems_are_printed_before_a_scan_error(self, tmp_path, monkeypatch, capsys):
        files = {SENDER: "QNetworkRequest r;", "src/New/Other.cc": "QTcpSocket s;"}
        root, allow = _tree(tmp_path, files, [SENDER], cmake=None)
        check = dhh_privacy_scan.check_sources
        monkeypatch.setattr(dhh_privacy_scan, "check_sources", lambda: check(root, allow))
        assert main(["--source"]) == 1
        err = capsys.readouterr().err
        assert "src/New/Other.cc" in err
        assert "src/TitanAnalytics/CMakeLists.txt" in err
        assert err.index("src/New/Other.cc") < err.index("src/TitanAnalytics/CMakeLists.txt")


class TestTitanAddress:
    @pytest.mark.parametrize("text", ["Titan-Dynamics/Foo", "titandynamics.com", "TITAN-DYNAMICS"])
    def test_unknown_source_file_with_the_address_fails_and_says_what_to_do(self, tmp_path, text):
        problems = _cmake_problems(tmp_path, {"src/New/Other.cc": f'const char *a = "{text}";'})
        assert len(problems) == 1
        assert "src/New/Other.cc" in problems[0]
        assert "1" in problems[0]
        assert "PRIVACY.md" in problems[0]

    def test_updater_constant_kept_in_a_sync_fails(self, tmp_path):
        text = f'static constexpr auto kRepository = "{TITAN_REPO}";\n'
        problems = _cmake_problems(tmp_path, {"src/TitanUpdater/TitanUpdater.cc": text})
        assert len(problems) == 1
        assert "src/TitanUpdater/TitanUpdater.cc" in problems[0]

    @pytest.mark.parametrize("name", ["src/a/Page.qml", "android/src/org/App.java", "src/a/x.h"])
    def test_other_source_types_are_counted(self, tmp_path, name):
        problems = _cmake_problems(tmp_path, {name: "Titan-Dynamics"})
        assert len(problems) == 1
        assert name in problems[0]

    def test_other_file_types_are_ignored(self, tmp_path):
        assert _cmake_problems(tmp_path, {"src/a/notes.txt": "Titan-Dynamics"}) == []

    @pytest.mark.parametrize(
        ("name", "count"),
        [
            ("src/API/QGCCorePlugin.h", 2),
            ("src/Utilities/Platform/UpdateRepository.cc", 1),
            ("cmake/CustomOptions.cmake", 1),
        ],
    )
    def test_known_file_with_its_known_count_passes(self, tmp_path, name, count):
        assert dhh_privacy_scan.TITAN_ADDRESSES[name] == count
        assert _cmake_problems(tmp_path, {name: "Titan-Dynamics\n" * count}) == []

    @pytest.mark.parametrize("count", [0, 1, 3])
    def test_known_file_with_another_count_fails_with_both_numbers(self, tmp_path, count):
        name = "src/API/QGCCorePlugin.h"
        problems = _cmake_problems(tmp_path, {name: "Titan-Dynamics\n" * count + "int x;"})
        assert len(problems) == 1
        assert name in problems[0]
        assert f"{count} " in problems[0]
        assert "2" in problems[0]

    def test_table_is_exactly_the_known_files(self):
        assert set(dhh_privacy_scan.TITAN_ADDRESSES) == {
            "src/API/QGCCorePlugin.h",
            "src/Utilities/Platform/UpdateRepository.cc",
            "cmake/CustomOptions.cmake",
        }

    @pytest.mark.parametrize(
        "name", ["src/Deep/Part.cmake", "CMakeLists.txt", "src/New/CMakeLists.txt"]
    )
    def test_unknown_cmake_file_with_the_address_fails(self, tmp_path, name):
        problems = _cmake_problems(tmp_path, {name: 'set(X "Titan-Dynamics")\n'})
        assert len(problems) == 1
        assert name in problems[0]

    def test_address_in_a_cmake_comment_counts_too(self, tmp_path):
        problems = _cmake_problems(
            tmp_path, {"cmake/Other.cmake": "# forked from Titan-Dynamics\n"}
        )
        assert len(problems) == 1
        assert "cmake/Other.cmake" in problems[0]

    def test_address_after_a_hash_in_a_cmake_string_counts(self, tmp_path):
        text = 'set(U "https://x/#Titan-Dynamics")\n'
        assert len(_cmake_problems(tmp_path, {"cmake/Other.cmake": text})) == 1
