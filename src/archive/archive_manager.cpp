#include "../../include/archive/archive_manager.hpp"
#include "../../include/io/file_reader.hpp"
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

static FileHeader CreateHeader(std::string& file_name, Reader& reader) {
    FileHeader header;
    header.name = file_name;
    header.name_size = file_name.size();
    header.file_size = reader.GetFileSize();
    return header;
}
Archive::Archive(std::string name) {
    this->name = name;
}
void Archive::AddHeader(std::string file_name) {
    size_t name_size = file_name.size();
}
size_t Archive::GetFilesCount() {
    return file_headers.size();
}
void ArchiveManager::CreateArchive(std::string archive_name, std::vector<std::string> files) {
    writer = WriterFactory<ArchiveWriter>::Create(archive_name);
    for(std::string f : files) {
        try {
            reader = ReaderFactory<FileReader>::Create(f);
            FileHeader header = CreateHeader(f, *reader);

            std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size * 2);
            std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
            std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size * 2);

            writer->Write(encoded_file_name_size);
            writer->Write(encoded_file_name);
            writer->Write(encoded_file_size);
            
            std::vector<uint8_t> buffer;
            while(!reader->IsEof()) {
                buffer = reader->Read();
                if (buffer.empty()) break;
                std::vector<uint8_t> encoded_bytes = hamming_manager.Encode(buffer);
                writer->Write(encoded_bytes);
            }
        } catch (std::invalid_argument exc) {
            throw;
        }
    }
}

std::vector<std::string> ArchiveManager::GetFilesList(std::string archive_name) {
    std::vector<std::string> files;
    try {
        reader = ReaderFactory<ArchiveReader>::Create(archive_name);
        
        while(!reader->IsEof()) {
            std::vector<uint8_t> encoded_name_size = reader->Read(8);
            uint32_t name_size = hamming_manager.DecodeUint32(encoded_name_size);
            // std::cout << name_size << std::endl;

            std::vector<uint8_t> encoded_name = reader->Read(name_size);
            std::string name = hamming_manager.DecodeString(encoded_name);
            // std::cout << name << std::endl;

            std::vector<uint8_t> encoded_file_size = reader->Read(8);
            uint32_t file_size = hamming_manager.DecodeUint32(encoded_file_size);
            // std::cout << file_size << std::endl;

            files.push_back(name);

            reader->SkipBytes(file_size);
        }
    } catch (std::invalid_argument exc) {
        // ...
        return {};
    }
    return files;
}