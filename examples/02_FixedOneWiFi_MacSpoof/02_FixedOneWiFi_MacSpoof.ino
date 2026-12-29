/**
 * @file    02_FixedOneWiFi_MacSpoof.ino
 * @brief   Basic example: 1 fixed WiFi network with MAC address spoofing.
 *          Ví dụ cơ bản: 1 mạng WiFi cố định kết hợp thay đổi địa chỉ MAC.
 * @note    - MAC format must be XX:XX:XX:XX:XX:XX (or '-'), unicast, non-zero.
 *            MAC phải đúng dạng XX:XX:XX:XX:XX:XX (chấp nhận '-'), unicast, khác 0.
 *          - Real hardware MAC is saved in wifiMgr.hardwareMac().
 *            Thư viện tự lưu MAC thật vào wifiMgr.hardwareMac() trước khi đổi.
 */

#include <WiFiConf.h>
#include <ConfigManager.h>

const char* FIXED_SSID = "SOICT_CORE_BOARD";
const char* FIXED_PASS = "12345678";
const char* SPOOF_MAC  = "02:AA:BB:CC:DD:01"; // Even first byte = valid unicast / Byte đầu chẵn = unicast hợp lệ

/**
 * @brief Write 1 fixed WiFi network and spoofed MAC to configuration.
 *        Ghi đè cấu hình với 1 mạng WiFi cố định và địa chỉ MAC giả.
 */
void applyStaticConfig() {
    configMgr.begin();
    configMgr.loadAll();

    // Remove old networks and keep only 1 fixed network
    // Xóa các mạng cũ và chỉ giữ 1 mạng cố định
    while (configMgr.params.netCount > 0) {
        configMgr.removeWiFi(0);
    }
    configMgr.addOrUpdateWiFi(FIXED_SSID, FIXED_PASS);

    // Set spoofed MAC (pass "" to restore hardware MAC)
    // Gán địa chỉ MAC giả (truyền "" nếu muốn dùng lại MAC gốc của chip)
    configMgr.setMacAddress(SPOOF_MAC);
    configMgr.setWifiEnabled(true);
}

/**
 * @brief Initialize serial, static config, and WiFiManager.
 *        Khởi tạo Serial, cấu hình tĩnh và WiFiManager.
 */
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== [02] Fixed 1 WiFi + MAC Spoofing ==="));

    applyStaticConfig();

    // Retry every 15s, 5 tries, 0 = stay on this network only (no switch, no AP)
    // Thử lại mỗi 15 giây, thử 5 lần, 0 = chỉ ở lại mạng này (không chuyển, không mở AP)
    wifiMgr.begin(15, 5, 0);

    Serial.printf("MAC that (hardware): %s\n", wifiMgr.hardwareMac().c_str());
    Serial.printf("MAC hien tai (STA) : %s\n", WiFi.macAddress().c_str());
}

/**
 * @brief Main loop: maintain WiFi connection and log status.
 *        Vòng lặp chính: duy trì kết nối và in trạng thái.
 */
void loop() {
    wifiMgr.loop();

    static unsigned long lastLog = 0;
    if (millis() - lastLog >= 3000) {
        lastLog = millis();
        Serial.printf("Trang thai: %s | IP: %s\n",
                      wifiMgr.isConnected() ? "DA KET NOI" : "MAT KET NOI",
                      wifiMgr.isConnected() ? WiFi.localIP().toString().c_str() : "0.0.0.0");
    }
}
