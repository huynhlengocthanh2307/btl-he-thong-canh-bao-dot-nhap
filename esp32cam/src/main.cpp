// ============================================================================
// ESP32-CAM (AI-Thinker): cầu nối Telegram <-> STM32 + chụp ảnh khi báo động.
//
// Giao thức UART với STM32 (UART0, 115200 8N1, mỗi tin là 1 dòng kết thúc '\n'):
//   STM32 -> ESP32 : ALARM | ARMED | DISARMED | PINBAD
//   ESP32 -> STM32 : ARM | DISARM <PIN>   (vd "DISARM 1234")
// PIN do STM32 quản lý và kiểm tra (cùng PIN với keypad; đổi bằng phím C trên keypad).
// ESP32 KHÔNG còn lưu hay so sánh PIN: chỉ chuyển PIN sang STM32 và đếm số lần STM32 báo PINBAD.
// UART0 dùng chung cho nạp code/debug và nối STM32 => mặc định KHÔNG in debug
// (xem DEBUG_SERIAL bên dưới), mọi dòng lạ gửi sang STM32 sẽ bị STM32 bỏ qua.
//
// [SỬA 24/11/2026] so với bản cũ (chi tiết + cách tự sửa: esp32cam/README.md):
//  1. WiFi/token/PIN chuyển sang include/secrets.h (không commit lên GitHub).
//  2. setup() không còn kẹt vô hạn khi mất WiFi; loop() vẫn đọc STM32 khi offline.
//  3. Hàng đợi tối đa 8 thông báo, gửi bù khi có mạng (đúng đặc tả 1.6, 2.3).
//     Ảnh báo động chụp ngay lúc báo động, giữ lại để gửi bù nếu chưa gửi được.
//  4. Gửi ảnh có đọc phản hồi của Telegram ("ok":true) rồi mới báo thành công.
//  5. Đọc dòng từ STM32 không chặn (bản cũ readStringUntil có thể đứng 1 giây).
//  6. Bỏ lệnh Telegram cũ tồn đọng (trước đây "/disarm 1234" gửi từ hôm qua vẫn chạy).
//  7. Khóa PIN: đếm lại từ 0 sau khi khóa; khóa chỉ chặn /disarm, không chặn /status.
//  8. Camera: khởi tạo cấu hình đầy đủ, lấy khung hình MỚI (không phải khung cũ trong bộ đệm).
//  9. Tự khởi động lại nếu mất WiFi quá 5 phút.
// 10. [đợt 2] Bỏ SYSTEM_PIN khỏi ESP32: gửi "DISARM <PIN>" cho STM32 kiểm tra, nhận PINBAD
//     để đếm sai/khóa. Một nguồn PIN duy nhất (đổi PIN ở keypad thì Telegram dùng PIN mới).
// ============================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include "notify_queue.h"

#if __has_include("secrets.h")
  #include "secrets.h"
#else
  #error "Thieu file include/secrets.h. Copy include/secrets.example.h thanh include/secrets.h roi dien WiFi, BOT_TOKEN, MY_CHAT_ID."
#endif

// ================= 1. CẤU HÌNH =================
#define DEBUG_SERIAL        0        // 1 = in log ra UART0 (chỉ bật khi nối máy tính, KHÔNG nối STM32)
#define USE_FLASH           1        // 1 = bật đèn flash GPIO4 khi chụp (chụp ban đêm). Đặt 0 nếu nguồn yếu bị reset
#define MAX_WRONG_PIN       3        // sai quá số lần này thì khóa /disarm
#define PIN_LOCK_MS         60000UL  // thời gian khóa /disarm
#define BOT_POLL_MS         1000UL   // chu kỳ hỏi tin nhắn Telegram
#define WIFI_RETRY_MS       10000UL  // chu kỳ thử nối lại WiFi
#define WIFI_REBOOT_MS      300000UL // mất WiFi quá 5 phút thì tự khởi động lại
#define FLUSH_RETRY_MS      5000UL   // gửi bù thất bại thì đợi bao lâu mới thử lại
#define LATE_NOTE_AFTER_S   5        // tin trễ hơn số giây này thì ghi chú "(trễ N giây)"
#define STM_LINE_MAX        32       // độ dài dòng tối đa nhận từ STM32 (STM32 gửi tối đa 15)
#define PHOTO_CAPTION_MAX   96
#define MAX_UPDATES_PER_POLL 5       // chống kẹt vòng lặp nếu Telegram trả nhiều tin
#define MAX_DRAIN_CALLS     30

