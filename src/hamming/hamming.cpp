#include "../../include/hamming/hamming.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

static uint8_t EncodeByte(uint8_t nibble) {
    uint8_t d1 = (nibble >> 0) & 1;
    uint8_t d2 = (nibble >> 1) & 1;
    uint8_t d3 = (nibble >> 2) & 1;
    uint8_t d4 = (nibble >> 3) & 1;

    uint8_t p1 = d1 ^ d2 ^ d4;
    uint8_t p2 = d1 ^ d3 ^ d4;
    uint8_t p3 = d2 ^ d3 ^ d4;
    
    uint8_t hamming7 = p1 | (p2 << 1) | (d1 << 2) | (p3 << 3) | 
                       (d2 << 4) | (d3 << 5) | (d4 << 6);
    
    uint8_t parity = p1 ^ p2  ^ p3 ^ d1 ^ d2 ^ d3 ^ d4;
    
    return hamming7 | (parity << 7);
}

static uint8_t DecodeByte(uint8_t byte) {
    uint8_t p1 = (byte >> 0) & 1;
    uint8_t p2 = (byte >> 1) & 1;
    uint8_t d1 = (byte >> 2) & 1;
    uint8_t p3 = (byte >> 3) & 1;
    uint8_t d2 = (byte >> 4) & 1;
    uint8_t d3 = (byte >> 5) & 1;
    uint8_t d4 = (byte >> 6) & 1;
     
    uint8_t parity = (byte >> 7) & 1;
    uint8_t s1 = p1 ^ d1 ^ d2 ^ d4;
    uint8_t s2 = p2 ^ d1 ^ d3 ^ d4;
    uint8_t s3 = p3 ^ d2 ^ d3 ^ d4;
    uint8_t syndrome = s1 | (s2 << 1) | (s3 << 2);
    uint8_t p_total = p1 ^ p2 ^ d1 ^ p3 ^ d2 ^ d3 ^ d4 ^ parity;
     
    if (syndrome != 0 && p_total != 0) {
        byte ^= (1 << (syndrome - 1));
        d1 = (byte >> 2) & 1;
        d2 = (byte >> 4) & 1;
        d3 = (byte >> 5) & 1;
        d4 = (byte >> 6) & 1;
    }
    return d1 | (d2 << 1) | (d3 << 2) | (d4 << 3);
}

std::vector<uint8_t> HammingManager::Encode(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> encoded(data.size() * 2);
    
    for (size_t i = 0; i < data.size(); ++i) {
        encoded[i * 2] = EncodeByte(data[i] >> 4);      
        encoded[i * 2 + 1] = EncodeByte(data[i] & 0x0F);
    }
    
    return encoded;
}

std::vector<uint8_t> HammingManager::Decode(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> decoded(data.size() / 2);
    
    for (size_t i = 0; i < decoded.size(); ++i) {
        uint8_t high = DecodeByte(data[i * 2]);
        uint8_t low = DecodeByte(data[i * 2 + 1]);
        decoded[i] = (high << 4) | low;
    }
    
    return decoded;
}

std::vector<uint8_t> HammingManager::EncodeUint32(uint32_t value) {
    return Encode({
        static_cast<uint8_t>(value),
        static_cast<uint8_t>(value >> 8),
        static_cast<uint8_t>(value >> 16),
        static_cast<uint8_t>(value >> 24)
    });
}

uint32_t HammingManager::DecodeUint32(const std::vector<uint8_t>& encoded_data) {
    std::vector<uint8_t> bytes = Decode(encoded_data);
    
    return static_cast<uint32_t>(bytes[0]) |
           (static_cast<uint32_t>(bytes[1]) << 8) |
           (static_cast<uint32_t>(bytes[2]) << 16) |
           (static_cast<uint32_t>(bytes[3]) << 24);
}

std::vector<uint8_t> HammingManager::EncodeString(std::string str) {
    return Encode(std::vector<uint8_t>(str.begin(), str.end()));
}

std::string HammingManager::DecodeString(const std::vector<uint8_t>& encoded_data) {
    std::vector<uint8_t> bytes = Decode(encoded_data);
    return std::string(bytes.begin(), bytes.end());
}
