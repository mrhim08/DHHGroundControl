# CHANGES.md

Các thay đổi của DHH so với baseline `dhh-baseline-2026-12-09` (TitanGroundControl v1.1.0). Giữ nguyên các mục này khi sync từ Titan. Quy trình audit xem `DHH_AGENTS.md`.

## 1. Khóa Titan AI về chế độ chỉ đọc

- Tùy chọn CMake `DHH_AI_VEHICLE_COMMANDS`, mặc định OFF (`src/AI/CMakeLists.txt`). OFF thì AI chỉ được dùng `get_parameter`, `wait`, `async_wait`.
- Đây là khóa lúc chạy, không phải loại mã khỏi bản build: mã lệnh bay vẫn được biên dịch và còn trong nhị phân.
- File đã đổi: `src/AI/CMakeLists.txt`, `src/AI/AIChatController.{h,cc}` (chốt ở `_executeVehicleCommand`, `executeCommand`, `_processAIResponse`; thuộc tính `readOnly`; kẹp `duration_s` của `wait`/`async_wait` trong 0-600 giây), `src/AI/AISystemPrompt.h` (`kAIReadOnlyPrompt`), `src/AI/AIKnowledgeBase.h` (`aiKnowledgeReadOnly()`), `src/FlyView/AIChatWidget.qml` (ẩn nút Execute, nhãn "AI read-only").
- Test hợp đồng: `test/AI/AIChatControllerTest.{h,cc}`, đăng ký trong `test/CMakeLists.txt`.
- Bật lại lệnh (không dùng cho bản DHH): `-DDHH_AI_VEHICLE_COMMANDS=ON`.
- Trạng thái kiểm chứng: build Debug với option OFF exit 0; `AIChatControllerTest` (test đã sửa: sentinel chờ ack qua `sendMavCommandWithHandler`; nguyên nhân flaky cũ là `MavCommandQueue` bỏ im lặng `REQUEST_MESSAGE` trùng đang chờ ack, `MavCommandQueue.cc:315-333`) PASS 5/5 lần liên tiếp qua `ctest -R "^AIChatControllerTest$"` (18,5-28 giây); bộ `-L Unit` 340/358, 18 fail đều thuộc danh sách đã biết (chạy trước khi sửa test); chạy 3 tiến trình cùng test song song thì 2/3 fail do chung thư mục ParamCache theo tên test (hạ tầng test, không phải khóa AI); chưa kiểm chứng QML chạy thật, prompt thực tế gửi đi, bản build ON.
- Kiểm cờ: từ Phase 8 chỉ `.github/workflows/dhh-release.yml` có bước kiểm `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF` (bước "Verify CMake cache"); các workflow khác của Titan thì không. Ngoài workflow đó, chỉ chạy và công bố bản OFF mới là quy ước.

## 2. Tên tổ chức (mục lịch sử, đã được mục 3 thay thế)

- Mục lịch sử: build cũ dùng một tên tổ chức khác; build DHH dùng `-DQGC_ORG_NAME=DHHGroundControl` (biến định nghĩa ở `cmake/CustomOptions.cmake`, truyền lúc configure, không sửa file CMake).

## 3. Tách thư mục dữ liệu (Phase 4)

