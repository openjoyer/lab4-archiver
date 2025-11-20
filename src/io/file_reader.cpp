#include "../../include/io/file_reader.hpp"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

Reader::Reader(const std::string& path) {
    in_ = std::ifstream(path, std::ios::binary | std::ios::in);
    if(!in_.is_open()) {
        throw std::invalid_argument("file not open");
    }
    file_size_ = GetFileSize();
    is_eof_ = false;
}

Reader& Reader::operator=(Reader&& other) {
    if (this != &other) {
        Close();
        
        in_ = std::move(other.in_);
        is_eof_ = other.is_eof_;
        file_size_ = other.file_size_;
        
        other.is_eof_ = true;
        other.file_size_ = 0;
    }
    return *this;
}

std::vector<uint8_t> Reader::Read() {
    std::vector<uint8_t> buffer(kBufferSize_);
    in_.read(reinterpret_cast<char*>(buffer.data()), kBufferSize_);
    std::streamsize bytes_read = in_.gcount();
    
    if (bytes_read == 0) {
        is_eof_ = true;
        return {};
    }
    if (bytes_read < kBufferSize_) {
        buffer.resize(bytes_read);
        is_eof_ = true;
    }
    if (in_.eof()) {
        is_eof_ = true;
    }
    return buffer;
}

std::vector<uint8_t> Reader::Read(size_t size) {
    std::vector<uint8_t> buff(size);
    in_.read(reinterpret_cast<char*>(buff.data()), size);

    std::streamsize bytes_read = in_.gcount();
    if (bytes_read != static_cast<std::streamsize>(size)) {
        buff.resize(bytes_read);
    }
    if (in_.eof()) {
        is_eof_ = true;
    }
    
    return buff;
}

size_t Reader::GetPos() {
    std::streamsize pos = in_.tellg();
    return static_cast<size_t>(pos);
}

void Reader::SkipBytes(size_t count) {
    if (count == 0) {
        return;
    }
    if (IsEof()) {
        throw std::runtime_error("Cannot skip " + std::to_string(count) + " bytes: already at EOF");
    }
    in_.seekg(count, std::ios::cur);
    if (in_.fail()) {
        throw std::runtime_error("Failed to skip " + std::to_string(count) + " bytes");
    }
}

bool Reader::IsEof() {
    if(is_eof_) {
        return true;
    }
    auto current_pos = in_.tellg();
    if (static_cast<size_t>(current_pos) >= file_size_) {
        is_eof_ = true;
        return true;
    }

    return false;
}

size_t Reader::GetFileSize() {
    in_.seekg(0, std::ios::end);
    std::streamsize size = in_.tellg();
    in_.seekg(0, std::ios::beg);
    return size;
}

void Reader::Close() {
    if(in_.is_open()) {
        in_.close();
        is_eof_ = false;
        file_size_ = 0;
    }
}

Reader::~Reader() {
    if(in_.is_open()) {
        in_.close();
    }
}