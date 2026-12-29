/**
 * ============================================================================
 * ĐỀ TÀI: HỆ THỐNG CẢNH BÁO ĐỘT NHẬP HỒNG NGOẠI (MÔN HỆ THỐNG NHÚNG)
 * MODULE: ESP32-CAM (NGƯỜI 5 PHỤ TRÁCH) - NỀN TẢNG ARDUINO IDE
 * TÍNH NĂNG: WiFi, Camera OV2640, Telegram Bot, UART 115200 với STM32
 * ============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"             // Thư viện can thiệp thanh ghi nguồn
#include "soc/rtc_cntl_reg.h"   // Tắt Brownout detector
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// ================= 1. CẤU HÌNH THÔNG TIN =================
const char* WIFI_SSID     = "Nguyên";   // Điền đúng tên WiFi (2.4GHz)
const char* WIFI_PASSWORD = "11223344";       // Điền mật khẩu WiFi

// Token và Chat ID Telegram của bạn
String BOT_TOKEN = "9020130526:AAGH_5c5L1q9dks6EtsvcVFhIZ3tsghMH8I";
String CHAT_ID   = "9030789244";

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

#define FLASH_LED_PIN      4

// ================= 3. ĐỐI TƯỢNG VÀ BIẾN TOÀN CỤC =================
WiFiClientSecure clientBot;
UniversalTelegramBot bot(BOT_TOKEN, clientBot);

int botRequestDelay = 300; // Quét tin nhắn mới mỗi 300ms (phản hồi siêu nhanh)
unsigned long lastTimeBotRan = 0;

String currentSystemState = "DISARMED"; // Trạng thái đồng bộ với STM32
// [SUA] Dem sai PIN / khoa 60 s do STM32 lam (uart_link.c), ESP32 chi nhan "PINBAD" de bao lai.

// ================= 4. KHỞI TẠO CAMERA OV2640 =================
bool initCamera() {
  // [SUA] Khoi tao ve 0: truoc day grab_mode/fb_location chua gan nen la gia tri rac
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
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  // Cấu hình bộ nhớ đệm: Đặt fb_count = 1 để không lưu ảnh tồn đọng
  if (psramFound()) {
    config.frame_size = FRAMESIZE_VGA;  // 640x480
    config.jpeg_quality = 12;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_CIF;  // 400x296 (nhẹ, nét, chạy mượt trong RAM nội)
    config.jpeg_quality = 14;
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;   // [SUA] khong co PSRAM thi bo dem phai o DRAM
  }

  esp_err_t err = esp_camera_init(&config);
  return (err == ESP_OK);
}

// ================= 5. HÀM CHỤP VÀ GỬI ẢNH QUA TELEGRAM =================
String sendPhotoTelegram(const String& caption) {
  const char* myDomain = "api.telegram.org";
  String getBody = "";

  camera_fb_t * fb = NULL;

  // BƯỚC 1: XẢ BỎ KHUNG HÌNH CŨ TỒN ĐỌNG TRONG BỘ ĐỆM DMA
  fb = esp_camera_fb_get();
  if (fb) {
    esp_camera_fb_return(fb); // Giải phóng vứt bỏ ảnh cũ ngay lập tức
    fb = NULL;
  }
  delay(30); // Dành 30ms cho cảm biến OV2640 quét khung hình mới tinh

  // BƯỚC 2: CHỤP KHUNG HÌNH MỚI NHẤT TẠI THỜI ĐIỂM HIỆN TẠI
  fb = esp_camera_fb_get();  
  if (!fb) {
    Serial.println("Loi: Khong the lay frame anh tu camera!");
    return "Camera capture failed";
  }  
  
  Serial.printf("Da chup xong anh moi: Kich thuoc = %d bytes\n", fb->len);

  // Tạo kết nối SSL riêng biệt để upload ảnh
  WiFiClientSecure clientPhoto;
  clientPhoto.setInsecure(); // Tắt kiểm tra SSL certificate để tăng tốc độ kết nối
  clientPhoto.setTimeout(10000);

  Serial.println("Dang ket noi den api.telegram.org:443...");
  if (clientPhoto.connect(myDomain, 443)) {
    Serial.println("Ket noi thanh cong! Dang tai anh len...");
    
    String head = "--electroniclinic\r\nContent-Disposition: form-data; name=\"chat_id\";\r\n\r\n" + CHAT_ID + 
                  "\r\n--electroniclinic\r\nContent-Disposition: form-data; name=\"caption\";\r\n\r\n" + caption + 
                  "\r\n--electroniclinic\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--electroniclinic--\r\n";

    uint32_t imageLen = fb->len;
    uint32_t extraLen = head.length() + tail.length();
    uint32_t totalLen = imageLen + extraLen;
  
    clientPhoto.println("POST /bot" + BOT_TOKEN + "/sendPhoto HTTP/1.1");
    clientPhoto.println("Host: " + String(myDomain));
    clientPhoto.println("Content-Length: " + String(totalLen));
    clientPhoto.println("Content-Type: multipart/form-data; boundary=electroniclinic");
    clientPhoto.println();
    clientPhoto.print(head);
  
    // Gửi ảnh theo từng khối 2048 bytes để tăng tốc đường truyền
    uint8_t *fbBuf = fb->buf;
    size_t fbLen = fb->len;
    for (size_t n = 0; n < fbLen; n += 2048) {
      if (n + 2048 < fbLen) {
        clientPhoto.write(fbBuf + n, 2048);
      } else {
        clientPhoto.write(fbBuf + n, fbLen - n);
      }
    }  
    clientPhoto.print(tail);
    esp_camera_fb_return(fb); // Giải phóng ngay RAM sau khi gửi xong
    
    // Đọc phản hồi xác nhận từ máy chủ Telegram
    unsigned long startTimer = millis();
    while ((startTimer + 8000) > millis()) {
      while (clientPhoto.available()) {
        char c = clientPhoto.read();
        getBody += String(c);
      }
      if (getBody.indexOf("\"ok\":true") >= 0) break;
      delay(10);
    }
    clientPhoto.stop();
    Serial.println(">> TELEGRAM DA NHAN ANH THANH CONG!");
  } else {
    getBody = "Connected to api.telegram.org failed.";
    Serial.println("Loi: Khong the ket noi den Telegram!");
    esp_camera_fb_return(fb);
  }
  return getBody;
}

// ================= 6. XỬ LÝ LỆNH TỪ TELEGRAM BOT =================
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    
    // Bảo mật: Chỉ nhận lệnh từ đúng Chat ID của chủ nhân
    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "Ban khong co quyen dieu khien thiet bi nay!", "");
      continue;
    }
    
    String text = bot.messages[i].text;
    text.trim();
    // Khong in PIN ra Serial (UART nay noi thang sang STM32 va USB debug)
    Serial.println(text.startsWith("/disarm") ? String("Lệnh nhận từ Telegram: /disarm ****")
                                              : "Lệnh nhận từ Telegram: " + text);

    // 1. Lệnh xem hướng dẫn
    if (text == "/start") {
      String welcome = "HE THONG CANH BAO DOT NHAP ESP32-CAM\n";
      welcome += "/arm : Bat che do canh gac\n";
      welcome += "/disarm <PIN> : Tat canh gac (Vi du: /disarm 1234)\n";
      welcome += "/photo : Chup va gui anh ngay lap tuc\n";
      welcome += "/status : Kiem tra trang thai he thong";
      bot.sendMessage(CHAT_ID, welcome, "");
    }
    // 2. Lệnh BẬT CANH GÁC
    else if (text == "/arm") {
      Serial.println("ARM"); // Bắn UART sang STM32
      bot.sendMessage(CHAT_ID, "Da gui lenh BAT CANH GAC (ARM) den STM32.", "");
    }
    // 3. Lệnh TẮT CANH GÁC (Kèm mã PIN)
    else if (text.startsWith("/disarm")) {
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
        bot.sendMessage(chat_id, "Cu phap: /disarm <PIN 4 chu so>", "");
      } else {
        Serial.println("DISARM " + inputPin); // STM32 kiem tra; dung -> "DISARMED", sai -> "PINBAD"
        bot.sendMessage(chat_id, "Da gui PIN den STM32 de kiem tra...", "");
      }
    }
    // 4. Lệnh CHỤP ẢNH TỨC THÌ
    else if (text == "/photo") {
      bot.sendMessage(CHAT_ID, "Dang chup anh, vui long doi giay lat...", "");
      sendPhotoTelegram("Anh chup theo yeu cau tu lenh /photo");
    }
    // 5. Lệnh KIỂM TRA TRẠNG THÁI
    else if (text == "/status") {
      String statusMsg = "TRANG THAI HE THONG:\n";
      statusMsg += "• Trang thai STM32: " + currentSystemState + "\n";
      statusMsg += "• WiFi dang ket noi: " + WiFi.SSID() + "\n";
      statusMsg += "• IP: " + WiFi.localIP().toString();
      bot.sendMessage(CHAT_ID, statusMsg, "");
    }
  }
}

// ================= 7. NHẬN DỮ LIỆU TỪ STM32 (UART) =================
void checkUartFromSTM32() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();

    if (line.length() > 0) {
      // Khi STM32 kích hoạt báo động có trộm đột nhập
      if (line == "ALARM") {
        currentSystemState = "ALARM";
        bot.sendMessage(CHAT_ID, "CANH BAO DOT NHAP! Phat hien xam nhap trai phep!", "");
        sendPhotoTelegram("ANH CHUP HIEN TRUONG TAI THOI DIEM BAO DONG!");
      } 
      // Khi STM32 báo đã vào chế độ canh gác
      else if (line == "ARMED") {
        currentSystemState = "ARMED";
        bot.sendMessage(CHAT_ID, "He thong da chuyen sang: CANH GAC (ARMED).", "");
      } 
      // Khi STM32 báo đã tắt canh gác
      else if (line == "DISARMED") {
        currentSystemState = "DISARMED";
        bot.sendMessage(CHAT_ID, "He thong da chuyen sang: TAT CANH GAC (DISARMED).", "");
      }
      // [SUA] STM32 bao PIN tu xa sai (hoac lenh tu xa dang bi khoa 60 s sau 3 lan sai)
      else if (line == "PINBAD") {
        bot.sendMessage(CHAT_ID, "Sai PIN! Sai 3 lan lien tiep thi STM32 khoa lenh tu xa 60 giay.", "");
      }
    }
  }
}

// ================= 8. SETUP & LOOP =================
void setup() {
  // TẮT MẠCH BROWNOUT DETECTOR để tránh sụt áp gây reset ESP32-CAM khi dùng cáp USB
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  // Tốc độ UART giao tiếp với STM32 và máy tính
  Serial.begin(115200);

  // Tắt đèn Flash LED (GPIO 4) để tiết kiệm nguồn
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // Khởi động Camera OV2640
  if (!initCamera()) {
    Serial.println("Loi: Khoi tao Camera that bai!");
  } else {
    Serial.println("Camera OV2640 khoi tao thanh cong.");
  }

  // Kết nối WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Dang ket noi WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi da ket noi thanh cong!");
  Serial.print("Dia chi IP: ");
  Serial.println(WiFi.localIP());

  // Bỏ qua xác thực chứng chỉ SSL để kết nối Telegram nhanh gấp 3 lần
  clientBot.setInsecure();

  // Báo sẵn sàng lên Telegram
  bot.sendMessage(CHAT_ID, "ESP32-CAM da san sang! Go /start de xem danh sach lenh.", "");
}

void loop() {
  // Tự động kết nối lại nếu mất mạng
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(500);
    return;
  }

  // 1. Luôn lắng nghe lệnh UART từ STM32 gửi sang
  checkUartFromSTM32();

  // 2. Định kỳ quét tin nhắn từ Telegram Bot (Non-blocking)
  if (millis() > lastTimeBotRan + botRequestDelay) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis();
  }
}