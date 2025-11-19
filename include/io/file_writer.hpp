#pragma once
#include <cstdint>      
#include <cstddef>    
#include <fstream>
#include <string>
#include <vector>

class Writer {
public:
    void Write(const std::vector<uint8_t>& buffer);
    size_t GetPos();
    void SetPos(size_t pos);
    void Close();

    Writer() = default;
    Writer(std::string& path, bool append=false, bool rewrite=false);
    Writer& operator=(Writer&& other);
    ~Writer();
private:
    std::ofstream out_;
    const size_t kBufferSize = 4096;
};