#if DEBUG_SERIAL
  #define LOG(...) do { Serial.print("# "); Serial.printf(__VA_ARGS__); Serial.print("\r\n"); } while (0)
#else
  #define LOG(...) do { } while (0)
#endif

// ================= 2. CHÂN CAMERA (AI-THINKER) =================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_LED_PIN      4   // đèn flash tích hợp

// ================= 3. BIẾN TOÀN CỤC =================
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);
NotifyQueue notifyQueue;

String currentSystemState = "UNKNOWN";   // cập nhật theo tin từ STM32
bool   cameraOk = false;

// PIN từ xa
uint8_t  wrongPinAttempts = 0;
bool     pinLockActive = false;
uint32_t pinLockUntil = 0;

// WiFi
bool     wifiDown = true;
uint32_t wifiDownSince = 0;
uint32_t wifiLastRetry = 0;
bool     needDrainUpdates = true;        // bỏ lệnh tồn đọng ở lần nối mạng tới

// Bot / gửi bù
uint32_t lastBotPoll = 0;
uint32_t lastFlushFail = 0;
bool     lastFlushFailed = false;

// Ảnh báo động chưa gửi được (giữ 1 ảnh mới nhất)
uint8_t* pendingPhoto = nullptr;
size_t   pendingPhotoLen = 0;
char     pendingPhotoCaption[PHOTO_CAPTION_MAX];
uint32_t pendingPhotoT = 0;

// Dòng nhận từ STM32
char    stmLine[STM_LINE_MAX];
uint8_t stmLen = 0;
bool    stmOverflow = false;

// ================= 4. TIỆN ÍCH =================
static bool wifiUp() { return WiFi.status() == WL_CONNECTED; }

// Gửi 1 lệnh cho STM32 (1 dòng kết thúc '\n')
static void sendToStm(const char* cmd) {
  Serial.print(cmd);
  Serial.print('\n');
}

// Thêm ghi chú trễ nếu tin nằm trong hàng đợi lâu
static String withAgeNote(const char* text, uint32_t t0) {
  uint32_t ageS = (millis() - t0) / 1000UL;
  if (ageS < LATE_NOTE_AFTER_S) return String(text);
  return String("⏱ (trễ ") + String(ageS) + " giây) " + text;
}

static String formatUptime() {
  uint32_t s = millis() / 1000UL;
  return String(s / 3600UL) + "h " + String((s % 3600UL) / 60UL) + "m";
}

// ================= 5. CAMERA =================
static bool initCamera() {
  camera_config_t config = {};          // [SỬA] xóa về 0, tránh trường rác ở bản driver mới
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;          // 640x480
    config.jpeg_quality = 12;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.grab_mode = CAMERA_GRAB_LATEST;      // [SỬA] luôn lấy khung MỚI NHẤT, không phải khung cũ
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }

  return esp_camera_init(&config) == ESP_OK;
}

// Chụp 1 ảnh và sao chép ra vùng nhớ riêng (để còn gửi lại nếu mất mạng).
// Phải giải phóng bằng free() sau khi dùng.
static bool capturePhoto(uint8_t** outBuf, size_t* outLen) {
  if (!cameraOk) return false;

#if USE_FLASH
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(200);                               // đợi đèn sáng và cảm biến chỉnh sáng
#endif
  camera_fb_t* fb = esp_camera_fb_get();    // [SỬA] bỏ 1 khung đầu (thường tối/cũ)
  if (fb) esp_camera_fb_return(fb);
  fb = esp_camera_fb_get();
#if USE_FLASH
  digitalWrite(FLASH_LED_PIN, LOW);
#endif
  if (!fb) { LOG("Khong lay duoc frame"); return false; }

  uint8_t* copy = (uint8_t*)(psramFound() ? ps_malloc(fb->len) : malloc(fb->len));
  if (!copy) { esp_camera_fb_return(fb); LOG("Het bo nho"); return false; }
  memcpy(copy, fb->buf, fb->len);
  *outBuf = copy;
  *outLen = fb->len;
  esp_camera_fb_return(fb);                 // trả bộ đệm cho driver ngay
  return true;
}

