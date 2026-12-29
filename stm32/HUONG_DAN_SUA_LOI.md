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

## Chưa sửa (ngoài phạm vi lần này) — ĐÃ XỬ LÝ Ở ĐỢT 2 BÊN DƯỚI, xem phần cuối
- Mật khẩu chưa lưu Flash; PIN từ xa trên ESP32 (`1234`) và PIN trên STM32 là hai nơi riêng.
- ENTRY_DELAY và ARMED cùng đèn vàng (chưa nháy).


---

# Đợt 2 (24/11/2026): xử lý nốt các việc còn tồn

Mọi chỗ sửa đều có chú thích `[SUA dot 2]` hoặc `[SUA]` trong file.

| # | File | Vấn đề | Cách sửa |
|---|------|--------|----------|
| 7 | `STM32F103C8TX_FLASH.ld` | Ở commit `sualan2` bộ nhớ bị đổi nhầm từ RAM 20K / FLASH 64K thành **RAM 10K / FLASH 32K** (thông số chip C6, không phải C8T6): chỉ dùng được nửa bộ nhớ, firmware lớn hơn 32K sẽ không link được | Đặt lại `RAM = 20K`, `FLASH = 63K` (chừa 1 KB cuối cho PIN). Sau khi Pull nhớ **Clean + Build**. Nếu CubeMX sinh lại làm file này đổi về 10K/32K, kiểm tra lại chip trong `.ioc` phải là STM32F103C8Tx |
| 8 | `Src/pin_store.c`, `Inc/pin_store.h` (mới), `Src/password.c` | Mật khẩu cố định `1234` trong code, đổi xong reset là mất | Lưu PIN vào trang Flash cuối `0x0800FC00` (magic + checksum, đọc lại kiểm tra). `Password_Init` nạp PIN đã lưu; không có thì dùng `1234`. Dùng driver HAL Flash đã có sẵn trong project (`HAL_FLASH_MODULE_ENABLED` đã bật) |
| 9 | `Src/app_state.c`, `Inc/app_state.h`, `Inc/app_config.h` | Chưa đổi được PIN | Phím `C` ở DISARMED: PIN cũ → PIN mới → nhập lại. Thêm 3 trạng thái `ST_CHPIN_*`. Sai PIN cũ 3 lần khóa 60 s; 30 s không bấm tự hủy; thoát không gửi `DISARMED` lên Telegram (tránh spam) |
| 10 | `Src/uart_link.c`, `Src/app_state.c`, `Inc/events.h`, `Inc/module_api.h`, `Src/password.c` | PIN từ xa tách riêng ở ESP32, lệch với keypad | ESP32 có thể gửi `DISARM <PIN>`; `uart_link.c` gọi `Password_Check()` (không đổi trạng thái, an toàn trong ngắt). Sai thì phát `EVT_REMOTE_PINBAD`, state machine gửi `PINBAD\n`. Sai 3 lần STM32 khóa lệnh tắt từ xa 60 s. `DISARM` trần vẫn được nhận (tương thích ESP32 hiện tại), muốn chặt hơn đặt `REMOTE_DISARM_REQUIRES_PIN 1` |
| 11 | `Src/watchdog.c`, `Inc/watchdog.h` (mới), `Src/app_run.c` | Chưa có watchdog (đặc tả 1.5) | IWDG ghi thanh ghi trực tiếp (không cần bật module trong CubeMX), ~8 s, tự dừng khi debug dừng ở breakpoint. `Wdg_Init()` cuối `App_Setup()`, `Wdg_Kick()` đầu mỗi `App_Loop()` |
| 12 | `Src/app_state.c`, `Inc/app_config.h` | ENTRY_DELAY và ARMED cùng đèn vàng sáng đứng yên, không phân biệt được | EXIT_DELAY nháy chậm (500 ms), ENTRY_DELAY nháy nhanh (150 ms), ARMED sáng đứng yên. Chỉnh ở `BLINK_*_MS` |
| 13 | `Src/lcd_i2c.c` | LCD bị rút/lỗi I2C: mỗi byte chờ tới 50 ms nên một lần in LCD có thể treo > 1 giây, kể cả báo động bị chậm | Gặp lỗi I2C thì bỏ qua mọi lệnh ghi LCD trong 2 s rồi thử lại |

## Cần làm khi nạp lên mạch (đợt 2)
1. **Clean + Build** lại hoàn toàn (file `.ld` đổi). Kiểm tra bảng Build Analyzer: Flash ≤ 63 KB, RAM ≤ 20 KB.
2. Thử đổi PIN: DISARMED → `C` → `1234#` → `5678#` → `5678#` → rút điện, cấp lại → dùng `5678` để tắt.
3. Firmware ESP32-CAM hiện tại (gửi `DISARM` trần) vẫn chạy bình thường. Khi nhóm ESP32 đổi sang `DISARM <PIN>`/`PINBAD`, có thể bật `REMOTE_DISARM_REQUIRES_PIN 1`.
4. Nếu trang Flash cuối đang bị chương trình dùng (firmware > 63 KB) thì linker báo lỗi tràn FLASH, lúc đó giảm kích thước code hoặc đổi vị trí lưu PIN (`PIN_STORE_ADDR` trong `pin_store.c` và `LENGTH` trong `.ld`).

