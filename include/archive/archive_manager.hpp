#pragma once
#include "../hamming/hamming.hpp"
#include "../io/file_reader.hpp"
#include "../io/file_writer.hpp"
#include <string>
#include <vector>

class ArchiveManager {
public:
    ArchiveManager() = default;
    
    void CreateArchive(std::string archive_name, std::vector<std::string> files);
    std::vector<std::string> GetFilesList(std::string archive_name);
    void ExtractFile(std::string& archive_name, std::vector<std::string> files = {});
    void AppendFile(std::string& archive_name, std::vector<std::string> files = {});
    void DeleteFile();
    void ConcatenateArchives();
private:
    HammingManager hamming_manager;
    Reader reader;
    Writer writer;
};