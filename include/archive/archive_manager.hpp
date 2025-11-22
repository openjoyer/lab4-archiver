#pragma once
#include "../hamming/hamming.hpp"
#include "../io/file_reader.hpp"
#include "../io/file_writer.hpp"
#include <cstddef>   
#include <cstdint>     
#include <string>
#include <vector>

struct FileHeader {
    uint8_t deleted;
    uint32_t name_size;
    std::string name;
    uint32_t file_size;
};


class ArchiveManager {
public:
    ArchiveManager() = default;
    
    void CreateArchive(std::string& archive_name, std::vector<std::string>& files);
    std::vector<std::string> GetFilesList(std::string& archive_name);
    void ExtractFile(std::string& archive_name, std::vector<std::string> files = {});
    void AppendFile(std::string& archive_name, std::vector<std::string> files = {});
    void DeleteFile(std::string& archive_name, std::string file);
    void ConcatenateArchives(std::string& arch1, std::string& arch2, std::string& dest);
private:
    void RewriteBytes(size_t pos, std::vector<uint8_t>& bytes);
    void WriteHeader(FileHeader& header, bool encode_sizes);
    void WriteFileData(Reader& file_reader);
    void ExtractFileContent(const FileHeader& header);
    void WriteArchive();
    void WriteFile(std::string& file_name);
    void CopyNonDeletedFiles();
    bool ReuseDeletedSpace(std::string& archive_name, std::string& file, size_t new_total_size); 

    HammingManager hamming_manager_;
    Reader reader_;
    Writer writer_;
    static const size_t kHeaderStaticSize = 18;
};