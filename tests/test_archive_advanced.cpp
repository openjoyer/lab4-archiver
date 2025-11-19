#include "../include/archive/archive_manager.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <vector>
#include <string>
#include <ios>
#include <iterator>
#include <cstddef>

namespace fs = std::filesystem;

class ArchiveAdvancedTest : public ::testing::Test {
protected:
    ArchiveManager manager_;
    std::string test_dir_;
    std::string archive_path_;
    std::vector<std::string> extracted_files_;
    
    void SetUp() override {
        auto temp = fs::temp_directory_path();
        auto unique_name = "test_archive_advanced_" + 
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
    
    std::string ReadFile(const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        return std::string(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );
    }
};

TEST_F(ArchiveAdvancedTest, AppendToExistingArchive) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    
    CreateFile(file1, "First file");
    CreateFile(file2, "Second file");
    
    std::vector<std::string> files1 = {file1};
    manager_.CreateArchive(archive_path_, files1);
    
    std::vector<std::string> files2 = {file2};
    manager_.AppendFile(archive_path_, files2);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 2);
}

TEST_F(ArchiveAdvancedTest, AppendMultipleFiles) {
    std::string file1 = test_dir_ + "file1.txt";
    CreateFile(file1, "Initial");
    
    std::vector<std::string> initial = {file1};
    manager_.CreateArchive(archive_path_, initial);
    
    std::vector<std::string> to_append;
    for(int i = 2; i <= 5; ++i) {
        std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content " + std::to_string(i));
        to_append.push_back(file);
    }
    
    manager_.AppendFile(archive_path_, to_append);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 5);
}

TEST_F(ArchiveAdvancedTest, DeleteSingleFile) {
    std::string file1 = test_dir_ + "file1.txt";
    CreateFile(file1, "To be deleted");
    
    std::vector<std::string> files = {file1};
    manager_.CreateArchive(archive_path_, files);
    
    manager_.DeleteFile(archive_path_, file1);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 0);
}

TEST_F(ArchiveAdvancedTest, DeleteFileFromMultiple) {
    std::vector<std::string> files;
    for(int i = 1; i <= 5; ++i) {
        std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content " + std::to_string(i));
        files.push_back(file);
    }
    
    manager_.CreateArchive(archive_path_, files);
    
    manager_.DeleteFile(archive_path_, files[2]);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 4);
    
    for(const auto& f : file_list) {
        EXPECT_NE(f, files[2]);
    }
}

TEST_F(ArchiveAdvancedTest, AppendAfterDeleteReuseSpace) {
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string file3 = test_dir_ + "file3.txt";
    
    CreateFile(file1, "Small");
    CreateFile(file2, "This is a much larger file with more content");
    CreateFile(file3, "Medium");
    
    std::vector<std::string> files = {file1, file2};
    manager_.CreateArchive(archive_path_, files);
    
    size_t size_before_delete = fs::file_size(archive_path_);
    
    manager_.DeleteFile(archive_path_, file2);
    
    std::vector<std::string> files3 = {file3};
    manager_.AppendFile(archive_path_, files3);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 2);
    
    fs::remove(file1);
    fs::remove(file3);
    
    std::vector<std::string> empty;
    manager_.ExtractFile(archive_path_, empty);
    
    auto name1 = fs::path(file1).filename().string();
    auto name3 = fs::path(file3).filename().string();
    extracted_files_.push_back(name1);
    extracted_files_.push_back(name3);
    
    EXPECT_EQ(ReadFile(name1), "Small");
    EXPECT_EQ(ReadFile(name3), "Medium");
}

TEST_F(ArchiveAdvancedTest, ConcatenateTwoArchives) {
    std::string archive1 = test_dir_ + "archive1.haf";
    std::string archive2 = test_dir_ + "archive2.haf";
    std::string merged = test_dir_ + "merged.haf";
    
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string file3 = test_dir_ + "file3.txt";
    std::string file4 = test_dir_ + "file4.txt";
    
    CreateFile(file1, "Content 1");
    CreateFile(file2, "Content 2");
    CreateFile(file3, "Content 3");
    CreateFile(file4, "Content 4");
    
    std::vector<std::string> files1 = {file1, file2};
    std::vector<std::string> files2 = {file3, file4};
    
    manager_.CreateArchive(archive1, files1);
    manager_.CreateArchive(archive2, files2);
    
    manager_.ConcatenateArchives(archive1, archive2, merged);
    
    auto file_list = manager_.GetFilesList(merged);
    EXPECT_EQ(file_list.size(), 4);
}

TEST_F(ArchiveAdvancedTest, ConcatenateSkipDeletedFiles) {
    std::string archive1 = test_dir_ + "archive1.haf";
    std::string archive2 = test_dir_ + "archive2.haf";
    std::string merged = test_dir_ + "merged.haf";
    
    std::string file1 = test_dir_ + "file1.txt";
    std::string file2 = test_dir_ + "file2.txt";
    std::string file3 = test_dir_ + "file3.txt";
    
    CreateFile(file1, "Content 1");
    CreateFile(file2, "Content 2 (will be deleted)");
    CreateFile(file3, "Content 3");
    
    std::vector<std::string> files1 = {file1, file2};
    std::vector<std::string> files2 = {file3};
    
    manager_.CreateArchive(archive1, files1);
    manager_.DeleteFile(archive1, file2);
    
    manager_.CreateArchive(archive2, files2);
    
    manager_.ConcatenateArchives(archive1, archive2, merged);
    
    auto file_list = manager_.GetFilesList(merged);
    EXPECT_EQ(file_list.size(), 2);
    
    for(const auto& f : file_list) {
        EXPECT_NE(f, file2);
    }
}

TEST_F(ArchiveAdvancedTest, ComplexWorkflow) {
    std::vector<std::string> files;
    for(int i = 1; i <= 5; ++i) {
        std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content " + std::to_string(i));
        files.push_back(file);
    }
    
    std::vector<std::string> initial(files.begin(), files.begin() + 3);
    manager_.CreateArchive(archive_path_, initial);
    
    manager_.DeleteFile(archive_path_, files[1]);
    
    std::vector<std::string> to_add = {files[3]};
    manager_.AppendFile(archive_path_, to_add);
    
    manager_.DeleteFile(archive_path_, files[0]);
    
    to_add = {files[4]};
    manager_.AppendFile(archive_path_, to_add);
    
    auto file_list = manager_.GetFilesList(archive_path_);
    EXPECT_EQ(file_list.size(), 3);
    
    for(const auto& f : files) {
        fs::remove(f);
    }
    
    std::vector<std::string> empty;
    manager_.ExtractFile(archive_path_, empty);
    
    auto name3 = fs::path(files[2]).filename().string();
    auto name4 = fs::path(files[3]).filename().string();
    auto name5 = fs::path(files[4]).filename().string();
    extracted_files_.push_back(name3);
    extracted_files_.push_back(name4);
    extracted_files_.push_back(name5);
    
    EXPECT_TRUE(fs::exists(name3));
    EXPECT_TRUE(fs::exists(name4));
    EXPECT_TRUE(fs::exists(name5));
}