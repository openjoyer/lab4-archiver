#pragma once
#include "../hamming/hamming.hpp"
#include "../io/file_reader.hpp"
#include "../io/file_writer.hpp"
#include <cstddef>   
#include <cstdint>     
#include <string>
#include <vector>

class ArchiveManager {
public:
    ArchiveManager() = default;
    
    void CreateArchive(std::string& archive_name, std::vector<std::string>& files);
    std::vector<std::string> GetFilesList(std::string& archive_name);
    void ExtractFile(std::string& archive_name, std::vector<std::string> files = {});
    void AppendFile(std::string& archive_name, std::vector<std::string> files = {});
    void DeleteFile(std::string& archive_name, std::string file);
    void ConcatenateArchives(std::string& arch1, std::string& arch2);
private:
    void RewriteBytes(size_t pos, std::vector<uint8_t>& bytes);
    void WriteFile(std::string& file_name);
    HammingManager hamming_manager;
    Reader reader;
    Writer writer;
};