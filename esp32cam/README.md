# Firmware ESP32-CAM

Cầu nối giữa STM32 và điện thoại: nhận `ALARM`/`ARMED`/`DISARMED` từ STM32, chụp ảnh, gửi thông báo qua Telegram, và chuyển lệnh `/arm`, `/disarm <PIN>` sang STM32.

## ⚠️ Việc BẮT BUỘC làm trước khi build

1. **Đổi token bot Telegram.** Token cũ đã nằm trong lịch sử Git của repo (commit `ebbbc8b`), xóa file cũng không mất khỏi lịch sử.
   Nhắn `@BotFather` → `/revoke` → chọn bot → nhận token mới.
2. Copy `include/secrets.example.h` thành `include/secrets.h` rồi điền: WiFi 2.4 GHz, token mới, chat ID. (Mã PIN không nằm ở đây: do STM32 quản lý.)
   `secrets.h` đã được `.gitignore`, sẽ không bị đẩy lên GitHub. Thiếu file này, build sẽ dừng với thông báo nhắc.
3. Chat ID: nhắn `@userinfobot` trên Telegram.

## Build và nạp
- VS Code + PlatformIO: mở thư mục `esp32cam`, bấm Build / Upload.
- Nạp bằng mạch USB-UART: nối IO0 xuống GND, bấm reset, nạp xong tháo IO0 rồi reset lại.
- **Khi nạp, tháo dây UART tới STM32** (U0R/U0T dùng chung với cổng nạp).
- Bật `DEBUG_SERIAL 1` đầu `src/main.cpp` để xem log trên máy tính (mỗi dòng log bắt đầu bằng `# `). **Phải đặt lại 0** khi nối với STM32.

## Nối dây với STM32
| STM32 | ESP32-CAM |
|---|---|
| PA9 (TX) | U0R (GPIO3) |
| PA10 (RX) | U0T (GPIO1) |
| GND | GND (chung mass) |

UART 115200 8N1, mức 3.3 V. ESP32-CAM cấp nguồn 5 V riêng (≥ 500 mA).

## Giao thức UART (mỗi tin một dòng kết thúc `\n`)
| Hướng | Chuỗi |
|---|---|
| STM32 → ESP32 | `ALARM`, `ARMED`, `DISARMED`, `PINBAD` (PIN tắt từ xa bị sai) |
| ESP32 → STM32 | `ARM`, `DISARM <PIN>` (vd `DISARM 1234`; chuỗi `DISARM` trần bị STM32 bỏ qua) |

PIN do **STM32** lưu (Flash) và kiểm tra, dùng chung cho keypad và Telegram. Đổi PIN bằng phím `C` trên keypad.

## Lệnh Telegram
`/arm`, `/disarm <PIN>`, `/photo`, `/status`, `/help`. Chỉ chat ID trong `secrets.h` được điều khiển. `/disarm <PIN>` chuyển PIN sang STM32 kiểm tra; STM32 trả `DISARMED` (đúng) hoặc `PINBAD` (sai). Sai 3 lần thì khóa `/disarm` 60 giây ở ESP32 (và STM32 cũng tự khóa lệnh tắt từ xa 60 giây); `/status`, `/photo` vẫn dùng được.