// ================= 6. GỬI ẢNH QUA TELEGRAM =================
// Trả true CHỈ khi Telegram trả về "ok":true.
static bool sendPhotoBuf(const uint8_t* buf, size_t len, const String& caption) {
  if (!wifiUp()) return false;

  secured_client.stop();
  if (!secured_client.connect("api.telegram.org", 443)) {
    LOG("Khong ket noi duoc api.telegram.org");
    return false;
  }

  const String boundary = "----ESP32CamBoundary7MA4YWxk";
  String head = "--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
                String(MY_CHAT_ID) + "\r\n--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"caption\"\r\n\r\n" +
                caption + "\r\n--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"photo\"; filename=\"intruder.jpg\"\r\n" +
                "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";
  size_t totalLen = head.length() + len + tail.length();

  secured_client.print(String("POST /bot") + BOT_TOKEN + "/sendPhoto HTTP/1.1\r\n");
  secured_client.print("Host: api.telegram.org\r\n");
  secured_client.print("Content-Type: multipart/form-data; boundary=" + boundary + "\r\n");
  secured_client.print("Content-Length: " + String((unsigned long)totalLen) + "\r\n");
  secured_client.print("Connection: close\r\n\r\n");
  secured_client.print(head);

  // Gửi ảnh từng khối 1024 byte, có kiểm tra ghi thất bại
  size_t off = 0;
  uint32_t lastProgress = millis();
  while (off < len) {
    size_t chunk = (len - off < 1024) ? (len - off) : 1024;
    size_t w = secured_client.write(buf + off, chunk);
    if (w == 0) {
      if (millis() - lastProgress > 5000UL) {
        LOG("Gui anh bi dung giua chung");
        secured_client.stop();
        return false;
      }
      delay(5);
      continue;
    }
    off += w;
    lastProgress = millis();
  }
  secured_client.print(tail);

  // [SỬA] Đọc phản hồi, chỉ coi là thành công khi Telegram báo "ok":true
  bool ok = false;
  String resp;
  uint32_t deadline = millis() + 10000UL;
  while (millis() < deadline) {
    while (secured_client.available()) {
      char c = (char)secured_client.read();
      if (resp.length() < 600) resp += c;
    }
    if (resp.indexOf("\"ok\":true") >= 0)  { ok = true; break; }
    if (resp.indexOf("\"ok\":false") >= 0) { break; }
    if (!secured_client.connected() && !secured_client.available()) break;
    delay(10);
  }
  secured_client.stop();
  LOG("sendPhoto: %s", ok ? "OK" : "THAT BAI");
  return ok;
}

static void clearPendingPhoto() {
  if (pendingPhoto) { free(pendingPhoto); pendingPhoto = nullptr; }
  pendingPhotoLen = 0;
}

// Giữ ảnh (chuyển quyền sở hữu vùng nhớ) để gửi bù; thay ảnh cũ nếu có.
static void keepPendingPhoto(uint8_t* buf, size_t len, const char* caption) {
  clearPendingPhoto();
  pendingPhoto = buf;
  pendingPhotoLen = len;
  strncpy(pendingPhotoCaption, caption, PHOTO_CAPTION_MAX - 1);
  pendingPhotoCaption[PHOTO_CAPTION_MAX - 1] = '\0';
  pendingPhotoT = millis();
}

// ================= 7. THÔNG BÁO (CÓ HÀNG ĐỢI GỬI BÙ) =================
static bool sendNow(const String& text) {
  return wifiUp() && bot.sendMessage(MY_CHAT_ID, text, "");
}

// Gửi tin báo; nếu chưa gửi được (hoặc đang có tin chờ để giữ đúng thứ tự) thì xếp hàng.
static void notify(const String& text) {
  if (notifyQueue.size() == 0 && sendNow(text)) return;
  if (notifyQueue.push(text.c_str(), millis())) {
    LOG("Hang doi day, bo tin cu nhat");
  }
}

