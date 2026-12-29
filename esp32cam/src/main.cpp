#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ================= 1. CẤU HÌNH THÔNG TIN =================
const char* WIFI_SSID     = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";

const char* BOT_TOKEN     = "9054067653:AAE0w8aE6wBu4WFRadadI812exWeuloB7nM";
const char* MY_CHAT_ID    = "9030789244";  // Chỉ nhận lệnh từ ID này
// [SUA] Bo SYSTEM_PIN: PIN chi do STM32 giu va kiem tra (khop PIN da doi bang ban phim, luu Flash).
// ESP32 chi chuyen tiep "DISARM <PIN>" sang STM32.

// ================= 2. KHAI BÁO CHÂN CAMERA (AI-THINKER) =================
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

// Đèn Flash LED tích hợp trên board ESP32-CAM (GPIO 4)
#define FLASH_LED_PIN      4

// ================= 3. BIẾN TOÀN CỤC & ĐỐI TƯỢNG =================
WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

unsigned long lastBotCheckTime = 0;
const unsigned long botInterval = 1000; // Kiểm tra tin nhắn Telegram mỗi 1s

String currentSystemState = "DISARMED"; // Lưu trạng thái nhận từ STM32
// [SUA] Dem sai PIN / khoa 60 s do STM32 lam (uart_link.c), ESP32 chi nhan "PINBAD" de bao lai.

// ================= 4. CÁC HÀM XỬ LÝ CAMERA =================
bool initCamera() {
  // [SUA] Khoi tao ve 0: truoc day cac truong grab_mode/fb_location... chua gan nen la gia tri rac
  camera_config_t config = {};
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
    config.frame_size = FRAMESIZE_VGA; // 640x480 (chụp nét, gửi nhanh)
    config.jpeg_quality = 12;
    config.fb_count = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
    // [SUA] fb_count = 2 ma de grab_mode mac dinh (WHEN_EMPTY) thi esp_camera_fb_get() tra ve
    // khung hinh CU nam trong bo dem => anh gui luc bao dong khong phai canh hien tai.
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;   // [SUA] khong co PSRAM thi bo dem phai o DRAM
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }

  esp_err_t err = esp_camera_init(&config);
  return (err == ESP_OK);
}

// Gửi ảnh trực tiếp từ bộ đệm Camera qua Telegram
bool sendPhotoToTelegram(const String& caption) {
  // Nhấp nháy đèn Flash nếu cần trợ sáng
  // digitalWrite(FLASH_LED_PIN, HIGH); delay(50);

  camera_fb_t * fb = esp_camera_fb_get();
  // digitalWrite(FLASH_LED_PIN, LOW);

  if (!fb) {
    Serial.println("Lỗi: Không lấy được frame ảnh từ camera!");
    return false;
  }

  String boundary = "----ESP32CamBoundary";

  // [SUA] Dung ket noi rieng cho viec upload anh. Truoc day dung chung secured_client voi
  // UniversalTelegramBot, khong doc phan hoi va khong stop() => ket noi con treo, lan
  // bot.getUpdates() ke tiep doc nham phan hoi cu cua sendPhoto va bot bi loi/mat lenh.
  WiFiClientSecure photo_client;
  photo_client.setInsecure();
  photo_client.setTimeout(10000);

  if (!photo_client.connect("api.telegram.org", 443)) {
    Serial.println("Lỗi: Không kết nối được SSL đến Telegram!");
    esp_camera_fb_return(fb);
    return false;
  }

  String head = "--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
                String(MY_CHAT_ID) + "\r\n--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"caption\"\r\n\r\n" +
                caption + "\r\n--" + boundary + "\r\n" +
                "Content-Disposition: form-data; name=\"photo\"; filename=\"intruder.jpg\"\r\n" +
                "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";

  uint32_t totalLen = head.length() + fb->len + tail.length();

  photo_client.println("POST /bot" + String(BOT_TOKEN) + "/sendPhoto HTTP/1.1");
  photo_client.println("Host: api.telegram.org");
  photo_client.println("Content-Length: " + String(totalLen));
  photo_client.println("Content-Type: multipart/form-data; boundary=" + boundary);
  photo_client.println("Connection: close");
  photo_client.println();
  photo_client.print(head);

  // Gửi dữ liệu ảnh theo từng khối 1024 bytes
  uint8_t *fbBuf = fb->buf;
  size_t fbLen = fb->len;
  for (size_t n = 0; n < fbLen; n += 1024) {
    size_t chunk = (fbLen - n < 1024) ? (fbLen - n) : 1024;
    photo_client.write(fbBuf + n, chunk);
  }
  photo_client.print(tail);

  esp_camera_fb_return(fb); // Giải phóng RAM ngay lập tức!

  // [SUA] Doc phan hoi cua Telegram de biet gui thanh cong that hay khong (truoc day luon bao "thanh cong")
  String reply = "";
  unsigned long t0 = millis();
  while (millis() - t0 < 8000) {
    while (photo_client.available()) reply += (char)photo_client.read();
    if (reply.indexOf("\"ok\":true") >= 0) break;
    if (!photo_client.connected() && !photo_client.available()) break;
    delay(10);
  }
  photo_client.stop();

  bool ok = reply.indexOf("\"ok\":true") >= 0;
  Serial.println(ok ? ">> Đã gửi ảnh thành công qua Telegram!" : ">> Gửi ảnh THẤT BẠI (Telegram không xác nhận)");
  return ok;
}