## Những gì đã sửa so với bản cũ (24/11/2026)
| # | Lỗi cũ | Cách sửa (tìm `[SỬA]` trong `src/main.cpp`) |
|---|---|---|
| 1 | Token, WiFi, PIN ghi thẳng trong code | Chuyển sang `include/secrets.h` (gitignore); có `secrets.example.h` làm mẫu |
| 2 | `setup()` chờ WiFi vô hạn; `loop()` bỏ qua mọi việc khi mất mạng (mất luôn cảnh báo) | WiFi nối không chặn, thử lại mỗi 10 s; vẫn đọc STM32 khi offline; mất mạng > 5 phút thì tự khởi động lại |
| 3 | Chưa có gửi bù (đặc tả 1.6/2.3 yêu cầu) | `include/notify_queue.h`: hàng đợi tối đa 8 tin, đầy thì bỏ tin cũ nhất; tin trễ có ghi chú "(trễ N giây)" |
| 4 | Ảnh báo động mất nếu lúc đó không có mạng | Chụp ngay lúc báo động, giữ 1 ảnh để gửi bù khi có mạng |
| 5 | `sendPhoto` luôn báo "thành công" dù Telegram chưa nhận | Đọc phản hồi, chỉ thành công khi Telegram trả `"ok":true`; lỗi thì thử lại |
| 6 | `readStringUntil('\n')` chặn tới 1 giây khi dòng chưa đủ | Đọc từng byte, ghép dòng không chặn |
| 7 | Lệnh Telegram cũ tồn đọng vẫn chạy khi ESP32 vừa bật/có lại mạng (vd `/disarm 1234` hôm qua) | Bỏ toàn bộ lệnh tồn đọng, báo lại cho người dùng số lệnh đã bỏ |
| 8 | Sau khi bị khóa PIN, chỉ sai thêm 1 lần là khóa lại ngay; khóa còn chặn cả `/status` | Đếm lại từ 0 sau khi khóa; khóa chỉ áp dụng cho `/disarm` |
| 9 | Camera: cấu hình không khởi tạo về 0; có thể lấy khung hình cũ trong bộ đệm | `camera_config_t config = {}`; `CAMERA_GRAB_LATEST`; bỏ 1 khung đầu trước khi chụp |
| 10 | Log debug in chung UART với STM32; log lõi Arduino cũng in ra | `DEBUG_SERIAL 0` mặc định; thêm `-DCORE_DEBUG_LEVEL=0` |
| 11 | `platform = espressif32` không ghim phiên bản | Ghim `espressif32@^6.9.0` (Arduino-ESP32 2.0.x) cho build ổn định |
| 12 | Đèn flash bị tắt (comment) → ảnh ban đêm tối đen | `USE_FLASH 1`. Nếu ESP32 bị reset khi chụp (nguồn yếu) thì đặt 0 |
| 13 | PIN từ xa (`1234`) nằm riêng trên ESP32, tách biệt với mật khẩu keypad của STM32 | Bỏ `SYSTEM_PIN`. ESP32 gửi `DISARM <PIN>`, STM32 kiểm tra bằng đúng mật khẩu keypad; ESP32 chỉ đếm `PINBAD` để khóa. PIN lưu Flash nên đổi ở keypad là Telegram dùng PIN mới |

## Đã kiểm tra thế nào
Không có PlatformIO nên chưa build thật. Đã biên dịch thử `main.cpp` (C++11, `-Wall -Wextra`) với thư viện Arduino/Telegram **giả**, và chạy 22 kiểm tra hành vi: khởi động offline, ALARM khi mất mạng, ghép dòng UART từng mảnh, gửi bù đúng thứ tự có ghi chú trễ, bỏ lệnh cũ, chat ID lạ, khóa PIN, gửi ảnh lỗi rồi thử lại, hàng đợi giới hạn 8 tin, PIN do STM32 kiểm tra (`PINBAD` đếm sai, khóa, `DISARMED` đếm lại). **Tất cả đạt.**
Chưa thử: WiFi/Telegram thật, camera thật, nguồn khi chụp (kịch bản T9–T13 trong đặc tả vẫn cần thử trên mạch).

## Hạn chế còn lại
- `setInsecure()`: không kiểm tra chứng chỉ TLS của Telegram (đủ cho bài tập lớn; bản thương mại nên ghim chứng chỉ).
- Tin nhắn `/disarm <PIN>` vẫn hiện PIN trong lịch sử chat Telegram. Nên xóa tin đó sau khi dùng.
- Chỉ giữ 1 ảnh gửi bù (ảnh báo động mới nhất).
