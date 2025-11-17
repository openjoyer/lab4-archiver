#include "../../include/io/file_writer.hpp"
#include <cstdint>
#include <string>

FileWriter::FileWriter(std::string path) {
    out.open(path, std::ios::binary | std::ios::out);
    if(!out.is_open()) {
        throw std::invalid_argument("file not open");
    }
}
ArchiveWriter::ArchiveWriter(std::string path) {
    out.open(path, std::ios::binary | std::ios::out);
    if(!out.is_open()) {
        throw std::invalid_argument("file not open");
    }
}

void FileWriter::Write(const std::vector<uint8_t>& buffer) {
    out.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}
void ArchiveWriter::Write(const std::vector<uint8_t>& buffer) {
    out.write(reinterpret_cast<const char*>(buffer.data()), buffer.size());
}

size_t FileWriter::GetPos() {
    std::streampos pos = out.tellp();
    return static_cast<size_t>(pos);
}
size_t ArchiveWriter::GetPos() {
    std::streampos pos = out.tellp();
    return static_cast<size_t>(pos);
}

FileWriter::~FileWriter() {
    if(out.is_open()) {
        out.close();
    }
}
ArchiveWriter::~ArchiveWriter() {
    if(out.is_open()) {
        out.close();
    }
}