// Gửi bù các tin và ảnh đang chờ. Gọi trong loop() khi có WiFi.
static void flushPending() {
  if (!wifiUp()) return;
  if (lastFlushFailed && millis() - lastFlushFail < FLUSH_RETRY_MS) return;

  NotifyItem it;
  while (notifyQueue.peek(it)) {
    if (!sendNow(withAgeNote(it.text, it.t_ms))) {
      lastFlushFailed = true; lastFlushFail = millis();
      return;
    }
    notifyQueue.pop();
  }

  if (pendingPhoto) {
    if (!sendPhotoBuf(pendingPhoto, pendingPhotoLen,
                      withAgeNote(pendingPhotoCaption, pendingPhotoT))) {
      lastFlushFailed = true; lastFlushFail = millis();
      return;
    }
    clearPendingPhoto();
  }
  lastFlushFailed = false;
}

// Chụp ảnh và gửi; nếu gửi chưa được và keepIfFail thì giữ lại gửi bù.
static bool captureAndSend(const char* caption, bool keepIfFail) {
  uint8_t* buf = nullptr;
  size_t len = 0;
  if (!capturePhoto(&buf, &len)) return false;

  if (sendPhotoBuf(buf, len, String(caption))) {
    free(buf);
    return true;
  }
  if (keepIfFail) keepPendingPhoto(buf, len, caption);   // giữ lại, giữ quyền sở hữu buf
  else free(buf);
  return false;
}

// ================= 8. LỆNH TELEGRAM =================
static bool pinLocked() {
  if (pinLockActive && (int32_t)(millis() - pinLockUntil) >= 0) {
    pinLockActive = false;                  // hết thời gian khóa
  }
  return pinLockActive;
}

// PIN hợp lệ về mặt định dạng: đúng 4 chữ số (STM32 mới là nơi kiểm tra đúng/sai)
static bool isPinFormat(const String& pin) {
  if (pin.length() != 4) return false;
  for (unsigned i = 0; i < 4; i++) {
    char c = pin.c_str()[i];
    if (c < '0' || c > '9') return false;
  }
  return true;
}

// STM32 báo PINBAD: đếm sai, đủ MAX_WRONG_PIN lần thì khóa /disarm một lúc
static void registerPinFailure() {
  wrongPinAttempts++;
  if (wrongPinAttempts >= MAX_WRONG_PIN) {
    pinLockActive = true;
    pinLockUntil = millis() + PIN_LOCK_MS;
    wrongPinAttempts = 0;                   // đếm lại từ 0 sau khi khóa
    notify("❌ Nhập sai PIN " + String(MAX_WRONG_PIN) + " lần! Tạm khóa lệnh /disarm " + String(PIN_LOCK_MS / 1000UL) + " giây.");
  } else {
    notify("❌ Sai mã PIN! (Lần " + String(wrongPinAttempts) + "/" + String(MAX_WRONG_PIN) + "). Cú pháp: /disarm <PIN>");
  }
}