- Không sửa mã nguồn. Cờ configure, không đổi branding (D5): `-DQGC_APP_NAME=DHHGroundControl -DQGC_ORG_NAME=DHHGroundControl`, thư mục build `W:\build-dhh`. Script nằm trong `.dhh-work\` (git loại trừ).
- Đường dẫn dữ liệu của chế độ test, không có hậu tố Daily (từ chương trình thử Qt; chế độ thường là `DHHGroundControl Daily`, xem mục 4): INI `%APPDATA%\DHHGroundControl\DHHGroundControl.ini`; AppData/ParamCache `%APPDATA%\DHHGroundControl\DHHGroundControl\...`; Cache/AppConfig `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl\...`; savePath chế độ test ở Temp.
- Đã kiểm bằng chạy thật: `ctest -N` 359 test như cũ; `-L Unit` 341/358, 17 fail thuộc danh sách đã biết; `AIChatControllerTest` 3/3 (log cục bộ `.dhh-work\p4\aichat-ctest.txt`); `--simple-boot-test` exit 0 (log cục bộ `.dhh-work\p4\simpleboot2.log`); cả hai log nằm ngoài git; snapshot trước/sau cho thấy prefs của app khác và dữ liệu của app khác trong `%APPDATA%` không đổi, các mẫu tên app dùng trong `%TEMP%` mặc định không đổi (mtime thư mục Temp, `%LOCALAPPDATA%\cache`, `D3DSCache` có đổi do cache shader dùng chung). `LoggingQmlBindingTest` pass ở Phase 4, từng fail ở Phase 2 (xem `DHH_AGENTS.md`). Danh sách test fail đã biết cũng ở `DHH_AGENTS.md`.
- Chưa kiểm chứng ở Phase 4: chế độ thường (`--simple-boot-test` chạy ở chế độ test, savePath ở Temp), SITL, QML chạy thật.

## 4. Chạy chế độ thường (Phase 5a, 2026-12-11)

- Không sửa mã. Build mặc định định nghĩa `QGC_DAILY_BUILD` nên ở chế độ thường `applicationName` là `DHHGroundControl Daily` (`src/CMakeLists.txt:185`, `cmake/CustomOptions.cmake:57`, `src/QGCApplication.cc:88-95`). Đường dẫn thật: INI `%APPDATA%\DHHGroundControl\DHHGroundControl Daily.ini`; cache `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl Daily`; savePath mặc định `Documents\DHHGroundControl Daily` (trong OneDrive). Đường dẫn ở mục 3 là của chế độ test.
- Lần 1 (INI ghi nhầm tên) FAIL: app tạo 10 thư mục rỗng trong OneDrive (đã xóa theo đồng ý của người dùng) và AutoConnect UDP mở link, không có xe nối.
- Lần 2 (INI Daily: savePath ngoài OneDrive, AutoConnect tắt) đạt: prefs của app khác không đổi, dữ liệu của app khác trong `%APPDATA%` và mẫu tên Temp không đổi, không thư mục mới trong Documents, thoát sạch, 0 dòng nối link. Bằng chứng cục bộ ở `.dhh-work\p5\` (ngoài git). Chi tiết ở `DHH_AGENTS.md`.
- Chưa kiểm ở 5a: MockLink, SITL, AI widget trên giao diện, tile bản đồ.
- Phase 5 S7 (MockLink ArduCopter, chế độ thường, 541 s, thoát sạch): cô lập A1-A5 đạt; telemetry và bảng tham số (chỉ xem) đạt; khung Titan AI có nhãn "AI read-only", không có Execute (đạt có điều kiện: chưa có key nên chưa thấy action bị chặn trên UI); không arm, không ghi tham số (đạt có điều kiện: chỉ có ảnh chụp). `QGCVersionCheck` không chạy ở bản Daily (`QGCApplication.cc:380-382`). Chưa kiểm: nội dung mạng, tải log lên `logs.px4.io` (INI có `PublicLog=true`). Rủi ro bảo mật 09 soát (chưa sửa) ở `DHH_AGENTS.md`.
- Rủi ro bổ sung: `_wipeOldCaches` xóa đệ quy `%LOCALAPPDATA%\cache\QGCMapCache55|100|300` khi khởi động (`src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp:163-173`); máy có QGC thật sẽ mất cache bản đồ của QGC.
- Rủi ro còn lại: bộ gỡ cài NSIS xóa `$APPDATA\<ORG>`; `_wipeOldCaches`; dọn `*.mavlink` trong Temp; TitanUpdater trỏ repo Titan (đã xử lý ở Phase 8, mục 7); cache shader Qt dùng chung. Chi tiết ở `DHH_AGENTS.md`, mục "Dữ liệu cục bộ và cô lập".

## 5. Phase 6 (2026-12-11)

- Thêm quy trình lấy cập nhật từ Titan; bỏ SITL theo quyết định 2026-12-11. Danh sách 13 file móc (kiểm 2026-12-11) ở `DHH_AGENTS.md` mục "Lấy cập nhật từ Titan".

## 6. Phase 7 (đã phát hành v2.0.2)

- Usage Tips chỉ đọc: `src/AppSettings/AISettings.qml` (dòng 133 và 140) đổi sang câu hỏi chỉ đọc. Test `test/AI/AISettingsReadOnlyTipsTest.cmake`, đăng ký trong `test/AI/CMakeLists.txt` (`add_test`, nhãn Unit); fail ở bản cũ, pass ở bản mới.
- Bản Release Daily cho hiện trường: build bằng 3 script ngoài git, kết quả ở `deploy-dhh` (1449 file); không dùng NSIS; đã chạy thật 2026-12-12 không có xe (exe SHA256 bắt đầu `2628BDF5`; `--simple-boot-test` exit 0 trong 8,1 s (07 đối chiếu danh sách thư mục trước và sau, không thấy mục mới); chế độ thường 45 s đạt A1-A5, thoát sạch, 0 link; lần chạy này không mở trang Help và không bắt gói tin, bản này build trước Phase 8 nên mở Help thì TitanUpdater gọi GitHub của Titan, "không gọi về Titan" chỉ đúng khi không mở Help; bản build từ Phase 8 trỏ repo DHH); chưa kiểm khi có xe, rủi ro bảo mật vẫn chỉ kiểm bằng đọc mã. Xem `DHH_AGENTS.md` mục "Bản Release cho hiện trường".
- Soát bảo mật bản Release và hướng dẫn hiện trường: xem `DHH_AGENTS.md`. Terrain `VerifyNone` đã hết ở Release; các mục khác còn, chưa sửa mã. Bản đề xuất gửi Titan đã soạn, chưa gửi.
- PR #2: https://github.com/mrhim08/DHHGroundControl/pull/2, vào `master`; đã merge và phát hành trong v2.0.2.
- Danh sách móc tăng từ 13 lên 15 file.

## 7. Phase 8: phát hành và updater của DHH

- Updater trỏ repo DHH: cờ CMake `DHH_UPDATE_REPOSITORY` (mặc định repo Titan; sai dạng `owner/name` thì configure báo lỗi) ở `src/TitanUpdater/CMakeLists.txt`. `src/TitanUpdater/TitanUpdater.{h,cc}` lấy repo từ macro, tên asset theo `QGC_APP_NAME`, allowlist link `https://github.com/<repo>/releases/download/<tag>/<asset>`, digest phải đúng dạng `sha256:` + 64 hex (thiếu digest thì chặn trên Windows, sai dạng thì chặn mọi nền tảng), thêm `Release::assetProblem` và `downloadBlockedReason`. `src/TitanUpdater/TitanHelpSection.qml` ẩn nút Download và hiện lý do.
- `deploy/windows/verify-installer.ps1` đọc `QGC_ORG_NAME` (mặc định `QGroundControl`).
- Test `test/TitanUpdater/TitanUpdaterTest.{h,cc}` sửa và mở rộng: 41/41 pass trên build có cờ DHH.
- Workflow `.github/workflows/dhh-release.yml` (file riêng của DHH): chạy tay, `version` dạng `vX.Y.Z`, `mode` là `build-only` hoặc `draft-release`; build Windows AMD64 (NSIS) và Android arm64 (package `io.github.mrhim08.dhhgroundcontrol`), kiểm CMakeCache, không dùng composite action của Titan, `uses:` pin SHA, không cache, key ký Android lấy từ secret (thiếu thì FAIL, không có debug key), keystore xóa khi xong, chỉ phát hành từ `master`, release ở dạng draft để người dùng tự Publish. Workflow chỉ chạy được sau khi file nằm trên `master`.
- Quyết định: bản đầu là `v2.0.0` (updater so 3 số, `v1.1.0-N` thấy bản này mới hơn); chỉ có kênh Stable (Development báo không có bản); máy cài bản cũ phải cài tay một lần; gỡ cài NSIS thủ công xóa `%APPDATA%\DHHGroundControl`, nâng cấp qua updater thì giữ dữ liệu; installer chưa ký Authenticode (SmartScreen cảnh báo); không viết lại lịch sử git.
- Rủi ro còn lại: Qt (aqtinstall) và Maven/Gradle tải về không khóa hash; `harden-runner` chỉ ở chế độ audit; tải xong rồi mới chạy installer (TOCTOU).
- Đã chạy trên GitHub (2026-12-12): build-only v2.0.0 xanh; draft-release v2.0.0 (commit `a4ebfe7e7`) và v2.0.2 (commit `f3e02f631`) xanh, gồm bước cài, nâng cấp và gỡ thử installer, kiểm chữ ký APK. Chủ dự án đã Publish cả hai (v2.0.3 là Latest từ 2026-12-13, xem mục 11). v2.0.1 chạy lỗi vì commit đã có tag v2.0.0, không phát hành; từ đó có bước chặn ở prepare.
- Windows: cài v2.0.0 thật, trang Help báo đúng phiên bản và repo DHH; cập nhật trong app từ v2.0.0 lên v2.0.2 thành công (exe đã cài là 2.0.2.0).
- Chưa kiểm: asset v2.0.2 chỉ đối chiếu digest giữa draft và bản công khai, chưa tải về băm; chưa bắt gói tin khi cập nhật; bộ cài thật chưa xác nhận hình ảnh riêng. Đã xác nhận (2026-12-13, chủ dự án): APK cài đè và icon Android ổn, xem mục 11.
- Danh sách móc tăng từ 15 lên 23 file. Xem `DHH_AGENTS.md` mục "Phát hành và cập nhật".

