#include "ConfigManager.h"

// ---- Cấu hình mặc định, dùng khi chưa có /_sys_config.json ----
#define DEFAULT_SSID_1     "SOICT_CORE_BOARD"
#define DEFAULT_PASS_1     "12345678"
#define DEFAULT_MAC        ""
#define DEFAULT_DEVICE_ID  "mydevice"

ConfigManager::ConfigManager() {}

bool ConfigManager::begin() {
#if defined(ARDUINO_ARCH_ESP32)
    return LittleFS.begin(true);   // Tự format nếu phân vùng còn trống
#else
    return LittleFS.begin();
#endif
}

void ConfigManager::loadDefaults() {
    params.netCount = 0;
    if (params.netCount < NUM_OF_SSID) {
        params.net[params.netCount].ssid = DEFAULT_SSID_1;
        params.net[params.netCount].password = DEFAULT_PASS_1;
        params.netCount++;
    };
    params.lastOkSsid = DEFAULT_SSID_1;
    params.macAddress = DEFAULT_MAC;
    params.deviceID = DEFAULT_DEVICE_ID;
    params.wifiEnabled = true;
}

void ConfigManager::loadAll() {
    if (!LittleFS.exists(CONFIG_FILE)) {
        loadDefaults();
        saveAll();
        return;
    }

    File f = LittleFS.open(CONFIG_FILE, "r");
    if (!f) {
        loadDefaults();
        saveAll();
        return;
    }

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, f);
    f.close();

    if (error) {
        loadDefaults();
        saveAll();
        return;
    }

    // Read general configurations
    params.lastOkSsid = doc["ok"] | DEFAULT_SSID_1;
    params.macAddress = doc["mac"] | DEFAULT_MAC;
    params.deviceID = doc["dev_id"] | DEFAULT_DEVICE_ID;
    params.wifiEnabled = doc["wifi_en"] | true;

    // Read WiFi Array
    JsonArray netArr = doc["net"].as<JsonArray>();
    params.netCount = 0;

    for (JsonObject obj : netArr) {
        if (params.netCount >= NUM_OF_SSID) break;
        params.net[params.netCount].ssid = obj["s"].as<String>();
        params.net[params.netCount].password = obj["p"].as<String>();
        params.netCount++;
    }
}

void ConfigManager::saveAll() {
    JsonDocument doc;

    JsonArray netArr = doc["net"].to<JsonArray>();
    for (uint8_t i = 0; i < params.netCount; i++) {
        JsonObject item = netArr.add<JsonObject>();
        item["s"] = params.net[i].ssid;
        item["p"] = params.net[i].password;
    }

    doc["ok"] = params.lastOkSsid;
    doc["mac"] = params.macAddress;
    doc["dev_id"] = params.deviceID;
    doc["wifi_en"] = params.wifiEnabled;

    File f = LittleFS.open(CONFIG_FILE, "w");
    if (f) {
        serializeJson(doc, f);
        f.close();
    }
}

void ConfigManager::setLastOkSsid(String ssid) {
    params.lastOkSsid = ssid;
    saveAll();
}

void ConfigManager::setMacAddress(String mac) {
    params.macAddress = mac;
    saveAll();
}

void ConfigManager::setDeviceID(String id) {
    params.deviceID = id;
    saveAll();
}

void ConfigManager::setWifiEnabled(bool enabled) {
    params.wifiEnabled = enabled;
    saveAll();
}

bool ConfigManager::addOrUpdateWiFi(String ssid, String pass, int replaceIdx) {
    // Mặc định thêm vào cuối; SSID đã có thì giữ nguyên vị trí
    int idx = params.netCount;
    for (uint8_t i = 0; i < params.netCount; i++) {
        if (params.net[i].ssid == ssid) {
            idx = i;
            break;
        }
    }

    // Danh sách đầy: chỉ lưu khi được chỉ định vị trí ghi đè
    if (idx >= NUM_OF_SSID) {
        if (replaceIdx < 0 || replaceIdx >= NUM_OF_SSID) return false;
        idx = replaceIdx;
    }

    params.net[idx].ssid = ssid;
    params.net[idx].password = pass;
    if (idx == params.netCount) params.netCount++;
    saveAll();
    return true;
}

void ConfigManager::resetToDefaults() {
    loadDefaults();
    saveAll();
}

bool ConfigManager::removeWiFi(int index) {
    if (index < 0 || index >= params.netCount) return false;

    for (uint8_t i = index; i + 1 < params.netCount; i++) {
        params.net[i] = params.net[i + 1];
    }
    params.netCount--;
    params.net[params.netCount] = WiFiCredential();
    saveAll();
    return true;
}

ConfigManager configMgr;