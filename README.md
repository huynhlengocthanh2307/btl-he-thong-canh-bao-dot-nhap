# Hệ thống cảnh báo đột nhập hồng ngoại (BTL Hệ thống nhúng)

PIR phát hiện chuyển động khi đang canh gác → cho một khoảng thời gian nhập mật khẩu → hết giờ thì còi báo động, ESP32-CAM chụp ảnh và gửi về Telegram. Có thể bật/tắt canh gác bằng keypad hoặc Telegram.

## Cấu trúc repo
| Thư mục | Nội dung |
|---|---|
| `stm32/alarm_stm32/` | Firmware STM32F103C8T6 (Blue Pill), CubeIDE + HAL: máy trạng thái, PIR, keypad 4x4, LCD 1602 I2C, còi, LED, UART |
| `esp32cam/` | Firmware ESP32-CAM: WiFi, chụp ảnh, bot Telegram. `src/main.cpp` dùng cho PlatformIO, `ESP32Cam.ino` dùng cho Arduino IDE (hai bản cùng chức năng, sửa cái nào nhớ sửa cái kia) |
| `stm32/HUONG_DAN_SUA_LOI.md` | Nhật ký các lỗi STM32 đã sửa và cách sửa |

## Trạng thái hệ thống
`DISARMED` (LED xanh lá) → phím `A` hoặc lệnh `/arm` → `EXIT_DELAY` 30 s (LED vàng **nháy chậm**) → `ARMED` (LED vàng **sáng đứng yên**) → PIR → `ENTRY_DELAY` 20 s (LED vàng **nháy nhanh**) → `ALARM` (LED đỏ + còi).
Nhập đúng mật khẩu (keypad, `#` xác nhận, `*` xóa) hoặc `/disarm <PIN>` → về `DISARMED`. Sai 3 lần → khóa keypad và `ALARM` (lúc đó chỉ tắt được bằng `/disarm <PIN>`).

**Đổi mật khẩu tại chỗ:** ở `DISARMED` nhấn `C` → nhập PIN cũ `#` → PIN mới `#` → nhập lại PIN mới `#`. PIN lưu vào Flash STM32 (trang cuối, `0x0800FC00`) nên không mất khi mất điện; mặc định `1234`. Sai PIN cũ 3 lần thì khóa chức năng này 60 s; 30 s không bấm thì tự hủy; `*` để hủy.
Thời gian chỉnh trong `stm32/alarm_stm32/Core/Inc/app_config.h`.

## Bảng chân STM32F103C8T6
| Chức năng | Chân |
|---|---|
| Keypad hàng 1–4 (output) | PA0, PA1, PA2, PA3 |
| Keypad cột 1–4 (input pull-up) | PB12, PB13, PB14, PB15 |
| PIR HC-SR501 (ngắt EXTI4) | PA4 |
| Còi (qua transistor) | PB1 |
| LED đỏ / xanh lá / vàng | PB8 / PB9 / PB10 |
| LCD I2C (SCL / SDA) | PB6 / PB7 |
| UART tới ESP32-CAM (TX / RX) | PA9 / PA10 |
| Nạp, debug SWD | PA13, PA14 |

Xung nhịp: thạch anh 8 MHz × PLL 9 = 72 MHz, Flash latency 2, APB1 36 MHz.
Bộ nhớ (file `.ld`): RAM 20 KB, Flash 63 KB cho chương trình + 1 KB cuối dành lưu PIN. Watchdog IWDG ~8 s tự reset khi vòng lặp chính bị treo.

## Giao thức UART STM32 ↔ ESP32-CAM
115200 8N1, mỗi tin một dòng kết thúc `\n`, tối đa 15 ký tự.
STM32 → ESP32: `ALARM`, `ARMED`, `DISARMED`, `PINBAD` (PIN tắt từ xa sai).
ESP32 → STM32: `ARM`, `DISARM <PIN>` (vd `DISARM 1234`; PIN do STM32 kiểm tra, dùng chung với keypad nên đổi PIN bằng phím `C` thì `/disarm` từ Telegram cũng dùng PIN mới), `PHOTO`. Firmware ESP32 hiện tại luôn gửi `DISARM <PIN>`. `DISARM` trần vẫn được STM32 nhận để tương thích firmware ESP32 cũ; sau khi nạp lại ESP32 bằng bản mới, nên đặt `REMOTE_DISARM_REQUIRES_PIN 1` trong `app_config.h` để STM32 chỉ nhận `DISARM <PIN>`.

**Đấu dây UART:** STM32 PA9 (TX) → ESP32-CAM GPIO3 (U0R); ESP32-CAM GPIO1 (U0T) → STM32 PA10 (RX); chung GND. Nhớ rút dây này khi nạp code cho ESP32-CAM (GPIO1/3 dùng chung với cổng nạp).

**Bảo mật:** không commit token Telegram / mật khẩu WiFi lên repo công khai. Nếu đã lỡ commit thì vào BotFather gửi `/revoke` để đổi token.

## Build
- STM32: mở `stm32/alarm_stm32` bằng STM32CubeIDE → Project → Build.

## Trạng thái kiểm thử
Logic máy trạng thái STM32 và logic firmware ESP32 đã được chạy thử trên máy tính với phần cứng/thư viện giả; **chưa thử trên mạch thật**. Các kịch bản T1–T13 trong tài liệu đặc tả cần được chạy lại trên phần cứng.
