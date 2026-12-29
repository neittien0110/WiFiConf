/**
 * @file    06_RegisterByWifiAdhoc.ino
 * @brief   Advanced example: Non-blocking button (8s hold) to launch AP portal & LED indicator.
 *          Ví dụ nâng cao: Nhấn giữ nút 8 giây mở trang đăng ký AP & LED báo trạng thái.
 * @note    - ESP32 DevKit : Built-in BOOT button (GPIO0).
 *            ESP32 DevKit : nút BOOT có sẵn trên board (GPIO0).
 *          - Wemos D1 mini: External button between D4 (GPIO2) and GND.
 *            Wemos D1 mini: nối thêm nút giữa chân D4 (GPIO2) và GND.
 */

#include <WiFiConf.h>

#if defined(ARDUINO_ARCH_ESP8266)
const uint8_t BUTTON_PIN = 2;  // GPIO2 = D4
#else
const uint8_t BUTTON_PIN = 0;  // GPIO0 = BOOT
#endif
const unsigned long HOLD_MS = 8000;       // Hold 8s to open AP / Giữ 8 giây thì bật AP
const unsigned long TASK_INTERVAL = 1000; // App task period / Chu kỳ công việc của ứng dụng

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
#if defined(ARDUINO_ARCH_ESP8266)
const uint8_t LED_ON = LOW, LED_OFF = HIGH;
#else
const uint8_t LED_ON = HIGH, LED_OFF = LOW;
#endif
const unsigned long BLINK_PERIOD = 1000;
const unsigned long BLINK_ON = 100;

/**
 * @brief Update status LED without blocking (OFF when connected, blink when lost).
 *        Cập nhật LED theo trạng thái WiFi (không chặn).
 */
void updateStatusLed() {
    bool on = !wifiMgr.isConnected() && (millis() % BLINK_PERIOD) < BLINK_ON;
    digitalWrite(LED_BUILTIN, on ? LED_ON : LED_OFF);
}

/**
 * @brief Non-blocking button hold check.
 *        Kiểm tra nút bấm (không chặn).
 * @return true when held continuously for HOLD_MS / true khi giữ đủ HOLD_MS.
 */
bool isButtonHeld() {
    static bool pressing = false;
    static unsigned long pressedAt = 0;

    if (digitalRead(BUTTON_PIN) != LOW) {
        pressing = false;
        return false;
    }
    if (!pressing) {
        pressing = true;
        pressedAt = millis();
    }
    return millis() - pressedAt >= HOLD_MS;
}

/**
 * @brief Task to run when WiFi is connected.
 *        Việc cần làm khi có WiFi: gửi dữ liệu, đồng bộ giờ, ...
 */
void doOnlineTask() {
    Serial.println(F("WiFi OK"));
}

/**
 * @brief Task to run when WiFi is disconnected.
 *        Việc cần làm khi mất WiFi: lưu tạm dữ liệu, bật đèn báo, ...
 */
void doOfflineTask() {
    Serial.println(F("WiFi lost"));
}

/**
 * @brief Initialize button, LED, serial, and WiFiManager.
 *        Khởi tạo nút bấm, LED, Serial và WiFiManager.
 */
void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LED_OFF);
    wifiMgr.begin(20, 5, 4);
}

/**
 * @brief Main non-blocking loop.
 *        Vòng lặp chính không chặn.
 */
void loop() {
    if (isButtonHeld()) {
        Serial.println(F("Mo AP theo yeu cau"));
        wifiMgr.registerWiFi();
    }

    wifiMgr.loop();
    updateStatusLed();

    static unsigned long lastTask = 0;
    if (millis() - lastTask < TASK_INTERVAL) {
        delay(10);
        return;
    }
    lastTask = millis();

    if (wifiMgr.isConnected()) {
        doOnlineTask();
    } else {
        doOfflineTask();
    }
}
