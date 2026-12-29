/**
 * @file    07_FullFeaturedNode.ino
 * @brief   Full-featured non-blocking IoT node: multi-level button, LED states, Serial CLI.
 *          Ví dụ hoàn chỉnh: Node IoT không chặn với nút bấm đa mức, LED 3 chế độ và Serial CLI.
 * @details 1. Button (GPIO0 on ESP32, D4/GPIO2 on ESP8266):
 *             - Hold 3s: Toggle WiFi ON/OFF (wakeupWiFi / shutdownWiFi).
 *               Giữ 3s : Bật / Tắt WiFi.
 *             - Hold 8s: Open AP configuration portal (registerWiFi).
 *               Giữ 8s : Mở trang Web Adhoc cấu hình.
 *          2. Non-blocking LED:
 *             - Connected : OFF / Đã có WiFi : Tắt.
 *             - Lost WiFi : Blink 1x/s / Mất WiFi : Nháy 1 lần/giây.
 *             - WiFi OFF  : Blink 1x/3s / Đang tắt WiFi : Nháy chậm 1 lần/3 giây.
 *          3. Serial Monitor CLI (115200 baud):
 *             - info | ap | off | on | reset
 */

#include <WiFiConf.h>
#include <ConfigManager.h>

#if defined(ARDUINO_ARCH_ESP8266)
const uint8_t BUTTON_PIN = 2;                 // D4 on Wemos D1 mini
const uint8_t LED_ON = LOW, LED_OFF = HIGH;
#else
const uint8_t BUTTON_PIN = 0;                 // BOOT button on ESP32 DevKit
const uint8_t LED_ON = HIGH, LED_OFF = LOW;
#endif

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

const unsigned long HOLD_TOGGLE_MS = 3000;    // Hold 3s: Toggle WiFi
const unsigned long HOLD_AP_MS     = 8000;    // Hold 8s: Open AP portal

/**
 * @brief Update status LED non-blockingly based on WiFi state.
 *        Cập nhật LED trạng thái theo kiểu non-blocking.
 */
void updateLed() {
    unsigned long now = millis();
    bool on = false;

    if (!configMgr.params.wifiEnabled) {
        on = (now % 3000) < 100;
    } else if (!wifiMgr.isConnected()) {
        on = (now % 1000) < 100;
    } else {
        on = false;
    }
    digitalWrite(LED_BUILTIN, on ? LED_ON : LED_OFF);
}

/**
 * @brief Handle multi-level button holds (3s toggle WiFi, 8s open AP).
 *        Xử lý nút bấm đa mức thời gian giữ.
 */
void handleButton() {
    static bool pressing = false;
    static unsigned long pressedAt = 0;
    static bool apTriggered = false;

    bool isDown = (digitalRead(BUTTON_PIN) == LOW);
    if (isDown) {
        if (!pressing) {
            pressing = true;
            pressedAt = millis();
            apTriggered = false;
        } else if (!apTriggered && (millis() - pressedAt >= HOLD_AP_MS)) {
            apTriggered = true;
            Serial.println(F("\n[BTN] Giu 8s -> Mo AP cau hinh!"));
            wifiMgr.registerWiFi();
        }
    } else if (pressing) {
        unsigned long held = millis() - pressedAt;
        pressing = false;
        if (!apTriggered && held >= HOLD_TOGGLE_MS) {
            if (configMgr.params.wifiEnabled) {
                Serial.println(F("\n[BTN] Giu 3s -> Tat WiFi"));
                wifiMgr.shutdownWiFi();
            } else {
                Serial.println(F("\n[BTN] Giu 3s -> Bat lai WiFi"));
                wifiMgr.wakeupWiFi();
            }
        }
    }
}

/**
 * @brief Print current configuration to Serial Monitor.
 *        In thông tin cấu hình hiện tại ra Serial Monitor.
 */
void printConfigInfo() {
    Serial.println(F("--- Thong tin cau hinh ---"));
    Serial.printf("Device ID  : %s\n", configMgr.params.deviceID.c_str());
    Serial.printf("WiFi Enable: %s\n", configMgr.params.wifiEnabled ? "ON" : "OFF");
    Serial.printf("Connected  : %s\n", wifiMgr.isConnected() ? "YES" : "NO");
    Serial.printf("MAC that   : %s\n", wifiMgr.hardwareMac().c_str());
    Serial.printf("MAC gia    : %s\n", configMgr.params.macAddress.length() ? configMgr.params.macAddress.c_str() : "(khong)");
    Serial.printf("Danh sach (%d/%d):\n", configMgr.params.netCount, NUM_OF_SSID);
    for (uint8_t i = 0; i < configMgr.params.netCount; i++) {
        Serial.printf("  %d. %s\n", i + 1, configMgr.params.net[i].ssid.c_str());
    }
    Serial.println(F("--------------------------"));
}

/**
 * @brief Read and execute commands from Serial Monitor.
 *        Đọc và thực thi lệnh điều khiển từ Serial Monitor.
 */
void handleSerialCommand() {
    if (!Serial.available()) return;
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();

    if (cmd == "info") {
        printConfigInfo();
    } else if (cmd == "ap") {
        Serial.println(F("[CLI] Mo AP theo lenh Serial..."));
        wifiMgr.registerWiFi();
    } else if (cmd == "off") {
        wifiMgr.shutdownWiFi();
        Serial.println(F("[CLI] Da tat WiFi."));
    } else if (cmd == "on") {
        wifiMgr.wakeupWiFi();
        Serial.println(F("[CLI] Da bat lai WiFi."));
    } else if (cmd == "reset") {
        Serial.println(F("[CLI] Reset ve mac dinh va khoi dong lai..."));
        configMgr.resetToDefaults();
        delay(300);
        ESP.restart();
    } else if (cmd.length() > 0) {
        Serial.println(F("Lenh hop le: info | ap | off | on | reset"));
    }
}

/**
 * @brief Initialize hardware, serial CLI, and WiFiManager.
 *        Khởi tạo phần cứng, Serial CLI và WiFiManager.
 */
void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LED_OFF);

    delay(500);
    Serial.println(F("\n=== [07] Full Featured IoT Node ==="));
    Serial.println(F("Go 'info' de xem cau hinh | 'ap' mo web | 'off'/'on' | 'reset'"));

    wifiMgr.begin(20, 5, 4);
}

/**
 * @brief Main non-blocking application loop.
 *        Vòng lặp chính không chặn (non-blocking).
 */
void loop() {
    handleButton();
    handleSerialCommand();
    wifiMgr.loop();
    updateLed();

    static unsigned long lastTask = 0;
    if (millis() - lastTask >= 5000) {
        lastTask = millis();
        if (configMgr.params.wifiEnabled) {
            Serial.printf("[APP] WiFi: %s | IP: %s\n",
                          wifiMgr.isConnected() ? "OK" : "LOST",
                          wifiMgr.isConnected() ? WiFi.localIP().toString().c_str() : "-");
        }
    }
}
