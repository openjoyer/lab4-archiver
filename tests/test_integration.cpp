#include "../include/archive/archive_manager.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <chrono>
#include <ios>
#include <cstddef> 
#include <cstdint> 
#include <algorithm>
#include <iterator>
#include <vector>


namespace fs = std::filesystem;

class IntegrationTest : public ::testing::Test {
protected:
    ArchiveManager manager_;
    std::string test_dir_;
    std::mt19937 rng_{42};
    
    void SetUp() override {
        auto temp = fs::temp_directory_path();
        auto unique_name = "test_integration_" + 
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        test_dir_ = (temp / unique_name).string() + "/";
        fs::create_directories(test_dir_);
    }
    
    void TearDown() override {
        fs::remove_all(test_dir_);
    }
    
    void CreateFile(const std::string& path, const std::string& content) {
        std::ofstream file(path, std::ios::binary);
        file.write(content.c_str(), content.size());
        file.close();
    }
    
    void CreateRandomBinaryFile(const std::string& path, size_t size) {
        std::ofstream file(path, std::ios::binary);
        std::uniform_int_distribution<int> dist(0, 255);
        
        for(size_t i = 0; i < size; ++i) {
            uint8_t byte = static_cast<uint8_t>(dist(rng_));
            file.write(reinterpret_cast<const char*>(&byte), 1);
        }
        file.close();
    }
    
    bool FilesEqual(const std::string& path1, const std::string& path2) {
        std::ifstream f1(path1, std::ios::binary);
        std::ifstream f2(path2, std::ios::binary);
        
        return std::equal(
            std::istreambuf_iterator<char>(f1),
            std::istreambuf_iterator<char>(),
            std::istreambuf_iterator<char>(f2)
        );
    }
    
    void CorruptArchive(const std::string& archive, size_t num_errors) {
        std::fstream file(archive, std::ios::in | std::ios::out | std::ios::binary);
        size_t file_size = fs::file_size(archive);
        
        std::uniform_int_distribution<size_t> pos_dist(0, file_size - 1);
        std::uniform_int_distribution<int> bit_dist(0, 7);
        
        for(size_t i = 0; i < num_errors; ++i) {
            size_t pos = pos_dist(rng_);
            int bit = bit_dist(rng_);
            
            file.seekg(pos);
            char byte;
            file.read(&byte, 1);
            
            byte ^= (1 << bit);
            
            file.seekp(pos);
            file.write(&byte, 1);
        }
        
        file.close();
    }
};


TEST_F(IntegrationTest, ErrorCorrectionSingleBitErrors) {
    std::string file1 = test_dir_ + "test.txt";
    std::string content = "This is a test file for error correction with Hamming codes!";
    CreateFile(file1, content);
    
    std::vector<std::string> files = {file1};
    std::string archive = test_dir_ + "archive.haf";
    
    manager_.CreateArchive(archive, files);
    
    CorruptArchive(archive, 10);
    
    fs::remove(file1);
    manager_.ExtractFile(archive, files);
    
    auto extracted = fs::path(file1).filename().string();
    EXPECT_TRUE(fs::exists(extracted));
    
    std::ifstream result(extracted);
    std::string extracted_content(
        (std::istreambuf_iterator<char>(result)),
        std::istreambuf_iterator<char>()
    );
    
    EXPECT_EQ(extracted_content, content);
}

TEST_F(IntegrationTest, ErrorCorrectionBinaryFile) {
    std::string file1 = test_dir_ + "binary.bin";
    CreateRandomBinaryFile(file1, 50000);
    
    std::vector<std::string> files = {file1};
    std::string archive = test_dir_ + "archive.haf";
    
    manager_.CreateArchive(archive, files);
    
    std::string backup = test_dir_ + "backup.bin";
    fs::copy_file(file1, backup);
    
    CorruptArchive(archive, 50);
    
    fs::remove(file1);
    manager_.ExtractFile(archive, files);
    
    auto extracted = fs::path(file1).filename().string();
    EXPECT_TRUE(FilesEqual(extracted, backup));
}


