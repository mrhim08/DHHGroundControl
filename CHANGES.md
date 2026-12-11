# CHANGES.md

Các thay đổi của DHH so với baseline `dhh-baseline-2026-12-09` (TitanGroundControl v1.1.0). Giữ nguyên các mục này khi sync từ Titan. Quy trình audit xem `DHH_AGENTS.md`.

## 1. Khóa Titan AI về chế độ chỉ đọc

- Tùy chọn CMake `DHH_AI_VEHICLE_COMMANDS`, mặc định OFF (`src/AI/CMakeLists.txt`). OFF thì AI chỉ được dùng `get_parameter`, `wait`, `async_wait`.
- Đây là khóa lúc chạy, không phải loại mã khỏi bản build: mã lệnh bay vẫn được biên dịch và còn trong nhị phân.
- File đã đổi: `src/AI/CMakeLists.txt`, `src/AI/AIChatController.{h,cc}` (chốt ở `_executeVehicleCommand`, `executeCommand`, `_processAIResponse`; thuộc tính `readOnly`; kẹp `duration_s` của `wait`/`async_wait` trong 0-600 giây), `src/AI/AISystemPrompt.h` (`kAIReadOnlyPrompt`), `src/AI/AIKnowledgeBase.h` (`aiKnowledgeReadOnly()`), `src/FlyView/AIChatWidget.qml` (ẩn nút Execute, nhãn "AI read-only").
- Test hợp đồng: `test/AI/AIChatControllerTest.{h,cc}`, đăng ký trong `test/CMakeLists.txt`.
- Bật lại lệnh (không dùng cho bản DHH): `-DDHH_AI_VEHICLE_COMMANDS=ON`.
- Trạng thái kiểm chứng: build Debug với option OFF exit 0; `AIChatControllerTest` (test đã sửa: sentinel chờ ack qua `sendMavCommandWithHandler`; nguyên nhân flaky cũ là `MavCommandQueue` bỏ im lặng `REQUEST_MESSAGE` trùng đang chờ ack, `MavCommandQueue.cc:315-333`) PASS 5/5 lần liên tiếp qua `ctest -R "^AIChatControllerTest$"` (18,5-28 giây); bộ `-L Unit` 340/358, 18 fail đều thuộc danh sách đã biết (chạy trước khi sửa test); chạy 3 tiến trình cùng test song song thì 2/3 fail do chung thư mục ParamCache theo tên test (hạ tầng test, không phải khóa AI); chưa kiểm chứng QML chạy thật, prompt thực tế gửi đi, bản build ON.
- Việc còn thiếu: CI/release chưa có bước kiểm `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF`; chỉ chạy và công bố bản OFF mới là quy ước.

## 2. Đổi tổ chức thành `DHHRCLab` (đã được mục 3 thay thế cho build DHH)

- Truyền lúc configure: `-DQGC_ORG_NAME=DHHRCLab` (biến định nghĩa ở `cmake/CustomOptions.cmake`). Không sửa file CMake.
- Giá trị này có trong `W:\build\CMakeCache.txt` (build cũ) (`QGC_ORG_NAME:STRING=DHHRCLab`). Ảnh hưởng tới vị trí QSettings và thư mục dữ liệu chưa được kiểm chứng.

## 3. Tách thư mục dữ liệu (Phase 4)

