#pragma once
#include "../hamming/hamming.hpp"
#include "../io/file_reader.hpp"
#include "../io/file_writer.hpp"
#include <memory>
#include <string>
#include <vector>

class Archive {
public:
    Archive(std::string name);
    void AddHeader(std::string file_name);
    size_t GetFilesCount();
private:
    std::string name;
    std::vector<FileHeader> file_headers;
};

class ArchiveManager {
public:
    ArchiveManager() = default;
    
    void CreateArchive(std::string archive_name, std::vector<std::string> files);
    std::vector<std::string> GetFilesList(std::string archive_name);
    void ExtractFile();
    void AppendFile();
    void DeleteFile();
    void ConcatenateArchives();
private:
    HammingManager hamming_manager;
    std::unique_ptr<Reader> reader;
    std::unique_ptr<Writer> writer;
};