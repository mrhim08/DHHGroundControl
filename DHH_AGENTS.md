# DHH_AGENTS.md

Hướng dẫn cho agent làm việc trên DHHGroundControl, fork của TitanGroundControl thuộc chương trình DHH RC Lab.

## Mục đích và thứ tự đọc

Đọc theo thứ tự `AGENTS.md` -> `TITAN_AGENTS.md` -> `DHH_AGENTS.md`. Ba file bổ sung nhau. Khi mâu thuẫn ở phần liên quan đến DHH (remote, sync, phát hành, thương hiệu, AI, an toàn, dữ liệu gửi ra ngoài), `DHH_AGENTS.md` thắng. Phần còn lại theo hai file kia.

Tài liệu chương trình nằm ngoài repo, ở thư mục `_program` cạnh thư mục dự án: `README.md`, `PROJECTS.md`, `UPSTREAM_REGISTRY.md`, `BLOCKERS.md`, `MASTER_ROADMAP.md`, `LICENSE_REGISTER.md`. Agent của dự án đọc được nhưng không sửa `_program`.

## Mục tiêu dự án

DHHGroundControl là trạm điều khiển mặt đất (GCS) đa nền tảng (Windows, Linux, macOS, Android) của DHH, dựa trên QGroundControl qua TitanGroundControl. Chuỗi fork: `DHHGroundControl` <- `TitanGroundControl` (Titan-Dynamics) <- `QGroundControl` (mavlink).

## Định vị so với công cụ khác

- Planner riêng (công cụ lập kế hoạch và mô phỏng khác của người dùng) là bản Mission Planner của DHH (kế thừa TitanPlanner, .NET, chỉ Windows). Đây là sản phẩm chính hiện tại.
- DHHGroundControl đi sau Planner riêng trong lộ trình.
- Phân vai chức năng chi tiết giữa hai sản phẩm chưa chốt (xem Câu hỏi mở). Không tự quyết tính năng nào thuộc sản phẩm nào.

## Trạng thái và lộ trình

Nguồn: `_program/MASTER_ROADMAP.md:14`.

| Pha | Nội dung | Trạng thái |
|---|---|---|
| P1 | Clone, baseline, khảo sát | Đang làm |
| P2 | Cài toolchain, build | Bị chặn bởi blocker D3 |
| P3 | Nhận diện thương hiệu, rebrand, khóa AI | Chưa làm |
| P4 | Phát hành (cần license rõ và AI đã khóa) | Chưa làm |

Blocker mở: D3 (toolchain), D5 (bộ nhận diện Rev01 đã áp ở mục 9 của `CHANGES.md`; còn mở là tên, package chính thức và thời điểm rebrand), T1 (DHH AI ra được lệnh bay). Chi tiết ở `_program/BLOCKERS.md`.

Tiến độ công việc trong repo này (các "Phase" của phiên làm việc, khác với bảng pha chương trình ở trên):

