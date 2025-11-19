#include "../../include/io/file_writer.hpp"
#include <cstdint>
#include <string>
#include <ios>
#include <stdexcept>
#include <utility>
#include <vector>
#include <cstddef>

Writer::Writer(std::string& path, bool append, bool rewrite) {
    std::ios::openmode mode = std::ios::binary | std::ios::out;
    if(append) {
        mode |= std::ios::app;
    } 
    if(rewrite) {
        mode |= std::ios::in;
    }
    out_.open(path, mode);
    if(!out_.is_open()) {
        throw std::invalid_argument("file not open: " + path);
    }
}

Writer& Writer::operator=(Writer&& other) {
    if (this != &other) {
        Close();
        out_ = std::move(other.out_);
    }
    return *this;
}


void Writer::Write(const std::vector<uint8_t>& buffer) {
    out_.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

void Writer::SetPos(size_t pos) {
    out_.seekp(pos);
}

size_t Writer::GetPos() {
    std::streampos pos = out_.tellp();
    return static_cast<size_t>(pos);
}

void Writer::Close() {
    if(out_.is_open()) {
        out_.close();
    }
}

Writer::~Writer() {
    if(out_.is_open()) {
        out_.close();
    }
}