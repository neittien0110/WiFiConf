#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

#define CONFIG_FILE "/_sys_config.json"
#ifndef NUM_OF_SSID
#define NUM_OF_SSID 5
#endif

struct WiFiCredential {
    String ssid;
    String password;
};

struct PersistentParams {
    WiFiCredential net[NUM_OF_SSID];
    uint8_t netCount = 0;
    String lastOkSsid;
    String macAddress;
    String deviceID;
    bool wifiEnabled;
};

class ConfigManager {
public:
    PersistentParams params;

    ConfigManager();
    bool begin();
    void loadAll();
    void saveAll();

    // Helper operations
    void setWifiEnabled(bool enabled);
    void setDeviceID(String id);
    void setMacAddress(String mac);
    void setLastOkSsid(String ssid);

    /**
     * @brief Lưu một mạng. SSID đã có thì đổi mật khẩu tại chỗ, chưa có thì thêm vào cuối.
     * @param replaceIdx Vị trí bị ghi đè khi danh sách đã đầy
     * @return false nếu danh sách đầy mà replaceIdx không hợp lệ (không lưu gì)
     */
    bool addOrUpdateWiFi(String ssid, String pass, int replaceIdx = -1);

    /**
     * @brief Xóa mạng ở vị trí index, các mạng phía sau được dồn lên.
     * @return false nếu index không hợp lệ
     */
    bool removeWiFi(int index);

    /** @brief Xóa toàn bộ cấu hình về mặc định (mạng, Device ID, MAC, bật/tắt WiFi) và lưu lại. */
    void resetToDefaults();

private:
    void loadDefaults();
};

extern ConfigManager configMgr; 

#endif // CONFIG_MANAGER_H