## 8. Tên hiển thị DHH AI và README

- Mọi chuỗi người dùng thấy "Titan AI" đổi thành "DHH AI": tên mục cài đặt, nhãn và thông báo trong khung chat, mô tả cài đặt, câu AI tự xưng trong prompt chỉ đọc, thông báo thiếu key. Từ khóa tìm kiếm có thêm "dhh ai". Không đổi tên class/file, khóa INI, tên group, `translations/*.ts`, `TITAN_AGENTS.md`. Các file đổi được thêm vào "Danh sách móc" trong `DHH_AGENTS.md`.
- `README.md` viết lại thành trang giới thiệu của DHHGroundControl (tải về, thay đổi của DHH, tính năng kế thừa từ Titan, cách lấy bản mới, ghi công và giấy phép).
- Ảnh chụp màn hình đã bỏ khỏi `README.md` (ảnh `.github/assets/screenshot.jpg` là của Titan, còn nhãn Titan và nút lệnh bay); file ảnh giữ nguyên, sẽ thêm lại khi có ảnh từ bản DHH.
- Danh sách móc sau thay đổi này: 28 file (`git diff --name-only $(git merge-base HEAD titan/master) HEAD`), thêm `README.md` và 4 file Settings/Pages.
- Chưa build lại và chưa chạy test sau thay đổi này. Không có test nào so chuỗi đã đổi.

