#include "../../include/archive/archive_manager.hpp"
#include "../../include/hamming/hamming.hpp"
#include "../../include/io/file_reader.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <filesystem>
#include <utility>

template<typename T>
static bool Contains(const std::vector<T>& vec, const T& value) {
    return std::find(vec.begin(), vec.end(), value) != vec.end();
}

static FileHeader CreateHeader(const std::string& file_name, Reader& reader) {
    return {0, static_cast<uint32_t>(file_name.size()), file_name, 
            static_cast<uint32_t>(reader.GetFileSize())};
}

static FileHeader ReadHeader(Reader& reader, HammingManager& hamming_manager) {
    uint8_t deleted = hamming_manager.Decode(reader.Read(2))[0];
    uint32_t name_size = hamming_manager.DecodeUint32(reader.Read(8));
    std::string name = hamming_manager.DecodeString(reader.Read(name_size));
    uint32_t file_size = hamming_manager.DecodeUint32(reader.Read(8));
    
    return {deleted, name_size, name, file_size};
}

void ArchiveManager::WriteHeader(FileHeader& header, bool encode_sizes) {
    uint32_t name_multiplier = encode_sizes ? 2 : 1;
    uint32_t file_multiplier = encode_sizes ? 2 : 1;
    
    writer_.Write(hamming_manager_.Encode({header.deleted}));
    writer_.Write(hamming_manager_.EncodeUint32(header.name_size * name_multiplier));
    writer_.Write(hamming_manager_.EncodeString(header.name));
    writer_.Write(hamming_manager_.EncodeUint32(header.file_size * file_multiplier));
}

void ArchiveManager::WriteFileData(Reader& file_reader) {
    std::vector<uint8_t> buffer;
    while (!file_reader.IsEof()) {
        buffer = file_reader.Read();
        if (buffer.empty()) break;
        writer_.Write(hamming_manager_.Encode(buffer));
    }
}

void ArchiveManager::WriteFile(std::string& file_name) {
    FileHeader header = CreateHeader(file_name, reader_);
    WriteHeader(header, true);
    WriteFileData(reader_);
}

void ArchiveManager::CreateArchive(std::string& archive_name, std::vector<std::string>& files) {
    writer_.Open(archive_name, false, false);
    
    for (std::string& file : files) {
        reader_.Open(file);
        WriteFile(file);
        reader_.Close();
    }
    
    writer_.Close();
}

std::vector<std::string> ArchiveManager::GetFilesList(std::string& archive_name) {
    reader_.Open(archive_name);
    std::vector<std::string> files;
    
    while (!reader_.IsEof()) {
        FileHeader header = ReadHeader(reader_, hamming_manager_);
        
        if (!header.deleted) {
            files.push_back(header.name);
        }
        
        reader_.SkipBytes(header.file_size);
    }
    
    reader_.Close();
    return files;
}

void ArchiveManager::ExtractFileContent(const FileHeader& header) {
    size_t remaining = header.file_size;
    
    while (remaining > 0 && !reader_.IsEof()) {
        size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
        std::vector<uint8_t> encoded_chunk = reader_.Read(chunk_size);
        
        if (encoded_chunk.empty()) break;
        
        writer_.Write(hamming_manager_.Decode(encoded_chunk));
        remaining -= encoded_chunk.size();
    }
}

void ArchiveManager::ExtractFile(std::string& archive_name, std::vector<std::string> files) {
    reader_.Open(archive_name);
    size_t remaining_files = files.size();

    while (!reader_.IsEof()) {
        FileHeader header = ReadHeader(reader_, hamming_manager_);

        bool should_extract = files.empty() || Contains(files, header.name);
        
        if (should_extract && !header.deleted) {
            std::filesystem::path full_path(header.name);
            std::string filename = full_path.filename().string();
            writer_.Open(filename, false, false);
            
            ExtractFileContent(header);
            writer_.Close();
            
            if (!files.empty()) {
                --remaining_files;
            }
        } else {
            reader_.SkipBytes(header.file_size);
        }
    }
    
    reader_.Close();
    
    if (remaining_files > 0) {
        throw std::runtime_error("Provided file is not in archive");
    }
}