static void handleTelegramMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    String text    = bot.messages[i].text;
    text.trim();

    // Chỉ nhận lệnh từ đúng chủ
    if (chat_id != MY_CHAT_ID) {
      LOG("Tin tu chat id la: %s", chat_id.c_str());
      continue;
    }
    LOG("Lenh: %s", text.c_str());

    if (text == "/arm") {
      sendToStm("ARM");
      bot.sendMessage(chat_id, "🛡️ Đã gửi lệnh BẬT CANH GÁC (ARM) đến STM32. Trạng thái thật sẽ được báo lại khi STM32 xác nhận.", "");
    }
    else if (text.startsWith("/disarm")) {
      // [SỬA] Cú pháp: /disarm 1234. Khóa chỉ áp dụng cho lệnh này.
      if (pinLocked()) {
        long remainSec = (long)((pinLockUntil - millis()) / 1000UL);
        bot.sendMessage(chat_id, "⚠️ Lệnh /disarm đang tạm khóa. Vui lòng chờ " + String(remainSec) + " giây.", "");
        continue;
      }
      String inputPin = text.substring(7);
      inputPin.trim();

      if (!isPinFormat(inputPin)) {
        bot.sendMessage(chat_id, "ℹ️ Cú pháp: /disarm <PIN 4 chữ số>, ví dụ: /disarm 1234", "");
        continue;
      }
      // [SỬA đợt 2] Không tự so PIN nữa: gửi PIN cho STM32 kiểm tra (cùng PIN với keypad).
      // STM32 trả "DISARMED" nếu đúng, "PINBAD" nếu sai.
      char cmd[24];
      snprintf(cmd, sizeof(cmd), "DISARM %s", inputPin.c_str());
      sendToStm(cmd);
      bot.sendMessage(chat_id, "🔐 Đã gửi mã PIN cho STM32 kiểm tra. Kết quả sẽ được báo lại ngay.", "");
    }
    else if (text == "/photo") {
      bot.sendMessage(chat_id, "📸 Đang chụp ảnh, vui lòng đợi vài giây...", "");
      if (!captureAndSend("Ảnh chụp theo yêu cầu (/photo)", false)) {
        bot.sendMessage(chat_id, "⚠️ Không chụp hoặc không gửi được ảnh. Thử lại sau.", "");
      }
    }
    else if (text == "/status") {
      String s = "📊 TRẠNG THÁI HỆ THỐNG:\n";
      s += "• Canh gác (từ STM32): " + currentSystemState + "\n";
      s += "• WiFi: " + WiFi.SSID() + " (" + String(WiFi.RSSI()) + " dBm)\n";
      s += "• IP: " + WiFi.localIP().toString() + "\n";
      s += "• Camera: " + String(cameraOk ? "OK" : "LỖI") + "\n";
      s += "• Tin chờ gửi bù: " + String(notifyQueue.size()) + "/" + String(NQ_CAPACITY);
      s += (pendingPhoto ? " (+1 ảnh)" : "") + String("\n");
      s += "• Hoạt động: " + formatUptime();
      bot.sendMessage(chat_id, s, "");
    }
    else {
      String help = "🤖 DANH SÁCH LỆNH:\n";
      help += "/arm : Bật chế độ canh gác\n";
      help += "/disarm <PIN> : Tắt canh gác (kèm mật mã)\n";
      help += "/photo : Chụp và gửi ảnh ngay\n";
      help += "/status : Kiểm tra trạng thái hệ thống";
      bot.sendMessage(chat_id, help, "");
    }
  }
}

// Bỏ qua mọi lệnh tồn đọng trên Telegram. Trả về số tin đã bỏ.
// [SỬA] Bản cũ chạy cả lệnh cũ tồn đọng (vd "/disarm 1234" gửi từ hôm qua).
static int drainOldUpdates() {
  int total = 0;
  for (int i = 0; i < MAX_DRAIN_CALLS; i++) {
    int n = bot.getUpdates(bot.last_message_received + 1);
    if (n <= 0) break;
    total += n;
  }
  return total;
}

// ================= 9. DỮ LIỆU TỪ STM32 (UART) =================
static void handleStmLine(const char* line) {
  if (strcmp(line, "ALARM") == 0) {
    currentSystemState = "ALARM";
    // Chụp NGAY lúc báo động (trước khi gửi chữ) để ảnh đúng thời điểm đột nhập
    uint8_t* buf = nullptr;
    size_t len = 0;
    bool got = capturePhoto(&buf, &len);

    notify("🚨🚨 CẢNH BÁO ĐỘT NHẬP! Phát hiện xâm nhập trái phép!");

    if (got) {
      const char* cap = "🚨 ẢNH CHỤP TẠI THỜI ĐIỂM BÁO ĐỘNG!";
      if (notifyQueue.size() == 0 && sendPhotoBuf(buf, len, String(cap))) {
        free(buf);
      } else {
        keepPendingPhoto(buf, len, cap);    // gửi bù khi có mạng
      }
    } else {
      notify("⚠️ Không chụp được ảnh từ camera.");
    }
  }
  else if (strcmp(line, "ARMED") == 0) {
    currentSystemState = "ARMED";
    notify("🛡️ Hệ thống đã chuyển sang trạng thái: CANH GÁC (ARMED).");
  }
  else if (strcmp(line, "DISARMED") == 0) {
    currentSystemState = "DISARMED";
    wrongPinAttempts = 0;                  // tắt được rồi: đếm sai PIN về 0
    notify("🟢 Hệ thống đã chuyển sang trạng thái: ĐÃ TẮT CANH GÁC (DISARMED).");
  }
  else if (strcmp(line, "PINBAD") == 0) {
    registerPinFailure();
  }
  // Dòng lạ: bỏ qua
}

