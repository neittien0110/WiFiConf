#include "WiFiManager.h"
#include "WiFiSelfEnroll.h"     // Trang đăng ký WiFi bằng Web adhoc
#include "ConfigManager.h"
#include "MacUtils.h"

#if defined(ARDUINO_ARCH_ESP32)
    #include <esp_wifi.h>           // esp_wifi_set_mac()
#elif defined(ARDUINO_ARCH_ESP8266)
    extern "C" {
        #include <user_interface.h> // wifi_set_macaddr()
    }
#endif

#if defined(DEBUG_WIFI_SETTING)
    #define WIFI_LOG(...) Serial.printf(__VA_ARGS__)
#else
    #define WIFI_LOG(...)
#endif

WiFiManager wifiMgr;

/** @brief Lưu tham số, nạp cấu hình, gán MAC và thử kết nối lần đầu */
void WiFiManager::begin(uint16_t try_seconds, uint8_t try_loop, int change_network) {
    trySeconds = try_seconds;
    tryLoop = try_loop > 0 ? try_loop : 1;
    changeNetwork = change_network;

    configMgr.begin();
    configMgr.loadAll();
    if (!configMgr.params.wifiEnabled) return;

    applyMac();
    tryConnect();
}

/** @brief Cập nhật trạng thái, đến hạn thì thử kết nối lại */
void WiFiManager::loop() {
    if (!configMgr.params.wifiEnabled) return;

    connected = (WiFi.status() == WL_CONNECTED);
    if (connected) {
        failCount = 0;
        switchCount = 0;
    } else if (millis() - lastAttempt >= trySeconds * 1000UL) {
        tryConnect();
    }
}

/** @brief Thử mạng hiện tại; hỏng đủ try_loop lần thì xử lý theo change_network */
bool WiFiManager::tryConnect() {
    if (configMgr.params.netCount == 0) {
        registerWiFi();
        return false;
    }
    if (netIndex >= configMgr.params.netCount) netIndex = 0;

    const WiFiCredential &net = configMgr.params.net[netIndex];
    WIFI_LOG("[WiFi] Connecting to %d: '%s' (%d/%d)...\n", netIndex, net.ssid.c_str(), failCount + 1, tryLoop);

    WiFi.mode(WIFI_STA);
    WiFi.begin(net.ssid.c_str(), net.password.c_str());
    connected = (WiFi.waitForConnectResult(10000) == WL_CONNECTED);
    lastAttempt = millis();

    if (connected) {
        WIFI_LOG("[WiFi] Connected\n");
        failCount = 0;
        switchCount = 0;
        if (configMgr.params.lastOkSsid != net.ssid) {
            configMgr.setLastOkSsid(net.ssid);
        }
        return true;
    }

    if (++failCount < tryLoop) return false;
    failCount = 0;

    if (changeNetwork == 0) return false;          // Ở lại mạng hiện tại
    if (changeNetwork > 0 && switchCount >= changeNetwork) {
        registerWiFi();                            // Hết lượt chuyển mạng
        return false;
    }
    if (changeNetwork > 0) switchCount++;
    netIndex = (netIndex + 1) % configMgr.params.netCount;
    return false;
}

/** @brief Kiểm tra Internet bằng cách phân giải tên miền */
bool WiFiManager::isInternetReady() {
    if (WiFi.status() != WL_CONNECTED) return false;
    IPAddress ip;
    return WiFi.hostByName("toolhub.app", ip) == 1;
}

/** @brief Đánh thức radio, gán lại MAC; loop() sẽ tự kết nối */
void WiFiManager::wakeupWiFi() {
    WIFI_LOG("[WiFi] Wake up\n");
#if defined(ARDUINO_ARCH_ESP8266)
    WiFi.forceSleepWake();
    delay(1);
#endif
    WiFi.mode(WIFI_STA);
    configMgr.setWifiEnabled(true);
    applyMac();
    failCount = 0;
    switchCount = 0;
    lastAttempt = millis() - trySeconds * 1000UL;   // loop() thử kết nối ngay
}

/** @brief Ngắt kết nối và tắt radio */
void WiFiManager::shutdownWiFi() {
    WIFI_LOG("[WiFi] Shut down\n");
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
#if defined(ARDUINO_ARCH_ESP8266)
    WiFi.forceSleepBegin();
#endif
    connected = false;
    configMgr.setWifiEnabled(false);
}

/** @brief Phát AP và trang web đăng ký */
void WiFiManager::registerWiFi() {
    if (portal == nullptr) portal = new WiFiSelfEnroll();
    portal->setup();
}

/** @brief Gán MAC trong cấu hình cho giao diện Station */
void WiFiManager::applyMac() {
    // Đọc MAC thật một lần, trước khi bị thay
    if (realMac.length() == 0) {
        WiFi.mode(WIFI_STA);
        realMac = WiFi.macAddress();
    }

    const String &str = configMgr.params.macAddress;
    if (str.length() == 0) return;

    uint8_t mac[6];
    if (!parseMac(str.c_str(), mac)) {
        WIFI_LOG("[MAC] Invalid: %s\n", str.c_str());
        return;
    }

    WiFi.mode(WIFI_STA);
#if defined(ARDUINO_ARCH_ESP32)
    bool ok = (esp_wifi_set_mac(WIFI_IF_STA, mac) == ESP_OK);
#else
    bool ok = wifi_set_macaddr(STATION_IF, mac);
#endif
    WIFI_LOG("[MAC] %s: %s\n", str.c_str(), ok ? "OK" : "FAIL");
    (void)ok;
}