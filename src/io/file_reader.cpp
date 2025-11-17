#include "../../include/io/file_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <vector>

FileReader::FileReader(const std::string& path) {
    in = std::ifstream(path, std::ios::binary);
    if(!in.is_open()) {
        throw std::invalid_argument("file not open");
    }
    file_size = GetFileSize();
    is_eof = false;
}

ArchiveReader::ArchiveReader(const std::string& path) {
    in = std::ifstream(path, std::ios::binary);
    if(!in.is_open()) {
        throw std::invalid_argument("file not open");
    }
    file_size = GetFileSize();
    is_eof = false;
}

std::vector<uint8_t> FileReader::Read() {
    std::vector<uint8_t> buffer(kBufferSize);
    in.read(reinterpret_cast<char*>(buffer.data()), kBufferSize);
    std::streamsize bytes_read = in.gcount();
    
    if (bytes_read == 0) {
        is_eof = true;
        return {};
    }
    if (bytes_read < kBufferSize) {
        buffer.resize(bytes_read);
        is_eof = true;
    }
    if (in.eof()) {
        is_eof = true;
    }
    return buffer;
}
std::vector<uint8_t> ArchiveReader::Read() {
    std::vector<uint8_t> buffer(kBufferSize);
    in.read(reinterpret_cast<char*>(buffer.data()), kBufferSize);
    std::streamsize bytes_read = in.gcount();
    
    if (bytes_read == 0) {
        is_eof = true;
        return {};
    }
    if (bytes_read < kBufferSize) {
        buffer.resize(bytes_read);
        is_eof = true;
    }
    if (in.eof()) {
        is_eof = true;
    }
    return buffer;
}

std::vector<uint8_t> FileReader::Read(size_t size) {
    std::vector<uint8_t> buff(size);
    in.read(reinterpret_cast<char*>(buff.data()), size);

    std::streamsize bytes_read = in.gcount();
    if (bytes_read != static_cast<std::streamsize>(size)) {
        buff.resize(bytes_read);
    }
    if (in.eof()) {
        is_eof = true;
    }
    
    return buff;
}
std::vector<uint8_t> ArchiveReader::Read(size_t size) {
    std::vector<uint8_t> buff(size);
    in.read(reinterpret_cast<char*>(buff.data()), size);
    
    std::streamsize bytes_read = in.gcount();
    if (bytes_read != static_cast<std::streamsize>(size)) {
        buff.resize(bytes_read);
    }
    if (in.eof()) {
        is_eof = true;
    }
    
    return buff;
}

size_t FileReader::GetPos() {
    std::streamsize pos = in.tellg();
    return static_cast<size_t>(pos);
}
size_t ArchiveReader::GetPos() {
    std::streamsize pos = in.tellg();
    return static_cast<size_t>(pos);
}


void FileReader::SkipBytes(size_t count) {
    if (count == 0) {
        return;
    }
    if (IsEof()) {
        throw std::runtime_error("Cannot skip " + std::to_string(count) + " bytes: already at EOF");
    }
    in.seekg(count, std::ios::cur);
    if (in.fail()) {
        throw std::runtime_error("Failed to skip " + std::to_string(count) + " bytes");
    }
}
void ArchiveReader::SkipBytes(size_t count) {
    if (count == 0) {
        return;
    }
    if (IsEof()) {
        throw std::runtime_error("Cannot skip " + std::to_string(count) + " bytes: already at EOF");
    }
    in.seekg(count, std::ios::cur);
    if (in.fail()) {
        throw std::runtime_error("Failed to skip " + std::to_string(count) + " bytes");
    }
}


bool FileReader::IsEof() {
    if(is_eof) {
        return true;
    }
    auto current_pos = in.tellg();
    if (static_cast<size_t>(current_pos) >= file_size) {
        is_eof = true;
        return true;
    }

    return false;
}
bool ArchiveReader::IsEof() {
    if(is_eof) {
        return true;
    }
    auto current_pos = in.tellg();
    if (static_cast<size_t>(current_pos) >= file_size) {
        is_eof = true;
        return true;
    }

    return false;
}

size_t FileReader::GetFileSize() {
    in.seekg(0, std::ios::end);
    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);
    return size;
}
size_t ArchiveReader::GetFileSize() {
    in.seekg(0, std::ios::end);
    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);
    return size;
}

FileReader::~FileReader() {
    if(in.is_open()) {
        in.close();
    }
}
ArchiveReader::~ArchiveReader() {
    if(in.is_open()) {
        in.close();
    }
}