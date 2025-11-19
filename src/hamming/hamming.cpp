#include "../../include/hamming/hamming.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

static uint8_t FirstHalf(uint8_t byte) {
    return byte >> 4;
}

static uint8_t SecondHalf(uint8_t byte) {
    return byte & 0x0F;
}

static void EncodeByte(uint8_t& byte) {
    uint8_t d1 = (byte >> 0) & 1;
    uint8_t d2 = (byte >> 1) & 1;
    uint8_t d3 = (byte >> 2) & 1;
    uint8_t d4 = (byte >> 3) & 1;

    uint8_t p1 = d1 ^ d2 ^ d4;
    uint8_t p2 = d1 ^ d3 ^ d4;
    uint8_t p3 = d2 ^ d3 ^ d4;
    
    uint8_t hamming7 = (p1 << 0) | (p2 << 1) | 
                       (d1 << 2) | (p3 << 3) | 
                       (d2 << 4) | (d3 << 5) | 
                       (d4 << 6);
    
    uint8_t parity = p1 ^ p2 ^ d1 ^ p3 ^ d2 ^ d3 ^ d4;

    byte = hamming7 | (parity << 7);
}

static void CountSyndromParity(const uint8_t& byte, uint8_t& syndrome, uint8_t& parity) {
    uint8_t p1 = (byte >> 0) & 1;
    uint8_t p2 = (byte >> 1) & 1;
    uint8_t d1 = (byte >> 2) & 1;
    uint8_t p3 = (byte >> 3) & 1;
    uint8_t d2 = (byte >> 4) & 1;
    uint8_t d3 = (byte >> 5) & 1;
    uint8_t d4 = (byte >> 6) & 1;
    uint8_t p_total = (byte >> 7) & 1;

    uint8_t s1 = p1 ^ d1 ^ d2 ^ d4;
    uint8_t s2 = p2 ^ d1 ^ d3 ^ d4;
    uint8_t s3 = p3 ^ d2 ^ d3 ^ d4;
    syndrome = (s3 << 2) | (s2 << 1) | s1;

    parity = p1 ^ p2 ^ d1 ^ p3 ^ d2 ^ d3 ^ d4 ^ p_total;
}

static void Repair(uint8_t& byte, const uint8_t& syndrome, 
    const uint8_t& parity, bool& success) {

    if (syndrome == 0 && parity == 0) {
        success = true;
    } else if (syndrome != 0 && parity == 1) {
        byte ^= (1 << (syndrome - 1));
        success = true;
    } else if (syndrome == 0 && parity != 0) {
        success = true;
    } else {
        success = false;
    }
}

static void DecodeByte(uint8_t& byte, bool& success) {
    uint8_t syndrome;
    uint8_t parity;
    CountSyndromParity(byte, syndrome, parity);
    Repair(byte, syndrome, parity, success);

    uint8_t d1 = (byte >> 2) & 1;
    uint8_t d2 = (byte >> 4) & 1;
    uint8_t d3 = (byte >> 5) & 1;
    uint8_t d4 = (byte >> 6) & 1;
    byte = d1 | (d2 << 1) | (d3 << 2) | (d4 << 3);
}

static uint8_t Concatenate(uint8_t first_half, uint8_t second_half) {
    return (first_half << 4) | second_half;
}

std::vector<uint8_t> HammingManager::Encode(const std::vector<uint8_t>& data) {
    std::vector<uint8_t> encoded(data.size() * 2);
    for (int i = 0; i < data.size(); ++i) {
        uint8_t byte = data[i];
        uint8_t first_half = FirstHalf(byte);
        uint8_t second_half = SecondHalf(byte);
        EncodeByte(first_half);
        EncodeByte(second_half);
        encoded[i * 2] = first_half;
        encoded[i * 2 + 1] = second_half;
    }
    return encoded;
}

std::vector<uint8_t> HammingManager::Decode(const std::vector<uint8_t>& data) {
    bool success = false;
    bool result = true;
    std::vector<uint8_t> decoded(data.size() / 2);
    for (size_t i = 0; i < decoded.size(); ++i) {
        uint8_t first_half = data[i * 2];
        uint8_t second_half = data[i * 2 + 1];
        DecodeByte(first_half, success);
        result &= success;
        DecodeByte(second_half, success);
        result &= success;
        decoded[i] = Concatenate(first_half, second_half);
    }
    return decoded;
}

std::vector<uint8_t> HammingManager::EncodeUint32(const uint32_t value) {
    std::vector<uint8_t> bytes(4);
    bytes[0] = value & 0xFF;
    bytes[1] = (value >> 8) & 0xFF;
    bytes[2] = (value >> 16) & 0xFF;
    bytes[3] = (value >> 24) & 0xFF;
    return Encode(bytes);
}
uint32_t HammingManager::DecodeUint32(const std::vector<uint8_t>& encoded_data) {
    std::vector<uint8_t> decoded_bytes = Decode(encoded_data);
    uint32_t result = 0;
    result |= static_cast<uint32_t>(decoded_bytes[0]);
    result |= static_cast<uint32_t>(decoded_bytes[1]) << 8;
    result |= static_cast<uint32_t>(decoded_bytes[2]) << 16;
    result |= static_cast<uint32_t>(decoded_bytes[3]) << 24;
    
    return result;
}

std::vector<uint8_t> HammingManager::EncodeString(std::string str) {
    std::vector<uint8_t> bytes(str.begin(), str.end());
    return Encode(bytes);
}
std::string HammingManager::DecodeString(const std::vector<uint8_t>& encoded_data) {
    std::vector<uint8_t> decoded_bytes = Decode(encoded_data);
    return std::string(decoded_bytes.begin(), decoded_bytes.end());
}