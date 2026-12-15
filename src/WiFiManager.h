#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

#if defined(ARDUINO_ARCH_ESP32)
    #include <WiFi.h>
#elif defined(ARDUINO_ARCH_ESP8266)
    #include <ESP8266WiFi.h>
#endif

#define DEBUG_WIFI_SETTING

class WiFiSelfEnroll;

/**
 * @brief Quản lý kết nối WiFi: thử các mạng đã lưu theo thứ tự ưu tiên, tự kết nối lại,
 *        và mở trang đăng ký (Web adhoc) khi không mạng nào dùng được.
 */
class WiFiManager {
public:
    /**
     * @brief Khởi động WiFi, gọi một lần trong setup(). Nạp cấu hình, gán MAC, thử kết nối lần đầu.
     * @param try_seconds    Số giây đợi trước khi thử lại
     * @param try_loop       Số lần thử với một mạng
     * @param change_network 0: chỉ thử mạng hiện tại, không chuyển mạng, không tự mở AP.
     *                      -1: hỏng try_loop lần thì chuyển mạng, xoay vòng không giới hạn.
     *                      N>0: được chuyển mạng N lần, mạng cuối cũng hỏng thì mở AP.
     */
    void begin(uint16_t try_seconds = 20, uint8_t try_loop = 5, int change_network = 4);

    /**
     * @brief Duy trì kết nối theo tham số của begin(), gọi liên tục trong loop().
     * @note  Mỗi lần thử kết nối chặn tối đa 10 giây.
     */
    void loop();

    /**
     * @brief Trạng thái kết nối tới router, cập nhật bởi begin() và loop().
     * @return true nếu đang kết nối
     */
    bool isConnected() const { return connected; }

    /**
     * @brief Kiểm tra Internet bằng cách phân giải tên miền (tốn thời gian, đừng gọi liên tục).
     * @return true nếu phân giải được
     */
    bool isInternetReady();

    /** @brief Bật lại WiFi sau khi đã tắt, và lưu trạng thái vào cấu hình. */
    void wakeupWiFi();

    /** @brief Tắt WiFi để tiết kiệm điện, và lưu trạng thái vào cấu hình (giữ cả sau khi restart). */
    void shutdownWiFi();

    /** @brief Mở trang đăng ký WiFi. Hàm không trả về: hết giờ thì thiết bị restart. */
    void registerWiFi();

    /** @brief MAC thật của chip (ghi lại trước khi gán MAC giả). Rỗng nếu chưa đọc. */
    String hardwareMac() const { return realMac; }

private:
    bool connected = false;
    unsigned long lastAttempt = 0;         // Thời điểm kết thúc lần thử gần nhất (ms)
    uint8_t netIndex = 0;                  // Mạng hiện tại, 0 = ưu tiên cao nhất
    uint8_t failCount = 0;                 // Số lần thử hỏng liên tiếp của mạng hiện tại
    int switchCount = 0;                   // Số lần đã chuyển mạng mà chưa kết nối được

    // Tham số của begin()
    uint16_t trySeconds = 20;
    uint8_t tryLoop = 5;
    int changeNetwork = 4;
    WiFiSelfEnroll *portal = nullptr;
    String realMac;

    /**
     * @brief Thử kết nối mạng hiện tại một lần, chặn tối đa 10 giây.
     *        Hỏng đủ số lần thì chuyển mạng hoặc mở trang đăng ký, theo tham số của begin().
     * @return true nếu kết nối được
     */
    bool tryConnect();

    /** @brief Gán địa chỉ MAC trong cấu hình; rỗng thì giữ MAC gốc của chip. */
    void applyMac();
};

extern WiFiManager wifiMgr;

#endif