bool ArchiveManager::ReuseDeletedSpace(std::string& archive_name, 
                                          std::string& file,
                                          size_t new_total_size) {
    reader_.Open(archive_name);
    
    while (!reader_.IsEof()) {
        size_t header_start = reader_.GetPos();
        FileHeader header = ReadHeader(reader_, hamming_manager_);
        
        size_t old_header_size = header.name_size + kHeaderStaticSize;
        size_t old_total_size = old_header_size + header.file_size;
        
        if (header.deleted && old_total_size >= new_total_size) {
            reader_.Close();
            reader_.Open(file);
            
            writer_.Open(archive_name, false, true);
            writer_.SetPos(header_start);
            WriteFile(const_cast<std::string&>(file));
            
            size_t remaining = old_total_size - new_total_size;
            if (remaining > kHeaderStaticSize) {
                FileHeader dummy{1, 0, "", static_cast<uint32_t>(remaining - kHeaderStaticSize)};
                WriteHeader(dummy, false);
            }
            
            writer_.Close();
            return true;
        }
        
        reader_.SkipBytes(header.file_size);
    }
    
    reader_.Close();
    return false;
}

void ArchiveManager::AppendFile(std::string& archive_name, std::vector<std::string> files) {
    if (files.empty()) return;

    for (std::string& file : files) {
        Reader file_reader(file);
        
        size_t file_data_size = file_reader.GetFileSize();
        size_t new_header_size = (file.size() * 2) + kHeaderStaticSize;
        size_t new_data_size = file_data_size * 2;
        size_t new_total_size = new_header_size + new_data_size;

        bool reused = ReuseDeletedSpace(archive_name, file, new_total_size);
        
        if (!reused) {
            reader_.Open(file);
            writer_.Open(archive_name, true, false);
            WriteFile(const_cast<std::string&>(file));
            writer_.Close();
        }
        
        reader_.Close();
    }
}

void ArchiveManager::DeleteFile(std::string& archive_name, std::string file) {
    reader_.Open(archive_name);
    
    size_t delete_pos = 0;
    bool found = false;
    
    while (!reader_.IsEof()) {
        size_t curr_pos = reader_.GetPos();
        FileHeader header = ReadHeader(reader_, hamming_manager_);

        if (header.name == file) {
            delete_pos = curr_pos;
            found = true;
            break;
        }
        
        reader_.SkipBytes(header.file_size);
    }
    
    reader_.Close();
    
    if (!found) {
        throw std::runtime_error("File not found in archive: " + file);
    }

    writer_.Open(archive_name, false, true);
    writer_.SetPos(delete_pos);
    writer_.Write(hamming_manager_.Encode({1}));
    writer_.Close();
}

void ArchiveManager::CopyNonDeletedFiles() {
    while (!reader_.IsEof()) {
        FileHeader header = ReadHeader(reader_, hamming_manager_);
        
        if (header.deleted) {
            reader_.SkipBytes(header.file_size);
            continue;
        }
        
        WriteHeader(header, false);
        
        size_t remaining = header.file_size;
        while (remaining > 0 && !reader_.IsEof()) {
            size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
            std::vector<uint8_t> chunk = reader_.Read(chunk_size);
            
            if (chunk.empty()) break;
            
            writer_.Write(chunk);
            remaining -= chunk.size();
        }
    }
}

void ArchiveManager::ConcatenateArchives(std::string& arch1, std::string& arch2, 
                                         std::string& dest) {
    writer_.Open(dest, false, false);

    reader_.Open(arch1);
    CopyNonDeletedFiles();
    reader_.Close();

    reader_.Open(arch2);
    CopyNonDeletedFiles();
    reader_.Close();
    
    writer_.Close();
}