TEST_F(IntegrationTest, LargeScaleManyFiles) {
    std::string archive = test_dir_ + "large.haf";
    std::vector<std::string> files;
    
    for(int i = 0; i < 100; ++i) {
        std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
        CreateFile(file, "Content of file " + std::to_string(i));
        files.push_back(file);
    }
    
    manager_.CreateArchive(archive, files);
    
    auto file_list = manager_.GetFilesList(archive);
    EXPECT_EQ(file_list.size(), 100);
    
    for(size_t i = 0; i < files.size(); i += 2) {
        manager_.DeleteFile(archive, files[i]);
    }
    
    file_list = manager_.GetFilesList(archive);
    EXPECT_EQ(file_list.size(), 50);
}

TEST_F(IntegrationTest, LargeScaleLargeFiles) {
    std::string file1 = test_dir_ + "large1.bin";
    std::string file2 = test_dir_ + "large2.bin";
    
    CreateRandomBinaryFile(file1, 5 * 1024 * 1024); 
    CreateRandomBinaryFile(file2, 5 * 1024 * 1024);
    
    std::vector<std::string> files = {file1, file2};
    std::string archive = test_dir_ + "archive.haf";
    
    manager_.CreateArchive(archive, files);
    
    std::string backup1 = test_dir_ + "backup1.bin";
    std::string backup2 = test_dir_ + "backup2.bin";
    fs::copy_file(file1, backup1);
    fs::copy_file(file2, backup2);
    
    fs::remove(file1);
    fs::remove(file2);
    
    std::vector<std::string> empty;
    manager_.ExtractFile(archive, empty);
    
    auto extracted1 = fs::path(file1).filename().string();
    auto extracted2 = fs::path(file2).filename().string();
    
    EXPECT_TRUE(FilesEqual(extracted1, backup1));
    EXPECT_TRUE(FilesEqual(extracted2, backup2));
}


// TEST_F(IntegrationTest, StressTest_RandomOperations) {
//     std::string archive = test_dir_ + "stress.haf";
//     std::vector<std::string> active_files;
//     std::vector<std::string> all_files;
    
//     for(int i = 0; i < 20; ++i) {
//         std::string file = test_dir_ + "file" + std::to_string(i) + ".txt";
//         CreateFile(file, "Initial content " + std::to_string(i));
//         all_files.push_back(file);
//         active_files.push_back(file);
//     }
    
//     manager_.CreateArchive(archive, active_files);
    
//     std::uniform_int_distribution<int> op_dist(0, 2);
    
//     for(int op = 0; op < 50; ++op) {
//         int operation = op_dist(rng_);
        
//         if(operation == 0 && !active_files.empty()) {
//             std::uniform_int_distribution<size_t> file_dist(0, active_files.size() - 1);
//             size_t idx = file_dist(rng_);
            
//             manager_.DeleteFile(archive, active_files[idx]);
//             active_files.erase(active_files.begin() + idx);
//         }
//         else if(operation == 1) {
//             std::string new_file = test_dir_ + "new_file" + std::to_string(op) + ".txt";
//             CreateFile(new_file, "New content " + std::to_string(op));
            
//             std::vector<std::string> to_add = {new_file};
//             manager_.AppendFile(archive, to_add);
//             active_files.push_back(new_file);
//             all_files.push_back(new_file);
//         }
//         else if(operation == 2) {
//             auto file_list = manager_.GetFilesList(archive);
//             EXPECT_EQ(file_list.size(), active_files.size());
//         }
//     }
    
//     auto final_list = manager_.GetFilesList(archive);
//     EXPECT_EQ(final_list.size(), active_files.size());
// }


TEST_F(IntegrationTest, PhotoBackup) {
    std::string archive = test_dir_ + "photos.haf";
    std::vector<std::string> photos;
    
    for(int i = 1; i <= 10; ++i) {
        std::string photo = test_dir_ + "photo" + std::to_string(i) + ".jpg";
        size_t size = 100000 + (i * 50000);
        CreateRandomBinaryFile(photo, size);
        photos.push_back(photo);
    }
    
    manager_.CreateArchive(archive, photos);
    
    CorruptArchive(archive, 20);
    
    std::vector<std::string> backups;
    for(const auto& photo : photos) {
        std::string backup = photo + ".bak";
        fs::copy_file(photo, backup);
        backups.push_back(backup);
        fs::remove(photo);
    }
    
    std::vector<std::string> empty;
    manager_.ExtractFile(archive, empty);
    
    for(size_t i = 0; i < photos.size(); ++i) {
        auto extracted = fs::path(photos[i]).filename().string();
        EXPECT_TRUE(FilesEqual(extracted, backups[i])) 
            << "Photo " << i << " corrupted";
    }
}