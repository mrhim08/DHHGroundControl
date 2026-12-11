# DHH_AGENTS.md

Hướng dẫn cho agent làm việc trên DHHGroundControl, fork của TitanGroundControl thuộc chương trình DHH RC Lab.

## Mục đích và thứ tự đọc

Đọc theo thứ tự `AGENTS.md` -> `TITAN_AGENTS.md` -> `DHH_AGENTS.md`. Ba file bổ sung nhau. Khi mâu thuẫn ở phần liên quan đến DHH (remote, sync, thương hiệu, AI, an toàn), `DHH_AGENTS.md` thắng. Phần còn lại theo hai file kia.

Tài liệu chương trình nằm ngoài repo, ở thư mục `_program` cạnh thư mục dự án: `README.md`, `PROJECTS.md`, `UPSTREAM_REGISTRY.md`, `BLOCKERS.md`, `MASTER_ROADMAP.md`, `LICENSE_REGISTER.md`. Agent của dự án đọc được nhưng không sửa `_program`.

## Mục tiêu dự án

DHHGroundControl là trạm điều khiển mặt đất (GCS) đa nền tảng (Windows, Linux, macOS, Android) của DHH, dựa trên QGroundControl qua TitanGroundControl. Chuỗi fork: `DHHGroundControl` <- `TitanGroundControl` (Titan-Dynamics) <- `QGroundControl` (mavlink).

## Định vị so với DHHPlanner

- DHHPlanner là bản Mission Planner của DHH (kế thừa TitanPlanner, .NET, chỉ Windows). Đây là sản phẩm chính hiện tại.
- DHHGroundControl đi sau DHHPlanner trong lộ trình.
- Phân vai chức năng chi tiết giữa hai sản phẩm chưa chốt (xem Câu hỏi mở). Không tự quyết tính năng nào thuộc sản phẩm nào.

## Trạng thái và lộ trình

Nguồn: `_program/MASTER_ROADMAP.md:14`.

| Pha | Nội dung | Trạng thái |
|---|---|---|
| P1 | Clone, baseline, khảo sát | Đang làm |
| P2 | Cài toolchain, build | Bị chặn bởi blocker D3 |
| P3 | Nhận diện thương hiệu, rebrand, khóa AI | Chưa làm |
| P4 | Phát hành (cần license rõ và AI đã khóa) | Chưa làm |

Blocker mở: D3 (toolchain), D5 (chưa có bộ nhận diện chính thức), T1 (Titan AI ra được lệnh bay). Chi tiết ở `_program/BLOCKERS.md`.

## Remote, nhánh và sync

- Remote: `origin` = `mrhim08/DHHGroundControl` (private); `titan` = `Titan-Dynamics/TitanGroundControl`; `upstream` = `mavlink/qgroundcontrol`.
- Nhánh chính là `master` (theo Titan).
- Baseline: tag local `dhh-baseline-2026-12-09` = `cab53fc87663` (`titan/master`, TitanGroundControl v1.1.0). Upstream tại thời điểm đó: `fa62c7453`, merge-base `c535d1de`.
- Chỉ sync qua `titan`. `upstream` chỉ để tham chiếu. Không merge tự động.

Quy trình sync (theo `_program/README.md:26-33`):

1. Tag mốc `pre-sync-YYYY-MM-DD`.
2. `git switch -c sync/YYYY-MM-DD`.
3. `git merge titan/master` (merge thường, giải xung đột bằng tay).
4. Build và test trên nhánh sync.
5. Cập nhật `UPSTREAM_REGISTRY.md` (do phiên chương trình làm, không phải agent dự án).
6. Rollback bằng tag: `git reset --hard` chỉ cho nhánh cục bộ chưa push; nhánh đã push dùng `git revert -m 1 <merge>`.

Khi merge từ Titan, áp dụng thêm bước audit ở mục "Syncing with Upstream" của `TITAN_AGENTS.md` (bước 4 và bước 6) cho các thay đổi của Titan. Giữ nguyên các thay đổi DHH ghi trong `CHANGES.md` (file này sẽ tạo khi có thay đổi mã đầu tiên).

Quy tắc push:

- Chỉ push lên `origin`.
- Không force-push.
- Không push lên `titan` hay `upstream`.
- Không xóa nhánh hoặc tag khi chưa được duyệt.
- Không đẩy tag của upstream lên `origin` (không dùng `--tags` hay `--follow-tags`), lý do như `TITAN_AGENTS.md` mục Syncing bước 8: tag `v*` của upstream làm sai phép tính phiên bản của workflow release.

