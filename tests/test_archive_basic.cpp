#include "../include/archive/archive_manager.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>

namespace fs = std::filesystem;

class ArchiveBasicTest : public ::testing::Test {
protected:
    ArchiveManager manager;
    std::string test_dir;
    std::string archive_path;
    std::vector<std::string> extracted_files;
    
    void SetUp() override {
        auto temp = fs::temp_directory_path();
        auto unique_name = "test_archive_basic_" + 
                          std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        test_dir = (temp / unique_name).string() + "/";
        
        fs::create_directories(test_dir);
        archive_path = test_dir + "test.haf";
    }
    
    void TearDown() override {
        fs::remove_all(test_dir);
        
        for(const auto& file : extracted_files) {
            if(fs::exists(file)) {
                fs::remove(file);
            }
        }
        extracted_files.clear();
    }
    
    void CreateFile(const std::string& path, const std::string& content) {
        std::ofstream file(path, std::ios::binary);
        file.write(content.c_str(), content.size());
        file.close();
    }
    
    void CreateBinaryFile(const std::string& path, size_t size) {
        std::ofstream file(path, std::ios::binary);
        for(size_t i = 0; i < size; ++i) {
            uint8_t byte = static_cast<uint8_t>(i % 256);
            file.write(reinterpret_cast<const char*>(&byte), 1);
        }
        file.close();
    }
    
    std::string ReadFile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        return std::string(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );
    }
    
    bool FilesEqual(const std::string& path1, const std::string& path2) {
        if(!fs::exists(path1) || !fs::exists(path2)) return false;
        if(fs::file_size(path1) != fs::file_size(path2)) return false;
        
        std::ifstream f1(path1, std::ios::binary);
        std::ifstream f2(path2, std::ios::binary);
        
        return std::equal(
            std::istreambuf_iterator<char>(f1),
            std::istreambuf_iterator<char>(),
            std::istreambuf_iterator<char>(f2)
        );
    }
};

TEST_F(ArchiveBasicTest, CreateArchive_SingleFile) {
    std::string file1 = test_dir + "file1.txt";
    CreateFile(file1, "Hello, World!");
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    EXPECT_TRUE(fs::exists(archive_path));
    EXPECT_GT(fs::file_size(archive_path), 0);
}

TEST_F(ArchiveBasicTest, CreateArchive_MultipleFiles) {
    std::string file1 = test_dir + "file1.txt";
    std::string file2 = test_dir + "file2.txt";
    std::string file3 = test_dir + "file3.txt";
    
    CreateFile(file1, "First file");
    CreateFile(file2, "Second file with more content");
    CreateFile(file3, "Third");
    
    std::vector<std::string> files = {file1, file2, file3};
    manager.CreateArchive(archive_path, files);
    
    auto file_list = manager.GetFilesList(archive_path);
    EXPECT_EQ(file_list.size(), 3);
    EXPECT_EQ(file_list[0], file1);
    EXPECT_EQ(file_list[1], file2);
    EXPECT_EQ(file_list[2], file3);
}

TEST_F(ArchiveBasicTest, CreateArchive_EmptyFile) {
    std::string file1 = test_dir + "empty.txt";
    CreateFile(file1, "");
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    auto file_list = manager.GetFilesList(archive_path);
    EXPECT_EQ(file_list.size(), 1);
    EXPECT_EQ(file_list[0], file1);
}

TEST_F(ArchiveBasicTest, CreateArchive_BinaryFile) {
    std::string file1 = test_dir + "binary.bin";
    CreateBinaryFile(file1, 2048);
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    EXPECT_TRUE(fs::exists(archive_path));
}

TEST_F(ArchiveBasicTest, CreateArchive_LargeFile) {
    std::string file1 = test_dir + "large.bin";
    CreateBinaryFile(file1, 1024 * 1024);
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    auto file_list = manager.GetFilesList(archive_path);
    EXPECT_EQ(file_list.size(), 1);
}

TEST_F(ArchiveBasicTest, CreateArchive_NonexistentFile) {
    std::string file1 = test_dir + "nonexistent.txt";
    
    std::vector<std::string> files = {file1};
    EXPECT_THROW(manager.CreateArchive(archive_path, files), std::invalid_argument);
}

