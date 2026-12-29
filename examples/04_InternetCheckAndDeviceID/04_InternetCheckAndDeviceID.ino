/**
 * @file    04_InternetCheckAndDeviceID.ino
 * @brief   Intermediate example: Periodic Internet check (DNS) and custom Device ID.
 *          Ví dụ trung bình: Kiểm tra Internet định kỳ (DNS) và tùy biến Device ID.
 * @note    - wifiMgr.isConnected() checks router link only (fast).
 *            wifiMgr.isConnected() chỉ kiểm tra tới router (rất nhanh).
 *          - wifiMgr.isInternetReady() performs DNS lookup (slow, don't call every loop).
 *            wifiMgr.isInternetReady() phân giải DNS (tốn thời gian, không gọi liên tục).
 *          - AP name is formed as "AP_<DeviceID>".
 *            Device ID được ghép sau tiền tố "AP_" khi thiết bị phát WiFi cấu hình.
 */

#include <WiFiConf.h>
#include <ConfigManager.h>

const unsigned long INTERNET_CHECK_MS = 30000; // Check every 30s / Kiểm tra mỗi 30 giây

/**
 * @brief Set a custom Device ID before starting WiFi.
 *        Cấu hình Device ID trước khi khởi động WiFi.
 */
void initDeviceIdentity() {
    configMgr.begin();
    configMgr.loadAll();
    if (configMgr.params.deviceID == "mydevice" || configMgr.params.deviceID.length() == 0) {
        configMgr.setDeviceID("ESP_Node_01");
    }
}

/**
 * @brief Check internet connectivity via DNS lookup.
 *        Kiểm tra kết nối Internet bằng DNS lookup.
 * @return true if internet is reachable / true nếu truy cập được Internet.
 */
bool checkInternet() {
    if (!wifiMgr.isConnected()) return false;
    Serial.print(F("Dang kiem tra Internet (DNS)... "));
    bool ok = wifiMgr.isInternetReady();
    Serial.println(ok ? F("OK") : F("KHONG CO INTERNET"));
    return ok;
}

/**
 * @brief Initialize serial, Device ID, and WiFiManager.
 *        Khởi tạo Serial, Device ID và WiFiManager.
 */
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== [04] Internet Check & Device ID ==="));

    initDeviceIdentity();
    Serial.printf("Device ID: %s (Ten AP neu mo: AP_%s)\n",
                  configMgr.params.deviceID.c_str(),
                  configMgr.params.deviceID.c_str());

    // Wait 20s, 5 tries per network, open AP after 4 switches
    // Đợi 20 giây, mỗi mạng thử 5 lần, chuyển mạng 4 lần không được thì mở AP
    wifiMgr.begin(20, 5, 4);
}

/**
 * @brief Main loop with periodic Internet check.
 *        Vòng lặp chính kết hợp kiểm tra Internet định kỳ.
 */
void loop() {
    wifiMgr.loop();

    static unsigned long lastCheck = 0;
    if (millis() - lastCheck >= INTERNET_CHECK_MS) {
        lastCheck = millis();

        if (wifiMgr.isConnected()) {
            if (checkInternet()) {
                Serial.println(F("-> San sang gui du lieu len Cloud!"));
            } else {
                Serial.println(F("-> Co WiFi nhung mat Internet, luu tam du lieu."));
            }
        } else {
            Serial.println(F("-> Chua ket noi duoc Router."));
        }
    }
}
