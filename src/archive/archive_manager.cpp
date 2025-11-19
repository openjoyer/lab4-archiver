#include "../../include/archive/archive_manager.hpp"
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

static FileHeader CreateHeader(std::string& file_name, Reader& reader) {
    FileHeader header;
    header.deleted = 0;
    header.name = file_name;
    header.name_size = file_name.size();
    header.file_size = reader.GetFileSize();
    return header;
}
static FileHeader ReadHeader(Reader& reader_, HammingManager& hamming_manager) {
    std::vector<uint8_t> encoded_bool = reader_.Read(2);
    uint8_t deleted = hamming_manager.Decode(encoded_bool)[0];

    std::vector<uint8_t> encoded_name_size = reader_.Read(8);
    uint32_t name_size = hamming_manager.DecodeUint32(encoded_name_size);

    std::vector<uint8_t> encoded_name = reader_.Read(name_size);
    std::string name = hamming_manager.DecodeString(encoded_name);

    std::vector<uint8_t> encoded_file_size = reader_.Read(8);
    uint32_t file_size = hamming_manager.DecodeUint32(encoded_file_size);
    FileHeader header {deleted, name_size, name, file_size};
    return header;
}

void ArchiveManager::WriteHeader(FileHeader& header) {
    std::vector<uint8_t> encoded_bool = hamming_manager_.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager_.EncodeUint32(header.name_size * 2);
    std::vector<uint8_t> encoded_file_name = hamming_manager_.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager_.EncodeUint32(header.file_size);
    writer_.Write(encoded_bool);
    writer_.Write(encoded_file_name_size);
    writer_.Write(encoded_file_name);
    writer_.Write(encoded_file_size);
}

void ArchiveManager::WriteFile(std::string& file_name) {
    FileHeader header = CreateHeader(file_name, reader_);

    std::vector<uint8_t> encoded_bool = hamming_manager_.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager_.EncodeUint32(header.name_size * 2);
    std::vector<uint8_t> encoded_file_name = hamming_manager_.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager_.EncodeUint32(header.file_size * 2);

    writer_.Write(encoded_bool);
    writer_.Write(encoded_file_name_size);
    writer_.Write(encoded_file_name);
    writer_.Write(encoded_file_size);
    
    std::vector<uint8_t> buffer;
    while(!reader_.IsEof()) {
        buffer = reader_.Read();
        if (buffer.empty()) break;
        std::vector<uint8_t> encoded_bytes = hamming_manager_.Encode(buffer);
        writer_.Write(encoded_bytes);
    }
}

void ArchiveManager::CreateArchive(std::string& archive_name, std::vector<std::string>& files) {
    writer_ = Writer(archive_name, false, false);
    for(std::string f : files) {
        try {
            reader_ = Reader(f);
            WriteFile(f);
            reader_.Close();
        } catch (std::invalid_argument exc) {
            throw;
        }
    }
    writer_.Close();
}

std::vector<std::string> ArchiveManager::GetFilesList(std::string& archive_name) {
    try {
        reader_ = Reader(archive_name);
        std::vector<std::string> files;
        
        while(!reader_.IsEof()) {
            FileHeader header = ReadHeader(reader_, hamming_manager_);
            if(header.deleted > 0) {
                reader_.SkipBytes(header.file_size);
                continue;
            }
            files.push_back(header.name);
            reader_.SkipBytes(header.file_size);
        }
        reader_.Close();
        return files;
    } catch (std::invalid_argument exc) {
        throw;
    }
}

