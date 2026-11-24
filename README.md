# Hệ thống cảnh báo đột nhập hồng ngoại (BTL Hệ thống nhúng)

PIR phát hiện chuyển động khi đang canh gác → cho một khoảng thời gian nhập mật khẩu → hết giờ thì còi báo động, ESP32-CAM chụp ảnh và gửi về Telegram. Có thể bật/tắt canh gác bằng keypad hoặc Telegram.

## Cấu trúc repo
| Thư mục | Nội dung |
|---|---|
| `stm32/alarm_stm32/` | Firmware STM32F103C8T6 (Blue Pill), CubeIDE + HAL: máy trạng thái, PIR, keypad 4x4, LCD 1602 I2C, còi, LED, UART |
| `esp32cam/` | Firmware ESP32-CAM (Arduino/PlatformIO): WiFi, chụp ảnh, bot Telegram. **Đọc `esp32cam/README.md` trước khi build** |
| `stm32/HUONG_DAN_SUA_LOI.md` | Nhật ký các lỗi STM32 đã sửa và cách sửa |

## Trạng thái hệ thống
`DISARMED` (LED xanh lá) → phím `A` hoặc lệnh `/arm` → `EXIT_DELAY` 30 s (LED vàng) → `ARMED` (LED vàng) → PIR → `ENTRY_DELAY` 20 s (LED vàng) → `ALARM` (LED đỏ + còi).
Nhập đúng mật khẩu (keypad, `#` xác nhận, `*` xóa) hoặc `/disarm <PIN>` → về `DISARMED`. Sai 3 lần → khóa keypad và `ALARM`.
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

## Giao thức UART STM32 ↔ ESP32-CAM
115200 8N1, mỗi tin một dòng kết thúc `\n`, tối đa 15 ký tự.
STM32 → ESP32: `ALARM`, `ARMED`, `DISARMED`. ESP32 → STM32: `ARM`, `DISARM`.

## Build
- STM32: mở `stm32/alarm_stm32` bằng STM32CubeIDE → Project → Build.
- ESP32-CAM: xem `esp32cam/README.md` (cần tạo `include/secrets.h`).

## Trạng thái kiểm thử
Logic máy trạng thái STM32 và logic firmware ESP32 đã được chạy thử trên máy tính với phần cứng/thư viện giả; **chưa thử trên mạch thật**. Các kịch bản T1–T13 trong tài liệu đặc tả cần được chạy lại trên phần cứng.
