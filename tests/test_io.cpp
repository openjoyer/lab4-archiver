#include "../include/io/file_reader.hpp"
#include "../include/io/file_writer.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <vector>
#include <string>
#include <fstream>
#include <chrono>
#include <ios>
#include <cstdint> 
#include <iterator>
#include <cstddef>
#include <stdexcept>

namespace fs = std::filesystem;

class IOTest : public ::testing::Test {
protected:
    std::string test_dir_;
    
    void SetUp() override {
        auto temp = fs::temp_directory_path();
        auto unique_name = "test_io_" + 
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        test_dir_ = (temp / unique_name).string() + "/";
        fs::create_directories(test_dir_);
    }
    
    void TearDown() override {
        fs::remove_all(test_dir_);
    }
    
    std::string CreateTestFile(const std::string& name, const std::vector<uint8_t>& data) {
        std::string path = test_dir_ + name;
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        file.close();
        return path;
    }
    
    std::vector<uint8_t> ReadTestFile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        return std::vector<uint8_t>(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );
    }
};

TEST_F(IOTest, WriterCreateNewFile) {
    std::string path = test_dir_ + "test.bin";
    std::vector<uint8_t> data = {1, 2, 3, 4, 5};
    
    Writer writer(path, false, false);
    writer.Write(data);
    writer.Close();
    
    EXPECT_TRUE(fs::exists(path));
    auto read_data = ReadTestFile(path);
    EXPECT_EQ(read_data, data);
}

TEST_F(IOTest, WriterAppendMode) {
    std::string path = test_dir_ + "test.bin";
    std::vector<uint8_t> data1 = {1, 2, 3};
    std::vector<uint8_t> data2 = {4, 5, 6};
    
    Writer writer1(path, false, false);
    writer1.Write(data1);
    writer1.Close();
    
    Writer writer2(path, true, false);
    writer2.Write(data2);
    writer2.Close();
    
    auto result = ReadTestFile(path);
    std::vector<uint8_t> expected = {1, 2, 3, 4, 5, 6};
    EXPECT_EQ(result, expected);
}

TEST_F(IOTest, WriterRewriteMode) {
    std::string path = test_dir_ + "test.bin";
    std::vector<uint8_t> data = {1, 2, 3, 4, 5};
    
    Writer writer1(path, false, false);
    writer1.Write(data);
    writer1.Close();
    
    Writer writer2(path, false, true);
    writer2.SetPos(2);
    std::vector<uint8_t> new_data = {99};
    writer2.Write(new_data);
    writer2.Close();
    
    auto result = ReadTestFile(path);
    std::vector<uint8_t> expected = {1, 2, 99, 4, 5};
    EXPECT_EQ(result, expected);
}

TEST_F(IOTest, WriterEmptyData) {
    std::string path = test_dir_ + "empty.bin";
    std::vector<uint8_t> data = {};
    
    Writer writer(path, false, false);
    writer.Write(data);
    writer.Close();
    
    EXPECT_TRUE(fs::exists(path));
    EXPECT_EQ(fs::file_size(path), 0);
}

TEST_F(IOTest, WriterLargeData) {
    std::string path = test_dir_ + "large.bin";
    std::vector<uint8_t> data(1024 * 1024);
    for(size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<uint8_t>(i % 256);
    }
    
    Writer writer(path, false, false);
    writer.Write(data);
    writer.Close();
    
    auto result = ReadTestFile(path);
    EXPECT_EQ(result, data);
}


TEST_F(IOTest, ReaderReadWholeFile) {
    std::vector<uint8_t> data = {1, 2, 3, 4, 5};
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    auto result = reader.Read(5);
    reader.Close();
    
    EXPECT_EQ(result, data);
}

TEST_F(IOTest, ReaderReadChunks) {
    std::vector<uint8_t> data = {1, 2, 3, 4, 5, 6, 7, 8};
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    auto chunk1 = reader.Read(3);
    auto chunk2 = reader.Read(3);
    auto chunk3 = reader.Read(2);
    reader.Close();
    
    std::vector<uint8_t> expected1 = {1, 2, 3};
    std::vector<uint8_t> expected2 = {4, 5, 6};
    std::vector<uint8_t> expected3 = {7, 8};
    
    EXPECT_EQ(chunk1, expected1);
    EXPECT_EQ(chunk2, expected2);
    EXPECT_EQ(chunk3, expected3);
}

TEST_F(IOTest, ReaderReadBuffered) {
    std::vector<uint8_t> data(10000);
    for(size_t i = 0; i < data.size(); ++i) {
        data[i] = static_cast<uint8_t>(i % 256);
    }
    std::string path = CreateTestFile("large.bin", data);
    
    Reader reader(path);
    std::vector<uint8_t> result;
    
    while(!reader.IsEof()) {
        auto chunk = reader.Read();
        result.insert(result.end(), chunk.begin(), chunk.end());
    }
    reader.Close();
    
    EXPECT_EQ(result, data);
}

TEST_F(IOTest, ReaderSkipBytes) {
    std::vector<uint8_t> data = {1, 2, 3, 4, 5, 6, 7, 8};
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    reader.Read(2);
    reader.SkipBytes(3);
    auto result = reader.Read(3);
    reader.Close();
    
    std::vector<uint8_t> expected = {6, 7, 8};
    EXPECT_EQ(result, expected);
}

TEST_F(IOTest, ReaderGetFileSize) {
    std::vector<uint8_t> data(1234);
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    size_t size = reader.GetFileSize();
    reader.Close();
    
    EXPECT_EQ(size, 1234);
}

TEST_F(IOTest, ReaderGetPosition) {
    std::vector<uint8_t> data = {1, 2, 3, 4, 5};
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    EXPECT_EQ(reader.GetPos(), 0);
    
    reader.Read(2);
    EXPECT_EQ(reader.GetPos(), 2);
    
    reader.Read(3);
    EXPECT_EQ(reader.GetPos(), 5);
    
    reader.Close();
}

TEST_F(IOTest, ReaderIsEof) {
    std::vector<uint8_t> data = {1, 2, 3};
    std::string path = CreateTestFile("test.bin", data);
    
    Reader reader(path);
    EXPECT_FALSE(reader.IsEof());
    
    reader.Read(3);
    EXPECT_TRUE(reader.IsEof());
    
    reader.Close();
}

TEST_F(IOTest, ReaderEmptyFile) {
    std::vector<uint8_t> data = {};
    std::string path = CreateTestFile("empty.bin", data);
    
    Reader reader(path);
    EXPECT_EQ(reader.GetFileSize(), 0);
    EXPECT_TRUE(reader.IsEof());
    reader.Close();
}

TEST_F(IOTest, ReaderNonexistentFile) {
    EXPECT_THROW({
        Reader reader(test_dir_ + "nonexistent.bin");
    }, std::invalid_argument);
}


TEST_F(IOTest, WriteAndReadSameData) {
    std::string path = test_dir_ + "test.bin";
    std::vector<uint8_t> original(5000);
    for(size_t i = 0; i < original.size(); ++i) {
        original[i] = static_cast<uint8_t>(i % 256);
    }
    
    Writer writer(path, false, false);
    writer.Write(original);
    writer.Close();
    
    Reader reader(path);
    std::vector<uint8_t> read_back;
    while(!reader.IsEof()) {
        auto chunk = reader.Read();
        read_back.insert(read_back.end(), chunk.begin(), chunk.end());
    }
    reader.Close();
    
    EXPECT_EQ(read_back, original);
}