/**
 * @file    05_PowerSavingDutyCycle.ino
 * @brief   Advanced example: Duty-cycle WiFi On/Off to save power.
 *          Ví dụ nâng cao: Bật/tắt WiFi theo chu kỳ để tiết kiệm điện năng.
 * @note    - shutdownWiFi() turns off radio and persists state in flash.
 *            shutdownWiFi() tắt radio và lưu trạng thái tắt vào flash (giữ cả sau restart).
 *          - wakeupWiFi() turns radio back on and triggers immediate reconnect.
 *            wakeupWiFi() bật lại radio, gán lại MAC giả và yêu cầu loop() kết nối ngay.
 */

#include <WiFiConf.h>
#include <ConfigManager.h>

const unsigned long ACTIVE_WINDOW_MS = 25000; // Max 25s active / Bật WiFi tối đa 25 giây
const unsigned long SLEEP_WINDOW_MS  = 20000; // 20s radio off / Tắt WiFi nghỉ 20 giây

bool isWifiWindow = true;
unsigned long windowStart = 0;
bool dataSentInWindow = false;

/**
 * @brief Simulate sending telemetry data when connected.
 *        Giả lập tác vụ gửi dữ liệu cảm biến khi có mạng.
 * @return true if sent / true nếu gửi xong.
 */
bool sendTelemetry() {
    Serial.printf("[SEND] Gui du lieu cam bien... (IP: %s)\n", WiFi.localIP().toString().c_str());
    return true;
}

/**
 * @brief Turn off WiFi radio to save power.
 *        Chuyển sang trạng thái tắt WiFi để tiết kiệm điện.
 */
void enterRadioSleep() {
    Serial.println(F("[PWR] Tat radio WiFi -> Nghi tiet kiem dien"));
    wifiMgr.shutdownWiFi();
    isWifiWindow = false;
    windowStart = millis();
}

/**
 * @brief Wake up WiFi radio for the next telemetry cycle.
 *        Đánh thức radio WiFi để bắt đầu chu kỳ gửi dữ liệu mới.
 */
void exitRadioSleep() {
    Serial.println(F("[PWR] Danh thuc radio WiFi"));
    wifiMgr.wakeupWiFi();
    isWifiWindow = true;
    dataSentInWindow = false;
    windowStart = millis();
}

/**
 * @brief Initialize serial and ensure WiFi is awake on boot.
 *        Khởi tạo Serial và đảm bảo WiFi được bật khi khởi động.
 */
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== [05] Power Saving Duty Cycle ==="));

    wifiMgr.begin(10, 3, -1);

    // Ensure radio is not stuck disabled from a previous session
    // Đảm bảo lúc mới bật nguồn radio không bị kẹt ở trạng thái tắt từ phiên trước
    if (!configMgr.params.wifiEnabled) {
        wifiMgr.wakeupWiFi();
    }
    windowStart = millis();
}

/**
 * @brief Non-blocking loop managing WiFi On/Off windows.
 *        Vòng lặp điều phối trạng thái Bật/Tắt WiFi không chặn.
 */
void loop() {
    if (isWifiWindow) {
        wifiMgr.loop();

        if (wifiMgr.isConnected() && !dataSentInWindow) {
            dataSentInWindow = sendTelemetry();
            enterRadioSleep();
            return;
        }

        if (millis() - windowStart >= ACTIVE_WINDOW_MS) {
            Serial.println(F("[TIMEOUT] Khong kip gui du lieu, tam tat WiFi."));
            enterRadioSleep();
        }
    } else {
        if (millis() - windowStart >= SLEEP_WINDOW_MS) {
            exitRadioSleep();
        }
    }
}
