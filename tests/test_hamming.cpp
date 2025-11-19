#include "../include/hamming/hamming.hpp"
#include <gtest/gtest.h>
#include <cstdint>
#include <vector>
#include <string>
#include <random>
#include <cstddef>
#include <iomanip>

class HammingTest : public ::testing::Test {
protected:
    HammingManager hamming_;
    std::mt19937 rng_{42};
};

TEST_F(HammingTest, EncodeSingleByte) {
    std::vector<uint8_t> data = {0x42};
    auto encoded = hamming_.Encode(data);
    
    EXPECT_EQ(encoded.size(), 2);
}

TEST_F(HammingTest, DecodeEncodedByte) {
    std::vector<uint8_t> data = {0x42};
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    ASSERT_EQ(decoded.size(), 1);
    EXPECT_EQ(decoded[0], 0x42);
}

TEST_F(HammingTest, EncodeDecodeAllByteValues) {
    for(int i = 0; i <= 255; ++i) {
        std::vector<uint8_t> data = {static_cast<uint8_t>(i)};
        auto encoded = hamming_.Encode(data);
        auto decoded = hamming_.Decode(encoded);
        
        ASSERT_EQ(decoded.size(), 1) << "Failed for value: " << i;
        EXPECT_EQ(decoded[0], i) << "Failed for value: " << i;
    }
}

TEST_F(HammingTest, EncodeDecodeMultipleBytes) {
    std::vector<uint8_t> data = {0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0xDE, 0xF0};
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
    EXPECT_EQ(encoded.size(), data.size() * 2);
}

TEST_F(HammingTest, EncodeDecodeEmptyData) {
    std::vector<uint8_t> data = {};
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded.size(), 0);
    EXPECT_EQ(encoded.size(), 0);
}

TEST_F(HammingTest, EncodeRatio) {
    for(size_t size : {1, 10, 100, 1000, 10000}) {
        std::vector<uint8_t> data(size, 0xAA);
        auto encoded = hamming_.Encode(data);
        
        EXPECT_EQ(encoded.size(), size * 2) 
            << "Encoding ratio incorrect for size: " << size;
    }
}

TEST_F(HammingTest, EncodeDecodeUint32Zero) {
    uint32_t value = 0;
    auto encoded = hamming_.EncodeUint32(value);
    uint32_t decoded = hamming_.DecodeUint32(encoded);
    
    EXPECT_EQ(decoded, value);
    EXPECT_EQ(encoded.size(), 8);
}

TEST_F(HammingTest, EncodeDecodeUint32Max) {
    uint32_t value = 0xFFFFFFFF;
    auto encoded = hamming_.EncodeUint32(value);
    uint32_t decoded = hamming_.DecodeUint32(encoded);
    
    EXPECT_EQ(decoded, value);
}

TEST_F(HammingTest, EncodeDecodeUint32PowersOfTwo) {
    for(int i = 0; i < 32; ++i) {
        uint32_t value = 1u << i;
        auto encoded = hamming_.EncodeUint32(value);
        uint32_t decoded = hamming_.DecodeUint32(encoded);
        
        EXPECT_EQ(decoded, value) << "Failed for 2^" << i;
    }
}

TEST_F(HammingTest, EncodeDecodeUint32Random) {
    std::uniform_int_distribution<uint32_t> dist(0, 0xFFFFFFFF);
    
    for(int i = 0; i < 100; ++i) {
        uint32_t value = dist(rng_);
        auto encoded = hamming_.EncodeUint32(value);
        uint32_t decoded = hamming_.DecodeUint32(encoded);
        
        EXPECT_EQ(decoded, value) << "Failed for value: 0x" << std::hex << value;
    }
}

TEST_F(HammingTest, EncodeDecodeStringEmpty) {
    std::string text = "";
    auto encoded = hamming_.EncodeString(text);
    std::string decoded = hamming_.DecodeString(encoded);
    
    EXPECT_EQ(decoded, text);
    EXPECT_EQ(encoded.size(), 0);
}

TEST_F(HammingTest, EncodeDecodeStringASCII) {
    std::string text = "Hello, World!";
    auto encoded = hamming_.EncodeString(text);
    std::string decoded = hamming_.DecodeString(encoded);
    
    EXPECT_EQ(decoded, text);
    EXPECT_EQ(encoded.size(), text.size() * 2);
}

