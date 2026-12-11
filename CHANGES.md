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

## 2. Đổi tổ chức thành `DHHRCLab`

- Truyền lúc configure: `-DQGC_ORG_NAME=DHHRCLab` (biến định nghĩa ở `cmake/CustomOptions.cmake`). Không sửa file CMake.
- Giá trị này có trong `W:\build\CMakeCache.txt` (`QGC_ORG_NAME:STRING=DHHRCLab`). Ảnh hưởng tới vị trí QSettings và thư mục dữ liệu chưa được kiểm chứng.