TEST_F(ArchiveBasicTest, GetFilesList_EmptyArchive) {
    std::vector<std::string> files = {};
    manager.CreateArchive(archive_path, files);
    
    auto file_list = manager.GetFilesList(archive_path);
    EXPECT_EQ(file_list.size(), 0);
}

TEST_F(ArchiveBasicTest, GetFilesList_NonexistentArchive) {
    std::string fake_archive = test_dir + "nonexistent.haf";
    EXPECT_THROW(manager.GetFilesList(fake_archive), std::invalid_argument);
}

TEST_F(ArchiveBasicTest, GetFilesList_Order) {
    std::vector<std::string> files;
    for(int i = 0; i < 10; ++i) {
        std::string file = test_dir + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content " + std::to_string(i));
        files.push_back(file);
    }
    
    manager.CreateArchive(archive_path, files);
    auto file_list = manager.GetFilesList(archive_path);
    
    EXPECT_EQ(file_list.size(), 10);
    for(size_t i = 0; i < files.size(); ++i) {
        EXPECT_EQ(file_list[i], files[i]);
    }
}

TEST_F(ArchiveBasicTest, ExtractFile_SingleFile) {
    std::string file1 = test_dir + "file1.txt";
    std::string content = "Test content for extraction";
    CreateFile(file1, content);
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    fs::remove(file1);
    EXPECT_FALSE(fs::exists(file1));
    
    manager.ExtractFile(archive_path, files);
    
    auto extracted = fs::path(file1).filename().string();
    extracted_files.push_back(extracted);
    
    EXPECT_TRUE(fs::exists(extracted));
    EXPECT_EQ(ReadFile(extracted), content);
}

TEST_F(ArchiveBasicTest, ExtractFile_AllFiles) {
    std::string file1 = test_dir + "file1.txt";
    std::string file2 = test_dir + "file2.txt";
    std::string content1 = "Content 1";
    std::string content2 = "Content 2 is different";
    
    CreateFile(file1, content1);
    CreateFile(file2, content2);
    
    std::vector<std::string> files = {file1, file2};
    manager.CreateArchive(archive_path, files);
    
    fs::remove(file1);
    fs::remove(file2);
    
    std::vector<std::string> empty;
    manager.ExtractFile(archive_path, empty);
    
    auto name1 = fs::path(file1).filename().string();
    auto name2 = fs::path(file2).filename().string();
    extracted_files.push_back(name1);
    extracted_files.push_back(name2);
    
    EXPECT_TRUE(fs::exists(name1));
    EXPECT_TRUE(fs::exists(name2));
}

TEST_F(ArchiveBasicTest, ExtractFile_SpecificFiles) {
    std::string file1 = test_dir + "file1.txt";
    std::string file2 = test_dir + "file2.txt";
    std::string file3 = test_dir + "file3.txt";
    
    CreateFile(file1, "Content 1");
    CreateFile(file2, "Content 2");
    CreateFile(file3, "Content 3");
    
    std::vector<std::string> files = {file1, file2, file3};
    manager.CreateArchive(archive_path, files);
    
    fs::remove(file1);
    fs::remove(file2);
    fs::remove(file3);
    
    std::vector<std::string> to_extract = {file2};
    manager.ExtractFile(archive_path, to_extract);
    
    auto name2 = fs::path(file2).filename().string();
    extracted_files.push_back(name2);
    
    EXPECT_TRUE(fs::exists(name2));
}

TEST_F(ArchiveBasicTest, ExtractFile_BinaryPreservation) {
    std::string file1 = test_dir + "binary.bin";
    CreateBinaryFile(file1, 5000);
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    std::string backup = test_dir + "backup.bin";
    fs::copy_file(file1, backup);
    
    fs::remove(file1);
    manager.ExtractFile(archive_path, files);
    
    auto extracted = fs::path(file1).filename().string();
    extracted_files.push_back(extracted);
    
    EXPECT_TRUE(FilesEqual(extracted, backup));
}

TEST_F(ArchiveBasicTest, ExtractFile_NonexistentFile) {
    std::string file1 = test_dir + "file1.txt";
    CreateFile(file1, "Content");
    
    std::vector<std::string> files = {file1};
    manager.CreateArchive(archive_path, files);
    
    std::vector<std::string> to_extract = {test_dir + "nonexistent.txt"};
    EXPECT_THROW(manager.ExtractFile(archive_path, to_extract), std::runtime_error);
}