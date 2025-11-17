#include "../../include/io/file_writer.hpp"
#include <cstdint>
#include <string>

Writer::Writer(std::string path, bool append) {
    std::ios::openmode mode = std::ios::binary | std::ios::out;
    if(append) {
        mode |= std::ios::app;
    }
    out.open(path, mode);
    if(!out.is_open()) {
        throw std::invalid_argument("file not open");
    }
}

void Writer::Write(const std::vector<uint8_t>& buffer) {
    out.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

size_t Writer::GetPos() {
    std::streampos pos = out.tellp();
    return static_cast<size_t>(pos);
}

Writer::~Writer() {
    if(out.is_open()) {
        out.close();
    }
}