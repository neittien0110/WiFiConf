#include "WiFiSelfEnroll.h"         
#include "WiFiConf.h"
#include "ConfigManager.h"
#include "WebPages.h"
#include "MacUtils.h"

// Nhiều board ESP32 không định nghĩa sẵn LED_BUILTIN
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

/// @brief  the current ssid. A pointer to parambuf
String WiFiSelfEnroll::ssid;
char WiFiSelfEnroll::myssid[32];
/// @brief  the current password. A pointer to parambuf
String WiFiSelfEnroll::password;
char WiFiSelfEnroll::mypassword[20];
/// @brief  the current deviceid. A pointer to parambuf
String WiFiSelfEnroll::deviceid;
char WiFiSelfEnroll::mydeviceid[30];
#if defined(ARDUINO_ARCH_ESP32)        
    /// @brief  adhoc webserver to configure the new wifi network
    WebServer WiFiSelfEnroll::server(80);
#elif  defined(ARDUINO_ARCH_ESP8266)
    /// @brief  adhoc webserver to configure the new wifi network
    ESP8266WebServer WiFiSelfEnroll::server(80);        
#endif    

WiFiClient WiFiSelfEnroll::wificlient;
/*-------------------------------------------------------------------------*/
/// @brief send the homepage html to client
/// @details entrypoint http://192.168.15.1/
void WiFiSelfEnroll::_HomePage() {
    server.send_P(200, "text/html", PAGE_INDEX);
}

/*-------------------------------------------------------------------------*/
/// @brief send the scan wifi html to client
/// @details entrypoint http://192.168.15.1/enroll
void WiFiSelfEnroll::_EnrollPage() {
    server.send_P(200, "text/html", PAGE_ENROLL);
}