TEST_F(HammingTest, EncodeDecodeStringAllPrintableASCII) {
    std::string text;
    for(int i = 32; i < 127; ++i) {
        text += static_cast<char>(i);
    }
    
    auto encoded = hamming_.EncodeString(text);
    std::string decoded = hamming_.DecodeString(encoded);
    
    EXPECT_EQ(decoded, text);
}

TEST_F(HammingTest, EncodeDecodeStringWithSpecialChars) {
    std::string text = "Line1\nLine2\tTabbed\r\nWindows\0Null";
    auto encoded = hamming_.EncodeString(text);
    std::string decoded = hamming_.DecodeString(encoded);
    
    EXPECT_EQ(decoded, text);
}

TEST_F(HammingTest, EncodeDecodeStringLongPath) {
    std::string text = "/Users/test/very/long/path/to/some/239/hello/file/with/many/directories/file.txt";
    auto encoded = hamming_.EncodeString(text);
    std::string decoded = hamming_.DecodeString(encoded);
    
    EXPECT_EQ(decoded, text);
}

TEST_F(HammingTest, CorrectSingleBitErrorBit0) {
    std::vector<uint8_t> data = {0xFF};
    auto encoded = hamming_.Encode(data);
    
    encoded[0] ^= 0x01;
    
    auto decoded = hamming_.Decode(encoded);
    EXPECT_EQ(decoded[0], 0xFF);
}

TEST_F(HammingTest, CorrectSingleBitErrorAllPositions) {
    std::vector<uint8_t> data = {0xA5};
    
    for(int bit = 0; bit < 8; ++bit) {
        auto encoded = hamming_.Encode(data);
        encoded[0] ^= (1 << bit);
        
        auto decoded = hamming_.Decode(encoded);
        EXPECT_EQ(decoded[0], 0xA5);
    }
    
    for(int bit = 0; bit < 8; ++bit) {
        auto encoded = hamming_.Encode(data);
        encoded[1] ^= (1 << bit);
        
        auto decoded = hamming_.Decode(encoded);
        EXPECT_EQ(decoded[0], 0xA5);
    }
}

TEST_F(HammingTest, CorrectMultipleSingleBitErrors) {
    std::vector<uint8_t> data = {0x12, 0x34, 0x56, 0x78};
    auto encoded = hamming_.Encode(data);
    
    encoded[0] ^= 0x01;
    encoded[3] ^= 0x02;
    encoded[5] ^= 0x04;
    encoded[7] ^= 0x08;
    
    auto decoded = hamming_.Decode(encoded);
    EXPECT_EQ(decoded, data);
}

TEST_F(HammingTest, CorrectErrorsInLargeData) {
    std::vector<uint8_t> data(1000);
    for(size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<uint8_t>(i % 256);
    }
    
    auto encoded = hamming_.Encode(data);
    
    for(size_t i = 0; i < encoded.size(); i += 10) {
        encoded[i] ^= 0x01;
    }
    
    auto decoded = hamming_.Decode(encoded);
    EXPECT_EQ(decoded, data);
}

TEST_F(HammingTest, AllZeros) {
    std::vector<uint8_t> data(100, 0x00);
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
}

TEST_F(HammingTest, AllOnes) {
    std::vector<uint8_t> data(100, 0xFF);
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
}

TEST_F(HammingTest, AlternatingPattern) {
    std::vector<uint8_t> data;
    for(int i = 0; i < 100; ++i) {
        data.push_back(i % 2 == 0 ? 0xAA : 0x55);
    }
    
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
}

TEST_F(HammingTest, LargeData1KB) {
    std::vector<uint8_t> data(1024);
    for(size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<uint8_t>(i % 256);
    }
    
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
    EXPECT_EQ(encoded.size(), 2048);
}

TEST_F(HammingTest, LargeData1MB) {
    std::vector<uint8_t> data(1024 * 1024);
    std::uniform_int_distribution<int> dist(0, 255);
    
    for(size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<uint8_t>(dist(rng_));
    }
    
    auto encoded = hamming_.Encode(data);
    auto decoded = hamming_.Decode(encoded);
    
    EXPECT_EQ(decoded, data);
}