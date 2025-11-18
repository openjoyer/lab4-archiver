#include "../../include/archive/archive_manager.hpp"
#include "../../include/io/file_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static const size_t kHeaderStaticSize = 18;

struct FileHeader {
    uint8_t deleted;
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
    header.deleted = 0;
    header.name_size = file_name.size();
    header.name = file_name;
    header.file_size = reader.GetFileSize();
    return header;
}
static FileHeader ReadHeader(Reader& reader, HammingManager& hamming_manager) {
    std::vector<uint8_t> encoded_bool = reader.Read(2);
    uint8_t deleted = hamming_manager.Decode(encoded_bool)[0];

    std::vector<uint8_t> encoded_name_size = reader.Read(8);
    uint32_t name_size = hamming_manager.DecodeUint32(encoded_name_size);

    std::vector<uint8_t> encoded_name = reader.Read(name_size);
    std::string name = hamming_manager.DecodeString(encoded_name);

    std::vector<uint8_t> encoded_file_size = reader.Read(8);
    uint32_t file_size = hamming_manager.DecodeUint32(encoded_file_size);
    FileHeader header {deleted, name_size, name, file_size};
    return header;
}

void ArchiveManager::WriteFile(std::string& file_name) {
    FileHeader header = CreateHeader(file_name, reader);

    std::vector<uint8_t> encoded_bool = hamming_manager.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size * 2);
    std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size * 2);

    writer.Write(encoded_bool);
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

// ====== API ======

void ArchiveManager::CreateArchive(std::string archive_name, std::vector<std::string> files) {
    writer = Writer(archive_name, false, false);
    for(std::string f : files) {
        try {
            reader = Reader(f);
            WriteFile(f);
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
            if(header.deleted > 0) {
                continue;
            }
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
            if(header.deleted) {
                continue;
            }
            Writer writer(header.name, false, false);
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
            // SkipFileData(reader, header);
        }
    }
    if(last_files > 0 && files.size() > 0) {
        throw std::runtime_error("Provided file is not in archive");
    }
}
void ArchiveManager::AppendFile(std::string& archive_name, std::vector<std::string> files) {
    if(files.size() == 0) return;

    for(std::string file : files) {
        reader = Reader(file);
        size_t file_size = reader.GetFileSize();

        reader = Reader(archive_name);
        bool is_written = false;
        while(!reader.IsEof()) {
            FileHeader header = ReadHeader(reader, hamming_manager);
            if(header.deleted && header.file_size >= file_size) {
                writer = Writer(archive_name, false, false);

                size_t writer_pos = reader.GetPos() - (header.name_size + kHeaderStaticSize);
                writer.SetPos(writer_pos);

                WriteFile(file);
                is_written = true;
                break;
            }
            reader.SkipBytes(header.file_size);
            // SkipFileData(reader, header);
        }
        if(!is_written) {
            writer = Writer(archive_name, true, false);
            WriteFile(file);
        }
    }
}

void ArchiveManager::RewriteBytes(size_t pos, std::vector<uint8_t>& bytes) {
    writer.SetPos(pos);
    writer.Write(bytes);
}

void ArchiveManager::DeleteFile(std::string& archive_name, std::string file) {
    reader = Reader(archive_name);
    writer = Writer(archive_name, false, true);

    bool file_found = false;

    while(!reader.IsEof()) {
        size_t curr_chuck_pos = reader.GetPos();
        std::cout << "=== Position : " << curr_chuck_pos << " ===" << std::endl; 
        FileHeader header = ReadHeader(reader, hamming_manager);
        std::cout << header.deleted << "|" << header.name_size << "|" << header.name + "|" << header.file_size << std::endl;

        if(header.name == file && header.deleted == 0) {
            std::vector<uint8_t> encoded_bool = hamming_manager.Encode({1});
            RewriteBytes(curr_chuck_pos, encoded_bool);
            header.deleted = 1;
            file_found = true;
        }
        reader.SkipBytes(header.file_size);
    }
    if(!file_found) {
        throw std::runtime_error("File not found in archive: " + file);
    }
    std::cout << "File deleted successfully!" << std::endl;
}
void ArchiveManager::ConcatenateArchives(std::string& arch1, std::string& arch2) {

}