/*-------------------------------------------------------------------------*/
/// @brief WebAPI: quét các mạng xung quanh
/// @details entrypoint http://192.168.15.1/cgi/scan
/// @example [{"s":"812A","rssi":-60,"lock":true}]
void WiFiSelfEnroll::_APIScan()  {
    int n = WiFi.scanNetworks();
    #if defined(DEBUG_WIFI_SETTING)
        Serial.printf("scan done, %d networks\n", n);
    #endif
    JsonDocument doc;
    JsonArray list = doc.to<JsonArray>();
    for (int i = 0; i < n; ++i) {
    #if defined(DEBUG_WIFI_SETTING)
        Serial.printf("  '%s' ch=%d rssi=%d enc=%d %s\n", WiFi.SSID(i).c_str(), (int)WiFi.channel(i),
                      (int)WiFi.RSSI(i), (int)WiFi.encryptionType(i), WiFi.BSSIDstr(i).c_str());
    #endif
        JsonObject item = list.add<JsonObject>();
        item["s"] = WiFi.SSID(i);
        item["rssi"] = WiFi.RSSI(i);
#if defined(ARDUINO_ARCH_ESP32)
        item["lock"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
#else
        item["lock"] = WiFi.encryptionType(i) != ENC_TYPE_NONE;
#endif
    }
    WiFi.scanDelete();      // Giải phóng bộ nhớ kết quả quét
    String res;
    serializeJson(doc, res);
    server.send(200, "application/json", res);
}
/*-------------------------------------------------------------------------*/
/// @brief WebAPI: receive ssid, pass, device id and save to /_sys_config.json
/// @details exntrypoint http://192.168.15.1/cgi/save?s=ssid&p=password&d=deviceid
void WiFiSelfEnroll::_APISave()  {
#if defined(DEBUG_WIFI_SETTING)    
    Serial.println("WiFiSelf: /cgi/save");
    Serial.println(server.uri());
#endif        
    /// Xóa toàn bộ cấu hình về mặc định
    if (server.arg("clear") == "true") {
        configMgr.resetToDefaults();
        server.send(200, "text/plain", "All settings reset. Press Restart to apply.");
        return;
    }

    /// Save MAC: rỗng thì bỏ qua, sai cú pháp thì báo lỗi
    String newMac = server.arg("m");
    newMac.trim();
    if (newMac == "-") {
        configMgr.setMacAddress("");        // Xóa MAC giả, về MAC thật sau khi restart
    } else if (newMac.length() > 0) {
        uint8_t mac[6];
        if (!parseMac(newMac.c_str(), mac)) {
            server.send(400, "text/plain", "Invalid MAC address");
            return;
        }
        newMac.toUpperCase();
        newMac.replace('-', ':');
        configMgr.setMacAddress(newMac);    // Được áp dụng sau khi restart
    }

    /// Save SSID and password
    if (server.hasArg("s") && server.hasArg("p") && server.arg("s").length() > 0) {
        int replaceIdx = server.hasArg("r") ? server.arg("r").toInt() : -1;
        if (!configMgr.addOrUpdateWiFi(server.arg("s"), server.arg("p"), replaceIdx)) {
            server.send(409, "text/plain", "WiFi list is full");   // Trang web sẽ hỏi ghi đè mạng nào
            return;
        }
    }

    /// Save DeviceID
    if (server.hasArg("d")) {
        configMgr.setDeviceID(server.arg("d"));
    }

    /// Response to the web client
    server.send(200,"text/plain", "done deal");
}

/*-------------------------------------------------------------------------*/
/// @brief WebAPI: reponse the wifi configuration and device id
/// @details exntrypoint http://192.168.15.1/cgi/settings
void WiFiSelfEnroll::_APISettings()  {
    ReadWiFiConfig();
    String realMac = wifiMgr.hardwareMac();
    if (realMac.length() == 0) realMac = WiFi.macAddress();

    JsonDocument doc;
    doc["ssid"] = ssid;
    doc["did"] = deviceid;
    doc["mac"] = realMac;                           // MAC thật của chip
    doc["spoof"] = configMgr.params.macAddress;     // MAC giả, rỗng nếu không dùng
    doc["max"] = NUM_OF_SSID;
    String res;
    serializeJson(doc, res);
#if defined(DEBUG_WIFI_SETTING)    
    Serial.print("WiFiSelf: /cgi/settings - ");
    Serial.println(res);
#endif
    server.send(200, "application/json", res);
}

/*-------------------------------------------------------------------------*/
/// @brief WebAPI: trả về các mạng đã lưu theo thứ tự ưu tiên (chỉ cho biết có mật khẩu hay không)
/// @details entrypoint http://192.168.15.1/cgi/list
void WiFiSelfEnroll::_APIList()  {
    JsonDocument doc;
    JsonArray list = doc.to<JsonArray>();
    for (uint8_t i = 0; i < configMgr.params.netCount; i++) {
        JsonObject item = list.add<JsonObject>();
        item["s"] = configMgr.params.net[i].ssid;
        item["lock"] = configMgr.params.net[i].password.length() > 0;
    }
    String res;
    serializeJson(doc, res);
    server.send(200, "application/json", res);
}

/*-------------------------------------------------------------------------*/
/// @brief WebAPI: đổi chỗ một mạng với mạng liền trên (d=-1) hoặc liền dưới (d=1)
/// @details entrypoint http://192.168.15.1/cgi/move?i=index&d=-1
void WiFiSelfEnroll::_APIMove()  {
    int from = server.arg("i").toInt();
    int dir  = server.arg("d").toInt();
    int to   = from + dir;
    int count = configMgr.params.netCount;

    if (!server.hasArg("i") || (dir != 1 && dir != -1) || from < 0 || from >= count || to < 0 || to >= count) {
        server.send(400, "text/plain", "Invalid request");
        return;
    }

    WiFiCredential temp = configMgr.params.net[from];
    configMgr.params.net[from] = configMgr.params.net[to];
    configMgr.params.net[to] = temp;
    configMgr.saveAll();
    server.send(200, "text/plain", "done");
}

/*-------------------------------------------------------------------------*/
/// @brief WebAPI: xóa một mạng đã lưu
/// @details entrypoint http://192.168.15.1/cgi/delete?i=index&s=ssid
void WiFiSelfEnroll::_APIDelete()  {
    int idx = server.arg("i").toInt();
    // Đối chiếu cả tên để không xóa nhầm khi trang đang hiển thị danh sách cũ
    if (!server.hasArg("i") || idx < 0 || idx >= configMgr.params.netCount
        || configMgr.params.net[idx].ssid != server.arg("s")) {
        server.send(400, "text/plain", "Invalid request");
        return;
    }
    configMgr.removeWiFi(idx);
    server.send(200, "text/plain", "done");
}

/*-------------------------------------------------------------------------*/
/// @brief Read the ssid / password / deviceid from the loaded configuration
void WiFiSelfEnroll::ReadWiFiConfig()  {
#if defined(DEBUG_WIFI_SETTING)
    Serial.println("ReadWiFiConfig");
#endif    
    ssid = "";
    password = "";
    deviceid = configMgr.params.deviceID;
    if (configMgr.params.netCount == 0) return;

    // Ưu tiên mạng lastOkSsid, nếu không có thì lấy mạng đầu tiên
    uint8_t idx = 0;
    for (uint8_t i = 0; i < configMgr.params.netCount; i++) {
        if (configMgr.params.net[i].ssid == configMgr.params.lastOkSsid) {
            idx = i;
            break;
        }
    }
    ssid = configMgr.params.net[idx].ssid;
    password = configMgr.params.net[idx].password;
}        
    
/*-------------------------------------------------------------------------*/
/// @brief Reboot the device
void WiFiSelfEnroll::_Reboot()  {
    #if defined(DEBUG_WIFI_SETTING)           
        Serial.println("restart...");
    #endif              
    ESP.restart();
}

/*-------------------------------------------------------------------------*/
/// @brief setup the Adhoc wifi
/// @param ssid     Wifi name. E.g "My WiFi"
/// @param password  Wifi secret password.
void WiFiSelfEnroll::SetupStation(const char * adhoc_ssid, const char * adhoc_password) {
    APMode = true;
    
    // Read the current wifi config
    ReadWiFiConfig();

    IPAddress local_ip(192,168,15,1);
    IPAddress gateway(192,168,15,1);
    IPAddress subnet(255,255,255,0);

    ///LED_BUILTIN is used for wifi indicator 
    pinMode(LED_BUILTIN, OUTPUT);

    /// Indicator: start the wifi
    digitalWrite(LED_BUILTIN, HIGH);       

#if defined(DEBUG_WIFI_SETTING)
    Serial.print("Adhoc WiFi: ");
    Serial.print(adhoc_ssid);
    Serial.print(" / ");
    Serial.println(adhoc_password);
#endif    
    
    /// Tắt hẳn radio để xóa trạng thái của các lần thử kết nối Station trước đó
    WiFi.setAutoReconnect(false);
    WiFi.disconnect();
    WiFi.mode(WIFI_OFF);
    delay(200);

    /// set as a Wi-Fi station and access point simultaneously
    WiFi.mode(WIFI_AP_STA);
    delay(100);

    /// Broadcast the Adhoc WiFi. Phải phát AP trước, cấu hình IP sau
    bool apOk = WiFi.softAP(adhoc_ssid, adhoc_password);
    delay(100);
    bool ipOk = WiFi.softAPConfig(local_ip, gateway, subnet);
#if defined(DEBUG_WIFI_SETTING)
    Serial.printf("softAP: %s, softAPConfig: %s\n", apOk ? "OK" : "FAIL", ipOk ? "OK" : "FAIL");
#endif

#if defined(DEBUG_WIFI_SETTING)     
    /// WiFi is ready
    Serial.print("IP address: ");
    Serial.println(WiFi.softAPIP());
#endif    

    /// Route the website
    server.on("/", _HomePage);
    server.on("/enroll", _EnrollPage);
    server.on("/cgi/scan", _APIScan);
    server.on("/cgi/save", _APISave);
    server.on("/cgi/settings", _APISettings);
    server.on("/cgi/list", _APIList);
    server.on("/cgi/move", _APIMove);
    server.on("/cgi/delete", _APIDelete);
    server.on("/restart", _Reboot);
    /// Show the own website
    server.begin();
    _loop();
    _Reboot();
}

/// @brief loop with led indicator in a shorttime. just to debug
void WiFiSelfEnroll::_loop()  {          
    unsigned int time_in_station_mode = ADHOC_STATION_DURATION;
    while (time_in_station_mode > 0) {
    #if defined(DEBUG_WIFI_SETTING)   
        if (APMode) {
            Serial.printf("Stations connected to soft-AP = %d \n", WiFi.softAPgetStationNum());
        }
    #endif        
        //polling and call event functions
        server.handleClient();
        //Indicator
        digitalWrite(LED_BUILTIN, HIGH);       
        delay(100);
        digitalWrite(LED_BUILTIN, LOW);        
        delay(100);
        digitalWrite(LED_BUILTIN, HIGH);       
        delay(100);
        digitalWrite(LED_BUILTIN, LOW);                 
        delay(1000);
        time_in_station_mode--;
    }
}

char * WiFiSelfEnroll::GetSSID()  { 
    ssid.toCharArray(myssid, 30);
    return myssid;
}

char * WiFiSelfEnroll::GetPassword()  { 
    password.toCharArray(mypassword, 20);
    return mypassword;
}

char * WiFiSelfEnroll::GetDeviceID()  { 
    deviceid.toCharArray(mydeviceid, 30);
    return mydeviceid;
}

/**
 * @brief Kiểm tra xem ssid và password có chính xác không
 * @return true  kết nối mạng thành công
 * @return false 
 */
bool WiFiSelfEnroll::IsConfigOK(){
    // WiFi Access Status
    wl_status_t wf_status;

    // loop times try to reconnect to the AP before activating the station mode
    byte try_access_times = MAX_TRY_WIFI_ACCESS;

    /// Read the ssid and password stored in the flash memory
    ReadWiFiConfig();

    /// set as a Wi-Fi station and try to connect to the AP
    WiFi.mode(WIFI_STA);
    WiFi.begin(GetSSID(), GetPassword());
#if defined(DEBUG_WIFI_SETTING)    
    Serial.printf("Connecting to %s / %s\n", GetSSID(), GetPassword());
#endif    
    while (try_access_times > 0)
    {
        wf_status = WiFi.status();
        switch(wf_status) {
#if defined(DEBUG_WIFI_SETTING)      
          case WL_NO_SSID_AVAIL:
            Serial.println("[WiFi] SSID not found");
            break;
          case WL_CONNECT_FAILED:
            Serial.print("[WiFi] Failed - WiFi not connected! Reason: ");
            break;
          case WL_CONNECTION_LOST:
            Serial.println("[WiFi] Connection was lost");
            break;
          case WL_SCAN_COMPLETED:
            Serial.println("[WiFi] Scan is completed");
            break;
          case WL_DISCONNECTED:
            Serial.println("[WiFi] WiFi is disconnected");
            break;
#endif
          case WL_CONNECTED:
            #if defined(DEBUG_WIFI_SETTING)   
                Serial.println();
                Serial.print("Connected, IP address: ");
                Serial.println(WiFi.localIP());    
            #endif          
            return true;
                
          default:
            #if defined(DEBUG_WIFI_SETTING)
                Serial.print("[WiFi] WiFi Status: ");
                Serial.println(WiFi.status());
            #endif
            break;
        }
        try_access_times = try_access_times -1;
        delay(1000);
    }
    WiFi.disconnect();
    return false;
}

/// @brief make sure WiFi ssid/password is correct. Otherwise, raise the Adhoc AP Station with ssid = AP_<DeviceID> and password =  12345678
void WiFiSelfEnroll::setup() {
    String apName = String(SOICT_WIFI_SSID) + configMgr.params.deviceID;
    apName = apName.substring(0, 32);    // Tên WiFi tối đa 32 ký tự
    WiFiSelfEnroll::setup(apName.c_str(), SOICT_WIFI_PASSWORD);
}

/// @brief make sure WiFi ssid/password is correct. Otherwise, raise the Adhoc AP Station to enter the new config
/// @param ssid     Wifi name. E.g "My WiFi"
/// @param password  Wifi secret password.
/// @note should let it at the first part of the global setup() function in Arduino Code.
/// @example  WiFiSelfEnroll MyWiFi;  MyWiFi.setup("ABC","12345678");  
void WiFiSelfEnroll::setup(const char * adhoc_ssid, const char * adhoc_password) {
    SetupStation(adhoc_ssid, adhoc_password);
}