## 9. Bộ nhận diện DHH Rev01

- Logo, icon và màu của DHHGroundControl thay cho logo Titan/QGC. Cách làm: ghi đè nội dung file, giữ nguyên tên file cũ, nên không phải sửa tham chiếu trong mã và CMake.
- Logo toolbar: `resources/td_full_logo_{black,white}.png`. Logo trong app: `resources/QGCLogoFull.{png,svg}`, `QGCLogoArrow.svg`, `QGCLogoWhite.svg`. Màn hình chờ: `resources/SplashScreen.png`. Icon app: `resources/icons/qgroundcontrol.{ico,png}`.
- Bộ cài Windows: `deploy/windows/installheader.bmp`, `deploy/windows/WindowsQGC.ico`. macOS: `deploy/macos/qgroundcontrol.icns`. Linux: `deploy/linux/QGroundControl.svg`, `QGroundControl_256.png`. Chưa đổi icon iOS.
- Android: `android/res/drawable-*/icon.png` và `android/res/mipmap-*/ic_launcher.png` (6 mật độ). Adaptive icon dùng hai vector mới `ic_launcher_foreground.xml` và `ic_launcher_monochrome.xml` (hình DHH không có ô nền, nằm trọn trong vòng tròn giữa 66dp của khung 108dp), `mipmap-anydpi-v26/ic_launcher.xml` trỏ sang hai file đó.
- Màu: nền adaptive icon `#4B2C6D` thành `#08365F` (xanh đậm); nền splash Android `#000000` thành `#26292E`; `brandPrimary` trong `src/QmlControls/QGCPalette.cc` từ `#834514` thành `#F79421` (cam, cả hai theme; nền trạng thái toolbar lấy màu này khi chưa nối xe). `brandAccent` giữ nguyên (`#FFB868`, `#E47516`). Các màu khác của bộ: xanh DHH `#0F5CA7`, cyan `#00B8FF`.
- Không đổi: tên app và tổ chức (vẫn đặt bằng cờ `-DQGC_APP_NAME`, `-DQGC_ORG_NAME`), giá trị mặc định của cờ CMake, tên class/file/khóa INI, dòng ghi công và giấy phép.
- Các file này nằm trong "Danh sách móc" của `DHH_AGENTS.md`: khi lấy bản Titan, giữ bản DHH. Danh sách móc tăng từ 28 lên 60 file.
- Workflow `dhh-release.yml` có bước mới: mỗi bản phát hành cần một commit mới; bước prepare dừng nếu `HEAD` đã có tag `v*`.
- Chưa kiểm: hình ảnh trong bộ cài thật (đã cài, chưa xác nhận riêng), cửa sổ app thật. Đã kiểm: icon trên máy Android thật (chủ dự án xác nhận ổn ngày 2026-12-13, xem mục 11), build Debug, boot test, `AIChatControllerTest`, `TitanUpdaterTest`, `AppSettingsTest`, icon trong file exe, và ảnh dựng thử của logo, SVG, icon Android. Chữ trắng trên nền `#F79421` của trạng thái toolbar (theme tối) có tỉ lệ tương phản thấp hơn mức 4,5:1 cho chữ thường. Đã tính (WCAG, nền đã trộn độ mờ 0,7 với nền cửa sổ): theme sáng, chữ `#333333`, cũ 3,43 thành mới 7,06; theme tối, chữ trắng, cũ 9,53 thành mới 3,84, đạt mức 3:1 cho chữ lớn. Không đổi màu chữ.

## 10. Liên hệ trong User-Agent của nguồn ADS-B internet

- Liên hệ gửi trong User-Agent (`kContact` trong `src/TitanAdsb/AdsbInternetSource.cc`) đổi từ Titan sang DHH: link repo DHH và email của chủ dự án. Từ v2.0.6 chỉ còn link repo DHH, đã bỏ email. Chỉnh ở v2.0.5: User-Agent này gửi cho mọi máy chủ ADS-B internet, kể cả adsb.fi mặc định (`AdsbInternetSource.cc:289`), không chỉ adsb.lol. Nguồn ADS-B internet mặc định tắt.
- Khi lấy bản Titan, giữ liên hệ DHH (chỉ link repo, không có email) ở `kContact`. File này nằm trong "Danh sách móc" của `DHH_AGENTS.md`.
- Chưa có trong v2.0.2 (phát hành 2026-12-12); vào bản sau. Bản v2.0.5 trở về trước còn gửi email trong User-Agent; bỏ email ở v2.0.6 (mục 15).

