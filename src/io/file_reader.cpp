#include "../../include/io/file_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <vector>

Reader::Reader(const std::string& path) {
    in = std::ifstream(path, std::ios::binary | std::ios::in);
    if(!in.is_open()) {
        throw std::invalid_argument("file not open");
    }
    file_size = GetFileSize();
    is_eof = false;
}

Reader& Reader::operator=(Reader&& other) {
    if (this != &other) {
        Close();
        
        in = std::move(other.in);
        is_eof = other.is_eof;
        file_size = other.file_size;
        
        other.is_eof = true;
        other.file_size = 0;
    }
    return *this;
}

std::vector<uint8_t> Reader::Read() {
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

std::vector<uint8_t> Reader::Read(size_t size) {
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

size_t Reader::GetPos() {
    std::streamsize pos = in.tellg();
    return static_cast<size_t>(pos);
}

void Reader::SkipBytes(size_t count) {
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

bool Reader::IsEof() {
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

size_t Reader::GetFileSize() {
    in.seekg(0, std::ios::end);
    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);
    return size;
}

void Reader::Close() {
    if(in.is_open()) {
        in.close();
        is_eof = false;
        file_size = 0;
    }
}

Reader::~Reader() {
    if(in.is_open()) {
        in.close();
    }
}