## Kiểm tra đã làm (đợt 2)
Biên dịch toàn bộ code ứng dụng trên máy tính với HAL giả (Flash và watchdog mô phỏng) và chạy 55 kiểm tra, **đều đạt**: nháy đèn đúng nhịp, `DISARM <PIN>` đúng/sai/thiếu số/khóa/hết khóa, đổi PIN (đúng, không khớp, hủy, quá giờ, sai PIN cũ 3 lần, lỗi ghi Flash), PIN còn sau mô phỏng mất điện, LCD lỗi không làm chậm. `pin_store.c` và `watchdog.c` chỉ kiểm tra được cú pháp và các API HAL có trong project; **chưa chạy trên chip thật**.


---

# Đợt 3 (29/12/2026): rà soát toàn repo, sửa phía ESP32-CAM

Code STM32 được biên dịch kiểm tra cú pháp bằng clang (target Cortex-M3, header HAL thật của project, `-Wall -Wextra`): **không có lỗi, không có cảnh báo**. Bảng chân trong `main.h` / `.ioc` khớp với README. Các lỗi tìm được nằm ở ESP32-CAM và ở chỗ ghép hai bên.

| # | File | Lỗi | Cách sửa |
|---|------|-----|----------|
| 14 | `esp32cam/src/main.cpp`, `esp32cam/ESP32Cam.ino` | ESP32 tự so PIN với `"1234"` cố định rồi gửi `DISARM` trần. Sau khi đổi PIN bằng phím `C`, `/disarm 1234` **vẫn tắt được** hệ thống còn PIN mới lại bị từ chối | Bỏ `SYSTEM_PIN`, bỏ đếm sai/khóa trên ESP32. Gửi `DISARM <PIN>`, STM32 kiểm tra và khóa 60 s sau 3 lần sai. Thêm xử lý `PINBAD` để báo lại Telegram. Kiểm tra PIN phải đủ 4 chữ số trước khi gửi (UART giới hạn dòng 15 ký tự) |
| 15 | `esp32cam/src/main.cpp` | `camera_config_t config;` không khởi tạo: `grab_mode`, `fb_location` là giá trị rác. Với `fb_count = 2` mà `grab_mode` mặc định thì ảnh chụp lúc báo động có thể là khung hình **cũ** | `config = {}`; có PSRAM: `CAMERA_FB_IN_PSRAM` + `CAMERA_GRAB_LATEST`; không PSRAM: `CAMERA_FB_IN_DRAM` |
| 15b | `esp32cam/ESP32Cam.ino` | Cùng lỗi khởi tạo `config` | `config = {}` + đặt `fb_location` |
| 16 | `esp32cam/src/main.cpp` | Gửi ảnh dùng chung `secured_client` với `UniversalTelegramBot`, không đọc phản hồi, không `stop()`, luôn in "thành công" | Dùng `WiFiClientSecure` riêng, `Connection: close`, đọc phản hồi `"ok":true`, `stop()`; hàm trả `true` chỉ khi Telegram xác nhận |
| 17 | `esp32cam/src/main.cpp` | Thiếu `text.trim()` (bản `.ino` có) | Thêm `trim()` |
| 18 | cả hai file ESP32 | In cả PIN ra Serial (UART nối thẳng STM32 và USB) | Che thành `/disarm ****` |

## Cần làm ngay (không sửa được bằng code)
- **Token bot Telegram và mật khẩu WiFi đang nằm trong lịch sử Git của repo công khai** (`main.cpp` và `ESP32Cam.ino`). Vào BotFather → `/revoke` cho cả hai bot, lấy token mới. Đổi luôn mật khẩu WiFi nếu là WiFi thật. Xóa khỏi file chỉ che được bản hiện tại, bản cũ vẫn xem được trong lịch sử.

## Chưa kiểm tra được
Không có Arduino core / PlatformIO trong môi trường rà soát nên **code ESP32 chưa được biên dịch**; phần STM32 chưa chạy trên mạch thật. Cần Build lại cả hai và thử: `/disarm <PIN đúng>`, `/disarm <PIN sai>` ×3 (phải nhận `PINBAD` rồi bị khóa 60 s), đổi PIN bằng phím `C` rồi thử `/disarm` bằng PIN cũ và PIN mới, và báo động xem ảnh có phải cảnh hiện tại.

## Thứ tự nạp
Nạp ESP32 bản mới trước (STM32 cũ vẫn nhận `DISARM <PIN>`). Sau đó, nếu muốn chặt hơn, đặt `REMOTE_DISARM_REQUIRES_PIN 1` rồi nạp lại STM32.
