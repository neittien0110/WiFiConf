#include <WiFiManager.h>

// Nút mở trang đăng ký, nhấn là nối xuống GND (GPIO0).
//  - ESP32 DevKit : nút BOOT có sẵn trên board
//  - Wemos D1 mini: không có sẵn, nối thêm một nút giữa chân D3 và GND
const uint8_t BUTTON_PIN = 0;
const unsigned long HOLD_MS = 8000;       // Giữ 8 giây thì bật AP
const unsigned long TASK_INTERVAL = 1000; // Chu kỳ công việc của ứng dụng

/**
 * @brief Kiểm tra nút bấm (không chặn)
 * @return true khi nút đã được giữ liên tục đủ HOLD_MS
 */
bool isButtonHeld()
{
  static bool pressing = false;
  static unsigned long pressedAt = 0;

  if (digitalRead(BUTTON_PIN) != LOW)
  {
    pressing = false;
    return false;
  }
  if (!pressing)
  {
    pressing = true;
    pressedAt = millis();
  }
  return millis() - pressedAt >= HOLD_MS;
}

/**
 * @brief Việc cần làm khi có WiFi: gửi dữ liệu, đồng bộ giờ, ...
 */
void doOnlineTask()
{
  Serial.println(F("WiFi OK"));
}

/**
 * @brief Việc cần làm khi mất WiFi: lưu tạm dữ liệu, bật đèn báo, ...
 */
void doOfflineTask()
{
  Serial.println(F("WiFi lost"));
}

/**
 * @brief Khởi tạo, chạy một lần
 */
void setup()
{
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // Đợi 20 giây giữa hai lần thử, mỗi mạng thử 5 lần,
  // chuyển mạng 4 lần mà vẫn không được thì bật AP
  wifiMgr.begin(20, 5, 4);
}

/**
 * @brief Vòng lặp chính
 */
void loop()
{
  // Giữ nút 8 giây -> mở trang đăng ký (hết giờ thiết bị tự restart)
  if (isButtonHeld())
  {
    Serial.println(F("Mo AP theo yeu cau"));
    wifiMgr.registerWiFi();
  }

  wifiMgr.loop();

  // Không dùng delay() dài để nút bấm luôn được đọc kịp
  static unsigned long lastTask = 0;
  if (millis() - lastTask < TASK_INTERVAL)
  {
    delay(10);
    return;
  }
  lastTask = millis();

  // Làm việc tùy theo trạng thái mạng
  if (wifiMgr.isConnected())
  {
    doOnlineTask();
  }
  else
  {
    doOfflineTask();
  }

  // Ví dụ: tắt WiFi để tiết kiệm điện (đổi false thành điều kiện của bạn)
  if (false)
  {
    wifiMgr.shutdownWiFi();
  }

  // Ví dụ: bật lại WiFi
  if (false)
  {
    wifiMgr.wakeupWiFi();
  }

  // Code ứng dụng của bạn đặt ở đây
}