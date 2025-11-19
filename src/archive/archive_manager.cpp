#include "../../include/archive/archive_manager.hpp"
#include "../../include/io/file_reader.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <filesystem>

template<typename T>
static bool contains(const std::vector<T>& vec, const T& value) {
    return std::find(vec.begin(), vec.end(), value) != vec.end();
}

static FileHeader CreateHeader(std::string& file_name, Reader& reader) {
    FileHeader header;
    header.deleted = 0;
    std::filesystem::path full_path(file_name);
    std::string extracted_name = full_path.filename().string();
    header.name = extracted_name;
    header.name_size = extracted_name.size();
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

void ArchiveManager::WriteHeader(FileHeader& header) {
    std::vector<uint8_t> encoded_bool = hamming_manager.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size * 2);
    std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size);
    writer.Write(encoded_bool);
    writer.Write(encoded_file_name_size);
    writer.Write(encoded_file_name);
    writer.Write(encoded_file_size);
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

void ArchiveManager::CreateArchive(std::string& archive_name, std::vector<std::string>& files) {
    writer = Writer(archive_name, false, false);
    for(std::string f : files) {
        try {
            reader = Reader(f);
            WriteFile(f);
            reader.Close();
        } catch (std::invalid_argument exc) {
            throw;
        }
    }
    writer.Close();
}

std::vector<std::string> ArchiveManager::GetFilesList(std::string& archive_name) {
    try {
        reader = Reader(archive_name);
        std::vector<std::string> files;
        
        while(!reader.IsEof()) {
            FileHeader header = ReadHeader(reader, hamming_manager);
            if(header.deleted > 0) {
                reader.SkipBytes(header.file_size);
                continue;
            }
            files.push_back(header.name);
            reader.SkipBytes(header.file_size);
        }
        reader.Close();
        return files;
    } catch (std::invalid_argument exc) {
        throw;
    }
}

void ArchiveManager::ExtractFile(std::string& archive_name, std::vector<std::string> files) {
    reader = Reader(archive_name);
    size_t last_files = files.size();

    while(!reader.IsEof()) {
        FileHeader header = ReadHeader(reader, hamming_manager);

        if(contains(files, header.name) || files.size() == 0) {
            if(header.deleted) {
                reader.SkipBytes(header.file_size);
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
            }
            --last_files;
            writer.Close();
        } else {
            reader.SkipBytes(header.file_size);
        }
    }
    reader.Close();
    
    if(last_files > 0 && files.size() > 0) {
        throw std::runtime_error("Provided file is not in archive");
    }
}
void ArchiveManager::AppendFile(std::string& archive_name, std::vector<std::string> files) {
    if(files.size() == 0) return;

    for(std::string file : files) {
        Reader file_reader(file);
        size_t file_data_size = file_reader.GetFileSize();
        
        size_t new_header_size = 2 + 8 + (file.size() * 2) + 8;
        size_t new_data_size = file_data_size * 2;
        size_t new_total_size = new_header_size + new_data_size;

        reader = Reader(archive_name);
        bool is_written = false;
        
        while(!reader.IsEof()) {
            size_t header_start_pos = reader.GetPos();
            FileHeader header = ReadHeader(reader, hamming_manager);
            
            size_t old_header_size = header.name_size + kHeaderStaticSize;
            size_t old_total_size = old_header_size + header.file_size;
            
            if(header.deleted && old_total_size >= new_total_size) {
                reader.Close();
                reader = std::move(file_reader);
                
                writer = Writer(archive_name, false, true);
                writer.SetPos(header_start_pos);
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
                
                writer.Close();
                is_written = true;
                break;
            }
            reader.SkipBytes(header.file_size);
        }
        
        if(!is_written) {
            reader.Close();
            reader = std::move(file_reader);
            writer = Writer(archive_name, true, false);
            WriteFile(file);
            writer.Close();
        }
        reader.Close();
    }
}

void ArchiveManager::RewriteBytes(size_t pos, std::vector<uint8_t>& bytes) {
    writer.SetPos(pos);
    writer.Write(bytes);
}

void ArchiveManager::DeleteFile(std::string& archive_name, std::string file) {
    reader = Reader(archive_name);
    
    size_t delete_pos = 0;
    bool found = false;
    
    while(!reader.IsEof()) {
        size_t curr_chunk_pos = reader.GetPos();
        FileHeader header = ReadHeader(reader, hamming_manager);

        if(header.name == file) {
            delete_pos = curr_chunk_pos;
            found = true;
            break;
        }
        reader.SkipBytes(header.file_size);
    }
    reader.Close();
    
    if(!found) {
        throw std::runtime_error("File not found in archive: " + file);
    }
    

    writer = Writer(archive_name, false, true);
    std::vector<uint8_t> encoded_bool = hamming_manager.Encode({1});
    writer.SetPos(delete_pos);
    writer.Write(encoded_bool);
    writer.Close();
}

void ArchiveManager::WriteHeaderEncoded(FileHeader& header) {
    std::vector<uint8_t> encoded_bool = hamming_manager.Encode({header.deleted});
    std::vector<uint8_t> encoded_file_name_size = hamming_manager.EncodeUint32(header.name_size);
    std::vector<uint8_t> encoded_file_name = hamming_manager.EncodeString(header.name);
    std::vector<uint8_t> encoded_file_size = hamming_manager.EncodeUint32(header.file_size);
    
    writer.Write(encoded_bool);
    writer.Write(encoded_file_name_size);
    writer.Write(encoded_file_name);
    writer.Write(encoded_file_size);
}

void ArchiveManager::WriteArchive() {
    while(!reader.IsEof()) {
        FileHeader header = ReadHeader(reader, hamming_manager);
        
        if(header.deleted) {
            reader.SkipBytes(header.file_size);
            continue;
        }
        
        WriteHeaderEncoded(header);
        
        size_t remaining = header.file_size;
        while(remaining > 0 && !reader.IsEof()) {
            size_t chunk_size = std::min(remaining, static_cast<size_t>(4096));
            std::vector<uint8_t> chunk = reader.Read(chunk_size);
            if(chunk.empty()) break;
            
            writer.Write(chunk);
            remaining -= chunk.size();
        }
    }
}

void ArchiveManager::ConcatenateArchives(std::string& arch1, std::string& arch2, std::string& dest) {
    writer = Writer(dest, false, false);

    reader = Reader(arch1);
    WriteArchive();
    reader.Close();

    reader = Reader(arch2);
    WriteArchive();
    reader.Close();
    
    writer.Close();
}