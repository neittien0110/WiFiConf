/**
 * @file    03_CheckOnceInSetup.ino
 * @brief   Check WiFi and open AP config portal ONLY ONCE during setup().
 *          Cơ chế kiểm tra WiFi và mở AP DUY NHẤT 1 LẦN trong hàm setup().
 * @details - On boot (setup): checks WiFi once. If connection fails, opens AP portal
 *            (192.168.15.1) for reconfiguration, then restarts.
 *            Lúc khởi động (setup): kiểm tra WiFi 1 lần. Nếu thất bại, mở AP cấu hình
 *            (192.168.15.1), cấu hình xong hoặc hết 5 phút sẽ tự restart.
 *          - During runtime (loop): if WiFi drops, it will NEVER open AP again;
 *            it only retries connecting on subsequent intervals.
 *            Trong quá trình chạy (loop): nếu mất WiFi sẽ KHÔNG làm gì / KHÔNG mở AP,
 *            mà chỉ đơn giản cố gắng kết nối lại ở lượt tiếp theo.
 */

#include <WiFiConf.h>

/**
 * @brief Initialize and check WiFi ONLY on boot/restart.
 *        Khởi tạo, kiểm tra WiFi và tạo AP (nếu cần) DUY NHẤT khi khởi động lại.
 */
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== [03] Check & Enroll Once In setup() ==="));

    // change_network = 0: stay on current network in loop() (never auto-open AP)
    // change_network = 0: chỉ giữ mạng hiện tại khi chạy loop() (không bao giờ tự mở AP)
    wifiMgr.begin(15, 3, 0);

    if (!wifiMgr.isConnected()) {
        Serial.println(F("Khong ket noi duoc WiFi luc khoi dong -> Mo AP 1 lan duy nhat!"));
        // Blocking call until saved/restarted or 5-minute timeout triggers restart
        // Hàm chặn cho đến khi lưu xong hoặc hết giờ (5 phút) tự restart
        wifiMgr.registerWiFi();
    }

    Serial.println(F("Khoi dong xong! Tu gio neu mat WiFi se chi thu ket noi lai."));
}

/**
 * @brief Main loop: silently retry connecting if WiFi is lost (no AP opened).
 *        Vòng lặp chính: nếu mất WiFi sẽ KHÔNG mở AP, chỉ cố gắng kết nối lại ở lượt tiếp.
 */
void loop() {
    wifiMgr.loop();

    static unsigned long lastLog = 0;
    if (millis() - lastLog >= 2000) {
        lastLog = millis();
        if (wifiMgr.isConnected()) {
            Serial.printf("[OK] IP: %s\n", WiFi.localIP().toString().c_str());
        } else {
            Serial.println(F("[WAIT] Mat WiFi -> Khong mo AP, chi cho thu ket noi lai..."));
        }
    }
}
