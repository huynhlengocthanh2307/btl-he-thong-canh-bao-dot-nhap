// ============================================================
// CÁCH DÙNG: copy file này thành  include/secrets.h  rồi điền thông tin thật.
// File secrets.h đã được .gitignore, KHÔNG bao giờ commit lên GitHub.
// ============================================================
#pragma once

#define WIFI_SSID      "TEN_WIFI_2.4GHz"      // ESP32 chỉ bắt được WiFi 2.4 GHz
#define WIFI_PASSWORD  "MAT_KHAU_WIFI"

// Token do @BotFather cấp. Nếu lỡ lộ: nhắn BotFather  /revoke  để đổi token mới.
#define BOT_TOKEN      "123456789:AA...token-cua-ban..."

// Chat ID của bạn (nhắn @userinfobot để biết). Chỉ ID này được điều khiển hệ thống.
#define MY_CHAT_ID     "123456789"

// Lưu ý: mã PIN KHÔNG nằm ở đây. PIN do STM32 quản lý (mặc định 1234, đổi bằng phím C trên keypad)
// và dùng chung cho keypad lẫn lệnh Telegram /disarm <PIN>.