// ================= 5. XỬ LÝ LỆNH TELEGRAM =================
void handleTelegramMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    String text    = bot.messages[i].text;
    text.trim();   // [SUA] ino da co, ban nay thieu: khoang trang thua lam /arm khong khop

    // Lọc bảo mật: Bỏ qua nếu không phải chính chủ
    if (chat_id != MY_CHAT_ID) {
      Serial.println("Cảnh báo: Có tin nhắn từ Chat ID lạ: " + chat_id);
      continue;
    }

    // Lưu ý: KHÔNG in PIN ra Serial (UART này nối thẳng sang STM32 và cả USB debug)
    Serial.println(text.startsWith("/disarm") ? String("Lệnh nhận từ Telegram: /disarm ****")
                                              : "Lệnh nhận từ Telegram: " + text);

    if (text == "/arm") {
      // Gửi lệnh ARM sang STM32 qua UART
      Serial.println("ARM");
      bot.sendMessage(chat_id, "🛡️ Đã gửi lệnh BẬT CANH GÁC (ARM) đến STM32.", "");
    }
    else if (text.startsWith("/disarm")) {
      // Cú pháp: /disarm 1234
      // [SUA] Truoc day ESP32 tu so PIN voi "1234" cung roi gui "DISARM" tran => sau khi doi PIN
      // bang ban phim, /disarm 1234 van tat duoc (lo hong) con PIN moi lai bi tu choi.
      // Nay chuyen tiep "DISARM <PIN>" de STM32 kiem tra bang PIN that.
      String inputPin = text.substring(7);
      inputPin.trim();

      bool pinOk = (inputPin.length() == 4);
      for (size_t k = 0; pinOk && k < inputPin.length(); k++) {
        if (inputPin[k] < '0' || inputPin[k] > '9') pinOk = false;
      }

      if (!pinOk) {
        bot.sendMessage(chat_id, "❌ Cú pháp: /disarm <PIN 4 chữ số>", "");
      } else {
        Serial.println("DISARM " + inputPin);   // STM32 kiem tra; dung -> "DISARMED", sai -> "PINBAD"
        bot.sendMessage(chat_id, "🔐 Đã gửi PIN đến STM32 để kiểm tra...", "");
      }
    }
    else if (text == "/photo") {
      bot.sendMessage(chat_id, "📸 Đang chụp ảnh, vui lòng đợi vài giây...", "");
      sendPhotoToTelegram("Ảnh chụp theo yêu cầu qua lệnh /photo");
    }
    else if (text == "/status") {
      String statusMsg = "📊 TRẠNG THÁI HỆ THỐNG:\n";
      statusMsg += "• Trạng thái hiện tại: " + currentSystemState + "\n";
      statusMsg += "• WiFi: Kết nối tốt (" + WiFi.SSID() + ")\n";
      statusMsg += "• IP: " + WiFi.localIP().toString();
      bot.sendMessage(chat_id, statusMsg, "");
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

// ================= 6. XỬ LÝ DỮ LIỆU TỪ STM32 (UART) =================
void checkUartFromSTM32() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.length() > 0) {
      if (line == "ALARM") {
        currentSystemState = "ALARM";
        bot.sendMessage(MY_CHAT_ID, "🚨🚨 CẢNH BÁO ĐỘT NHẬP! Phát hiện xâm nhập trái phép!", "");
        sendPhotoToTelegram("🚨 ẢNH CHỤP KẺ ĐỘT NHẬP TẠI THỜI ĐIỂM BÁO ĐỘNG!");
      } 
      else if (line == "ARMED") {
        currentSystemState = "ARMED";
        bot.sendMessage(MY_CHAT_ID, "🛡️ Hệ thống đã chuyển sang trạng thái: CANH GÁC (ARMED).", "");
      } 
      else if (line == "DISARMED") {
        currentSystemState = "DISARMED";
        bot.sendMessage(MY_CHAT_ID, "🟢 Hệ thống đã chuyển sang trạng thái: ĐÃ TẮT CANH GÁC (DISARMED).", "");
      }
      else if (line == "PINBAD") {   // [SUA] STM32 bao PIN tu xa sai (hoac lenh tu xa dang bi khoa 60 s)
        bot.sendMessage(MY_CHAT_ID, "❌ Sai PIN! Sai 3 lần liên tiếp thì STM32 khóa lệnh từ xa 60 giây.", "");
      }
    }
  }
}

// ================= 7. SETUP & LOOP =================
void setup() {
  // Giao tiếp UART với máy tính / STM32 tốc độ 115200
  Serial.begin(115200);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // Khởi động Camera
  if (!initCamera()) {
    Serial.println("Lỗi: Khởi tạo Camera thất bại!");
  } else {
    Serial.println("Camera OV2640 khởi tạo thành công.");
  }

  // Kết nối WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Đang kết nối WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi đã kết nối! IP: " + WiFi.localIP().toString());

  // Bỏ qua kiểm tra chứng chỉ SSL để tiết kiệm bộ nhớ & xử lý nhanh
  secured_client.setInsecure();

  // Gửi thông báo khởi động lên Telegram
  bot.sendMessage(MY_CHAT_ID, "🚀 ESP32-CAM đã sẵn sàng! Gõ /status hoặc /photo để kiểm tra.", "");
}

void loop() {
  // Tự động kết nối lại nếu mất WiFi
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(500);
    return;
  }

  // 1. Lắng nghe UART từ STM32 gửi sang
  checkUartFromSTM32();

  // 2. Định kỳ kiểm tra tin nhắn từ Telegram Bot (Non-blocking)
  if (millis() - lastBotCheckTime > botInterval) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleTelegramMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastBotCheckTime = millis();
  }
}