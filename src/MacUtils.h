#ifndef MAC_UTILS_H
#define MAC_UTILS_H

#include <stdint.h>

/**
 * @brief Kiểm tra và tách chuỗi MAC dạng XX:XX:XX:XX:XX:XX (chấp nhận cả dấu '-')
 * @return false nếu sai cú pháp, là địa chỉ multicast hoặc toàn số 0
 */
inline bool parseMac(const char* str, uint8_t mac[6]) {
    if (str == nullptr) return false;

    uint8_t any = 0;
    for (uint8_t i = 0; i < 17; i++) {
        char c = str[i];
        if (i % 3 == 2) {                       // Vị trí dấu phân cách
            if (c != ':' && c != '-') return false;
            continue;
        }
        uint8_t v;
        if      (c >= '0' && c <= '9') v = c - '0';
        else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
        else return false;                      // Gồm cả trường hợp chuỗi ngắn hơn

        if (i % 3 == 0) mac[i / 3] = v << 4;
        else            mac[i / 3] |= v;
        any |= v;
    }
    if (str[17] != '\0') return false;          // Chuỗi dài hơn
    return any != 0 && (mac[0] & 0x01) == 0;    // Khác 0 và là unicast
}

#endif // MAC_UTILS_H