- Không sửa mã nguồn. Cờ configure, không đổi branding (D5): `-DQGC_APP_NAME=DHHGroundControl -DQGC_ORG_NAME=DHHGroundControl`, thư mục build `W:\build-dhh`. Script nằm trong `.dhh-work\` (git loại trừ).
- Đường dẫn dữ liệu của chế độ test, không có hậu tố Daily (từ chương trình thử Qt; chế độ thường là `DHHGroundControl Daily`, xem mục 4): INI `%APPDATA%\DHHGroundControl\DHHGroundControl.ini`; AppData/ParamCache `%APPDATA%\DHHGroundControl\DHHGroundControl\...`; Cache/AppConfig `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl\...`; savePath chế độ test ở Temp.
- Đã kiểm bằng chạy thật: `ctest -N` 359 test như cũ; `-L Unit` 341/358, 17 fail thuộc danh sách đã biết; `AIChatControllerTest` 3/3 (log cục bộ `.dhh-work\p4\aichat-ctest.txt`); `--simple-boot-test` exit 0 (log cục bộ `.dhh-work\p4\simpleboot2.log`); cả hai log nằm ngoài git; snapshot trước/sau cho thấy `DHHVSP.prefs` và `%APPDATA%\DHHRCLab` không đổi, các mẫu tên app dùng trong `%TEMP%` mặc định không đổi (mtime thư mục Temp, `%LOCALAPPDATA%\cache`, `D3DSCache` có đổi do cache shader dùng chung). `LoggingQmlBindingTest` pass ở Phase 4, từng fail ở Phase 2 (xem `DHH_AGENTS.md`). Danh sách test fail đã biết cũng ở `DHH_AGENTS.md`.
- Chưa kiểm chứng ở Phase 4: chế độ thường (`--simple-boot-test` chạy ở chế độ test, savePath ở Temp), SITL, QML chạy thật.

## 4. Chạy chế độ thường (Phase 5a, 2026-12-11)

- Không sửa mã. Build mặc định định nghĩa `QGC_DAILY_BUILD` nên ở chế độ thường `applicationName` là `DHHGroundControl Daily` (`src/CMakeLists.txt:185`, `cmake/CustomOptions.cmake:57`, `src/QGCApplication.cc:88-95`). Đường dẫn thật: INI `%APPDATA%\DHHGroundControl\DHHGroundControl Daily.ini`; cache `%LOCALAPPDATA%\DHHGroundControl\DHHGroundControl Daily`; savePath mặc định `Documents\DHHGroundControl Daily` (trong OneDrive). Đường dẫn ở mục 3 là của chế độ test.
- Lần 1 (INI ghi nhầm tên) FAIL: app tạo 10 thư mục rỗng trong OneDrive (đã xóa theo đồng ý của người dùng) và AutoConnect UDP mở link, không có xe nối.
- Lần 2 (INI Daily: savePath ngoài OneDrive, AutoConnect tắt) đạt: `DHHVSP.prefs` không đổi, `%APPDATA%\DHHRCLab` và mẫu tên Temp không đổi, không thư mục mới trong Documents, thoát sạch, 0 dòng nối link. Bằng chứng cục bộ ở `.dhh-work\p5\` (ngoài git). Chi tiết ở `DHH_AGENTS.md`.
- Chưa kiểm ở 5a: MockLink, SITL, AI widget trên giao diện, tile bản đồ.
- Phase 5 S7 (MockLink ArduCopter, chế độ thường, 541 s, thoát sạch): cô lập A1-A5 đạt; telemetry và bảng tham số (chỉ xem) đạt; khung Titan AI có nhãn "AI read-only", không có Execute (đạt có điều kiện: chưa có key nên chưa thấy action bị chặn trên UI); không arm, không ghi tham số (đạt có điều kiện: chỉ có ảnh chụp). `QGCVersionCheck` không chạy ở bản Daily (`QGCApplication.cc:377-379`). Chưa kiểm: nội dung mạng, tải log lên `logs.px4.io` (INI có `PublicLog=true`). Rủi ro bảo mật 09 soát (chưa sửa) ở `DHH_AGENTS.md`.
- Rủi ro bổ sung: `_wipeOldCaches` xóa đệ quy `%LOCALAPPDATA%\cache\QGCMapCache55|100|300` khi khởi động (`src/QtLocationPlugin/QGeoFileTileCacheQGC.cpp:163-173`); máy có QGC thật sẽ mất cache bản đồ của QGC.
- Rủi ro còn lại: bộ gỡ cài NSIS xóa `$APPDATA\<ORG>`; `_wipeOldCaches`; dọn `*.mavlink` trong Temp; TitanUpdater trỏ repo Titan; cache shader Qt dùng chung. Chi tiết ở `DHH_AGENTS.md`, mục "Dữ liệu cục bộ và cô lập".

## 5. Phase 6 (2026-12-11)

- Thêm quy trình lấy cập nhật từ Titan; bỏ SITL theo quyết định 2026-12-11. Danh sách 13 file móc (kiểm 2026-12-11) ở `DHH_AGENTS.md` mục "Lấy cập nhật từ Titan".

## 6. Phase 7 (đang làm)

- Usage Tips chỉ đọc: `src/AppSettings/AISettings.qml` (dòng 133 và 140) đổi sang câu hỏi chỉ đọc. Test `test/AI/AISettingsReadOnlyTipsTest.cmake`, đăng ký trong `test/AI/CMakeLists.txt` (`add_test`, nhãn Unit); fail ở bản cũ, pass ở bản mới.
- Bản Release Daily cho hiện trường: build bằng 3 script ngoài git, kết quả ở `deploy-dhh` (1449 file); không dùng NSIS; đã chạy thật 2026-12-12 không có xe (exe SHA256 bắt đầu `2628BDF5`; `--simple-boot-test` exit 0 trong 8,1 s (07 đối chiếu danh sách thư mục trước và sau, không thấy mục mới); chế độ thường 45 s đạt A1-A5, thoát sạch, 0 link; lần chạy này không mở trang Help và không bắt gói tin, mở Help thì TitanUpdater gọi GitHub của Titan, nên "không gọi về Titan" chỉ đúng khi không mở Help); chưa kiểm khi có xe, rủi ro bảo mật vẫn chỉ kiểm bằng đọc mã. Xem `DHH_AGENTS.md` mục "Bản Release cho hiện trường".
- Soát bảo mật bản Release và hướng dẫn hiện trường: xem `DHH_AGENTS.md`. Terrain `VerifyNone` đã hết ở Release; các mục khác còn, chưa sửa mã. Bản đề xuất gửi Titan đã soạn, chưa gửi.
- PR #2: https://github.com/mrhim08/DHHGroundControl/pull/2, vào `master`, chưa merge.
- Danh sách móc tăng từ 13 lên 15 file.