- Phase 4 (tách thư mục dữ liệu): đã làm và đã kiểm bằng chạy thật ở chế độ test; xem mục "Dữ liệu cục bộ và cô lập". Đường dẫn chế độ thường của Phase 4 ghi thiếu hậu tố " Daily", đã sửa ở Phase 5a.
- Phase 5 (5a chế độ thường và 5b MockLink, 2026-12-11): đã chạy thật, các kiểm tra cô lập đạt, một số mục đạt có điều kiện; xem mục "Dữ liệu cục bộ và cô lập". Chờ duyệt.
- Phase 7 (đã phát hành v2.0.2): PR #2 (https://github.com/mrhim08/DHHGroundControl/pull/2, vào `master`, đã merge); bản Release Daily cho hiện trường (đã build, cài và chạy thử không có xe, 2026-12-12); Usage Tips của AI chuyển sang câu hỏi chỉ đọc. Xem mục "Bản Release cho hiện trường".
- Phase 8 (đã phát hành v2.0.2, v2.0.3 và v2.0.4): updater của DHH trỏ repo DHH và chặn tải khi link hoặc digest sai; workflow phát hành chạy tay `.github/workflows/dhh-release.yml` (Windows AMD64 NSIS và Android arm64). Xem mục "Phát hành và cập nhật".
- v2.0.5 (đã phát hành 2026-12-17, PR #10): logo toolbar nhỏ lại, system id của MockLink quay vòng, cập nhật npm lockfile, thêm `CODE_SIGNING.md` và `PRIVACY.md`. Xem mục 14 của `CHANGES.md`.
- v2.0.6 (đã phát hành 2026-12-18, PR #12 và PR #13): bỏ email khỏi User-Agent ADS-B, tắt `allowBackup` trên Android, key AI chuyển vào kho khóa của hệ điều hành, thay model Claude đã ngừng. Xem mục 15 của `CHANGES.md`.
- v2.1.0 (đã phát hành 2026-12-18, build từ commit `c221a9480` của `master`, asset `DHHGroundControl-installer-AMD64.exe` và `DHHGroundControl.apk`; là bản Stable đầu tiên; mã đã cài và có unit test; CI đã build cả các thay đổi bổ sung (build không phải kiểm hành vi), còn lần thử tay của chủ dự án chỉ áp dụng cho mã ban đầu, chưa cho các thay đổi bổ sung): bản phát hành chuyển từ Daily sang Stable, lần chạy Stable đầu chép cấu hình của bản Daily, thêm workflow `dhh-dev.yml` và kênh Development cho repo DHH. Xem mục 16 của `CHANGES.md`.
- v2.2.0 (đã phát hành 2026-12-22, PR #19, build từ commit `f4f757978` của `master`, asset `DHHGroundControl-installer-AMD64.exe` và `DHHGroundControl.apk`; là bản hiện hành): merge Titan v1.1.1, thêm tóm tắt chuyến bay khi disarm, và không biên dịch bộ gửi thống kê PostHog của Titan vào bản DHH (quy tắc của chủ dự án 2026-12-21: theo Titan nhưng không gửi dữ liệu ra ngoài). CI của lần build phát hành đạt ở Windows và Android; chủ dự án báo ngày 2026-12-23 đã cập nhật trong app từ v2.1.0 lên v2.2.0 trên Windows và đã nâng cấp lên v2.2.0 trên Android, app chạy ổn; chưa bay với xe thật. Xem mục 17 của `CHANGES.md`.
- Gộp Titan v1.1.2 (2026-12-27, đã gộp vào `master` qua PR #27, commit `190ec930b`; đã có trong bản `dev` 2026-12-27, chưa có bản chính thức): HUD mới, kính mờ, fence và rally trên bản đồ 3D, ArduPilot Extra 1-3 mặc định 4 Hz. Xem mục 22 của `CHANGES.md`.
- SITL thật qua WSL2: đã bỏ theo quyết định của người dùng 2026-12-11. SITL, setup và tuning làm bằng công cụ lập kế hoạch và mô phỏng khác của người dùng; DHHGroundControl dùng khi bay thực tế ngoài hiện trường. Kiểm thử app dùng MockLink như Phase 5.

## Remote, nhánh và sync

- Remote: `origin` = `mrhim08/DHHGroundControl` (PUBLIC, kiểm bằng `gh repo view` ngày 2026-12-11); `titan` = `Titan-Dynamics/TitanGroundControl`; `upstream` = `mavlink/qgroundcontrol`.
- Vì repo public, không ghi đường dẫn máy, email hay tên dự án khác vào tài liệu và PR.
- Nhánh chính là `master` (theo Titan).
- Baseline: tag local `dhh-baseline-2026-12-09` = `cab53fc87663` (`titan/master`, TitanGroundControl v1.1.0). Upstream tại thời điểm đó: `fa62c7453`, merge-base `c535d1de`.
- Chỉ sync qua `titan`. `upstream` chỉ để tham chiếu. Không merge tự động.

Các bước sync (fetch, nhánh, merge, build, test): xem mục "Lấy cập nhật từ Titan" bên dưới (gốc: `_program/README.md:26-33`). Ngoài ra:

- Tag mốc `pre-sync-YYYY-MM-DD` trước khi merge.
- Cập nhật `UPSTREAM_REGISTRY.md` (do phiên chương trình làm, không phải agent dự án).
- Rollback bằng tag: `git reset --hard` chỉ cho nhánh cục bộ chưa push; nhánh đã push dùng `git revert -m 1 <merge>`.

Khi merge từ Titan, áp dụng thêm bước audit ở mục "Syncing with Upstream" của `TITAN_AGENTS.md` (bước 4 và bước 6) cho các thay đổi của Titan. Giữ nguyên các thay đổi DHH ghi trong `CHANGES.md` (file đã có ở gốc repo).

Quy tắc push:

- Chỉ push lên `origin`.
- Không force-push.
- Không push lên `titan` hay `upstream`.
- Không xóa nhánh hoặc tag khi chưa được duyệt.
- Không đẩy tag của upstream lên `origin` (không dùng `--tags` hay `--follow-tags`), lý do như `TITAN_AGENTS.md` mục Syncing bước 8: tag `v*` của upstream làm sai phép tính phiên bản của workflow release.

## Lấy cập nhật từ Titan

Mục này bổ sung cho "Remote, nhánh và sync" ở trên (tag `pre-sync`, rollback, quy tắc push vẫn áp dụng, không nhắc lại). Nguồn mẫu: mục "Syncing with Upstream" trong `TITAN_AGENTS.md`. Titan dùng mục đó cho chiều Titan lấy từ upstream; DHH lấy từ Titan.

### Nguyên tắc

1. Ưu tiên cấu hình (cờ CMake, INI, công cụ ngoài như SITL) hơn sửa mã.
2. Bắt buộc sửa mã thì đặt mã DHH ở file hoặc thư mục riêng. Trong file của Titan chỉ để móc tối thiểu.
3. Mỗi móc trong file của Titan phải được ghi vào "Danh sách móc" dưới đây.
4. Bản sửa lỗi chung (bảo mật, HTTP) nên đề xuất gửi lên Titan hoặc upstream. Việc gửi phải có người dùng duyệt.

### Danh sách móc

Lấy bằng `git diff --name-only $(git merge-base HEAD titan/master) HEAD` (kiểm ngày 2026-12-11, 13 file). Phase 7 thêm 2 móc nên là 15 file; Phase 8 thêm 8 file (5 file Titan bị sửa, 2 file test của Titan và `dhh-release.yml`), nên là 23 file (đếm 2026-12-12). Việc đổi tên "DHH AI" và viết lại README thêm 5 file (`README.md` và 4 file Settings/Pages), nên hiện là 28 file (đếm 2026-12-12 bằng `git diff --name-only $(git merge-base HEAD titan/master) HEAD | Measure-Object`, đã commit hết). Con số này tính cả file chưa commit: dùng `git diff --name-only $(git merge-base HEAD titan/master)` (không có `HEAD` ở cuối) và cộng file untracked bằng `git ls-files --others --exclude-standard`. Bộ nhận diện DHH Rev01 (mục 9 của `CHANGES.md`) thêm 32 file (31 file nhận diện và `src/QmlControls/QGCPalette.cc`), và liên hệ ADS-B (mục 10 của `CHANGES.md`) thêm 1 file `src/TitanAdsb/AdsbInternetSource.cc`, và bộ cài làm mới icon (mục 11 của `CHANGES.md`) thêm 1 file `cmake/install/CPack/CreateCPackNSIS.cmake`, nên là 62 file (28 + 32 + 1 + 1) (đếm 2026-12-13 bằng hợp của `git diff --name-only $(git merge-base HEAD titan/master)` và `git ls-files --others --exclude-standard`). v2.0.4 (mục 12 của `CHANGES.md`) thêm 13 file (`QGCApplication.cc`, `QGroundControlQmlGlobal.cc`, `ParameterManager.cc`, `MissionController.cc`, `LandingComplexItem.cc`, `CorridorScanComplexItem.cc`, `StructureScanComplexItem.cc`, `SurveyComplexItem.cc`, `KMLPlanDomDocument.cc`, `LinkInterface.cc`, `QGCVersionCheck.cc`, `MultiVehicleManager.cc`, `Video.SettingsGroup.json`) và 4 file test (`test/Settings/AppSettingsTest.{h,cc}`, `FlyViewSettingsTest.{h,cc}`): 17 file mới, nên là 79 file (đếm 2026-12-13 bằng cách trên; `TitanUpdater.cc` và `FlyView.SettingsGroup.json` đã có trong danh sách). Bản cập nhật gói Python (mục 13 của `CHANGES.md`) thêm 3 file (`tools/uv.lock`, `tools/pyproject.toml`, `tools/.python-version`), nên là 82 file (đếm 2026-12-15 bằng `git diff --name-only $(git merge-base HEAD titan/master) HEAD`, đã commit hết, không có file untracked). v2.0.5 (mục 14 của `CHANGES.md`) thêm 13 file (`package-lock.json`, `tools/release/package-lock.json`, `src/Comms/MockLink/MockLink.cc`, `src/Comms/MockLink/MockLink.h`, `src/Toolbar/FlyViewToolBar.qml`, `test/Comms/CMakeLists.txt`, `test/Utilities/Parsing/Json/CMakeLists.txt`, 4 file test mới và `CODE_SIGNING.md`, `PRIVACY.md`; hai PNG logo, `SettingsPages.json` và `README.md` đã có trong danh sách), nên là 95 file (đếm 2026-12-16 bằng hợp của `git diff --name-only $(git merge-base HEAD titan/master)` và `git ls-files --others --exclude-standard`; đã commit và merge qua PR #10). v2.0.6 (mục 15 của `CHANGES.md`) thêm 2 file (`android/AndroidManifest.xml`, `cmake/modules/PythonVenv.cmake`; `src/Toolbar/FlyViewToolBar.qml` đã được tính từ v2.0.5), thành 97 file (cộng tay từ 95, chưa đếm lại bằng lệnh). v2.0.6 phần hai (key AI vào kho khóa của hệ điều hành, mục 15 của `CHANGES.md`) thêm 32 file: 6 móc trong file của Titan (`src/CMakeLists.txt`, `src/Settings/AISettings.h`, `src/Settings/AISettings.cc`, `android/proguard-rules.pro`, `android/res/xml/data_extraction_rules.xml`, `android/res/xml/backup_rules.xml`), 16 file trong `src/DhhSecrets/`, `android/src/org/mavlink/qgroundcontrol/DhhSecretStore.java` và 9 file trong `test/DhhSecrets/`. Sáu file đã có trong danh sách và được sửa thêm: `src/AI/AIChatController.cc`, `src/FlyView/AIChatWidget.qml`, `src/AppSettings/AISettings.qml`, `src/Settings/AI.SettingsGroup.json`, `src/QGCApplication.cc`, `test/CMakeLists.txt`. Thành 129 file (đếm 2026-12-17 bằng hợp của `git diff --name-only $(git merge-base HEAD titan/master)` và `git ls-files --others --exclude-standard`; đã commit và merge qua PR #12 và PR #13). v2.1.0 (mục 16 của `CHANGES.md`) thêm 14 file, thành 143 file: `.github/workflows/dhh-dev.yml`, `.github/workflows/td-dev.yml` (file Titan bị sửa lần đầu: chỉ `workflow_dispatch`), 4 file mới `src/Utilities/Platform/LegacyDataMigration.{h,cc}` và `UpdateRepository.{h,cc}`, 3 file trong `test/DhhMigration/` (`CMakeLists.txt`, `LegacyDataMigrationTest.{h,cc}`), và 5 file Titan bị sửa lần đầu (`src/Utilities/Platform/CMakeLists.txt`, `src/Settings/AppSettings.cc`, `src/Android/AndroidInterface.cc`, `src/QmlControls/QGCFileDialogController.cc`, `src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp`). Các file `src/QGCApplication.cc`, `src/TitanUpdater/TitanUpdater.cc`, `test/TitanUpdater/TitanUpdaterTest.{h,cc}`, `.github/workflows/dhh-release.yml`, `src/DhhSecrets/SecretMigration.{h,cc}`, `test/DhhSecrets/SecretMigrationTest.{h,cc}` và `test/CMakeLists.txt` đã có trong danh sách và được sửa thêm. Đếm 143 bằng hợp của `git diff --name-only $(git merge-base HEAD titan/master)` và `git ls-files --others --exclude-standard`, chạy trên cây làm việc khi thay đổi v2.1.0 chưa commit (khi đó lệnh có `HEAD` ở cuối chỉ ra 142 file, chưa có các file còn chưa commit); sau khi commit và merge thì lệnh có `HEAD` cũng phải ra 143. v2.2.0 (mục 17 của `CHANGES.md`) đưa con số lên 155 file (đếm 2026-12-22 bằng `git diff --name-only $(git merge-base HEAD titan/master) HEAD | Measure-Object` với `titan/master` là `c34619696`, không có file untracked). Đoạn trỏ trong `CLAUDE.md` (mục 18 của `CHANGES.md`) thêm 1 file, nên là 156 file (đếm 2026-12-22 bằng cùng lệnh, sau khi commit). `.github/dependabot.yml` (mục 19 của `CHANGES.md`) thêm 1 file, nên là 157 file (đếm 2026-12-24 bằng cùng lệnh, sau khi commit). Gộp Titan v1.1.2 (mục 22 của `CHANGES.md`) không thêm móc nào, vẫn 157 file (đếm 2026-12-27 bằng `git diff --name-only titan/master`, sau khi gộp `8a1dce48b`).

File của Titan bị sửa:

- `src/AI/AIChatController.cc`, `src/AI/AIChatController.h`: chốt khóa AI chỉ đọc (allowlist, xóa action, `readOnly`). Từ v2.0.6 phần hai, `.cc` thêm một dòng include (`AISecrets.h`, dòng 7) và năm dòng đọc key hoặc connect qua `aiSettings->secrets()` (thay cho Fact `claudeApiKey`, `groqApiKey`); khóa lệnh không đổi. Khi sync, giữ các dòng này.
- `src/AI/AIKnowledgeBase.h`: thêm `aiKnowledgeReadOnly()`.
- `src/AI/AISystemPrompt.h`: thêm `kAIReadOnlyPrompt`.
- `src/AI/CMakeLists.txt`: khai báo option `DHH_AI_VEHICLE_COMMANDS` (mặc định OFF) và định nghĩa biên dịch.
- `src/FlyView/AIChatWidget.qml`: ẩn nút Execute và thêm nhãn "AI read-only" khi `readOnly`. Từ v2.0.6, `_hasApiKey` lấy từ `_aiSettings.secrets.hasClaudeKey` (không còn đọc Fact `claudeApiKey`).
- `test/CMakeLists.txt`: ba dòng `add_subdirectory(AI)`, `add_subdirectory(DhhSecrets)` (từ v2.0.6) và `add_subdirectory(DhhMigration)` (từ v2.1.0).
- `README.md`: viết lại cho DHH (gồm mục "Staying up to date with upstream"); sau merge Titan phải giữ bản DHH, không lấy README của Titan.
- `CLAUDE.md`: đoạn trỏ tới `DHH_AGENTS.md`, đặt sau hai dòng nạp của Titan. Để dạng liên kết, không nạp bằng `@`, vì file này dài và sẽ chiếm ngữ cảnh ở mọi phiên. Khi lấy bản Titan, giữ đoạn này.
- `.gitattributes`: một dòng `*.ascii text eol=lf`.
- `src/AppSettings/AISettings.qml`: hai câu hỏi Usage Tips (dòng 228 và 235) đổi sang câu hỏi chỉ đọc; chuỗi mô tả giọng nói (dòng 172) đổi "Titan AI" thành "DHH AI". Từ v2.0.6, hai ô key là ô nhập, nút Save, nút Remove và dòng trạng thái dùng `_aiSettings.secrets` (không còn `LabelledFactTextField` trên Fact). Khi sync, giữ các ô này.
- Đổi tên hiển thị "Titan AI" thành "DHH AI" (chỉ chuỗi người dùng thấy; khóa INI, tên group, tên class và file `translations/*.ts` giữ nguyên). Sau merge Titan, tìm lại "Titan AI" trong các file này: `src/AppSettings/pages/SettingsPages.json` (tên mục, phải khớp đường dẫn trong `AIChatWidget.qml`), `src/AppSettings/pages/FlyView.SettingsUI.json` (từ khóa tìm kiếm có thêm "dhh ai"), `src/Settings/AI.SettingsGroup.json`, `src/Settings/FlyView.SettingsGroup.json`, `src/FlyView/AIChatWidget.qml`, `src/AI/AIChatController.cc`, `src/AI/AISystemPrompt.h`.
- `src/TitanUpdater/CMakeLists.txt`: cờ `DHH_UPDATE_REPOSITORY` (mặc định là `mrhim08/DHHGroundControl` từ v2.2.0, trước đó là repo Titan; khi sync phải giữ mặc định này, vì quay về repo Titan thì bản tự build hỏi và có thể cài bản Titan; `dhh_privacy_scan.py --source` báo lỗi nếu khác; sai dạng `owner/name` thì configure báo lỗi), truyền thành macro biên dịch.
- `src/TitanUpdater/TitanUpdater.cc`, `src/TitanUpdater/TitanUpdater.h`: repo lấy từ macro, tên asset theo `QGC_APP_NAME`; allowlist link tải (đúng `https://github.com/<repo>/releases/download/<tag>/<asset>`); digest phải đúng dạng `sha256:` + 64 hex (thiếu digest thì chặn trên Windows, sai dạng thì chặn mọi nền tảng); `Release::assetProblem` và `downloadBlockedReason`. Từ v2.1.0, `developmentChannelAvailable()` (`TitanUpdater.cc:114-117`) gọi `UpdateRepository::hasDevelopmentChannel` (file riêng của DHH) thay cho so sánh chuỗi repo Titan viết cứng; thêm `#include "UpdateRepository.h"`. Khi sync, giữ lời gọi này: quay về chuỗi Titan là mất kênh Development của repo DHH.
- `src/TitanUpdater/TitanHelpSection.qml`: ẩn nút Download và hiện lý do khi bị chặn.
- `deploy/windows/verify-installer.ps1`: đọc `QGC_ORG_NAME` (mặc định `QGroundControl`) thay vì viết cứng.
- `test/TitanUpdater/TitanUpdaterTest.cc`, `test/TitanUpdater/TitanUpdaterTest.h`: test của Titan; sửa cho repo và tên asset theo build, thêm ca cho allowlist, digest và kênh cập nhật (44/44 pass trên build có cờ DHH; từ v2.1.0 thêm ca cho `hasDevelopmentChannel` và `suppressesVersionCheck`, 56/56 pass trên Windows Debug).
- `cmake/install/CPack/CreateCPackNSIS.cmake`: bộ cài gọi `SHChangeNotify` sau khi cài để Windows làm mới icon (mục 11 của `CHANGES.md`). Khi lấy bản Titan, giữ phần này.
- `src/Comms/MockLink/MockLink.cc`, `src/Comms/MockLink/MockLink.h`: system id của MockLink quay vòng trong 128..254 (`_systemIdForCounter`), chỉ ảnh hưởng mã giả lập. Khi lấy bản Titan, giữ phần quay vòng.
- `src/Toolbar/FlyViewToolBar.qml`, `resources/td_full_logo_black.png`, `resources/td_full_logo_white.png`: logo 1305x249, `_logoHeight` 0.55, tỷ lệ 5.24. Khi sync, hai PNG và tỷ lệ trong QML phải được giữ cùng nhau (giữ PNG cũ 1800x400 với tỷ lệ mới thì logo méo). Từ v2.0.6, `anchors.rightMargin` của logo (`FlyViewToolBar.qml:109`) là `_logoMargin - _logoEmptyRight`, với `_logoEmptyRight` (`:35`) là `_logoWidth * 0.028` khi `_logoIsWhite` (`:34`, cũng dùng cho `source` ở `:113`) và 0 với ảnh đen, vì PNG trắng có khoảng 2.84% cột trống ở mép phải (PNG đen 0.15%, giữ lề cũ). Khi sync, giữ `_logoIsWhite` và `_logoEmptyRight` cùng với hai PNG hiện tại.
- `src/AppSettings/pages/SettingsPages.json`: icon trang General là `qrc:/InstrumentValueIcons/cog.svg`.
- `package-lock.json`, `tools/release/package-lock.json`: cập nhật gói npm (mục 14 của `CHANGES.md`).
- `src/TitanAdsb/AdsbInternetSource.cc`: liên hệ trong User-Agent (`kContact`) là của DHH, chỉ có link repo (từ v2.0.6 không còn email), không còn của Titan; nguồn ADS-B internet mặc định tắt. Khi lấy bản Titan, giữ liên hệ DHH.
- `tools/uv.lock`, `tools/pyproject.toml`, `tools/.python-version`: 7 gói có cảnh báo bảo mật được nâng, `requires-python` thành `>=3.11.5`, ghim Python 3.12 (mục 13 của `CHANGES.md`). Khi lấy bản Titan mà `tools/uv.lock` xung đột: xem bước 3 của "Quy trình sync".
- Bộ nhận diện DHH Rev01: các file dưới đây có tên cũ của Titan/QGC nhưng nội dung là của DHH (ghi đè nội dung, giữ tên để khỏi sửa tham chiếu). Khi lấy bản Titan, giữ bản DHH.
  - `resources/td_full_logo_black.png`, `resources/td_full_logo_white.png` (logo toolbar), `resources/QGCLogoFull.png`, `resources/QGCLogoFull.svg`, `resources/QGCLogoArrow.svg`, `resources/QGCLogoWhite.svg`, `resources/SplashScreen.png`.
  - `resources/icons/qgroundcontrol.ico`, `resources/icons/qgroundcontrol.png`.
  - `deploy/windows/installheader.bmp`, `deploy/windows/WindowsQGC.ico`, `deploy/macos/qgroundcontrol.icns`, `deploy/linux/QGroundControl.svg`, `deploy/linux/QGroundControl_256.png`.
  - `android/res/drawable-{ldpi,mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/icon.png`, `android/res/mipmap-{ldpi,mdpi,hdpi,xhdpi,xxhdpi,xxxhdpi}/ic_launcher.png`.
  - `android/res/values/ic_launcher_colors.xml` (nền icon `#08365F`), `android/res/drawable/splashscreen.xml` (nền splash `#26292E`), `android/res/mipmap-anydpi-v26/ic_launcher.xml` (trỏ sang hai vector bên dưới), `android/res/drawable/ic_launcher_foreground.xml` (viết lại: vector DHH trong vòng tròn 66dp), `android/res/drawable/ic_launcher_monochrome.xml` (file mới, cùng hình, một màu).
  - `src/QmlControls/QGCPalette.cc`: `brandPrimary` đổi `#834514` thành `#F79421` (cả hai theme).
- `android/AndroidManifest.xml`: thuộc tính `android:allowBackup="false"` (từ v2.0.6, mục 15 của `CHANGES.md`; Titan để `true`). Khi lấy bản Titan, giữ `false`.
- `cmake/modules/PythonVenv.cmake`: điều kiện kiểm và thông báo phiên bản Python tối thiểu là 3.11.5 (từ v2.0.6, mục 15 của `CHANGES.md`). Khi lấy bản Titan, giữ 3.11.5.
- `src/Settings/AISettings.h`, `src/Settings/AISettings.cc`, `src/Settings/AI.SettingsGroup.json`: bỏ hai Fact `claudeApiKey` và `groqApiKey`, thêm `Q_PROPERTY(AISecrets* secrets)` (từ v2.0.6, mục 15 của `CHANGES.md`). Khác biệt có chủ ý với quy tắc Fact System: bí mật không đi qua `SettingsFact`, vì `SettingsFact` luôn ghi INI. Khi lấy bản Titan, không đưa hai Fact lại; nếu Titan thêm bí mật khác thì chuyển nó sang `src/DhhSecrets/` theo cách này.
- `src/CMakeLists.txt`: một dòng `add_subdirectory(DhhSecrets)` (từ v2.0.6).
- `src/QGCApplication.cc`: include `ClearStoredAISecrets.h` và hai lời gọi `clearStoredAISecrets()` ngay sau `settings.clear()` (nhánh xóa cài đặt theo dòng lệnh hoặc lần khởi động sau, và nhánh nâng phiên bản cài đặt). Mất lời gọi nào thì "xóa cài đặt" để lại key trong kho khóa. Khi sync, giữ cả hai.
- `src/QGCApplication.cc` (từ v2.1.0, mục 16 của `CHANGES.md`): (1) khối `#ifndef QGC_DAILY_BUILD` ở `:114-134`, ngay trước `QSettings settings;`, gọi `LegacyDataMigration::migrate` (bỏ qua khi `_runningUnitTests` hoặc `_simpleBootTest`; dùng `createDefaultSecretBackend()`; khi kết quả là `Failed` thì `qCWarning` ở `:129-132`, không in đường dẫn); (2) `QGCVersionCheck::instance()->start()` ở `:410-414` chỉ chạy khi `!UpdateRepository::suppressesVersionCheck(QStringLiteral(DHH_UPDATE_REPOSITORY))`; cùng ba `#include` (`LegacyDataMigration.h`, `SecretBackendFactory.h`, `UpdateRepository.h`) và `<QtCore/QFileInfo>`. Mất (1) thì Stable không nhập cấu hình Daily; mất (2) thì bản Stable gọi `.version.txt` của fork upstream và có thể mời cập nhật sai nguồn. Khi sync, giữ cả hai.
- `src/Settings/AppSettings.cc` (`:132`, `:156`, `:164`), `src/Android/AndroidInterface.cc` (`:90`, `:102`), `src/QmlControls/QGCFileDialogController.cc` (`:136-137`): tên thư mục lưu trên Android và iOS lấy từ `LegacyDataMigration::savePathAppFolder(rootDir, appName)` thay cho `appName` (ở file cuối, `rootDir` là `LegacyDataMigration::savePathRoot(defaultSavePath)`) (giữ "<appName> Daily" nếu thư mục đó đã có), kèm `#include "LegacyDataMigration.h"` (trong `AppSettings.cc` nằm trong khối `#ifdef Q_OS_ANDROID`). Khi sync, giữ lời gọi ở cả sáu chỗ: thiếu một chỗ thì ba file lệch tên thư mục nhau trên máy còn thư mục Daily.
- `src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp` (`_initCache()`, `:190-191`; từ v2.1.0, mục 16 của `CHANGES.md`): sau khi dựng `cacheDir`, gọi `LegacyDataMigration::mapCacheDir(cacheDir, QCoreApplication::applicationName())` để bản Stable dùng chung `QGCMapCache` của Daily nếu thư mục đó tồn tại; kèm `#include <QtCore/QCoreApplication>` và `#include "Platform/LegacyDataMigration.h"`. Mất lời gọi thì bản Stable có cache riêng và bộ bản đồ offline của Daily không còn thấy được. Khi sync, giữ.
- `src/Utilities/Platform/CMakeLists.txt`: bốn dòng khai báo `LegacyDataMigration.{cc,h}` và `UpdateRepository.{cc,h}` (từ v2.1.0).
- `.github/workflows/td-dev.yml`: khối `on:` chỉ còn `workflow_dispatch` (bỏ trigger `push` lên `development`) và một dòng comment nêu lý do (từ v2.1.0, mục 16 của `CHANGES.md`), để không chạy trùng và tranh tag/release `dev` với `dhh-dev.yml`. Khi lấy bản Titan, giữ khối `on:` này.
- `.github/dependabot.yml`: `open-pull-requests-limit` là 0 (bản Titan là 10) và một dòng comment nêu lý do (mục 19 của `CHANGES.md`), để Dependabot không tự mở PR nâng phiên bản action. Khi lấy bản Titan, giữ giá trị 0.
- `android/proguard-rules.pro`: luật giữ R8 cho `DhhSecretStore` (JNI gọi từ `src/DhhSecrets/AndroidKeystoreBackend.cc`). Thiếu luật này thì R8 có thể xóa hoặc đổi tên các hàm đó (chưa kiểm trên bản release).
- `android/res/xml/data_extraction_rules.xml`, `android/res/xml/backup_rules.xml`: loại trừ cả domain `file` và `root` (`path="."`) khỏi cloud backup, device transfer và full backup, để không file nào của app, kể cả INI cài đặt, sang máy khác. Đi cùng `android:allowBackup="false"` ở trên. Khi lấy bản Titan, giữ các dòng này.

File riêng của DHH:

- Móc không gửi thống kê (từ v2.2.0, mục 17 của `CHANGES.md`): (1) `src/TitanAnalytics/CMakeLists.txt` biên dịch `src/DhhPrivacy/TitanAnalyticsOff.cc` thay cho `TitanAnalytics.cc` của Titan, vô điều kiện (không có tùy chọn build); `TitanAnalytics.cc` và `TitanAnalytics.h` vẫn nguyên trong cây, không sửa. (2) `src/AppSettings/pages/General.SettingsUI.json`: nhóm "Usage Statistics" bị bỏ; Fact `sendUsageStatistics` còn nhưng không có gì đọc. (3) `test/TitanAnalytics/TitanAnalyticsTest.{h,cc}`: bốn test về bộ gửi bị bỏ. Đi kèm: `test/DhhPrivacy/` (quét file chạy tìm địa chỉ và token PostHog, kiểm `start()`), và bước quét file chạy Windows và thư viện native của APK bằng `.github/scripts/dhh_privacy_scan.py` trong `dhh-release.yml` và `dhh-dev.yml`, cùng danh sách cho phép (allowlist) đã duyệt nằm cạnh script cho kiểm tra nguồn (file dưới `src/` và `android/src/` mở kết nối mạng phải có trong danh sách). Khi sync, giữ cả ba móc; Titan đổi file nào trong số đó thì làm theo bước "Rà dữ liệu gửi đi" ở quy trình sync.
- `CODE_SIGNING.md`, `PRIVACY.md`: chính sách ký mã và quyền riêng tư (tiếng Anh). Khi luồng mạng của app đổi (nguồn dữ liệu, máy chủ, mặc định), cập nhật `PRIVACY.md`.
- `.github/workflows/dhh-release.yml`: workflow phát hành chạy tay (xem "Phát hành và cập nhật"). Không có bản tương ứng ở Titan nên không bao giờ xung đột khi merge. Từ v2.1.0 build Stable (`-DQGC_STABLE_BUILD=ON`, và bước kiểm CMakeCache đòi `ON`); xem "Phát hành và cập nhật".
- `.github/workflows/dhh-dev.yml` (từ v2.1.0, mục 16 của `CHANGES.md`): workflow `DHH_Dev` cho bản phát triển, làm theo `td-dev.yml` của Titan nhưng là file riêng của DHH: không thay bằng `td-dev.yml` khi sync. Xem "Phát hành và cập nhật".
- `src/Utilities/Platform/LegacyDataMigration.{h,cc}`, `src/Utilities/Platform/UpdateRepository.{h,cc}`, `test/DhhMigration/` (từ v2.1.0): chép cấu hình Daily sang Stable ở lần chạy đầu, tên thư mục lưu trên di động, và hai quyết định theo repo cập nhật (có chạy `QGCVersionCheck` không, có kênh Development không). Cả hai module là hàm thuần, chỉ làm việc trên đường dẫn hoặc chuỗi được truyền vào, để test được không đụng dữ liệu thật. Các móc gọi chúng nằm trong `QGCApplication.cc`, `TitanUpdater.cc`, `AppSettings.cc`, `AndroidInterface.cc` và `QGCFileDialogController.cc` và `QGeoFileTileCacheQGC.cpp` (xem trên). `LegacyDataMigration` còn có `mapCacheDir` (thư mục cache bản đồ dùng chung với Daily) và `savePathRoot`.
- `test/Comms/MockLinkSystemIdTest.cc`, `test/Comms/MockLinkSystemIdTest.h`, `test/Utilities/Parsing/Json/SettingsPagesIconTest.cc`, `test/Utilities/Parsing/Json/SettingsPagesIconTest.h` (cùng hai `CMakeLists.txt` của hai thư mục đó): test cho system id MockLink quay vòng 128..254 và cho icon trang cài đặt tồn tại.
- `test/AI/AIChatControllerTest.cc`, `test/AI/AIChatControllerTest.h`, `test/AI/CMakeLists.txt`: test chứng minh khóa AI.
- `test/AI/AISettingsReadOnlyTipsTest.cmake`: test chạy bằng `add_test` (nhãn Unit), fail ở bản Usage Tips cũ và pass ở bản mới.
- `src/DhhSecrets/`, `android/src/org/mavlink/qgroundcontrol/DhhSecretStore.java`, `test/DhhSecrets/` (từ v2.0.6, mục 15 của `CHANGES.md`): kho bí mật cho key AI. `SecretBackend` là giao diện; backend theo nền tảng do `createDefaultSecretBackend()` chọn (`SecretBackendFactory.cc`): Windows Credential Manager (credential generic, tên đích `DHHGroundControl/AI/<tên>`), Android Keystore (AES-256-GCM, file mã hóa trong `no_backup/dhh_secrets/`), file cài đặt thường trên nền tảng khác, và backend trong bộ nhớ khi chạy unit test hoặc simple boot test. `AISecrets` (`AISettings.secrets`) là đối tượng cho QML: chỉ lộ key có hay không, loại kho và trạng thái chuyển; giá trị key chỉ C++ đọc được. Mọi bí mật mới của DHH vào module này. Từ v2.1.0, `migrateSecretFromSettings` (`SecretMigration.cc`) không ghi đè giá trị đã có trong kho khóa: nếu kho đã có giá trị thì chỉ gỡ bản trong settings (trước đây bản settings thắng); kho không đọc được thì key ở lại settings; ghi vào kho rồi đọc lại không khớp thì giá trị vừa ghi bị gỡ khỏi kho (`SecretMigration.cc:66`). `LegacyDataMigration` dùng lại hàm này cho INI Daily.
- `CHANGES.md`: ghi thay đổi DHH so với baseline.
- `DHH_AGENTS.md`: file này.

### Quy trình sync

1. `git fetch --no-tags titan`. Không fetch tag: tag `v*` của Titan làm đổi phép tính phiên bản (`cmake/modules/Git.cmake`). Sau fetch, chạy `git rev-list --count HEAD..titan/master`. Bằng 0 thì Titan không có gì mới: dừng quy trình, không tạo tag `pre-sync`, không tạo nhánh (lần đo 2026-12-11: 0, `titan/master` `cab53fc87` đã nằm trong nhánh; xem `.dhh-work/p6/sync-dry.txt`, bằng chứng cục bộ ngoài git).
2. Tag `pre-sync-YYYY-MM-DD` như quy trình ở trên. Tạo nhánh `sync/titan-YYYY-MM-DD` từ nhánh làm việc, rồi `git merge --no-ff --no-commit titan/master`.
3. Gỡ xung đột theo ý định của DHH, không lấy nguyên một phía. Rà lại từng móc trong danh sách, kể cả móc không bị báo xung đột (mất móc âm thầm đã từng xảy ra ở Titan). Riêng `.github/workflows/dhh-release.yml` và `.github/workflows/dhh-dev.yml` là file riêng của DHH, không phải merge: Titan không có hai file này, đừng thay bằng workflow release hay `td-dev.yml` của Titan. Nếu `tools/uv.lock` xung đột (kèm `tools/pyproject.toml`, `tools/.python-version`): so 7 gói certifi 2026.11.20, brotli 1.2.1, soupsieve 4.1.4, brotlicffi 1.2.1.0, pillow 13.0.0, virtualenv 21.17.4, filelock 4.5.1 trong lock của Titan. Bằng hoặc mới hơn cả 7 (và mỗi gói chỉ một mục) thì lấy lock của Titan (và `requires-python` của Titan nếu không thấp hơn `>=3.11.5`), rồi chạy `uv lock --check`. Còn gói nào cũ hơn thì giữ lock DHH và chạy lại `uv lock --upgrade-package <gói>==<phiên bản>` cho các gói đó, rồi chạy `uv lock --check`. Không sửa tay `uv.lock`.
4. Rà dữ liệu gửi đi (bắt buộc ở mọi lần merge từ Titan hoặc upstream, kể cả khi không xung đột): xem diff của phần Titan mang tới (`git diff HEAD...titan/master` trước khi merge, hoặc `git diff HEAD` khi merge chưa commit) tìm `QNetworkAccessManager`, `QNetworkRequest`, `post(`, URL và tên máy chủ mới, khóa API hoặc token, mã cài đặt hay mã máy, `qInstallMessageHandler` và các chỗ chặn log. Tìm cả lời gọi mới tới các hàm tải có sẵn (ví dụ `requestPointElevation`, `_terrainHeight`, `TerrainQuery`), vì quét theo API mạng không thấy loại này (lần gộp v1.1.2: bản đồ 3D hỏi thêm độ cao tại fence và rally). Kiểm thêm `src/TitanAnalytics/TitanAnalytics.h`: hàm hoặc thành viên mới thì `src/DhhPrivacy/TitanAnalyticsOff.cc` phải theo (giữ cùng giao diện, vẫn không mạng). Có bộ gửi mới thì không được biên dịch vào bản DHH; tắt mặc định là chưa đủ. Cập nhật `PRIVACY.md` nếu luồng mạng đổi. Script chỉ tìm theo mẫu API đã biết, nên thư viện mới thêm qua CPM (`cmake/`, `CPMAddPackage`) hoặc gradle (`android/`) phải rà bằng tay xem có tự mở mạng không. Sau đó chạy `DhhPrivacyTest` và bước quét `dhh_privacy_scan.py`. Kiểm tra allowlist trong script mà báo lỗi thì xem file đó gửi gì ra ngoài trước khi thêm vào danh sách, không thêm cho qua. Script còn so số lần địa chỉ Titan với bảng `TITAN_ADDRESSES`; lệch thì xem địa chỉ đó dùng làm gì trước khi sửa bảng. Khi Titan đổi hoặc thêm bộ gửi thì đo lại bằng chạy app thật như mục 17 của `CHANGES.md` (có bản đối chứng để biết phép đo thấy được bộ gửi). Bộ script và bản vá thử để ở `.dhh-work/v220/run` (cục bộ, ngoài git). `TITAN_AGENTS.md` là file của Titan và mô tả bộ gửi PostHog; mô tả đó không áp dụng cho bản build DHH.
5. Chạy `git diff --name-only titan/master` (so cây làm việc đang merge dở với `titan/master`, vì merge chưa commit nên lệnh dùng `HEAD` ở mục "Danh sách móc" sẽ so với HEAD cũ) và so với "Danh sách móc". Khác thì cập nhật danh sách.
6. Kiểm `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF` trong CMakeCache và test `AIChatControllerTest`. Làm thêm các điểm ở mục "Audit khi sync upstream/Titan". Kiểm lại các móc updater: `DHH_UPDATE_REPOSITORY` còn trong `src/TitanUpdater/CMakeLists.txt`, mặc định là `mrhim08/DHHGroundControl`, và còn được truyền thành macro; `TitanUpdater.cc` vẫn lấy repo từ macro (không có chuỗi repo Titan viết cứng quay lại), vẫn có allowlist link, kiểm digest, `assetProblem` và `downloadBlockedReason`; `TitanHelpSection.qml` vẫn ẩn nút Download khi bị chặn. Kiểm `deploy/windows/verify-installer.ps1` còn đọc `QGC_ORG_NAME`. Kiểm khối migration và điều kiện `suppressesVersionCheck` trong `src/QGCApplication.cc`, lời gọi `LegacyDataMigration::mapCacheDir` trong `_initCache()` của `src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp`, `LegacyDataMigration::savePathRoot` trong `QGCFileDialogController.cc`, và `hasDevelopmentChannel` trong `developmentChannelAvailable()` của `TitanUpdater.cc`. Chạy test `test/TitanUpdater/` (56/56 ở v2.1.0 trên build có cờ DHH) và `test/DhhMigration/`, rồi so lại `.github/workflows/dhh-release.yml` với `.github/workflows/` của Titan nếu Titan đổi script mà workflow gọi (`cmake_helper.py`, `verify_executable.py`, `install_qt.py`).
7. Build Debug, chạy test AI, rồi chạy `run-normal.ps1` trong `.dhh-work/p5/`.
8. Commit `chore(sync): merge TitanGroundControl master`.
9. Sau khi build và test đạt, fast-forward nhánh làm việc tới `sync/titan-YYYY-MM-DD`, rồi chỉ push nhánh làm việc lên `origin`. Không `--tags`, không push lên `titan` hay `upstream`, không force. Chỉ xóa nhánh sync khi người dùng duyệt.
10. Cách đang dùng, thay cho bước 9 (hai lần gộp gần nhất: PR #19, PR #27): đẩy nhánh sync lên `origin` và gộp qua PR, không fast-forward tay nhánh làm việc. PR không tự chạy build hay test (chỉ dependency review), nên sau khi đẩy nhánh sync lên `origin` thì chạy tay `gh workflow run dhh-release.yml -R mrhim08/DHHGroundControl --ref sync/titan-YYYY-MM-DD -f version=<phiên bản kế tiếp> -f mode=build-only` và chờ đạt. Mở PR bằng `gh pr create -R mrhim08/DHHGroundControl --base master` (thiếu `-R` thì `gh` chọn remote `upstream` (`mavlink/qgroundcontrol`), đã gặp ngày 2026-12-26). Gộp PR bằng merge commit, không squash hay rebase, để lịch sử Titan vẫn là tổ tiên của `master`. Baseline `ctest` đo lại trên `master` ngay trước khi merge Titan và so theo tên test fail, không dùng con số cũ.

## Build và toolchain

Chỉ dùng khi tới P2. Nguồn cấu hình: `.github/build-config.json:4-6`, `CMakeLists.txt:5`, `tools/pyproject.toml`.

- Qt 6.12.0 `win64_msvc2022_64`, kèm module: `qtgraphs qtlocation qtpositioning qtspeech qtmultimedia qtserialport qtimageformats qtshadertools qtconnectivity qtquick3d qtsensors qtscxml qtwebsockets qthttpserver`.
- CMake >=3.28 và <4; Ninja; MSVC (Visual Studio 2022 với workload C++ và Windows SDK).
- Python >=3.11.5 (CI dùng 3.12; từ mục 13 của `CHANGES.md`, trước đó là >=3.10) và `uv`. Từ v2.0.6 (mục 15 của `CHANGES.md`), `cmake/modules/PythonVenv.cmake` kiểm và báo 3.11.5. `ruff.toml` (`py310`) và `pyrightconfig.json` (`3.10`) để nguyên có chủ ý: mức lint là bản Python thấp nhất mà một script phải chạy được, và `tools/moccache.py` chạy bằng Python hệ thống mà `_qgc_verify_moccache_python` (`cmake/Helpers.cmake`) chấp nhận từ 3.10, không phụ thuộc `requires-python` của venv. `.github/workflows/ci-scripts.yml` (ma trận còn Python 3.10) và `.github/ci-overview.md` cũng để nguyên có chủ ý: workflow cũ, chỉ chạy tay, DHH không dùng.
- Máy đã có `tools/.venv` dựng từ lock cũ: xóa `tools/.venv` rồi configure lại. Bước `--check` chỉ so với `pyproject.toml` nên không tự cập nhật certifi, packaging. Các bản Python dưới 3.11.5 không dùng được; từ v2.0.6 `cmake/modules/PythonVenv.cmake` cũng báo đúng như vậy.
- GStreamer 1.28.4: CMake tự tải. NSIS 3.11 chỉ cần khi đóng gói.

Lệnh theo CI:

```powershell
python tools\configure.py -S . -B build -G Ninja -t Release -- -DQGC_ENABLE_GST_VIDEOSTREAMING=ON
cmake --build build --config Release --parallel
```

Không cài phần mềm cấp máy (Qt, Visual Studio, CMake, NSIS) khi chưa được anh duyệt. Môi trường ảo (venv) trong thư mục dự án thì được. Thư mục build đặt trong `build/` hoặc `build-dhh/` (cả hai bị `.gitignore` bằng mẫu `build*/`).

### Build DHH đã dùng (Phase 4, đã chạy thật)

- Cờ configure, không sửa mã nguồn, không đổi branding (D5 vẫn mở): `-DQGC_APP_NAME=DHHGroundControl -DQGC_ORG_NAME=DHHGroundControl`. Cache có `QGC_APP_NAME:STRING=DHHGroundControl`, `QGC_ORG_NAME:STRING=DHHGroundControl`, `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF`.
- Thư mục build riêng: `W:\build-dhh` (W: là ổ `subst` của đường dẫn worktree).
- Script nằm trong `.dhh-work\` (bị git loại trừ, không có trong repo): `configure-dhh.cmd`, `build-dhh.cmd`, `p4\env-dhh.cmd` (đặt TEMP/TMP về `W:\.dhh-work\p4\tmp`), `p4\test-dhh.cmd`, `p4\simpleboot-dhh.cmd`, `p4\snapshot.ps1`.
- Test (chạy qua ctest): `ctest -N` liệt kê 359 test, giống bản cũ. `-L Unit` 341/358, 17 test fail đều nằm trong danh sách đã biết (xem "Test fail đã biết" dưới đây). `LoggingQmlBindingTest`: lần chạy Phase 4 pass; ở Phase 2 từng fail (cửa sổ chờ 500 ms < chu kỳ flush 1000 ms, `LoggingQmlBindingTest.cc:89`, `LogManager.h:117`), xem `.dhh-work\p4\loggingqml-ctest.txt`. `AIChatControllerTest` pass 3/3 (log: `.dhh-work\p4\aichat-ctest.txt`).
- `--simple-boot-test`: exit 0 (log: `.dhh-work\p4\simpleboot2.log`, dòng EXITCODE). Lần chạy này ở chế độ test (tên `<app>_unittest_<pid>`, savePath ở Temp, không chạy `_initForNormalAppBoot`), nên KHÔNG chứng minh được chế độ thường.
- Các log trên là bằng chứng cục bộ trong `.dhh-work\` (nằm ngoài git), không có trong repo.

### Test fail đã biết trên Windows MSVC Debug

Phân loại của Phase 2c, đối chiếu bằng tên test (chưa đối chiếu lại ở Phase 4). Danh sách dưới đây có 19 tên, trong khi các ghi chú khác nói 17-18 fail; chênh lệch do `LoggingQmlBindingTest` chập chờn và `TestBaseClassesTest` chỉ fail khi `-j 4`.

- Nhóm A (môi trường, ổ `subst` W:): `QGCFileHelperTest`, `CMake.GitConfigureDepends`.
- Nhóm B (sẵn có ở upstream/Titan trên Windows): `GeoTagControllerTest`, `QGCArchiveModelTest` (QUrl coi "C:" là scheme), `QGCCompressionTest`, `GStreamerEnvironmentTest`, `PlatformTest`, `BluetoothWorkerTest`, `GPSProtocolRuntimeTest`, `LoggingQmlBindingTest` (chập chờn), `JsonResourceAuditTest` (timeout), `CMake.CoverageProjectTargets`, `CMake.CoverageCleanWithoutGcovr`, `CMake.SanitizerProjectTargets`, `CMake.CoverageReleaseRequest`, `CMake.SanitizerReleaseRequest`, `CMake.MoccacheLauncherStable`.
- Nhóm D (chưa rõ nguyên nhân): `NTRIPHttpSessionTest`, `TestBaseClassesTest` (chỉ fail khi `-j 4`).
- Chạy một test: trong thư mục build, `ctest -R <tên test> --output-on-failure` (ví dụ `MockLinkSystemIdTest`, `SettingsPagesIconTest`). Hai test này là test mới của v2.0.5, không nằm trong danh sách fail ở trên.
- `tools/run_tests.py:52` có `BINARY_NAME` viết cứng. Quy trình DHH dùng ctest nên không bị ảnh hưởng; không sửa file này.

## Ranh giới an toàn

- Không nối flight controller hoặc xe thật. Chỉ dùng mô phỏng (MockLink; SITL của công cụ khác nếu được duyệt riêng).
- Không chạy binary đã build khi chưa chắc nó không ghi vào thư mục dữ liệu của app khác. Titan và QGC có thể dùng chung vị trí QSettings và thư mục dữ liệu nếu tên app trùng. Phải kiểm trước, bằng cách đọc mã và cấu hình, không đọc registry hay file cấu hình người dùng.
- Không đọc hay in giá trị API key thật, kể cả trong log và báo cáo.
- Không biên dịch bộ gửi thống kê hay telemetry tự động nào vào bản DHH, kể cả khi tắt mặc định (quy tắc chủ dự án 2026-12-21); tính năng người dùng tự bật hoặc chạy theo yêu cầu thì giữ như `PRIVACY.md` mô tả.
- Không làm việc khó hoàn tác (xóa dữ liệu, đổi cấu hình hệ thống, đẩy ra ngoài) khi chưa được duyệt.

## Dữ liệu cục bộ và cô lập

Mục tiêu: app DHH không đọc hay ghi dữ liệu của Titan, QGC hay dự án khác trên cùng máy (ví dụ prefs và thư mục dữ liệu của các app khác).

Phát hiện Phase 5a: build mặc định định nghĩa `QGC_DAILY_BUILD` (`src/CMakeLists.txt:186` khi `QGC_STABLE_BUILD` OFF, `cmake/CustomOptions.cmake:57`), nên ở chế độ thường `applicationName` là `DHHGroundControl Daily` (`src/QGCApplication.cc:94-100`). Từ v2.1.0, riêng bản phát hành của workflow `dhh-release.yml` là Stable (`QGC_STABLE_BUILD=ON`), nên `applicationName` của nó là `DHHGroundControl` (xem đoạn "Từ v2.1.0" dưới bảng); bản build mặc định và bản `dhh-dev.yml` vẫn là Daily. Chế độ test (T1, `--unittest`, `--simple-boot-test`) không có hậu tố này. Từ v2.0.4 tên hiển thị tách khỏi tên lưu: `applicationName` vẫn quyết định INI, cache, savePath và thư mục dữ liệu, còn `setApplicationDisplayName(QGC_APP_NAME)` đặt chữ người dùng thấy (`QGroundControl.appName`, thông báo, tiêu đề hộp thoại) nên không có "Daily". Không đổi `applicationName` thành tên hiển thị: cài đặt đã lưu sẽ mất.

Đường dẫn chế độ thường (đã thấy khi chạy thật, trừ dòng AppData/ParamCache):

| Loại | Đường dẫn |
|---|---|
| INI (QSettings) | `%APPDATA%\DHHGroundControl\DHHGroundControl Daily.ini` |
| Cache | `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl Daily` |
| savePath mặc định | `Documents\DHHGroundControl Daily` (trong OneDrive trên máy này) |
| AppData, ParamCache | `%APPDATA%\DHHGroundControl\DHHGroundControl Daily\...` (suy ra theo `applicationName`, chưa kiểm riêng) |

Đường dẫn chế độ test (T1, từ chương trình thử Qt): INI `%APPDATA%\DHHGroundControl\DHHGroundControl.ini`; AppData/ParamCache `%APPDATA%\DHHGroundControl\DHHGroundControl\...`; Cache/AppConfig `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl\...`.

Từ v2.1.0 (đã phát hành 2026-12-18, mục 16 của `CHANGES.md`), bản Stable dùng `applicationName` là `DHHGroundControl`: INI là `%APPDATA%\DHHGroundControl\DHHGroundControl.ini` (suy ra từ mã `QGCApplication.cc:99` và cách đặt tên INI của Qt; đường dẫn này chưa được đối chiếu riêng, nhưng bản v2.1.0 đã được chạy thật: chủ dự án báo đã cài đè lên v2.0.6 trên Windows và cấu hình được chép, còn Phase 5 chưa chạy lại cho Stable; lời chủ dự án, chưa kiểm riêng, xem mục 16 của `CHANGES.md`). Quy tắc cô lập của Phase 5 (không đụng dữ liệu của app khác) chưa kiểm cho bản Stable. Lần chạy Stable đầu tiên đọc INI Daily và chép sang INI Stable (`LegacyDataMigration::migrate`), nên đây là chỗ duy nhất bản Stable đọc dữ liệu của bản Daily:

- Trình tự: chuyển key AI từ INI Daily vào kho khóa; chép byte sang `<INI Stable>.tmp`, so SHA-256, kiểm `QSettings`, đổi tên; ghi marker `.migrated-from-daily` cạnh INI Stable. Kiểm khi chép: SHA-256 hai file khớp và file tạm đọc được bằng `QSettings` (không còn so số key). Kho khóa chưa dùng được mà INI Daily còn key AI: vẫn chép, mang theo các dòng key chưa vào được kho rồi gỡ chúng khỏi INI Daily (chuyển chỗ, không nhân đôi; `removeKeysFromOldIni`); `AISecrets` của Stable thử chuyển vào kho ở các lần mở sau. Thứ tự: đổi tên file tạm, ghi marker, rồi mới gỡ key khỏi INI Daily (`LegacyDataMigration.cc:159-171`). Ghi marker thất bại thì trả `Failed`, key vẫn ở INI Daily và thử lại lần mở sau; app bị tắt giữa lúc ghi marker và lúc gỡ key thì key nằm ở cả hai file. Không gỡ được khỏi INI Daily (file chỉ đọc) thì vẫn hoàn tất và ghi log. INI Stable có sẵn mà chưa có marker thì được giữ thành `.pre-migration`, `.pre-migration.2`, ...
- Không có INI Daily: vẫn ghi marker. Cài Stable trước rồi mới cài bản dev thì Stable không bao giờ nhập dữ liệu Daily; muốn nhập lại phải xóa marker bằng tay.
- INI Daily không bị xóa ở v2.1.0 (dự định xóa ở bản kế), trừ các dòng key AI chưa vào được kho khóa (gỡ sau khi chép). Sau lần chép, hai bản tách riêng cấu hình, không đồng bộ. Key AI dùng chung một chỗ trong kho khóa, nên "Clear settings" ở một bản xóa key của cả hai. Gỡ cài bằng tay xóa cả hai INI (cùng thư mục `%APPDATA%\DHHGroundControl`).
- Lỗi migration ghi ở log debug, category `Utilities.LegacyDataMigration`; riêng khi chép cấu hình thất bại còn một cảnh báo ở `QGCApplication.cc:129-132` (không in đường dẫn).
- Cache bản đồ: Stable dùng chung thư mục `QGCMapCache` của Daily nếu nó tồn tại (`LegacyDataMigration::mapCacheDir`, gọi ở `QGeoFileTileCacheQGC.cpp:190-191`), nên bộ bản đồ offline không mất và không bị chép; hai bản cùng ghi vào một cache.
- Thư mục lưu trên Android và iOS: "DHHGroundControl Daily" nếu thư mục đó đã tồn tại, ngược lại "DHHGroundControl" (`savePathAppFolder`).

- Trên máy này Documents nằm trong OneDrive, nên nội dung savePath mặc định sẽ đồng bộ lên cloud.
- Phase 5a (chế độ thường, build Debug `W:\build-dhh`, script `W:\.dhh-work\p5\`, log `p5\run.log`, snapshot `p5\pre`, `p5\post`, bằng chứng cục bộ ngoài git):
  - Lần 1 (INI ghi nhầm tên): FAIL. App tạo `Documents\DHHGroundControl Daily` trong OneDrive (10 thư mục rỗng, 0 file; đã xóa theo đồng ý của người dùng) và AutoConnect UDP mở link "UDP Link (AutoConnect)" (bind lỗi "The address is protected", không có xe nối).
  - Lần 2 (INI Daily có `[General] savePath=W:/.dhh-work/p5/data` và 5 khóa `[AutoConnect]` = false): hash prefs của app khác không đổi; dữ liệu của app khác trong `%APPDATA%`, các mẫu tên Temp và cache ngoài whitelist (`qtshadercache*`, `D3DSCache`) không đổi, không có `QGCMapCache*`; không tạo thư mục trong Documents (script báo một mục là mtime `%LOCALAPPDATA%\Temp`, do thư mục tạm của một công cụ lập trình chạy song song, không phải app); đóng bằng `CloseMainWindow`, thoát sạch, không lock hay `.mavlink`; với `--logging:Comms.LinkManager` có 0 dòng nối link.
  - Cách làm cho máy mới: chạy app một lần để nó tạo INI Daily, hoặc tạo INI đúng tên trước; đặt savePath ngoài OneDrive và tắt AutoConnect trong INI trước khi cắm thiết bị.
  - Hộp "Preferences" lần đầu vẫn hiện vì chưa chọn (suy ra từ `MainWindow.qml:31-33`, chưa quan sát).
- Phase 5 S7 (chế độ thường, MockLink ArduCopter trong bản Debug, 2026-12-11, thao tác bằng computer-use; `run-normal.ps1 -WaitSeconds 540`, app thoát sạch sau 541 s):
  - Cô lập: A1 hash prefs của app khác không đổi; A2 đạt; A3 đạt (các mục đổi ngoài app: mtime `%LOCALAPPDATA%\Temp` và thư mục tạm, cấu hình của các công cụ lập trình khác chạy song song trên máy; mã nguồn không nhắc các đường dẫn này); A4 đạt; A5 đạt (chỉ có link "ArduCopter MockLink", 3 kênh cho một link theo `MockLink.cc:535-547`, không có link AutoConnect). Hạn chế của A5: tên link chỉ lộ trong log khi ngắt hoặc lỗi (`LinkManager.cc:309` và các dòng retry), nên link còn mở lúc thoát không được đếm.
  - Chức năng: B1 telemetry (GPS 8, pin 55%, heading) đạt; B2 bảng tham số tải đủ, chỉ xem, đạt; B3 khung DHH AI có nhãn "AI read-only" và không có nút Execute, đạt có điều kiện vì chưa có key nên chưa thấy action bị chặn trên UI; B4 đạt bằng đọc mã (`AIChatController.cc:211-224`, `:1027-1040`, `:1143-1146`, `:1497-1503`, `kReadOnly` ở `AIChatController.h:75`, CMakeCache `DHH_AI_VEHICLE_COMMANDS=OFF`); B5 không arm, không ghi tham số, đạt có điều kiện (dựa trên ảnh chụp, không có log).
  - Cách làm: bật `showAIChatWidget` trong INI Daily. Phải bấm "Stop One MockLink" trước khi đóng app (xe đang nối thì app hỏi xác nhận khi đóng; suy ra từ `src/MainWindow/MainWindow.qml:273-318`, chưa quan sát).
  - Mạng (soát bằng đọc mã, chưa bắt gói tin): tra firmware ArduPilot qua HTTP khi nối xe, chỉ hiển thị (`APMFirmwarePlugin.cc:1124`); tile Google qua HTTP (`GoogleMapProvider.h:43`); `QGCVersionCheck` không chạy ở bản Daily (`QGCApplication.cc:410-414`; từ v2.1.0 cũng không chạy ở bản có repo cập nhật), tức app không GET `.version.txt` ở chế độ thường của build này; TitanUpdater chỉ chạy từ Help. INI có `PublicLog=true`; đã kiểm ở Phase 7: tự tải log lên chỉ áp dụng cho PX4, cần có email và phải bật ghi log, ArduPilot không bị.
  - Chưa kiểm: hành vi chặn action của AI trên giao diện khi có key, nội dung mạng thực tế.
- Quy tắc cho script: không bao giờ in hay sao lưu INI có key. `write-ini.ps1` dừng với lỗi (mã thoát thực tế là 1 do `Write-Error` và `$ErrorActionPreference = Stop`) nếu INI có `[AI]` hoặc khóa giống key/token/secret. Nhóm `[AI]` luôn bị chặn. INI Daily có khóa `RateKey` (giá trị `notset`) nên phải chạy với `-AllowKeys RateKey`.
- Đặt TEMP/TMP riêng chỉ đổi thư mục Temp, không đổi AppData hay Documents.
- Snapshot trước/sau (T5, chạy ở chế độ test): hash prefs của app khác (dự án khác, cùng máy) không đổi; dữ liệu của app khác trong `%APPDATA%` không đổi; trong `%TEMP%` mặc định, các mẫu tên app dùng (`*.mavlink`, `qgc-*.lock`, `titan_voice_input.wav`, `qgc_translated_metadata.json`, `*_unittest_*`) không đổi, còn mtime thư mục Temp, `%LOCALAPPDATA%\cache` và `D3DSCache` có đổi (cache shader dùng chung, không rõ tiến trình nào gây ra); dữ liệu mới chỉ nằm dưới `DHHGroundControl`. Kết quả này chưa áp dụng cho chế độ thường.

Rủi ro còn lại (chưa xử lý, không sửa mã):

- Bộ gỡ cài NSIS chạy `RMDir /r "$APPDATA\<ORG>"` (`cmake/install/CPack/CreateCPackNSIS.cmake:167`). Từ Phase 8 DHH có installer NSIS (org `DHHGroundControl`, không đụng dữ liệu của app khác): gỡ cài thủ công xóa `%APPDATA%\DHHGroundControl` (INI; từ v2.0.6 key AI nằm trong Credential Manager nên không bị xóa, xem "Key và dữ liệu"), nên sao lưu INI trước khi gỡ. Nâng cấp qua updater thì giữ dữ liệu.
- `_wipeOldCaches` xóa `%LOCALAPPDATA%\cache\QGCMapCache55|100|300` (`src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp:163-173`) đệ quy khi khởi động. Máy này không có các thư mục đó; máy có QGC thật sẽ mất cache bản đồ của QGC.
- Chế độ thường nhặt hoặc xóa `*.mavlink` mồ côi trong Temp (`src/Comms/MAVLinkProtocol.cc:388-415`). Một số file tên cố định nằm trong Temp, ví dụ `titan_voice_input.wav` (`src/AI/AIChatController.cc:1620-1621`). Dùng TEMP riêng để tránh.
- (Đã xử lý ở Phase 8) TitanUpdater từng trỏ tới repo Titan và có thể tải rồi chạy installer Titan. Bản build DHH (cờ `DHH_UPDATE_REPOSITORY=mrhim08/DHHGroundControl`) trỏ repo DHH, chỉ nhận link và digest đúng dạng. Các máy cài bản cũ (updater còn trỏ Titan) không dùng mục Help/Update và phải cài tay một lần. Rủi ro còn lại ở "Phát hành và cập nhật".
- Cache shader Qt `%LOCALAPPDATA%\cache\qtshadercache-*` dùng chung cho mọi app Qt.

Rủi ro bảo mật do 09 soát (chưa sửa; sửa mã cần quyết định riêng):

Cập nhật Phase 7 (chưa sửa mã). Các kết luận dưới đây có được bằng đọc mã và CMakeCache. Bản Release đã chạy thật nhưng không có xe, nên chạy không kiểm được các rủi ro này. Bản đề xuất gửi Titan nằm ở `.dhh-work/p7/titan-security-proposal.md` (chỉ soạn, chưa gửi; việc gửi cần người dùng duyệt).

Đã hết ở bản Release (kiểm bằng đọc mã và CMakeCache, không phải bằng chạy):

- Terrain `VerifyNone`: chỉ có khi `QT_DEBUG` (`src/Terrain/Providers/TerrainQueryCopernicus.cc:90-94`). Release build với `QT_NO_DEBUG` nên không còn. Bản Debug vẫn dính.

Còn ở bản Release:

- PX4 firmware tải qua HTTP rồi flash (`src/Vehicle/VehicleSetup/FirmwareUpgradeController.cc:354-358`). ArduPilot dùng HTTPS.
- UDP bind AnyIPv4 (`src/Comms/UDPLink.cc:347`, `:465-472`), kể cả link UDP thủ công, không chỉ AutoConnect. Máy trong cùng mạng giả được xe và nhận được lưu lượng GCS. Cấu hình không xóa được rủi ro này. Khi dùng SITL (hoặc SITL của công cụ khác nếu được duyệt) thì nối link thủ công tới 127.0.0.1.
- Với bản build trước Phase 8 (cờ mặc định): TitanUpdater gọi GitHub của Titan mỗi lần mở trang Help và mời cài installer Titan, loại không có khóa AI. Bản DHH từ Phase 8 gọi `api.github.com` của repo DHH và có allowlist (xem "Phát hành và cập nhật"); đã cập nhật thật v2.0.0 lên v2.0.2 và v2.0.2 lên v2.0.3 (chưa bắt gói tin).
- NTRIP mặc định không TLS (`src/Settings/NTRIP.SettingsGroup.json:59-64`): mật khẩu Basic và vị trí đi rõ.
- Camera `VerifyNone` (`src/Camera/VehicleCameraControl.cc:2243`) và đường dẫn ghép từ dữ liệu xe (`:116-122`, `:2197`).
- Tile Google và các nhà cung cấp khác qua HTTP (`src/QtLocationPlugin/Providers/GoogleMapProvider.h:43`).
- Kiểm phiên bản ArduPilot qua HTTP, chỉ hiển thị (`src/FirmwarePlugin/APM/APMFirmwarePlugin.cc:1124`).
- Tham số airframe tải về không được kiểm (`src/AutoPilotPlugins/APM/APMAirframeComponentController.cc:105`, `:137`).
- `ntripPassword` lưu plaintext trong INI (`src/Settings/NTRIP.SettingsGroup.json:35`). Key AI cũng plaintext trong INI ở baseline (người dùng khi đó chọn chỉ cảnh báo, không dùng Credential Manager); từ v2.0.6 (đã phát hành 2026-12-18) key AI nằm trong Credential Manager trên Windows và Android Keystore trên Android, còn Linux và macOS vẫn plaintext (xem "Key và dữ liệu").
- `includeVehicleState` mặc định bật, gửi vị trí xe sang Anthropic (`src/Settings/AI.SettingsGroup.json:23-28`).

Đã kiểm, không có vấn đề (bằng đọc mã và CMakeCache, không phải bằng chạy):

- NTRIP `ignoreSslErrors`: chỉ khi người dùng bật, có pin TOFU.
- Hàm trợ giúp không an toàn trong `QGCNetworkHelper`: không có nơi gọi.
- Kiểm phiên bản QGC: tắt ở bản Daily và, từ v2.1.0, ở mọi bản có repo cập nhật (`src/QGCApplication.cc:410-414`).
- `PublicLog=true` trong INI (đã kiểm xong): `MAVLinkLogManager` tự tải log lên chỉ áp dụng cho PX4, cần có email và cần bật ghi log. ArduPilot không bị ảnh hưởng.
- ADSB qua internet: mặc định tắt.

Cách ứng phó khi dùng ngoài hiện trường: xem mục "Hướng dẫn an toàn ngoài hiện trường".

## Bản Release cho hiện trường

Bản dùng để bay thực tế. Build Release, bản Daily, không đóng gói (Phase 7, v2.0.2 trở về trước; từ v2.1.0 bản phát hành của workflow là Stable, xem "Phát hành và cập nhật"). Đã build, cài và chạy thử (xem "Kết quả chạy thử" dưới đây).

Cách build (3 script trong `.dhh-work\p7\`, ngoài git, chạy theo thứ tự):

1. `configure-rel.cmd`: configure vào `build-dhh-rel` với `-DCMAKE_BUILD_TYPE=Release -DQGC_BUILD_TESTING=OFF -DQGC_APP_NAME=DHHGroundControl -DQGC_ORG_NAME=DHHGroundControl -DDHH_AI_VEHICLE_COMMANDS=OFF`. Lần đo: 264 s.
2. `build-rel.cmd`: `cmake --build build-dhh-rel --parallel`. Lần đo: 778 s.
3. `install-rel.cmd`: `cmake --install build-dhh-rel --prefix deploy-dhh --config Release`. Lần đo: 26 s.

Kết quả: thư mục `deploy-dhh`, file chạy `deploy-dhh\bin\DHHGroundControl.exe`, 1449 file, 537 MB (đếm bằng cách liệt kê file; dung lượng theo lần đo ban đầu).

- `cmake --install` ở đây chỉ chạy windeployqt. Không chạy CPack, không chạy NSIS, không tải gì từ mạng.
- Bản này (Phase 7) không dùng NSIS: chạy thẳng từ `deploy-dhh`. Bộ gỡ cài NSIS chạy `RMDir /r "$APPDATA\<ORG>"` (xem "Rủi ro còn lại"). Từ Phase 8, installer NSIS do workflow `dhh-release.yml` build (xem "Phát hành và cập nhật").
- Daily so với Stable (đoạn này là quyết định của Phase 7; từ v2.1.0 bản phát hành của workflow là Stable, xem "Phát hành và cập nhật". Các câu dưới đây tả bản Daily): giữ Daily (`QGC_STABLE_BUILD` mặc định OFF). Lý do: đường dẫn dữ liệu đã được kiểm và cô lập cho tên `DHHGroundControl Daily` (xem "Dữ liệu cục bộ và cô lập"), và `QGCVersionCheck` không chạy ở Daily (`src/QGCApplication.cc:410-414`). `.version.txt` còn giữ phiên bản của fork upstream và không được bản build DHH dùng: `QGCVersionCheck::start()` chỉ chạy khi không phải bản Daily (`#ifndef QGC_DAILY_BUILD`) và không có repo cập nhật (`UpdateRepository::suppressesVersionCheck`, từ v2.1.0). Bản phát hành Stable của v2.1.0 có repo cập nhật nên cũng không chạy; `.version.txt` không đổi. Bản Stable đổi tên ứng dụng nên đường dẫn dữ liệu của Phase 5 không còn đúng; đường dẫn mới và việc chép dữ liệu từ bản Daily ở "Dữ liệu cục bộ và cô lập" (chưa kiểm bằng chạy thật).
- MockLink chỉ có trong bản Debug. Bản Release không dùng được để thử bằng MockLink.
- Release cần `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF`. Kiểm trong CMakeCache của `build-dhh-rel` trước khi dùng.

Kết quả chạy thử (2026-12-12, script `.dhh-work/p7/run-normal-rel.ps1` chép từ bản của Phase 5; PATH dùng `deploy-dhh\bin`, không dùng Qt cài trên máy):

- Exe `deploy-dhh\bin\DHHGroundControl.exe`, SHA256 bắt đầu `2628BDF5`.
- `--simple-boot-test`: exit 0, 8,1 s. 07 đối chiếu danh sách thư mục trước và sau khi chạy, không thấy mục mới (`boot.log` không có danh sách này).
- Chế độ thường 45 s, không nối xe, đạt A1-A5: A1 hash prefs của app khác không đổi; A3 chỉ mtime Temp đổi; A4 EXITED_CLEAN, ExitCode 0; A5 0 link. INI giữ savePath và AutoConnect=false, không có `[AI]`; INI đã được sao lưu trước khi chạy.
- Lần chạy 45 s không mở trang Help và không bắt gói tin mạng. Bản này được build trước Phase 8 nên mở Help thì TitanUpdater gọi GitHub của Titan, và "không gọi về Titan" chỉ đúng khi không mở Help. Bản build từ Phase 8 trỏ repo DHH.
- Usage Tips mới: kiểm gián tiếp (QML đã sửa trước khi build exe; QML trong qrc bị nén nên không tìm được chuỗi). Chưa xem trên giao diện.
- Chưa kiểm: hành vi khi có xe trên bản Release (MockLink chỉ có ở bản Debug); các rủi ro bảo mật vẫn chỉ kiểm bằng đọc mã.

## Phát hành và cập nhật

Phase 8, đã commit và phát hành (2026-12-12). Workflow đã chạy trên GitHub: build-only v2.0.0 xanh; draft-release v2.0.0 (commit `a4ebfe7e7`) và v2.0.2 (commit `f3e02f631`) xanh, kèm bước cài, nâng cấp, gỡ thử installer và kiểm chữ ký APK. Chủ dự án đã Publish cả hai. v2.0.1 lỗi vì commit đã có tag v2.0.0, không phát hành. Xác nhận 2026-12-13: v2.0.3 (commit `81e010b5f`) đã phát hành và là Latest; CI biên dịch, cài, nâng cấp, gỡ bộ cài thành công; Windows cập nhật trong app từ v2.0.2 lên v2.0.3 thành công (exe 2.0.3.0); chủ dự án xác nhận trang Help, APK cài đè và icon Android ổn. Chưa kiểm: asset mới đối chiếu digest giữa draft và bản công khai; chưa bắt gói tin khi cập nhật; hiệu quả làm mới icon taskbar. Liên hệ ADS-B mới (mục 10 của `CHANGES.md`) chưa có trong v2.0.2.

Cách chạy workflow `DHH_Release`:

- Chỉ chạy bằng tay (`workflow_dispatch`) và chỉ thấy được khi file đã nằm trên `master` (nhánh mặc định). Tab Actions, chọn `DHH_Release`, hoặc `gh workflow run dhh-release.yml -f version=v2.0.0 -f mode=build-only`.
- Đầu vào `version` dạng `vX.Y.Z`, mỗi phần một chữ số; phải cao hơn mọi tag `v*` và release hiện có, tag chưa tồn tại trên `origin`. `mode` là `build-only` hoặc `draft-release`.
- Trước mỗi bản phát hành, kiểm các action mà `dhh-release.yml` và `dhh-dev.yml` ghim theo SHA. Không còn gì tự nhắc: PR nâng phiên bản của Dependabot đã tắt (mục 19 của `CHANGES.md`), và GitHub không cảnh báo lỗ hổng cho action ghim theo SHA.
  - Liệt kê: `git grep -h -o -E 'uses: [^ ]+' -- .github/workflows/dhh-release.yml .github/workflows/dhh-dev.yml | sort -u`.
  - Tra lỗ hổng: `gh api -X GET advisories -f ecosystem=actions -f affects=<action 1>,<action 2>`, tên action bỏ phần `@SHA`. Action có đường dẫn con thì tra cả tên gốc (`gradle/actions/setup-gradle` và `gradle/actions`), vì GitHub thường chỉ ghi lỗ hổng theo tên gốc.
  - So dải phiên bản bị lỗi với phiên bản của SHA đang ghim, lấy bằng `gh api --paginate 'repos/<owner>/<repo>/tags?per_page=100' --jq '.[]|select(.commit.sha=="<SHA>")|.name'` (chú thích sau `#` có thể chỉ là `v2`).
  - Có lỗ hổng chưa vá ở bản đang ghim, hoặc action sắp không chạy được nữa: nâng SHA ở cả hai file bằng một PR riêng, rồi chạy `build-only` của cả hai workflow. Chọn bản đã ra ít nhất 7 ngày (như `cooldown` trong `.github/dependabot.yml`), trừ khi cần gấp bản vá lỗ hổng. `build-only` bỏ qua job phát hành, nên `actions/download-artifact` và bước tạo release chỉ kiểm được ở lần phát hành kế tiếp.
  - Lần kiểm 2026-12-24: không bản đang ghim nào nằm trong dải lỗi đã công bố. Ngày 2026-12-25 nâng `softprops/action-gh-release` trong `dhh-dev.yml` từ v2.6.2 (Node 20, đã ngừng) lên v3.0.6 (Node 24); lý do chọn bản này ở mục 20 của `CHANGES.md`. Ngày 2026-12-26 bỏ action này, bản `dev` tạo bằng `gh release create` (mục 21 của `CHANGES.md`).
- Luôn chạy `build-only` trước: build Windows AMD64 (NSIS, `DHHGroundControl-installer-AMD64.exe`) và Android arm64 (`DHHGroundControl.apk`), kiểm CMakeCache, cài, nâng cấp và gỡ thử installer, kiểm APK. Không phát hành gì. Artifact giữ 7 ngày.
- Khi `build-only` xanh mới chạy `draft-release` (chỉ từ `master`): tạo release ở dạng draft kèm hai file. Tag chỉ được tạo khi người dùng bấm Publish trên GitHub. Agent không publish.
- Khi chủ dự án đã Publish và PR ghi nhận bản phát hành đã gộp vào `master`, đưa `development` lên theo: xem phần `DHH_Dev` bên dưới.
- Build dùng `-DQGC_APP_NAME=DHHGroundControl -DQGC_ORG_NAME=DHHGroundControl -DDHH_AI_VEHICLE_COMMANDS=OFF -DDHH_UPDATE_REPOSITORY=mrhim08/DHHGroundControl`. Từ v2.1.0 thêm `-DQGC_STABLE_BUILD=ON` (Stable; v2.0.6 trở về trước là Daily), và bước kiểm CMakeCache fail nếu một giá trị lệch hoặc `QGC_STABLE_BUILD` không phải `ON` (bước "Verify CMake cache" ở cả hai job của `dhh-release.yml`). Lý do chuyển: bản phát hành không còn tên " Daily", không còn nhãn ngày build và ngôn ngữ "(Test Only)"; đổi lại, lần chạy đầu phải chép cấu hình Daily (xem "Dữ liệu cục bộ và cô lập").
- Mỗi bản phát hành cần một commit mới: bước prepare dừng nếu `HEAD` đã có tag `v*` (một commit không mang hai phiên bản). Muốn phát hành lại thì đẩy một commit mới lên `master` rồi chạy lại.
- Workflow không gọi composite action của Titan, mọi `uses:` pin theo SHA, không dùng cache.
- Trên repo DHH đã tắt ba workflow `welcome.yml`, `pr-checks.yml`, `cache-cleanup-pr.yml` (trong cài đặt Actions, không sửa file) vì GitHub mặc định chặn `pull_request_target` trên repo công khai; không mở chặn vì lý do bảo mật. Khi lấy bản Titan có workflow mới dùng `pull_request_target` thì cũng tắt.
- Ngày 2026-12-15 đã tắt thêm trên origin 4 workflow Update Translations, Doxygen API Docs, Update PX4 Metadata, Stale Issues bằng `gh workflow disable` (không sửa file). Muốn bật lại thì `gh workflow enable`.

Workflow `DHH_Dev` (`.github/workflows/dhh-dev.yml`, từ v2.1.0; mục 16 của `CHANGES.md`): bản phát triển, làm theo `td-dev.yml` của Titan. Xem các lần đã chạy: `gh run list -R mrhim08/DHHGroundControl -w dhh-dev.yml`. Chế độ `publish-dev` chưa chạy tay lần nào.

- Chạy khi push lên nhánh `development`, hoặc chạy tay với đầu vào `mode`: `build-only` (build và kiểm, không phát hành gì) hoặc `publish-dev` (chỉ từ nhánh `development`; bước prepare fail ở nhánh khác).
- Build Daily (`QGC_STABLE_BUILD=OFF`, kiểm trong CMakeCache) cho Windows AMD64 (NSIS) và Android arm64, cùng secret, ghim `uses:` và các bước kiểm như `dhh-release.yml`. Tên asset giống bản phát hành (`DHHGroundControl-installer-AMD64.exe`, `DHHGroundControl.apk`) vì updater chọn asset theo tên.
- Khi phát hành, nó thay prerelease `dev`: xóa release và tag `dev` cũ, gắn tag `dev` (tag di động) vào commit vừa build, tạo prerelease có dòng `**Commit:** <sha>` trong thân; updater đọc dòng này (`TitanUpdater.cc:177`) và lấy release qua `tags/dev` (`:250`).
- Nhánh `development` phải chứa các tag `v*` (đưa lên bằng `master`, xem bên dưới) và commit phải đứng sau tag: bước prepare dùng `git describe --tags --match 'v[0-9]*'` và dừng nếu không thấy tag hoặc commit đúng vào tag, vì nếu không phiên bản build thành v0.0.0 hoặc trùng bản phát hành.
- Workflow kế thừa TD_Dev (`td-dev.yml`) đã chuyển sang chỉ `workflow_dispatch` trong bản này (bỏ trigger `push`), nên không cần tắt nó trong tab Actions và không chạy trùng với `DHH_Dev`. Ngày 2026-12-26 TD_Dev đã được tắt bằng cài đặt kho (`gh workflow disable`; bật lại bằng `gh workflow enable`), file `td-dev.yml` không sửa. Nhánh `development` và tag `dev` có từ 2026-12-18.
- Sau mỗi bản phát hành chính thức, đưa `development` lên bằng `master`: để nhánh cũ lại thì kênh Development mời cài bản cũ hơn bản Stable. Mỗi lần push lên `development` là một lần phát hành công khai bản `dev`, nên cần chủ dự án duyệt trước từng lần.
  - Lấy cả tag trước khi kiểm: `git fetch origin master development 'refs/tags/v*:refs/tags/v*'` (`git fetch origin` có thể bỏ sót tag tạo lúc Publish).
  - Chỉ đẩy khi `git describe --tags --match 'v[0-9]*' origin/master` ra `<tag mới>-<số>-g<sha>` (ra đúng tag mới nghĩa là PR ghi nhận bản phát hành chưa gộp) và `git merge-base --is-ancestor origin/development origin/master` đạt. Không đạt thì dừng và hỏi chủ dự án, không force-push.
  - Đẩy: `git push origin origin/master:refs/heads/development`.
  - Khi `DHH_Dev` xong: `gh release view dev -R mrhim08/DHHGroundControl` có dòng `**Commit:**` đúng commit vừa đẩy và đủ hai asset; `gh release list -R mrhim08/DHHGroundControl` vẫn ghi Latest ở bản chính thức. Job phát hành lỗi thì bản `dev` có thể tạm thời không còn: chạy lại bằng `gh run rerun <run-id> --failed -R mrhim08/DHHGroundControl` trong 7 ngày (hạn giữ artifact), chỉ với lần chạy mới nhất của `development`, vì chạy lại lần cũ sẽ đưa bản `dev` lùi về commit cũ.

Trạng thái v2.0.4: phát hành 2026-12-13 (mục 12 của `CHANGES.md`). Người dùng báo đã cài và thử, Windows hiện 2.0.4.0 (lời người dùng, chưa kiểm riêng). Thay đổi gói Python ở mục 13 của `CHANGES.md` đã vào v2.0.5 (phát hành 2026-12-17, PR #10).

Secret (Settings của repo, Actions secrets): `DHH_ANDROID_KEYSTORE_BASE64`, `DHH_ANDROID_KEYSTORE_PASSWORD`, `DHH_ANDROID_KEYSTORE_ALIAS`. Thiếu secret thì job Android FAIL, không có debug key thay thế. Keystore giải mã ra thư mục tạm của runner và bị xóa khi xong.

Sao lưu keystore: giữ bản sao ngoài GitHub (ngoài repo, ngoài máy build) cùng mật khẩu và alias. Mất key là các máy Android không cập nhật được nữa: APK ký bằng key khác không cài đè lên bản cũ được.

Package ID Android `io.github.mrhim08.dhhgroundcontrol` không đổi được nữa sau khi phát hành: đổi là thành app khác, mất dữ liệu và đường cập nhật.

Đánh số phiên bản:

- Bản đầu của DHH là `v2.0.0`. Updater so 3 số, nên bản đang cài `v1.1.0-N` (nền Titan) thấy `v2.0.0` là mới hơn.
- Tăng theo `vX.Y.Z`, không dùng hậu tố. Version lấy từ tag cục bộ do workflow tạo trong runner (không đẩy lên). Không đẩy tag `v*` của Titan hay upstream lên `origin` (như mục "Remote, nhánh và sync").

Hành vi của updater trong bản DHH:

- Kênh: `TitanUpdater::developmentChannelAvailable` (`TitanUpdater.cc:114-117`) gọi `UpdateRepository::hasDevelopmentChannel` (`UpdateRepository.cc:10-14`), true với `Titan-Dynamics/TitanGroundControl` và `mrhim08/DHHGroundControl` (từ v2.1.0; trước đó chỉ repo Titan). Với repo khác, trang Help ẩn link "Development build" và ô "Update from", constructor bỏ qua giá trị kênh đã lưu và `setChannel(Development)` không làm gì. Kênh Development của DHH lấy release `dev` do `dhh-dev.yml` tạo; release đó có từ 2026-12-18 (prerelease "Development Build", hai asset cùng tên như bản phát hành). Kênh này so theo commit, không theo phiên bản (`TitanUpdater.cc:201-205`): `development` cũ hơn bản phát hành thì app vẫn mời cài bản `dev` cũ hơn, nên nhánh phải đi theo mỗi bản phát hành (xem phần `DHH_Dev` ở trên). Chưa thử cập nhật qua kênh này trong app.
- Repo cập nhật cũng quyết định có chạy `QGCVersionCheck` không: `UpdateRepository::suppressesVersionCheck` true với mọi repo không rỗng, nên bản DHH (kể cả Stable) không gọi `.version.txt`.
- Link tải phải đúng `https://github.com/mrhim08/DHHGroundControl/releases/download/<tag>/<asset>`. Digest phải đúng dạng `sha256:` + 64 hex: thiếu digest thì nút Download bị ẩn trên Windows, sai dạng thì bị ẩn trên mọi nền tảng, và trang Help hiện lý do.
- Các máy đã cài bản cũ (updater còn trỏ Titan) phải cài tay một lần.
- Icon taskbar Windows: sau khi cài, icon có thể vẫn là icon cũ dù exe đã chứa icon DHH (đã gặp lúc kiểm thật). Làm mới cache icon bằng `ie4uinit.exe -show`, sau đó icon đúng. Bộ cài từ v2.0.3 gọi `SHChangeNotify` sau khi cài (`cmake/install/CPack/CreateCPackNSIS.cmake`); chưa kiểm hiệu quả trên taskbar thật.

Cảnh báo Dependabot:

- Đã đóng với lý do `not_used`, vì lúc đóng không sửa được bằng nâng gói:
  - Các gói đóng kèm trong `npm` ở `tools/release/package-lock.json` (các cảnh báo đóng ngày 2026-12-16; #166 promzard và #168 postcss-selector-parser đóng ngày 2026-12-24): DHH không chạy `tools/release`.
  - #167 pillow ở `tools/uv.lock` (đóng ngày 2026-12-24): chỉ `tools/terrain` và test của nó dùng Pillow, không chỗ nào gọi `ImageMath`, và workflow DHH chỉ cài nhóm `scripts`.
- Xem lại, mở lại nếu cần, khi: DHH bắt đầu chạy `tools/release`; `npm` đóng kèm bản đã vá của các gói đó; mã bắt đầu gọi `ImageMath`; hoặc Pillow có bản vá (khi đó nâng `tools/uv.lock` như mục 13 của `CHANGES.md`).

Rủi ro còn lại (09 nêu):

- Qt (aqtinstall) và Maven/Gradle tải về trong workflow không khóa hash.
- `harden-runner` chỉ ở chế độ `audit`, không chặn.
- Tải xong rồi mới chạy installer, có khoảng hở giữa hai lúc (TOCTOU) nên digest không bảo vệ tuyệt đối.
- Installer chưa ký Authenticode: SmartScreen sẽ cảnh báo khi cài.
- Không viết lại lịch sử git: tên dự án khác vẫn còn trong lịch sử commit cũ (repo public).

## Hướng dẫn an toàn ngoài hiện trường

Dựa trên các rủi ro "còn ở bản Release" ở trên. Bản Release chưa được dùng với xe ngoài hiện trường.

1. Không flash firmware khi đang dùng wifi công cộng (PX4 tải qua HTTP).
2. Tắt AutoConnect UDP chỉ giảm rủi ro. Link UDP thủ công vẫn bind mọi địa chỉ, nên ưu tiên USB/serial và chặn bằng Firewall. Đặt Windows Firewall profile Public để chặn UDP đi vào (chưa kiểm chứng).
3. Trang Help gọi `api.github.com` của repo DHH (không còn của Titan) mỗi lần mở. Bản cài trước Phase 8 vẫn gọi Titan: không bấm Download hay Install, cài tay bản mới.
4. Không cài bản cập nhật khi đang nối với xe. Cập nhật ở nhà, xong rồi mới ra hiện trường.
5. Bật 2FA hoặc passkey cho tài khoản GitHub chủ repo và rà danh sách collaborator: ai có quyền ghi (chạy workflow) thì phát hành được bản mà updater sẽ mời cài.
6. Tắt "Include Vehicle State". Với NTRIP thì bật TLS hoặc dùng đường 4G riêng.
7. Tải sẵn bản đồ và terrain offline trước khi ra hiện trường.
8. Key AI: từ v2.0.6 nằm trong kho khóa trên Windows và Android; trên Linux, macOS và trong INI của bản cũ (trước khi chuyển) vẫn là plaintext, nên không chép INI ra ngoài, không chia sẻ. Gỡ cài trên Windows không xóa key: bấm Remove ở trang DHH AI hoặc xóa trong Windows Credential Manager.

## Ranh giới AI

### Hiện trạng ở baseline, trước khi khóa (đã kiểm trong mã; số dòng là của baseline)

- Chat gọi `https://api.anthropic.com/v1/messages` (`src/AI/AIChatController.cc:694`), model cố định `claude-sonnet-5-5` (`:725`). Model id được ghi cứng trong mã và phải đổi khi Anthropic ngừng hỗ trợ model đó (id cũ `claude-sonnet-4-5-20250929` bị ngừng ngày 2026-11-30 và chat lỗi cho đến khi đổi). Không dùng tool use: model trả JSON `{message, actions[], confirmation_needed}` (`src/AI/AISystemPrompt.h:18-36`), parse trong `_processAIResponse` (`AIChatController.cc:923`; đoạn cắt JSON và đọc `message`, `actions` ở `:967-1024`).
- Mọi lệnh đi qua `_executeVehicleCommand` (`AIChatController.cc:1140`). Lệnh tới xe: arm, disarm, takeoff, emergency_stop, land, rtl, set_flight_mode, goto, fly_heading, change_altitude, set_speed, orbit, change_heading, pause/pause_mission, start_mission, goto_waypoint, set_parameter, set_servo. Chỉ đọc: get_parameter, wait, async_wait.
- `set_parameter` ghi Fact bất kỳ (`:1352`). `set_servo` gửi `MAV_CMD_DO_SET_SERVO` với PWM không giới hạn, chỉ kiểm kênh 1-16 (`:1408-1419`).
- Tự chạy không cần người bấm khi model đặt `confirmation_needed=false` (`:1049-1053`). Chỉ arm, disarm, takeoff, emergency_stop bị ép xác nhận, và chỉ khi `confirmDangerousCommands` bật (`:1033-1044`, `:1442-1448`).
- `AIChatController` được tạo cho mọi Vehicle (`src/Vehicle/Vehicle.cc:383`). Widget ẩn mặc định qua `showAIChatWidget` (`src/Settings/FlyView.SettingsGroup.json:96-101`, `default: false`). `executeCommand` là `Q_INVOKABLE` (`src/AI/AIChatController.h:74`).
- Giọng nói: Groq `https://api.groq.com/openai/v1/audio/transcriptions` (`AIChatController.cc:1720`). Văn bản nhận được đi tiếp đường chat, nên lệnh thoại cũng ra lệnh bay được.
- Key (ở baseline; từ v2.0.6 không còn như vậy, xem "Key và dữ liệu"): Fact `claudeApiKey`, `groqApiKey` nhóm `AI` (`src/Settings/AISettings.cc:7-8`, `AI.SettingsGroup.json`, số dòng của baseline), lưu bằng `QSettings::setValue` (`src/FactSystem/SettingsFact.cc:86`) ở định dạng INI (`src/QGCApplication.cc:104`, số dòng của baseline). Tức là plaintext, không mã hóa. Hai Fact này đã bị bỏ; key nằm ở `src/DhhSecrets/`.
- Log: `AI.ChatController` in nguyên body lỗi API ở mức warning (`:866`, `:1693`), và nội dung chat, tham số lệnh ở mức debug (`:257`, `:337`, `:927`, `:1519`).

### Quy tắc DHH (bắt buộc cho tới khi anh quyết khác)

- AI chỉ đọc telemetry, diễn giải cảnh báo, tra tài liệu.
- Đường gửi lệnh điều khiển, ghi tham số, điều khiển servo và mission của AI bị khóa lúc chạy; mã lệnh vẫn được biên dịch trong nhị phân (xem mục "Khóa AI chỉ đọc").
- Quy ước (chưa có cơ chế ép): chỉ chạy app và công bố bản build khi `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF`. Build ON không dùng cho DHH. Từ Phase 8, workflow `dhh-release.yml` có bước "Verify CMake cache" kiểm giá trị này (cùng `QGC_APP_NAME`, `QGC_ORG_NAME`, `DHH_UPDATE_REPOSITORY`; từ v2.1.0 còn đòi `QGC_STABLE_BUILD=ON`, trước đó đòi không phải Stable); các CI khác của Titan vẫn không kiểm.
- Không mở rộng khả năng AI (action mới, tool use, tự chạy) khi chưa được duyệt.

### Khóa AI chỉ đọc (đã triển khai; build Debug với option OFF exit 0; `AIChatControllerTest` (test đã sửa: sentinel chờ ack qua `sendMavCommandWithHandler`; nguyên nhân flaky cũ là `MavCommandQueue` bỏ im lặng `REQUEST_MESSAGE` trùng đang chờ ack, `MavCommandQueue.cc:315-333`) PASS 5/5 lần liên tiếp qua `ctest -R "^AIChatControllerTest$"` (18,5-28 giây); bộ `-L Unit` 340/358, 18 fail đều thuộc danh sách đã biết (chạy trước khi sửa test); chạy 3 tiến trình cùng test song song thì 2/3 fail do chung thư mục ParamCache theo tên test (hạ tầng test, không phải khóa AI); chưa kiểm chứng QML chạy thật, prompt thực tế gửi đi, bản build ON; xem `CHANGES.md`)

Đây là khóa lúc chạy. Mã lệnh bay vẫn được biên dịch và còn trong nhị phân; khóa chặn việc gọi chúng. Tùy chọn CMake `DHH_AI_VEHICLE_COMMANDS` mặc định OFF. Bật ON (`-DDHH_AI_VEHICLE_COMMANDS=ON`) thì trở về hành vi cũ của Titan, không được dùng cho bản phát hành DHH.

Phòng thủ nhiều lớp (allowlist khi OFF: `get_parameter`, `wait`, `async_wait`):

- L1. `src/AI/CMakeLists.txt` khai báo option và định nghĩa `DHH_AI_VEHICLE_COMMANDS` khi ON. Chốt ở `_executeVehicleCommand` (câu lệnh đầu tiên, trả false kèm `qCWarning`) và ở `executeCommand` (một action ngoài allowlist thì từ chối cả message, không chạy gì).
- L2. `_processAIResponse` xóa mọi action ngay sau khi parse khi OFF, nội dung message bắt đầu bằng `[AI read-only: no command sent]`, `requiresConfirmation` luôn false, nhánh auto-run không bao giờ chạy. Log chỉ ghi tên action, không ghi tham số.
- L3. `kAIReadOnlyPrompt` trong `src/AI/AISystemPrompt.h`: chỉ giải thích telemetry, cảnh báo, EKF, pin, tra tài liệu, trả `{"message": "..."}`. Khi OFF, `AIChatController.cc` (`_sendToClaudeAPI`) dùng prompt này cùng `aiKnowledgeReadOnly()` (`src/AI/AIKnowledgeBase.h`), hàm bỏ các dòng hướng dẫn ra lệnh khỏi knowledge base.
- L4. `src/FlyView/AIChatWidget.qml`: khi `readOnly` thì ẩn nút Execute và dòng "(Requires confirmation)", thêm nhãn "AI read-only" ở header. `AIChatController` có `Q_PROPERTY readOnly` (CONSTANT).
- L5. Test `AIChatControllerTest` (`test/AI/AIChatControllerTest.{h,cc}`, do `test-engineer` viết) chứng minh không có lệnh MAVLink nào tới MockLink khi OFF.
- Kèm theo: `wait` và `async_wait` kẹp `duration_s` trong 0-600 giây.

Việc còn lại: chưa có khóa ở `Vehicle.cc` và log; key đã chuyển sang kho khóa từ v2.0.6, đã phát hành 2026-12-18 (xem mục "Key và dữ liệu"); giọng nói Groq vẫn gửi văn bản vào đường chat (đã bị khóa lệnh như mọi tin nhắn khác).

### Audit khi sync upstream/Titan (bắt buộc cho mọi merge chạm `src/AI/`)

Sau mỗi merge, kiểm lại các điểm sau còn nguyên và khóa vẫn chặn được:

- `_executeVehicleCommand` trong `src/AI/AIChatController.cc`: cổng allowlist còn là câu lệnh đầu tiên; action mới của Titan không được lọt qua.
- `executeCommand`: vẫn từ chối cả message khi có action ngoài allowlist.
- `_processAIResponse`: vẫn xóa action ngay sau parse; nhánh auto-run không chạy.
- Prompt chỉ đọc: `kAIReadOnlyPrompt`, `aiKnowledgeReadOnly()` còn được dùng ở chỗ ghép prompt; kiểm không có schema hay hướng dẫn lệnh mới lọt vào knowledge base.
- `src/FlyView/AIChatWidget.qml`: nút Execute vẫn ẩn khi `readOnly`.
- Key AI: `AIChatController.cc` vẫn đọc key qua `aiSettings->secrets()`, không có Fact `claudeApiKey` hay `groqApiKey` quay lại, và hai lời gọi `clearStoredAISecrets()` còn trong `src/QGCApplication.cc`.
- `test/AI/`: `AIChatControllerTest` còn được đăng ký trong `test/CMakeLists.txt` và PASS khi build OFF.
- Nếu Titan thêm đường mới tới xe (action, tool use, `Vehicle` API gọi từ AI) thì phải đưa vào kiểm và báo.

Key và dữ liệu:

- Key Claude và Groq đã chuyển sang kho bí mật của hệ điều hành từ v2.0.6 (đã phát hành 2026-12-18; mục 15 của `CHANGES.md`): Windows Credential Manager, Android Keystore. Chưa làm: macOS Keychain; Linux và macOS vẫn ghi key plaintext vào INI (trang cài đặt nói rõ). Chủ dự án báo đã thử trên Windows với key thật và trên thiết bị Android trước khi phát hành (lời chủ dự án, chưa kiểm riêng); việc tự chuyển key cũ khi nâng cấp chỉ có unit test.
- Khác biệt có chủ ý với quy tắc Fact System: bí mật không đi qua `SettingsFact`, vì `SettingsFact` luôn ghi INI. Đừng thêm lại Fact cho key.
- Chuyển key lần đầu sau nâng cấp: giá trị trong INI được ghi vào kho khóa, đọc lại, so sánh, rồi xóa khỏi INI; bước nào lỗi thì key ở lại INI và trang cài đặt báo chưa chuyển xong.
- "Clear settings" (dòng lệnh, xóa ở lần khởi động sau, nâng phiên bản cài đặt) xóa cả hai key trong kho khóa qua `clearStoredAISecrets()` (`src/QGCApplication.cc`). Gỡ cài trên Windows không xóa credential: người dùng bấm Remove ở trang DHH AI, hoặc xóa trong Windows Credential Manager.
- Windows: tên credential không có tên ứng dụng của bản build, nên bản Daily và bản thường trên cùng máy dùng chung key, và xóa cài đặt ở bản này xóa key của bản kia. Khi thử bản Daily trên máy có bản thường cài sẵn, đừng bấm Remove hay xóa cài đặt nếu muốn giữ key.
- Android: key nằm trong `no_backup`, mã hóa bằng khóa Keystore; khóa bị vô hiệu vĩnh viễn thì key không đọc được và người dùng nhập lại. Cloud backup, device transfer và full backup loại trừ cả domain `file` và `root`.
- Không log body phản hồi và nội dung chat ở mức mặc định.
- Ghi rõ trong UI rằng trạng thái xe và vị trí được gửi tới Anthropic.

## Thương hiệu và giấy phép

- Logo, icon, màu thương hiệu đã đổi sang bộ nhận diện DHH Rev01 (xem "Danh sách móc" và mục 9 của `CHANGES.md`). Chưa đổi trong mã nguồn: giá trị mặc định của `QGC_APP_NAME` và các thông tin branding khác, package Android; package Android của DHH đặt qua cờ configure (xem "Phát hành và cập nhật"). Build DHH được phép đặt tên qua cờ configure `-DQGC_APP_NAME` và `-DQGC_ORG_NAME` (xem mục "Build và toolchain").
- `_program/LICENSE_REGISTER.md` ghi QGC là "Apache-2.0 / GPL-3.0 dual", chưa xác minh. Việc cần kiểm trước P4.
- Giữ nguyên `LICENSE`, `NOTICE` và credit của upstream và Titan.

## Tài liệu và commit

- Commit theo Conventional Commits như `AGENTS.md` (ví dụ `docs(dhh): ...`, `chore(sync): ...`).
- `DHH_AGENTS.md` và `CHANGES.md` nằm ở gốc repo. `CHANGES.md` ghi từng thay đổi DHH so với baseline để giữ khi sync.
- `.office/` và `.dhh-work/` không commit (đã nằm trong `.git/info/exclude`).
- Không sửa `AGENTS.md` và `TITAN_AGENTS.md` để ghi quy ước DHH; ghi vào file này.

## Câu hỏi mở

1. Phân vai chức năng giữa Planner riêng và DHHGroundControl.
2. Có giữ giọng nói Groq không (gửi âm thanh ra ngoài).
3. Sau này có cho phép chế độ "AI đề xuất lệnh, người tự thao tác" không.
4. Tên và package chính thức (D5) và thời điểm rebrand. Logo, icon, màu đã áp bộ nhận diện Rev01.
5. Giấy phép thực tế áp dụng khi phát hành (Apache-2.0 hay GPL-3.0) và tác động tới bản phát hành.
6. Có duyệt đưa thiết kế khóa AI (L1-L5) lên trước P3 không.
