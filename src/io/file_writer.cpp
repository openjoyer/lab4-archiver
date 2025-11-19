#include "../../include/io/file_writer.hpp"
#include <cstdint>
#include <string>

Writer::Writer(std::string& path, bool append, bool rewrite) {
    std::ios::openmode mode = std::ios::binary | std::ios::out;
    if(append) {
        mode |= std::ios::app;
    } 
    if(rewrite) {
        mode |= std::ios::in;
    }
    out.open(path, mode);
    if(!out.is_open()) {
        throw std::invalid_argument("file not open: " + path);
    }
}

Writer& Writer::operator=(Writer&& other) {
    if (this != &other) {
        Close();
        out = std::move(other.out);
    }
    return *this;
}


void Writer::Write(const std::vector<uint8_t>& buffer) {
    out.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

void Writer::SetPos(size_t pos) {
    out.seekp(pos);
}

size_t Writer::GetPos() {
    std::streampos pos = out.tellp();
    return static_cast<size_t>(pos);
}

void Writer::Close() {
    if(out.is_open()) {
        out.close();
    }
}

Writer::~Writer() {
    if(out.is_open()) {
        out.close();
    }
}