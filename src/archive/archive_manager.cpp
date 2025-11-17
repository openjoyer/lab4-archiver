#include "../../include/archive/archive_manager.hpp"
#include "../../include/io/file_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

struct FileHeader {
    uint32_t name_size;
    std::string name;
    uint32_t file_size;
};

template<typename T>
static bool contains(const std::vector<T>& vec, const T& value) {
    return std::find(vec.begin(), vec.end(), value) != vec.end();
}

static FileHeader CreateHeader(std::string& file_name, Reader& reader) {
    FileHeader header;
    header.name = file_name;
    header.name_size = file_name.size();
    header.file_size = reader.GetFileSize();
    return header;
}
static FileHeader ReadHeader(Reader& reader, HammingManager& hamming_manager) {
    std::vector<uint8_t> encoded_name_size = reader.Read(8);
    uint32_t name_size = hamming_manager.DecodeUint32(encoded_name_size);

    std::vector<uint8_t> encoded_name = reader.Read(name_size);
    std::string name = hamming_manager.DecodeString(encoded_name);

    std::vector<uint8_t> encoded_file_size = reader.Read(8);
    uint32_t file_size = hamming_manager.DecodeUint32(encoded_file_size);
    FileHeader header {name_size, name, file_size};
    return header;
}

void ArchiveManager::CreateArchive(std::string archive_name, std::vector<std::string> files) {
    Writer writer(archive_name, false);
    for(std::string f : files) {
        try {
            reader = Reader(archive_name);
            FileHeader header = CreateHeader(f, reader);

            std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size * 2);
            std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
            std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size * 2);

            writer.Write(encoded_file_name_size);
            writer.Write(encoded_file_name);
            writer.Write(encoded_file_size);
            
            std::vector<uint8_t> buffer;
            while(!reader.IsEof()) {
                buffer = reader.Read();
                if (buffer.empty()) break;
                std::vector<uint8_t> encoded_bytes = hamming_manager.Encode(buffer);
                writer.Write(encoded_bytes);
            }
        } catch (std::invalid_argument exc) {
            throw;
        }
    }
}

std::vector<std::string> ArchiveManager::GetFilesList(std::string archive_name) {
    std::vector<std::string> files;
    try {
        reader = Reader(archive_name);
        
        while(!reader.IsEof()) {
            FileHeader header = ReadHeader(reader, hamming_manager);
            files.push_back(header.name);
            reader.SkipBytes(header.file_size);
        }
    } catch (std::invalid_argument exc) {
        throw;
    }
    return files;
}

void ArchiveManager::ExtractFile(std::string& archive_name, std::vector<std::string> files) {
    reader = Reader(archive_name);
    size_t last_files = files.size();

    while(!reader.IsEof()) {
        FileHeader header = ReadHeader(reader, hamming_manager);

        if(contains(files, header.name) || files.size() == 0) {
            Writer writer(header.name, false);
            size_t remaining = header.file_size;
            while(remaining > 0 && !reader.IsEof()) {
                size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
                std::vector<uint8_t> encoded_chunk = reader.Read(chunk_size);
                if(encoded_chunk.empty()) break;

                std::vector<uint8_t> decoded_chunk = hamming_manager.Decode(encoded_chunk);
                writer.Write(decoded_chunk);
                remaining -= encoded_chunk.size();
                --last_files;
            }
        } else {
            reader.SkipBytes(header.file_size);
        }
    }
    if(last_files > 0 && files.size() > 0) {
        throw std::runtime_error("Provided file is not in archive");
    }
}
void ArchiveManager::AppendFile(std::string& archive_name, std::vector<std::string> files) {
    if(files.size() == 0) return;

    // if(!std::filesystem::exists()) { НЕ ВИДИТ !!!

    // }

    Writer writer(archive_name, true);
    for(std::string file : files) {
        reader = Reader(file);
        FileHeader header = CreateHeader(file, reader);

        std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size * 2);
        std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
        std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size * 2);

        writer.Write(encoded_file_name_size);
        writer.Write(encoded_file_name);
        writer.Write(encoded_file_size);
        
        std::vector<uint8_t> buffer;
        while(!reader.IsEof()) {
            buffer = reader.Read();
            if (buffer.empty()) break;
            std::vector<uint8_t> encoded_bytes = hamming_manager.Encode(buffer);
            writer.Write(encoded_bytes);
        }
    }
}