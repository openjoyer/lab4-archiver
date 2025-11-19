#include "../include/archive/archive_manager.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <chrono>
#include <string>
#include <ios>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <algorithm>
#include <stdexcept>

namespace fs = std::filesystem;

class ArchiveBasicTest : public ::testing::Test {
protected:
    ArchiveManager manager_;
    std::string test_dir_;
    std::string archive_path_;
    std::vector<std::string> extracted_files_;
    
    void SetUp() override {
        auto temp = fs::temp_directory_path();
        auto unique_name = "test_archive_basic_" + 
                          std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        test_dir_ = (temp / unique_name).string() + "/";
        
        fs::create_directories(test_dir_);
        archive_path_ = test_dir_ + "test.haf";
    }
    
    void TearDown() override {
        fs::remove_all(test_dir_);
        
        for(const auto& file : extracted_files_) {
            if(fs::exists(file)) {
                fs::remove(file);
            }
        }
        extracted_files_.clear();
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

TEST_F(ArchiveBasicTest, CreateArchiveSingleFile) {
    std::string file1 = test_dir_ + "file1.txt";
    CreateFile(file1, "Hello, World!");
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    EXPECT_TRUE(fs::exists(archive_path_));
    EXPECT_GT(fs::file_size(archive_path_), 0);
}

TEST_F(ArchiveBasicTest, CreateArchiveMultipleFiles) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string file3 = test_dir_ + "file3.txt";
    
    CreateFile(file1, "First file");
    CreateFile(file2, "Second file with more content");
    CreateFile(file3, "Third");
    
    std::vector<std::string> files = {file1, file2, file3};
    manager_.CreateArchive(archive_path_, files);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 3);
    EXPECT_EQ(file_list[0], file1);
    EXPECT_EQ(file_list[1], file2);
    EXPECT_EQ(file_list[2], file3);
}

TEST_F(ArchiveBasicTest, CreateArchiveEmptyFile) {
    std::string file1 = test_dir_ + "empty.txt";
    CreateFile(file1, "");
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 1);
    EXPECT_EQ(file_list[0], file1);
}

TEST_F(ArchiveBasicTest, CreateArchiveBinaryFile) {
    std::string file1 = test_dir_ + "binary.bin";
    CreateBinaryFile(file1, 2048);
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    EXPECT_TRUE(fs::exists(archive_path_));
}

TEST_F(ArchiveBasicTest, CreateArchiveLargeFile) {
    std::string file1 = test_dir_ + "large.bin";
    CreateBinaryFile(file1, 1024 * 1024);
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 1);
}

TEST_F(ArchiveBasicTest, CreateArchiveNonexistentFile) {
    std::string file1 = test_dir_ + "nonexistent.txt";
    
    std::vector<std::string> files = {file1};
    EXPECT_THROW(manager_.CreateArchive(archive_path_, files), std::invalid_argument);
}

TEST_F(ArchiveBasicTest, GetFilesListEmptyArchive) {
    std::vector<std::string> files = {};
    manager_.CreateArchive(archive_path_, files);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 0);
}

TEST_F(ArchiveBasicTest, GetFilesListNonexistentArchive) {
    std::string fake_archive = test_dir_ + "nonexistent.haf";
    EXPECT_THROW(manager_.GetFilesList(fake_archive), std::invalid_argument);
}

TEST_F(ArchiveBasicTest, GetFilesListOrder) {
    std::vector<std::string> files;
    for(int i = 0; i < 10; ++i) {
        std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content " + std::to_string(i));
        files.push_back(file);
    }
    
    manager_.CreateArchive(archive_path_, files);
    auto file_list = manager_.GetFilesList(archive_path_);
    
    EXPECT_EQ(file_list.size(), 10);
    for(size_t i = 0; i < files.size(); ++i) {
        EXPECT_EQ(file_list[i], files[i]);
    }
}

TEST_F(ArchiveBasicTest, ExtractFileSingleFile) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string content = "Test content for extraction";
    CreateFile(file1, content);
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    fs::remove(file1);
    EXPECT_FALSE(fs::exists(file1));
    
    manager_.ExtractFile(archive_path_, files);
    
    auto extracted = fs::path(file1).filename().string();
    extracted_files_.push_back(extracted);
    
    EXPECT_TRUE(fs::exists(extracted));
    EXPECT_EQ(ReadFile(extracted), content);
}

TEST_F(ArchiveBasicTest, ExtractFileAllFiles) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string content1 = "Content 1";
    std::string content2 = "Content 2 is different";
    
    CreateFile(file1, content1);
    CreateFile(file2, content2);
    
    std::vector<std::string> files = {file1, file2};
    manager_.CreateArchive(archive_path_, files);
    
    fs::remove(file1);
    fs::remove(file2);
    
    std::vector<std::string> empty;
    manager_.ExtractFile(archive_path_, empty);
    
    auto name1 = fs::path(file1).filename().string();
    auto name2 = fs::path(file2).filename().string();
    extracted_files_.push_back(name1);
    extracted_files_.push_back(name2);
    
    EXPECT_TRUE(fs::exists(name1));
    EXPECT_TRUE(fs::exists(name2));
}

TEST_F(ArchiveBasicTest, ExtractFileSpecificFiles) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string file3 = test_dir_ + "file3.txt";
    
    CreateFile(file1, "Content 1");
    CreateFile(file2, "Content 2");
    CreateFile(file3, "Content 3");
    
    std::vector<std::string> files = {file1, file2, file3};
    manager_.CreateArchive(archive_path_, files);
    
    fs::remove(file1);
    fs::remove(file2);
    fs::remove(file3);
    
    std::vector<std::string> to_extract = {file2};
    manager_.ExtractFile(archive_path_, to_extract);
    
    auto name2 = fs::path(file2).filename().string();
    extracted_files_.push_back(name2);
    
    EXPECT_TRUE(fs::exists(name2));
}

TEST_F(ArchiveBasicTest, ExtractFileBinaryPreservation) {
    std::string file1 = test_dir_ + "binary.bin";
    CreateBinaryFile(file1, 5000);
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    std::string backup = test_dir_ + "backup.bin";
    fs::copy_file(file1, backup);
    
    fs::remove(file1);
    manager_.ExtractFile(archive_path_, files);
    
    auto extracted = fs::path(file1).filename().string();
    extracted_files_.push_back(extracted);
    
    EXPECT_TRUE(FilesEqual(extracted, backup));
}

TEST_F(ArchiveBasicTest, ExtractFileNonexistentFile) {
    std::string file1 = test_dir_ + "file1.txt";
    CreateFile(file1, "Content");
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    std::vector<std::string> to_extract = {test_dir_ + "nonexistent.txt"};
    EXPECT_THROW(manager_.ExtractFile(archive_path_, to_extract), std::runtime_error);
}