// [SỬA] Đọc không chặn, ghép từng byte thành dòng
static void checkUartFromSTM32() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (!stmOverflow && stmLen > 0) {
        stmLine[stmLen] = '\0';
        handleStmLine(stmLine);
      }
      stmLen = 0;
      stmOverflow = false;
      continue;
    }
    if (stmLen < STM_LINE_MAX - 1) stmLine[stmLen++] = c;
    else stmOverflow = true;               // dòng quá dài: hủy cả dòng
  }
}

// ================= 10. WIFI (KHÔNG CHẶN) =================
static void manageWifi() {
  uint32_t now = millis();
  if (wifiUp()) {
    if (wifiDown) {
      wifiDown = false;
      needDrainUpdates = true;             // vừa có lại mạng: bỏ lệnh tồn đọng
      LOG("WiFi da ket noi, IP %s", WiFi.localIP().toString().c_str());
    }
    return;
  }

  if (!wifiDown) {                         // vừa mất mạng
    wifiDown = true;
    wifiDownSince = now;
    wifiLastRetry = now;
    LOG("Mat WiFi");
  }
  if (now - wifiLastRetry >= WIFI_RETRY_MS) {
    wifiLastRetry = now;
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  if (now - wifiDownSince >= WIFI_REBOOT_MS) {
    ESP.restart();                         // treo mạng quá lâu: khởi động lại cho sạch
  }
}

// ================= 11. SETUP & LOOP =================
void setup() {
  Serial.begin(115200);                    // UART0: nối STM32 (và máy tính khi nạp code)
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  cameraOk = initCamera();
  LOG("Camera: %s", cameraOk ? "OK" : "LOI");

  secured_client.setInsecure();            // bỏ kiểm tra chứng chỉ (tiết kiệm RAM); xem README

  // [SỬA] Không chờ vô hạn: vòng loop() tự lo nối WiFi, vẫn nhận tin STM32 khi offline
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  wifiDown = true;
  wifiDownSince = millis();
  wifiLastRetry = millis();

  // Chưa có mạng thì tin này nằm trong hàng đợi, tự gửi khi nối được WiFi
  notify(String("🚀 ESP32-CAM đã sẵn sàng! Camera: ") + (cameraOk ? "OK" : "LỖI") +
         ". Gõ /status hoặc /photo để kiểm tra.");
}

void loop() {
  // 1. Luôn lắng nghe STM32, kể cả khi mất WiFi (báo động vẫn được ghi nhận)
  checkUartFromSTM32();

  // 2. Giữ kết nối WiFi (không chặn)
  manageWifi();

  if (!wifiUp()) return;

  // 3. Có mạng: gửi bù, bỏ lệnh tồn đọng, rồi hỏi tin nhắn mới
  flushPending();

  if (needDrainUpdates) {
    int skipped = drainOldUpdates();
    needDrainUpdates = false;
    lastBotPoll = millis();
    if (skipped > 0) {
      notify("ℹ️ Đã bỏ qua " + String(skipped) + " lệnh nhận lúc ESP32 chưa/không online (để an toàn). Nếu cần, hãy gửi lại.");
    }
    return;
  }

  if (millis() - lastBotPoll >= BOT_POLL_MS) {
    lastBotPoll = millis();
    int n = bot.getUpdates(bot.last_message_received + 1);
    for (int guard = 0; n > 0 && guard < MAX_UPDATES_PER_POLL; guard++) {
      handleTelegramMessages(n);
      checkUartFromSTM32();                // không để mất tin STM32 trong lúc xử lý lệnh
      n = bot.getUpdates(bot.last_message_received + 1);
    }
  }
}
