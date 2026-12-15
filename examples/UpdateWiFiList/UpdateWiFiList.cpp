#include <ConfigManager.h> // Cấu hình ghi bộ nhớ Flash
#include <WiFiManager.h>   // Quản lý wifi (Class mới)

// Mất WiFi liên tục quá thời gian này thì mở trang đăng ký
const unsigned long PORTAL_AFTER_MS = 120000UL;

unsigned long lastConnectedAt = 0;

// --------------------------------------------------------
// HÀM CHÍNH: setup()
// --------------------------------------------------------
void setup()
{
  Serial.begin(115200);
  Serial.println(F("\nKhoi dong thiet bi"));

  if (configMgr.begin())
  {
    Serial.println(F(" - Load configuration from Flash"));
    configMgr.loadAll();
  }

  // Set MAC Address loaded from JSON config
  Serial.print(F(" - New MAC: "));
  Serial.println(configMgr.params.macAddress);
  wifiMgr.setNewMac(configMgr.params.macAddress.c_str());

  Serial.print(F(" - Is WiFi enabled: "));
  Serial.println(configMgr.params.wifiEnabled ? F("Enabled") : F("Disabled"));

  if (!configMgr.params.wifiEnabled)
    return;

  // Thử lần lượt tất cả mạng đã lưu, bắt đầu từ mạng kết nối thành công gần nhất
  for (uint8_t i = 0; i < configMgr.params.netCount; i++)
  {
    if (wifiMgr.checkAndEstablishWiFiConnection(0, 1))
      break;
  }

  if (wifiMgr.getWifiStatus())
  {
    Serial.println(F(" - WiFi: Ok"));
    Serial.print(F(" - Internet: "));
    Serial.println(wifiMgr.isInternetReady() ? F("Ok") : F("Dis"));
  }
  else
  {
    // Không mạng nào dùng được -> mở trang đăng ký (hết giờ sẽ tự restart)
    wifiMgr.registerWiFi(WiFiRegistrationMethod::SELF_STATION);
  }

  lastConnectedAt = millis();
}

// --------------------------------------------------------
// HÀM CHÍNH: loop()
// --------------------------------------------------------
void loop()
{
  if (configMgr.params.wifiEnabled)
  {
    // Duy trì kết nối: 15 giây thử một lần, lỗi thì chuyển sang mạng kế tiếp
    if (wifiMgr.checkAndEstablishWiFiConnection(15000, 1))
    {
      lastConnectedAt = millis();
    }
    else if (millis() - lastConnectedAt >= PORTAL_AFTER_MS)
    {
      wifiMgr.registerWiFi(WiFiRegistrationMethod::SELF_STATION);
    }
  }

  // Ví dụ: tắt WiFi để tiết kiệm điện (đổi false thành điều kiện của bạn)
  if (false)
  {
    Serial.println(F("Tắt Wifi"));
    wifiMgr.shutdownWiFi();
    delay(5000);
  }

  // Ví dụ: bật lại WiFi
  if (false)
  {
    Serial.println(F("Bật WiFi"));
    wifiMgr.wakeupWiFi();
    lastConnectedAt = millis();   // tính lại thời gian chờ, tránh mở portal ngay
    delay(5000);
  }

  // Code ứng dụng của bạn đặt ở đây

  delay(1000);
}