## 11. v2.0.3

- Bản DHH bỏ kênh Development: repo DHH không có release `dev`. `TitanUpdater::developmentChannelAvailable` chỉ true với repo `Titan-Dynamics/TitanGroundControl`; ở repo khác trang Help ẩn link "Development build" và ô "Update from", kênh luôn là Stable (bỏ qua giá trị đã lưu) và `setChannel(Development)` bị từ chối. Bản build Titan giữ nguyên hành vi. Đã kiểm bằng `TitanUpdaterTest` (3 test mới).
- Bộ cài gọi `SHChangeNotify` sau khi cài để làm mới icon (`cmake/install/CPack/CreateCPackNSIS.cmake`). Chưa kiểm hiệu quả trên taskbar thật.
- Trên repo DHH đã tắt ba workflow `welcome.yml`, `pr-checks.yml`, `cache-cleanup-pr.yml` vì GitHub mặc định chặn `pull_request_target` trên repo công khai. Tắt trong cài đặt Actions, không sửa file; không mở chặn vì lý do bảo mật.
- Đã xác nhận (2026-12-13): v2.0.3 (commit `81e010b5f`) đã phát hành và là Latest; CI biên dịch, cài, nâng cấp và gỡ bộ cài thành công; Windows cập nhật trong app từ v2.0.2 lên v2.0.3 thành công (exe 2.0.3.0). Chủ dự án xác nhận trang Help, APK cài đè và icon Android ổn. Hiệu quả làm mới icon taskbar vẫn chưa kiểm được.

## 12. v2.0.4

- Tách tên hiển thị khỏi tên lưu: `src/QGCApplication.cc` giữ `applicationName` (có hậu tố " Daily" ở bản daily) để đặt file INI, cache và thư mục lưu, và thêm `setApplicationDisplayName(QGC_APP_NAME)`. Chữ người dùng thấy (`QGroundControl.appName` trong QML, thông báo của `ParameterManager`, `MissionController`, các complex item, `MultiVehicleManager`, `QGCVersionCheck`, `TitanUpdater`, `LinkInterface`, tiêu đề hộp thoại, tên tài liệu KML) lấy từ `applicationDisplayName()`, nên chỉ hiện "DHHGroundControl".
- "Titan HUD" đổi thành "DHH HUD" ở tên lựa chọn bảng đồng hồ (`src/Settings/FlyView.SettingsGroup.json`) và mô tả overlay video (`src/Settings/Video.SettingsGroup.json`). Không đổi `enumValues`, giá trị mặc định, tên file/class, chú thích mã.
- Chữ "Daily" còn lại có chủ ý: tên file INI và thư mục dữ liệu (`src/Settings/AppSettings.cc`), tên thư mục trong hộp chọn file Android (`src/QmlControls/QGCFileDialogController.cc`, `src/Android/AndroidInterface.cc`), User-Agent (`QGCNetworkClient.cc`, `AdsbInternetSource.cc`, `TitanUpdater.cc`). Đổi các chỗ này sẽ làm mất cài đặt đã lưu hoặc đổi đường dẫn thật.
- Test: `AppSettingsTest`, `FlyViewSettingsTest` (5 test mới, viết riêng: 3 trong `AppSettingsTest`, 2 trong `FlyViewSettingsTest`). Test chạy với tên app của chế độ unit test nên không đi qua nhánh `QGC_DAILY_BUILD`; dòng tính `applicationName` không bị sửa.

## 13. Cập nhật gói Python của bộ công cụ

Vào v2.0.5 (đã phát hành 2026-12-17).

