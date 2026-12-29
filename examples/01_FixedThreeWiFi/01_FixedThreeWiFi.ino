/**
 * @file    01_FixedThreeWiFi.ino
 * @brief   Basic example: Connect to 3 fixed WiFi networks in a round-robin loop.
 *          Ví dụ cơ bản: Cố định 3 mạng WiFi và tự động chuyển mạng xoay vòng.
 * @note    - Writes 3 fixed networks into LittleFS on boot.
 *            Ghi đè cấu hình 3 mạng cố định vào bộ nhớ LittleFS khi khởi động.
 *          - change_network = -1: rotates indefinitely and does NOT auto-open AP.
 *            change_network = -1: xoay vòng vô hạn và KHÔNG tự động mở trang AP.
 *          - Supports both ESP32 and ESP8266.
 *            Hỗ trợ cả ESP32 và ESP8266.
 */

#include <WiFiConf.h>
#include <ConfigManager.h>

// List of 3 fixed WiFi networks / Danh sách 3 mạng WiFi cố định
const char* WIFI_LIST[3][2] = {
    {"WiFi_Chinh",   "matkhau1"},
    {"WiFi_DuPhong", "matkhau2"},
    {"WiFi_DiDong",  "matkhau3"}
};

/**
 * @brief Load 3 fixed WiFi credentials into the library configuration.
 *        Nạp 3 mạng WiFi cố định vào cấu hình của thư viện.
 */
void setupFixedNetworks() {
    configMgr.begin();
    configMgr.loadAll();

    // Clear old list to ensure only these 3 networks are used
    // Xóa danh sách cũ để đảm bảo đúng 3 mạng này luôn được ưu tiên
    while (configMgr.params.netCount > 0) {
        configMgr.removeWiFi(0);
    }
    for (int i = 0; i < 3; i++) {
        configMgr.addOrUpdateWiFi(WIFI_LIST[i][0], WIFI_LIST[i][1]);
    }
    configMgr.setWifiEnabled(true);
}

/**
 * @brief Initialize serial and WiFiManager (runs once on boot).
 *        Khởi tạo Serial và WiFiManager (chạy một lần khi khởi động).
 */
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== [01] Fixed 3 WiFi ==="));

    setupFixedNetworks();

    // Retry every 15s, 3 tries per network, -1 = rotate forever (no AP)
    // Thử lại mỗi 15 giây, mỗi mạng thử 3 lần, -1 = xoay vòng vô hạn (không mở AP)
    wifiMgr.begin(15, 3, -1);
}

/**
 * @brief Main loop: maintain WiFi connection.
 *        Vòng lặp chính: duy trì kết nối WiFi.
 */
void loop() {
    wifiMgr.loop();

    static unsigned long lastPrint = 0;
    if (millis() - lastPrint >= 2000) {
        lastPrint = millis();
        if (wifiMgr.isConnected()) {
            Serial.printf("Da ket noi WiFi | IP: %s\n", WiFi.localIP().toString().c_str());
        } else {
            Serial.println(F("Dang mat WiFi, thu ket noi lai o luot tiep..."));
        }
    }
}