## Build và toolchain

Chỉ dùng khi tới P2. Nguồn cấu hình: `.github/build-config.json:4-6`, `CMakeLists.txt:5`, `tools/pyproject.toml`.

- Qt 6.12.0 `win64_msvc2022_64`, kèm module: `qtgraphs qtlocation qtpositioning qtspeech qtmultimedia qtserialport qtimageformats qtshadertools qtconnectivity qtquick3d qtsensors qtscxml qtwebsockets qthttpserver`.
- CMake >=3.28 và <4; Ninja; MSVC (Visual Studio 2022 với workload C++ và Windows SDK).
- Python >=3.10 (CI dùng 3.12) và `uv`.
- GStreamer 1.28.4: CMake tự tải. NSIS 3.11 chỉ cần khi đóng gói.

Lệnh theo CI:

```powershell
python tools\configure.py -S . -B build -G Ninja -t Release -- -DQGC_ENABLE_GST_VIDEOSTREAMING=ON
cmake --build build --config Release --parallel
```

Không cài phần mềm cấp máy (Qt, Visual Studio, CMake, NSIS) khi chưa được anh duyệt. Môi trường ảo (venv) trong thư mục dự án thì được. Mọi thư mục build đặt trong `build/` (đã bị gitignore).

## Ranh giới an toàn

- Không nối flight controller hoặc xe thật. Chỉ dùng SITL.
- Không chạy binary đã build khi chưa chắc nó không ghi vào thư mục dữ liệu của app khác. Titan và QGC có thể dùng chung vị trí QSettings và thư mục dữ liệu nếu tên app trùng. Phải kiểm trước, bằng cách đọc mã và cấu hình, không đọc registry hay file cấu hình người dùng.
- Không đọc hay in giá trị API key thật, kể cả trong log và báo cáo.
- Không làm việc khó hoàn tác (xóa dữ liệu, đổi cấu hình hệ thống, đẩy ra ngoài) khi chưa được duyệt.

## Ranh giới AI

### Hiện trạng ở baseline, trước khi khóa (đã kiểm trong mã; số dòng là của baseline)

- Chat gọi `https://api.anthropic.com/v1/messages` (`src/AI/AIChatController.cc:677`), model cố định `claude-sonnet-4-5-20250929` (`:708`). Không dùng tool use: model trả JSON `{message, actions[], confirmation_needed}` (`src/AI/AISystemPrompt.h:18-36`), parse trong `_processAIResponse` quanh `AIChatController.cc:972-1054`.
- Mọi lệnh đi qua `_executeVehicleCommand` (`AIChatController.cc:1099`). Lệnh tới xe: arm, disarm, takeoff, emergency_stop, land, rtl, set_flight_mode, goto, fly_heading, change_altitude, set_speed, orbit, change_heading, pause/pause_mission, start_mission, goto_waypoint, set_parameter, set_servo. Chỉ đọc: get_parameter, wait, async_wait.
- `set_parameter` ghi Fact bất kỳ (`:1352`). `set_servo` gửi `MAV_CMD_DO_SET_SERVO` với PWM không giới hạn, chỉ kiểm kênh 1-16 (`:1408-1419`).
- Tự chạy không cần người bấm khi model đặt `confirmation_needed=false` (`:1049-1053`). Chỉ arm, disarm, takeoff, emergency_stop bị ép xác nhận, và chỉ khi `confirmDangerousCommands` bật (`:1033-1044`, `:1442-1448`).
- `AIChatController` được tạo cho mọi Vehicle (`src/Vehicle/Vehicle.cc:383`). Widget ẩn mặc định qua `showAIChatWidget` (`src/Settings/FlyView.SettingsGroup.json:96-101`, `default: false`). `executeCommand` là `Q_INVOKABLE` (`src/AI/AIChatController.h:74`).
- Giọng nói: Groq `https://api.groq.com/openai/v1/audio/transcriptions` (`AIChatController.cc:1665`). Văn bản nhận được đi tiếp đường chat, nên lệnh thoại cũng ra lệnh bay được.
- Key: Fact `claudeApiKey`, `groqApiKey` nhóm `AI` (`src/Settings/AISettings.cc:7-8`, `AI.SettingsGroup.json`), lưu bằng `QSettings::setValue` (`src/FactSystem/SettingsFact.cc:86`) ở định dạng INI (`src/QGCApplication.cc:104`). Tức là plaintext, không mã hóa.
- Log: `AI.ChatController` in nguyên body lỗi API ở mức warning (`:866`, `:1693`), và nội dung chat, tham số lệnh ở mức debug (`:257`, `:337`, `:927`, `:1519`).

