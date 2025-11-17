#pragma once
#include <cstddef>
#include <fstream>
#include <string>
#include <vector>

class Writer {
public:
    void Write(const std::vector<uint8_t>& buffer);
    size_t GetPos();

    Writer() = default;
    Writer(std::string path, bool append);
    ~Writer();
private:
    std::ofstream out;
    const size_t kBufferSize = 4096;
};