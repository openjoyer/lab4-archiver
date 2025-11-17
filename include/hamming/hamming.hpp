#pragma once
#include "../archive/archive_data.hpp"
#include <cstdint>
#include <vector>

class HammingManager {
public:
    HammingManager() = default;
    std::vector<uint8_t> Encode(const std::vector<uint8_t>& data);
    std::vector<uint8_t> Decode(const std::vector<uint8_t>& encoded);

    std::vector<uint8_t> EncodeUint32(const uint32_t value);
    uint32_t DecodeUint32(const std::vector<uint8_t>& encoded_data);

    std::vector<uint8_t> EncodeString(std::string str);
    std::string DecodeString(const std::vector<uint8_t>& encoded_data);
};