void ArchiveManager::ExtractFile(std::string& archive_name, std::vector<std::string> files) {
    reader_ = Reader(archive_name);
    size_t last_files = files.size();

    while(!reader_.IsEof()) {
        FileHeader header = ReadHeader(reader_, hamming_manager_);

        if(Contains(files, header.name) || files.empty()) {
            if(header.deleted > 0) {
                reader_.SkipBytes(header.file_size);
                continue;
            }
            
            std::filesystem::path full_path(header.name);
            std::string filename = full_path.filename().string();
            Writer writer(filename, false, false);

            size_t remaining = header.file_size;
            while(remaining > 0 && !reader_.IsEof()) {
                size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
                std::vector<uint8_t> encoded_chunk = reader_.Read(chunk_size);
                if(encoded_chunk.empty()) break;

                std::vector<uint8_t> decoded_chunk = hamming_manager_.Decode(encoded_chunk);
                writer.Write(decoded_chunk);
                remaining -= encoded_chunk.size();
            }
            --last_files;
            writer.Close();
        } else {
            reader_.SkipBytes(header.file_size);
        }
    }
    reader_.Close();
    
    if(last_files > 0 && files.size() > 0) {
        throw std::runtime_error("Provided file is not in archive");
    }
}
void ArchiveManager::AppendFile(std::string& archive_name, std::vector<std::string> files) {
    if(files.size() == 0) return;

    for(std::string file : files) {
        Reader file_reader(file);
        size_t file_data_size = file_reader.GetFileSize();
        
        size_t new_header_size = (file.size() * 2) + kHeaderStaticSize;
        size_t new_data_size = file_data_size * 2;
        size_t new_total_size = new_header_size + new_data_size;

        reader_ = Reader(archive_name);
        bool is_written = false;
        
        while(!reader_.IsEof()) {
            size_t header_start_pos = reader_.GetPos();
            FileHeader header = ReadHeader(reader_, hamming_manager_);
            
            size_t old_header_size = header.name_size + kHeaderStaticSize;
            size_t old_total_size = old_header_size + header.file_size;
            
            if(header.deleted && old_total_size >= new_total_size) {
                reader_.Close();
                reader_ = std::move(file_reader);
                
                writer_ = Writer(archive_name, false, true);
                writer_.SetPos(header_start_pos);
                WriteFile(file);
                
                size_t remaining = old_total_size - new_total_size;
                if(remaining > kHeaderStaticSize) {
                    FileHeader dummy;
                    dummy.deleted = 1;
                    dummy.name_size = 0;
                    dummy.name = "";
                    dummy.file_size = remaining - kHeaderStaticSize;
                    WriteHeader(dummy);
                }
                
                writer_.Close();
                is_written = true;
                break;
            }
            reader_.SkipBytes(header.file_size);
        }
        
        if(!is_written) {
            reader_.Close();
            reader_ = std::move(file_reader);
            writer_ = Writer(archive_name, true, false);
            WriteFile(file);
            writer_.Close();
        }
        reader_.Close();
    }
}

void ArchiveManager::RewriteBytes(size_t pos, std::vector<uint8_t>& bytes) {
    writer_.SetPos(pos);
    writer_.Write(bytes);
}

void ArchiveManager::DeleteFile(std::string& archive_name, std::string file) {
    reader_ = Reader(archive_name);
    
    size_t delete_pos = 0;
    bool found = false;
    
    while(!reader_.IsEof()) {
        size_t curr_chunk_pos = reader_.GetPos();
        FileHeader header = ReadHeader(reader_, hamming_manager_);

        if(header.name == file) {
            delete_pos = curr_chunk_pos;
            found = true;
            break;
        }
        reader_.SkipBytes(header.file_size);
    }
    reader_.Close();
    
    if(!found) {
        throw std::runtime_error("File not found in archive: " + file);
    }
    

    writer_ = Writer(archive_name, false, true);
    std::vector<uint8_t> encoded_bool = hamming_manager_.Encode({1});
    writer_.SetPos(delete_pos);
    writer_.Write(encoded_bool);
    writer_.Close();
}

void ArchiveManager::WriteHeaderEncoded(FileHeader& header) {
    std::vector<uint8_t> encoded_bool = hamming_manager_.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager_.EncodeUint32(header.name_size);
    std::vector<uint8_t> encoded_file_name = hamming_manager_.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager_.EncodeUint32(header.file_size);
    
    writer_.Write(encoded_bool);
    writer_.Write(encoded_file_name_size);
    writer_.Write(encoded_file_name);
    writer_.Write(encoded_file_size);
}

void ArchiveManager::WriteArchive() {
    while(!reader_.IsEof()) {
        FileHeader header = ReadHeader(reader_, hamming_manager_);
        
        if(header.deleted) {
            reader_.SkipBytes(header.file_size);
            continue;
        }
        
        WriteHeaderEncoded(header);
        
        size_t remaining = header.file_size;
        while(remaining > 0 && !reader_.IsEof()) {
            size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
            std::vector<uint8_t> chunk = reader_.Read(chunk_size);
            if(chunk.empty()) break;
            
            writer_.Write(chunk);
            remaining -= chunk.size();
        }
    }
}

void ArchiveManager::ConcatenateArchives(std::string& arch1, std::string& arch2, std::string& dest) {
    writer_ = Writer(dest, false, false);

    reader_ = Reader(arch1);
    WriteArchive();
    reader_.Close();

    reader_ = Reader(arch2);
    WriteArchive();
    reader_.Close();
    
    writer_.Close();
}