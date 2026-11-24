# Các lỗi đã sửa trên nhánh `sua-loi-build` (24/11/2026)

Trong từng file, chỗ nào sửa đều có chú thích `[SUA]` ghi rõ **lỗi gì**, **trước/sau ra sao** và **cách tự sửa**.
Đường dẫn bên dưới tính từ `stm32/alarm_stm32/Core/`.

| # | File | Lỗi | Cách sửa |
|---|------|-----|----------|
| 1 | `Src/app_run.c` | `App_Loop()` không gọi `Keypad_Task()` và `Pir_Task()` → bàn phím không bao giờ được quét | Thêm `#include "keypad.h"`, `#include "pir.h"`; đầu `App_Loop()` thêm `uint32_t now = HAL_GetTick(); Keypad_Task(now); Pir_Task(now);` |
| 2 | `Src/main.c` | Ngắt PIR gọi thẳng `Event_Post(EVT_PIR,0)`: bỏ qua lọc khởi động 30 s + chống rung 2 s, và PIR có thể báo 2 lần | Trong `HAL_GPIO_EXTI_Callback` đổi thành `Pir_OnInterrupt();`; thêm `#include "pir.h"` trong khối `USER CODE BEGIN Includes` |
| 2b | `Src/main.c` | Dòng `USER CODE BEGIN 3` bị lặp 2 lần, `App_Loop();}` viết liền | Chỉ giữ 1 dòng BEGIN 3, đặt `App_Loop();` rồi dấu `}` đóng vòng while ở dòng dưới |
| 3 | `Src/lcd_i2c.c`, `Inc/lcd_i2c.h` | `Lcd_Init(I2C_HandleTypeDef*)` nhưng nơi gọi là `Lcd_Init()` không tham số → tham số rác | Đổi thành `Lcd_Init(void)`, bên trong dùng `extern I2C_HandleTypeDef hi2c1;` và gán `lcd_hi2c = &hi2c1;` |
| 3b | `Src/lcd_i2c.c` | `Lcd_Print` không đệm dấu cách → chữ cũ sót lại trên LCD | Gửi đủ 16 ký tự, thiếu thì đệm `' '`; thêm kiểm tra `lcd_hi2c == NULL` |
| 4 | `Src/buzzer_led.c`, `Inc/buzzer_led.h` | **Đã xóa.** Trùng `Buzzer_Set` và `Led_Show` với `buzzer.c` / `led.c` → lỗi link `multiple definition` | Giữ `buzzer.c` + `led.c` (dùng đúng tên chân `BUZZ_CTRL`, `LED_RED/GRN/YEL` của CubeMX). Xóa 2 file trùng |
| 5 | `Inc/app_config.h` | `EXIT_DELAY_MS` và `ENTRY_DELAY_MS` đều 5000 (giá trị thử) | Đổi thành `30000u` và `20000u` theo đặc tả |
| 6 | `Src/password.c`, `Inc/password.h` | API mật khẩu không khớp `module_api.h`: `Password_Init(const char*)` bị gọi không tham số (con trỏ rác, có thể HardFault); thiếu `Password_Reset()` và `Password_Length()` nên linker rơi vào bản giả trong `stubs.c` → không xóa được số lần sai, LCD không hiện dấu `*` | Đổi `Password_Init(void)`; thêm `Password_Reset()`, `Password_Length()`, `Password_SetPin()`; dùng `PwResult_t` từ `module_api.h`; đầu `Password_Feed` trả `PW_LOCKED` khi sai quá `MAX_WRONG_TRIES` |

## Đã kiểm tra thế nào
Không có trình biên dịch ARM nên đã biên dịch toàn bộ code ứng dụng (trừ file CubeMX sinh) trên máy tính bằng HAL giả, rồi chạy kịch bản:
T1 (phím A → EXIT_DELAY → ARMED sau 30 s), T3 (PIR → ENTRY_DELAY → ALARM sau 20 s), T4 (đúng PIN → DISARMED),
T5 (sai 3 lần → khóa + ALARM, nhập đúng khi đang khóa vẫn không tắt), T6 (lệnh DISARM qua UART), T7 (dòng quá dài bị bỏ qua). **Tất cả đạt.**
Đây chưa phải thử trên mạch thật: bạn vẫn cần **Build bằng CubeIDE** và thử trên phần cứng.

## Việc bạn cần làm tiếp
1. GitHub Desktop: chọn nhánh `sua-loi-build` (Current Branch) → **Fetch origin** → **Pull**.
2. CubeIDE: **Project → Clean**, rồi **Build Project**. Nếu CubeIDE còn nhớ 2 file đã xóa, bấm F5 trên project để làm mới.
3. Muốn đưa vào `main`: tạo Pull Request từ `sua-loi-build` trên GitHub rồi Merge.

## Chưa sửa (ngoài phạm vi lần này)
- ESP32-CAM: token bot Telegram đang nằm trong `main.cpp` (nên tạo token mới và để ngoài repo), WiFi còn là chuỗi mẫu, `setup()` kẹt nếu mất WiFi, chưa có hàng đợi gửi bù, UART dùng chung với log debug.
- Mật khẩu chưa lưu Flash; PIN từ xa trên ESP32 (`1234`) và PIN trên STM32 là hai nơi riêng.
- ENTRY_DELAY và ARMED cùng đèn vàng (chưa nháy).