- Nâng 7 gói trong `tools/uv.lock` đang có cảnh báo bảo mật: certifi 2026.5.20 thành 2026.11.20, brotli 1.2.0 thành 1.2.1, soupsieve 2.10 thành 4.1.4, brotlicffi 1.2.0.1 thành 1.2.1.0, pillow 12.3.0 thành 13.0.0, virtualenv 21.7.13 thành 21.17.4, filelock 3.29.0 thành 4.5.1 (đúng các phiên bản upstream đang khóa). Làm bằng `uv lock --upgrade-package <gói>==<phiên bản>` cho từng gói, không nâng toàn bộ.
- Bị kéo theo: distlib 0.4.0 thành 0.4.5 và packaging 26.2 thành 26.4 (virtualenv 21.17.4 đòi `distlib>=0.4.3`, `packaging>=26.3`). Bị bỏ vì chỉ dành cho Python dưới 3.11: exceptiongroup, tomli, numpy 2.2.6, rpds-py 0.30.0, và mục pillow 12.3.0 (lock từng có hai mục pillow, 12.3.0 cho Python dưới 3.11 và 13.0.0 cho 3.11 trở lên). aqtinstall giữ nguyên commit đã khóa.
- Yêu cầu Python của bộ công cụ: `requires-python` trong `tools/pyproject.toml` từ `>=3.10` thành `>=3.11.5`, vì soupsieve 4.1.4 đòi 3.11.5 trở lên và pillow 13 đòi 3.11 trở lên. Đặt `>=3.11` thì lock tách nhánh và gài beautifulsoup4 4.6.3 (năm 2018) cho 3.11.0 đến 3.11.4. `tools/.python-version` từ 3.10 thành 3.12 (phiên bản CI và bản phát hành DHH dùng).
- Chưa đổi ở v2.0.5 (ở v2.0.6, mục 15, chỉ `cmake/modules/PythonVenv.cmake` được sửa; `ruff.toml`, `pyrightconfig.json` và `ci-scripts.yml` giữ nguyên có chủ ý): `ruff.toml` (`target-version`), `pyrightconfig.json` (`pythonVersion`) vẫn ghi 3.10, và ma trận Python trong `.github/workflows/ci-scripts.yml` vẫn có 3.10 (job đó sẽ không dựng được môi trường từ lock mới); job thứ hai dùng Python 3.10 ở `ci-scripts.yml:185` cũng chưa đổi. Workflow này chỉ chạy tay (`workflow_dispatch`), DHH không dùng. `cmake/modules/PythonVenv.cmake:86-94` vẫn kiểm và báo >=3.10, nên máy có Python 3.10 đến 3.11.4 qua bước kiểm rồi lỗi ở `uv sync`.
- Ba file `tools/uv.lock`, `tools/pyproject.toml`, `tools/.python-version` nằm trong "Danh sách móc" của `DHH_AGENTS.md` (79 lên 82 file).
- Đã kiểm (2026-12-15, Windows, Python 3.12.10): `tools/tests` trước và sau khi nâng đều 1213 test, 1181 pass, 15 fail, 17 skip, cùng tên test fail (15 fail có sẵn, không do thay đổi này). `install_python.py` nhóm scripts và qt exit 0. aqt tải và giải nén được một archive Qt nhỏ (LZMA, không phải brotli). brotli kiểm bằng vòng nén/giải nén qua py7zr. Chưa kiểm: brotlicffi (chỉ cài trên PyPy), Python 3.11.x, một lượt build phát hành đầy đủ với lock mới.

## 14. v2.0.5

