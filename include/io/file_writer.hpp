#pragma once
#include <cstdint>      
#include <cstddef>    
#include <fstream>
#include <string>
#include <vector>

class Writer {
public:
    void Open(const std::string& path, bool append, bool rewrite);
    void Write(const std::vector<uint8_t>& buffer);
    size_t GetPos();
    void SetPos(size_t pos);
    void Close();

    Writer() = default;
    Writer(std::string& path, bool append=false, bool rewrite=false);
    ~Writer();
private:
    std::ofstream out_;
};