### Quy tắc DHH (bắt buộc cho tới khi anh quyết khác)

- AI chỉ đọc telemetry, diễn giải cảnh báo, tra tài liệu.
- Đường gửi lệnh điều khiển, ghi tham số, điều khiển servo và mission của AI bị khóa lúc chạy; mã lệnh vẫn được biên dịch trong nhị phân (xem mục "Khóa AI chỉ đọc").
- Quy ước (chưa có cơ chế ép): chỉ chạy app và công bố bản build khi `DHH_AI_VEHICLE_COMMANDS:BOOL=OFF`. Build ON không dùng cho DHH. CI và release CHƯA có bước kiểm giá trị này trong CMakeCache; đây là việc còn thiếu.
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

Việc còn lại: chưa có khóa ở `Vehicle.cc`, lưu key và log (xem mục "Key và dữ liệu"); giọng nói Groq vẫn gửi văn bản vào đường chat (đã bị khóa lệnh như mọi tin nhắn khác).

### Audit khi sync upstream/Titan (bắt buộc cho mọi merge chạm `src/AI/`)

Sau mỗi merge, kiểm lại các điểm sau còn nguyên và khóa vẫn chặn được:

- `_executeVehicleCommand` trong `src/AI/AIChatController.cc`: cổng allowlist còn là câu lệnh đầu tiên; action mới của Titan không được lọt qua.
- `executeCommand`: vẫn từ chối cả message khi có action ngoài allowlist.
- `_processAIResponse`: vẫn xóa action ngay sau parse; nhánh auto-run không chạy.
- Prompt chỉ đọc: `kAIReadOnlyPrompt`, `aiKnowledgeReadOnly()` còn được dùng ở chỗ ghép prompt; kiểm không có schema hay hướng dẫn lệnh mới lọt vào knowledge base.
- `src/FlyView/AIChatWidget.qml`: nút Execute vẫn ẩn khi `readOnly`.
- `test/AI/`: `AIChatControllerTest` còn được đăng ký trong `test/CMakeLists.txt` và PASS khi build OFF.
- Nếu Titan thêm đường mới tới xe (action, tool use, `Vehicle` API gọi từ AI) thì phải đưa vào kiểm và báo.

Key và dữ liệu:

- Chuyển key sang kho bí mật của hệ điều hành (Windows Credential Manager, Keychain, Android Keystore), hoặc ít nhất không ghi INI.
- Không log body phản hồi và nội dung chat ở mức mặc định.
- Ghi rõ trong UI rằng trạng thái xe và vị trí được gửi tới Anthropic.

## Thương hiệu và giấy phép

- Chưa đổi tên, logo, package trong mã vì chưa có bộ nhận diện chính thức (D5). Không sửa `QGC_APP_NAME`, package Android, icon cho tới khi có quyết định.
- `_program/LICENSE_REGISTER.md` ghi QGC là "Apache-2.0 / GPL-3.0 dual", chưa xác minh. Việc cần kiểm trước P4.
- Giữ nguyên `LICENSE`, `NOTICE` và credit của upstream và Titan.

## Tài liệu và commit

- Commit theo Conventional Commits như `AGENTS.md` (ví dụ `docs(dhh): ...`, `chore(sync): ...`).
- `DHH_AGENTS.md` và `CHANGES.md` nằm ở gốc repo. `CHANGES.md` ghi từng thay đổi DHH so với baseline để giữ khi sync.
- `.office/` và `.dhh-work/` không commit (đã nằm trong `.git/info/exclude`).
- Không sửa `AGENTS.md` và `TITAN_AGENTS.md` để ghi quy ước DHH; ghi vào file này.

## Câu hỏi mở

1. Phân vai chức năng giữa DHHPlanner và DHHGroundControl.
2. Có giữ giọng nói Groq không (gửi âm thanh ra ngoài).
3. Sau này có cho phép chế độ "AI đề xuất lệnh, người tự thao tác" không.
4. Tên, logo, package chính thức (D5) và thời điểm rebrand.
5. Giấy phép thực tế áp dụng khi phát hành (Apache-2.0 hay GPL-3.0) và tác động tới bản phát hành.
6. Có duyệt đưa thiết kế khóa AI (L1-L5) lên trước P3 không.