Đã phát hành 2026-12-17 (PR #10).

- Logo toolbar: hai PNG `resources/td_full_logo_black.png` và `resources/td_full_logo_white.png` cắt từ 1800x400 còn 1305x249. Trong `src/Toolbar/FlyViewToolBar.qml`, `_logoHeight` từ 0.7 thành 0.55 chiều cao toolbar và tỷ lệ từ 4.5 thành 5.24. Chữ cao hơn khoảng 26%; bề ngang logo từ 3.15 thành 2.88 lần chiều cao toolbar. Hai PNG và tỷ lệ trong QML phải đi cùng nhau. Icon trang General (`src/AppSettings/pages/SettingsPages.json`): `cog.svg` thay `QGCLogoWhite.svg`.
- MockLink (chỉ mã giả lập và test, `src/Comms/MockLink/MockLink.cc`, `MockLink.h`): bộ đếm system id quay vòng trong 128..254. Trước đó, chạy nhiều test trong một tiến trình thì id lên 255 (trùng id của GCS) rồi 0 và crash. Test mới `MockLinkSystemIdTest` (đỏ 7/12 ca trước khi sửa, xanh sau khi sửa) và `SettingsPagesIconTest` (đã chứng minh đỏ khi icon không tồn tại).
- npm: `package-lock.json` ở gốc (vite 8.4.4 và các gói khác) về 0 cảnh báo. `tools/release/package-lock.json` hết mức critical, còn 2 high và 22 moderate; gốc là các gói đóng sẵn trong gói npm. DHH không dùng `tools/release`. Đã kiểm trên Node 20.19.1: `docs:test` 15/15, `docs:build`, release test 9/9. Chưa kiểm trên Node 24.
- Thêm `CODE_SIGNING.md` và `PRIVACY.md` (tiếng Anh, gốc repo; README có liên kết). Bộ cài Windows chưa ký số và chưa có kế hoạch ký (chủ dự án quyết 2026-12-16). `PRIVACY.md` dựa trên đọc mã, không phải bắt gói mạng.
- Sửa mục 10 ở trên (User-Agent có liên hệ gửi cho mọi máy chủ ADS-B internet).
- 13 file mới vào "Danh sách móc" của `DHH_AGENTS.md` (82 lên 95 file).
- Đã kiểm: (2026-12-16, Windows, Debug) bộ `-L Unit` trước khi sửa 341/359, sau khi sửa 340/361. 18 test lỗi sẵn vẫn lỗi như cũ. Ba test lỗi thêm ở lượt chạy song song (`TestBaseClassesTest`, `GPSReceiverSettingsTest`, `SurveyComplexItemTest`) đều đạt 3/3 khi chạy riêng, nên xếp là chập chờn. `JsonResourceAuditTest` chạy trực tiếp đạt 3/3 (khoảng 2 phút, quá giới hạn 60 giây của ctest). `GimbalControllerDeltaYawTest` và `GimbalControllerBasicsTest` với `--unittest-stress:10` và `:7` đều thoát 0; trước khi sửa, chạy lặp kiểu này crash 0xC0000005. Chưa kiểm: logo và icon trong cửa sổ app thật, boot test trên máy phát triển.

## 15. v2.0.6

Đã phát hành 2026-12-18 (PR #12 và PR #13). Bản này có hai phần. Phần thứ hai (key AI vào kho khóa của hệ điều hành) nằm ở cuối mục.

- ADS-B: User-Agent gửi tới các máy chủ ADS-B internet chỉ còn link repo DHH, đã bỏ email (`kContact` trong `src/TitanAdsb/AdsbInternetSource.cc`, xem mục 10).
- Android: `android:allowBackup` trong `android/AndroidManifest.xml` đổi từ `true` thành `false`. Bản cũ có thể đã tạo bản sao lưu đám mây chứa file cài đặt (kể cả API key nhập trong app); đổi này không xóa các bản đó, nên key cũ cần được thu hồi và tạo lại. Cài đặt app không được khôi phục khi sang máy mới. Xem `PRIVACY.md`.
- Python: điều kiện kiểm và thông báo phiên bản trong `cmake/modules/PythonVenv.cmake` sửa thành 3.11.5 cho khớp `requires-python >=3.11.5`. `ruff.toml` (`py310`) và `pyrightconfig.json` (`3.10`) giữ nguyên có chủ ý: mức lint là bản Python thấp nhất mà một script phải chạy được, và `tools/moccache.py` chạy bằng Python hệ thống mà `_qgc_verify_moccache_python` trong `cmake/Helpers.cmake` chấp nhận từ 3.10, không phụ thuộc `requires-python` của venv. `.github/workflows/ci-scripts.yml` và `.github/ci-overview.md` cũng giữ nguyên có chủ ý: workflow cũ, chỉ chạy tay, DHH không dùng.
- MockLink: dùng hằng số có tên thay cho số 128 viết lặp lại (mục 14; không đổi hành vi).
- Test: `SettingsPagesIconTest` được đơn giản hóa.
- Logo toolbar: `anchors.rightMargin` của logo trong `src/Toolbar/FlyViewToolBar.qml` bằng `_logoMargin - _logoEmptyRight`, với `_logoEmptyRight` là `_logoWidth * 0.028` khi dùng ảnh trắng (`_logoIsWhite`) và 0 khi dùng ảnh đen. PNG trắng có khoảng 2.84% cột trống ở mép phải nên cần chỉnh; PNG đen chỉ 0.15%, giữ lề `_logoMargin` như cũ.
- Danh sách móc của `DHH_AGENTS.md` thêm `android/AndroidManifest.xml` (thuộc tính `allowBackup`), `cmake/modules/PythonVenv.cmake` và ghi chú lề phải logo (95 lên 97 file).

Phần thứ hai: key Claude và Groq chuyển từ file cài đặt sang kho khóa của hệ điều hành.

- Module mới `src/DhhSecrets/`. `SecretBackend` là giao diện; các backend: Windows Credential Manager (credential kiểu generic, tên đích `DHHGroundControl/AI/<tên>`, `WindowsCredentialBackend.cc`), Android Keystore (`android/src/org/mavlink/qgroundcontrol/DhhSecretStore.java`: AES-256-GCM, file mã hóa trong `no_backup/dhh_secrets/`), file cài đặt thường trên nền tảng khác (Linux, macOS: key vẫn là chữ thường trong INI và trang cài đặt nói rõ điều này), và backend trong bộ nhớ cho unit test và simple boot test. `AISecrets` (`AISettings.secrets`) là đối tượng QML thấy: QML chỉ biết key có hay không, loại kho và trạng thái chuyển; không bao giờ thấy giá trị key. Chỉ C++ đọc được key (`claudeKey()`, `groqKey()`).
- Hai Fact `claudeApiKey` và `groqApiKey` bị bỏ khỏi `src/Settings/AISettings.h`, `AISettings.cc` và `AI.SettingsGroup.json`. Đây là khác biệt có chủ ý với quy tắc Fact System: bí mật không đi qua `SettingsFact`, vì `SettingsFact` luôn ghi INI. `src/AppSettings/AISettings.qml` thay ô Fact bằng ô nhập, nút Save, nút Remove và dòng trạng thái (cho mỗi key); `src/FlyView/AIChatWidget.qml` dùng `secrets.hasClaudeKey`.
- Chuyển key ở lần khởi động đầu sau khi nâng cấp: giá trị trong INI được ghi vào kho khóa, đọc lại, so sánh, rồi mới xóa khỏi INI. Bước nào lỗi thì key ở lại INI (app vẫn dùng được key đó) và trang cài đặt báo chưa chuyển xong. Trên nền tảng dùng file cài đặt thì không có việc chuyển.
- "Clear settings" (dòng lệnh, xóa ở lần khởi động sau, nâng phiên bản cài đặt) giờ xóa cả hai key trong kho khóa (`clearStoredAISecrets()` trong `src/DhhSecrets/ClearStoredAISecrets.cc`, gọi ở `src/QGCApplication.cc`). Gỡ cài trên Windows không xóa credential (chúng nằm trong Credential Manager của người dùng Windows): xóa bằng nút Remove ở trang DHH AI, hoặc trong Windows Credential Manager (mục `DHHGroundControl/AI/claudeApiKey` và `DHHGroundControl/AI/groqApiKey`).
- Windows: tên credential không có tên ứng dụng của bản build, nên bản Daily và bản thường trên cùng máy dùng chung key đã lưu, và xóa cài đặt ở bản này cũng xóa key của bản kia.
- Android: `android/res/xml/data_extraction_rules.xml` (cloud backup và device transfer) và `android/res/xml/backup_rules.xml` (full backup) loại trừ cả hai domain `file` và `root`, nên không file nào của app, kể cả cài đặt, sang máy khác; cùng với `allowBackup="false"` của phần một. Key không đọc được nữa nếu khóa trong Keystore bị vô hiệu vĩnh viễn; người dùng nhập lại. Luật giữ R8 cho `DhhSecretStore` ở `android/proguard-rules.pro`.
- Khóa lệnh AI (chat chỉ đọc) không đổi: `src/AI/AIChatController.cc` chỉ khác một dòng include, năm dòng đọc key hoặc connect và hai dòng model và `max_tokens` (bullet kế tiếp), nên các số dòng sau dòng 7 của file này dịch thêm 1.
- Chat AI lỗi ở mọi yêu cầu vì model `claude-sonnet-4-5-20250929` ghi cứng trong `src/AI/AIChatController.cc` đã bị Anthropic ngừng (2026-11-30). Đã thay bằng `claude-sonnet-5-5` và nâng `max_tokens` từ 4096 lên 16000 (model mới bật thinking mặc định, thinking dùng chung ngân sách này). Lỗi do chủ dự án phát hiện khi kiểm tay bản v2.0.6. Chỉ hai dòng này đổi; khóa lệnh AI giữ nguyên.
- Danh sách móc của `DHH_AGENTS.md` thêm 32 file (97 lên 129 file); số dòng trích dẫn `AIChatController.cc`, `AISettings.qml`, `QGCApplication.cc`, `src/CMakeLists.txt` và `AI.SettingsGroup.json` trong file đó được sửa theo mã hiện tại. `PRIVACY.md` mô tả nơi lưu key theo từng nền tảng.
- Đã kiểm (2026-12-17, Windows, Debug): từng ý ở trên được đối chiếu bằng đọc mã và diff. Test của module trong `test/DhhSecrets/` đạt: `AISecretsTest` 33, `SecretMigrationTest` 19, `PlainSettingsBackendTest` 6; `AIChatControllerTest` 8 (5 lần chạy). Các test chỉ dùng backend giả hoặc backend trong bộ nhớ và một INI tạm. `ctest -L Unit`: 17 lỗi trên 364 test, mọi tên đều đã lỗi ở baseline trước thay đổi này, không có lỗi mới. `--simple-boot-test` và unit test không đụng các mục Windows Credential Manager (kiểm bằng các mục mẫu, đã xóa sau đó). Chủ dự án báo đã kiểm tay trước khi phát hành (lời chủ dự án, chưa kiểm riêng): trên Windows với bản build của CI, trang cài đặt AI mới, lưu key, khởi động lại, các mục trong Windows Credential Manager, nút Remove, và chat với `claude-sonnet-5-5` qua SITL; trên Android, chủ dự án báo đã thử xong. Chưa kiểm trên máy thật, kể cả sau khi phát hành: việc tự chuyển key cũ từ file cài đặt khi nâng cấp (máy thử không có key cũ; chỉ có unit test) và Android lint cho hai file luật sao lưu.
