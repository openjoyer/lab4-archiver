#pragma once
#include <cstdint> 
#include <cstddef> 
#include <fstream>
#include <string>
#include <vector>

class Reader {
public:
    void Open(const std::string& path);
    std::vector<uint8_t> Read();
    std::vector<uint8_t> Read(size_t bytes);
    void SkipBytes(size_t count);
    size_t GetFileSize();
    size_t GetPos();
    bool IsEof();
    void Close();
    
    Reader() = default;
    Reader(const std::string& path);
    ~Reader();
private:
    std::ifstream in_;
    const size_t kBufferSize_ = 4096;
    bool is_eof_;
    size_t file_size_;
};